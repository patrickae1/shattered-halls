#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShatteredAudioDirector.generated.h"

class UAudioComponent;
class USoundWaveProcedural;
class USoundWave;

UENUM(BlueprintType)
enum class EShatteredSfx : uint8
{
    FloorCreak,
    FootstepWood,
    ClockTick,
    DistantKnock,
    Whisper,
    WoodDismantle,
    CraftBuild,
    DoorCreak,
    HollowRasp,
    MarionetteClack
};

UCLASS()
class SHATTEREDHALLS_API AShatteredAudioDirector : public AActor
{
    GENERATED_BODY()

public:
    AShatteredAudioDirector();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

    UFUNCTION(BlueprintCallable, Category="Audio")
    void PlayOneShot(EShatteredSfx Effect, const FVector& WorldLocation);

protected:
    UPROPERTY(VisibleAnywhere, Category="Audio")
    UAudioComponent* AmbientMusicComp;

    UPROPERTY()
    TObjectPtr<USoundWaveProcedural> ProceduralBedWave;

    UPROPERTY()
    TMap<EShatteredSfx, TObjectPtr<USoundWave>> LoadedSfx;

private:
    static constexpr int32 SampleRate = 22050;
    double SynthPhase = 0.0;
    float RandomCreakTimer = 11.0f;
    float ClockTickTimer = 2.0f;

    void LoadOptionalImportedSfx();
    void QueueAdaptiveAmbientChunk(float Tension, float NightFactor);
    void PlayProceduralBurst(EShatteredSfx Effect, const FVector& WorldLocation);
};
