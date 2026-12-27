#include "Core/MansionArchitectSubsystem.h"
#include "Core/DayNightSubsystem.h"
#include "ShatteredHalls.h"
#include "Misc/Paths.h"

void UMansionArchitectSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    const FString DataDir = FPaths::ProjectContentDir() / TEXT("Data");
    std::string Err;
    if (Catalog.LoadFromDirectory(TCHAR_TO_UTF8(*DataDir), Err))
    {
        UE_LOG(LogShatteredHalls, Log, TEXT("Loaded DataCatalog from %s (%d items, %d recipes, %d docs)"),
            *DataDir,
            static_cast<int32>(Catalog.GetItems().size()),
            static_cast<int32>(Catalog.GetRecipes().size()),
            static_cast<int32>(Catalog.GetDocuments().size()));
    }
    else
    {
        UE_LOG(LogShatteredHalls, Warning, TEXT("DataCatalog partial load fallback used: %s"), UTF8_TO_TCHAR(Err.c_str()));
    }

    DiscoveredRooms.AddUnique(TEXT("grand_hall"));
    StabilizedRooms.AddUnique(TEXT("shelter_bedroom"));

    if (UWorld* World = GetWorld())
    {
        if (UDayNightSubsystem* Clock = World->GetSubsystem<UDayNightSubsystem>())
        {
            Clock->OnNightSurvived.AddDynamic(this, &UMansionArchitectSubsystem::PerformNightShiftMutation);
        }
    }
}

void UMansionArchitectSubsystem::RegisterRoomEntered(const FString& RoomId)
{
    if (RoomId.IsEmpty()) return;
    CurrentRoomId = RoomId;
    if (!DiscoveredRooms.Contains(RoomId))
    {
        DiscoveredRooms.Add(RoomId);
        OnRoomDiscovered.Broadcast(GetCurrentRoomDisplayName());
    }
}

FString UMansionArchitectSubsystem::GetCurrentRoomDisplayName() const
{
    if (const ShatteredCore::BiomeDef* Def = Catalog.FindBiome(TCHAR_TO_UTF8(*CurrentRoomId)))
    {
        return UTF8_TO_TCHAR(Def->Name.c_str());
    }
    return CurrentRoomId;
}

void UMansionArchitectSubsystem::SetRoomStabilized(const FString& RoomId, bool bStabilized)
{
    if (bStabilized) StabilizedRooms.AddUnique(RoomId);
    else StabilizedRooms.Remove(RoomId);
}

void UMansionArchitectSubsystem::RegisterShiftablePainting(AActor* PaintingActor)
{
    if (PaintingActor) ShiftablePaintings.AddUnique(PaintingActor);
}

void UMansionArchitectSubsystem::TiltRandomPainting()
{
    if (ShiftablePaintings.Num() == 0) return;
    const int32 Idx = FMath::RandRange(0, ShiftablePaintings.Num() - 1);
    if (AActor* Painting = ShiftablePaintings[Idx].Get())
    {
        FRotator Rot = Painting->GetActorRotation();
        Rot.Roll = FMath::Clamp(Rot.Roll + (FMath::RandBool() ? 8.5f : -8.5f), -18.0f, 18.0f);
        Painting->SetActorRotation(Rot);
    }
}

void UMansionArchitectSubsystem::PerformNightShiftMutation(int32 NightsSurvived)
{
    ++MutationCounter;
    // Subtle living-house shifts that preserve player shelter bedrooms
    int32 TiltedCount = 0;
    for (const TWeakObjectPtr<AActor>& WeakP : ShiftablePaintings)
    {
        if (AActor* P = WeakP.Get())
        {
            if (P->ActorHasTag(TEXT("ShelterRoom"))) continue;
            FRotator R = P->GetActorRotation();
            R.Roll = ((MutationCounter + TiltedCount) % 2 == 0) ? 7.0f : -6.0f;
            P->SetActorRotation(R);
            ++TiltedCount;
        }
    }

    const FString Msg = FString::Printf(
        TEXT("Dawn %d: Nightwood shifts subtly. Outer portraits lean askew; your shelter holds firm."),
        NightsSurvived + 1);
    UE_LOG(LogShatteredHalls, Log, TEXT("%s"), *Msg);
    OnMansionShifted.Broadcast(Msg);
}

void UMansionArchitectSubsystem::MarkDocumentCollected(const FString& DocId)
{
    CollectedDocuments.AddUnique(DocId);
}
