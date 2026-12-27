#include "World/DismantleablePropActor.h"
#include "Player/ShatteredHallsCharacter.h"
#include "Player/InventoryComponent.h"
#include "Player/SkillProgressionComponent.h"
#include "Core/MansionArchitectSubsystem.h"
#include "Audio/ShatteredAudioDirector.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Perception/AISense_Hearing.h"
#include "EngineUtils.h"

ADismantleablePropActor::ADismantleablePropActor()
{
    PrimaryActorTick.bCanEverTick = false;

    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    RootComponent = Root;

    PrimaryMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PrimaryMesh"));
    PrimaryMesh->SetupAttachment(Root);
    PrimaryMesh->SetCollisionProfileName(TEXT("BlockAll"));

    SecondaryMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SecondaryMesh"));
    SecondaryMesh->SetupAttachment(Root);
    SecondaryMesh->SetCollisionProfileName(TEXT("BlockAll"));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (CubeMesh.Succeeded())
    {
        PrimaryMesh->SetStaticMesh(CubeMesh.Object);
        SecondaryMesh->SetStaticMesh(CubeMesh.Object);
    }
}

void ADismantleablePropActor::InitializeProp(
    const FString& InId,
    const FString& InName,
    ShatteredCore::PropArchetype InArchetype,
    UMaterialInterface* MatWood,
    UMaterialInterface* MatAccent)
{
    PropId = InId;
    DisplayName = InName;
    Archetype = InArchetype;

    if (MatWood) PrimaryMesh->SetMaterial(0, MatWood);
    if (MatAccent) SecondaryMesh->SetMaterial(0, MatAccent);

    // Distinct stylized Victorian silhouettes per prop archetype
    switch (Archetype)
    {
        case ShatteredCore::PropArchetype::Chair:
            PrimaryMesh->SetRelativeLocation(FVector(0, 0, 26));
            PrimaryMesh->SetRelativeScale3D(FVector(0.55f, 0.55f, 0.52f));
            SecondaryMesh->SetRelativeLocation(FVector(-22, 0, 74));
            SecondaryMesh->SetRelativeScale3D(FVector(0.1f, 0.55f, 0.56f));
            break;
        case ShatteredCore::PropArchetype::Table:
            PrimaryMesh->SetRelativeLocation(FVector(0, 0, 76));
            PrimaryMesh->SetRelativeScale3D(FVector(1.55f, 0.95f, 0.1f));
            SecondaryMesh->SetRelativeLocation(FVector(0, 0, 38));
            SecondaryMesh->SetRelativeScale3D(FVector(1.25f, 0.72f, 0.68f));
            break;
        case ShatteredCore::PropArchetype::Cabinet:
            PrimaryMesh->SetRelativeLocation(FVector(0, 0, 88));
            PrimaryMesh->SetRelativeScale3D(FVector(0.6f, 1.3f, 1.76f));
            SecondaryMesh->SetRelativeLocation(FVector(31, 0, 88));
            SecondaryMesh->SetRelativeScale3D(FVector(0.06f, 1.15f, 1.55f));
            break;
        case ShatteredCore::PropArchetype::Bookshelf:
            PrimaryMesh->SetRelativeLocation(FVector(0, 0, 120));
            PrimaryMesh->SetRelativeScale3D(FVector(0.5f, 1.8f, 2.4f));
            SecondaryMesh->SetRelativeLocation(FVector(22, 0, 118));
            SecondaryMesh->SetRelativeScale3D(FVector(0.12f, 1.6f, 2.0f));
            break;
        case ShatteredCore::PropArchetype::Curtain:
            PrimaryMesh->SetRelativeLocation(FVector(0, 0, 155));
            PrimaryMesh->SetRelativeScale3D(FVector(0.12f, 1.45f, 2.1f));
            SecondaryMesh->SetRelativeLocation(FVector(4, 0, 265));
            SecondaryMesh->SetRelativeScale3D(FVector(0.16f, 1.6f, 0.08f));
            break;
        case ShatteredCore::PropArchetype::Clock:
            PrimaryMesh->SetRelativeLocation(FVector(0, 0, 112));
            PrimaryMesh->SetRelativeScale3D(FVector(0.48f, 0.56f, 2.24f));
            SecondaryMesh->SetRelativeLocation(FVector(25, 0, 178));
            SecondaryMesh->SetRelativeScale3D(FVector(0.08f, 0.42f, 0.42f));
            break;
        case ShatteredCore::PropArchetype::Lamp:
            PrimaryMesh->SetRelativeLocation(FVector(0, 0, 75));
            PrimaryMesh->SetRelativeScale3D(FVector(0.14f, 0.14f, 1.5f));
            SecondaryMesh->SetRelativeLocation(FVector(0, 0, 155));
            SecondaryMesh->SetRelativeScale3D(FVector(0.42f, 0.42f, 0.34f));
            break;
        case ShatteredCore::PropArchetype::Bed:
            PrimaryMesh->SetRelativeLocation(FVector(0, 0, 32));
            PrimaryMesh->SetRelativeScale3D(FVector(2.05f, 1.25f, 0.48f));
            SecondaryMesh->SetRelativeLocation(FVector(-94, 0, 72));
            SecondaryMesh->SetRelativeScale3D(FVector(0.14f, 1.25f, 0.85f));
            break;
        case ShatteredCore::PropArchetype::Painting:
            PrimaryMesh->SetRelativeLocation(FVector(0, 0, 0));
            PrimaryMesh->SetRelativeScale3D(FVector(0.08f, 1.1f, 0.85f));
            SecondaryMesh->SetRelativeLocation(FVector(5, 0, 0));
            SecondaryMesh->SetRelativeScale3D(FVector(0.04f, 0.92f, 0.68f));
            break;
        case ShatteredCore::PropArchetype::BrokenMachinery:
            PrimaryMesh->SetRelativeLocation(FVector(0, 0, 62));
            PrimaryMesh->SetRelativeScale3D(FVector(1.0f, 1.0f, 1.24f));
            SecondaryMesh->SetRelativeLocation(FVector(36, 0, 96));
            SecondaryMesh->SetRelativeScale3D(FVector(0.45f, 0.65f, 0.55f));
            break;
        case ShatteredCore::PropArchetype::SupernaturalArtifact:
            PrimaryMesh->SetRelativeLocation(FVector(0, 0, 56));
            PrimaryMesh->SetRelativeScale3D(FVector(0.45f, 0.45f, 1.12f));
            SecondaryMesh->SetRelativeLocation(FVector(0, 0, 128));
            SecondaryMesh->SetRelativeRotation(FRotator(35, 45, 0));
            SecondaryMesh->SetRelativeScale3D(FVector(0.32f, 0.32f, 0.32f));
            break;
    }
}

FString ADismantleablePropActor::GetInteractPrompt(AActor* Interactor) const
{
    if (bDismantled) return FString();
    return FString::Printf(TEXT("[Hold E] Dismantle %s"), *DisplayName);
}

float ADismantleablePropActor::GetInteractDuration(AActor* Interactor) const
{
    const AShatteredHallsCharacter* Char = Cast<AShatteredHallsCharacter>(Interactor);
    if (!Char || !Char->GetSkillComponent() || !Char->GetInventoryComponent()) return 1.8f;

    const bool bHasCrowbar = Char->GetInventoryComponent()->GetCoreSystem().HasTool("iron_crowbar");
    const auto Result = ShatteredCore::InventoryCraftingSystem::ComputeDismantle(
        Archetype, bHasCrowbar, Char->GetSkillComponent()->GetCoreSystem());
    return static_cast<float>(Result.DurationSeconds);
}

bool ADismantleablePropActor::CanInteract(AActor* Interactor) const
{
    return !bDismantled;
}

void ADismantleablePropActor::OnInteract(AActor* Interactor)
{
    if (bDismantled) return;
    AShatteredHallsCharacter* Char = Cast<AShatteredHallsCharacter>(Interactor);
    if (!Char) return;

    UInventoryComponent* Inv = Char->GetInventoryComponent();
    USkillProgressionComponent* Skills = Char->GetSkillComponent();
    if (!Inv || !Skills) return;

    const bool bHasCrowbar = Inv->GetCoreSystem().HasTool("iron_crowbar");
    const ShatteredCore::DismantleResult Res =
        ShatteredCore::InventoryCraftingSystem::ComputeDismantle(Archetype, bHasCrowbar, Skills->GetCoreSystem());

    FString Summary = FString::Printf(TEXT("Dismantled %s: "), *DisplayName);
    for (const auto& Stack : Res.Yields)
    {
        Inv->AddItem(UTF8_TO_TCHAR(Stack.ItemId.c_str()), Stack.Count);
        Summary += FString::Printf(TEXT("+%d %s  "), Stack.Count, UTF8_TO_TCHAR(Stack.ItemId.c_str()));
    }
    Skills->GrantXP(Res.XpSkill, Res.XpReward);
    Char->PushNotification(Summary);

    if (UWorld* World = GetWorld())
    {
        if (UMansionArchitectSubsystem* Arch = World->GetSubsystem<UMansionArchitectSubsystem>())
        {
            Arch->MarkPropDismantled(PropId);
        }
        UAISense_Hearing::ReportNoiseEvent(World, GetActorLocation(), 1.0f, Char, static_cast<float>(Res.NoiseRadius), TEXT("Dismantle"));
        for (TActorIterator<AShatteredAudioDirector> It(World); It; ++It)
        {
            It->PlayOneShot(EShatteredSfx::WoodDismantle, GetActorLocation());
            break;
        }
    }

    ApplyDismantledState();
}

void ADismantleablePropActor::ApplyDismantledState()
{
    bDismantled = true;
    SetActorHiddenInGame(true);
    SetActorEnableCollision(false);
}
