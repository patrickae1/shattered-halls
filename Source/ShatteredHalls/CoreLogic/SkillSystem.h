#pragma once

#include "CoreLogic/CoreTypes.h"
#include <array>
#include <map>
#include <string>

namespace ShatteredCore
{

class SkillSystem
{
public:
    SkillSystem();

    void Reset();
    int32_t GetLevel(SkillType Skill) const;
    int32_t GetXP(SkillType Skill) const;
    int32_t GetXPForNextLevel(SkillType Skill) const;

    // Returns true if one or more levels were gained
    bool AddXP(SkillType Skill, int32_t Amount, int32_t* OutNewLevel = nullptr);

    double GetDismantleSpeedMultiplier() const;
    double GetBarricadeDurabilityMultiplier() const;
    double GetSanityRecoveryBonus() const;
    double GetNoiseReductionMultiplier() const;

    void ExportToMaps(std::map<std::string, int32_t>& OutLevels, std::map<std::string, int32_t>& OutXP) const;
    void ImportFromMaps(const std::map<std::string, int32_t>& InLevels, const std::map<std::string, int32_t>& InXP);

private:
    static constexpr size_t NumSkills = static_cast<size_t>(SkillType::Count);
    std::array<int32_t, NumSkills> Levels;
    std::array<int32_t, NumSkills> XP;
};

} // namespace ShatteredCore
