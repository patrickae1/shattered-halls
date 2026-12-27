#pragma once

#include "CoreLogic/CoreTypes.h"
#include <string>
#include <vector>
#include <map>

namespace ShatteredCore
{

class DataCatalog
{
public:
    DataCatalog();

    bool LoadFromDirectory(const std::string& DataDir, std::string& OutError);
    void PopulateBuiltInFallbacks();

    const ItemDef* FindItem(const std::string& Id) const;
    const RecipeDef* FindRecipe(const std::string& Id) const;
    const LoreDocumentDef* FindDocument(const std::string& Id) const;
    const EnemyDef* FindEnemy(const std::string& Id) const;
    const BiomeDef* FindBiome(const std::string& Id) const;

    const std::vector<ItemDef>& GetItems() const { return Items; }
    const std::vector<RecipeDef>& GetRecipes() const { return Recipes; }
    const std::vector<LoreDocumentDef>& GetDocuments() const { return Documents; }
    const std::vector<EnemyDef>& GetEnemies() const { return Enemies; }
    const std::vector<BiomeDef>& GetBiomes() const { return Biomes; }

    bool LoadItemsJson(const std::string& JsonText, std::string& OutError);
    bool LoadRecipesJson(const std::string& JsonText, std::string& OutError);
    bool LoadDocumentsJson(const std::string& JsonText, std::string& OutError);
    bool LoadEnemiesJson(const std::string& JsonText, std::string& OutError);
    bool LoadBiomesJson(const std::string& JsonText, std::string& OutError);

private:
    std::vector<ItemDef> Items;
    std::vector<RecipeDef> Recipes;
    std::vector<LoreDocumentDef> Documents;
    std::vector<EnemyDef> Enemies;
    std::vector<BiomeDef> Biomes;

    std::map<std::string, size_t> ItemIndex;
    std::map<std::string, size_t> RecipeIndex;
    std::map<std::string, size_t> DocIndex;
    std::map<std::string, size_t> EnemyIndex;
    std::map<std::string, size_t> BiomeIndex;

    void RebuildIndices();
};

} // namespace ShatteredCore
