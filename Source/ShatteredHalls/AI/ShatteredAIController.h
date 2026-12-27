#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Perception/AIPerceptionTypes.h"
#include "ShatteredAIController.generated.h"

class UAIPerceptionComponent;
class UAISenseConfig_Sight;
class UAISenseConfig_Hearing;

UCLASS()
class SHATTEREDHALLS_API AShatteredAIController : public AAIController
{
    GENERATED_BODY()

public:
    AShatteredAIController();

    virtual void BeginPlay() override;

    bool CanCurrentlySeePlayer() const { return bSeesPlayer; }
    bool ConsumeHeardNoise(FVector& OutLocation, float& OutStrength);

protected:
    UPROPERTY(VisibleAnywhere, Category="AI")
    UAIPerceptionComponent* PerceptionComp;

    UPROPERTY(VisibleAnywhere, Category="AI")
    UAISenseConfig_Sight* SightConfig;

    UPROPERTY(VisibleAnywhere, Category="AI")
    UAISenseConfig_Hearing* HearingConfig;

private:
    bool bSeesPlayer = false;
    bool bHasPendingNoise = false;
    FVector PendingNoiseLocation = FVector::ZeroVector;
    float PendingNoiseStrength = 0.0f;

    UFUNCTION()
    void OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);
};
