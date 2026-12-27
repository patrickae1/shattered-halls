#include "Player/InteractionComponent.h"
#include "Player/ShatteredHallsCharacter.h"
#include "World/InteractableInterface.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"

UInteractionComponent::UInteractionComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

AActor* UInteractionComponent::TraceForInteractable() const
{
    const AShatteredHallsCharacter* Char = Cast<AShatteredHallsCharacter>(GetOwner());
    if (!Char || !Char->GetFollowCamera() || !GetWorld()) return nullptr;

    const FVector Start = Char->GetFollowCamera()->GetComponentLocation();
    const FVector End = Start + Char->GetFollowCamera()->GetForwardVector() * 480.0f;

    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(InteractTrace), false, Char);
    if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
    {
        AActor* HitActor = Hit.GetActor();
        if (HitActor && HitActor->Implements<UInteractableInterface>())
        {
            if (const IInteractableInterface* Iface = Cast<IInteractableInterface>(HitActor))
            {
                if (Iface->CanInteract(const_cast<AShatteredHallsCharacter*>(Char)))
                {
                    return HitActor;
                }
            }
        }
    }
    return nullptr;
}

void UInteractionComponent::SetInteractHeld(bool bHeld)
{
    if (bHeld && !bInteractHeld)
    {
        AActor* Target = FocusedActor.Get();
        if (Target)
        {
            if (IInteractableInterface* Iface = Cast<IInteractableInterface>(Target))
            {
                HoldDuration = Iface->GetInteractDuration(GetOwner());
                HoldElapsed = 0.0f;
                if (HoldDuration <= 0.05f)
                {
                    Iface->OnInteract(GetOwner());
                    HoldProgress = 0.0f;
                }
            }
        }
    }
    if (!bHeld)
    {
        HoldElapsed = 0.0f;
        HoldProgress = 0.0f;
    }
    bInteractHeld = bHeld;
}

void UInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    AActor* NewFocus = TraceForInteractable();
    if (NewFocus != FocusedActor.Get())
    {
        FocusedActor = NewFocus;
        HoldElapsed = 0.0f;
        HoldProgress = 0.0f;
    }

    if (AActor* Target = FocusedActor.Get())
    {
        if (IInteractableInterface* Iface = Cast<IInteractableInterface>(Target))
        {
            CurrentPrompt = Iface->GetInteractPrompt(GetOwner());
            if (bInteractHeld && HoldDuration > 0.05f)
            {
                HoldElapsed += DeltaTime;
                HoldProgress = FMath::Clamp(HoldElapsed / HoldDuration, 0.0f, 1.0f);
                if (HoldElapsed >= HoldDuration)
                {
                    Iface->OnInteract(GetOwner());
                    bInteractHeld = false;
                    HoldElapsed = 0.0f;
                    HoldProgress = 0.0f;
                }
            }
            return;
        }
    }

    CurrentPrompt.Empty();
    HoldProgress = 0.0f;
}
