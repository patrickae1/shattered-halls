#pragma once

#include "CoreLogic/CoreTypes.h"
#include "CoreLogic/SkillSystem.h"

namespace ShatteredCore
{

struct SanityUpdateInput
{
    double DeltaSeconds = 0.0;
    bool bInDarkness = false;
    bool bLanternActive = false;
    bool bInShelter = false;
    double ShelterComfort = 0.0; // 0..100
    bool bHasNearbyWard = false;
    bool bIsNight = false;
    bool bIsWitchingHour = false;
    double EnemyProximityDrain = 0.0;
    double CursedItemDrain = 0.0;
    bool bIsSprinting = false;
};

struct SanityUpdateResult
{
    double NewSanity = 100.0;
    SanityState State = SanityState::Lucid;
    HallucinationType TriggeredHallucination = HallucinationType::None;
    bool bStateChanged = false;
};

class SanitySystem
{
public:
    SanitySystem();

    void Reset();

    PlayerVitals& GetVitals() { return Vitals; }
    const PlayerVitals& GetVitals() const { return Vitals; }
    void SetVitals(const PlayerVitals& InVitals);

    SanityState GetSanityState() const;
    double GetVignetteIntensity() const;
    double GetDesaturationAmount() const;

    SanityUpdateResult Update(const SanityUpdateInput& Input, const SkillSystem& Skills);

    void RestInShelter(double MinutesSlept, double ShelterComfort, const SkillSystem& Skills);
    void ApplyItemEffect(double SanityDelta, double HealthDelta, double HungerDelta, double FuelValue);
    void TakeDamage(double Amount);
    void RestoreStamina(double Delta);

private:
    PlayerVitals Vitals;
    double HallucinationCooldown = 14.0;
    uint32_t HallucinationCounter = 0;
};

} // namespace ShatteredCore
