#include "CoreLogic/SaveSerializer.h"
#include "CoreLogic/MiniJson.h"

namespace ShatteredCore
{

namespace
{
JsonValue VecToJson(const Vec3& V)
{
    JsonValue A = JsonValue::MakeArray();
    A.ArrVal.push_back(JsonValue::MakeNumber(V.X));
    A.ArrVal.push_back(JsonValue::MakeNumber(V.Y));
    A.ArrVal.push_back(JsonValue::MakeNumber(V.Z));
    return A;
}

Vec3 JsonToVec(const JsonValue* V, const Vec3& Default = {})
{
    if (!V || !V->IsArray() || V->ArrVal.size() < 3) return Default;
    return {V->ArrVal[0].NumVal, V->ArrVal[1].NumVal, V->ArrVal[2].NumVal};
}

JsonValue StackArrayToJson(const std::vector<ItemStack>& Stacks)
{
    JsonValue A = JsonValue::MakeArray();
    for (const ItemStack& S : Stacks)
    {
        JsonValue O = JsonValue::MakeObject();
        O.ObjVal["id"] = JsonValue::MakeString(S.ItemId);
        O.ObjVal["count"] = JsonValue::MakeNumber(S.Count);
        A.ArrVal.push_back(std::move(O));
    }
    return A;
}

std::vector<ItemStack> JsonToStackArray(const JsonValue* V)
{
    std::vector<ItemStack> Out;
    if (!V || !V->IsArray()) return Out;
    for (const JsonValue& E : V->ArrVal)
    {
        ItemStack S;
        S.ItemId = E.GetString("id");
        S.Count = E.GetInt("count", 0);
        if (!S.ItemId.empty() && S.Count > 0) Out.push_back(std::move(S));
    }
    return Out;
}

JsonValue StrArrayToJson(const std::vector<std::string>& Vec)
{
    JsonValue A = JsonValue::MakeArray();
    for (const std::string& S : Vec) A.ArrVal.push_back(JsonValue::MakeString(S));
    return A;
}

std::vector<std::string> JsonToStrArray(const JsonValue* V)
{
    std::vector<std::string> Out;
    if (!V || !V->IsArray()) return Out;
    for (const JsonValue& E : V->ArrVal)
    {
        if (E.Type == JsonValue::EType::String) Out.push_back(E.StrVal);
    }
    return Out;
}
} // namespace

std::string SaveSerializer::SerializeToJson(const SaveSnapshot& Snapshot)
{
    JsonValue Root = JsonValue::MakeObject();
    Root.ObjVal["schema_version"] = JsonValue::MakeNumber(Snapshot.SchemaVersion);
    Root.ObjVal["day_number"] = JsonValue::MakeNumber(Snapshot.DayNumber);
    Root.ObjVal["hour_of_day"] = JsonValue::MakeNumber(Snapshot.HourOfDay);
    Root.ObjVal["nights_survived"] = JsonValue::MakeNumber(Snapshot.NightsSurvived);
    Root.ObjVal["time_scale"] = JsonValue::MakeNumber(Snapshot.TimeScale);

    Root.ObjVal["player_pos"] = VecToJson(Snapshot.PlayerPosition);
    Root.ObjVal["player_yaw"] = JsonValue::MakeNumber(Snapshot.PlayerYaw);
    Root.ObjVal["current_room"] = JsonValue::MakeString(Snapshot.CurrentRoomId);

    JsonValue Vit = JsonValue::MakeObject();
    Vit.ObjVal["health"] = JsonValue::MakeNumber(Snapshot.Vitals.Health);
    Vit.ObjVal["max_health"] = JsonValue::MakeNumber(Snapshot.Vitals.MaxHealth);
    Vit.ObjVal["stamina"] = JsonValue::MakeNumber(Snapshot.Vitals.Stamina);
    Vit.ObjVal["max_stamina"] = JsonValue::MakeNumber(Snapshot.Vitals.MaxStamina);
    Vit.ObjVal["sanity"] = JsonValue::MakeNumber(Snapshot.Vitals.Sanity);
    Vit.ObjVal["max_sanity"] = JsonValue::MakeNumber(Snapshot.Vitals.MaxSanity);
    Vit.ObjVal["hunger"] = JsonValue::MakeNumber(Snapshot.Vitals.Hunger);
    Vit.ObjVal["fatigue"] = JsonValue::MakeNumber(Snapshot.Vitals.Fatigue);
    Vit.ObjVal["lantern_fuel"] = JsonValue::MakeNumber(Snapshot.Vitals.LanternFuel);
    Vit.ObjVal["lantern_on"] = JsonValue::MakeBool(Snapshot.Vitals.bLanternOn);
    Vit.ObjVal["flashlight_on"] = JsonValue::MakeBool(Snapshot.Vitals.bFlashlightOn);
    Root.ObjVal["vitals"] = std::move(Vit);

    Root.ObjVal["inventory"] = StackArrayToJson(Snapshot.Inventory);
    Root.ObjVal["storage_stash"] = StackArrayToJson(Snapshot.StorageStash);

    JsonValue SLevels = JsonValue::MakeObject();
    for (const auto& P : Snapshot.SkillLevels) SLevels.ObjVal[P.first] = JsonValue::MakeNumber(P.second);
    Root.ObjVal["skill_levels"] = std::move(SLevels);

    JsonValue SXP = JsonValue::MakeObject();
    for (const auto& P : Snapshot.SkillXP) SXP.ObjVal[P.first] = JsonValue::MakeNumber(P.second);
    Root.ObjVal["skill_xp"] = std::move(SXP);

    Root.ObjVal["discovered_rooms"] = StrArrayToJson(Snapshot.DiscoveredRooms);
    Root.ObjVal["collected_documents"] = StrArrayToJson(Snapshot.CollectedDocuments);
    Root.ObjVal["dismantled_props"] = StrArrayToJson(Snapshot.DismantledPropIds);
    Root.ObjVal["looted_containers"] = StrArrayToJson(Snapshot.LootedContainerIds);

    JsonValue Structs = JsonValue::MakeArray();
    for (const PlacedStructureRecord& R : Snapshot.PlacedStructures)
    {
        JsonValue O = JsonValue::MakeObject();
        O.ObjVal["id"] = JsonValue::MakeString(R.StructureId);
        O.ObjVal["type"] = JsonValue::MakeString(StructureTypeToString(R.Type));
        O.ObjVal["room"] = JsonValue::MakeString(R.RoomId);
        O.ObjVal["door"] = JsonValue::MakeString(R.DoorId);
        O.ObjVal["pos"] = VecToJson(R.Position);
        O.ObjVal["yaw"] = JsonValue::MakeNumber(R.YawDegrees);
        O.ObjVal["hp"] = JsonValue::MakeNumber(R.CurrentHP);
        O.ObjVal["max_hp"] = JsonValue::MakeNumber(R.MaxHP);
        O.ObjVal["reinforced"] = JsonValue::MakeBool(R.bReinforced);
        Structs.ArrVal.push_back(std::move(O));
    }
    Root.ObjVal["placed_structures"] = std::move(Structs);

    JsonValue EnArr = JsonValue::MakeArray();
    for (const EnemySaveRecord& E : Snapshot.Enemies)
    {
        JsonValue O = JsonValue::MakeObject();
        O.ObjVal["kind"] = JsonValue::MakeString(E.Kind == EnemyKind::TheHollow ? "the_hollow" : "the_marionette");
        O.ObjVal["pos"] = VecToJson(E.Position);
        EnArr.ArrVal.push_back(std::move(O));
    }
    Root.ObjVal["enemies"] = std::move(EnArr);

    return WriteJson(Root, true);
}

bool SaveSerializer::DeserializeFromJson(const std::string& JsonText, SaveSnapshot& OutSnapshot, std::string& OutError)
{
    JsonValue Root;
    if (!ParseJson(JsonText, Root, OutError)) return false;
    if (!Root.IsObject()) { OutError = "Expected root object"; return false; }

    SaveSnapshot S;
    S.SchemaVersion = Root.GetInt("schema_version", 1);
    S.DayNumber = Root.GetInt("day_number", 1);
    S.HourOfDay = Root.GetNumber("hour_of_day", 8.0);
    S.NightsSurvived = Root.GetInt("nights_survived", 0);
    S.TimeScale = Root.GetNumber("time_scale", 1.0);
    S.PlayerPosition = JsonToVec(Root.Get("player_pos"), {0.0, 0.0, 100.0});
    S.PlayerYaw = Root.GetNumber("player_yaw", 0.0);
    S.CurrentRoomId = Root.GetString("current_room", "grand_hall");

    if (const JsonValue* Vit = Root.Get("vitals"); Vit && Vit->IsObject())
    {
        S.Vitals.Health = Vit->GetNumber("health", 100.0);
        S.Vitals.MaxHealth = Vit->GetNumber("max_health", 100.0);
        S.Vitals.Stamina = Vit->GetNumber("stamina", 100.0);
        S.Vitals.MaxStamina = Vit->GetNumber("max_stamina", 100.0);
        S.Vitals.Sanity = Vit->GetNumber("sanity", 100.0);
        S.Vitals.MaxSanity = Vit->GetNumber("max_sanity", 100.0);
        S.Vitals.Hunger = Vit->GetNumber("hunger", 90.0);
        S.Vitals.Fatigue = Vit->GetNumber("fatigue", 10.0);
        S.Vitals.LanternFuel = Vit->GetNumber("lantern_fuel", 80.0);
        S.Vitals.bLanternOn = Vit->GetBool("lantern_on", true);
        S.Vitals.bFlashlightOn = Vit->GetBool("flashlight_on", false);
    }

    S.Inventory = JsonToStackArray(Root.Get("inventory"));
    S.StorageStash = JsonToStackArray(Root.Get("storage_stash"));

    if (const JsonValue* SL = Root.Get("skill_levels"); SL && SL->IsObject())
    {
        for (const auto& P : SL->ObjVal) S.SkillLevels[P.first] = static_cast<int32_t>(P.second.NumVal);
    }
    if (const JsonValue* SXP = Root.Get("skill_xp"); SXP && SXP->IsObject())
    {
        for (const auto& P : SXP->ObjVal) S.SkillXP[P.first] = static_cast<int32_t>(P.second.NumVal);
    }

    S.DiscoveredRooms = JsonToStrArray(Root.Get("discovered_rooms"));
    S.CollectedDocuments = JsonToStrArray(Root.Get("collected_documents"));
    S.DismantledPropIds = JsonToStrArray(Root.Get("dismantled_props"));
    S.LootedContainerIds = JsonToStrArray(Root.Get("looted_containers"));

    if (const JsonValue* Structs = Root.Get("placed_structures"); Structs && Structs->IsArray())
    {
        for (const JsonValue& E : Structs->ArrVal)
        {
            PlacedStructureRecord R;
            R.StructureId = E.GetString("id");
            R.Type = StringToStructureType(E.GetString("type"));
            R.RoomId = E.GetString("room");
            R.DoorId = E.GetString("door");
            R.Position = JsonToVec(E.Get("pos"));
            R.YawDegrees = E.GetNumber("yaw", 0.0);
            R.CurrentHP = E.GetNumber("hp", 100.0);
            R.MaxHP = E.GetNumber("max_hp", 100.0);
            R.bReinforced = E.GetBool("reinforced", false);
            S.PlacedStructures.push_back(std::move(R));
        }
    }

    if (const JsonValue* En = Root.Get("enemies"); En && En->IsArray())
    {
        for (const JsonValue& E : En->ArrVal)
        {
            EnemySaveRecord R;
            R.Kind = (E.GetString("kind") == "the_marionette") ? EnemyKind::TheMarionette : EnemyKind::TheHollow;
            R.Position = JsonToVec(E.Get("pos"));
            S.Enemies.push_back(std::move(R));
        }
    }

    OutSnapshot = std::move(S);
    return true;
}

} // namespace ShatteredCore
