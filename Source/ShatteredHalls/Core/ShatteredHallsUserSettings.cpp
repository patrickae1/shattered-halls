#include "Core/ShatteredHallsUserSettings.h"
#include "Engine/Engine.h"

UShatteredHallsUserSettings::UShatteredHallsUserSettings()
{
    DayNightTimeScale = 1.0f;
    MasterVolume = 0.85f;
    MouseSensitivity = 0.8f;
    bInvertY = false;
    bSteamDeckMode = false;
}

UShatteredHallsUserSettings* UShatteredHallsUserSettings::GetShatteredSettings()
{
    if (!GEngine) return nullptr;
    return Cast<UShatteredHallsUserSettings>(GEngine->GetGameUserSettings());
}

void UShatteredHallsUserSettings::ApplyQualityPreset(int32 Level)
{
    const int32 Clamped = FMath::Clamp(Level, 0, 3);
    bSteamDeckMode = (Clamped == 0);
    SetOverallScalabilityLevel(Clamped);
    ApplySettings(false);
}

void UShatteredHallsUserSettings::ApplySteamDeckPreset()
{
    bSteamDeckMode = true;
    SetScreenResolution(FIntPoint(1280, 800));
    SetFullscreenMode(EWindowMode::Fullscreen);
    SetVSyncEnabled(true);
    SetFrameRateLimit(40.0f);
    SetOverallScalabilityLevel(0);
    SetPostProcessingQuality(1);
    SetTextureQuality(2);
    ApplySettings(false);
}

void UShatteredHallsUserSettings::SetDayNightTimeScale(float NewScale)
{
    DayNightTimeScale = FMath::Clamp(NewScale, 0.25f, 120.0f);
    SaveSettings();
}
