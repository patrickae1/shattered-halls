#include "CoreLogic/InventoryCraftingSystem.h"
#include <algorithm>

namespace ShatteredCore
{

InventoryCraftingSystem::InventoryCraftingSystem(int32_t InMaxSlots)
    : MaxSlots(InMaxSlots)
{
}

void InventoryCraftingSystem::Clear()
{
    Slots.clear();
}

int32_t InventoryCraftingSystem::AddItem(const std::string& ItemId, int32_t Count, const DataCatalog& Catalog)
{
    if (ItemId.empty() || Count <= 0) return 0;
    const ItemDef* Def = Catalog.FindItem(ItemId);
    const int32_t MaxStack = Def ? std::max(1, Def->MaxStack) : 50;

    int32_t Remaining = Count;
    for (ItemStack& Stack : Slots)
    {
        if (Stack.ItemId == ItemId && Stack.Count < MaxStack)
        {
            const int32_t Space = MaxStack - Stack.Count;
            const int32_t Add = std::min(Space, Remaining);
            Stack.Count += Add;
            Remaining -= Add;
            if (Remaining == 0) return Count;
        }
    }

    while (Remaining > 0 && static_cast<int32_t>(Slots.size()) < MaxSlots)
    {
        const int32_t Add = std::min(MaxStack, Remaining);
        Slots.push_back({ItemId, Add});
        Remaining -= Add;
    }

    return Count - Remaining;
}

bool InventoryCraftingSystem::RemoveItem(const std::string& ItemId, int32_t Count)
{
    if (Count <= 0) return true;
    if (GetItemCount(ItemId) < Count) return false;

    int32_t Remaining = Count;
    for (auto It = Slots.begin(); It != Slots.end() && Remaining > 0;)
    {
        if (It->ItemId == ItemId)
        {
            const int32_t Take = std::min(It->Count, Remaining);
            It->Count -= Take;
            Remaining -= Take;
            if (It->Count <= 0)
            {
                It = Slots.erase(It);
                continue;
            }
        }
        ++It;
    }
    return Remaining == 0;
}

int32_t InventoryCraftingSystem::GetItemCount(const std::string& ItemId) const
{
    int32_t Total = 0;
    for (const ItemStack& S : Slots)
    {
        if (S.ItemId == ItemId) Total += S.Count;
    }
    return Total;
}

bool InventoryCraftingSystem::HasItem(const std::string& ItemId, int32_t Count) const
{
    return GetItemCount(ItemId) >= Count;
}

void InventoryCraftingSystem::SetSlots(const std::vector<ItemStack>& InSlots)
{
    Slots.clear();
    for (const ItemStack& S : InSlots)
    {
        if (!S.ItemId.empty() && S.Count > 0 && static_cast<int32_t>(Slots.size()) < MaxSlots)
        {
            Slots.push_back(S);
        }
    }
}

double InventoryCraftingSystem::ComputeCursedSanityDrainRate(const DataCatalog& Catalog) const
{
    double Rate = 0.0;
    for (const ItemStack& S : Slots)
    {
        if (const ItemDef* Def = Catalog.FindItem(S.ItemId))
        {
            if (Def->CursedDrainRate > 0.0)
            {
                Rate += Def->CursedDrainRate * S.Count;
            }
        }
    }
    return Rate;
}

UseItemResult InventoryCraftingSystem::UseItem(const std::string& ItemId, const DataCatalog& Catalog)
{
    UseItemResult Res;
    const ItemDef* Def = Catalog.FindItem(ItemId);
    if (!Def || !Def->bUsable || !HasItem(ItemId, 1))
    {
        Res.Message = "Item cannot be used.";
        return Res;
    }

    const bool bKeepReusable = (ItemId == "brass_lantern" || ItemId == "flashlight" || ItemId == "emf_detector" || ItemId == "heirloom_locket");
    if (!bKeepReusable)
    {
        RemoveItem(ItemId, 1);
    }

    Res.bConsumed = true;
    Res.SanityDelta = Def->SanityDelta;
    Res.HealthDelta = Def->HealthDelta;
    Res.HungerDelta = Def->HungerDelta;
    Res.FuelValue = Def->FuelValue;
    Res.Message = "Used " + Def->Name + ".";
    return Res;
}

bool InventoryCraftingSystem::CanCraft(const RecipeDef& Recipe, const SkillSystem& Skills, bool bNearWorkbench, bool bNearCookingStation, std::string* OutReason) const
{
    if (Recipe.StationRequired == "workbench" && !bNearWorkbench)
    {
        if (OutReason) *OutReason = "Requires Carpentry Workbench nearby.";
        return false;
    }
    if (Recipe.StationRequired == "cooking" && !bNearCookingStation)
    {
        if (OutReason) *OutReason = "Requires Camp Stove nearby.";
        return false;
    }
    if (Skills.GetLevel(Recipe.SkillRequired) < Recipe.SkillLevel)
    {
        if (OutReason)
        {
            *OutReason = "Requires " + SkillDisplayName(Recipe.SkillRequired) + " Lv." + std::to_string(Recipe.SkillLevel) + ".";
        }
        return false;
    }
    for (const IngredientReq& Req : Recipe.Ingredients)
    {
        if (!HasItem(Req.ItemId, Req.Count))
        {
            if (OutReason) *OutReason = "Missing material: " + Req.ItemId + " (need " + std::to_string(Req.Count) + ").";
            return false;
        }
    }
    return true;
}

CraftResult InventoryCraftingSystem::Craft(const std::string& RecipeId, const DataCatalog& Catalog, SkillSystem& Skills, bool bNearWorkbench, bool bNearCookingStation)
{
    CraftResult Res;
    const RecipeDef* Recipe = Catalog.FindRecipe(RecipeId);
    if (!Recipe)
    {
        Res.Reason = "Unknown recipe.";
        return Res;
    }

    if (!CanCraft(*Recipe, Skills, bNearWorkbench, bNearCookingStation, &Res.Reason))
    {
        return Res;
    }

    for (const IngredientReq& Req : Recipe->Ingredients)
    {
        RemoveItem(Req.ItemId, Req.Count);
    }

    const int32_t Added = AddItem(Recipe->OutputItemId, Recipe->OutputCount, Catalog);
    if (Added < Recipe->OutputCount)
    {
        // Refund ingredients if inventory is full
        for (const IngredientReq& Req : Recipe->Ingredients)
        {
            AddItem(Req.ItemId, Req.Count, Catalog);
        }
        Res.Reason = "Inventory full.";
        return Res;
    }

    Res.bSuccess = true;
    Res.OutputItemId = Recipe->OutputItemId;
    Res.OutputCount = Recipe->OutputCount;
    Res.XpSkill = Recipe->SkillRequired;
    Res.XpReward = Recipe->XpReward;
    Res.bLeveledUp = Skills.AddXP(Recipe->SkillRequired, Recipe->XpReward);
    Res.Reason = "Crafted " + Recipe->Name + ".";
    return Res;
}

DismantleResult InventoryCraftingSystem::ComputeDismantle(PropArchetype Archetype, bool bHasCrowbar, const SkillSystem& Skills)
{
    DismantleResult Res;
    double BaseDuration = 2.0;
    double BaseNoise = 950.0;

    switch (Archetype)
    {
        case PropArchetype::Chair:
            Res.Yields = {{"wood", 2}, {"cloth", 1}};
            BaseDuration = 1.6;
            BaseNoise = 850.0;
            Res.XpSkill = SkillType::Carpentry;
            Res.XpReward = 22;
            break;
        case PropArchetype::Table:
            Res.Yields = {{"wood", 4}, {"metal", 1}};
            BaseDuration = 2.3;
            BaseNoise = 1150.0;
            Res.XpSkill = SkillType::Carpentry;
            Res.XpReward = 30;
            break;
        case PropArchetype::Cabinet:
            Res.Yields = {{"wood", 3}, {"metal", 2}, {"glass", 1}};
            BaseDuration = 2.4;
            BaseNoise = 1200.0;
            Res.XpSkill = SkillType::Carpentry;
            Res.XpReward = 32;
            break;
        case PropArchetype::Bookshelf:
            Res.Yields = {{"wood", 5}, {"leather", 2}};
            BaseDuration = 2.8;
            BaseNoise = 1300.0;
            Res.XpSkill = SkillType::Carpentry;
            Res.XpReward = 36;
            break;
        case PropArchetype::Curtain:
            Res.Yields = {{"cloth", 3}, {"wood", 1}};
            BaseDuration = 1.3;
            BaseNoise = 450.0;
            Res.XpSkill = SkillType::Survival;
            Res.XpReward = 18;
            break;
        case PropArchetype::Clock:
            Res.Yields = {{"wood", 2}, {"metal", 3}, {"electrical", 2}, {"glass", 1}};
            BaseDuration = 2.6;
            BaseNoise = 1250.0;
            Res.XpSkill = SkillType::Engineering;
            Res.XpReward = 40;
            break;
        case PropArchetype::Lamp:
            Res.Yields = {{"metal", 1}, {"glass", 2}, {"wax", 2}, {"electrical", 1}};
            BaseDuration = 1.6;
            BaseNoise = 700.0;
            Res.XpSkill = SkillType::Engineering;
            Res.XpReward = 26;
            break;
        case PropArchetype::Bed:
            Res.Yields = {{"wood", 4}, {"cloth", 4}, {"leather", 1}};
            BaseDuration = 2.8;
            BaseNoise = 1100.0;
            Res.XpSkill = SkillType::Carpentry;
            Res.XpReward = 34;
            break;
        case PropArchetype::Painting:
            Res.Yields = {{"wood", 2}, {"cloth", 2}, {"leather", 1}};
            BaseDuration = 1.5;
            BaseNoise = 550.0;
            Res.XpSkill = SkillType::Investigation;
            Res.XpReward = 25;
            break;
        case PropArchetype::BrokenMachinery:
            Res.Yields = {{"metal", 4}, {"electrical", 3}, {"chemicals", 2}};
            BaseDuration = 3.0;
            BaseNoise = 1450.0;
            Res.XpSkill = SkillType::Engineering;
            Res.XpReward = 48;
            break;
        case PropArchetype::SupernaturalArtifact:
            Res.Yields = {{"ectoplasm", 2}, {"arcane_crystal", 2}, {"cursed_fragment", 1}};
            BaseDuration = 2.5;
            BaseNoise = 1050.0;
            Res.XpSkill = SkillType::OccultKnowledge;
            Res.XpReward = 55;
            break;
    }

    const double ToolSpeed = bHasCrowbar ? 1.45 : 1.0;
    Res.DurationSeconds = std::max(0.5, BaseDuration / (ToolSpeed * Skills.GetDismantleSpeedMultiplier()));
    Res.NoiseRadius = BaseNoise * Skills.GetNoiseReductionMultiplier();
    return Res;
}

} // namespace ShatteredCore
