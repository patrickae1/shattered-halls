#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CoreLogic/DayNightClock.h"
#include "DayNightSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTimePhaseChanged, FString, NewPhaseName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNightSurvived, int32, NightsSurvivedCount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnSimpleClockEvent);

UCLASS()
class SHATTEREDHALLS_API UDayNightSubsystem : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;

    UPROPERTY(BlueprintAssignable, Category="Time")
    FOnTimePhaseChanged OnPhaseChanged;

    UPROPERTY(BlueprintAssignable, Category="Time")
    FOnNightSurvived OnNightSurvived;

    UPROPERTY(BlueprintAssignable, Category="Time")
    FOnSimpleClockEvent OnDuskStarted;

    UPROPERTY(BlueprintAssignable, Category="Time")
    FOnSimpleClockEvent OnNightStarted;

    UPROPERTY(BlueprintAssignable, Category="Time")
    FOnSimpleClockEvent OnWitchingHourStarted;

    UFUNCTION(BlueprintCallable, Category="Time")
    void SetTimeOfDay(float Hour);

    UFUNCTION(BlueprintCallable, Category="Time")
    void SetTimeScale(float Scale);

    UFUNCTION(BlueprintPure, Category="Time")
    float GetTimeScale() const { return static_cast<float>(Clock.GetTimeScale()); }

    UFUNCTION(BlueprintPure, Category="Time")
    float GetHourOfDay() const { return static_cast<float>(Clock.GetHourOfDay()); }

    UFUNCTION(BlueprintPure, Category="Time")
    int32 GetDayNumber() const { return Clock.GetDayNumber(); }

    UFUNCTION(BlueprintPure, Category="Time")
    int32 GetNightsSurvived() const { return Clock.GetNightsSurvived(); }

    UFUNCTION(BlueprintPure, Category="Time")
    bool IsNight() const { return Clock.IsNight(); }

    UFUNCTION(BlueprintPure, Category="Time")
    bool IsWitchingHour() const { return Clock.IsWitchingHour(); }

    UFUNCTION(BlueprintPure, Category="Time")
    float GetThreatMultiplier() const { return static_cast<float>(Clock.GetThreatMultiplier()); }

    UFUNCTION(BlueprintPure, Category="Time")
    float GetDaylightFactor() const { return static_cast<float>(Clock.GetDaylightFactor()); }

    UFUNCTION(BlueprintPure, Category="Time")
    FString GetFormattedClock() const;

    UFUNCTION(BlueprintPure, Category="Time")
    FString GetPhaseLabel() const;

    const ShatteredCore::DayNightClock& GetCoreClock() const { return Clock; }
    ShatteredCore::DayNightClock& GetMutableClock() { return Clock; }

    void RestoreState(int32 Day, float Hour, int32 Nights, float Scale);
    void ApplyWorldLighting(float DeltaTime);

private:
    ShatteredCore::DayNightClock Clock;
    float FlickerAccumulator = 0.0f;
    TArray<TWeakObjectPtr<class ULightComponent>> CachedInteriorLights;
    bool bLightsCached = false;

    void EnsureLightsCached();
};
