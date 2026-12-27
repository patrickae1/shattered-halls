#include "AI/TheMarionetteEnemy.h"
#include "Core/MansionArchitectSubsystem.h"
#include "Audio/ShatteredAudioDirector.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "EngineUtils.h"

ATheMarionetteEnemy::ATheMarionetteEnemy()
{
    EerieEyeLight->SetLightColor(FLinearColor(0.88f, 0.85f, 0.98f));
    BodyMesh->SetRelativeScale3D(FVector(0.32f, 0.36f, 1.32f)); // Slender articulated silhouette
    PatrolWaypoints = {
        FVector(-620, 1340, 470),
        FVector(0, 1340, 470),
        FVector(520, 1340, 470)
    };
}

void ATheMarionetteEnemy::BeginPlay()
{
    Super::BeginPlay();

    if (UWorld* World = GetWorld())
    {
        if (UMansionArchitectSubsystem* Arch = World->GetSubsystem<UMansionArchitectSubsystem>())
        {
            if (const auto* Def = Arch->GetCatalog().FindEnemy("the_marionette")) Config = *Def;
        }
    }
    Brain = MakeUnique<ShatteredCore::MarionetteBrain>(Config);

    if (UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
    {
        UMaterialInstanceDynamic* WoodMat = UMaterialInstanceDynamic::Create(BaseMat, this);
        WoodMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.38f, 0.28f, 0.20f));
        BodyMesh->SetMaterial(0, WoodMat);

        UMaterialInstanceDynamic* PorcelainMat = UMaterialInstanceDynamic::Create(BaseMat, this);
        PorcelainMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.85f, 0.82f, 0.78f));
        HeadMesh->SetMaterial(0, PorcelainMat);
    }
}

void ATheMarionetteEnemy::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (!Brain.IsValid()) return;

    const auto Input = BuildPerceptionInput(DeltaTime);
    const auto Decision = Brain->Update(Input);
    ExecuteDecision(Decision);

    if (Decision.bEmitVocalCue && GetWorld())
    {
        for (TActorIterator<AShatteredAudioDirector> It(GetWorld()); It; ++It)
        {
            It->PlayOneShot(EShatteredSfx::MarionetteClack, GetActorLocation());
            break;
        }
    }

    DrawDebugState(FString::Printf(TEXT("The Marionette [%s]"), *GetCurrentStateLabel()));
}

FString ATheMarionetteEnemy::GetCurrentStateLabel() const
{
    return Brain.IsValid() ? UTF8_TO_TCHAR(ShatteredCore::EnemyStateToString(Brain->GetState()).c_str()) : TEXT("Dormant");
}
