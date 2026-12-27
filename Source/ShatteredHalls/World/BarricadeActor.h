#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/InteractableInterface.h"
#include "BarricadeActor.generated.h"

class UStaticMeshComponent;

UCLASS()
class SHATTEREDHALLS_API ABarricadeActor : public AActor, public IInteractableInterface
{
    GENERATED_BODY()

public:
    ABarricadeActor();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Barricade")
    FString StructureId;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Barricade")
    FString DoorId;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Barricade")
    bool bReinforced = false;

    UPROPERTY(VisibleAnywhere, Category="Components")
    USceneComponent* Root;

    UPROPERTY(VisibleAnywhere, Category="Components")
    UStaticMeshComponent* Plank1;

    UPROPERTY(VisibleAnywhere, Category="Components")
    UStaticMeshComponent* Plank2;

    UPROPERTY(VisibleAnywhere, Category="Components")
    UStaticMeshComponent* Plank3;

    void InitializeBarricade(const FString& InStructureId, const FString& InDoorId, bool bInReinforced, float InMaxHP, float InCurrentHP);
    void ApplyDamageFromEnemy(float DamageAmount);
    float GetCurrentHP() const { return CurrentHP; }
    float GetMaxHP() const { return MaxHP; }
    bool IsDestroyed() const { return bDestroyed; }

    virtual FString GetInteractPrompt(AActor* Interactor) const override;
    virtual bool CanInteract(AActor* Interactor) const override;
    virtual void OnInteract(AActor* Interactor) override;

private:
    float CurrentHP = 120.0f;
    float MaxHP = 120.0f;
    bool bDestroyed = false;
};
