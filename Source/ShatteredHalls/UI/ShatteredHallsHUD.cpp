#include "UI/ShatteredHallsHUD.h"
#include "UI/SShatteredHallsHUD.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SWeakWidget.h"

void AShatteredHallsHUD::BeginPlay()
{
    Super::BeginPlay();

    if (GEngine && GEngine->GameViewport)
    {
        RootWidget = SNew(SShatteredHallsHUD).OwnerHUD(this);
        ViewportContainer = SNew(SWeakWidget).PossiblyNullContent(RootWidget.ToSharedRef());
        GEngine->GameViewport->AddViewportWidgetContent(ViewportContainer.ToSharedRef(), 10);
    }
}

void AShatteredHallsHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (GEngine && GEngine->GameViewport && ViewportContainer.IsValid())
    {
        GEngine->GameViewport->RemoveViewportWidgetContent(ViewportContainer.ToSharedRef());
    }
    RootWidget.Reset();
    ViewportContainer.Reset();
    Super::EndPlay(EndPlayReason);
}
