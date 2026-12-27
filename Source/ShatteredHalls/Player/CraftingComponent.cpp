#include "Player/CraftingComponent.h"
#include "Player/ShatteredHallsCharacter.h"
#include "Player/InventoryComponent.h"
#include "Player/SkillProgressionComponent.h"
#include "Player/BuildPlacementComponent.h"
#include "Core/MansionArchitectSubsystem.h"
#include "Audio/ShatteredAudioDirector.h"
#include "EngineUtils.h"

UCraftingComponent::UCraftingComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

bool UCraftingComponent::IsNearWorkbench() const
{
    const AShatteredHallsCharacter* Char = Cast<AShatteredHallsCharacter>(GetOwner());
    if (!Char || !Char->GetBuildComponent()) return false;
    const FVector L = Char->GetActorLocation();
    return Char->GetBuildComponent()->GetCoreSystem().HasStationNear(
        ShatteredCore::StructureType::Workbench, {L.X, L.Y, L.Z}, 380.0);
}

bool UCraftingComponent::IsNearCookingStation() const
{
    const AShatteredHallsCharacter* Char = Cast<AShatteredHallsCharacter>(GetOwner());
    if (!Char || !Char->GetBuildComponent()) return false;
    const FVector L = Char->GetActorLocation();
    return Char->GetBuildComponent()->GetCoreSystem().HasStationNear(
        ShatteredCore::StructureType::CookingStation, {L.X, L.Y, L.Z}, 380.0);
}

bool UCraftingComponent::TryCraftRecipe(const FString& RecipeId, FString& OutMessage)
{
    AShatteredHallsCharacter* Char = Cast<AShatteredHallsCharacter>(GetOwner());
    UWorld* World = GetWorld();
    if (!Char || !World || !Char->GetInventoryComponent() || !Char->GetSkillComponent())
    {
        OutMessage = TEXT("Crafting unavailable.");
        return false;
    }

    UMansionArchitectSubsystem* Arch = World->GetSubsystem<UMansionArchitectSubsystem>();
    if (!Arch) return false;

    const ShatteredCore::CraftResult Res = Char->GetInventoryComponent()->GetMutableCoreSystem().Craft(
        TCHAR_TO_UTF8(*RecipeId),
        Arch->GetCatalog(),
        Char->GetSkillComponent()->GetMutableCoreSystem(),
        IsNearWorkbench(),
        IsNearCookingStation());

    OutMessage = UTF8_TO_TCHAR(Res.Reason.c_str());
    if (Res.bSuccess)
    {
        Char->GetInventoryComponent()->BroadcastInventoryChanged();
        Char->PushNotification(OutMessage);
        if (Res.bLeveledUp)
        {
            const FString SkillName = UTF8_TO_TCHAR(ShatteredCore::SkillDisplayName(Res.XpSkill).c_str());
            Char->PushNotification(FString::Printf(TEXT("Skill Up! %s reached Level %d"), *SkillName, Char->GetSkillComponent()->GetLevel(Res.XpSkill)));
        }
        for (TActorIterator<AShatteredAudioDirector> It(World); It; ++It)
        {
            It->PlayOneShot(EShatteredSfx::CraftBuild, Char->GetActorLocation());
            break;
        }
    }
    return Res.bSuccess;
}
