#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InteractionComponent.generated.h"

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class SHATTEREDHALLS_API UInteractionComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UInteractionComponent();

    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    void SetInteractHeld(bool bHeld);

    UFUNCTION(BlueprintPure, Category="Interact")
    FString GetCurrentPrompt() const { return CurrentPrompt; }

    UFUNCTION(BlueprintPure, Category="Interact")
    float GetHoldProgress() const { return HoldProgress; }

private:
    TWeakObjectPtr<AActor> FocusedActor;
    FString CurrentPrompt;
    bool bInteractHeld = false;
    float HoldElapsed = 0.0f;
    float HoldDuration = 0.0f;
    float HoldProgress = 0.0f;

    AActor* TraceForInteractable() const;
};
