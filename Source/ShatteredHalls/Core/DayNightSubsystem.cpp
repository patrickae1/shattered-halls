#include "Core/DayNightSubsystem.h"
#include "Core/ShatteredHallsUserSettings.h"
#include "ShatteredHalls.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "EngineUtils.h"

void UDayNightSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Clock.Reset();
    if (UShatteredHallsUserSettings* Settings = UShatteredHallsUserSettings::GetShatteredSettings())
    {
        Clock.SetTimeScale(Settings->DayNightTimeScale);
    }
}

TStatId UDayNightSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UDayNightSubsystem, STATGROUP_Tickables);
}

void UDayNightSubsystem::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    const ShatteredCore::ClockStepEvents Ev = Clock.Advance(DeltaTime);
    if (Ev.bPhaseChanged)
    {
        const FString PhaseName = GetPhaseLabel();
        UE_LOG(LogShatteredHalls, Log, TEXT("Time phase changed: %s (Day %d %s)"), *PhaseName, Clock.GetDayNumber(), *GetFormattedClock());
        OnPhaseChanged.Broadcast(PhaseName);
    }
    if (Ev.bDuskStarted) OnDuskStarted.Broadcast();
    if (Ev.bNightStarted) OnNightStarted.Broadcast();
    if (Ev.bWitchingHourStarted) OnWitchingHourStarted.Broadcast();
    if (Ev.bDawnSurvived) OnNightSurvived.Broadcast(Clock.GetNightsSurvived());

    ApplyWorldLighting(DeltaTime);
}

void UDayNightSubsystem::SetTimeOfDay(float Hour)
{
    const ShatteredCore::TimePhase Prev = Clock.GetPhase();
    const bool bWasNight = Clock.IsNight();
    Clock.SetTimeOfDay(Hour);
    const ShatteredCore::TimePhase Next = Clock.GetPhase();
    if (Next != Prev)
    {
        OnPhaseChanged.Broadcast(GetPhaseLabel());
    }
    if (!bWasNight && Clock.IsNight())
    {
        OnNightStarted.Broadcast();
    }
    if (Clock.IsWitchingHour())
    {
        OnWitchingHourStarted.Broadcast();
    }
    ApplyWorldLighting(0.016f);
}

void UDayNightSubsystem::SetTimeScale(float Scale)
{
    Clock.SetTimeScale(Scale);
    if (UShatteredHallsUserSettings* Settings = UShatteredHallsUserSettings::GetShatteredSettings())
    {
        Settings->SetDayNightTimeScale(static_cast<float>(Clock.GetTimeScale()));
    }
}

FString UDayNightSubsystem::GetFormattedClock() const
{
    return UTF8_TO_TCHAR(Clock.FormatClock().c_str());
}

FString UDayNightSubsystem::GetPhaseLabel() const
{
    return UTF8_TO_TCHAR(ShatteredCore::TimePhaseToString(Clock.GetPhase()).c_str());
}

void UDayNightSubsystem::RestoreState(int32 Day, float Hour, int32 Nights, float Scale)
{
    Clock.SetDayNumber(Day);
    Clock.SetTimeOfDay(Hour);
    Clock.SetNightsSurvived(Nights);
    Clock.SetTimeScale(Scale);
    ApplyWorldLighting(0.016f);
}

void UDayNightSubsystem::EnsureLightsCached()
{
    if (bLightsCached || !GetWorld()) return;
    bLightsCached = true;
    for (TActorIterator<AActor> It(GetWorld()); It; ++It)
    {
        if (It->ActorHasTag(TEXT("FlickerLight")))
        {
            TInlineComponentArray<UPointLightComponent*> Lights;
            It->GetComponents(Lights);
            for (UPointLightComponent* L : Lights)
            {
                CachedInteriorLights.Add(L);
            }
        }
    }
}

void UDayNightSubsystem::ApplyWorldLighting(float DeltaTime)
{
    UWorld* World = GetWorld();
    if (!World) return;

    const float Daylight = GetDaylightFactor();
    const bool bNight = IsNight();
    const bool bWitching = IsWitchingHour();
    FlickerAccumulator += DeltaTime;

    for (TActorIterator<ADirectionalLight> It(World); It; ++It)
    {
        if (UDirectionalLightComponent* Comp = Cast<UDirectionalLightComponent>(It->GetLightComponent()))
        {
            // Warm slate afternoon sunlight fading to eerie silver-blue moonlight
            const FLinearColor DayColor(0.95f, 0.88f, 0.76f);
            const FLinearColor MoonColor(0.32f, 0.42f, 0.65f);
            Comp->SetLightColor(FMath::Lerp(MoonColor, DayColor, Daylight));
            Comp->SetIntensity(FMath::Lerp(bWitching ? 0.45f : 0.75f, 3.2f, Daylight));
        }
    }

    for (TActorIterator<ASkyLight> It(World); It; ++It)
    {
        if (USkyLightComponent* Comp = It->GetLightComponent())
        {
            Comp->SetIntensity(FMath::Lerp(bWitching ? 0.14f : 0.25f, 0.95f, Daylight));
        }
    }

    for (TActorIterator<AExponentialHeightFog> It(World); It; ++It)
    {
        if (UExponentialHeightFogComponent* Fog = It->GetComponent())
        {
            Fog->SetFogDensity(FMath::Lerp(bWitching ? 0.045f : 0.032f, 0.012f, Daylight));
            const FLinearColor DayFog(0.28f, 0.30f, 0.34f);
            const FLinearColor NightFog(0.05f, 0.08f, 0.13f);
            Fog->SetFogInscatteringColor(FMath::Lerp(NightFog, DayFog, Daylight));
        }
    }

    EnsureLightsCached();
    if (bNight)
    {
        for (int32 I = 0; I < CachedInteriorLights.Num(); ++I)
        {
            if (ULightComponent* L = CachedInteriorLights[I].Get())
            {
                const float Wave = FMath::Sin(FlickerAccumulator * (bWitching ? 17.0f : 9.0f) + I * 1.9f);
                const float Drop = (Wave < -0.78f) ? 0.25f : 1.0f;
                const bool bIsShelter = (L->GetOwner() && L->GetOwner()->ActorHasTag(TEXT("ShelterLight")));
                const float Base = bIsShelter ? 1800.0f : 1200.0f;
                L->SetIntensity(Base * (bIsShelter ? (0.9f + 0.1f * Wave) : Drop));
            }
        }
    }
}
