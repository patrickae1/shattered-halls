#include "World/ShelterZoneVolume.h"
#include "Player/ShatteredHallsCharacter.h"
#include "Player/BuildPlacementComponent.h"
#include "Player/SanityComponent.h"
#include "Components/BoxComponent.h"

AShelterZoneVolume::AShelterZoneVolume()
{
    PrimaryActorTick.bCanEverTick = false;

    TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
    RootComponent = TriggerBox;
    TriggerBox->SetCollisionProfileName(TEXT("Trigger"));
    TriggerBox->SetBoxExtent(FVector(360, 320, 190));
}

void AShelterZoneVolume::BeginPlay()
{
    Super::BeginPlay();
    TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AShelterZoneVolume::HandleOverlapBegin);
    TriggerBox->OnComponentEndOverlap.AddDynamic(this, &AShelterZoneVolume::HandleOverlapEnd);
}

void AShelterZoneVolume::ConfigureZone(const FString& InRoomId, const FVector& BoxExtent)
{
    RoomId = InRoomId;
    TriggerBox->SetBoxExtent(BoxExtent);
}

float AShelterZoneVolume::GetCurrentComfortScore(AActor* PlayerActor) const
{
    if (const AShatteredHallsCharacter* Char = Cast<AShatteredHallsCharacter>(PlayerActor))
    {
        if (const UBuildPlacementComponent* Build = Char->GetBuildComponent())
        {
            return static_cast<float>(Build->GetCoreSystem().ComputeShelterComfort(TCHAR_TO_UTF8(*RoomId)));
        }
    }
    return 20.0f;
}

void AShelterZoneVolume::HandleOverlapBegin(UPrimitiveComponent* Overlapped, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    if (AShatteredHallsCharacter* Char = Cast<AShatteredHallsCharacter>(OtherActor))
    {
        bPlayerInside = true;
        if (USanityComponent* San = Char->GetSanityComponent())
        {
            San->SetShelterContext(true, GetCurrentComfortScore(Char));
        }
        Char->PushNotification(TEXT("Entered Shelter Zone — warm refuge stabilizes composure."));
    }
}

void AShelterZoneVolume::HandleOverlapEnd(UPrimitiveComponent* Overlapped, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
    if (AShatteredHallsCharacter* Char = Cast<AShatteredHallsCharacter>(OtherActor))
    {
        bPlayerInside = false;
        if (USanityComponent* San = Char->GetSanityComponent())
        {
            San->SetShelterContext(false, 0.0f);
        }
    }
}
