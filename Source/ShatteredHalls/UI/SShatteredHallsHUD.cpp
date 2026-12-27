#include "UI/SShatteredHallsHUD.h"
#include "UI/ShatteredHallsHUD.h"
#include "Player/ShatteredHallsPlayerController.h"
#include "Player/ShatteredHallsCharacter.h"
#include "Player/InventoryComponent.h"
#include "Player/CraftingComponent.h"
#include "Player/SanityComponent.h"
#include "Player/SkillProgressionComponent.h"
#include "Player/BuildPlacementComponent.h"
#include "Player/InteractionComponent.h"
#include "Core/DayNightSubsystem.h"
#include "Core/MansionArchitectSubsystem.h"
#include "Core/ShatteredHallsUserSettings.h"
#include "Core/ShatteredHallsGameMode.h"
#include "Core/SaveLoadSubsystem.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/SOverlay.h"
#include "Styling/CoreStyle.h"

namespace ShatteredUIStyle
{
    static const FLinearColor BgDarkSlate(0.06f, 0.07f, 0.09f, 0.88f);
    static const FLinearColor BgHudBadge(0.05f, 0.06f, 0.08f, 0.62f);
    static const FLinearColor IvoryText(0.92f, 0.89f, 0.82f, 1.0f);
    static const FLinearColor AmberAccent(0.94f, 0.72f, 0.36f, 1.0f);
    static const FLinearColor MutedText(0.70f, 0.72f, 0.74f, 1.0f);
}

void SShatteredHallsHUD::Construct(const FArguments& InArgs)
{
    OwnerHUD = InArgs._OwnerHUD;
    const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("GenericWhiteBox");

    ChildSlot
    [
        SNew(SOverlay)

        // Top-Left Info Cluster (Room, Clock, Phase, Objective)
        + SOverlay::Slot()
        .HAlign(HAlign_Left)
        .VAlign(VAlign_Top)
        .Padding(20.0f)
        [
            SNew(SBorder)
            .BorderImage(WhiteBrush)
            .BorderBackgroundColor(ShatteredUIStyle::BgHudBadge)
            .Padding(FMargin(14.0f, 10.0f))
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(STextBlock)
                    .Text(this, &SShatteredHallsHUD::GetRoomText)
                    .ColorAndOpacity(ShatteredUIStyle::AmberAccent)
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)
                [
                    SNew(STextBlock)
                    .Text(this, &SShatteredHallsHUD::GetClockText)
                    .ColorAndOpacity(ShatteredUIStyle::IvoryText)
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 0)
                [
                    SNew(STextBlock)
                    .Text(this, &SShatteredHallsHUD::GetPhaseText)
                    .ColorAndOpacity(ShatteredUIStyle::MutedText)
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
                [
                    SNew(STextBlock)
                    .Text(this, &SShatteredHallsHUD::GetObjectiveText)
                    .ColorAndOpacity(ShatteredUIStyle::IvoryText)
                ]
            ]
        ]

        // Top-Right Toast Notifications
        + SOverlay::Slot()
        .HAlign(HAlign_Right)
        .VAlign(VAlign_Top)
        .Padding(20.0f)
        [
            SAssignNew(NotificationBox, SVerticalBox)
        ]

        // Bottom-Left Survival Vitals
        + SOverlay::Slot()
        .HAlign(HAlign_Left)
        .VAlign(VAlign_Bottom)
        .Padding(20.0f)
        [
            SNew(SBorder)
            .BorderImage(WhiteBrush)
            .BorderBackgroundColor(ShatteredUIStyle::BgHudBadge)
            .Padding(FMargin(14.0f, 10.0f))
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(STextBlock)
                    .Text(this, &SShatteredHallsHUD::GetVitalsLine1)
                    .ColorAndOpacity(ShatteredUIStyle::IvoryText)
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)
                [
                    SNew(STextBlock)
                    .Text(this, &SShatteredHallsHUD::GetVitalsLine2)
                    .ColorAndOpacity(ShatteredUIStyle::AmberAccent)
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)
                [
                    SNew(STextBlock)
                    .Text(this, &SShatteredHallsHUD::GetEmfText)
                    .ColorAndOpacity(ShatteredUIStyle::MutedText)
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 5, 0, 0)
                [
                    SNew(STextBlock)
                    .Text(FText::FromString(TEXT("[Tab] Inventory/Craft  [J] Journal/Skills  [B] Build  [F1] Debug  [Esc] Menu")))
                    .ColorAndOpacity(ShatteredUIStyle::MutedText)
                ]
            ]
        ]

        // Subtle Center Reticle Dot
        + SOverlay::Slot()
        .HAlign(HAlign_Center)
        .VAlign(VAlign_Center)
        [
            SNew(STextBlock)
            .Visibility(this, &SShatteredHallsHUD::GetGameplayOverlayVisibility)
            .Text(FText::FromString(TEXT("+")))
            .ColorAndOpacity(FLinearColor(0.95f, 0.88f, 0.72f, 0.55f))
        ]

        // Center-Bottom Interaction Prompt & Hold Progress Bar
        + SOverlay::Slot()
        .HAlign(HAlign_Center)
        .VAlign(VAlign_Bottom)
        .Padding(0, 0, 0, 74.0f)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
            [
                SNew(STextBlock)
                .Text(this, &SShatteredHallsHUD::GetInteractPromptText)
                .ColorAndOpacity(ShatteredUIStyle::IvoryText)
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
            [
                SNew(SBox)
                .WidthOverride(260.0f)
                .HeightOverride(8.0f)
                .Visibility(this, &SShatteredHallsHUD::GetHoldBarVisibility)
                [
                    SNew(SProgressBar)
                    .Percent(this, &SShatteredHallsHUD::GetHoldProgress)
                    .FillColorAndOpacity(ShatteredUIStyle::AmberAccent)
                ]
            ]
        ]

        // Build Mode Banner
        + SOverlay::Slot()
        .HAlign(HAlign_Center)
        .VAlign(VAlign_Top)
        .Padding(0, 20.0f, 0, 0)
        [
            SNew(SBorder)
            .Visibility(this, &SShatteredHallsHUD::GetBuildBarVisibility)
            .BorderImage(WhiteBrush)
            .BorderBackgroundColor(ShatteredUIStyle::BgDarkSlate)
            .Padding(FMargin(16.0f, 8.0f))
            [
                SNew(STextBlock)
                .Text(this, &SShatteredHallsHUD::GetBuildBarText)
                .ColorAndOpacity(ShatteredUIStyle::AmberAccent)
            ]
        ]

        // PANEL 1: Inventory & Crafting
        + SOverlay::Slot()
        .HAlign(HAlign_Center)
        .VAlign(VAlign_Center)
        [
            SNew(SBox)
            .WidthOverride(980.0f)
            .HeightOverride(580.0f)
            .Visibility(this, &SShatteredHallsHUD::GetPanelVisibility, static_cast<int32>(EActiveMenuPanel::InventoryAndCrafting))
            [
                SNew(SBorder)
                .BorderImage(WhiteBrush)
                .BorderBackgroundColor(ShatteredUIStyle::BgDarkSlate)
                .Padding(18.0f)
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().FillWidth(1.0f)
                        [
                            SNew(STextBlock).Text(FText::FromString(TEXT("INVENTORY & CRAFTING — NIGHTWOOD MANOR"))).ColorAndOpacity(ShatteredUIStyle::AmberAccent)
                        ]
                        + SHorizontalBox::Slot().AutoWidth()
                        [
                            SNew(SButton).Text(FText::FromString(TEXT("Close [Tab]"))).OnClicked(this, &SShatteredHallsHUD::OnClosePanelsClicked)
                        ]
                    ]
                    + SVerticalBox::Slot().FillHeight(1.0f)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().FillWidth(0.45f).Padding(0, 0, 12, 0)
                        [
                            SNew(SScrollBox)
                            + SScrollBox::Slot()[ SAssignNew(InventoryListBox, SVerticalBox) ]
                        ]
                        + SHorizontalBox::Slot().FillWidth(0.55f)
                        [
                            SNew(SScrollBox)
                            + SScrollBox::Slot()[ SAssignNew(RecipeListBox, SVerticalBox) ]
                        ]
                    ]
                ]
            ]
        ]

        // PANEL 2: Journal & Skills
        + SOverlay::Slot()
        .HAlign(HAlign_Center)
        .VAlign(VAlign_Center)
        [
            SNew(SBox)
            .WidthOverride(980.0f)
            .HeightOverride(580.0f)
            .Visibility(this, &SShatteredHallsHUD::GetPanelVisibility, static_cast<int32>(EActiveMenuPanel::JournalAndSkills))
            [
                SNew(SBorder)
                .BorderImage(WhiteBrush)
                .BorderBackgroundColor(ShatteredUIStyle::BgDarkSlate)
                .Padding(18.0f)
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().FillWidth(1.0f)
                        [
                            SNew(STextBlock).Text(FText::FromString(TEXT("JOURNAL, DOCUMENTS & RPG SKILLS"))).ColorAndOpacity(ShatteredUIStyle::AmberAccent)
                        ]
                        + SHorizontalBox::Slot().AutoWidth()
                        [
                            SNew(SButton).Text(FText::FromString(TEXT("Close [J]"))).OnClicked(this, &SShatteredHallsHUD::OnClosePanelsClicked)
                        ]
                    ]
                    + SVerticalBox::Slot().FillHeight(1.0f)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().FillWidth(0.30f).Padding(0, 0, 10, 0)
                        [
                            SNew(SScrollBox)
                            + SScrollBox::Slot()[ SAssignNew(JournalDocListBox, SVerticalBox) ]
                        ]
                        + SHorizontalBox::Slot().FillWidth(0.42f).Padding(0, 0, 10, 0)
                        [
                            SNew(SScrollBox)
                            + SScrollBox::Slot()
                            [
                                SNew(SVerticalBox)
                                + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
                                [
                                    SNew(STextBlock).Text(this, &SShatteredHallsHUD::GetSelectedDocTitle).ColorAndOpacity(ShatteredUIStyle::AmberAccent)
                                ]
                                + SVerticalBox::Slot().AutoHeight()
                                [
                                    SNew(STextBlock).Text(this, &SShatteredHallsHUD::GetSelectedDocBody).AutoWrapText(true).ColorAndOpacity(ShatteredUIStyle::IvoryText)
                                ]
                            ]
                        ]
                        + SHorizontalBox::Slot().FillWidth(0.28f)
                        [
                            SNew(SScrollBox)
                            + SScrollBox::Slot()[ SAssignNew(SkillListBox, SVerticalBox) ]
                        ]
                    ]
                ]
            ]
        ]

        // PANEL 3: Pause / Save-Load / Scalability & Time Scale Settings
        + SOverlay::Slot()
        .HAlign(HAlign_Center)
        .VAlign(VAlign_Center)
        [
            SNew(SBox)
            .WidthOverride(520.0f)
            .Visibility(this, &SShatteredHallsHUD::GetPanelVisibility, static_cast<int32>(EActiveMenuPanel::PauseAndSettings))
            [
                SNew(SBorder)
                .BorderImage(WhiteBrush)
                .BorderBackgroundColor(ShatteredUIStyle::BgDarkSlate)
                .Padding(22.0f)
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)
                    [
                        SNew(STextBlock).Text(FText::FromString(TEXT("SHATTERED HALLS — SETTINGS & ARCHIVE"))).ColorAndOpacity(ShatteredUIStyle::AmberAccent)
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 4)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 4, 0)[ SNew(SButton).Text(FText::FromString(TEXT("Save Game (F5)"))).OnClicked(this, &SShatteredHallsHUD::OnSaveClicked) ]
                        + SHorizontalBox::Slot().FillWidth(1.0f).Padding(4, 0, 0, 0)[ SNew(SButton).Text(FText::FromString(TEXT("Load Game (F9)"))).OnClicked(this, &SShatteredHallsHUD::OnLoadClicked) ]
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 4)
                    [
                        SNew(STextBlock).Text(FText::FromString(TEXT("Graphics Scalability (Desktop 60 FPS / Steam Deck 30-40 FPS):"))).ColorAndOpacity(ShatteredUIStyle::MutedText)
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 2)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().AutoWidth().Padding(2)[ SNew(SButton).Text(FText::FromString(TEXT("Steam Deck"))).OnClicked(this, &SShatteredHallsHUD::OnSteamDeckClicked) ]
                        + SHorizontalBox::Slot().AutoWidth().Padding(2)[ SNew(SButton).Text(FText::FromString(TEXT("Low"))).OnClicked(this, &SShatteredHallsHUD::OnSetQualityClicked, 0) ]
                        + SHorizontalBox::Slot().AutoWidth().Padding(2)[ SNew(SButton).Text(FText::FromString(TEXT("Med"))).OnClicked(this, &SShatteredHallsHUD::OnSetQualityClicked, 1) ]
                        + SHorizontalBox::Slot().AutoWidth().Padding(2)[ SNew(SButton).Text(FText::FromString(TEXT("High"))).OnClicked(this, &SShatteredHallsHUD::OnSetQualityClicked, 2) ]
                        + SHorizontalBox::Slot().AutoWidth().Padding(2)[ SNew(SButton).Text(FText::FromString(TEXT("Epic"))).OnClicked(this, &SShatteredHallsHUD::OnSetQualityClicked, 3) ]
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 4)
                    [
                        SNew(STextBlock).Text(FText::FromString(TEXT("Day / Night Cycle Speed:"))).ColorAndOpacity(ShatteredUIStyle::MutedText)
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 2)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().AutoWidth().Padding(2)[ SNew(SButton).Text(FText::FromString(TEXT("1x Real"))).OnClicked(this, &SShatteredHallsHUD::OnSetTimeScaleClicked, 1.0f) ]
                        + SHorizontalBox::Slot().AutoWidth().Padding(2)[ SNew(SButton).Text(FText::FromString(TEXT("5x Fast"))).OnClicked(this, &SShatteredHallsHUD::OnSetTimeScaleClicked, 5.0f) ]
                        + SHorizontalBox::Slot().AutoWidth().Padding(2)[ SNew(SButton).Text(FText::FromString(TEXT("15x Test"))).OnClicked(this, &SShatteredHallsHUD::OnSetTimeScaleClicked, 15.0f) ]
                        + SHorizontalBox::Slot().AutoWidth().Padding(2)[ SNew(SButton).Text(FText::FromString(TEXT("60x Rapid"))).OnClicked(this, &SShatteredHallsHUD::OnSetTimeScaleClicked, 60.0f) ]
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 14, 0, 0)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 4, 0)[ SNew(SButton).Text(FText::FromString(TEXT("Resume"))).OnClicked(this, &SShatteredHallsHUD::OnClosePanelsClicked) ]
                        + SHorizontalBox::Slot().FillWidth(1.0f).Padding(4, 0, 0, 0)[ SNew(SButton).Text(FText::FromString(TEXT("Quit Game"))).OnClicked(this, &SShatteredHallsHUD::OnQuitClicked) ]
                    ]
                ]
            ]
        ]

        // PANEL 4: Developer Debug Tools (F1)
        + SOverlay::Slot()
        .HAlign(HAlign_Right)
        .VAlign(VAlign_Center)
        .Padding(20.0f)
        [
            SNew(SBox)
            .WidthOverride(360.0f)
            .Visibility(this, &SShatteredHallsHUD::GetPanelVisibility, static_cast<int32>(EActiveMenuPanel::DebugTools))
            [
                SNew(SBorder)
                .BorderImage(WhiteBrush)
                .BorderBackgroundColor(ShatteredUIStyle::BgDarkSlate)
                .Padding(16.0f)
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)[ SNew(STextBlock).Text(FText::FromString(TEXT("DEVELOPER DEBUG TOOLS [F1]"))).ColorAndOpacity(ShatteredUIStyle::AmberAccent) ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 2)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().FillWidth(1)[ SNew(SButton).Text(FText::FromString(TEXT("08:00 Day"))).OnClicked(this, &SShatteredHallsHUD::OnSetTimeClicked, 8.0f) ]
                        + SHorizontalBox::Slot().FillWidth(1)[ SNew(SButton).Text(FText::FromString(TEXT("18:30 Dusk"))).OnClicked(this, &SShatteredHallsHUD::OnSetTimeClicked, 18.5f) ]
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 2)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().FillWidth(1)[ SNew(SButton).Text(FText::FromString(TEXT("19:15 Night"))).OnClicked(this, &SShatteredHallsHUD::OnSetTimeClicked, 19.25f) ]
                        + SHorizontalBox::Slot().FillWidth(1)[ SNew(SButton).Text(FText::FromString(TEXT("00:30 Witch"))).OnClicked(this, &SShatteredHallsHUD::OnSetTimeClicked, 0.5f) ]
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 2)[ SNew(SButton).Text(FText::FromString(TEXT("05:55 Near Dawn"))).OnClicked(this, &SShatteredHallsHUD::OnSetTimeClicked, 5.92f) ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 2)[ SNew(SButton).Text(FText::FromString(TEXT("Grant Crafting Materials (+10 all)"))).OnClicked(this, &SShatteredHallsHUD::OnGrantResourcesClicked) ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 2)[ SNew(SButton).Text(FText::FromString(TEXT("Force Spawn Hollow & Marionette"))).OnClicked(this, &SShatteredHallsHUD::OnSpawnEnemiesClicked) ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 2)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().FillWidth(1)[ SNew(SButton).Text(FText::FromString(TEXT("Sanity -25"))).OnClicked(this, &SShatteredHallsHUD::OnAdjustSanityClicked, -25.0f) ]
                        + SHorizontalBox::Slot().FillWidth(1)[ SNew(SButton).Text(FText::FromString(TEXT("Sanity +25"))).OnClicked(this, &SShatteredHallsHUD::OnAdjustSanityClicked, 25.0f) ]
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 2)[ SNew(SButton).Text(FText::FromString(TEXT("Toggle AI Debug Draw"))).OnClicked(this, &SShatteredHallsHUD::OnToggleAIDebugClicked) ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 2)[ SNew(STextBlock).Text(FText::FromString(TEXT("Teleport:"))).ColorAndOpacity(ShatteredUIStyle::MutedText) ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 2)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().FillWidth(1)[ SNew(SButton).Text(FText::FromString(TEXT("Hall"))).OnClicked(this, &SShatteredHallsHUD::OnTeleportClicked, FVector(0, 220, 105), FString(TEXT("grand_hall"))) ]
                        + SHorizontalBox::Slot().FillWidth(1)[ SNew(SButton).Text(FText::FromString(TEXT("Library"))).OnClicked(this, &SShatteredHallsHUD::OnTeleportClicked, FVector(980, 380, 105), FString(TEXT("victorian_library"))) ]
                        + SHorizontalBox::Slot().FillWidth(1)[ SNew(SButton).Text(FText::FromString(TEXT("Kitchen"))).OnClicked(this, &SShatteredHallsHUD::OnTeleportClicked, FVector(-960, 380, 105), FString(TEXT("kitchen"))) ]
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 2)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().FillWidth(1)[ SNew(SButton).Text(FText::FromString(TEXT("Basement"))).OnClicked(this, &SShatteredHallsHUD::OnTeleportClicked, FVector(-600, 1060, -230), FString(TEXT("basement"))) ]
                        + SHorizontalBox::Slot().FillWidth(1)[ SNew(SButton).Text(FText::FromString(TEXT("Hallway"))).OnClicked(this, &SShatteredHallsHUD::OnTeleportClicked, FVector(0, 1340, 480), FString(TEXT("upper_hallway"))) ]
                        + SHorizontalBox::Slot().FillWidth(1)[ SNew(SButton).Text(FText::FromString(TEXT("Shelter"))).OnClicked(this, &SShatteredHallsHUD::OnTeleportClicked, FVector(660, 1800, 480), FString(TEXT("shelter_bedroom"))) ]
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)[ SNew(SButton).Text(FText::FromString(TEXT("Close Debug"))).OnClicked(this, &SShatteredHallsHUD::OnClosePanelsClicked) ]
                ]
            ]
        ]
    ];
}

void SShatteredHallsHUD::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
    SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);

    RefreshAccum += InDeltaTime;
    const AShatteredHallsPlayerController* PC = GetPC();
    const int32 Sig = PC ? static_cast<int32>(PC->GetActivePanel()) : -1;
    if (Sig != LastPanelSignature || RefreshAccum >= 0.45)
    {
        LastPanelSignature = Sig;
        RefreshAccum = 0.0;
        RefreshNotifications();
        if (Sig == static_cast<int32>(EActiveMenuPanel::InventoryAndCrafting) ||
            Sig == static_cast<int32>(EActiveMenuPanel::JournalAndSkills))
        {
            RebuildDynamicLists();
        }
    }
}

AShatteredHallsPlayerController* SShatteredHallsHUD::GetPC() const
{
    return OwnerHUD.IsValid() ? Cast<AShatteredHallsPlayerController>(OwnerHUD->GetOwningPlayerController()) : nullptr;
}

AShatteredHallsCharacter* SShatteredHallsHUD::GetPlayer() const
{
    AShatteredHallsPlayerController* PC = GetPC();
    return PC ? Cast<AShatteredHallsCharacter>(PC->GetPawn()) : nullptr;
}

FText SShatteredHallsHUD::GetClockText() const
{
    if (const UWorld* W = OwnerHUD.IsValid() ? OwnerHUD->GetWorld() : nullptr)
    {
        if (const UDayNightSubsystem* Clock = W->GetSubsystem<UDayNightSubsystem>())
        {
            return FText::FromString(FString::Printf(TEXT("Day %d  —  %s  (Speed %.0fx | Survived: %d)"),
                Clock->GetDayNumber(), *Clock->GetFormattedClock(), Clock->GetTimeScale(), Clock->GetNightsSurvived()));
        }
    }
    return FText::FromString(TEXT("Day 1 — 08:00 AM"));
}

FText SShatteredHallsHUD::GetPhaseText() const
{
    if (const UWorld* W = OwnerHUD.IsValid() ? OwnerHUD->GetWorld() : nullptr)
    {
        if (const UDayNightSubsystem* Clock = W->GetSubsystem<UDayNightSubsystem>())
        {
            return FText::FromString(Clock->GetPhaseLabel());
        }
    }
    return FText::FromString(TEXT("DAYTIME"));
}

FText SShatteredHallsHUD::GetRoomText() const
{
    if (const UWorld* W = OwnerHUD.IsValid() ? OwnerHUD->GetWorld() : nullptr)
    {
        if (const UMansionArchitectSubsystem* Arch = W->GetSubsystem<UMansionArchitectSubsystem>())
        {
            return FText::FromString(Arch->GetCurrentRoomDisplayName().ToUpper());
        }
    }
    return FText::FromString(TEXT("GRAND ENTRANCE HALL"));
}

FText SShatteredHallsHUD::GetObjectiveText() const
{
    const UWorld* W = OwnerHUD.IsValid() ? OwnerHUD->GetWorld() : nullptr;
    const UDayNightSubsystem* Clock = W ? W->GetSubsystem<UDayNightSubsystem>() : nullptr;
    if (Clock && Clock->IsNight())
    {
        return FText::FromString(TEXT("Objective: Survive inside your fortified shelter until 06:00 AM"));
    }
    return FText::FromString(TEXT("Objective: Dismantle furniture, gather clues, & fortify the Upstairs Bedroom before 7 PM"));
}

FText SShatteredHallsHUD::GetVitalsLine1() const
{
    if (const AShatteredHallsCharacter* P = GetPlayer())
    {
        if (const USanityComponent* S = P->GetSanityComponent())
        {
            const auto& V = S->GetCoreSystem().GetVitals();
            return FText::FromString(FString::Printf(TEXT("HP %.0f   |   Stamina %.0f   |   Hunger %.0f   |   Fatigue %.0f"),
                V.Health, V.Stamina, V.Hunger, V.Fatigue));
        }
    }
    return FText::FromString(TEXT("HP 100 | Stamina 100"));
}

FText SShatteredHallsHUD::GetVitalsLine2() const
{
    if (const AShatteredHallsCharacter* P = GetPlayer())
    {
        if (const USanityComponent* S = P->GetSanityComponent())
        {
            const auto& V = S->GetCoreSystem().GetVitals();
            const FString ShelterTag = S->IsInsideShelter()
                ? FString::Printf(TEXT("   |   Shelter Comfort %.0f%%"), S->GetShelterComfort())
                : FString();
            return FText::FromString(FString::Printf(TEXT("Sanity %.0f (%s)   |   Lantern %.0f%% (%s)%s"),
                V.Sanity, *S->GetSanityStateLabel(), V.LanternFuel, V.bLanternOn ? TEXT("ON") : TEXT("OFF"), *ShelterTag));
        }
    }
    return FText::FromString(TEXT("Sanity 100 (Lucid)"));
}

FText SShatteredHallsHUD::GetEmfText() const
{
    if (const AShatteredHallsCharacter* P = GetPlayer())
    {
        const float Emf = P->GetCurrentEmfReading();
        if (Emf >= 0.0f)
        {
            return FText::FromString(FString::Printf(TEXT("EMF Resonator: %.1f / 5.0%s"), Emf, Emf >= 3.5f ? TEXT("  [ENTITY NEARBY]") : TEXT("")));
        }
    }
    return FText::FromString(TEXT("EMF Resonator: Not crafted yet"));
}

FText SShatteredHallsHUD::GetInteractPromptText() const
{
    if (const AShatteredHallsCharacter* P = GetPlayer())
    {
        if (const UInteractionComponent* I = P->GetInteractionComponent())
        {
            return FText::FromString(I->GetCurrentPrompt());
        }
    }
    return FText::GetEmpty();
}

TOptional<float> SShatteredHallsHUD::GetHoldProgress() const
{
    if (const AShatteredHallsCharacter* P = GetPlayer())
    {
        if (const UInteractionComponent* I = P->GetInteractionComponent())
        {
            return I->GetHoldProgress();
        }
    }
    return 0.0f;
}

FText SShatteredHallsHUD::GetBuildBarText() const
{
    if (const AShatteredHallsCharacter* P = GetPlayer())
    {
        if (const UBuildPlacementComponent* B = P->GetBuildComponent())
        {
            return FText::FromString(FString::Printf(TEXT("BUILD MODE: %s   |   [Q] Next  [R] Rotate  [G] Snap: %s  [E/Click] Place  [B] Exit"),
                *B->GetSelectedBuildItemId(), B->IsGridSnapEnabled() ? TEXT("GRID 25cm") : TEXT("FREE")));
        }
    }
    return FText::GetEmpty();
}

FText SShatteredHallsHUD::GetSelectedDocTitle() const
{
    const AShatteredHallsPlayerController* PC = GetPC();
    const UWorld* W = OwnerHUD.IsValid() ? OwnerHUD->GetWorld() : nullptr;
    if (PC && W)
    {
        if (const UMansionArchitectSubsystem* Arch = W->GetSubsystem<UMansionArchitectSubsystem>())
        {
            if (const auto* Def = Arch->GetCatalog().FindDocument(TCHAR_TO_UTF8(*PC->GetSelectedDocumentId())))
            {
                return FText::FromString(FString::Printf(TEXT("%s\n%s — %s"),
                    UTF8_TO_TCHAR(Def->Title.c_str()), UTF8_TO_TCHAR(Def->Author.c_str()), UTF8_TO_TCHAR(Def->DateLabel.c_str())));
            }
        }
    }
    return FText::FromString(TEXT("Select a discovered document to read."));
}

FText SShatteredHallsHUD::GetSelectedDocBody() const
{
    const AShatteredHallsPlayerController* PC = GetPC();
    const UWorld* W = OwnerHUD.IsValid() ? OwnerHUD->GetWorld() : nullptr;
    if (PC && W)
    {
        if (const UMansionArchitectSubsystem* Arch = W->GetSubsystem<UMansionArchitectSubsystem>())
        {
            if (const auto* Def = Arch->GetCatalog().FindDocument(TCHAR_TO_UTF8(*PC->GetSelectedDocumentId())))
            {
                return FText::FromString(UTF8_TO_TCHAR(Def->Body.c_str()));
            }
        }
    }
    return FText::FromString(TEXT("Explore Nightwood Manor to uncover journals, transcripts, and floorplan notes."));
}

EVisibility SShatteredHallsHUD::GetGameplayOverlayVisibility() const
{
    const AShatteredHallsPlayerController* PC = GetPC();
    return (PC && PC->GetActivePanel() == EActiveMenuPanel::None) ? EVisibility::Visible : EVisibility::Collapsed;
}

EVisibility SShatteredHallsHUD::GetPanelVisibility(int32 PanelType) const
{
    const AShatteredHallsPlayerController* PC = GetPC();
    return (PC && static_cast<int32>(PC->GetActivePanel()) == PanelType) ? EVisibility::Visible : EVisibility::Collapsed;
}

EVisibility SShatteredHallsHUD::GetBuildBarVisibility() const
{
    const AShatteredHallsCharacter* P = GetPlayer();
    return (P && P->GetBuildComponent() && P->GetBuildComponent()->IsBuildModeActive()) ? EVisibility::Visible : EVisibility::Collapsed;
}

EVisibility SShatteredHallsHUD::GetHoldBarVisibility() const
{
    const AShatteredHallsCharacter* P = GetPlayer();
    const float Prog = (P && P->GetInteractionComponent()) ? P->GetInteractionComponent()->GetHoldProgress() : 0.0f;
    return Prog > 0.01f ? EVisibility::Visible : EVisibility::Collapsed;
}

void SShatteredHallsHUD::RefreshNotifications()
{
    if (!NotificationBox.IsValid()) return;
    NotificationBox->ClearChildren();
    const AShatteredHallsCharacter* P = GetPlayer();
    if (!P) return;
    const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("GenericWhiteBox");
    for (const FString& Note : P->GetNotifications())
    {
        NotificationBox->AddSlot().AutoHeight().Padding(0, 0, 0, 4)
        [
            SNew(SBorder)
            .BorderImage(WhiteBrush)
            .BorderBackgroundColor(ShatteredUIStyle::BgHudBadge)
            .Padding(FMargin(10.0f, 5.0f))
            [
                SNew(STextBlock).Text(FText::FromString(Note)).ColorAndOpacity(ShatteredUIStyle::IvoryText)
            ]
        ];
    }
}

void SShatteredHallsHUD::RebuildDynamicLists()
{
    AShatteredHallsCharacter* P = GetPlayer();
    UWorld* W = OwnerHUD.IsValid() ? OwnerHUD->GetWorld() : nullptr;
    if (!P || !W) return;
    UMansionArchitectSubsystem* Arch = W->GetSubsystem<UMansionArchitectSubsystem>();
    if (!Arch) return;
    const auto& Cat = Arch->GetCatalog();

    if (InventoryListBox.IsValid() && P->GetInventoryComponent())
    {
        InventoryListBox->ClearChildren();
        InventoryListBox->AddSlot().AutoHeight().Padding(0, 0, 0, 6)
        [
            SNew(STextBlock).Text(FText::FromString(TEXT("ITEMS IN PACK"))).ColorAndOpacity(ShatteredUIStyle::AmberAccent)
        ];
        for (const auto& Stack : P->GetInventoryComponent()->GetCoreSystem().GetSlots())
        {
            const auto* Def = Cat.FindItem(Stack.ItemId);
            const FString Name = Def ? UTF8_TO_TCHAR(Def->Name.c_str()) : UTF8_TO_TCHAR(Stack.ItemId.c_str());
            const FString ItemIdF = UTF8_TO_TCHAR(Stack.ItemId.c_str());
            const bool bUsable = Def && Def->bUsable;
            InventoryListBox->AddSlot().AutoHeight().Padding(0, 2)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
                [
                    SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%s  x%d"), *Name, Stack.Count))).ColorAndOpacity(ShatteredUIStyle::IvoryText)
                ]
                + SHorizontalBox::Slot().AutoWidth()
                [
                    bUsable
                    ? StaticCastSharedRef<SWidget>(SNew(SButton).Text(FText::FromString(TEXT("Use"))).OnClicked(this, &SShatteredHallsHUD::OnUseItemClicked, ItemIdF))
                    : StaticCastSharedRef<SWidget>(SNew(STextBlock).Text(FText::FromString(TEXT(""))).ColorAndOpacity(ShatteredUIStyle::MutedText))
                ]
            ];
        }
    }

    if (RecipeListBox.IsValid() && P->GetInventoryComponent() && P->GetSkillComponent())
    {
        RecipeListBox->ClearChildren();
        RecipeListBox->AddSlot().AutoHeight().Padding(0, 0, 0, 6)
        [
            SNew(STextBlock).Text(FText::FromString(TEXT("CRAFTING RECIPES"))).ColorAndOpacity(ShatteredUIStyle::AmberAccent)
        ];
        const bool bBench = P->GetCraftingComponent() && P->GetCraftingComponent()->IsNearWorkbench();
        const bool bCook = P->GetCraftingComponent() && P->GetCraftingComponent()->IsNearCookingStation();
        for (const auto& R : Cat.GetRecipes())
        {
            std::string Why;
            const bool bCan = P->GetInventoryComponent()->GetCoreSystem().CanCraft(R, P->GetSkillComponent()->GetCoreSystem(), bBench, bCook, &Why);
            const FString RId = UTF8_TO_TCHAR(R.Id.c_str());
            FString Label = FString::Printf(TEXT("%s [%s]"), UTF8_TO_TCHAR(R.Name.c_str()), UTF8_TO_TCHAR(R.Category.c_str()));
            if (!bCan) Label += FString::Printf(TEXT("\n   (%s)"), UTF8_TO_TCHAR(Why.c_str()));

            RecipeListBox->AddSlot().AutoHeight().Padding(0, 2)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
                [
                    SNew(STextBlock).Text(FText::FromString(Label)).ColorAndOpacity(bCan ? ShatteredUIStyle::IvoryText : ShatteredUIStyle::MutedText)
                ]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                [
                    SNew(SButton).Text(FText::FromString(TEXT("Craft"))).IsEnabled(bCan).OnClicked(this, &SShatteredHallsHUD::OnCraftClicked, RId)
                ]
            ];
        }
    }

    if (JournalDocListBox.IsValid())
    {
        JournalDocListBox->ClearChildren();
        JournalDocListBox->AddSlot().AutoHeight().Padding(0, 0, 0, 6)
        [
            SNew(STextBlock).Text(FText::FromString(TEXT("DOCUMENTS"))).ColorAndOpacity(ShatteredUIStyle::AmberAccent)
        ];
        for (const FString& DocId : Arch->GetCollectedDocuments())
        {
            const auto* Def = Cat.FindDocument(TCHAR_TO_UTF8(*DocId));
            const FString Title = Def ? UTF8_TO_TCHAR(Def->Title.c_str()) : DocId;
            JournalDocListBox->AddSlot().AutoHeight().Padding(0, 2)
            [
                SNew(SButton).Text(FText::FromString(Title)).OnClicked(this, &SShatteredHallsHUD::OnSelectDocClicked, DocId)
            ];
        }
    }

    if (SkillListBox.IsValid() && P->GetSkillComponent())
    {
        SkillListBox->ClearChildren();
        SkillListBox->AddSlot().AutoHeight().Padding(0, 0, 0, 6)
        [
            SNew(STextBlock).Text(FText::FromString(TEXT("RPG SKILLS"))).ColorAndOpacity(ShatteredUIStyle::AmberAccent)
        ];
        const auto& SS = P->GetSkillComponent()->GetCoreSystem();
        for (int32 I = 0; I < static_cast<int32>(ShatteredCore::SkillType::Count); ++I)
        {
            const auto Sk = static_cast<ShatteredCore::SkillType>(I);
            const FString Line = FString::Printf(TEXT("%s: Lv.%d (%d/%d XP)"),
                UTF8_TO_TCHAR(ShatteredCore::SkillDisplayName(Sk).c_str()),
                SS.GetLevel(Sk), SS.GetXP(Sk), SS.GetXPForNextLevel(Sk));
            SkillListBox->AddSlot().AutoHeight().Padding(0, 3)
            [
                SNew(STextBlock).Text(FText::FromString(Line)).ColorAndOpacity(ShatteredUIStyle::IvoryText)
            ];
        }
    }
}

FReply SShatteredHallsHUD::OnCraftClicked(FString RecipeId)
{
    if (AShatteredHallsCharacter* P = GetPlayer())
    {
        if (P->GetCraftingComponent())
        {
            FString Msg;
            P->GetCraftingComponent()->TryCraftRecipe(RecipeId, Msg);
            RebuildDynamicLists();
        }
    }
    return FReply::Handled();
}

FReply SShatteredHallsHUD::OnUseItemClicked(FString ItemId)
{
    if (AShatteredHallsCharacter* P = GetPlayer())
    {
        if (P->GetInventoryComponent())
        {
            FString Msg;
            P->GetInventoryComponent()->UseItem(ItemId, Msg);
            P->PushNotification(Msg);
            RebuildDynamicLists();
        }
    }
    return FReply::Handled();
}

FReply SShatteredHallsHUD::OnSelectDocClicked(FString DocId)
{
    if (AShatteredHallsPlayerController* PC = GetPC()) PC->SetSelectedDocumentId(DocId);
    return FReply::Handled();
}

FReply SShatteredHallsHUD::OnSetTimeClicked(float Hour)
{
    if (UWorld* W = OwnerHUD.IsValid() ? OwnerHUD->GetWorld() : nullptr)
    {
        if (UDayNightSubsystem* Clock = W->GetSubsystem<UDayNightSubsystem>()) Clock->SetTimeOfDay(Hour);
    }
    return FReply::Handled();
}

FReply SShatteredHallsHUD::OnSetTimeScaleClicked(float Scale)
{
    if (UWorld* W = OwnerHUD.IsValid() ? OwnerHUD->GetWorld() : nullptr)
    {
        if (UDayNightSubsystem* Clock = W->GetSubsystem<UDayNightSubsystem>()) Clock->SetTimeScale(Scale);
    }
    return FReply::Handled();
}

FReply SShatteredHallsHUD::OnSetQualityClicked(int32 Level)
{
    if (UShatteredHallsUserSettings* S = UShatteredHallsUserSettings::GetShatteredSettings()) S->ApplyQualityPreset(Level);
    return FReply::Handled();
}

FReply SShatteredHallsHUD::OnSteamDeckClicked()
{
    if (UShatteredHallsUserSettings* S = UShatteredHallsUserSettings::GetShatteredSettings()) S->ApplySteamDeckPreset();
    return FReply::Handled();
}

FReply SShatteredHallsHUD::OnGrantResourcesClicked()
{
    if (AShatteredHallsCharacter* P = GetPlayer())
    {
        if (UInventoryComponent* Inv = P->GetInventoryComponent())
        {
            const TArray<FString> Ids = {
                TEXT("wood"), TEXT("metal"), TEXT("cloth"), TEXT("glass"), TEXT("leather"),
                TEXT("wax"), TEXT("electrical"), TEXT("chemicals"), TEXT("food"),
                TEXT("ectoplasm"), TEXT("arcane_crystal")
            };
            for (const FString& Id : Ids) Inv->AddItem(Id, 10);
            P->PushNotification(TEXT("[Debug] Granted +10 of crafting resources."));
        }
    }
    return FReply::Handled();
}

FReply SShatteredHallsHUD::OnSpawnEnemiesClicked()
{
    if (UWorld* W = OwnerHUD.IsValid() ? OwnerHUD->GetWorld() : nullptr)
    {
        if (AShatteredHallsGameMode* GM = Cast<AShatteredHallsGameMode>(W->GetAuthGameMode()))
        {
            GM->SpawnNightEntitiesIfNeeded(true);
        }
    }
    return FReply::Handled();
}

FReply SShatteredHallsHUD::OnTeleportClicked(FVector Pos, FString RoomId)
{
    if (AShatteredHallsCharacter* P = GetPlayer()) P->SetActorLocation(Pos);
    if (UWorld* W = OwnerHUD.IsValid() ? OwnerHUD->GetWorld() : nullptr)
    {
        if (UMansionArchitectSubsystem* Arch = W->GetSubsystem<UMansionArchitectSubsystem>()) Arch->RegisterRoomEntered(RoomId);
    }
    return FReply::Handled();
}

FReply SShatteredHallsHUD::OnAdjustSanityClicked(float Delta)
{
    if (AShatteredHallsCharacter* P = GetPlayer())
    {
        if (USanityComponent* San = P->GetSanityComponent())
        {
            San->GetMutableCoreSystem().ApplyItemEffect(Delta, 0.0, 0.0, 0.0);
        }
    }
    return FReply::Handled();
}

FReply SShatteredHallsHUD::OnToggleAIDebugClicked()
{
    if (AShatteredHallsPlayerController* PC = GetPC()) PC->ToggleAIDebug();
    return FReply::Handled();
}

FReply SShatteredHallsHUD::OnSaveClicked()
{
    if (AShatteredHallsPlayerController* PC = GetPC()) PC->QuickSave();
    return FReply::Handled();
}

FReply SShatteredHallsHUD::OnLoadClicked()
{
    if (AShatteredHallsPlayerController* PC = GetPC()) PC->QuickLoad();
    return FReply::Handled();
}

FReply SShatteredHallsHUD::OnClosePanelsClicked()
{
    if (AShatteredHallsPlayerController* PC = GetPC()) PC->CloseAllPanels();
    return FReply::Handled();
}

FReply SShatteredHallsHUD::OnQuitClicked()
{
    if (AShatteredHallsPlayerController* PC = GetPC())
    {
        UKismetSystemLibrary::QuitGame(PC, PC, EQuitPreference::Quit, false);
    }
    return FReply::Handled();
}
