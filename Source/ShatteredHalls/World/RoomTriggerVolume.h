#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RoomTriggerVolume.generated.h"

class UBoxComponent;

UCLASS()
class SHATTEREDHALLS_API ARoomTriggerVolume : public AActor
{
    GENERATED_BODY()

public:
    ARoomTriggerVolume();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Room")
    FString RoomId;

    UPROPERTY(VisibleAnywhere, Category="Components")
    UBoxComponent* Box;

    void Configure(const FString& InRoomId, const FVector& Extent);

protected:
    virtual void BeginPlay() override;

private:
    UFUNCTION()
    void OnEnter(UPrimitiveComponent* Overlapped, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
