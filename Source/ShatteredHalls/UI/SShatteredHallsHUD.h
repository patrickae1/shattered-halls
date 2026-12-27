#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class AShatteredHallsHUD;
class AShatteredHallsPlayerController;
class AShatteredHallsCharacter;
class SVerticalBox;

class SShatteredHallsHUD : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SShatteredHallsHUD) {}
        SLATE_ARGUMENT(TWeakObjectPtr<AShatteredHallsHUD>, OwnerHUD)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
    virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

private:
    TWeakObjectPtr<AShatteredHallsHUD> OwnerHUD;

    TSharedPtr<SVerticalBox> InventoryListBox;
    TSharedPtr<SVerticalBox> RecipeListBox;
    TSharedPtr<SVerticalBox> JournalDocListBox;
    TSharedPtr<SVerticalBox> SkillListBox;
    TSharedPtr<SVerticalBox> NotificationBox;
    int32 LastPanelSignature = -1;
    double RefreshAccum = 0.0;

    AShatteredHallsPlayerController* GetPC() const;
    AShatteredHallsCharacter* GetPlayer() const;

    FText GetClockText() const;
    FText GetPhaseText() const;
    FText GetRoomText() const;
    FText GetObjectiveText() const;
    FText GetVitalsLine1() const;
    FText GetVitalsLine2() const;
    FText GetEmfText() const;
    FText GetInteractPromptText() const;
    TOptional<float> GetHoldProgress() const;
    FText GetBuildBarText() const;
    FText GetSelectedDocTitle() const;
    FText GetSelectedDocBody() const;

    EVisibility GetGameplayOverlayVisibility() const;
    EVisibility GetPanelVisibility(int32 PanelType) const;
    EVisibility GetBuildBarVisibility() const;
    EVisibility GetHoldBarVisibility() const;

    void RebuildDynamicLists();
    void RefreshNotifications();

    FReply OnCraftClicked(FString RecipeId);
    FReply OnUseItemClicked(FString ItemId);
    FReply OnSelectDocClicked(FString DocId);
    FReply OnSetTimeClicked(float Hour);
    FReply OnSetTimeScaleClicked(float Scale);
    FReply OnSetQualityClicked(int32 Level);
    FReply OnSteamDeckClicked();
    FReply OnGrantResourcesClicked();
    FReply OnSpawnEnemiesClicked();
    FReply OnTeleportClicked(FVector Pos, FString RoomId);
    FReply OnAdjustSanityClicked(float Delta);
    FReply OnToggleAIDebugClicked();
    FReply OnSaveClicked();
    FReply OnLoadClicked();
    FReply OnClosePanelsClicked();
    FReply OnQuitClicked();
};
