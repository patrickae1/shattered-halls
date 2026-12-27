#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/InteractableInterface.h"
#include "CoreLogic/CoreTypes.h"
#include "DismantleablePropActor.generated.h"

class UStaticMeshComponent;

UCLASS()
class SHATTEREDHALLS_API ADismantleablePropActor : public AActor, public IInteractableInterface
{
    GENERATED_BODY()

public:
    ADismantleablePropActor();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Prop")
    FString PropId;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Prop")
    FString DisplayName = TEXT("Victorian Chair");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Prop")
    bool bDismantled = false;

    ShatteredCore::PropArchetype Archetype = ShatteredCore::PropArchetype::Chair;

    UPROPERTY(VisibleAnywhere, Category="Components")
    USceneComponent* Root;

    UPROPERTY(VisibleAnywhere, Category="Components")
    UStaticMeshComponent* PrimaryMesh;

    UPROPERTY(VisibleAnywhere, Category="Components")
    UStaticMeshComponent* SecondaryMesh;

    void InitializeProp(const FString& InId, const FString& InName, ShatteredCore::PropArchetype InArchetype, UMaterialInterface* MatWood, UMaterialInterface* MatAccent);

    virtual FString GetInteractPrompt(AActor* Interactor) const override;
    virtual float GetInteractDuration(AActor* Interactor) const override;
    virtual bool CanInteract(AActor* Interactor) const override;
    virtual void OnInteract(AActor* Interactor) override;

    void ApplyDismantledState();
};
