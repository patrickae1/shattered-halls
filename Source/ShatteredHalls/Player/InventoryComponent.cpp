#include "Player/InventoryComponent.h"
#include "Player/ShatteredHallsCharacter.h"
#include "Player/SanityComponent.h"
#include "Core/MansionArchitectSubsystem.h"

UInventoryComponent::UInventoryComponent()
    : System(24)
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UInventoryComponent::BeginPlay()
{
    Super::BeginPlay();
    // Starter exploration kit for Alex Mercer
    AddItem(TEXT("brass_lantern"), 1);
    AddItem(TEXT("oil_flask"), 1);
    AddItem(TEXT("bandage"), 1);
    AddItem(TEXT("food"), 2);
    AddItem(TEXT("wood"), 4);
    AddItem(TEXT("metal"), 2);
}

const ShatteredCore::DataCatalog& UInventoryComponent::GetCatalog() const
{
    static ShatteredCore::DataCatalog Fallback;
    if (UWorld* World = GetWorld())
    {
        if (UMansionArchitectSubsystem* Arch = World->GetSubsystem<UMansionArchitectSubsystem>())
        {
            return Arch->GetCatalog();
        }
    }
    return Fallback;
}

int32 UInventoryComponent::AddItem(const FString& ItemId, int32 Count)
{
    const int32 Added = System.AddItem(TCHAR_TO_UTF8(*ItemId), Count, GetCatalog());
    if (Added > 0) OnInventoryChanged.Broadcast();
    return Added;
}

bool UInventoryComponent::RemoveItem(const FString& ItemId, int32 Count)
{
    const bool bOk = System.RemoveItem(TCHAR_TO_UTF8(*ItemId), Count);
    if (bOk) OnInventoryChanged.Broadcast();
    return bOk;
}

int32 UInventoryComponent::GetItemCount(const FString& ItemId) const
{
    return System.GetItemCount(TCHAR_TO_UTF8(*ItemId));
}

bool UInventoryComponent::UseItem(const FString& ItemId, FString& OutMessage)
{
    const ShatteredCore::UseItemResult Res = System.UseItem(TCHAR_TO_UTF8(*ItemId), GetCatalog());
    OutMessage = UTF8_TO_TCHAR(Res.Message.c_str());
    if (!Res.bConsumed) return false;

    if (AShatteredHallsCharacter* Char = Cast<AShatteredHallsCharacter>(GetOwner()))
    {
        if (USanityComponent* San = Char->GetSanityComponent())
        {
            San->GetMutableCoreSystem().ApplyItemEffect(Res.SanityDelta, Res.HealthDelta, Res.HungerDelta, Res.FuelValue);
        }
        if (ItemId == TEXT("brass_lantern")) Char->ToggleLantern();
        if (ItemId == TEXT("flashlight")) Char->ToggleFlashlight();
    }

    OnInventoryChanged.Broadcast();
    return true;
}

float UInventoryComponent::GetCursedSanityDrainRate() const
{
    return static_cast<float>(System.ComputeCursedSanityDrainRate(GetCatalog()));
}
