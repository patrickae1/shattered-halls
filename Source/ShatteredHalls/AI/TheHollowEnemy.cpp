#include "AI/TheHollowEnemy.h"
#include "Core/MansionArchitectSubsystem.h"
#include "Audio/ShatteredAudioDirector.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "EngineUtils.h"

ATheHollowEnemy::ATheHollowEnemy()
{
    EerieEyeLight->SetLightColor(FLinearColor(0.85f, 0.25f, 0.20f));
    PatrolWaypoints = {
        FVector(-620, 1100, -240),
        FVector(-980, 420, 100),
        FVector(-120, 380, 100),
        FVector(360, 420, 100)
    };
}

void ATheHollowEnemy::BeginPlay()
{
    Super::BeginPlay();

    if (UWorld* World = GetWorld())
    {
        if (UMansionArchitectSubsystem* Arch = World->GetSubsystem<UMansionArchitectSubsystem>())
        {
            if (const auto* Def = Arch->GetCatalog().FindEnemy("the_hollow")) Config = *Def;
        }
    }
    Brain = MakeUnique<ShatteredCore::HollowBrain>(Config);

    if (UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
    {
        UMaterialInstanceDynamic* DarkMat = UMaterialInstanceDynamic::Create(BaseMat, this);
        DarkMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.04f, 0.04f, 0.05f));
        BodyMesh->SetMaterial(0, DarkMat);
        HeadMesh->SetMaterial(0, DarkMat);
    }
}

void ATheHollowEnemy::Tick(float DeltaTime)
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
            It->PlayOneShot(EShatteredSfx::HollowRasp, GetActorLocation());
            break;
        }
    }

    DrawDebugState(FString::Printf(TEXT("The Hollow [%s]"), *GetCurrentStateLabel()));
}

void ATheHollowEnemy::ApplyStagger(float Duration)
{
    if (Brain.IsValid()) Brain->Stagger(Duration);
}

FString ATheHollowEnemy::GetCurrentStateLabel() const
{
    return Brain.IsValid() ? UTF8_TO_TCHAR(ShatteredCore::EnemyStateToString(Brain->GetState()).c_str()) : TEXT("Dormant");
}
