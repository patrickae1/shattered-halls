#include "CoreLogic/DataCatalog.h"
#include "CoreLogic/MiniJson.h"

#include <fstream>
#include <sstream>

namespace ShatteredCore
{

namespace
{
bool ReadAllText(const std::string& Path, std::string& OutText)
{
    std::ifstream File(Path);
    if (!File.is_open()) return false;
    std::ostringstream Buf;
    Buf << File.rdbuf();
    OutText = Buf.str();
    return true;
}
} // namespace

DataCatalog::DataCatalog()
{
    PopulateBuiltInFallbacks();
}

void DataCatalog::RebuildIndices()
{
    ItemIndex.clear();
    for (size_t I = 0; I < Items.size(); ++I) ItemIndex[Items[I].Id] = I;
    RecipeIndex.clear();
    for (size_t I = 0; I < Recipes.size(); ++I) RecipeIndex[Recipes[I].Id] = I;
    DocIndex.clear();
    for (size_t I = 0; I < Documents.size(); ++I) DocIndex[Documents[I].Id] = I;
    EnemyIndex.clear();
    for (size_t I = 0; I < Enemies.size(); ++I) EnemyIndex[Enemies[I].Id] = I;
    BiomeIndex.clear();
    for (size_t I = 0; I < Biomes.size(); ++I) BiomeIndex[Biomes[I].Id] = I;
}

bool DataCatalog::LoadFromDirectory(const std::string& DataDir, std::string& OutError)
{
    std::string Text;
    auto Join = [&](const char* File) -> std::string
    {
        if (!DataDir.empty() && (DataDir.back() == '/' || DataDir.back() == '\\'))
            return DataDir + File;
        return DataDir + "/" + File;
    };

    bool bAllOk = true;
    std::string Err;

    if (ReadAllText(Join("items.json"), Text)) { if (!LoadItemsJson(Text, Err)) { OutError += "items.json: " + Err + "\n"; bAllOk = false; } }
    else { OutError += "Missing items.json\n"; bAllOk = false; }

    if (ReadAllText(Join("recipes.json"), Text)) { if (!LoadRecipesJson(Text, Err)) { OutError += "recipes.json: " + Err + "\n"; bAllOk = false; } }
    else { OutError += "Missing recipes.json\n"; bAllOk = false; }

    if (ReadAllText(Join("documents.json"), Text)) { if (!LoadDocumentsJson(Text, Err)) { OutError += "documents.json: " + Err + "\n"; bAllOk = false; } }
    else { OutError += "Missing documents.json\n"; bAllOk = false; }

    if (ReadAllText(Join("enemies.json"), Text)) { if (!LoadEnemiesJson(Text, Err)) { OutError += "enemies.json: " + Err + "\n"; bAllOk = false; } }
    else { OutError += "Missing enemies.json\n"; bAllOk = false; }

    if (ReadAllText(Join("biomes.json"), Text)) { if (!LoadBiomesJson(Text, Err)) { OutError += "biomes.json: " + Err + "\n"; bAllOk = false; } }
    else { OutError += "Missing biomes.json\n"; bAllOk = false; }

    RebuildIndices();
    return bAllOk;
}

bool DataCatalog::LoadItemsJson(const std::string& JsonText, std::string& OutError)
{
    JsonValue Root;
    if (!ParseJson(JsonText, Root, OutError)) return false;
    const JsonValue* Arr = Root.Get("items");
    if (!Arr || !Arr->IsArray()) { OutError = "Expected 'items' array"; return false; }

    std::vector<ItemDef> Parsed;
    for (const JsonValue& Entry : Arr->ArrVal)
    {
        ItemDef D;
        D.Id = Entry.GetString("id");
        D.Name = Entry.GetString("name", D.Id);
        D.CategoryKey = Entry.GetString("category", "wood");
        D.Category = StringToResourceCategory(D.CategoryKey);
        D.Description = Entry.GetString("description");
        D.MaxStack = Entry.GetInt("max_stack", 50);
        D.bUsable = Entry.GetBool("usable", false);
        D.bPlaceable = Entry.GetBool("placeable", false);
        D.SanityDelta = Entry.GetNumber("sanity_delta", 0.0);
        D.HealthDelta = Entry.GetNumber("health_delta", 0.0);
        D.HungerDelta = Entry.GetNumber("hunger_delta", 0.0);
        D.FuelValue = Entry.GetNumber("fuel_value", 0.0);
        D.CursedDrainRate = Entry.GetNumber("cursed_drain_rate", 0.0);
        if (!D.Id.empty()) Parsed.push_back(std::move(D));
    }
    Items = std::move(Parsed);
    RebuildIndices();
    return true;
}

bool DataCatalog::LoadRecipesJson(const std::string& JsonText, std::string& OutError)
{
    JsonValue Root;
    if (!ParseJson(JsonText, Root, OutError)) return false;
    const JsonValue* Arr = Root.Get("recipes");
    if (!Arr || !Arr->IsArray()) { OutError = "Expected 'recipes' array"; return false; }

    std::vector<RecipeDef> Parsed;
    for (const JsonValue& Entry : Arr->ArrVal)
    {
        RecipeDef R;
        R.Id = Entry.GetString("id");
        R.Name = Entry.GetString("name", R.Id);
        R.OutputItemId = Entry.GetString("output_item");
        R.OutputCount = Entry.GetInt("output_count", 1);
        R.Category = Entry.GetString("category", "General");
        R.StationRequired = Entry.GetString("station_required", "none");
        R.SkillRequired = StringToSkillType(Entry.GetString("skill_required", "survival"));
        R.SkillLevel = Entry.GetInt("skill_level", 1);
        R.XpReward = Entry.GetInt("xp_reward", 20);
        if (const JsonValue* IngArr = Entry.Get("ingredients"); IngArr && IngArr->IsArray())
        {
            for (const JsonValue& Ing : IngArr->ArrVal)
            {
                IngredientReq Req;
                Req.ItemId = Ing.GetString("item_id");
                Req.Count = Ing.GetInt("count", 1);
                if (!Req.ItemId.empty()) R.Ingredients.push_back(std::move(Req));
            }
        }
        if (!R.Id.empty()) Parsed.push_back(std::move(R));
    }
    Recipes = std::move(Parsed);
    RebuildIndices();
    return true;
}

bool DataCatalog::LoadDocumentsJson(const std::string& JsonText, std::string& OutError)
{
    JsonValue Root;
    if (!ParseJson(JsonText, Root, OutError)) return false;
    const JsonValue* Arr = Root.Get("documents");
    if (!Arr || !Arr->IsArray()) { OutError = "Expected 'documents' array"; return false; }

    std::vector<LoreDocumentDef> Parsed;
    for (const JsonValue& Entry : Arr->ArrVal)
    {
        LoreDocumentDef D;
        D.Id = Entry.GetString("id");
        D.Title = Entry.GetString("title", D.Id);
        D.Author = Entry.GetString("author");
        D.LocationRoom = Entry.GetString("location_room");
        D.DateLabel = Entry.GetString("date_label");
        D.XpReward = Entry.GetInt("xp_reward", 40);
        D.Body = Entry.GetString("body");
        if (!D.Id.empty()) Parsed.push_back(std::move(D));
    }
    Documents = std::move(Parsed);
    RebuildIndices();
    return true;
}

bool DataCatalog::LoadEnemiesJson(const std::string& JsonText, std::string& OutError)
{
    JsonValue Root;
    if (!ParseJson(JsonText, Root, OutError)) return false;
    const JsonValue* Arr = Root.Get("enemies");
    if (!Arr || !Arr->IsArray()) { OutError = "Expected 'enemies' array"; return false; }

    std::vector<EnemyDef> Parsed;
    for (const JsonValue& Entry : Arr->ArrVal)
    {
        EnemyDef E;
        E.Id = Entry.GetString("id");
        E.Name = Entry.GetString("name", E.Id);
        E.bMilestoneActive = Entry.GetBool("milestone_active", false);
        E.BehaviorSummary = Entry.GetString("behavior_summary");
        E.PatrolSpeed = Entry.GetNumber("patrol_speed", 140.0);
        E.InvestigateSpeed = Entry.GetNumber("investigate_speed", 210.0);
        E.HuntSpeed = Entry.GetNumber("hunt_speed", 300.0);
        E.SightRadius = Entry.GetNumber("sight_radius", 700.0);
        E.HearingRadius = Entry.GetNumber("hearing_radius", 1500.0);
        E.AttackDamage = Entry.GetNumber("attack_damage", 20.0);
        E.BarricadeDamage = Entry.GetNumber("barricade_damage", 25.0);
        E.SanityAuraRadius = Entry.GetNumber("sanity_aura_radius", 650.0);
        E.SanityDrainPerSec = Entry.GetNumber("sanity_drain_per_sec", 3.5);
        E.WardRepelRadius = Entry.GetNumber("ward_repel_radius", 360.0);
        E.Weakness = Entry.GetString("weakness");
        if (!E.Id.empty()) Parsed.push_back(std::move(E));
    }
    Enemies = std::move(Parsed);
    RebuildIndices();
    return true;
}

bool DataCatalog::LoadBiomesJson(const std::string& JsonText, std::string& OutError)
{
    JsonValue Root;
    if (!ParseJson(JsonText, Root, OutError)) return false;
    const JsonValue* Arr = Root.Get("biomes");
    if (!Arr || !Arr->IsArray()) { OutError = "Expected 'biomes' array"; return false; }

    std::vector<BiomeDef> Parsed;
    for (const JsonValue& Entry : Arr->ArrVal)
    {
        BiomeDef B;
        B.Id = Entry.GetString("id");
        B.Name = Entry.GetString("name", B.Id);
        B.bMilestoneActive = Entry.GetBool("milestone_active", false);
        B.bShelterCapable = Entry.GetBool("shelter_capable", false);
        B.bShiftsAtNight = Entry.GetBool("shifts_at_night", true);
        B.FogDensity = Entry.GetNumber("fog_density", 0.02);
        if (const JsonValue* Tint = Entry.Get("ambient_tint"); Tint && Tint->IsArray() && Tint->ArrVal.size() >= 3)
        {
            B.AmbientTint = {Tint->ArrVal[0].NumVal, Tint->ArrVal[1].NumVal, Tint->ArrVal[2].NumVal};
        }
        if (!B.Id.empty()) Parsed.push_back(std::move(B));
    }
    Biomes = std::move(Parsed);
    RebuildIndices();
    return true;
}

const ItemDef* DataCatalog::FindItem(const std::string& Id) const
{
    auto It = ItemIndex.find(Id);
    return It != ItemIndex.end() ? &Items[It->second] : nullptr;
}

const RecipeDef* DataCatalog::FindRecipe(const std::string& Id) const
{
    auto It = RecipeIndex.find(Id);
    return It != RecipeIndex.end() ? &Recipes[It->second] : nullptr;
}

const LoreDocumentDef* DataCatalog::FindDocument(const std::string& Id) const
{
    auto It = DocIndex.find(Id);
    return It != DocIndex.end() ? &Documents[It->second] : nullptr;
}

const EnemyDef* DataCatalog::FindEnemy(const std::string& Id) const
{
    auto It = EnemyIndex.find(Id);
    return It != EnemyIndex.end() ? &Enemies[It->second] : nullptr;
}

const BiomeDef* DataCatalog::FindBiome(const std::string& Id) const
{
    auto It = BiomeIndex.find(Id);
    return It != BiomeIndex.end() ? &Biomes[It->second] : nullptr;
}

void DataCatalog::PopulateBuiltInFallbacks()
{
    Items = {
        {"wood", "Aged Timber", ResourceCategory::Wood, "wood", "Dry oak planks.", 50, false, false},
        {"metal", "Scrap Iron", ResourceCategory::Metal, "metal", "Rusted fittings.", 50, false, false},
        {"cloth", "Torn Linen", ResourceCategory::Cloth, "cloth", "Faded drapery.", 50, false, false},
        {"glass", "Beveled Glass", ResourceCategory::Glass, "glass", "Glass panes.", 40, false, false},
        {"leather", "Weathered Leather", ResourceCategory::Leather, "leather", "Straps and bindings.", 40, false, false},
        {"wax", "Tallow Wax", ResourceCategory::Wax, "wax", "Candle wax.", 40, false, false},
        {"electrical", "Copper Wiring", ResourceCategory::Electrical, "electrical", "Coils and switches.", 30, false, false},
        {"chemicals", "Alchemical Reagents", ResourceCategory::Chemicals, "chemicals", "Preserving salts.", 30, false, false},
        {"food", "Pantry Provisions", ResourceCategory::Food, "food", "Cellar rations.", 20, true, false, 4.0, 5.0, 25.0, 0.0, 0.0},
        {"ectoplasm", "Cold Ectoplasm", ResourceCategory::Ectoplasm, "ectoplasm", "Paranormal residue.", 20, false, false},
        {"cursed_fragment", "Cursed Fragment", ResourceCategory::CursedFragment, "cursed_fragment", "Murmuring obsidian.", 10, false, false, 0.0, 0.0, 0.0, 0.0, 0.45},
        {"arcane_crystal", "Arcane Crystal", ResourceCategory::ArcaneCrystal, "arcane_crystal", "Humming quartz.", 15, false, false},
        {"oil_flask", "Lantern Oil", ResourceCategory::Wax, "wax", "Refills lantern.", 10, true, false, 0.0, 0.0, 0.0, 45.0, 0.0},
        {"bandage", "Linen Bandage", ResourceCategory::Cloth, "cloth", "Restores health.", 10, true, false, 3.0, 35.0, 0.0, 0.0, 0.0},
        {"calming_tea", "Chamomile Tonic", ResourceCategory::Food, "food", "Steadies nerves.", 8, true, false, 28.0, 5.0, 10.0, 0.0, 0.0},
        {"timber_barricade", "Timber Barricade", ResourceCategory::Wood, "wood", "Door barrier.", 6, false, true},
        {"protective_ward", "Protective Ward", ResourceCategory::ArcaneCrystal, "arcane_crystal", "Repels entities.", 4, false, true}
    };
    Recipes = {
        {"recipe_oil_flask", "Lantern Oil Flask", "oil_flask", 1, "Lighting", "none", SkillType::Survival, 1, 20, {{"wax", 2}, {"glass", 1}}},
        {"recipe_timber_barricade", "Timber Barricade", "timber_barricade", 1, "Fortification", "none", SkillType::Carpentry, 1, 35, {{"wood", 4}, {"metal", 1}}}
    };
    Enemies = {
        {"the_hollow", "The Hollow", true, "Hunts noise.", 145.0, 215.0, 310.0, 700.0, 1800.0, 22.0, 28.0, 650.0, 3.5, 360.0, "Silence and wards."},
        {"the_marionette", "The Marionette", true, "Freezes when observed.", 120.0, 240.0, 430.0, 1100.0, 900.0, 28.0, 20.0, 750.0, 4.2, 380.0, "Eye contact and traps."}
    };
    Documents = {
        {"doc_architect_notes", "Alex's Field Notes", "Alex Mercer", "Grand Entrance Hall", "Oct 19", 40, "The interior measures wider than the exterior foundation."}
    };
    Biomes = {
        {"grand_hall", "Grand Entrance Hall", true, false, false, 0.015, {0.22, 0.25, 0.34}},
        {"shelter_bedroom", "Upstairs Shelter Bedroom", true, true, false, 0.008, {0.38, 0.28, 0.18}}
    };
    RebuildIndices();
}

} // namespace ShatteredCore
