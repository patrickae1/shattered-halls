#include "CoreLogic/SanitySystem.h"
#include <algorithm>
#include <cmath>

namespace ShatteredCore
{

SanitySystem::SanitySystem()
{
    Reset();
}

void SanitySystem::Reset()
{
    Vitals = PlayerVitals{};
    HallucinationCooldown = 14.0;
    HallucinationCounter = 0;
}

void SanitySystem::SetVitals(const PlayerVitals& InVitals)
{
    Vitals = InVitals;
    Vitals.Health = std::clamp(Vitals.Health, 0.0, Vitals.MaxHealth);
    Vitals.Stamina = std::clamp(Vitals.Stamina, 0.0, Vitals.MaxStamina);
    Vitals.Sanity = std::clamp(Vitals.Sanity, 0.0, Vitals.MaxSanity);
    Vitals.Hunger = std::clamp(Vitals.Hunger, 0.0, 100.0);
    Vitals.Fatigue = std::clamp(Vitals.Fatigue, 0.0, 100.0);
    Vitals.LanternFuel = std::clamp(Vitals.LanternFuel, 0.0, 100.0);
}

SanityState SanitySystem::GetSanityState() const
{
    if (Vitals.Sanity >= 75.0) return SanityState::Lucid;
    if (Vitals.Sanity >= 45.0) return SanityState::Unsettled;
    if (Vitals.Sanity >= 20.0) return SanityState::Frayed;
    return SanityState::Fractured;
}

double SanitySystem::GetVignetteIntensity() const
{
    // Subtle, non-disorienting edge darkening only. No motion sickness warping.
    const double Deficit = std::clamp((100.0 - Vitals.Sanity) / 100.0, 0.0, 1.0);
    return 0.25 + Deficit * 0.45;
}

double SanitySystem::GetDesaturationAmount() const
{
    const double Deficit = std::clamp((75.0 - Vitals.Sanity) / 75.0, 0.0, 1.0);
    return Deficit * 0.38;
}

SanityUpdateResult SanitySystem::Update(const SanityUpdateInput& Input, const SkillSystem& Skills)
{
    SanityUpdateResult Res;
    const SanityState OldState = GetSanityState();
    const double Dt = std::max(0.0, Input.DeltaSeconds);

    // Lantern fuel consumption
    if (Vitals.bLanternOn && Input.bLanternActive)
    {
        Vitals.LanternFuel = std::max(0.0, Vitals.LanternFuel - 0.16 * Dt);
        if (Vitals.LanternFuel <= 0.01)
        {
            Vitals.bLanternOn = false;
        }
    }

    // Stamina drain / recovery
    if (Input.bIsSprinting)
    {
        Vitals.Stamina = std::max(0.0, Vitals.Stamina - 18.0 * Dt);
    }
    else
    {
        const double RegRate = Vitals.Hunger > 20.0 ? 15.0 : 8.0;
        Vitals.Stamina = std::min(Vitals.MaxStamina, Vitals.Stamina + RegRate * Dt);
    }

    // Hunger & fatigue drift slowly
    Vitals.Hunger = std::max(0.0, Vitals.Hunger - (Input.bIsSprinting ? 0.16 : 0.07) * Dt);
    Vitals.Fatigue = std::min(100.0, Vitals.Fatigue + (Input.bIsNight ? 0.11 : 0.06) * Dt);

    if (Vitals.Hunger <= 0.1)
    {
        Vitals.Health = std::max(0.0, Vitals.Health - 0.5 * Dt);
    }

    // Sanity calculation
    double Drain = 0.0;
    double Recover = 0.0;

    if (Input.bInDarkness && !Input.bLanternActive) Drain += 1.45;
    if (Input.bIsNight && !Input.bInShelter) Drain += 0.65;
    if (Input.bIsWitchingHour) Drain += Input.bInShelter ? 0.25 : 1.15;
    if (Vitals.Fatigue > 75.0) Drain += 0.55;
    if (Vitals.Hunger < 20.0) Drain += 0.35;
    Drain += std::max(0.0, Input.EnemyProximityDrain);
    Drain += std::max(0.0, Input.CursedItemDrain);

    if (Input.bInShelter)
    {
        Recover += (0.55 + (Input.ShelterComfort / 100.0) * 1.45) * Skills.GetSanityRecoveryBonus();
    }
    if (Input.bHasNearbyWard)
    {
        Recover += 0.6 * Skills.GetSanityRecoveryBonus();
    }
    if (Input.bLanternActive && !Input.bIsNight)
    {
        Recover += 0.25;
    }

    // Mental Resilience dampens drain mildly
    const double DrainMitigation = std::max(0.55, 1.0 - 0.05 * (Skills.GetLevel(SkillType::MentalResilience) - 1));
    const double NetDelta = (Recover - Drain * DrainMitigation) * Dt;
    Vitals.Sanity = std::clamp(Vitals.Sanity + NetDelta, 0.0, Vitals.MaxSanity);

    const SanityState NewState = GetSanityState();
    Res.NewSanity = Vitals.Sanity;
    Res.State = NewState;
    Res.bStateChanged = (NewState != OldState);

    // Deterministic hallucination scheduler — respects safety of well-lit warded shelter
    const bool bAllowHallucination = (NewState != SanityState::Lucid) &&
        !(Input.bInShelter && Input.bHasNearbyWard && Input.ShelterComfort >= 70.0 && NewState != SanityState::Fractured);

    if (bAllowHallucination)
    {
        HallucinationCooldown -= Dt;
        if (HallucinationCooldown <= 0.0)
        {
            static constexpr HallucinationType Cycle[] = {
                HallucinationType::Whispers,
                HallucinationType::FalseFootsteps,
                HallucinationType::MovingPainting,
                HallucinationType::DistantKnocking,
                HallucinationType::PeripheralApparition,
                HallucinationType::FurnitureShift
            };
            Res.TriggeredHallucination = Cycle[HallucinationCounter % 6];
            ++HallucinationCounter;

            switch (NewState)
            {
                case SanityState::Unsettled: HallucinationCooldown = 24.0; break;
                case SanityState::Frayed: HallucinationCooldown = 14.0; break;
                case SanityState::Fractured: HallucinationCooldown = 7.5; break;
                default: HallucinationCooldown = 28.0; break;
            }
        }
    }

    return Res;
}

void SanitySystem::RestInShelter(double MinutesSlept, double ShelterComfort, const SkillSystem& Skills)
{
    const double Hours = std::max(0.0, MinutesSlept) / 60.0;
    const double ComfortMult = 0.7 + (ShelterComfort / 100.0) * 0.8;
    const double ResBonus = Skills.GetSanityRecoveryBonus();

    Vitals.Fatigue = std::clamp(Vitals.Fatigue - 28.0 * Hours * ComfortMult, 0.0, 100.0);
    Vitals.Sanity = std::clamp(Vitals.Sanity + 18.0 * Hours * ComfortMult * ResBonus, 0.0, Vitals.MaxSanity);
    Vitals.Health = std::clamp(Vitals.Health + 10.0 * Hours * ComfortMult, 0.0, Vitals.MaxHealth);
    Vitals.Hunger = std::clamp(Vitals.Hunger - 4.0 * Hours, 0.0, 100.0);
}

void SanitySystem::ApplyItemEffect(double SanityDelta, double HealthDelta, double HungerDelta, double FuelValue)
{
    Vitals.Sanity = std::clamp(Vitals.Sanity + SanityDelta, 0.0, Vitals.MaxSanity);
    Vitals.Health = std::clamp(Vitals.Health + HealthDelta, 0.0, Vitals.MaxHealth);
    Vitals.Hunger = std::clamp(Vitals.Hunger + HungerDelta, 0.0, 100.0);
    if (FuelValue > 0.0)
    {
        Vitals.LanternFuel = std::clamp(Vitals.LanternFuel + FuelValue, 0.0, 100.0);
        Vitals.bLanternOn = true;
    }
}

void SanitySystem::TakeDamage(double Amount)
{
    if (Amount <= 0.0) return;
    Vitals.Health = std::max(0.0, Vitals.Health - Amount);
    Vitals.Sanity = std::max(0.0, Vitals.Sanity - Amount * 0.25);
}

void SanitySystem::RestoreStamina(double Delta)
{
    Vitals.Stamina = std::clamp(Vitals.Stamina + Delta, 0.0, Vitals.MaxStamina);
}

} // namespace ShatteredCore
