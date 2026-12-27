#include "CoreLogic/CoreTypes.h"

#include <algorithm>
#include <cctype>

namespace ShatteredCore
{

namespace
{
std::string ToLower(std::string S)
{
    std::transform(S.begin(), S.end(), S.begin(), [](unsigned char C) { return static_cast<char>(std::tolower(C)); });
    return S;
}
} // namespace

std::string SkillTypeToString(SkillType Skill)
{
    switch (Skill)
    {
        case SkillType::Carpentry: return "carpentry";
        case SkillType::Engineering: return "engineering";
        case SkillType::Cooking: return "cooking";
        case SkillType::Survival: return "survival";
        case SkillType::Investigation: return "investigation";
        case SkillType::OccultKnowledge: return "occult";
        case SkillType::Combat: return "combat";
        case SkillType::MentalResilience: return "mental_resilience";
        case SkillType::Exploration: return "exploration";
        default: return "survival";
    }
}

SkillType StringToSkillType(const std::string& Str)
{
    const std::string L = ToLower(Str);
    if (L == "carpentry") return SkillType::Carpentry;
    if (L == "engineering") return SkillType::Engineering;
    if (L == "cooking") return SkillType::Cooking;
    if (L == "survival") return SkillType::Survival;
    if (L == "investigation") return SkillType::Investigation;
    if (L == "occult" || L == "occult_knowledge") return SkillType::OccultKnowledge;
    if (L == "combat") return SkillType::Combat;
    if (L == "mental_resilience" || L == "resilience") return SkillType::MentalResilience;
    if (L == "exploration") return SkillType::Exploration;
    return SkillType::Survival;
}

std::string SkillDisplayName(SkillType Skill)
{
    switch (Skill)
    {
        case SkillType::Carpentry: return "Carpentry";
        case SkillType::Engineering: return "Engineering";
        case SkillType::Cooking: return "Cooking";
        case SkillType::Survival: return "Survival";
        case SkillType::Investigation: return "Investigation";
        case SkillType::OccultKnowledge: return "Occult Knowledge";
        case SkillType::Combat: return "Combat";
        case SkillType::MentalResilience: return "Mental Resilience";
        case SkillType::Exploration: return "Exploration";
        default: return "Survival";
    }
}

std::string StructureTypeToString(StructureType Type)
{
    switch (Type)
    {
        case StructureType::TimberBarricade: return "timber_barricade";
        case StructureType::ReinforcedBarricade: return "reinforced_barricade";
        case StructureType::ShelterBed: return "shelter_bed";
        case StructureType::Workbench: return "workbench";
        case StructureType::StorageChest: return "storage_chest";
        case StructureType::CookingStation: return "cooking_station";
        case StructureType::StandingLamp: return "standing_lamp";
        case StructureType::ProtectiveWard: return "protective_ward";
        case StructureType::SnareTrap: return "snare_trap";
        default: return "timber_barricade";
    }
}

StructureType StringToStructureType(const std::string& Str)
{
    const std::string L = ToLower(Str);
    if (L == "timber_barricade") return StructureType::TimberBarricade;
    if (L == "reinforced_barricade") return StructureType::ReinforcedBarricade;
    if (L == "shelter_bed") return StructureType::ShelterBed;
    if (L == "workbench") return StructureType::Workbench;
    if (L == "storage_chest") return StructureType::StorageChest;
    if (L == "cooking_station") return StructureType::CookingStation;
    if (L == "standing_lamp") return StructureType::StandingLamp;
    if (L == "protective_ward") return StructureType::ProtectiveWard;
    if (L == "snare_trap") return StructureType::SnareTrap;
    return StructureType::TimberBarricade;
}

std::string TimePhaseToString(TimePhase Phase)
{
    switch (Phase)
    {
        case TimePhase::Dawn: return "DAWN";
        case TimePhase::Day: return "DAYTIME";
        case TimePhase::Dusk: return "DUSK FALLING";
        case TimePhase::Night: return "NIGHT";
        case TimePhase::WitchingHour: return "WITCHING HOUR (00:00-03:00)";
        default: return "DAYTIME";
    }
}

std::string SanityStateToString(SanityState State)
{
    switch (State)
    {
        case SanityState::Lucid: return "Lucid";
        case SanityState::Unsettled: return "Unsettled";
        case SanityState::Frayed: return "Frayed";
        case SanityState::Fractured: return "Fractured";
        default: return "Lucid";
    }
}

std::string EnemyStateToString(EnemyAIState State)
{
    switch (State)
    {
        case EnemyAIState::Dormant: return "Dormant";
        case EnemyAIState::Patrol: return "Patrol";
        case EnemyAIState::InvestigateSound: return "Investigating Sound";
        case EnemyAIState::Stalk: return "Stalking";
        case EnemyAIState::FrozenObserved: return "Frozen (Observed)";
        case EnemyAIState::Hunt: return "Hunting";
        case EnemyAIState::AttackBarricade: return "Breaching Barricade";
        case EnemyAIState::WardRepelled: return "Repelled by Ward";
        case EnemyAIState::Trapped: return "Ensnared";
        default: return "Dormant";
    }
}

std::string HallucinationToString(HallucinationType Type)
{
    switch (Type)
    {
        case HallucinationType::Whispers: return "Whispers behind the wallpaper";
        case HallucinationType::FalseFootsteps: return "Footsteps on the ceiling";
        case HallucinationType::MovingPainting: return "A portrait shifts quietly";
        case HallucinationType::PeripheralApparition: return "A silhouette lingers at the edge of sight";
        case HallucinationType::DistantKnocking: return "Three hollow knocks down the hall";
        case HallucinationType::FurnitureShift: return "A chair drags softly in another room";
        default: return "";
    }
}

ResourceCategory StringToResourceCategory(const std::string& Str)
{
    const std::string L = ToLower(Str);
    if (L == "wood") return ResourceCategory::Wood;
    if (L == "metal") return ResourceCategory::Metal;
    if (L == "cloth") return ResourceCategory::Cloth;
    if (L == "glass") return ResourceCategory::Glass;
    if (L == "leather") return ResourceCategory::Leather;
    if (L == "wax") return ResourceCategory::Wax;
    if (L == "electrical") return ResourceCategory::Electrical;
    if (L == "chemicals") return ResourceCategory::Chemicals;
    if (L == "food") return ResourceCategory::Food;
    if (L == "ectoplasm") return ResourceCategory::Ectoplasm;
    if (L == "cursed_fragment") return ResourceCategory::CursedFragment;
    if (L == "arcane_crystal") return ResourceCategory::ArcaneCrystal;
    return ResourceCategory::Wood;
}

} // namespace ShatteredCore
