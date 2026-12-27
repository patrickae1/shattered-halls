#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/InteractableInterface.h"
#include "ManorDoorActor.generated.h"

class UStaticMeshComponent;
class ABarricadeActor;

UCLASS()
class SHATTEREDHALLS_API AManorDoorActor : public AActor, public IInteractableInterface
{
    GENERATED_BODY()

public:
    AManorDoorActor();

    virtual void Tick(float DeltaTime) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Door")
    FString DoorId;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Door")
    FString DisplayName = TEXT("Oak Door");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Door")
    bool bIsOpen = false;

    UPROPERTY(VisibleAnywhere, Category="Door")
    TObjectPtr<ABarricadeActor> ActiveBarricade;

    UPROPERTY(VisibleAnywhere, Category="Components")
    USceneComponent* Root;

    UPROPERTY(VisibleAnywhere, Category="Components")
    USceneComponent* Hinge;

    UPROPERTY(VisibleAnywhere, Category="Components")
    UStaticMeshComponent* DoorPanel;

    UPROPERTY(VisibleAnywhere, Category="Components")
    UStaticMeshComponent* HandleMesh;

    void InitializeDoor(const FString& InId, const FString& InName, UMaterialInterface* MatWood, UMaterialInterface* MatBrass);
    bool IsBarricaded() const;

    virtual FString GetInteractPrompt(AActor* Interactor) const override;
    virtual bool CanInteract(AActor* Interactor) const override;
    virtual void OnInteract(AActor* Interactor) override;

private:
    float CurrentYaw = 0.0f;
    float TargetYaw = 0.0f;
};
