#include "Core/SaveLoadSubsystem.h"
#include "Core/ShatteredHallsSaveGame.h"
#include "Core/DayNightSubsystem.h"
#include "Core/MansionArchitectSubsystem.h"
#include "Player/ShatteredHallsCharacter.h"
#include "Player/InventoryComponent.h"
#include "Player/SanityComponent.h"
#include "Player/SkillProgressionComponent.h"
#include "Player/BuildPlacementComponent.h"
#include "World/DismantleablePropActor.h"
#include "World/SearchableContainerActor.h"
#include "World/LoreDocumentActor.h"
#include "CoreLogic/SaveSerializer.h"
#include "ShatteredHalls.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "EngineUtils.h"

bool USaveLoadSubsystem::DoesSaveExist(const FString& SlotName) const
{
    return UGameplayStatics::DoesSaveGameExist(SlotName, 0);
}

bool USaveLoadSubsystem::SaveCurrentGame(const FString& SlotName)
{
    UWorld* World = GetWorld();
    if (!World) return false;

    ShatteredCore::SaveSnapshot Snap;
    Snap.SchemaVersion = 1;

    if (UDayNightSubsystem* Clock = World->GetSubsystem<UDayNightSubsystem>())
    {
        Snap.DayNumber = Clock->GetDayNumber();
        Snap.HourOfDay = Clock->GetHourOfDay();
        Snap.NightsSurvived = Clock->GetNightsSurvived();
        Snap.TimeScale = Clock->GetTimeScale();
    }

    if (UMansionArchitectSubsystem* Arch = World->GetSubsystem<UMansionArchitectSubsystem>())
    {
        Snap.CurrentRoomId = TCHAR_TO_UTF8(*Arch->GetCurrentRoomId());
        for (const FString& R : Arch->GetDiscoveredRooms()) Snap.DiscoveredRooms.push_back(TCHAR_TO_UTF8(*R));
        for (const FString& D : Arch->GetCollectedDocuments()) Snap.CollectedDocuments.push_back(TCHAR_TO_UTF8(*D));
        for (const FString& P : Arch->GetDismantledProps()) Snap.DismantledPropIds.push_back(TCHAR_TO_UTF8(*P));
        for (const FString& C : Arch->GetLootedContainers()) Snap.LootedContainerIds.push_back(TCHAR_TO_UTF8(*C));
    }

    if (AShatteredHallsCharacter* Player = Cast<AShatteredHallsCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
    {
        const FVector Loc = Player->GetActorLocation();
        Snap.PlayerPosition = {Loc.X, Loc.Y, Loc.Z};
        Snap.PlayerYaw = Player->GetActorRotation().Yaw;

        if (UInventoryComponent* Inv = Player->GetInventoryComponent())
        {
            Snap.Inventory = Inv->GetCoreSystem().GetSlots();
            Snap.StorageStash = Inv->GetStorageStash();
        }
        if (USanityComponent* San = Player->GetSanityComponent())
        {
            Snap.Vitals = San->GetCoreSystem().GetVitals();
        }
        if (USkillProgressionComponent* Skills = Player->GetSkillComponent())
        {
            Skills->GetCoreSystem().ExportToMaps(Snap.SkillLevels, Snap.SkillXP);
        }
        if (UBuildPlacementComponent* Build = Player->GetBuildComponent())
        {
            Snap.PlacedStructures = Build->GetCoreSystem().GetStructures();
        }
    }

    const std::string JsonText = ShatteredCore::SaveSerializer::SerializeToJson(Snap);
    const FString FJson = UTF8_TO_TCHAR(JsonText.c_str());

    UShatteredHallsSaveGame* SaveObj = Cast<UShatteredHallsSaveGame>(
        UGameplayStatics::CreateSaveGameObject(UShatteredHallsSaveGame::StaticClass()));
    if (!SaveObj)
    {
        OnSaveCompleted.Broadcast(false, TEXT("Failed to allocate save object."));
        return false;
    }

    SaveObj->SerializedSnapshotJson = FJson;
    SaveObj->SavedAtUtc = FDateTime::UtcNow();

    const bool bOk = UGameplayStatics::SaveGameToSlot(SaveObj, SlotName, 0);
    // Also store a readable JSON backup inside Saved/SaveGames/
    const FString BackupPath = FPaths::ProjectSavedDir() / TEXT("SaveGames") / (SlotName + TEXT(".json"));
    FFileHelper::SaveStringToFile(FJson, *BackupPath);

    UE_LOG(LogShatteredHalls, Log, TEXT("SaveCurrentGame (%s): %s"), *SlotName, bOk ? TEXT("OK") : TEXT("FAILED"));
    OnSaveCompleted.Broadcast(bOk, bOk ? TEXT("Game saved to Nightwood archive.") : TEXT("Save failed."));
    return bOk;
}

bool USaveLoadSubsystem::LoadSavedGame(const FString& SlotName)
{
    UWorld* World = GetWorld();
    if (!World) return false;

    FString FJson;
    if (UShatteredHallsSaveGame* SaveObj = Cast<UShatteredHallsSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0)))
    {
        FJson = SaveObj->SerializedSnapshotJson;
    }
    else
    {
        const FString BackupPath = FPaths::ProjectSavedDir() / TEXT("SaveGames") / (SlotName + TEXT(".json"));
        if (!FFileHelper::LoadFileToString(FJson, *BackupPath))
        {
            OnLoadCompleted.Broadcast(false, TEXT("No save file found."));
            return false;
        }
    }

    ShatteredCore::SaveSnapshot Snap;
    std::string Err;
    if (!ShatteredCore::SaveSerializer::DeserializeFromJson(TCHAR_TO_UTF8(*FJson), Snap, Err))
    {
        OnLoadCompleted.Broadcast(false, FString::Printf(TEXT("Save parse error: %s"), UTF8_TO_TCHAR(Err.c_str())));
        return false;
    }

    if (UDayNightSubsystem* Clock = World->GetSubsystem<UDayNightSubsystem>())
    {
        Clock->RestoreState(Snap.DayNumber, static_cast<float>(Snap.HourOfDay), Snap.NightsSurvived, static_cast<float>(Snap.TimeScale));
    }

    if (UMansionArchitectSubsystem* Arch = World->GetSubsystem<UMansionArchitectSubsystem>())
    {
        TArray<FString> Rooms, Docs, Props, Containers;
        for (const auto& S : Snap.DiscoveredRooms) Rooms.Add(UTF8_TO_TCHAR(S.c_str()));
        for (const auto& S : Snap.CollectedDocuments) Docs.Add(UTF8_TO_TCHAR(S.c_str()));
        for (const auto& S : Snap.DismantledPropIds) Props.Add(UTF8_TO_TCHAR(S.c_str()));
        for (const auto& S : Snap.LootedContainerIds) Containers.Add(UTF8_TO_TCHAR(S.c_str()));
        Arch->SetDiscoveredRooms(Rooms);
        Arch->SetCollectedDocuments(Docs);
        Arch->SetDismantledProps(Props);
        Arch->SetLootedContainers(Containers);
        Arch->RegisterRoomEntered(UTF8_TO_TCHAR(Snap.CurrentRoomId.c_str()));

        // Reconcile dismantled props, looted containers, and collected lore documents
        for (TActorIterator<ADismantleablePropActor> It(World); It; ++It)
        {
            if (Arch->IsPropDismantled(It->PropId)) It->ApplyDismantledState();
        }
        for (TActorIterator<ASearchableContainerActor> It(World); It; ++It)
        {
            if (Arch->IsContainerLooted(It->ContainerId)) It->ApplyLootedState();
        }
        for (TActorIterator<ALoreDocumentActor> It(World); It; ++It)
        {
            if (Arch->IsDocumentCollected(It->DocumentId)) It->ApplyCollectedState();
        }
    }

    if (AShatteredHallsCharacter* Player = Cast<AShatteredHallsCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
    {
        Player->SetActorLocationAndRotation(
            FVector(Snap.PlayerPosition.X, Snap.PlayerPosition.Y, Snap.PlayerPosition.Z),
            FRotator(0.0f, Snap.PlayerYaw, 0.0f));

        if (UInventoryComponent* Inv = Player->GetInventoryComponent())
        {
            Inv->GetMutableCoreSystem().SetSlots(Snap.Inventory);
            Inv->SetStorageStash(Snap.StorageStash);
            Inv->BroadcastInventoryChanged();
        }
        if (USanityComponent* San = Player->GetSanityComponent())
        {
            San->GetMutableCoreSystem().SetVitals(Snap.Vitals);
        }
        if (USkillProgressionComponent* Skills = Player->GetSkillComponent())
        {
            Skills->GetMutableCoreSystem().ImportFromMaps(Snap.SkillLevels, Snap.SkillXP);
        }
        if (UBuildPlacementComponent* Build = Player->GetBuildComponent())
        {
            Build->RestoreStructuresFromRecords(Snap.PlacedStructures);
        }
    }

    UE_LOG(LogShatteredHalls, Log, TEXT("LoadSavedGame (%s): OK"), *SlotName);
    OnLoadCompleted.Broadcast(true, TEXT("Loaded Nightwood archive."));
    return true;
}
