#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ShatteredHallsHUD.generated.h"

class SShatteredHallsHUD;

UCLASS()
class SHATTEREDHALLS_API AShatteredHallsHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    TSharedPtr<SShatteredHallsHUD> RootWidget;
    TSharedPtr<class SWidget> ViewportContainer;
};
