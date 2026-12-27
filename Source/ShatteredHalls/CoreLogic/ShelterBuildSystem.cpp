#include "CoreLogic/ShelterBuildSystem.h"
#include <algorithm>
#include <cmath>

namespace ShatteredCore
{

Vec3 ShelterBuildSystem::SnapToGrid(const Vec3& WorldPos, double GridSize)
{
    if (GridSize <= 1.0) return WorldPos;
    return {
        std::round(WorldPos.X / GridSize) * GridSize,
        std::round(WorldPos.Y / GridSize) * GridSize,
        WorldPos.Z
    };
}

double ShelterBuildSystem::GetBaseMaxHP(StructureType Type)
{
    switch (Type)
    {
        case StructureType::TimberBarricade: return 120.0;
        case StructureType::ReinforcedBarricade: return 280.0;
        case StructureType::ShelterBed: return 140.0;
        case StructureType::Workbench: return 180.0;
        case StructureType::StorageChest: return 200.0;
        case StructureType::CookingStation: return 150.0;
        case StructureType::StandingLamp: return 90.0;
        case StructureType::ProtectiveWard: return 160.0;
        case StructureType::SnareTrap: return 80.0;
        default: return 100.0;
    }
}

void ShelterBuildSystem::Clear()
{
    Structures.clear();
    NextId = 1;
}

void ShelterBuildSystem::SetStructures(const std::vector<PlacedStructureRecord>& InRecords)
{
    Structures = InRecords;
    NextId = static_cast<int32_t>(Structures.size()) + 1;
}

PlacedStructureRecord& ShelterBuildSystem::PlaceStructure(
    const std::string& StructureId,
    StructureType Type,
    const std::string& RoomId,
    const std::string& DoorId,
    const Vec3& Position,
    double YawDegrees,
    bool bGridSnap,
    const SkillSystem& Skills)
{
    PlacedStructureRecord Rec;
    Rec.StructureId = StructureId.empty() ? ("struct_" + std::to_string(NextId++)) : StructureId;
    Rec.Type = Type;
    Rec.RoomId = RoomId;
    Rec.DoorId = DoorId;
    Rec.Position = bGridSnap ? SnapToGrid(Position) : Position;
    Rec.YawDegrees = YawDegrees;
    Rec.bReinforced = (Type == StructureType::ReinforcedBarricade);

    const double HpMult = (Type == StructureType::TimberBarricade || Type == StructureType::ReinforcedBarricade)
        ? Skills.GetBarricadeDurabilityMultiplier()
        : 1.0;
    Rec.MaxHP = GetBaseMaxHP(Type) * HpMult;
    Rec.CurrentHP = Rec.MaxHP;
    Structures.push_back(std::move(Rec));
    return Structures.back();
}

bool ShelterBuildSystem::RemoveStructure(const std::string& StructureId)
{
    for (auto It = Structures.begin(); It != Structures.end(); ++It)
    {
        if (It->StructureId == StructureId)
        {
            Structures.erase(It);
            return true;
        }
    }
    return false;
}

PlacedStructureRecord* ShelterBuildSystem::FindById(const std::string& StructureId)
{
    for (PlacedStructureRecord& S : Structures)
    {
        if (S.StructureId == StructureId) return &S;
    }
    return nullptr;
}

PlacedStructureRecord* ShelterBuildSystem::FindBarricadeForDoor(const std::string& DoorId)
{
    if (DoorId.empty()) return nullptr;
    for (PlacedStructureRecord& S : Structures)
    {
        if (S.DoorId == DoorId && (S.Type == StructureType::TimberBarricade || S.Type == StructureType::ReinforcedBarricade))
        {
            return &S;
        }
    }
    return nullptr;
}

bool ShelterBuildSystem::DamageBarricade(const std::string& StructureId, double Damage)
{
    PlacedStructureRecord* Rec = FindById(StructureId);
    if (!Rec || Damage <= 0.0) return true;
    Rec->CurrentHP = std::max(0.0, Rec->CurrentHP - Damage);
    if (Rec->CurrentHP <= 0.0)
    {
        RemoveStructure(StructureId);
        return false;
    }
    return true;
}

bool ShelterBuildSystem::RepairBarricade(const std::string& StructureId, double Amount)
{
    PlacedStructureRecord* Rec = FindById(StructureId);
    if (!Rec || Amount <= 0.0) return false;
    Rec->CurrentHP = std::min(Rec->MaxHP, Rec->CurrentHP + Amount);
    return true;
}

double ShelterBuildSystem::ComputeShelterComfort(const std::string& RoomId) const
{
    double Score = (RoomId == "shelter_bedroom") ? 20.0 : 0.0;
    bool bHasBed = false, bHasLamp = false, bHasWard = false, bHasBench = false, bHasChest = false, bHasCook = false;
    int32_t Barricades = 0;

    for (const PlacedStructureRecord& S : Structures)
    {
        if (S.RoomId != RoomId) continue;
        switch (S.Type)
        {
            case StructureType::ShelterBed: bHasBed = true; break;
            case StructureType::StandingLamp: bHasLamp = true; break;
            case StructureType::ProtectiveWard: bHasWard = true; break;
            case StructureType::Workbench: bHasBench = true; break;
            case StructureType::StorageChest: bHasChest = true; break;
            case StructureType::CookingStation: bHasCook = true; break;
            case StructureType::TimberBarricade:
            case StructureType::ReinforcedBarricade: ++Barricades; break;
            default: break;
        }
    }

    if (bHasBed) Score += 20.0;
    if (bHasLamp) Score += 16.0;
    if (bHasWard) Score += 22.0;
    if (bHasBench) Score += 10.0;
    if (bHasChest) Score += 6.0;
    if (bHasCook) Score += 6.0;
    Score += std::min(2, Barricades) * 10.0;

    return std::clamp(Score, 0.0, 100.0);
}

bool ShelterBuildSystem::IsRoomStabilized(const std::string& RoomId) const
{
    if (RoomId == "shelter_bedroom") return true;
    for (const PlacedStructureRecord& S : Structures)
    {
        if (S.RoomId == RoomId && (S.Type == StructureType::ProtectiveWard || S.Type == StructureType::ShelterBed))
        {
            return true;
        }
    }
    return false;
}

bool ShelterBuildSystem::HasStationNear(StructureType Type, const Vec3& Pos, double Radius) const
{
    for (const PlacedStructureRecord& S : Structures)
    {
        if (S.Type == Type && S.Position.Distance(Pos) <= Radius)
        {
            return true;
        }
    }
    return false;
}

bool ShelterBuildSystem::IsPointInsideWard(const Vec3& Pos, double WardRadius, Vec3* OutWardPos) const
{
    for (const PlacedStructureRecord& S : Structures)
    {
        if (S.Type == StructureType::ProtectiveWard && S.Position.Distance(Pos) <= WardRadius)
        {
            if (OutWardPos) *OutWardPos = S.Position;
            return true;
        }
    }
    return false;
}

PlacedStructureRecord* ShelterBuildSystem::TryTriggerSnareTrap(const Vec3& EnemyPos, double TrapRadius)
{
    for (PlacedStructureRecord& S : Structures)
    {
        if (S.Type == StructureType::SnareTrap && S.TrapCooldown <= 0.0 && S.Position.Distance(EnemyPos) <= TrapRadius)
        {
            S.bTriggered = true;
            S.TrapCooldown = 14.0;
            return &S;
        }
    }
    return nullptr;
}

void ShelterBuildSystem::TickTraps(double DeltaSeconds)
{
    for (PlacedStructureRecord& S : Structures)
    {
        if (S.Type == StructureType::SnareTrap && S.TrapCooldown > 0.0)
        {
            S.TrapCooldown = std::max(0.0, S.TrapCooldown - DeltaSeconds);
            if (S.TrapCooldown <= 0.0) S.bTriggered = false;
        }
    }
}

} // namespace ShatteredCore
