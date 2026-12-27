#pragma once

#include "CoreMinimal.h"
#include "AI/ShatteredEnemyBase.h"
#include "TheHollowEnemy.generated.h"

UCLASS()
class SHATTEREDHALLS_API ATheHollowEnemy : public AShatteredEnemyBase
{
    GENERATED_BODY()

public:
    ATheHollowEnemy();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual void ApplyStagger(float Duration) override;
    virtual FString GetCurrentStateLabel() const override;

private:
    TUniquePtr<ShatteredCore::HollowBrain> Brain;
};
