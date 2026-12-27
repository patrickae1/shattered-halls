#include "Player/ShatteredHallsPlayerController.h"
#include "Player/ShatteredHallsCharacter.h"
#include "Player/InteractionComponent.h"
#include "Player/BuildPlacementComponent.h"
#include "Core/SaveLoadSubsystem.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Engine/LocalPlayer.h"

AShatteredHallsPlayerController::AShatteredHallsPlayerController()
{
    bShowMouseCursor = false;
}

void AShatteredHallsPlayerController::BeginPlay()
{
    Super::BeginPlay();
    RefreshInputMode();
}

void AShatteredHallsPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    CreateEnhancedInputBindings();
}

void AShatteredHallsPlayerController::CreateEnhancedInputBindings()
{
    if (!IsLocalPlayerController()) return;
    UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
    UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent);
    if (!Subsystem || !EIC) return;

    RuntimeMappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_ShatteredHalls"));
    RuntimeInputActions.Empty();

    auto MakeAction = [&](const TCHAR* Name, EInputActionValueType Type, bool bTriggerWhenPaused = false) -> UInputAction*
    {
        UInputAction* Act = NewObject<UInputAction>(this, Name);
        Act->ValueType = Type;
        Act->bTriggerWhenPaused = bTriggerWhenPaused;
        RuntimeInputActions.Add(Act);
        return Act;
    };

    auto AddSwizzle = [&](FEnhancedActionKeyMapping& Map)
    {
        UInputModifierSwizzleAxis* Swiz = NewObject<UInputModifierSwizzleAxis>(this);
        Swiz->Order = EInputAxisSwizzle::YXZ;
        Map.Modifiers.Add(Swiz);
    };
    auto AddNegate = [&](FEnhancedActionKeyMapping& Map)
    {
        UInputModifierNegate* Neg = NewObject<UInputModifierNegate>(this);
        Map.Modifiers.Add(Neg);
    };

    // Move (WASD + Gamepad Left Stick for Steam Deck)
    UInputAction* IA_Move = MakeAction(TEXT("IA_Move"), EInputActionValueType::Axis2D);
    FEnhancedActionKeyMapping& W = RuntimeMappingContext->MapKey(IA_Move, EKeys::W); AddSwizzle(W);
    FEnhancedActionKeyMapping& S = RuntimeMappingContext->MapKey(IA_Move, EKeys::S); AddNegate(S); AddSwizzle(S);
    FEnhancedActionKeyMapping& A = RuntimeMappingContext->MapKey(IA_Move, EKeys::A); AddNegate(A);
    RuntimeMappingContext->MapKey(IA_Move, EKeys::D);
    RuntimeMappingContext->MapKey(IA_Move, EKeys::Gamepad_Left2D);

    // Look (Mouse + Gamepad Right Stick)
    UInputAction* IA_Look = MakeAction(TEXT("IA_Look"), EInputActionValueType::Axis2D);
    RuntimeMappingContext->MapKey(IA_Look, EKeys::Mouse2D);
    RuntimeMappingContext->MapKey(IA_Look, EKeys::Gamepad_Right2D);

    UInputAction* IA_Sprint = MakeAction(TEXT("IA_Sprint"), EInputActionValueType::Boolean);
    RuntimeMappingContext->MapKey(IA_Sprint, EKeys::LeftShift);
    RuntimeMappingContext->MapKey(IA_Sprint, EKeys::Gamepad_LeftThumbstick);

    UInputAction* IA_Crouch = MakeAction(TEXT("IA_Crouch"), EInputActionValueType::Boolean);
    RuntimeMappingContext->MapKey(IA_Crouch, EKeys::C);
    RuntimeMappingContext->MapKey(IA_Crouch, EKeys::LeftControl);
    RuntimeMappingContext->MapKey(IA_Crouch, EKeys::Gamepad_FaceButton_Right);

    UInputAction* IA_Interact = MakeAction(TEXT("IA_Interact"), EInputActionValueType::Boolean);
    RuntimeMappingContext->MapKey(IA_Interact, EKeys::E);
    RuntimeMappingContext->MapKey(IA_Interact, EKeys::Gamepad_FaceButton_Bottom);

    UInputAction* IA_Lantern = MakeAction(TEXT("IA_Lantern"), EInputActionValueType::Boolean);
    RuntimeMappingContext->MapKey(IA_Lantern, EKeys::L);
    RuntimeMappingContext->MapKey(IA_Lantern, EKeys::Gamepad_DPad_Up);

    UInputAction* IA_Flashlight = MakeAction(TEXT("IA_Flashlight"), EInputActionValueType::Boolean);
    RuntimeMappingContext->MapKey(IA_Flashlight, EKeys::F);
    RuntimeMappingContext->MapKey(IA_Flashlight, EKeys::Gamepad_DPad_Right);

    UInputAction* IA_Primary = MakeAction(TEXT("IA_Primary"), EInputActionValueType::Boolean);
    RuntimeMappingContext->MapKey(IA_Primary, EKeys::LeftMouseButton);
    RuntimeMappingContext->MapKey(IA_Primary, EKeys::Gamepad_RightTrigger);

    UInputAction* IA_Build = MakeAction(TEXT("IA_Build"), EInputActionValueType::Boolean);
    RuntimeMappingContext->MapKey(IA_Build, EKeys::B);
    RuntimeMappingContext->MapKey(IA_Build, EKeys::Gamepad_DPad_Down);

    UInputAction* IA_RotateBuild = MakeAction(TEXT("IA_RotateBuild"), EInputActionValueType::Boolean);
    RuntimeMappingContext->MapKey(IA_RotateBuild, EKeys::R);
    RuntimeMappingContext->MapKey(IA_RotateBuild, EKeys::Gamepad_RightShoulder);

    UInputAction* IA_GridSnap = MakeAction(TEXT("IA_GridSnap"), EInputActionValueType::Boolean);
    RuntimeMappingContext->MapKey(IA_GridSnap, EKeys::G);

    UInputAction* IA_CycleBuild = MakeAction(TEXT("IA_CycleBuild"), EInputActionValueType::Boolean);
    RuntimeMappingContext->MapKey(IA_CycleBuild, EKeys::Q);
    RuntimeMappingContext->MapKey(IA_CycleBuild, EKeys::Gamepad_LeftShoulder);

    UInputAction* IA_Inv = MakeAction(TEXT("IA_Inventory"), EInputActionValueType::Boolean, true);
    RuntimeMappingContext->MapKey(IA_Inv, EKeys::Tab);
    RuntimeMappingContext->MapKey(IA_Inv, EKeys::I);
    RuntimeMappingContext->MapKey(IA_Inv, EKeys::Gamepad_Special_Left);

    UInputAction* IA_Journal = MakeAction(TEXT("IA_Journal"), EInputActionValueType::Boolean, true);
    RuntimeMappingContext->MapKey(IA_Journal, EKeys::J);
    RuntimeMappingContext->MapKey(IA_Journal, EKeys::Gamepad_FaceButton_Top);

    UInputAction* IA_Pause = MakeAction(TEXT("IA_Pause"), EInputActionValueType::Boolean, true);
    RuntimeMappingContext->MapKey(IA_Pause, EKeys::Escape);
    RuntimeMappingContext->MapKey(IA_Pause, EKeys::Gamepad_Special_Right);

    UInputAction* IA_Debug = MakeAction(TEXT("IA_Debug"), EInputActionValueType::Boolean, true);
    RuntimeMappingContext->MapKey(IA_Debug, EKeys::F1);

    UInputAction* IA_QSave = MakeAction(TEXT("IA_QuickSave"), EInputActionValueType::Boolean, true);
    RuntimeMappingContext->MapKey(IA_QSave, EKeys::F5);

    UInputAction* IA_QLoad = MakeAction(TEXT("IA_QuickLoad"), EInputActionValueType::Boolean, true);
    RuntimeMappingContext->MapKey(IA_QLoad, EKeys::F9);

    Subsystem->ClearAllMappings();
    Subsystem->AddMappingContext(RuntimeMappingContext, 0);

    EIC->BindAction(IA_Move, ETriggerEvent::Triggered, this, &AShatteredHallsPlayerController::OnMove);
    EIC->BindAction(IA_Look, ETriggerEvent::Triggered, this, &AShatteredHallsPlayerController::OnLook);
    EIC->BindAction(IA_Sprint, ETriggerEvent::Started, this, &AShatteredHallsPlayerController::OnSprintStart);
    EIC->BindAction(IA_Sprint, ETriggerEvent::Completed, this, &AShatteredHallsPlayerController::OnSprintStop);
    EIC->BindAction(IA_Crouch, ETriggerEvent::Started, this, &AShatteredHallsPlayerController::OnCrouchToggle);
    EIC->BindAction(IA_Interact, ETriggerEvent::Started, this, &AShatteredHallsPlayerController::OnInteractStart);
    EIC->BindAction(IA_Interact, ETriggerEvent::Completed, this, &AShatteredHallsPlayerController::OnInteractStop);
    EIC->BindAction(IA_Lantern, ETriggerEvent::Started, this, &AShatteredHallsPlayerController::OnToggleLantern);
    EIC->BindAction(IA_Flashlight, ETriggerEvent::Started, this, &AShatteredHallsPlayerController::OnToggleFlashlight);
    EIC->BindAction(IA_Primary, ETriggerEvent::Started, this, &AShatteredHallsPlayerController::OnPrimaryAction);
    EIC->BindAction(IA_Build, ETriggerEvent::Started, this, &AShatteredHallsPlayerController::OnToggleBuildMode);
    EIC->BindAction(IA_RotateBuild, ETriggerEvent::Started, this, &AShatteredHallsPlayerController::OnRotateBuild);
    EIC->BindAction(IA_GridSnap, ETriggerEvent::Started, this, &AShatteredHallsPlayerController::OnToggleGridSnap);
    EIC->BindAction(IA_CycleBuild, ETriggerEvent::Started, this, &AShatteredHallsPlayerController::OnCycleBuildNext);
    EIC->BindAction(IA_Inv, ETriggerEvent::Started, this, &AShatteredHallsPlayerController::ToggleInventoryPanel);
    EIC->BindAction(IA_Journal, ETriggerEvent::Started, this, &AShatteredHallsPlayerController::ToggleJournalPanel);
    EIC->BindAction(IA_Pause, ETriggerEvent::Started, this, &AShatteredHallsPlayerController::TogglePausePanel);
    EIC->BindAction(IA_Debug, ETriggerEvent::Started, this, &AShatteredHallsPlayerController::ToggleDebugPanel);
    EIC->BindAction(IA_QSave, ETriggerEvent::Started, this, &AShatteredHallsPlayerController::QuickSave);
    EIC->BindAction(IA_QLoad, ETriggerEvent::Started, this, &AShatteredHallsPlayerController::QuickLoad);
}

void AShatteredHallsPlayerController::RefreshInputMode()
{
    if (ActivePanel == EActiveMenuPanel::None)
    {
        FInputModeGameOnly Mode;
        SetInputMode(Mode);
        bShowMouseCursor = false;
    }
    else
    {
        FInputModeGameAndUI Mode;
        Mode.SetHideCursorDuringCapture(false);
        SetInputMode(Mode);
        bShowMouseCursor = true;
    }
}

void AShatteredHallsPlayerController::ToggleInventoryPanel()
{
    ActivePanel = (ActivePanel == EActiveMenuPanel::InventoryAndCrafting) ? EActiveMenuPanel::None : EActiveMenuPanel::InventoryAndCrafting;
    RefreshInputMode();
}

void AShatteredHallsPlayerController::ToggleJournalPanel()
{
    ActivePanel = (ActivePanel == EActiveMenuPanel::JournalAndSkills) ? EActiveMenuPanel::None : EActiveMenuPanel::JournalAndSkills;
    RefreshInputMode();
}

void AShatteredHallsPlayerController::TogglePausePanel()
{
    ActivePanel = (ActivePanel == EActiveMenuPanel::PauseAndSettings) ? EActiveMenuPanel::None : EActiveMenuPanel::PauseAndSettings;
    RefreshInputMode();
}

void AShatteredHallsPlayerController::ToggleDebugPanel()
{
    ActivePanel = (ActivePanel == EActiveMenuPanel::DebugTools) ? EActiveMenuPanel::None : EActiveMenuPanel::DebugTools;
    RefreshInputMode();
}

void AShatteredHallsPlayerController::CloseAllPanels()
{
    ActivePanel = EActiveMenuPanel::None;
    RefreshInputMode();
}

void AShatteredHallsPlayerController::OpenDocumentInJournal(const FString& DocId)
{
    SelectedDocumentId = DocId;
    ActivePanel = EActiveMenuPanel::JournalAndSkills;
    RefreshInputMode();
}

void AShatteredHallsPlayerController::QuickSave()
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (USaveLoadSubsystem* Save = GI->GetSubsystem<USaveLoadSubsystem>())
        {
            const bool bOk = Save->SaveCurrentGame();
            if (AShatteredHallsCharacter* C = Cast<AShatteredHallsCharacter>(GetPawn()))
            {
                C->PushNotification(bOk ? TEXT("Quick Saved (F5).") : TEXT("Save failed."));
            }
        }
    }
}

void AShatteredHallsPlayerController::QuickLoad()
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (USaveLoadSubsystem* Save = GI->GetSubsystem<USaveLoadSubsystem>())
        {
            const bool bOk = Save->LoadSavedGame();
            if (AShatteredHallsCharacter* C = Cast<AShatteredHallsCharacter>(GetPawn()))
            {
                C->PushNotification(bOk ? TEXT("Quick Loaded (F9).") : TEXT("No save found."));
            }
        }
    }
}

void AShatteredHallsPlayerController::ToggleAIDebug()
{
    bAIDebugDraw = !bAIDebugDraw;
}

void AShatteredHallsPlayerController::OnMove(const FInputActionValue& Value)
{
    if (ActivePanel != EActiveMenuPanel::None) return;
    if (AShatteredHallsCharacter* C = Cast<AShatteredHallsCharacter>(GetPawn())) C->MoveInput(Value.Get<FVector2D>());
}

void AShatteredHallsPlayerController::OnLook(const FInputActionValue& Value)
{
    if (ActivePanel != EActiveMenuPanel::None) return;
    if (AShatteredHallsCharacter* C = Cast<AShatteredHallsCharacter>(GetPawn())) C->LookInput(Value.Get<FVector2D>());
}

void AShatteredHallsPlayerController::OnSprintStart()
{
    if (AShatteredHallsCharacter* C = Cast<AShatteredHallsCharacter>(GetPawn())) C->SetSprinting(true);
}

void AShatteredHallsPlayerController::OnSprintStop()
{
    if (AShatteredHallsCharacter* C = Cast<AShatteredHallsCharacter>(GetPawn())) C->SetSprinting(false);
}

void AShatteredHallsPlayerController::OnCrouchToggle()
{
    if (ActivePanel != EActiveMenuPanel::None) return;
    if (AShatteredHallsCharacter* C = Cast<AShatteredHallsCharacter>(GetPawn())) C->ToggleCrouchState();
}

void AShatteredHallsPlayerController::OnInteractStart()
{
    if (ActivePanel != EActiveMenuPanel::None) return;
    if (AShatteredHallsCharacter* C = Cast<AShatteredHallsCharacter>(GetPawn()))
    {
        if (C->GetBuildComponent() && C->GetBuildComponent()->IsBuildModeActive())
        {
            C->GetBuildComponent()->ConfirmPlacement();
            return;
        }
        if (C->GetInteractionComponent()) C->GetInteractionComponent()->SetInteractHeld(true);
    }
}

void AShatteredHallsPlayerController::OnInteractStop()
{
    if (AShatteredHallsCharacter* C = Cast<AShatteredHallsCharacter>(GetPawn()))
    {
        if (C->GetInteractionComponent()) C->GetInteractionComponent()->SetInteractHeld(false);
    }
}

void AShatteredHallsPlayerController::OnToggleLantern()
{
    if (AShatteredHallsCharacter* C = Cast<AShatteredHallsCharacter>(GetPawn())) C->ToggleLantern();
}

void AShatteredHallsPlayerController::OnToggleFlashlight()
{
    if (AShatteredHallsCharacter* C = Cast<AShatteredHallsCharacter>(GetPawn())) C->ToggleFlashlight();
}

void AShatteredHallsPlayerController::OnPrimaryAction()
{
    if (ActivePanel != EActiveMenuPanel::None) return;
    if (AShatteredHallsCharacter* C = Cast<AShatteredHallsCharacter>(GetPawn()))
    {
        if (C->GetBuildComponent() && C->GetBuildComponent()->IsBuildModeActive())
        {
            C->GetBuildComponent()->ConfirmPlacement();
        }
        else
        {
            C->PerformMeleeShove();
        }
    }
}

void AShatteredHallsPlayerController::OnToggleBuildMode()
{
    if (ActivePanel != EActiveMenuPanel::None) return;
    if (AShatteredHallsCharacter* C = Cast<AShatteredHallsCharacter>(GetPawn()))
    {
        if (C->GetBuildComponent()) C->GetBuildComponent()->ToggleBuildMode();
    }
}

void AShatteredHallsPlayerController::OnRotateBuild()
{
    if (AShatteredHallsCharacter* C = Cast<AShatteredHallsCharacter>(GetPawn()))
    {
        if (C->GetBuildComponent() && C->GetBuildComponent()->IsBuildModeActive())
        {
            C->GetBuildComponent()->RotatePreview(45.0f);
        }
    }
}

void AShatteredHallsPlayerController::OnToggleGridSnap()
{
    if (AShatteredHallsCharacter* C = Cast<AShatteredHallsCharacter>(GetPawn()))
    {
        if (C->GetBuildComponent() && C->GetBuildComponent()->IsBuildModeActive())
        {
            C->GetBuildComponent()->ToggleGridSnap();
        }
    }
}

void AShatteredHallsPlayerController::OnCycleBuildNext()
{
    if (AShatteredHallsCharacter* C = Cast<AShatteredHallsCharacter>(GetPawn()))
    {
        if (C->GetBuildComponent() && C->GetBuildComponent()->IsBuildModeActive())
        {
            C->GetBuildComponent()->CycleSelectedBuildItem(1);
        }
    }
}
