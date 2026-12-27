#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CoreLogic/CoreTypes.h"
#include "World/SearchableContainerActor.h"
#include "ManorBuilderActor.generated.h"

class UStaticMesh;
class UMaterialInterface;
class UMaterialInstanceDynamic;

UCLASS()
class SHATTEREDHALLS_API AManorBuilderActor : public AActor
{
    GENERATED_BODY()

public:
    AManorBuilderActor();

protected:
    virtual void BeginPlay() override;

public:
    void BuildVerticalSliceManor();

private:
    UPROPERTY()
    TObjectPtr<UStaticMesh> CubeMesh;

    UPROPERTY()
    TObjectPtr<UStaticMesh> CylinderMesh;

    UPROPERTY()
    TMap<FName, TObjectPtr<UMaterialInterface>> Materials;

    bool bBuilt = false;

    void InitMaterials();
    UMaterialInterface* GetMat(const FName& Key, const FLinearColor& FallbackColor);
    AActor* SpawnBox(const FVector& Center, const FVector& SizeCm, const FName& MatKey, const FRotator& Rot = FRotator::ZeroRotator, bool bCollide = true);
    void SpawnRoomShell(const FVector& Origin, const FVector& Size, const FName& FloorMat, const FName& WallMat, const FName& CeilMat, bool bWainscot = true);
    void SpawnStaircase(const FVector& StartPos, const FVector& EndPos, int32 Steps, float Width, const FName& MatKey);
    void SpawnCandleLight(const FVector& Pos, const FLinearColor& Color, float Intensity, float Radius, bool bShelterSafe = false);
    void SpawnDoorway(const FString& DoorId, const FString& DoorName, const FVector& Pos, float Yaw);
    void SpawnProp(const FString& PropId, const FString& Name, ShatteredCore::PropArchetype Archetype, const FVector& Pos, float Yaw, const FName& WoodMat, const FName& AccentMat, bool bRegisterPainting = false, bool bShelterTag = false);
    void SpawnContainer(const FString& Id, const FString& Name, const FVector& Pos, float Yaw, const TArray<FContainerLootEntry>& Loot);
    void SpawnDoc(const FString& DocId, const FString& Title, const FVector& Pos, float Yaw);
    void EnsureAtmosphereActors();
    void EnsureRoomVolumes();
};
