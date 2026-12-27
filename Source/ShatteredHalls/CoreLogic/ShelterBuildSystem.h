#pragma once

#include "CoreLogic/CoreTypes.h"
#include "CoreLogic/SkillSystem.h"
#include <string>
#include <vector>

namespace ShatteredCore
{

class ShelterBuildSystem
{
public:
    static Vec3 SnapToGrid(const Vec3& WorldPos, double GridSize = 25.0);
    static double GetBaseMaxHP(StructureType Type);

    void Clear();
    void SetStructures(const std::vector<PlacedStructureRecord>& InRecords);
    const std::vector<PlacedStructureRecord>& GetStructures() const { return Structures; }

    PlacedStructureRecord& PlaceStructure(
        const std::string& StructureId,
        StructureType Type,
        const std::string& RoomId,
        const std::string& DoorId,
        const Vec3& Position,
        double YawDegrees,
        bool bGridSnap,
        const SkillSystem& Skills);

    bool RemoveStructure(const std::string& StructureId);
    PlacedStructureRecord* FindById(const std::string& StructureId);
    PlacedStructureRecord* FindBarricadeForDoor(const std::string& DoorId);

    // Returns true if barricade survived; false if destroyed and removed
    bool DamageBarricade(const std::string& StructureId, double Damage);
    bool RepairBarricade(const std::string& StructureId, double Amount);

    double ComputeShelterComfort(const std::string& RoomId) const;
    bool IsRoomStabilized(const std::string& RoomId) const;
    bool HasStationNear(StructureType Type, const Vec3& Pos, double Radius = 320.0) const;

    bool IsPointInsideWard(const Vec3& Pos, double WardRadius = 360.0, Vec3* OutWardPos = nullptr) const;
    PlacedStructureRecord* TryTriggerSnareTrap(const Vec3& EnemyPos, double TrapRadius = 110.0);
    void TickTraps(double DeltaSeconds);

private:
    std::vector<PlacedStructureRecord> Structures;
    int32_t NextId = 1;
};

} // namespace ShatteredCore
