#include "World/LoreDocumentActor.h"
#include "Player/ShatteredHallsCharacter.h"
#include "Player/ShatteredHallsPlayerController.h"
#include "Player/SkillProgressionComponent.h"
#include "Player/SanityComponent.h"
#include "Core/MansionArchitectSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "UObject/ConstructorHelpers.h"

ALoreDocumentActor::ALoreDocumentActor()
{
    PrimaryActorTick.bCanEverTick = false;

    ParchmentMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ParchmentMesh"));
    RootComponent = ParchmentMesh;
    ParchmentMesh->SetRelativeScale3D(FVector(0.32f, 0.24f, 0.025f));
    ParchmentMesh->SetCollisionProfileName(TEXT("BlockAll"));

    GlintLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("GlintLight"));
    GlintLight->SetupAttachment(ParchmentMesh);
    GlintLight->SetRelativeLocation(FVector(0, 0, 26));
    GlintLight->SetLightColor(FLinearColor(1.0f, 0.82f, 0.45f));
    GlintLight->SetIntensity(220.0f);
    GlintLight->SetAttenuationRadius(180.0f);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (CubeMesh.Succeeded())
    {
        ParchmentMesh->SetStaticMesh(CubeMesh.Object);
    }
}

void ALoreDocumentActor::InitializeDocument(const FString& InDocId, const FString& InTitle, UMaterialInterface* MatPaper)
{
    DocumentId = InDocId;
    Title = InTitle;
    if (MatPaper) ParchmentMesh->SetMaterial(0, MatPaper);
}

FString ALoreDocumentActor::GetInteractPrompt(AActor* Interactor) const
{
    return bCollected ? FString() : FString::Printf(TEXT("[E] Read %s"), *Title);
}

bool ALoreDocumentActor::CanInteract(AActor* Interactor) const
{
    return !bCollected;
}

void ALoreDocumentActor::OnInteract(AActor* Interactor)
{
    if (bCollected) return;
    AShatteredHallsCharacter* Char = Cast<AShatteredHallsCharacter>(Interactor);
    if (!Char) return;

    if (UWorld* World = GetWorld())
    {
        if (UMansionArchitectSubsystem* Arch = World->GetSubsystem<UMansionArchitectSubsystem>())
        {
            Arch->MarkDocumentCollected(DocumentId);
            if (const ShatteredCore::LoreDocumentDef* Def = Arch->GetCatalog().FindDocument(TCHAR_TO_UTF8(*DocumentId)))
            {
                if (Char->GetSkillComponent())
                {
                    Char->GetSkillComponent()->GrantXP(ShatteredCore::SkillType::Investigation, Def->XpReward);
                }
            }
        }
    }

    if (Char->GetSanityComponent())
    {
        Char->GetSanityComponent()->GetMutableCoreSystem().ApplyItemEffect(6.0, 0.0, 0.0, 0.0);
    }

    Char->PushNotification(FString::Printf(TEXT("Document Added: %s (Press J to read)"), *Title));
    if (AShatteredHallsPlayerController* PC = Cast<AShatteredHallsPlayerController>(Char->GetController()))
    {
        PC->OpenDocumentInJournal(DocumentId);
    }

    ApplyCollectedState();
}

void ALoreDocumentActor::ApplyCollectedState()
{
    bCollected = true;
    SetActorHiddenInGame(true);
    SetActorEnableCollision(false);
}
