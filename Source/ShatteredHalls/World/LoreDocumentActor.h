#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/InteractableInterface.h"
#include "LoreDocumentActor.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;

UCLASS()
class SHATTEREDHALLS_API ALoreDocumentActor : public AActor, public IInteractableInterface
{
    GENERATED_BODY()

public:
    ALoreDocumentActor();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lore")
    FString DocumentId;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lore")
    FString Title = TEXT("Torn Letter");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lore")
    bool bCollected = false;

    UPROPERTY(VisibleAnywhere, Category="Components")
    UStaticMeshComponent* ParchmentMesh;

    UPROPERTY(VisibleAnywhere, Category="Components")
    UPointLightComponent* GlintLight;

    void InitializeDocument(const FString& InDocId, const FString& InTitle, UMaterialInterface* MatPaper);

    virtual FString GetInteractPrompt(AActor* Interactor) const override;
    virtual bool CanInteract(AActor* Interactor) const override;
    virtual void OnInteract(AActor* Interactor) override;

    void ApplyCollectedState();
};
