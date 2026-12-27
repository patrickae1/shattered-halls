#pragma once

#include "CoreLogic/CoreTypes.h"
#include "CoreLogic/DataCatalog.h"
#include "CoreLogic/SkillSystem.h"
#include <string>
#include <vector>

namespace ShatteredCore
{

struct DismantleResult
{
    std::vector<ItemStack> Yields;
    double DurationSeconds = 2.0;
    double NoiseRadius = 900.0;
    SkillType XpSkill = SkillType::Carpentry;
    int32_t XpReward = 20;
};

struct CraftResult
{
    bool bSuccess = false;
    std::string Reason;
    std::string OutputItemId;
    int32_t OutputCount = 0;
    SkillType XpSkill = SkillType::Survival;
    int32_t XpReward = 0;
    bool bLeveledUp = false;
};

struct UseItemResult
{
    bool bConsumed = false;
    double SanityDelta = 0.0;
    double HealthDelta = 0.0;
    double HungerDelta = 0.0;
    double FuelValue = 0.0;
    std::string Message;
};

class InventoryCraftingSystem
{
public:
    explicit InventoryCraftingSystem(int32_t InMaxSlots = 24);

    void Clear();
    int32_t AddItem(const std::string& ItemId, int32_t Count, const DataCatalog& Catalog);
    bool RemoveItem(const std::string& ItemId, int32_t Count);
    int32_t GetItemCount(const std::string& ItemId) const;
    bool HasItem(const std::string& ItemId, int32_t Count = 1) const;

    const std::vector<ItemStack>& GetSlots() const { return Slots; }
    void SetSlots(const std::vector<ItemStack>& InSlots);

    double ComputeCursedSanityDrainRate(const DataCatalog& Catalog) const;
    bool HasTool(const std::string& ToolId) const { return HasItem(ToolId, 1); }

    UseItemResult UseItem(const std::string& ItemId, const DataCatalog& Catalog);

    bool CanCraft(const RecipeDef& Recipe, const SkillSystem& Skills, bool bNearWorkbench, bool bNearCookingStation, std::string* OutReason = nullptr) const;
    CraftResult Craft(const std::string& RecipeId, const DataCatalog& Catalog, SkillSystem& Skills, bool bNearWorkbench, bool bNearCookingStation);

    static DismantleResult ComputeDismantle(PropArchetype Archetype, bool bHasCrowbar, const SkillSystem& Skills);

private:
    int32_t MaxSlots = 24;
    std::vector<ItemStack> Slots;
};

} // namespace ShatteredCore
