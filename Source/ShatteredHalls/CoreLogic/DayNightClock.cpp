#include "CoreLogic/DayNightClock.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace ShatteredCore
{

DayNightClock::DayNightClock()
{
    Reset();
}

void DayNightClock::Reset()
{
    DayNumber = 1;
    HourOfDay = 8.0;
    NightsSurvived = 0;
    TimeScale = 1.0;
}

TimePhase DayNightClock::EvaluatePhase(double Hour)
{
    if (Hour >= 0.0 && Hour < 3.0) return TimePhase::WitchingHour;
    if (Hour >= 3.0 && Hour < 6.0) return TimePhase::Night;
    if (Hour >= 6.0 && Hour < 7.5) return TimePhase::Dawn;
    if (Hour >= 7.5 && Hour < 18.0) return TimePhase::Day;
    if (Hour >= 18.0 && Hour < 19.0) return TimePhase::Dusk;
    return TimePhase::Night; // 19.0 .. 24.0
}

ClockStepEvents DayNightClock::Advance(double RealDeltaSeconds)
{
    ClockStepEvents Ev;
    if (RealDeltaSeconds <= 0.0 || TimeScale <= 0.0)
    {
        Ev.NewPhase = GetPhase();
        return Ev;
    }

    const double BaseHoursPerRealSecond = 24.0 / 720.0; // 12 real minutes per 24h day at 1x
    const TimePhase OldPhase = GetPhase();
    const double OldHour = HourOfDay;

    HourOfDay += RealDeltaSeconds * BaseHoursPerRealSecond * TimeScale;
    while (HourOfDay >= 24.0)
    {
        HourOfDay -= 24.0;
        ++DayNumber;
    }

    const TimePhase NewPhase = GetPhase();
    Ev.NewPhase = NewPhase;
    if (NewPhase != OldPhase)
    {
        Ev.bPhaseChanged = true;
        if (NewPhase == TimePhase::Dusk) Ev.bDuskStarted = true;
        if (NewPhase == TimePhase::Night && OldPhase == TimePhase::Dusk) Ev.bNightStarted = true;
        if (NewPhase == TimePhase::WitchingHour) Ev.bWitchingHourStarted = true;
        if (NewPhase == TimePhase::Dawn)
        {
            Ev.bDawnSurvived = true;
            ++NightsSurvived;
        }
    }
    // Also detect direct jump across 6 AM on large delta steps
    else if (OldHour < 6.0 && HourOfDay >= 6.0)
    {
        Ev.bDawnSurvived = true;
        ++NightsSurvived;
    }

    return Ev;
}

void DayNightClock::SetTimeOfDay(double Hour)
{
    double Wrapped = std::fmod(Hour, 24.0);
    if (Wrapped < 0.0) Wrapped += 24.0;
    HourOfDay = Wrapped;
}

void DayNightClock::SetDayNumber(int32_t Day)
{
    DayNumber = std::max(1, Day);
}

void DayNightClock::SetNightsSurvived(int32_t Nights)
{
    NightsSurvived = std::max(0, Nights);
}

void DayNightClock::SetTimeScale(double Scale)
{
    TimeScale = std::clamp(Scale, 0.0, 240.0);
}

TimePhase DayNightClock::GetPhase() const
{
    return EvaluatePhase(HourOfDay);
}

bool DayNightClock::IsNight() const
{
    return HourOfDay >= 19.0 || HourOfDay < 6.0;
}

bool DayNightClock::IsWitchingHour() const
{
    return HourOfDay >= 0.0 && HourOfDay < 3.0;
}

bool DayNightClock::IsDay() const
{
    return !IsNight();
}

double DayNightClock::GetThreatMultiplier() const
{
    if (IsWitchingHour()) return 1.85;
    if (IsNight()) return 1.35;
    if (GetPhase() == TimePhase::Dusk) return 1.15;
    return 1.0;
}

double DayNightClock::GetDaylightFactor() const
{
    // Peak at 12:30, fade out sharply between 18:00-19:30, fade in between 05:30-07:00
    if (HourOfDay >= 7.0 && HourOfDay <= 18.0)
    {
        const double T = (HourOfDay - 12.5) / 5.5;
        return std::clamp(1.0 - 0.35 * T * T, 0.35, 1.0);
    }
    if (HourOfDay > 18.0 && HourOfDay < 19.5)
    {
        const double T = (HourOfDay - 18.0) / 1.5;
        return std::clamp(0.35 * (1.0 - T), 0.0, 0.35);
    }
    if (HourOfDay >= 5.5 && HourOfDay < 7.0)
    {
        const double T = (HourOfDay - 5.5) / 1.5;
        return std::clamp(0.35 * T, 0.0, 0.35);
    }
    return 0.0;
}

std::string DayNightClock::FormatClock() const
{
    const int32_t TotalMinutes = static_cast<int32_t>(HourOfDay * 60.0) % (24 * 60);
    int32_t H24 = TotalMinutes / 60;
    const int32_t M = TotalMinutes % 60;
    const char* AmPm = H24 >= 12 ? "PM" : "AM";
    int32_t H12 = H24 % 12;
    if (H12 == 0) H12 = 12;

    char Buf[32];
    std::snprintf(Buf, sizeof(Buf), "%02d:%02d %s", H12, M, AmPm);
    return Buf;
}

} // namespace ShatteredCore
