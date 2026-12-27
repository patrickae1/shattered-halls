#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ShatteredHallsGameMode.generated.h"

UCLASS()
class SHATTEREDHALLS_API AShatteredHallsGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AShatteredHallsGameMode();

    virtual void BeginPlay() override;
    virtual void StartPlay() override;

    UFUNCTION(BlueprintCallable, Category="Enemies")
    void SpawnNightEntitiesIfNeeded(bool bForceNow = false);

private:
    UFUNCTION()
    void HandleNightStarted();

    UFUNCTION()
    void HandleDawnSurvived(int32 NightsSurvived);
};
