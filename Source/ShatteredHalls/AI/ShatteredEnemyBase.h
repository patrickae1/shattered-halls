#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CoreLogic/CoreTypes.h"
#include "CoreLogic/EnemyBrainCore.h"
#include "ShatteredEnemyBase.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;

UCLASS(Abstract)
class SHATTEREDHALLS_API AShatteredEnemyBase : public ACharacter
{
    GENERATED_BODY()

public:
    AShatteredEnemyBase();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

    virtual bool IsActiveThreat() const;
    float GetSanityAuraRadius() const { return static_cast<float>(Config.SanityAuraRadius); }
    float GetSanityDrainPerSec() const { return static_cast<float>(Config.SanityDrainPerSec); }
    virtual void ApplyStagger(float Duration) {}
    virtual FString GetCurrentStateLabel() const { return TEXT("Dormant"); }

protected:
    UPROPERTY(VisibleAnywhere, Category="Visuals")
    UStaticMeshComponent* BodyMesh;

    UPROPERTY(VisibleAnywhere, Category="Visuals")
    UStaticMeshComponent* HeadMesh;

    UPROPERTY(VisibleAnywhere, Category="Visuals")
    UPointLightComponent* EerieEyeLight;

    ShatteredCore::EnemyDef Config;
    TArray<FVector> PatrolWaypoints;
    int32 PatrolIndex = 0;

    ShatteredCore::EnemyPerceptionInput BuildPerceptionInput(float DeltaTime);
    void ExecuteDecision(const ShatteredCore::EnemyDecision& Decision);
    void MoveTowardWithNavFallback(const FVector& Target, float Speed);
    void DrawDebugState(const FString& Label) const;
    bool HasLineOfSightTo(const AActor* Target) const;
};
