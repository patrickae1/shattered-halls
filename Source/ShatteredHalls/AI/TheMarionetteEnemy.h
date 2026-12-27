#pragma once

#include "CoreMinimal.h"
#include "AI/ShatteredEnemyBase.h"
#include "TheMarionetteEnemy.generated.h"

UCLASS()
class SHATTEREDHALLS_API ATheMarionetteEnemy : public AShatteredEnemyBase
{
    GENERATED_BODY()

public:
    ATheMarionetteEnemy();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual FString GetCurrentStateLabel() const override;

private:
    TUniquePtr<ShatteredCore::MarionetteBrain> Brain;
};
