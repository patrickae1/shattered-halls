#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "InteractableInterface.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UInteractableInterface : public UInterface
{
    GENERATED_BODY()
};

class SHATTEREDHALLS_API IInteractableInterface
{
    GENERATED_BODY()

public:
    virtual FString GetInteractPrompt(AActor* Interactor) const = 0;
    virtual float GetInteractDuration(AActor* Interactor) const { return 0.0f; }
    virtual bool CanInteract(AActor* Interactor) const { return true; }
    virtual void OnInteract(AActor* Interactor) = 0;
};
