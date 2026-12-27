#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/InteractableInterface.h"
#include "SearchableContainerActor.generated.h"

class UStaticMeshComponent;

USTRUCT(BlueprintType)
struct FContainerLootEntry
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Loot")
    FString ItemId;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Loot")
    int32 Count = 1;
};

UCLASS()
class SHATTEREDHALLS_API ASearchableContainerActor : public AActor, public IInteractableInterface
{
    GENERATED_BODY()

public:
    ASearchableContainerActor();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
    FString ContainerId;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
    FString DisplayName = TEXT("Pantry Cabinet");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
    TArray<FContainerLootEntry> LootItems;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
    bool bLooted = false;

    UPROPERTY(VisibleAnywhere, Category="Components")
    UStaticMeshComponent* BodyMesh;

    UPROPERTY(VisibleAnywhere, Category="Components")
    UStaticMeshComponent* LidMesh;

    void InitializeContainer(const FString& InId, const FString& InName, const TArray<FContainerLootEntry>& InLoot, UMaterialInterface* MatMain, UMaterialInterface* MatTrim);

    virtual FString GetInteractPrompt(AActor* Interactor) const override;
    virtual bool CanInteract(AActor* Interactor) const override;
    virtual void OnInteract(AActor* Interactor) override;

    void ApplyLootedState();
};
