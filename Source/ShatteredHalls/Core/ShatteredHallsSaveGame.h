#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "ShatteredHallsSaveGame.generated.h"

UCLASS()
class SHATTEREDHALLS_API UShatteredHallsSaveGame : public USaveGame
{
    GENERATED_BODY()

public:
    UPROPERTY(VisibleAnywhere, Category="Save")
    int32 SchemaVersion = 1;

    UPROPERTY(VisibleAnywhere, Category="Save")
    FString SerializedSnapshotJson;

    UPROPERTY(VisibleAnywhere, Category="Save")
    FDateTime SavedAtUtc;
};
