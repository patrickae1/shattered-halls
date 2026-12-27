#include "Player/SanityComponent.h"
#include "Player/ShatteredHallsCharacter.h"
#include "Player/InventoryComponent.h"
#include "Player/SkillProgressionComponent.h"
#include "Player/BuildPlacementComponent.h"
#include "Core/DayNightSubsystem.h"
#include "Core/MansionArchitectSubsystem.h"
#include "Audio/ShatteredAudioDirector.h"
#include "AI/ShatteredEnemyBase.h"
#include "Engine/PostProcessVolume.h"
#include "EngineUtils.h"

USanityComponent::USanityComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void USanityComponent::SetShelterContext(bool bInside, float ComfortScore)
{
    bInShelter = bInside;
    CurrentShelterComfort = ComfortScore;
}

FString USanityComponent::GetSanityStateLabel() const
{
    return UTF8_TO_TCHAR(ShatteredCore::SanityStateToString(System.GetSanityState()).c_str());
}

void USanityComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    AShatteredHallsCharacter* Char = Cast<AShatteredHallsCharacter>(GetOwner());
    UWorld* World = GetWorld();
    if (!Char || !World || !Char->GetSkillComponent()) return;

    const UDayNightSubsystem* Clock = World->GetSubsystem<UDayNightSubsystem>();
    ShatteredCore::SanityUpdateInput Input;
    Input.DeltaSeconds = DeltaTime;
    Input.bIsNight = Clock ? Clock->IsNight() : false;
    Input.bIsWitchingHour = Clock ? Clock->IsWitchingHour() : false;
    Input.bLanternActive = Char->IsLanternLit();
    Input.bInDarkness = Input.bIsNight && !bInShelter && !Input.bLanternActive;
    Input.bInShelter = bInShelter;
    Input.ShelterComfort = CurrentShelterComfort;
    Input.bIsSprinting = Char->IsSprinting();

    if (bInShelter && Char->GetBuildComponent())
    {
        CurrentShelterComfort = static_cast<float>(Char->GetBuildComponent()->GetCoreSystem().ComputeShelterComfort("shelter_bedroom"));
        Input.ShelterComfort = CurrentShelterComfort;
    }

    if (Char->GetBuildComponent())
    {
        const FVector Loc = Char->GetActorLocation();
        Input.bHasNearbyWard = Char->GetBuildComponent()->GetCoreSystem().IsPointInsideWard({Loc.X, Loc.Y, Loc.Z}, 420.0);
    }

    if (Char->GetInventoryComponent())
    {
        Input.CursedItemDrain = Char->GetInventoryComponent()->GetCursedSanityDrainRate();
    }

    // Enemy proximity dread aura
    for (TActorIterator<AShatteredEnemyBase> It(World); It; ++It)
    {
        if (It->IsActiveThreat())
        {
            const float Dist = FVector::Dist(Char->GetActorLocation(), It->GetActorLocation());
            if (Dist < It->GetSanityAuraRadius())
            {
                const float T = 1.0f - (Dist / It->GetSanityAuraRadius());
                Input.EnemyProximityDrain += It->GetSanityDrainPerSec() * T;
            }
        }
    }

    const ShatteredCore::SanityUpdateResult Res = System.Update(Input, Char->GetSkillComponent()->GetCoreSystem());
    if (Res.TriggeredHallucination != ShatteredCore::HallucinationType::None)
    {
        TriggerHallucination(Res.TriggeredHallucination);
    }
    ApplyPostProcessFeedback();
}

void USanityComponent::ApplyPostProcessFeedback()
{
    UWorld* World = GetWorld();
    if (!World) return;
    // Deliberately avoids FOV warp, camera roll, or nausea-inducing screen shake
    const float Vig = static_cast<float>(System.GetVignetteIntensity());
    const float Desat = static_cast<float>(System.GetDesaturationAmount());

    for (TActorIterator<APostProcessVolume> It(World); It; ++It)
    {
        It->Settings.bOverride_VignetteIntensity = true;
        It->Settings.VignetteIntensity = Vig;
        It->Settings.bOverride_ColorSaturation = true;
        const float Sat = 1.0f - Desat;
        It->Settings.ColorSaturation = FVector4(Sat, Sat, Sat, 1.0f);
        break;
    }
}

void USanityComponent::TriggerHallucination(ShatteredCore::HallucinationType Type)
{
    UWorld* World = GetWorld();
    AShatteredHallsCharacter* Char = Cast<AShatteredHallsCharacter>(GetOwner());
    if (!World || !Char) return;

    const FString Msg = UTF8_TO_TCHAR(ShatteredCore::HallucinationToString(Type).c_str());
    if (!Msg.IsEmpty()) Char->PushNotification(Msg);

    if (Type == ShatteredCore::HallucinationType::MovingPainting)
    {
        if (UMansionArchitectSubsystem* Arch = World->GetSubsystem<UMansionArchitectSubsystem>())
        {
            Arch->TiltRandomPainting();
        }
    }

    for (TActorIterator<AShatteredAudioDirector> It(World); It; ++It)
    {
        const FVector Offset(FMath::RandRange(-360.0f, 360.0f), FMath::RandRange(-360.0f, 360.0f), 0.0f);
        const FVector Pos = Char->GetActorLocation() + Offset;
        switch (Type)
        {
            case ShatteredCore::HallucinationType::Whispers: It->PlayOneShot(EShatteredSfx::Whisper, Pos); break;
            case ShatteredCore::HallucinationType::FalseFootsteps: It->PlayOneShot(EShatteredSfx::FootstepWood, Pos); break;
            case ShatteredCore::HallucinationType::DistantKnocking: It->PlayOneShot(EShatteredSfx::DistantKnock, Pos); break;
            default: It->PlayOneShot(EShatteredSfx::FloorCreak, Pos); break;
        }
        break;
    }
}
