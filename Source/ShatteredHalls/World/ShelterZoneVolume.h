#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShelterZoneVolume.generated.h"

class UBoxComponent;

UCLASS()
class SHATTEREDHALLS_API AShelterZoneVolume : public AActor
{
    GENERATED_BODY()

public:
    AShelterZoneVolume();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Shelter")
    FString RoomId = TEXT("shelter_bedroom");

    UPROPERTY(VisibleAnywhere, Category="Components")
    UBoxComponent* TriggerBox;

    void ConfigureZone(const FString& InRoomId, const FVector& BoxExtent);
    float GetCurrentComfortScore(AActor* PlayerActor) const;
    bool IsPlayerInside() const { return bPlayerInside; }

protected:
    virtual void BeginPlay() override;

private:
    bool bPlayerInside = false;

    UFUNCTION()
    void HandleOverlapBegin(UPrimitiveComponent* Overlapped, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

    UFUNCTION()
    void HandleOverlapEnd(UPrimitiveComponent* Overlapped, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);
};
