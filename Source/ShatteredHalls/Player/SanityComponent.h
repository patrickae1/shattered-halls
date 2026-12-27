#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CoreLogic/SanitySystem.h"
#include "SanityComponent.generated.h"

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class SHATTEREDHALLS_API USanityComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    USanityComponent();

    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    void SetShelterContext(bool bInside, float ComfortScore);
    bool IsInsideShelter() const { return bInShelter; }
    float GetShelterComfort() const { return CurrentShelterComfort; }

    FString GetSanityStateLabel() const;
    const ShatteredCore::SanitySystem& GetCoreSystem() const { return System; }
    ShatteredCore::SanitySystem& GetMutableCoreSystem() { return System; }

private:
    ShatteredCore::SanitySystem System;
    bool bInShelter = false;
    float CurrentShelterComfort = 0.0f;

    void ApplyPostProcessFeedback();
    void TriggerHallucination(ShatteredCore::HallucinationType Type);
};
