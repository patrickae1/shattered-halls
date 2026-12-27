#include "World/ManorDoorActor.h"
#include "World/BarricadeActor.h"
#include "Player/ShatteredHallsCharacter.h"
#include "Player/InventoryComponent.h"
#include "Player/BuildPlacementComponent.h"
#include "Audio/ShatteredAudioDirector.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Perception/AISense_Hearing.h"
#include "EngineUtils.h"

AManorDoorActor::AManorDoorActor()
{
    PrimaryActorTick.bCanEverTick = true;

    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    RootComponent = Root;

    Hinge = CreateDefaultSubobject<USceneComponent>(TEXT("Hinge"));
    Hinge->SetupAttachment(Root);
    Hinge->SetRelativeLocation(FVector(0, -65, 0));

    DoorPanel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorPanel"));
    DoorPanel->SetupAttachment(Hinge);
    DoorPanel->SetRelativeLocation(FVector(0, 65, 118));
    DoorPanel->SetRelativeScale3D(FVector(0.12f, 1.3f, 2.36f));
    DoorPanel->SetCollisionProfileName(TEXT("BlockAll"));

    HandleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HandleMesh"));
    HandleMesh->SetupAttachment(DoorPanel);
    HandleMesh->SetRelativeLocation(FVector(65, 38, -8));
    HandleMesh->SetRelativeScale3D(FVector(1.5f, 0.08f, 0.05f));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (CubeMesh.Succeeded())
    {
        DoorPanel->SetStaticMesh(CubeMesh.Object);
        HandleMesh->SetStaticMesh(CubeMesh.Object);
    }
}

void AManorDoorActor::InitializeDoor(const FString& InId, const FString& InName, UMaterialInterface* MatWood, UMaterialInterface* MatBrass)
{
    DoorId = InId;
    DisplayName = InName;
    if (MatWood) DoorPanel->SetMaterial(0, MatWood);
    if (MatBrass) HandleMesh->SetMaterial(0, MatBrass);
}

bool AManorDoorActor::IsBarricaded() const
{
    return ActiveBarricade != nullptr && IsValid(ActiveBarricade) && !ActiveBarricade->IsDestroyed();
}

void AManorDoorActor::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (!FMath::IsNearlyEqual(CurrentYaw, TargetYaw, 0.25f))
    {
        CurrentYaw = FMath::FInterpTo(CurrentYaw, TargetYaw, DeltaTime, 5.0f);
        Hinge->SetRelativeRotation(FRotator(0.0f, CurrentYaw, 0.0f));
    }
}

FString AManorDoorActor::GetInteractPrompt(AActor* Interactor) const
{
    if (IsBarricaded())
    {
        return FString::Printf(TEXT("%s (Barricaded — %.0f/%.0f HP)"), *DisplayName, ActiveBarricade->GetCurrentHP(), ActiveBarricade->GetMaxHP());
    }
    const AShatteredHallsCharacter* Char = Cast<AShatteredHallsCharacter>(Interactor);
    const bool bHasBarricade = Char && Char->GetInventoryComponent() &&
        (Char->GetInventoryComponent()->GetItemCount(TEXT("timber_barricade")) > 0 ||
         Char->GetInventoryComponent()->GetItemCount(TEXT("reinforced_barricade")) > 0);
    if (!bIsOpen && bHasBarricade)
    {
        return FString::Printf(TEXT("[E] Open %s  |  Use Build Mode [B] to Barricade"), *DisplayName);
    }
    return FString::Printf(TEXT("[E] %s %s"), bIsOpen ? TEXT("Close") : TEXT("Open"), *DisplayName);
}

bool AManorDoorActor::CanInteract(AActor* Interactor) const
{
    return !IsBarricaded();
}

void AManorDoorActor::OnInteract(AActor* Interactor)
{
    if (IsBarricaded()) return;
    bIsOpen = !bIsOpen;
    TargetYaw = bIsOpen ? 88.0f : 0.0f;

    if (UWorld* World = GetWorld())
    {
        UAISense_Hearing::ReportNoiseEvent(World, GetActorLocation(), 0.75f, Interactor, 900.0f, TEXT("Door"));
        for (TActorIterator<AShatteredAudioDirector> It(World); It; ++It)
        {
            It->PlayOneShot(EShatteredSfx::DoorCreak, GetActorLocation());
            break;
        }
    }
}
