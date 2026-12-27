#include "Audio/ShatteredAudioDirector.h"
#include "Core/DayNightSubsystem.h"
#include "Core/ShatteredHallsUserSettings.h"
#include "Player/ShatteredHallsCharacter.h"
#include "Player/SanityComponent.h"
#include "AI/ShatteredEnemyBase.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Sound/SoundWave.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"

AShatteredAudioDirector::AShatteredAudioDirector()
{
    PrimaryActorTick.bCanEverTick = true;

    AmbientMusicComp = CreateDefaultSubobject<UAudioComponent>(TEXT("AmbientMusicComp"));
    RootComponent = AmbientMusicComp;
    AmbientMusicComp->bAutoActivate = false;
    AmbientMusicComp->bIsUISound = true;
}

void AShatteredAudioDirector::BeginPlay()
{
    Super::BeginPlay();
    LoadOptionalImportedSfx();

    ProceduralBedWave = NewObject<USoundWaveProcedural>(this);
    ProceduralBedWave->SetSampleRate(SampleRate);
    ProceduralBedWave->NumChannels = 1;
    ProceduralBedWave->Duration = INDEFINITELY_LOOPING_DURATION;
    ProceduralBedWave->SoundGroup = SOUNDGROUP_Music;
    ProceduralBedWave->bLooping = false;

    AmbientMusicComp->SetSound(ProceduralBedWave);
    QueueAdaptiveAmbientChunk(0.15f, 0.0f);
    AmbientMusicComp->Play();
}

void AShatteredAudioDirector::LoadOptionalImportedSfx()
{
    auto TryLoad = [&](EShatteredSfx Key, const TCHAR* Path)
    {
        if (USoundWave* Wave = LoadObject<USoundWave>(nullptr, Path))
        {
            LoadedSfx.Add(Key, Wave);
        }
    };

    TryLoad(EShatteredSfx::FloorCreak,      TEXT("/Game/Audio/SFX_FloorCreak.SFX_FloorCreak"));
    TryLoad(EShatteredSfx::FootstepWood,    TEXT("/Game/Audio/SFX_FootstepWood.SFX_FootstepWood"));
    TryLoad(EShatteredSfx::ClockTick,       TEXT("/Game/Audio/SFX_ClockTick.SFX_ClockTick"));
    TryLoad(EShatteredSfx::DistantKnock,    TEXT("/Game/Audio/SFX_DistantKnock.SFX_DistantKnock"));
    TryLoad(EShatteredSfx::Whisper,         TEXT("/Game/Audio/SFX_WhisperBed.SFX_WhisperBed"));
    TryLoad(EShatteredSfx::WoodDismantle,   TEXT("/Game/Audio/SFX_DismantleWood.SFX_DismantleWood"));
    TryLoad(EShatteredSfx::CraftBuild,      TEXT("/Game/Audio/SFX_CraftBuild.SFX_CraftBuild"));
    TryLoad(EShatteredSfx::DoorCreak,       TEXT("/Game/Audio/SFX_DoorCreak.SFX_DoorCreak"));
    TryLoad(EShatteredSfx::HollowRasp,      TEXT("/Game/Audio/SFX_HollowRasp.SFX_HollowRasp"));
    TryLoad(EShatteredSfx::MarionetteClack, TEXT("/Game/Audio/SFX_MarionetteClack.SFX_MarionetteClack"));
}

void AShatteredAudioDirector::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    UWorld* World = GetWorld();
    if (!World || !ProceduralBedWave) return;

    float NightFactor = 0.0f;
    float SanityTension = 0.0f;
    float ProximityTension = 0.0f;

    if (UDayNightSubsystem* Clock = World->GetSubsystem<UDayNightSubsystem>())
    {
        NightFactor = Clock->IsWitchingHour() ? 1.0f : (Clock->IsNight() ? 0.7f : 0.0f);
    }

    if (AShatteredHallsCharacter* Player = Cast<AShatteredHallsCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
    {
        if (USanityComponent* San = Player->GetSanityComponent())
        {
            SanityTension = FMath::Clamp(1.0f - static_cast<float>(San->GetCoreSystem().GetVitals().Sanity / 100.0), 0.0f, 1.0f);
        }
        for (TActorIterator<AShatteredEnemyBase> It(World); It; ++It)
        {
            if (It->IsActiveThreat())
            {
                const float Dist = FVector::Dist(Player->GetActorLocation(), It->GetActorLocation());
                ProximityTension = FMath::Max(ProximityTension, FMath::Clamp(1.0f - Dist / 1400.0f, 0.0f, 1.0f));
            }
        }
    }

    const float Tension = FMath::Clamp(0.4f * NightFactor + 0.35f * SanityTension + 0.55f * ProximityTension, 0.0f, 1.0f);

    float MasterVol = 0.85f;
    if (UShatteredHallsUserSettings* S = UShatteredHallsUserSettings::GetShatteredSettings())
    {
        MasterVol = S->MasterVolume;
    }
    AmbientMusicComp->SetVolumeMultiplier(MasterVol * (0.28f + 0.35f * Tension));

    // Keep roughly 0.5s - 1.0s buffered in USoundWaveProcedural (16-bit mono = 2 bytes/sample)
    const int32 MinBytes = SampleRate * 2;
    if (ProceduralBedWave->GetAvailableAudioByteCount() < MinBytes)
    {
        QueueAdaptiveAmbientChunk(Tension, NightFactor);
    }

    // Subtle deliberate horror silence punctuated by distant manor creaks & grandfather clock ticks
    RandomCreakTimer -= DeltaTime;
    if (RandomCreakTimer <= 0.0f)
    {
        RandomCreakTimer = FMath::RandRange(14.0f, 26.0f) * (1.0f - 0.35f * NightFactor);
        if (APawn* P = UGameplayStatics::GetPlayerPawn(World, 0))
        {
            PlayOneShot(EShatteredSfx::FloorCreak, P->GetActorLocation() + FVector(FMath::RandRange(-600, 600), FMath::RandRange(-600, 600), 80));
        }
    }

    ClockTickTimer -= DeltaTime;
    if (ClockTickTimer <= 0.0f)
    {
        ClockTickTimer = 2.0f;
        PlayOneShot(EShatteredSfx::ClockTick, FVector(390, 740, 120));
    }
}

void AShatteredAudioDirector::QueueAdaptiveAmbientChunk(float Tension, float NightFactor)
{
    if (!ProceduralBedWave) return;
    const int32 NumSamples = SampleRate / 2; // 0.5 second chunk
    TArray<uint8> Bytes;
    Bytes.SetNumUninitialized(NumSamples * sizeof(int16));
    int16* Out = reinterpret_cast<int16*>(Bytes.GetData());

    // D-minor cello drone + occasional sparse piano harmonic overtones; intentional quiet gaps
    const double BaseFreq = (Tension > 0.65f) ? 69.30 : 73.42; // C#2 dissonance vs D2 root
    for (int32 I = 0; I < NumSamples; ++I)
    {
        const double T = SynthPhase + static_cast<double>(I) / SampleRate;
        const double Drone = (0.14 + 0.14 * Tension) * FMath::Sin(2.0 * PI * BaseFreq * T)
            + 0.06 * Tension * FMath::Sin(2.0 * PI * (BaseFreq * 1.498) * T);
        const double SparsePianoEnv = FMath::Max(0.0, FMath::Sin(T * 0.45));
        const double Piano = (0.09 * SparsePianoEnv) * FMath::Sin(2.0 * PI * 293.66 * T);
        const double RainHiss = (0.03 + 0.05 * NightFactor) * FMath::FRandRange(-1.0, 1.0);
        const double Sample = FMath::Clamp(Drone + Piano + RainHiss, -0.95, 0.95);
        Out[I] = static_cast<int16>(Sample * 24000.0);
    }
    SynthPhase += static_cast<double>(NumSamples) / SampleRate;
    ProceduralBedWave->QueueAudio(Bytes.GetData(), Bytes.Num());
}

void AShatteredAudioDirector::PlayOneShot(EShatteredSfx Effect, const FVector& WorldLocation)
{
    if (TObjectPtr<USoundWave>* Found = LoadedSfx.Find(Effect))
    {
        if (Found->Get())
        {
            UGameplayStatics::PlaySoundAtLocation(this, Found->Get(), WorldLocation, 0.7f);
            return;
        }
    }
    PlayProceduralBurst(Effect, WorldLocation);
}

void AShatteredAudioDirector::PlayProceduralBurst(EShatteredSfx Effect, const FVector& WorldLocation)
{
    USoundWaveProcedural* Burst = NewObject<USoundWaveProcedural>(this);
    Burst->SetSampleRate(SampleRate);
    Burst->NumChannels = 1;

    int32 Count = SampleRate / 4;
    double Freq = 180.0;
    double NoiseMix = 0.25;
    switch (Effect)
    {
        case EShatteredSfx::FootstepWood: Count = SampleRate / 6; Freq = 105.0; NoiseMix = 0.35; break;
        case EShatteredSfx::FloorCreak: Count = SampleRate / 2; Freq = 190.0; NoiseMix = 0.12; break;
        case EShatteredSfx::DistantKnock: Count = SampleRate / 2; Freq = 128.0; NoiseMix = 0.1; break;
        case EShatteredSfx::HollowRasp: Count = SampleRate; Freq = 62.0; NoiseMix = 0.65; break;
        case EShatteredSfx::MarionetteClack: Count = SampleRate / 4; Freq = 720.0; NoiseMix = 0.3; break;
        case EShatteredSfx::CraftBuild: Count = SampleRate / 3; Freq = 540.0; NoiseMix = 0.2; break;
        default: break;
    }

    Burst->Duration = static_cast<float>(Count) / SampleRate;
    TArray<uint8> Bytes;
    Bytes.SetNumUninitialized(Count * sizeof(int16));
    int16* Out = reinterpret_cast<int16*>(Bytes.GetData());
    for (int32 I = 0; I < Count; ++I)
    {
        const double T = static_cast<double>(I) / SampleRate;
        const double Env = FMath::Exp(-5.5 * (static_cast<double>(I) / Count));
        const double S = Env * ((1.0 - NoiseMix) * FMath::Sin(2.0 * PI * Freq * T) + NoiseMix * FMath::FRandRange(-1.0, 1.0));
        Out[I] = static_cast<int16>(FMath::Clamp(S * 0.45, -1.0, 1.0) * 32000.0);
    }
    Burst->QueueAudio(Bytes.GetData(), Bytes.Num());
    UGameplayStatics::PlaySoundAtLocation(this, Burst, WorldLocation, 0.55f);
}
