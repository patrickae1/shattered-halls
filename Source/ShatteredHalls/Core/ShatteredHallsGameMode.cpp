#include "Core/ShatteredHallsGameMode.h"
#include "Core/DayNightSubsystem.h"
#include "Core/MansionArchitectSubsystem.h"
#include "Player/ShatteredHallsCharacter.h"
#include "Player/ShatteredHallsPlayerController.h"
#include "UI/ShatteredHallsHUD.h"
#include "World/ManorBuilderActor.h"
#include "Audio/ShatteredAudioDirector.h"
#include "AI/TheHollowEnemy.h"
#include "AI/TheMarionetteEnemy.h"
#include "ShatteredHalls.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

AShatteredHallsGameMode::AShatteredHallsGameMode()
{
    DefaultPawnClass = AShatteredHallsCharacter::StaticClass();
    PlayerControllerClass = AShatteredHallsPlayerController::StaticClass();
    HUDClass = AShatteredHallsHUD::StaticClass();
}

void AShatteredHallsGameMode::BeginPlay()
{
    Super::BeginPlay();

    UWorld* World = GetWorld();
    if (!World) return;

    // Auto-bootstrap vertical slice even when opened on a blank Entry map
    bool bHasBuilder = false;
    for (TActorIterator<AManorBuilderActor> It(World); It; ++It) { bHasBuilder = true; break; }
    if (!bHasBuilder)
    {
        World->SpawnActor<AManorBuilderActor>(FVector::ZeroVector, FRotator::ZeroRotator);
    }

    bool bHasAudio = false;
    for (TActorIterator<AShatteredAudioDirector> It(World); It; ++It) { bHasAudio = true; break; }
    if (!bHasAudio)
    {
        World->SpawnActor<AShatteredAudioDirector>(FVector::ZeroVector, FRotator::ZeroRotator);
    }

    if (UDayNightSubsystem* Clock = World->GetSubsystem<UDayNightSubsystem>())
    {
        Clock->OnNightStarted.AddDynamic(this, &AShatteredHallsGameMode::HandleNightStarted);
        Clock->OnNightSurvived.AddDynamic(this, &AShatteredHallsGameMode::HandleDawnSurvived);
    }
}

void AShatteredHallsGameMode::StartPlay()
{
    Super::StartPlay();

    // Ensure player spawns cleanly inside the Grand Entrance Hall facing the grand staircase
    if (ACharacter* Player = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0))
    {
        if (Player->GetActorLocation().SizeSquared() < 100.0f)
        {
            Player->SetActorLocationAndRotation(FVector(0.0f, 160.0f, 105.0f), FRotator(0.0f, 90.0f, 0.0f));
        }
    }
}

void AShatteredHallsGameMode::HandleNightStarted()
{
    SpawnNightEntitiesIfNeeded(true);
}

void AShatteredHallsGameMode::HandleDawnSurvived(int32 NightsSurvived)
{
    UE_LOG(LogShatteredHalls, Log, TEXT("Dawn broke. Nights survived: %d"), NightsSurvived);
}

void AShatteredHallsGameMode::SpawnNightEntitiesIfNeeded(bool bForceNow)
{
    UWorld* World = GetWorld();
    if (!World) return;

    UDayNightSubsystem* Clock = World->GetSubsystem<UDayNightSubsystem>();
    if (!bForceNow && (!Clock || !Clock->IsNight())) return;

    bool bHasHollow = false;
    bool bHasMarionette = false;
    for (TActorIterator<ATheHollowEnemy> It(World); It; ++It) { bHasHollow = true; break; }
    for (TActorIterator<ATheMarionetteEnemy> It(World); It; ++It) { bHasMarionette = true; break; }

    if (!bHasHollow)
    {
        // Spawn The Hollow inside the Frozen Stone Basement / Kitchen stairwell route
        World->SpawnActor<ATheHollowEnemy>(FVector(-760.0f, 820.0f, -260.0f), FRotator::ZeroRotator);
    }
    if (!bHasMarionette)
    {
        // Spawn The Marionette along the Upstairs Connecting Hallway overlooking the balcony
        World->SpawnActor<ATheMarionetteEnemy>(FVector(-520.0f, 1480.0f, 470.0f), FRotator(0.0f, 0.0f, 0.0f));
    }
}
