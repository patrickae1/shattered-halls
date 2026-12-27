#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CoreLogic/InventoryCraftingSystem.h"
#include "InventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryChanged);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class SHATTEREDHALLS_API UInventoryComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UInventoryComponent();

    UPROPERTY(BlueprintAssignable, Category="Inventory")
    FOnInventoryChanged OnInventoryChanged;

    UFUNCTION(BlueprintCallable, Category="Inventory")
    int32 AddItem(const FString& ItemId, int32 Count);

    UFUNCTION(BlueprintCallable, Category="Inventory")
    bool RemoveItem(const FString& ItemId, int32 Count);

    UFUNCTION(BlueprintPure, Category="Inventory")
    int32 GetItemCount(const FString& ItemId) const;

    UFUNCTION(BlueprintCallable, Category="Inventory")
    bool UseItem(const FString& ItemId, FString& OutMessage);

    UFUNCTION(BlueprintPure, Category="Inventory")
    float GetCursedSanityDrainRate() const;

    void BroadcastInventoryChanged() { OnInventoryChanged.Broadcast(); }

    const ShatteredCore::InventoryCraftingSystem& GetCoreSystem() const { return System; }
    ShatteredCore::InventoryCraftingSystem& GetMutableCoreSystem() { return System; }

    const std::vector<ShatteredCore::ItemStack>& GetStorageStash() const { return StorageStash; }
    void SetStorageStash(const std::vector<ShatteredCore::ItemStack>& InStash) { StorageStash = InStash; }

protected:
    virtual void BeginPlay() override;

private:
    ShatteredCore::InventoryCraftingSystem System;
    std::vector<ShatteredCore::ItemStack> StorageStash;

    const ShatteredCore::DataCatalog& GetCatalog() const;
};
