#include "CoreLogic/SkillSystem.h"
#include <algorithm>

namespace ShatteredCore
{

SkillSystem::SkillSystem()
{
    Reset();
}

void SkillSystem::Reset()
{
    Levels.fill(1);
    XP.fill(0);
}

int32_t SkillSystem::GetLevel(SkillType Skill) const
{
    const size_t Idx = static_cast<size_t>(Skill);
    return Idx < NumSkills ? Levels[Idx] : 1;
}

int32_t SkillSystem::GetXP(SkillType Skill) const
{
    const size_t Idx = static_cast<size_t>(Skill);
    return Idx < NumSkills ? XP[Idx] : 0;
}

int32_t SkillSystem::GetXPForNextLevel(SkillType Skill) const
{
    return 100 * GetLevel(Skill);
}

bool SkillSystem::AddXP(SkillType Skill, int32_t Amount, int32_t* OutNewLevel)
{
    const size_t Idx = static_cast<size_t>(Skill);
    if (Idx >= NumSkills || Amount <= 0) return false;

    XP[Idx] += Amount;
    bool bLeveledUp = false;
    while (Levels[Idx] < 10 && XP[Idx] >= 100 * Levels[Idx])
    {
        XP[Idx] -= 100 * Levels[Idx];
        ++Levels[Idx];
        bLeveledUp = true;
    }
    if (OutNewLevel) *OutNewLevel = Levels[Idx];
    return bLeveledUp;
}

double SkillSystem::GetDismantleSpeedMultiplier() const
{
    const int32_t Carp = GetLevel(SkillType::Carpentry);
    const int32_t Eng = GetLevel(SkillType::Engineering);
    return 1.0 + 0.08 * (Carp - 1) + 0.05 * (Eng - 1);
}

double SkillSystem::GetBarricadeDurabilityMultiplier() const
{
    return 1.0 + 0.15 * (GetLevel(SkillType::Carpentry) - 1);
}

double SkillSystem::GetSanityRecoveryBonus() const
{
    return 1.0 + 0.12 * (GetLevel(SkillType::MentalResilience) - 1);
}

double SkillSystem::GetNoiseReductionMultiplier() const
{
    return std::max(0.55, 1.0 - 0.06 * (GetLevel(SkillType::Survival) - 1));
}

void SkillSystem::ExportToMaps(std::map<std::string, int32_t>& OutLevels, std::map<std::string, int32_t>& OutXP) const
{
    OutLevels.clear();
    OutXP.clear();
    for (size_t I = 0; I < NumSkills; ++I)
    {
        const std::string Key = SkillTypeToString(static_cast<SkillType>(I));
        OutLevels[Key] = Levels[I];
        OutXP[Key] = XP[I];
    }
}

void SkillSystem::ImportFromMaps(const std::map<std::string, int32_t>& InLevels, const std::map<std::string, int32_t>& InXP)
{
    Reset();
    for (const auto& P : InLevels)
    {
        const size_t Idx = static_cast<size_t>(StringToSkillType(P.first));
        if (Idx < NumSkills) Levels[Idx] = std::clamp(P.second, 1, 10);
    }
    for (const auto& P : InXP)
    {
        const size_t Idx = static_cast<size_t>(StringToSkillType(P.first));
        if (Idx < NumSkills) XP[Idx] = std::max(0, P.second);
    }
}

} // namespace ShatteredCore
