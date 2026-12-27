#include "AI/ShatteredAIController.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "Perception/AISense_Sight.h"
#include "Perception/AISense_Hearing.h"
#include "GameFramework/Character.h"

AShatteredAIController::AShatteredAIController()
{
    PerceptionComp = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("PerceptionComp"));
    SetPerceptionComponent(*PerceptionComp);

    SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
    SightConfig->SightRadius = 1100.0f;
    SightConfig->LoseSightRadius = 1400.0f;
    SightConfig->PeripheralVisionAngleDegrees = 68.0f;
    SightConfig->SetMaxAge(4.0f);
    SightConfig->DetectionByAffiliation.bDetectEnemies = true;
    SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
    SightConfig->DetectionByAffiliation.bDetectFriendlies = false;

    HearingConfig = CreateDefaultSubobject<UAISenseConfig_Hearing>(TEXT("HearingConfig"));
    HearingConfig->HearingRange = 1800.0f;
    HearingConfig->SetMaxAge(5.0f);
    HearingConfig->DetectionByAffiliation.bDetectEnemies = true;
    HearingConfig->DetectionByAffiliation.bDetectNeutrals = true;
    HearingConfig->DetectionByAffiliation.bDetectFriendlies = false;

    PerceptionComp->ConfigureSense(*SightConfig);
    PerceptionComp->ConfigureSense(*HearingConfig);
    PerceptionComp->SetDominantSense(SightConfig->GetSenseImplementation());
}

void AShatteredAIController::BeginPlay()
{
    Super::BeginPlay();
    if (PerceptionComp)
    {
        PerceptionComp->OnTargetPerceptionUpdated.AddDynamic(this, &AShatteredAIController::OnTargetPerceptionUpdated);
    }
}

void AShatteredAIController::OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
    if (!Actor) return;
    if (Stimulus.Type == UAISense::GetSenseID<UAISense_Sight>())
    {
        if (Actor->IsA<ACharacter>() && Actor->GetInstigatorController() && Actor->GetInstigatorController()->IsPlayerController())
        {
            bSeesPlayer = Stimulus.WasSuccessfullySensed();
        }
    }
    else if (Stimulus.Type == UAISense::GetSenseID<UAISense_Hearing>())
    {
        if (Stimulus.WasSuccessfullySensed())
        {
            bHasPendingNoise = true;
            PendingNoiseLocation = Stimulus.StimulusLocation;
            PendingNoiseStrength = FMath::Max(600.0f, Stimulus.Strength * 1600.0f);
        }
    }
}

bool AShatteredAIController::ConsumeHeardNoise(FVector& OutLocation, float& OutStrength)
{
    if (!bHasPendingNoise) return false;
    bHasPendingNoise = false;
    OutLocation = PendingNoiseLocation;
    OutStrength = PendingNoiseStrength;
    return true;
}
