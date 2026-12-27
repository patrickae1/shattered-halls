#include "World/PlacedStructureActor.h"
#include "Player/ShatteredHallsCharacter.h"
#include "Player/ShatteredHallsPlayerController.h"
#include "Player/SanityComponent.h"
#include "Player/SkillProgressionComponent.h"
#include "Core/DayNightSubsystem.h"
#include "World/ShelterZoneVolume.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "EngineUtils.h"

APlacedStructureActor::APlacedStructureActor()
{
    PrimaryActorTick.bCanEverTick = false;

    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    RootComponent = Root;

    BaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseMesh"));
    BaseMesh->SetupAttachment(Root);
    BaseMesh->SetCollisionProfileName(TEXT("BlockAll"));

    DetailMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DetailMesh"));
    DetailMesh->SetupAttachment(Root);
    DetailMesh->SetCollisionProfileName(TEXT("BlockAll"));

    StructureLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("StructureLight"));
    StructureLight->SetupAttachment(Root);
    StructureLight->SetVisibility(false);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (CubeMesh.Succeeded())
    {
        BaseMesh->SetStaticMesh(CubeMesh.Object);
        DetailMesh->SetStaticMesh(CubeMesh.Object);
    }
}

void APlacedStructureActor::InitializeStructure(const FString& InId, const FString& InRoomId, ShatteredCore::StructureType InType)
{
    StructureId = InId;
    RoomId = InRoomId;
    StructureType = InType;

    UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    auto Tint = [&](UStaticMeshComponent* Comp, const FLinearColor& Color)
    {
        if (!BaseMat) return;
        UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(BaseMat, this);
        Mid->SetVectorParameterValue(TEXT("Color"), Color);
        Comp->SetMaterial(0, Mid);
    };

    Tags.AddUnique(TEXT("ShelterLight"));

    switch (InType)
    {
        case ShatteredCore::StructureType::ShelterBed:
            BaseMesh->SetRelativeLocation(FVector(0, 0, 28));
            BaseMesh->SetRelativeScale3D(FVector(1.9f, 1.05f, 0.42f));
            DetailMesh->SetRelativeLocation(FVector(-66, 0, 56));
            DetailMesh->SetRelativeScale3D(FVector(0.45f, 0.92f, 0.22f));
            Tint(BaseMesh, FLinearColor(0.28f, 0.16f, 0.11f));
            Tint(DetailMesh, FLinearColor(0.68f, 0.62f, 0.54f));
            break;
        case ShatteredCore::StructureType::Workbench:
            BaseMesh->SetRelativeLocation(FVector(0, 0, 42));
            BaseMesh->SetRelativeScale3D(FVector(0.85f, 1.65f, 0.84f));
            DetailMesh->SetRelativeLocation(FVector(0, 0, 88));
            DetailMesh->SetRelativeScale3D(FVector(0.95f, 1.78f, 0.1f));
            Tint(BaseMesh, FLinearColor(0.26f, 0.17f, 0.10f));
            Tint(DetailMesh, FLinearColor(0.42f, 0.30f, 0.19f));
            break;
        case ShatteredCore::StructureType::StorageChest:
            BaseMesh->SetRelativeLocation(FVector(0, 0, 34));
            BaseMesh->SetRelativeScale3D(FVector(0.68f, 1.15f, 0.68f));
            DetailMesh->SetRelativeLocation(FVector(0, 0, 72));
            DetailMesh->SetRelativeScale3D(FVector(0.72f, 1.18f, 0.14f));
            Tint(BaseMesh, FLinearColor(0.24f, 0.15f, 0.09f));
            Tint(DetailMesh, FLinearColor(0.55f, 0.44f, 0.22f));
            break;
        case ShatteredCore::StructureType::CookingStation:
            BaseMesh->SetRelativeLocation(FVector(0, 0, 45));
            BaseMesh->SetRelativeScale3D(FVector(0.62f, 0.62f, 0.9f));
            DetailMesh->SetRelativeLocation(FVector(0, 0, 96));
            DetailMesh->SetRelativeScale3D(FVector(0.42f, 0.42f, 0.18f));
            Tint(BaseMesh, FLinearColor(0.16f, 0.16f, 0.18f));
            Tint(DetailMesh, FLinearColor(0.85f, 0.42f, 0.12f));
            StructureLight->SetVisibility(true);
            StructureLight->SetRelativeLocation(FVector(0, 0, 120));
            StructureLight->SetLightColor(FLinearColor(1.0f, 0.56f, 0.22f));
            StructureLight->SetIntensity(750.0f);
            StructureLight->SetAttenuationRadius(420.0f);
            break;
        case ShatteredCore::StructureType::StandingLamp:
            BaseMesh->SetRelativeLocation(FVector(0, 0, 82));
            BaseMesh->SetRelativeScale3D(FVector(0.12f, 0.12f, 1.64f));
            DetailMesh->SetRelativeLocation(FVector(0, 0, 172));
            DetailMesh->SetRelativeScale3D(FVector(0.44f, 0.44f, 0.34f));
            Tint(BaseMesh, FLinearColor(0.56f, 0.43f, 0.20f));
            Tint(DetailMesh, FLinearColor(1.0f, 0.86f, 0.58f));
            StructureLight->SetVisibility(true);
            StructureLight->SetRelativeLocation(FVector(0, 0, 185));
            StructureLight->SetLightColor(FLinearColor(1.0f, 0.78f, 0.44f));
            StructureLight->SetIntensity(2400.0f);
            StructureLight->SetAttenuationRadius(950.0f);
            break;
        case ShatteredCore::StructureType::ProtectiveWard:
            BaseMesh->SetRelativeLocation(FVector(0, 0, 5));
            BaseMesh->SetRelativeScale3D(FVector(0.95f, 0.95f, 0.08f));
            DetailMesh->SetRelativeLocation(FVector(0, 0, 62));
            DetailMesh->SetRelativeRotation(FRotator(0, 45, 35));
            DetailMesh->SetRelativeScale3D(FVector(0.24f, 0.24f, 0.36f));
            Tint(BaseMesh, FLinearColor(0.65f, 0.62f, 0.54f));
            Tint(DetailMesh, FLinearColor(0.32f, 0.74f, 0.96f));
            StructureLight->SetVisibility(true);
            StructureLight->SetRelativeLocation(FVector(0, 0, 86));
            StructureLight->SetLightColor(FLinearColor(0.40f, 0.78f, 1.0f));
            StructureLight->SetIntensity(1600.0f);
            StructureLight->SetAttenuationRadius(520.0f);
            break;
        case ShatteredCore::StructureType::SnareTrap:
            BaseMesh->SetRelativeLocation(FVector(0, 0, 4));
            BaseMesh->SetRelativeScale3D(FVector(0.9f, 0.9f, 0.06f));
            DetailMesh->SetRelativeLocation(FVector(0, 0, 12));
            DetailMesh->SetRelativeScale3D(FVector(0.28f, 0.28f, 0.14f));
            BaseMesh->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
            DetailMesh->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
            Tint(BaseMesh, FLinearColor(0.22f, 0.22f, 0.26f));
            Tint(DetailMesh, FLinearColor(0.28f, 0.85f, 0.65f));
            break;
        default:
            break;
    }
}

FString APlacedStructureActor::GetInteractPrompt(AActor* Interactor) const
{
    switch (StructureType)
    {
        case ShatteredCore::StructureType::ShelterBed: return TEXT("[E] Rest in Shelter Cot (Recover Sanity & Health, Advance 2h)");
        case ShatteredCore::StructureType::Workbench: return TEXT("[E] Open Crafting Workbench");
        case ShatteredCore::StructureType::CookingStation: return TEXT("[E] Open Camp Stove Recipes");
        case ShatteredCore::StructureType::StorageChest: return TEXT("Oak Storage Chest (Protects Supplies)");
        case ShatteredCore::StructureType::ProtectiveWard: return TEXT("Protective Ward (Repels Entities within 3.5m)");
        case ShatteredCore::StructureType::StandingLamp: return TEXT("[E] Toggle Floor Lamp");
        case ShatteredCore::StructureType::SnareTrap: return TEXT("Paranormal Snare Trap (Armed)");
        default: return FString();
    }
}

bool APlacedStructureActor::CanInteract(AActor* Interactor) const
{
    return true;
}

void APlacedStructureActor::OnInteract(AActor* Interactor)
{
    AShatteredHallsCharacter* Char = Cast<AShatteredHallsCharacter>(Interactor);
    if (!Char) return;

    if (StructureType == ShatteredCore::StructureType::ShelterBed)
    {
        float Comfort = 50.0f;
        if (UWorld* World = GetWorld())
        {
            for (TActorIterator<AShelterZoneVolume> It(World); It; ++It)
            {
                Comfort = It->GetCurrentComfortScore(Char);
                break;
            }
            if (UDayNightSubsystem* Clock = World->GetSubsystem<UDayNightSubsystem>())
            {
                Clock->SetTimeOfDay(FMath::Fmod(Clock->GetHourOfDay() + 2.0f, 24.0f));
            }
        }
        if (Char->GetSanityComponent() && Char->GetSkillComponent())
        {
            Char->GetSanityComponent()->GetMutableCoreSystem().RestInShelter(
                120.0, Comfort, Char->GetSkillComponent()->GetCoreSystem());
        }
        Char->PushNotification(TEXT("Rested 2 hours. Fatigue eased and composure restored."));
    }
    else if (StructureType == ShatteredCore::StructureType::Workbench || StructureType == ShatteredCore::StructureType::CookingStation)
    {
        if (AShatteredHallsPlayerController* PC = Cast<AShatteredHallsPlayerController>(Char->GetController()))
        {
            PC->ToggleInventoryPanel();
        }
    }
    else if (StructureType == ShatteredCore::StructureType::StandingLamp)
    {
        StructureLight->SetVisibility(!StructureLight->IsVisible());
    }
}
