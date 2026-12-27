#include "AI/ShatteredEnemyBase.h"
#include "AI/ShatteredAIController.h"
#include "Core/DayNightSubsystem.h"
#include "Player/ShatteredHallsCharacter.h"
#include "Player/ShatteredHallsPlayerController.h"
#include "Player/SanityComponent.h"
#include "Player/BuildPlacementComponent.h"
#include "World/BarricadeActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NavigationSystem.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "DrawDebugHelpers.h"
#include "EngineUtils.h"

AShatteredEnemyBase::AShatteredEnemyBase()
{
    PrimaryActorTick.bCanEverTick = true;
    AIControllerClass = AShatteredAIController::StaticClass();
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

    GetCapsuleComponent()->InitCapsuleSize(34.0f, 92.0f);
    GetCharacterMovement()->MaxWalkSpeed = 180.0f;

    BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
    BodyMesh->SetupAttachment(RootComponent);
    BodyMesh->SetRelativeLocation(FVector(0, 0, -4));
    BodyMesh->SetRelativeScale3D(FVector(0.45f, 0.50f, 1.38f));
    BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
    HeadMesh->SetupAttachment(RootComponent);
    HeadMesh->SetRelativeLocation(FVector(0, 0, 72));
    HeadMesh->SetRelativeScale3D(FVector(0.30f, 0.28f, 0.34f));
    HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    EerieEyeLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("EerieEyeLight"));
    EerieEyeLight->SetupAttachment(HeadMesh);
    EerieEyeLight->SetRelativeLocation(FVector(24, 0, 8));
    EerieEyeLight->SetIntensity(360.0f);
    EerieEyeLight->SetAttenuationRadius(260.0f);
    EerieEyeLight->SetCastShadows(false);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (CubeMesh.Succeeded()) BodyMesh->SetStaticMesh(CubeMesh.Object);
    if (SphereMesh.Succeeded()) HeadMesh->SetStaticMesh(SphereMesh.Object);
}

void AShatteredEnemyBase::BeginPlay()
{
    Super::BeginPlay();
}

void AShatteredEnemyBase::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

bool AShatteredEnemyBase::IsActiveThreat() const
{
    if (UWorld* World = GetWorld())
    {
        if (UDayNightSubsystem* Clock = World->GetSubsystem<UDayNightSubsystem>())
        {
            return Clock->IsNight();
        }
    }
    return false;
}

bool AShatteredEnemyBase::HasLineOfSightTo(const AActor* Target) const
{
    if (!Target || !GetWorld()) return false;
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyLOS), false, this);
    Params.AddIgnoredActor(Target);
    const FVector Start = GetActorLocation() + FVector(0, 0, 52);
    const FVector End = Target->GetActorLocation() + FVector(0, 0, 48);
    return !GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);
}

ShatteredCore::EnemyPerceptionInput AShatteredEnemyBase::BuildPerceptionInput(float DeltaTime)
{
    ShatteredCore::EnemyPerceptionInput In;
    In.DeltaSeconds = DeltaTime;
    UWorld* World = GetWorld();
    if (!World) return In;

    if (UDayNightSubsystem* Clock = World->GetSubsystem<UDayNightSubsystem>())
    {
        In.bNightActive = Clock->IsNight();
        In.ThreatMultiplier = Clock->GetThreatMultiplier();
    }

    const FVector SelfLoc = GetActorLocation();
    In.EnemyPos = {SelfLoc.X, SelfLoc.Y, SelfLoc.Z};

    AShatteredHallsCharacter* Player = Cast<AShatteredHallsCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
    if (Player)
    {
        const FVector PLoc = Player->GetActorLocation();
        In.PlayerPos = {PLoc.X, PLoc.Y, PLoc.Z};
        In.bPlayerCrouching = Player->bIsCrouched;
        if (UCameraComponent* Cam = Player->GetFollowCamera())
        {
            const FVector Fwd = Cam->GetForwardVector();
            In.PlayerCameraForward = {Fwd.X, Fwd.Y, Fwd.Z};
        }

        const bool bLOS = HasLineOfSightTo(Player);
        In.bEnemyHasLineOfSightToPlayer = bLOS;
        In.bPlayerHasLineOfSightToEnemy = bLOS;

        if (UBuildPlacementComponent* Build = Player->GetBuildComponent())
        {
            ShatteredCore::Vec3 WardPos;
            if (Build->GetCoreSystem().IsPointInsideWard(In.EnemyPos, Config.WardRepelRadius, &WardPos))
            {
                In.bInsideProtectiveWard = true;
                In.WardPos = WardPos;
            }
            if (Build->GetCoreSystem().TryTriggerSnareTrap(In.EnemyPos, 120.0))
            {
                In.bHitSnareTrap = true;
                Player->PushNotification(TEXT("A Paranormal Snare Trap snapped shut on an entity!"));
            }
        }
    }

    if (AShatteredAIController* AIC = Cast<AShatteredAIController>(GetController()))
    {
        FVector NoiseLoc;
        float NoiseStr = 0.0f;
        if (AIC->ConsumeHeardNoise(NoiseLoc, NoiseStr))
        {
            In.bHeardNoise = true;
            In.NoisePos = {NoiseLoc.X, NoiseLoc.Y, NoiseLoc.Z};
            In.NoiseStrength = NoiseStr;
        }
    }

    // Check for blocking barricade ahead of enemy
    for (TActorIterator<ABarricadeActor> It(World); It; ++It)
    {
        if (!It->IsDestroyed() && FVector::Dist(SelfLoc, It->GetActorLocation()) < 165.0f)
        {
            In.bBlockingBarricadeAhead = true;
            In.BlockingBarricadeId = TCHAR_TO_UTF8(*It->StructureId);
            break;
        }
    }

    return In;
}

void AShatteredEnemyBase::MoveTowardWithNavFallback(const FVector& Target, float Speed)
{
    GetCharacterMovement()->MaxWalkSpeed = Speed;
    if (Speed <= 1.0f)
    {
        if (AAIController* AIC = Cast<AAIController>(GetController())) AIC->StopMovement();
        return;
    }

    bool bUsedNav = false;
    if (UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
    {
        if (Nav->GetDefaultNavDataInstance() != nullptr)
        {
            if (AAIController* AIC = Cast<AAIController>(GetController()))
            {
                AIC->MoveToLocation(Target, 65.0f);
                bUsedNav = true;
            }
        }
    }

    if (!bUsedNav)
    {
        const FVector Dir = (Target - GetActorLocation()).GetSafeNormal2D();
        if (!Dir.IsNearlyZero())
        {
            AddMovementInput(Dir, 1.0f);
            SetActorRotation(Dir.Rotation());
        }
    }
}

void AShatteredEnemyBase::ExecuteDecision(const ShatteredCore::EnemyDecision& Decision)
{
    UWorld* World = GetWorld();
    if (!World) return;

    if (Decision.State == ShatteredCore::EnemyAIState::Dormant)
    {
        SetActorHiddenInGame(true);
        MoveTowardWithNavFallback(GetActorLocation(), 0.0f);
        return;
    }
    SetActorHiddenInGame(false);

    if (Decision.State == ShatteredCore::EnemyAIState::Patrol && PatrolWaypoints.Num() > 0)
    {
        FVector WP = PatrolWaypoints[PatrolIndex % PatrolWaypoints.Num()];
        if (FVector::Dist2D(GetActorLocation(), WP) < 110.0f)
        {
            PatrolIndex = (PatrolIndex + 1) % PatrolWaypoints.Num();
            WP = PatrolWaypoints[PatrolIndex];
        }
        MoveTowardWithNavFallback(WP, static_cast<float>(Decision.MoveSpeed));
    }
    else
    {
        MoveTowardWithNavFallback(
            FVector(Decision.MoveTarget.X, Decision.MoveTarget.Y, Decision.MoveTarget.Z),
            static_cast<float>(Decision.MoveSpeed));
    }

    if (Decision.bShouldAttackPlayer)
    {
        if (AShatteredHallsCharacter* Player = Cast<AShatteredHallsCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
        {
            if (USanityComponent* San = Player->GetSanityComponent())
            {
                San->GetMutableCoreSystem().TakeDamage(Decision.AttackDamage);
            }
            Player->PushNotification(TEXT("Something struck you in the dark!"));
        }
    }

    if (Decision.bShouldAttackBarricade && !Decision.BarricadeId.empty())
    {
        const FString TargetId = UTF8_TO_TCHAR(Decision.BarricadeId.c_str());
        for (TActorIterator<ABarricadeActor> It(World); It; ++It)
        {
            if (It->StructureId == TargetId)
            {
                It->ApplyDamageFromEnemy(static_cast<float>(Decision.BarricadeDamage));
                break;
            }
        }
    }
}

void AShatteredEnemyBase::DrawDebugState(const FString& Label) const
{
    UWorld* World = GetWorld();
    if (!World) return;
    if (const AShatteredHallsPlayerController* PC = Cast<AShatteredHallsPlayerController>(UGameplayStatics::GetPlayerController(World, 0)))
    {
        if (PC->IsAIDebugEnabled())
        {
            DrawDebugString(World, GetActorLocation() + FVector(0, 0, 120), Label, nullptr, FColor::Yellow, 0.05f, true);
            DrawDebugSphere(World, GetActorLocation(), 95.0f, 12, FColor::Red, false, 0.05f);
        }
    }
}
