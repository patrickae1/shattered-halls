#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CoreLogic/ShelterBuildSystem.h"
#include "BuildPlacementComponent.generated.h"

class APlacedStructureActor;
class ABarricadeActor;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class SHATTEREDHALLS_API UBuildPlacementComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UBuildPlacementComponent();

    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    UFUNCTION(BlueprintCallable, Category="Build")
    void ToggleBuildMode();

    UFUNCTION(BlueprintPure, Category="Build")
    bool IsBuildModeActive() const { return bBuildModeActive; }

    UFUNCTION(BlueprintCallable, Category="Build")
    void CycleSelectedBuildItem(int32 Direction);

    UFUNCTION(BlueprintCallable, Category="Build")
    void RotatePreview(float DeltaYaw);

    UFUNCTION(BlueprintCallable, Category="Build")
    void ToggleGridSnap();

    UFUNCTION(BlueprintPure, Category="Build")
    bool IsGridSnapEnabled() const { return bGridSnap; }

    UFUNCTION(BlueprintPure, Category="Build")
    FString GetSelectedBuildItemId() const;

    UFUNCTION(BlueprintCallable, Category="Build")
    bool ConfirmPlacement();

    void RestoreStructuresFromRecords(const std::vector<ShatteredCore::PlacedStructureRecord>& Records);

    const ShatteredCore::ShelterBuildSystem& GetCoreSystem() const { return BuildSystem; }
    ShatteredCore::ShelterBuildSystem& GetMutableCoreSystem() { return BuildSystem; }

private:
    ShatteredCore::ShelterBuildSystem BuildSystem;
    bool bBuildModeActive = false;
    bool bGridSnap = true;
    float PreviewYaw = 0.0f;
    int32 SelectedIndex = 0;

    UPROPERTY()
    TArray<FString> BuildPalette;

    UPROPERTY()
    TObjectPtr<AActor> PreviewActor;

    void SpawnStructureActor(const ShatteredCore::PlacedStructureRecord& Rec);
};
