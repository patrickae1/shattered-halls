#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"
#include "ShatteredHallsPlayerController.generated.h"

class UInputMappingContext;
class UInputAction;

UENUM(BlueprintType)
enum class EActiveMenuPanel : uint8
{
    None,
    InventoryAndCrafting,
    JournalAndSkills,
    PauseAndSettings,
    DebugTools
};

UCLASS()
class SHATTEREDHALLS_API AShatteredHallsPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    AShatteredHallsPlayerController();

    virtual void SetupInputComponent() override;
    virtual void BeginPlay() override;

    EActiveMenuPanel GetActivePanel() const { return ActivePanel; }
    FString GetSelectedDocumentId() const { return SelectedDocumentId; }
    void SetSelectedDocumentId(const FString& DocId) { SelectedDocumentId = DocId; }

    void ToggleInventoryPanel();
    void ToggleJournalPanel();
    void TogglePausePanel();
    void ToggleDebugPanel();
    void CloseAllPanels();
    void OpenDocumentInJournal(const FString& DocId);

    void QuickSave();
    void QuickLoad();
    void ToggleAIDebug();
    bool IsAIDebugEnabled() const { return bAIDebugDraw; }

protected:
    UPROPERTY()
    TObjectPtr<UInputMappingContext> RuntimeMappingContext;

    UPROPERTY()
    TArray<TObjectPtr<UInputAction>> RuntimeInputActions;

private:
    EActiveMenuPanel ActivePanel = EActiveMenuPanel::None;
    FString SelectedDocumentId;
    bool bAIDebugDraw = false;

    void CreateEnhancedInputBindings();
    void RefreshInputMode();

    void OnMove(const FInputActionValue& Value);
    void OnLook(const FInputActionValue& Value);
    void OnSprintStart();
    void OnSprintStop();
    void OnCrouchToggle();
    void OnInteractStart();
    void OnInteractStop();
    void OnToggleLantern();
    void OnToggleFlashlight();
    void OnPrimaryAction();
    void OnToggleBuildMode();
    void OnRotateBuild();
    void OnToggleGridSnap();
    void OnCycleBuildNext();
};
