#include "Player/BuildPlacementComponent.h"
#include "Player/ShatteredHallsCharacter.h"
#include "Player/InventoryComponent.h"
#include "Player/SkillProgressionComponent.h"
#include "Core/MansionArchitectSubsystem.h"
#include "World/PlacedStructureActor.h"
#include "World/BarricadeActor.h"
#include "World/ManorDoorActor.h"
#include "Audio/ShatteredAudioDirector.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"

UBuildPlacementComponent::UBuildPlacementComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    BuildPalette = {
        TEXT("timber_barricade"),
        TEXT("reinforced_barricade"),
        TEXT("shelter_bed"),
        TEXT("workbench"),
        TEXT("storage_chest"),
        TEXT("cooking_station"),
        TEXT("standing_lamp"),
        TEXT("protective_ward"),
        TEXT("snare_trap")
    };
}

void UBuildPlacementComponent::ToggleBuildMode()
{
    bBuildModeActive = !bBuildModeActive;
    if (!bBuildModeActive && PreviewActor)
    {
        PreviewActor->Destroy();
        PreviewActor = nullptr;
    }
    if (AShatteredHallsCharacter* Char = Cast<AShatteredHallsCharacter>(GetOwner()))
    {
        Char->PushNotification(bBuildModeActive ? TEXT("Build Mode ON — [Q/R] Rotate, [G] Grid Snap, [1-9]/[Scroll] Item, [Left Click]/[E] Place") : TEXT("Build Mode OFF"));
    }
}

void UBuildPlacementComponent::CycleSelectedBuildItem(int32 Direction)
{
    if (BuildPalette.Num() == 0) return;
    SelectedIndex = (SelectedIndex + Direction + BuildPalette.Num()) % BuildPalette.Num();
}

void UBuildPlacementComponent::RotatePreview(float DeltaYaw)
{
    PreviewYaw = FMath::Fmod(PreviewYaw + DeltaYaw, 360.0f);
}

void UBuildPlacementComponent::ToggleGridSnap()
{
    bGridSnap = !bGridSnap;
    if (AShatteredHallsCharacter* Char = Cast<AShatteredHallsCharacter>(GetOwner()))
    {
        Char->PushNotification(bGridSnap ? TEXT("Placement: Grid-Assisted (25 cm)") : TEXT("Placement: Free"));
    }
}

FString UBuildPlacementComponent::GetSelectedBuildItemId() const
{
    return BuildPalette.IsValidIndex(SelectedIndex) ? BuildPalette[SelectedIndex] : TEXT("timber_barricade");
}

void UBuildPlacementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    BuildSystem.TickTraps(DeltaTime);

    if (!bBuildModeActive) return;
    AShatteredHallsCharacter* Char = Cast<AShatteredHallsCharacter>(GetOwner());
    UWorld* World = GetWorld();
    if (!Char || !World) return;

    if (!PreviewActor)
    {
        AStaticMeshActor* Ghost = World->SpawnActor<AStaticMeshActor>(Char->GetActorLocation(), FRotator::ZeroRotator);
        if (Ghost)
        {
            Ghost->SetMobility(EComponentMobility::Movable);
            UStaticMeshComponent* M = Ghost->GetStaticMeshComponent();
            if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
            {
                M->SetStaticMesh(Cube);
            }
            M->SetCollisionProfileName(TEXT("NoCollision"));
            M->SetWorldScale3D(FVector(0.8f, 1.2f, 0.8f));
            PreviewActor = Ghost;
        }
    }

    if (PreviewActor)
    {
        FVector Target = Char->GetActorLocation() + Char->GetActorForwardVector() * 210.0f;
        Target.Z -= 60.0f;
        if (bGridSnap)
        {
            const ShatteredCore::Vec3 Snapped = ShatteredCore::ShelterBuildSystem::SnapToGrid({Target.X, Target.Y, Target.Z}, 25.0);
            Target = FVector(Snapped.X, Snapped.Y, Snapped.Z);
        }
        PreviewActor->SetActorLocationAndRotation(Target, FRotator(0.0f, PreviewYaw, 0.0f));
    }
}

bool UBuildPlacementComponent::ConfirmPlacement()
{
    if (!bBuildModeActive) return false;
    AShatteredHallsCharacter* Char = Cast<AShatteredHallsCharacter>(GetOwner());
    UWorld* World = GetWorld();
    if (!Char || !World || !Char->GetInventoryComponent() || !Char->GetSkillComponent()) return false;

    const FString ItemId = GetSelectedBuildItemId();
    if (!Char->GetInventoryComponent()->RemoveItem(ItemId, 1))
    {
        Char->PushNotification(FString::Printf(TEXT("Need 1 %s in inventory to place."), *ItemId));
        return false;
    }

    const ShatteredCore::StructureType Type = ShatteredCore::StringToStructureType(TCHAR_TO_UTF8(*ItemId));
    FString RoomId = TEXT("shelter_bedroom");
    if (UMansionArchitectSubsystem* Arch = World->GetSubsystem<UMansionArchitectSubsystem>())
    {
        RoomId = Arch->GetCurrentRoomId();
    }

    FVector PlacePos = PreviewActor ? PreviewActor->GetActorLocation() : (Char->GetActorLocation() + Char->GetActorForwardVector() * 200.0f);
    float FinalYaw = PreviewYaw;
    FString DoorId;

    // Auto-snap barricades to closest nearby ManorDoorActor
    if (Type == ShatteredCore::StructureType::TimberBarricade || Type == ShatteredCore::StructureType::ReinforcedBarricade)
    {
        float BestDist = 260.0f;
        for (TActorIterator<AManorDoorActor> It(World); It; ++It)
        {
            const float D = FVector::Dist(Char->GetActorLocation(), It->GetActorLocation());
            if (D < BestDist)
            {
                BestDist = D;
                DoorId = It->DoorId;
                PlacePos = It->GetActorLocation();
                FinalYaw = It->GetActorRotation().Yaw;
            }
        }
    }

    const ShatteredCore::PlacedStructureRecord& Rec = BuildSystem.PlaceStructure(
        "",
        Type,
        TCHAR_TO_UTF8(*RoomId),
        TCHAR_TO_UTF8(*DoorId),
        {PlacePos.X, PlacePos.Y, PlacePos.Z},
        FinalYaw,
        bGridSnap && DoorId.IsEmpty(),
        Char->GetSkillComponent()->GetCoreSystem());

    SpawnStructureActor(Rec);
    Char->GetSkillComponent()->GrantXP(ShatteredCore::SkillType::Carpentry, 20);
    Char->PushNotification(FString::Printf(TEXT("Placed %s."), *ItemId));

    for (TActorIterator<AShatteredAudioDirector> It(World); It; ++It)
    {
        It->PlayOneShot(EShatteredSfx::CraftBuild, PlacePos);
        break;
    }
    return true;
}

void UBuildPlacementComponent::SpawnStructureActor(const ShatteredCore::PlacedStructureRecord& Rec)
{
    UWorld* World = GetWorld();
    if (!World) return;
    const FVector Pos(Rec.Position.X, Rec.Position.Y, Rec.Position.Z);
    const FRotator Rot(0.0f, Rec.YawDegrees, 0.0f);

    if (Rec.Type == ShatteredCore::StructureType::TimberBarricade || Rec.Type == ShatteredCore::StructureType::ReinforcedBarricade)
    {
        ABarricadeActor* Bar = World->SpawnActor<ABarricadeActor>(Pos, Rot);
        if (Bar)
        {
            Bar->InitializeBarricade(
                UTF8_TO_TCHAR(Rec.StructureId.c_str()),
                UTF8_TO_TCHAR(Rec.DoorId.c_str()),
                Rec.bReinforced,
                static_cast<float>(Rec.MaxHP),
                static_cast<float>(Rec.CurrentHP));

            if (!Rec.DoorId.empty())
            {
                const FString TargetDoor = UTF8_TO_TCHAR(Rec.DoorId.c_str());
                for (TActorIterator<AManorDoorActor> It(World); It; ++It)
                {
                    if (It->DoorId == TargetDoor)
                    {
                        It->ActiveBarricade = Bar;
                        It->bIsOpen = false;
                        break;
                    }
                }
            }
        }
    }
    else
    {
        APlacedStructureActor* Actor = World->SpawnActor<APlacedStructureActor>(Pos, Rot);
        if (Actor)
        {
            Actor->InitializeStructure(
                UTF8_TO_TCHAR(Rec.StructureId.c_str()),
                UTF8_TO_TCHAR(Rec.RoomId.c_str()),
                Rec.Type);
        }
    }
}

void UBuildPlacementComponent::RestoreStructuresFromRecords(const std::vector<ShatteredCore::PlacedStructureRecord>& Records)
{
    UWorld* World = GetWorld();
    if (World)
    {
        for (TActorIterator<APlacedStructureActor> It(World); It; ++It) It->Destroy();
        for (TActorIterator<ABarricadeActor> It(World); It; ++It) It->Destroy();
    }
    BuildSystem.SetStructures(Records);
    for (const auto& R : Records)
    {
        SpawnStructureActor(R);
    }
}
