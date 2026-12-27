#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <cmath>

namespace ShatteredCore
{

struct Vec3
{
    double X = 0.0;
    double Y = 0.0;
    double Z = 0.0;

    Vec3() = default;
    Vec3(double InX, double InY, double InZ) : X(InX), Y(InY), Z(InZ) {}

    Vec3 operator+(const Vec3& O) const { return {X + O.X, Y + O.Y, Z + O.Z}; }
    Vec3 operator-(const Vec3& O) const { return {X - O.X, Y - O.Y, Z - O.Z}; }
    Vec3 operator*(double S) const { return {X * S, Y * S, Z * S}; }

    double LengthSquared() const { return X * X + Y * Y + Z * Z; }
    double Length() const { return std::sqrt(LengthSquared()); }
    double Distance(const Vec3& O) const { return (*this - O).Length(); }
    double Dot(const Vec3& O) const { return X * O.X + Y * O.Y + Z * O.Z; }

    Vec3 Normalized() const
    {
        const double Len = Length();
        if (Len < 1e-6)
        {
            return {0.0, 0.0, 0.0};
        }
        return {X / Len, Y / Len, Z / Len};
    }
};

enum class ResourceCategory : uint8_t
{
    Wood,
    Metal,
    Cloth,
    Glass,
    Leather,
    Wax,
    Electrical,
    Chemicals,
    Food,
    Ectoplasm,
    CursedFragment,
    ArcaneCrystal
};

enum class SkillType : uint8_t
{
    Carpentry = 0,
    Engineering,
    Cooking,
    Survival,
    Investigation,
    OccultKnowledge,
    Combat,
    MentalResilience,
    Exploration,
    Count
};

enum class TimePhase : uint8_t
{
    Dawn,
    Day,
    Dusk,
    Night,
    WitchingHour
};

enum class SanityState : uint8_t
{
    Lucid,
    Unsettled,
    Frayed,
    Fractured
};

enum class HallucinationType : uint8_t
{
    None,
    Whispers,
    FalseFootsteps,
    MovingPainting,
    PeripheralApparition,
    DistantKnocking,
    FurnitureShift
};

enum class EnemyKind : uint8_t
{
    TheHollow,
    TheMarionette
};

enum class EnemyAIState : uint8_t
{
    Dormant,
    Patrol,
    InvestigateSound,
    Stalk,
    FrozenObserved,
    Hunt,
    AttackBarricade,
    WardRepelled,
    Trapped
};

enum class PropArchetype : uint8_t
{
    Chair,
    Table,
    Cabinet,
    Bookshelf,
    Curtain,
    Clock,
    Lamp,
    Bed,
    Painting,
    BrokenMachinery,
    SupernaturalArtifact
};

enum class StructureType : uint8_t
{
    TimberBarricade,
    ReinforcedBarricade,
    ShelterBed,
    Workbench,
    StorageChest,
    CookingStation,
    StandingLamp,
    ProtectiveWard,
    SnareTrap
};

struct ItemDef
{
    std::string Id;
    std::string Name;
    ResourceCategory Category = ResourceCategory::Wood;
    std::string CategoryKey = "wood";
    std::string Description;
    int32_t MaxStack = 50;
    bool bUsable = false;
    bool bPlaceable = false;
    double SanityDelta = 0.0;
    double HealthDelta = 0.0;
    double HungerDelta = 0.0;
    double FuelValue = 0.0;
    double CursedDrainRate = 0.0;
};

struct ItemStack
{
    std::string ItemId;
    int32_t Count = 0;
};

struct IngredientReq
{
    std::string ItemId;
    int32_t Count = 1;
};

struct RecipeDef
{
    std::string Id;
    std::string Name;
    std::string OutputItemId;
    int32_t OutputCount = 1;
    std::string Category;
    std::string StationRequired = "none";
    SkillType SkillRequired = SkillType::Survival;
    int32_t SkillLevel = 1;
    int32_t XpReward = 20;
    std::vector<IngredientReq> Ingredients;
};

struct LoreDocumentDef
{
    std::string Id;
    std::string Title;
    std::string Author;
    std::string LocationRoom;
    std::string DateLabel;
    int32_t XpReward = 40;
    std::string Body;
};

struct EnemyDef
{
    std::string Id;
    std::string Name;
    bool bMilestoneActive = false;
    std::string BehaviorSummary;
    double PatrolSpeed = 140.0;
    double InvestigateSpeed = 210.0;
    double HuntSpeed = 300.0;
    double SightRadius = 700.0;
    double HearingRadius = 1500.0;
    double AttackDamage = 20.0;
    double BarricadeDamage = 25.0;
    double SanityAuraRadius = 650.0;
    double SanityDrainPerSec = 3.5;
    double WardRepelRadius = 350.0;
    std::string Weakness;
};

struct BiomeDef
{
    std::string Id;
    std::string Name;
    bool bMilestoneActive = false;
    bool bShelterCapable = false;
    bool bShiftsAtNight = true;
    double FogDensity = 0.02;
    Vec3 AmbientTint{0.2, 0.2, 0.25};
};

struct PlacedStructureRecord
{
    std::string StructureId;
    StructureType Type = StructureType::TimberBarricade;
    std::string RoomId;
    std::string DoorId;
    Vec3 Position;
    double YawDegrees = 0.0;
    double CurrentHP = 100.0;
    double MaxHP = 100.0;
    bool bReinforced = false;
    bool bTriggered = false;
    double TrapCooldown = 0.0;
};

struct EnemySaveRecord
{
    EnemyKind Kind = EnemyKind::TheHollow;
    Vec3 Position;
    EnemyAIState State = EnemyAIState::Dormant;
};

struct PlayerVitals
{
    double Health = 100.0;
    double MaxHealth = 100.0;
    double Stamina = 100.0;
    double MaxStamina = 100.0;
    double Sanity = 100.0;
    double MaxSanity = 100.0;
    double Hunger = 90.0;
    double Fatigue = 10.0;
    double LanternFuel = 80.0;
    bool bLanternOn = true;
    bool bFlashlightOn = false;
};

struct SaveSnapshot
{
    int32_t SchemaVersion = 1;
    int32_t DayNumber = 1;
    double HourOfDay = 8.0;
    int32_t NightsSurvived = 0;
    double TimeScale = 1.0;

    Vec3 PlayerPosition{0.0, 0.0, 100.0};
    double PlayerYaw = 0.0;
    std::string CurrentRoomId = "grand_hall";
    PlayerVitals Vitals;

    std::vector<ItemStack> Inventory;
    std::vector<ItemStack> StorageStash;

    std::map<std::string, int32_t> SkillLevels;
    std::map<std::string, int32_t> SkillXP;

    std::vector<std::string> DiscoveredRooms;
    std::vector<std::string> CollectedDocuments;
    std::vector<std::string> DismantledPropIds;
    std::vector<std::string> LootedContainerIds;
    std::vector<PlacedStructureRecord> PlacedStructures;
    std::vector<EnemySaveRecord> Enemies;
};

std::string SkillTypeToString(SkillType Skill);
SkillType StringToSkillType(const std::string& Str);
std::string SkillDisplayName(SkillType Skill);
std::string StructureTypeToString(StructureType Type);
StructureType StringToStructureType(const std::string& Str);
std::string TimePhaseToString(TimePhase Phase);
std::string SanityStateToString(SanityState State);
std::string EnemyStateToString(EnemyAIState State);
std::string HallucinationToString(HallucinationType Type);
ResourceCategory StringToResourceCategory(const std::string& Str);

} // namespace ShatteredCore
