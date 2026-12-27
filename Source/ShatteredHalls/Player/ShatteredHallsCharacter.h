#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ShatteredHallsCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UPointLightComponent;
class USpotLightComponent;
class UStaticMeshComponent;
class UAIPerceptionStimuliSourceComponent;
class UInventoryComponent;
class UCraftingComponent;
class USanityComponent;
class USkillProgressionComponent;
class UBuildPlacementComponent;
class UInteractionComponent;

UCLASS()
class SHATTEREDHALLS_API AShatteredHallsCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AShatteredHallsCharacter();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

    void MoveInput(const FVector2D& Axis);
    void LookInput(const FVector2D& Axis);
    void SetSprinting(bool bSprint);
    void ToggleCrouchState();
    void ToggleLantern();
    void ToggleFlashlight();
    void PerformMeleeShove();

    bool IsSprinting() const { return bIsSprinting; }
    bool IsLanternLit() const;
    float GetCurrentEmfReading() const;

    void PushNotification(const FString& Text);
    const TArray<FString>& GetNotifications() const { return RecentNotifications; }

    UCameraComponent* GetFollowCamera() const { return FollowCamera; }
    UInventoryComponent* GetInventoryComponent() const { return InventoryComp; }
    UCraftingComponent* GetCraftingComponent() const { return CraftingComp; }
    USanityComponent* GetSanityComponent() const { return SanityComp; }
    USkillProgressionComponent* GetSkillComponent() const { return SkillComp; }
    UBuildPlacementComponent* GetBuildComponent() const { return BuildComp; }
    UInteractionComponent* GetInteractionComponent() const { return InteractionComp; }

protected:
    UPROPERTY(VisibleAnywhere, Category="Camera")
    USpringArmComponent* CameraBoom;

    UPROPERTY(VisibleAnywhere, Category="Camera")
    UCameraComponent* FollowCamera;

    UPROPERTY(VisibleAnywhere, Category="Visuals")
    UStaticMeshComponent* CoatMesh;

    UPROPERTY(VisibleAnywhere, Category="Visuals")
    UStaticMeshComponent* HeadMesh;

    UPROPERTY(VisibleAnywhere, Category="Visuals")
    UStaticMeshComponent* LanternMesh;

    UPROPERTY(VisibleAnywhere, Category="Lighting")
    UPointLightComponent* LanternLight;

    UPROPERTY(VisibleAnywhere, Category="Lighting")
    USpotLightComponent* FlashlightSpot;

    UPROPERTY(VisibleAnywhere, Category="AI")
    UAIPerceptionStimuliSourceComponent* StimuliSource;

    UPROPERTY(VisibleAnywhere, Category="Survival")
    UInventoryComponent* InventoryComp;

    UPROPERTY(VisibleAnywhere, Category="Survival")
    UCraftingComponent* CraftingComp;

    UPROPERTY(VisibleAnywhere, Category="Survival")
    USanityComponent* SanityComp;

    UPROPERTY(VisibleAnywhere, Category="Survival")
    USkillProgressionComponent* SkillComp;

    UPROPERTY(VisibleAnywhere, Category="Survival")
    UBuildPlacementComponent* BuildComp;

    UPROPERTY(VisibleAnywhere, Category="Survival")
    UInteractionComponent* InteractionComp;

private:
    bool bIsSprinting = false;
    bool bCrouchToggle = false;
    float FootstepTimer = 0.0f;
    float ShoveCooldown = 0.0f;
    float LanternFlickerTime = 0.0f;
    TArray<FString> RecentNotifications;
    TArray<float> NotificationTimers;
};
