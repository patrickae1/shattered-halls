#include "World/RoomTriggerVolume.h"
#include "Core/MansionArchitectSubsystem.h"
#include "Player/ShatteredHallsCharacter.h"
#include "Player/SkillProgressionComponent.h"
#include "Components/BoxComponent.h"

ARoomTriggerVolume::ARoomTriggerVolume()
{
    PrimaryActorTick.bCanEverTick = false;
    Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
    RootComponent = Box;
    Box->SetCollisionProfileName(TEXT("Trigger"));
}

void ARoomTriggerVolume::BeginPlay()
{
    Super::BeginPlay();
    Box->OnComponentBeginOverlap.AddDynamic(this, &ARoomTriggerVolume::OnEnter);
}

void ARoomTriggerVolume::Configure(const FString& InRoomId, const FVector& Extent)
{
    RoomId = InRoomId;
    Box->SetBoxExtent(Extent);
}

void ARoomTriggerVolume::OnEnter(UPrimitiveComponent* Overlapped, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    AShatteredHallsCharacter* Char = Cast<AShatteredHallsCharacter>(OtherActor);
    if (!Char) return;

    if (UWorld* World = GetWorld())
    {
        if (UMansionArchitectSubsystem* Arch = World->GetSubsystem<UMansionArchitectSubsystem>())
        {
            const bool bAlreadyKnown = Arch->GetDiscoveredRooms().Contains(RoomId);
            Arch->RegisterRoomEntered(RoomId);
            if (!bAlreadyKnown && Char->GetSkillComponent())
            {
                Char->GetSkillComponent()->GrantXP(ShatteredCore::SkillType::Exploration, 35);
                Char->PushNotification(FString::Printf(TEXT("Discovered: %s (+35 Exploration XP)"), *Arch->GetCurrentRoomDisplayName()));
            }
        }
    }
}
