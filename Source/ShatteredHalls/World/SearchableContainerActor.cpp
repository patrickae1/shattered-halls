#include "World/SearchableContainerActor.h"
#include "Player/ShatteredHallsCharacter.h"
#include "Player/InventoryComponent.h"
#include "Player/SkillProgressionComponent.h"
#include "Core/MansionArchitectSubsystem.h"
#include "Audio/ShatteredAudioDirector.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "EngineUtils.h"

ASearchableContainerActor::ASearchableContainerActor()
{
    PrimaryActorTick.bCanEverTick = false;

    BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
    RootComponent = BodyMesh;
    BodyMesh->SetCollisionProfileName(TEXT("BlockAll"));

    LidMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LidMesh"));
    LidMesh->SetupAttachment(BodyMesh);
    LidMesh->SetRelativeLocation(FVector(0, 0, 52));
    LidMesh->SetRelativeScale3D(FVector(1.06f, 1.06f, 0.14f));
    LidMesh->SetCollisionProfileName(TEXT("BlockAll"));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (CubeMesh.Succeeded())
    {
        BodyMesh->SetStaticMesh(CubeMesh.Object);
        LidMesh->SetStaticMesh(CubeMesh.Object);
    }
}

void ASearchableContainerActor::InitializeContainer(const FString& InId, const FString& InName, const TArray<FContainerLootEntry>& InLoot, UMaterialInterface* MatMain, UMaterialInterface* MatTrim)
{
    ContainerId = InId;
    DisplayName = InName;
    LootItems = InLoot;
    BodyMesh->SetRelativeScale3D(FVector(0.75f, 1.15f, 0.9f));
    if (MatMain) BodyMesh->SetMaterial(0, MatMain);
    if (MatTrim) LidMesh->SetMaterial(0, MatTrim);
}

FString ASearchableContainerActor::GetInteractPrompt(AActor* Interactor) const
{
    if (bLooted) return FString::Printf(TEXT("%s (Empty)"), *DisplayName);
    return FString::Printf(TEXT("[E] Search %s"), *DisplayName);
}

bool ASearchableContainerActor::CanInteract(AActor* Interactor) const
{
    return !bLooted;
}

void ASearchableContainerActor::OnInteract(AActor* Interactor)
{
    if (bLooted) return;
    AShatteredHallsCharacter* Char = Cast<AShatteredHallsCharacter>(Interactor);
    if (!Char || !Char->GetInventoryComponent()) return;

    FString Summary = FString::Printf(TEXT("Searched %s: "), *DisplayName);
    for (const FContainerLootEntry& E : LootItems)
    {
        Char->GetInventoryComponent()->AddItem(E.ItemId, E.Count);
        Summary += FString::Printf(TEXT("+%d %s  "), E.Count, *E.ItemId);
    }
    if (Char->GetSkillComponent())
    {
        Char->GetSkillComponent()->GrantXP(ShatteredCore::SkillType::Investigation, 15);
    }
    Char->PushNotification(Summary);

    if (UWorld* World = GetWorld())
    {
        if (UMansionArchitectSubsystem* Arch = World->GetSubsystem<UMansionArchitectSubsystem>())
        {
            Arch->MarkContainerLooted(ContainerId);
        }
        for (TActorIterator<AShatteredAudioDirector> It(World); It; ++It)
        {
            It->PlayOneShot(EShatteredSfx::DoorCreak, GetActorLocation());
            break;
        }
    }

    ApplyLootedState();
}

void ASearchableContainerActor::ApplyLootedState()
{
    bLooted = true;
    LidMesh->SetRelativeRotation(FRotator(-35.0f, 0.0f, 0.0f));
}
