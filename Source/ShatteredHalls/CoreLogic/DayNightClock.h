#pragma once

#include "CoreLogic/CoreTypes.h"
#include <string>

namespace ShatteredCore
{

struct ClockStepEvents
{
    bool bDuskStarted = false;
    bool bNightStarted = false;
    bool bWitchingHourStarted = false;
    bool bDawnSurvived = false;
    bool bPhaseChanged = false;
    TimePhase NewPhase = TimePhase::Day;
};

class DayNightClock
{
public:
    // At TimeScale = 1.0, a full 24h game day takes 12 real minutes (720 real seconds -> 2 game minutes per real second).
    DayNightClock();

    void Reset();
    ClockStepEvents Advance(double RealDeltaSeconds);

    void SetTimeOfDay(double Hour);
    void SetDayNumber(int32_t Day);
    void SetNightsSurvived(int32_t Nights);
    void SetTimeScale(double Scale);

    int32_t GetDayNumber() const { return DayNumber; }
    double GetHourOfDay() const { return HourOfDay; }
    int32_t GetNightsSurvived() const { return NightsSurvived; }
    double GetTimeScale() const { return TimeScale; }

    TimePhase GetPhase() const;
    bool IsNight() const;
    bool IsWitchingHour() const;
    bool IsDay() const;

    double GetThreatMultiplier() const;
    // Normalized sun/moon elevation scalar: +1.0 at noon, 0.0 at 06:00/19:00, -1.0 at midnight.
    double GetDaylightFactor() const;
    std::string FormatClock() const;

private:
    int32_t DayNumber = 1;
    double HourOfDay = 8.0;
    int32_t NightsSurvived = 0;
    double TimeScale = 1.0;

    static TimePhase EvaluatePhase(double Hour);
};

} // namespace ShatteredCore
