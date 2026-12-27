#include "Player/ShatteredHallsCharacter.h"
#include "Player/InventoryComponent.h"
#include "Player/CraftingComponent.h"
#include "Player/SanityComponent.h"
#include "Player/SkillProgressionComponent.h"
#include "Player/BuildPlacementComponent.h"
#include "Player/InteractionComponent.h"
#include "Core/ShatteredHallsUserSettings.h"
#include "Audio/ShatteredAudioDirector.h"
#include "AI/ShatteredEnemyBase.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Perception/AIPerceptionStimuliSourceComponent.h"
#include "Perception/AISense_Sight.h"
#include "Perception/AISense_Hearing.h"
#include "UObject/ConstructorHelpers.h"
#include "EngineUtils.h"

AShatteredHallsCharacter::AShatteredHallsCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

    GetCapsuleComponent()->InitCapsuleSize(34.0f, 88.0f);

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0.0f, 480.0f, 0.0f);
    GetCharacterMovement()->MaxWalkSpeed = 260.0f;
    GetCharacterMovement()->MaxWalkSpeedCrouched = 145.0f;
    GetCharacterMovement()->NavAgentProps.bCanCrouch = true;

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 260.0f;
    CameraBoom->SocketOffset = FVector(0.0f, 52.0f, 58.0f); // Atmospheric over-the-shoulder framing
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->CameraLagSpeed = 9.0f;

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;
    FollowCamera->FieldOfView = 78.0f;

    // Stylized Victorian investigator silhouette (Alex Mercer)
    CoatMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CoatMesh"));
    CoatMesh->SetupAttachment(RootComponent);
    CoatMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -8.0f));
    CoatMesh->SetRelativeScale3D(FVector(0.42f, 0.48f, 1.15f));
    CoatMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
    HeadMesh->SetupAttachment(RootComponent);
    HeadMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 64.0f));
    HeadMesh->SetRelativeScale3D(FVector(0.28f, 0.28f, 0.30f));
    HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    LanternMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LanternMesh"));
    LanternMesh->SetupAttachment(RootComponent);
    LanternMesh->SetRelativeLocation(FVector(34.0f, 28.0f, 12.0f));
    LanternMesh->SetRelativeScale3D(FVector(0.14f, 0.14f, 0.24f));
    LanternMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (CubeMesh.Succeeded())
    {
        CoatMesh->SetStaticMesh(CubeMesh.Object);
        LanternMesh->SetStaticMesh(CubeMesh.Object);
    }
    if (SphereMesh.Succeeded())
    {
        HeadMesh->SetStaticMesh(SphereMesh.Object);
    }

    LanternLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("LanternLight"));
    LanternLight->SetupAttachment(LanternMesh);
    LanternLight->SetLightColor(FLinearColor(1.0f, 0.72f, 0.36f));
    LanternLight->SetIntensity(2600.0f);
    LanternLight->SetAttenuationRadius(780.0f);

    FlashlightSpot = CreateDefaultSubobject<USpotLightComponent>(TEXT("FlashlightSpot"));
    FlashlightSpot->SetupAttachment(FollowCamera);
    FlashlightSpot->SetRelativeLocation(FVector(30.0f, 16.0f, -12.0f));
    FlashlightSpot->SetLightColor(FLinearColor(0.95f, 0.94f, 0.88f));
    FlashlightSpot->SetIntensity(4500.0f);
    FlashlightSpot->SetAttenuationRadius(1650.0f);
    FlashlightSpot->SetInnerConeAngle(18.0f);
    FlashlightSpot->SetOuterConeAngle(32.0f);
    FlashlightSpot->SetVisibility(false);

    StimuliSource = CreateDefaultSubobject<UAIPerceptionStimuliSourceComponent>(TEXT("StimuliSource"));
    StimuliSource->RegisterForSense(UAISense_Sight::StaticClass());
    StimuliSource->RegisterForSense(UAISense_Hearing::StaticClass());

    InventoryComp = CreateDefaultSubobject<UInventoryComponent>(TEXT("InventoryComp"));
    CraftingComp = CreateDefaultSubobject<UCraftingComponent>(TEXT("CraftingComp"));
    SanityComp = CreateDefaultSubobject<USanityComponent>(TEXT("SanityComp"));
    SkillComp = CreateDefaultSubobject<USkillProgressionComponent>(TEXT("SkillComp"));
    BuildComp = CreateDefaultSubobject<UBuildPlacementComponent>(TEXT("BuildComp"));
    InteractionComp = CreateDefaultSubobject<UInteractionComponent>(TEXT("InteractionComp"));
}

void AShatteredHallsCharacter::BeginPlay()
{
    Super::BeginPlay();
    if (StimuliSource) StimuliSource->RegisterWithPerceptionSystem();

    UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (BaseMat)
    {
        UMaterialInstanceDynamic* CoatMat = UMaterialInstanceDynamic::Create(BaseMat, this);
        CoatMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.10f, 0.11f, 0.14f));
        CoatMesh->SetMaterial(0, CoatMat);

        UMaterialInstanceDynamic* SkinMat = UMaterialInstanceDynamic::Create(BaseMat, this);
        SkinMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.68f, 0.56f, 0.48f));
        HeadMesh->SetMaterial(0, SkinMat);

        UMaterialInstanceDynamic* BrassMat = UMaterialInstanceDynamic::Create(BaseMat, this);
        BrassMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.75f, 0.58f, 0.25f));
        LanternMesh->SetMaterial(0, BrassMat);
    }

    PushNotification(TEXT("Alex Mercer arrived at Nightwood Manor. Prepare a shelter upstairs before 7:00 PM."));
}

void AShatteredHallsCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    ShoveCooldown = FMath::Max(0.0f, ShoveCooldown - DeltaTime);
    LanternFlickerTime += DeltaTime;

    // Update notification fade timers
    for (int32 I = NotificationTimers.Num() - 1; I >= 0; --I)
    {
        NotificationTimers[I] -= DeltaTime;
        if (NotificationTimers[I] <= 0.0f)
        {
            NotificationTimers.RemoveAt(I);
            RecentNotifications.RemoveAt(I);
        }
    }

    // Lantern fuel visual feedback
    const bool bLit = IsLanternLit();
    LanternLight->SetVisibility(bLit);
    if (bLit)
    {
        const float Flicker = 0.92f + 0.08f * FMath::Sin(LanternFlickerTime * 8.5f) * FMath::Cos(LanternFlickerTime * 3.1f);
        LanternLight->SetIntensity(2600.0f * Flicker);
    }

    // Footstep sound & AI noise emission
    const float Speed = GetVelocity().Size2D();
    if (Speed > 30.0f && !GetCharacterMovement()->IsFalling())
    {
        const float Interval = bIsSprinting ? 0.30f : (bCrouchToggle ? 0.62f : 0.44f);
        FootstepTimer -= DeltaTime;
        if (FootstepTimer <= 0.0f)
        {
            FootstepTimer = Interval;
            const float NoiseRadius = bIsSprinting ? 1400.0f : (bCrouchToggle ? 180.0f : 560.0f);
            if (UWorld* World = GetWorld())
            {
                UAISense_Hearing::ReportNoiseEvent(World, GetActorLocation(), bIsSprinting ? 1.0f : 0.45f, this, NoiseRadius, TEXT("Footstep"));
                for (TActorIterator<AShatteredAudioDirector> It(World); It; ++It)
                {
                    It->PlayOneShot(EShatteredSfx::FootstepWood, GetActorLocation());
                    break;
                }
            }
        }
    }

    // Sprint stamina enforcement
    if (bIsSprinting && SanityComp && SanityComp->GetCoreSystem().GetVitals().Stamina < 2.0)
    {
        SetSprinting(false);
    }
}

void AShatteredHallsCharacter::MoveInput(const FVector2D& Axis)
{
    if (!Controller || Axis.IsNearlyZero()) return;
    const FRotator YawRot(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
    const FVector Forward = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
    const FVector Right = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);
    AddMovementInput(Forward, Axis.Y);
    AddMovementInput(Right, Axis.X);
}

void AShatteredHallsCharacter::LookInput(const FVector2D& Axis)
{
    float Sens = 0.8f;
    float Invert = 1.0f;
    if (UShatteredHallsUserSettings* S = UShatteredHallsUserSettings::GetShatteredSettings())
    {
        Sens = S->MouseSensitivity;
        Invert = S->bInvertY ? -1.0f : 1.0f;
    }
    AddControllerYawInput(Axis.X * Sens);
    AddControllerPitchInput(Axis.Y * Sens * Invert);
}

void AShatteredHallsCharacter::SetSprinting(bool bSprint)
{
    bIsSprinting = bSprint && !bCrouchToggle;
    GetCharacterMovement()->MaxWalkSpeed = bIsSprinting ? 440.0f : 260.0f;
}

void AShatteredHallsCharacter::ToggleCrouchState()
{
    bCrouchToggle = !bCrouchToggle;
    if (bCrouchToggle)
    {
        bIsSprinting = false;
        Crouch();
    }
    else
    {
        UnCrouch();
    }
}

void AShatteredHallsCharacter::ToggleLantern()
{
    if (!SanityComp) return;
    auto& V = SanityComp->GetMutableCoreSystem().GetVitals();
    if (V.LanternFuel <= 0.1)
    {
        PushNotification(TEXT("Brass lantern is out of oil. Craft or use a Lantern Oil Flask."));
        V.bLanternOn = false;
        return;
    }
    V.bLanternOn = !V.bLanternOn;
    PushNotification(V.bLanternOn ? TEXT("Lantern lit.") : TEXT("Lantern shuttered."));
}

void AShatteredHallsCharacter::ToggleFlashlight()
{
    const bool bNext = !FlashlightSpot->IsVisible();
    FlashlightSpot->SetVisibility(bNext);
    if (SanityComp) SanityComp->GetMutableCoreSystem().GetVitals().bFlashlightOn = bNext;
}

bool AShatteredHallsCharacter::IsLanternLit() const
{
    if (!SanityComp) return false;
    const auto& V = SanityComp->GetCoreSystem().GetVitals();
    return V.bLanternOn && V.LanternFuel > 0.1;
}

void AShatteredHallsCharacter::PerformMeleeShove()
{
    if (ShoveCooldown > 0.0f || !SanityComp || !GetWorld()) return;
    if (SanityComp->GetCoreSystem().GetVitals().Stamina < 16.0) return;

    SanityComp->GetMutableCoreSystem().RestoreStamina(-16.0);
    ShoveCooldown = 0.85f;
    const bool bHasCrowbar = InventoryComp && InventoryComp->GetCoreSystem().HasTool("iron_crowbar");
    const float Range = bHasCrowbar ? 260.0f : 190.0f;

    UAISense_Hearing::ReportNoiseEvent(GetWorld(), GetActorLocation(), 0.9f, this, 1000.0f, TEXT("Shove"));
    bool bHit = false;
    for (TActorIterator<AShatteredEnemyBase> It(GetWorld()); It; ++It)
    {
        if (FVector::Dist(GetActorLocation(), It->GetActorLocation()) <= Range)
        {
            It->ApplyStagger(bHasCrowbar ? 2.6f : 1.3f);
            if (SkillComp) SkillComp->GrantXP(ShatteredCore::SkillType::Combat, 15);
            bHit = true;
        }
    }
    PushNotification(bHit ? (bHasCrowbar ? TEXT("Crowbar strike staggered the entity!") : TEXT("Shoved the entity back!")) : TEXT("Swung defensively."));
}

float AShatteredHallsCharacter::GetCurrentEmfReading() const
{
    if (!InventoryComp || !InventoryComp->GetCoreSystem().HasTool("emf_detector") || !GetWorld())
    {
        return -1.0f; // Not crafted yet
    }
    float Nearest = 9999.0f;
    for (TActorIterator<AShatteredEnemyBase> It(GetWorld()); It; ++It)
    {
        if (It->IsActiveThreat())
        {
            Nearest = FMath::Min(Nearest, FVector::Dist(GetActorLocation(), It->GetActorLocation()));
        }
    }
    return FMath::Clamp(1.0f - (Nearest / 1600.0f), 0.0f, 1.0f) * 5.0f;
}

void AShatteredHallsCharacter::PushNotification(const FString& Text)
{
    if (Text.IsEmpty()) return;
    RecentNotifications.Insert(Text, 0);
    NotificationTimers.Insert(6.5f, 0);
    if (RecentNotifications.Num() > 5)
    {
        RecentNotifications.RemoveAt(5);
        NotificationTimers.RemoveAt(5);
    }
}
