#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CoreLogic/DataCatalog.h"
#include "MansionArchitectSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRoomDiscovered, FString, RoomDisplayName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMansionShifted, FString, ShiftSummary);

UCLASS()
class SHATTEREDHALLS_API UMansionArchitectSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    UPROPERTY(BlueprintAssignable, Category="Manor")
    FOnRoomDiscovered OnRoomDiscovered;

    UPROPERTY(BlueprintAssignable, Category="Manor")
    FOnMansionShifted OnMansionShifted;

    const ShatteredCore::DataCatalog& GetCatalog() const { return Catalog; }

    UFUNCTION(BlueprintCallable, Category="Manor")
    void RegisterRoomEntered(const FString& RoomId);

    UFUNCTION(BlueprintPure, Category="Manor")
    FString GetCurrentRoomId() const { return CurrentRoomId; }

    UFUNCTION(BlueprintPure, Category="Manor")
    FString GetCurrentRoomDisplayName() const;

    UFUNCTION(BlueprintCallable, Category="Manor")
    void SetRoomStabilized(const FString& RoomId, bool bStabilized);

    UFUNCTION(BlueprintCallable, Category="Manor")
    void PerformNightShiftMutation(int32 NightsSurvived);

    UFUNCTION(BlueprintCallable, Category="Manor")
    void RegisterShiftablePainting(AActor* PaintingActor);

    UFUNCTION(BlueprintCallable, Category="Manor")
    void TiltRandomPainting();

    const TArray<FString>& GetDiscoveredRooms() const { return DiscoveredRooms; }
    void SetDiscoveredRooms(const TArray<FString>& Rooms) { DiscoveredRooms = Rooms; }

    const TArray<FString>& GetCollectedDocuments() const { return CollectedDocuments; }
    void SetCollectedDocuments(const TArray<FString>& Docs) { CollectedDocuments = Docs; }
    void MarkDocumentCollected(const FString& DocId);
    bool IsDocumentCollected(const FString& DocId) const { return CollectedDocuments.Contains(DocId); }

    const TArray<FString>& GetDismantledProps() const { return DismantledPropIds; }
    void SetDismantledProps(const TArray<FString>& Props) { DismantledPropIds = Props; }
    void MarkPropDismantled(const FString& PropId) { DismantledPropIds.AddUnique(PropId); }
    bool IsPropDismantled(const FString& PropId) const { return DismantledPropIds.Contains(PropId); }

    const TArray<FString>& GetLootedContainers() const { return LootedContainerIds; }
    void SetLootedContainers(const TArray<FString>& Containers) { LootedContainerIds = Containers; }
    void MarkContainerLooted(const FString& ContainerId) { LootedContainerIds.AddUnique(ContainerId); }
    bool IsContainerLooted(const FString& ContainerId) const { return LootedContainerIds.Contains(ContainerId); }

private:
    ShatteredCore::DataCatalog Catalog;
    FString CurrentRoomId = TEXT("grand_hall");
    TArray<FString> DiscoveredRooms;
    TArray<FString> StabilizedRooms;
    TArray<FString> CollectedDocuments;
    TArray<FString> DismantledPropIds;
    TArray<FString> LootedContainerIds;
    TArray<TWeakObjectPtr<AActor>> ShiftablePaintings;
    int32 MutationCounter = 0;
};
