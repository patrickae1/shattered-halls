#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/InteractableInterface.h"
#include "CoreLogic/CoreTypes.h"
#include "PlacedStructureActor.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;

UCLASS()
class SHATTEREDHALLS_API APlacedStructureActor : public AActor, public IInteractableInterface
{
    GENERATED_BODY()

public:
    APlacedStructureActor();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Structure")
    FString StructureId;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Structure")
    FString RoomId;

    ShatteredCore::StructureType StructureType = ShatteredCore::StructureType::Workbench;

    UPROPERTY(VisibleAnywhere, Category="Components")
    USceneComponent* Root;

    UPROPERTY(VisibleAnywhere, Category="Components")
    UStaticMeshComponent* BaseMesh;

    UPROPERTY(VisibleAnywhere, Category="Components")
    UStaticMeshComponent* DetailMesh;

    UPROPERTY(VisibleAnywhere, Category="Components")
    UPointLightComponent* StructureLight;

    void InitializeStructure(const FString& InId, const FString& InRoomId, ShatteredCore::StructureType InType);

    virtual FString GetInteractPrompt(AActor* Interactor) const override;
    virtual bool CanInteract(AActor* Interactor) const override;
    virtual void OnInteract(AActor* Interactor) override;
};
