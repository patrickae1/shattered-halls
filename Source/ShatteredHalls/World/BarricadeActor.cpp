#include "World/BarricadeActor.h"
#include "Player/ShatteredHallsCharacter.h"
#include "Player/InventoryComponent.h"
#include "Player/BuildPlacementComponent.h"
#include "Audio/ShatteredAudioDirector.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "EngineUtils.h"

ABarricadeActor::ABarricadeActor()
{
    PrimaryActorTick.bCanEverTick = false;

    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    RootComponent = Root;

    Plank1 = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Plank1"));
    Plank1->SetupAttachment(Root);
    Plank1->SetRelativeLocation(FVector(14, 0, 72));
    Plank1->SetRelativeRotation(FRotator(0, 0, 4));
    Plank1->SetRelativeScale3D(FVector(0.08f, 1.48f, 0.22f));
    Plank1->SetCollisionProfileName(TEXT("BlockAll"));

    Plank2 = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Plank2"));
    Plank2->SetupAttachment(Root);
    Plank2->SetRelativeLocation(FVector(14, 0, 122));
    Plank2->SetRelativeRotation(FRotator(0, 0, -5));
    Plank2->SetRelativeScale3D(FVector(0.08f, 1.48f, 0.22f));
    Plank2->SetCollisionProfileName(TEXT("BlockAll"));

    Plank3 = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Plank3"));
    Plank3->SetupAttachment(Root);
    Plank3->SetRelativeLocation(FVector(14, 0, 172));
    Plank3->SetRelativeRotation(FRotator(0, 0, 2));
    Plank3->SetRelativeScale3D(FVector(0.08f, 1.48f, 0.22f));
    Plank3->SetCollisionProfileName(TEXT("BlockAll"));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (CubeMesh.Succeeded())
    {
        Plank1->SetStaticMesh(CubeMesh.Object);
        Plank2->SetStaticMesh(CubeMesh.Object);
        Plank3->SetStaticMesh(CubeMesh.Object);
    }
}

void ABarricadeActor::InitializeBarricade(const FString& InStructureId, const FString& InDoorId, bool bInReinforced, float InMaxHP, float InCurrentHP)
{
    StructureId = InStructureId;
    DoorId = InDoorId;
    bReinforced = bInReinforced;
    MaxHP = FMath::Max(1.0f, InMaxHP);
    CurrentHP = FMath::Clamp(InCurrentHP, 1.0f, MaxHP);

    UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (BaseMat)
    {
        UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(BaseMat, this);
        Mid->SetVectorParameterValue(TEXT("Color"), bReinforced ? FLinearColor(0.18f, 0.20f, 0.23f) : FLinearColor(0.32f, 0.20f, 0.11f));
        Plank1->SetMaterial(0, Mid);
        Plank2->SetMaterial(0, Mid);
        Plank3->SetMaterial(0, Mid);
    }
}

void ABarricadeActor::ApplyDamageFromEnemy(float DamageAmount)
{
    if (bDestroyed || DamageAmount <= 0.0f) return;
    CurrentHP = FMath::Max(0.0f, CurrentHP - DamageAmount);

    if (UWorld* World = GetWorld())
    {
        for (TActorIterator<AShatteredAudioDirector> It(World); It; ++It)
        {
            It->PlayOneShot(EShatteredSfx::WoodDismantle, GetActorLocation());
            break;
        }
    }

    if (CurrentHP <= 0.0f)
    {
        bDestroyed = true;
        Destroy();
    }
}

FString ABarricadeActor::GetInteractPrompt(AActor* Interactor) const
{
    if (bDestroyed) return FString();
    if (CurrentHP < MaxHP - 1.0f)
    {
        return FString::Printf(TEXT("[E] Repair %s Barricade (1 Wood)  %.0f/%.0f HP"),
            bReinforced ? TEXT("Reinforced") : TEXT("Timber"), CurrentHP, MaxHP);
    }
    return FString::Printf(TEXT("[E] Remove %s Barricade (%.0f/%.0f HP)"),
        bReinforced ? TEXT("Reinforced") : TEXT("Timber"), CurrentHP, MaxHP);
}

bool ABarricadeActor::CanInteract(AActor* Interactor) const
{
    return !bDestroyed;
}

void ABarricadeActor::OnInteract(AActor* Interactor)
{
    AShatteredHallsCharacter* Char = Cast<AShatteredHallsCharacter>(Interactor);
    if (!Char || !Char->GetInventoryComponent()) return;

    if (CurrentHP < MaxHP - 1.0f)
    {
        if (Char->GetInventoryComponent()->RemoveItem(TEXT("wood"), 1))
        {
            CurrentHP = FMath::Min(MaxHP, CurrentHP + 45.0f);
            if (Char->GetBuildComponent())
            {
                Char->GetBuildComponent()->GetMutableCoreSystem().RepairBarricade(TCHAR_TO_UTF8(*StructureId), 45.0);
            }
            Char->PushNotification(TEXT("Barricade repaired."));
        }
        else
        {
            Char->PushNotification(TEXT("Need 1 Aged Timber to repair barricade."));
        }
    }
    else
    {
        Char->GetInventoryComponent()->AddItem(bReinforced ? TEXT("reinforced_barricade") : TEXT("timber_barricade"), 1);
        if (Char->GetBuildComponent())
        {
            Char->GetBuildComponent()->GetMutableCoreSystem().RemoveStructure(TCHAR_TO_UTF8(*StructureId));
        }
        Char->PushNotification(TEXT("Barricade removed."));
        bDestroyed = true;
        Destroy();
    }
}
