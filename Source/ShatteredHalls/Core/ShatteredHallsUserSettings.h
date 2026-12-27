#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "ShatteredHallsUserSettings.generated.h"

UCLASS(config=GameUserSettings)
class SHATTEREDHALLS_API UShatteredHallsUserSettings : public UGameUserSettings
{
    GENERATED_BODY()

public:
    UShatteredHallsUserSettings();

    UPROPERTY(Config, BlueprintReadWrite, Category="Gameplay")
    float DayNightTimeScale = 1.0f;

    UPROPERTY(Config, BlueprintReadWrite, Category="Audio")
    float MasterVolume = 0.85f;

    UPROPERTY(Config, BlueprintReadWrite, Category="Controls")
    float MouseSensitivity = 0.8f;

    UPROPERTY(Config, BlueprintReadWrite, Category="Controls")
    bool bInvertY = false;

    UPROPERTY(Config, BlueprintReadWrite, Category="Graphics")
    bool bSteamDeckMode = false;

    UFUNCTION(BlueprintCallable, Category="Settings")
    static UShatteredHallsUserSettings* GetShatteredSettings();

    UFUNCTION(BlueprintCallable, Category="Settings")
    void ApplyQualityPreset(int32 Level);

    UFUNCTION(BlueprintCallable, Category="Settings")
    void ApplySteamDeckPreset();

    UFUNCTION(BlueprintCallable, Category="Settings")
    void SetDayNightTimeScale(float NewScale);
};
