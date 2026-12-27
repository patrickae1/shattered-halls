#include "World/ManorBuilderActor.h"
#include "World/DismantleablePropActor.h"
#include "World/ManorDoorActor.h"
#include "World/LoreDocumentActor.h"
#include "World/ShelterZoneVolume.h"
#include "World/RoomTriggerVolume.h"
#include "Core/MansionArchitectSubsystem.h"
#include "ShatteredHalls.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/PointLight.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "EngineUtils.h"

AManorBuilderActor::AManorBuilderActor()
{
    PrimaryActorTick.bCanEverTick = false;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (CubeFinder.Succeeded()) CubeMesh = CubeFinder.Object;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if (CylFinder.Succeeded()) CylinderMesh = CylFinder.Object;
}

void AManorBuilderActor::BeginPlay()
{
    Super::BeginPlay();
    BuildVerticalSliceManor();
}

void AManorBuilderActor::InitMaterials()
{
    auto TryLoad = [&](const FName& Key, const TCHAR* AssetPath, const FLinearColor& FallbackColor)
    {
        if (UMaterialInterface* Imported = LoadObject<UMaterialInterface>(nullptr, AssetPath))
        {
            Materials.Add(Key, Imported);
            return;
        }
        UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        if (BaseMat)
        {
            UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(BaseMat, this);
            Mid->SetVectorParameterValue(TEXT("Color"), FallbackColor);
            Materials.Add(Key, Mid);
        }
    };

    TryLoad(TEXT("Oak"),      TEXT("/Game/Materials/M_Victorian_OakPlanks.M_Victorian_OakPlanks"),           FLinearColor(0.20f, 0.12f, 0.08f));
    TryLoad(TEXT("Damask"),   TEXT("/Game/Materials/M_Victorian_DamaskWallpaper.M_Victorian_DamaskWallpaper"), FLinearColor(0.22f, 0.13f, 0.15f));
    TryLoad(TEXT("Wainscot"), TEXT("/Game/Materials/M_Victorian_WainscotWood.M_Victorian_WainscotWood"),     FLinearColor(0.15f, 0.09f, 0.06f));
    TryLoad(TEXT("Stone"),    TEXT("/Game/Materials/M_Victorian_BasementStone.M_Victorian_BasementStone"),   FLinearColor(0.24f, 0.27f, 0.30f));
    TryLoad(TEXT("Rug"),      TEXT("/Game/Materials/M_Victorian_PersianRug.M_Victorian_PersianRug"),         FLinearColor(0.38f, 0.09f, 0.10f));
    TryLoad(TEXT("Plaster"),  TEXT("/Game/Materials/M_Victorian_PlasterCeiling.M_Victorian_PlasterCeiling"), FLinearColor(0.32f, 0.30f, 0.27f));
    TryLoad(TEXT("Brass"),    TEXT("/Game/Materials/M_Victorian_BrassMetal.M_Victorian_BrassMetal"),         FLinearColor(0.62f, 0.48f, 0.22f));
    TryLoad(TEXT("Iron"),     TEXT("/Game/Materials/M_Victorian_Iron.M_Victorian_Iron"),                     FLinearColor(0.14f, 0.14f, 0.16f));
    TryLoad(TEXT("Cloth"),    TEXT("/Game/Materials/M_Victorian_Cloth.M_Victorian_Cloth"),                   FLinearColor(0.45f, 0.40f, 0.35f));
    TryLoad(TEXT("Paper"),    TEXT("/Game/Materials/M_Victorian_Paper.M_Victorian_Paper"),                   FLinearColor(0.84f, 0.78f, 0.62f));
    TryLoad(TEXT("Portrait"), TEXT("/Game/Materials/M_Victorian_Portrait.M_Victorian_Portrait"),             FLinearColor(0.16f, 0.20f, 0.22f));
    TryLoad(TEXT("Crystal"),  TEXT("/Game/Materials/M_Victorian_Crystal.M_Victorian_Crystal"),               FLinearColor(0.28f, 0.72f, 0.90f));
}

UMaterialInterface* AManorBuilderActor::GetMat(const FName& Key, const FLinearColor& FallbackColor)
{
    if (TObjectPtr<UMaterialInterface>* Found = Materials.Find(Key))
    {
        return Found->Get();
    }
    return nullptr;
}

AActor* AManorBuilderActor::SpawnBox(const FVector& Center, const FVector& SizeCm, const FName& MatKey, const FRotator& Rot, bool bCollide)
{
    UWorld* World = GetWorld();
    if (!World || !CubeMesh) return nullptr;

    AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>(Center, Rot);
    if (!Actor) return nullptr;
    Actor->SetMobility(EComponentMobility::Static);
    UStaticMeshComponent* Mesh = Actor->GetStaticMeshComponent();
    Mesh->SetStaticMesh(CubeMesh);
    Mesh->SetWorldScale3D(SizeCm / 100.0f);
    Mesh->SetCollisionProfileName(bCollide ? TEXT("BlockAll") : TEXT("NoCollision"));
    if (UMaterialInterface* Mat = GetMat(MatKey, FLinearColor::Gray))
    {
        Mesh->SetMaterial(0, Mat);
    }
    return Actor;
}

void AManorBuilderActor::SpawnRoomShell(const FVector& Origin, const FVector& Size, const FName& FloorMat, const FName& WallMat, const FName& CeilMat, bool bWainscot)
{
    // Origin is center-bottom of room
    const float H = Size.Z;
    // Floor & Ceiling
    SpawnBox(Origin + FVector(0, 0, -10), FVector(Size.X, Size.Y, 20), FloorMat);
    SpawnBox(Origin + FVector(0, 0, H + 10), FVector(Size.X, Size.Y, 20), CeilMat);

    // Subtle crown molding rafters across ceiling for Victorian character
    for (int32 I = -1; I <= 1; ++I)
    {
        SpawnBox(Origin + FVector(I * (Size.X * 0.28f), 0, H - 10), FVector(22, Size.Y - 20, 20), TEXT("Wainscot"), FRotator::ZeroRotator, false);
    }

    if (bWainscot)
    {
        // Decorative skirting / wainscoting strips around perimeter
        const float WX = Size.X * 0.5f - 6.0f;
        const float WY = Size.Y * 0.5f - 6.0f;
        SpawnBox(Origin + FVector(0, -WY, 56), FVector(Size.X, 10, 112), TEXT("Wainscot"), FRotator::ZeroRotator, false);
        SpawnBox(Origin + FVector(0,  WY, 56), FVector(Size.X, 10, 112), TEXT("Wainscot"), FRotator::ZeroRotator, false);
        SpawnBox(Origin + FVector(-WX, 0, 56), FVector(10, Size.Y, 112), TEXT("Wainscot"), FRotator::ZeroRotator, false);
        SpawnBox(Origin + FVector( WX, 0, 56), FVector(10, Size.Y, 112), TEXT("Wainscot"), FRotator::ZeroRotator, false);
    }
}

void AManorBuilderActor::SpawnStaircase(const FVector& StartPos, const FVector& EndPos, int32 Steps, float Width, const FName& MatKey)
{
    const FVector Delta = EndPos - StartPos;
    const FVector Horz(Delta.X, Delta.Y, 0.0f);
    const float Yaw = Horz.Rotation().Yaw;
    const float StepLen = Horz.Size() / FMath::Max(1, Steps);
    const float StepH = Delta.Z / FMath::Max(1, Steps);

    for (int32 I = 0; I < Steps; ++I)
    {
        const float T = (I + 0.5f) / FMath::Max(1, Steps);
        FVector Pos = StartPos + Delta * T;
        Pos.Z = StartPos.Z + StepH * (I + 0.5f);
        SpawnBox(Pos, FVector(StepLen + 14.0f, Width, FMath::Abs(StepH) + 8.0f), MatKey, FRotator(0, Yaw, 0), true);
    }
}

void AManorBuilderActor::SpawnCandleLight(const FVector& Pos, const FLinearColor& Color, float Intensity, float Radius, bool bShelterSafe)
{
    UWorld* World = GetWorld();
    if (!World) return;
    APointLight* L = World->SpawnActor<APointLight>(Pos, FRotator::ZeroRotator);
    if (!L) return;
    L->SetMobility(EComponentMobility::Movable);
    L->Tags.AddUnique(TEXT("FlickerLight"));
    if (bShelterSafe) L->Tags.AddUnique(TEXT("ShelterLight"));
    if (UPointLightComponent* Comp = L->PointLightComponent)
    {
        Comp->SetLightColor(Color);
        Comp->SetIntensity(Intensity);
        Comp->SetAttenuationRadius(Radius);
        Comp->SetCastShadows(false); // Budget friendly for Steam Deck & 60 FPS
    }
}

void AManorBuilderActor::SpawnDoorway(const FString& DoorId, const FString& DoorName, const FVector& Pos, float Yaw)
{
    UWorld* World = GetWorld();
    if (!World) return;
    // Frame lintel & jambs
    SpawnBox(Pos + FVector(0, 0, 248), FVector(28, 160, 20), TEXT("Wainscot"), FRotator(0, Yaw, 0));
    AManorDoorActor* Door = World->SpawnActor<AManorDoorActor>(Pos, FRotator(0, Yaw, 0));
    if (Door)
    {
        Door->InitializeDoor(DoorId, DoorName, GetMat(TEXT("Oak"), FLinearColor::Black), GetMat(TEXT("Brass"), FLinearColor::Yellow));
    }
}

void AManorBuilderActor::SpawnProp(const FString& PropId, const FString& Name, ShatteredCore::PropArchetype Archetype, const FVector& Pos, float Yaw, const FName& WoodMat, const FName& AccentMat, bool bRegisterPainting, bool bShelterTag)
{
    UWorld* World = GetWorld();
    if (!World) return;
    ADismantleablePropActor* Prop = World->SpawnActor<ADismantleablePropActor>(Pos, FRotator(0, Yaw, 0));
    if (!Prop) return;
    if (bShelterTag) Prop->Tags.AddUnique(TEXT("ShelterRoom"));
    Prop->InitializeProp(PropId, Name, Archetype, GetMat(WoodMat, FLinearColor::Gray), GetMat(AccentMat, FLinearColor::Gray));
    if (bRegisterPainting)
    {
        if (UMansionArchitectSubsystem* Arch = World->GetSubsystem<UMansionArchitectSubsystem>())
        {
            Arch->RegisterShiftablePainting(Prop);
        }
    }
}

void AManorBuilderActor::SpawnContainer(const FString& Id, const FString& Name, const FVector& Pos, float Yaw, const TArray<FContainerLootEntry>& Loot)
{
    UWorld* World = GetWorld();
    if (!World) return;
    ASearchableContainerActor* Box = World->SpawnActor<ASearchableContainerActor>(Pos, FRotator(0, Yaw, 0));
    if (Box)
    {
        Box->InitializeContainer(Id, Name, Loot, GetMat(TEXT("Wainscot"), FLinearColor::Gray), GetMat(TEXT("Brass"), FLinearColor::Yellow));
    }
}

void AManorBuilderActor::SpawnDoc(const FString& DocId, const FString& Title, const FVector& Pos, float Yaw)
{
    UWorld* World = GetWorld();
    if (!World) return;
    ALoreDocumentActor* Doc = World->SpawnActor<ALoreDocumentActor>(Pos, FRotator(0, Yaw, 0));
    if (Doc)
    {
        Doc->InitializeDocument(DocId, Title, GetMat(TEXT("Paper"), FLinearColor::White));
    }
}

void AManorBuilderActor::EnsureAtmosphereActors()
{
    UWorld* World = GetWorld();
    if (!World) return;

    bool bHasDir = false, bHasSky = false, bHasFog = false, bHasPP = false;
    for (TActorIterator<ADirectionalLight> It(World); It; ++It) { bHasDir = true; break; }
    for (TActorIterator<ASkyLight> It(World); It; ++It) { bHasSky = true; break; }
    for (TActorIterator<AExponentialHeightFog> It(World); It; ++It) { bHasFog = true; break; }
    for (TActorIterator<APostProcessVolume> It(World); It; ++It) { bHasPP = true; break; }

    if (!bHasDir)
    {
        ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector(0, 0, 1200), FRotator(-42, 35, 0));
        if (Sun && Sun->GetLightComponent())
        {
            Sun->SetMobility(EComponentMobility::Movable);
            Sun->GetLightComponent()->SetIntensity(2.6f);
        }
    }
    if (!bHasSky)
    {
        ASkyLight* Sky = World->SpawnActor<ASkyLight>(FVector(0, 0, 900), FRotator::ZeroRotator);
        if (Sky && Sky->GetLightComponent())
        {
            Sky->SetMobility(EComponentMobility::Movable);
            Sky->GetLightComponent()->SetIntensity(0.75f);
        }
    }
    if (!bHasFog)
    {
        AExponentialHeightFog* Fog = World->SpawnActor<AExponentialHeightFog>(FVector(0, 0, 100), FRotator::ZeroRotator);
        if (Fog && Fog->GetComponent())
        {
            Fog->GetComponent()->SetFogDensity(0.015f);
            Fog->GetComponent()->SetVolumetricFog(true);
        }
    }
    if (!bHasPP)
    {
        APostProcessVolume* PP = World->SpawnActor<APostProcessVolume>(FVector::ZeroVector, FRotator::ZeroRotator);
        if (PP)
        {
            PP->bUnbound = true;
            PP->Settings.bOverride_VignetteIntensity = true;
            PP->Settings.VignetteIntensity = 0.35f;
        }
    }
}

void AManorBuilderActor::EnsureRoomVolumes()
{
    UWorld* World = GetWorld();
    if (!World) return;

    auto MakeVol = [&](const FString& Id, const FVector& Center, const FVector& Extent)
    {
        ARoomTriggerVolume* V = World->SpawnActor<ARoomTriggerVolume>(Center, FRotator::ZeroRotator);
        if (V) V->Configure(Id, Extent);
    };

    MakeVol(TEXT("grand_hall"),        FVector(0, 400, 180),     FVector(520, 420, 220));
    MakeVol(TEXT("victorian_library"), FVector(980, 400, 180),   FVector(420, 420, 220));
    MakeVol(TEXT("kitchen"),           FVector(-980, 400, 180),  FVector(420, 420, 220));
    MakeVol(TEXT("upper_hallway"),     FVector(0, 1340, 560),    FVector(920, 240, 200));
    MakeVol(TEXT("shelter_bedroom"),   FVector(660, 1780, 560),  FVector(400, 320, 200));
    MakeVol(TEXT("basement"),          FVector(-620, 820, -180), FVector(560, 460, 200));

    AShelterZoneVolume* Shelter = World->SpawnActor<AShelterZoneVolume>(FVector(660, 1780, 560), FRotator::ZeroRotator);
    if (Shelter)
    {
        Shelter->ConfigureZone(TEXT("shelter_bedroom"), FVector(380, 300, 190));
    }
}

void AManorBuilderActor::BuildVerticalSliceManor()
{
    if (bBuilt || !GetWorld()) return;
    bBuilt = true;

    InitMaterials();
    EnsureAtmosphereActors();

    // =========================================================================
    // 1. GRAND ENTRANCE HALL (Center: 0, 400, 0 | Size: 1100 x 900 x 760 double-height)
    // =========================================================================
    SpawnRoomShell(FVector(0, 400, 0), FVector(1100, 900, 760), TEXT("Oak"), TEXT("Damask"), TEXT("Plaster"), true);
    // Exterior front wall (south, with tall arched moonlit window frame)
    SpawnBox(FVector(0, -50, 380), FVector(1120, 24, 780), TEXT("Damask"));
    SpawnBox(FVector(0, -32, 160), FVector(220, 24, 320), TEXT("Wainscot")); // Front entry door
    // North rear wall under landing
    SpawnBox(FVector(0, 850, 185), FVector(1120, 24, 370), TEXT("Damask"));
    // Side walls with doorways into Library (+X) and Kitchen (-X)
    SpawnBox(FVector(550, 100, 380), FVector(24, 320, 780), TEXT("Damask"));
    SpawnBox(FVector(550, 680, 380), FVector(24, 360, 780), TEXT("Damask"));
    SpawnBox(FVector(550, 390, 540), FVector(24, 240, 440), TEXT("Damask"));
    SpawnBox(FVector(-550, 100, 380), FVector(24, 320, 780), TEXT("Damask"));
    SpawnBox(FVector(-550, 680, 380), FVector(24, 360, 780), TEXT("Damask"));
    SpawnBox(FVector(-550, 390, 540), FVector(24, 240, 440), TEXT("Damask"));

    // Ornate crimson Persian runner carpet & chandelier
    SpawnBox(FVector(0, 360, 2), FVector(260, 660, 4), TEXT("Rug"), FRotator::ZeroRotator, false);
    SpawnBox(FVector(0, 400, 620), FVector(120, 120, 24), TEXT("Brass"), FRotator::ZeroRotator, false);
    SpawnBox(FVector(0, 400, 690), FVector(12, 12, 140), TEXT("Brass"), FRotator::ZeroRotator, false);
    SpawnCandleLight(FVector(0, 400, 560), FLinearColor(1.0f, 0.78f, 0.48f), 3200.0f, 1250.0f);

    // Grand Sweeping Staircase up to Connecting Hallway (Z=0 -> Z=380)
    SpawnStaircase(FVector(0, 620, 0), FVector(0, 1140, 380), 16, 260.0f, TEXT("Oak"));
    // Stair banister rails
    SpawnBox(FVector(-136, 880, 265), FVector(14, 580, 14), TEXT("Wainscot"), FRotator(36.0f, 90.0f, 0.0f), true);
    SpawnBox(FVector( 136, 880, 265), FVector(14, 580, 14), TEXT("Wainscot"), FRotator(36.0f, 90.0f, 0.0f), true);

    SpawnDoorway(TEXT("door_library"), TEXT("Library Door"), FVector(550, 390, 0), 0.0f);
    SpawnDoorway(TEXT("door_kitchen"), TEXT("Kitchen Door"), FVector(-550, 390, 0), 0.0f);

    SpawnProp(TEXT("hall_clock"), TEXT("Grandfather Clock"), ShatteredCore::PropArchetype::Clock, FVector(390, 740, 0), 180.0f, TEXT("Wainscot"), TEXT("Brass"));
    SpawnProp(TEXT("hall_chair_l"), TEXT("Foyer Armchair"), ShatteredCore::PropArchetype::Chair, FVector(-340, 180, 0), 40.0f, TEXT("Oak"), TEXT("Rug"));
    SpawnProp(TEXT("hall_table"), TEXT("Entry Console Table"), ShatteredCore::PropArchetype::Table, FVector(360, 140, 0), -90.0f, TEXT("Wainscot"), TEXT("Brass"));
    SpawnProp(TEXT("hall_painting_1"), TEXT("Family Portrait"), ShatteredCore::PropArchetype::Painting, FVector(-320, -34, 240), 90.0f, TEXT("Brass"), TEXT("Portrait"), true);
    SpawnProp(TEXT("hall_painting_2"), TEXT("Manor Landscape"), ShatteredCore::PropArchetype::Painting, FVector(320, -34, 240), 90.0f, TEXT("Brass"), TEXT("Portrait"), true);
    SpawnProp(TEXT("hall_curtain"), TEXT("Velvet Drapery"), ShatteredCore::PropArchetype::Curtain, FVector(-526, 210, 0), 0.0f, TEXT("Rug"), TEXT("Brass"));
    SpawnDoc(TEXT("doc_architect_notes"), TEXT("Alex's Field Notes"), FVector(360, 140, 86), 15.0f);

    // =========================================================================
    // 2. VICTORIAN LIBRARY (Center: 1000, 400, 0 | Size: 900 x 900 x 380)
    // =========================================================================
    SpawnRoomShell(FVector(1000, 400, 0), FVector(900, 900, 380), TEXT("Oak"), TEXT("Damask"), TEXT("Plaster"), true);
    SpawnBox(FVector(1450, 400, 190), FVector(24, 920, 390), TEXT("Damask"));
    SpawnBox(FVector(1000, -50, 190), FVector(920, 24, 390), TEXT("Damask"));
    SpawnBox(FVector(1000, 850, 190), FVector(920, 24, 390), TEXT("Damask"));
    SpawnBox(FVector(1000, 400, 2), FVector(460, 460, 4), TEXT("Rug"), FRotator::ZeroRotator, false);
    SpawnCandleLight(FVector(1000, 400, 290), FLinearColor(1.0f, 0.72f, 0.42f), 1900.0f, 920.0f);

    SpawnProp(TEXT("lib_shelf_1"), TEXT("Tall Oak Bookshelf"), ShatteredCore::PropArchetype::Bookshelf, FVector(1390, 180, 0), 180.0f, TEXT("Wainscot"), TEXT("Cloth"));
    SpawnProp(TEXT("lib_shelf_2"), TEXT("Tall Oak Bookshelf"), ShatteredCore::PropArchetype::Bookshelf, FVector(1390, 620, 0), 180.0f, TEXT("Wainscot"), TEXT("Rug"));
    SpawnProp(TEXT("lib_shelf_3"), TEXT("Archive Bookshelf"), ShatteredCore::PropArchetype::Bookshelf, FVector(980, 790, 0), -90.0f, TEXT("Wainscot"), TEXT("Brass"));
    SpawnProp(TEXT("lib_table"), TEXT("Reading Desk"), ShatteredCore::PropArchetype::Table, FVector(1020, 380, 0), 0.0f, TEXT("Oak"), TEXT("Cloth"));
    SpawnProp(TEXT("lib_lamp"), TEXT("Banker Floor Lamp"), ShatteredCore::PropArchetype::Lamp, FVector(840, 220, 0), 0.0f, TEXT("Brass"), TEXT("Paper"));
    SpawnProp(TEXT("lib_artifact"), TEXT("Cracked Astrolabe"), ShatteredCore::PropArchetype::SupernaturalArtifact, FVector(1180, 640, 0), 25.0f, TEXT("Brass"), TEXT("Crystal"));
    SpawnProp(TEXT("lib_painting"), TEXT("Portrait of the Founder"), ShatteredCore::PropArchetype::Painting, FVector(990, -34, 210), 90.0f, TEXT("Brass"), TEXT("Portrait"), true);
    SpawnContainer(TEXT("lib_desk_drawer"), TEXT("Mahogany Roll-Desk"), FVector(1040, 100, 0), 90.0f,
        {{TEXT("chemicals"), 2}, {TEXT("wax"), 3}, {TEXT("leather"), 2}, {TEXT("arcane_crystal"), 1}});
    SpawnDoc(TEXT("doc_eleanor_diary"), TEXT("Eleanor's Torn Diary"), FVector(1020, 380, 86), -20.0f);

    // =========================================================================
    // 3. VICTORIAN KITCHEN (Center: -1000, 400, 0 | Size: 900 x 900 x 380)
    // =========================================================================
    SpawnRoomShell(FVector(-1000, 400, 0), FVector(900, 900, 380), TEXT("Stone"), TEXT("Plaster"), TEXT("Plaster"), false);
    SpawnBox(FVector(-1450, 400, 190), FVector(24, 920, 390), TEXT("Plaster"));
    SpawnBox(FVector(-1000, -50, 190), FVector(920, 24, 390), TEXT("Plaster"));
    SpawnBox(FVector(-1200, 850, 190), FVector(520, 24, 390), TEXT("Plaster"));
    SpawnCandleLight(FVector(-1000, 380, 290), FLinearColor(0.86f, 0.90f, 0.80f), 1650.0f, 880.0f);

    SpawnProp(TEXT("kit_table"), TEXT("Butcher Block Table"), ShatteredCore::PropArchetype::Table, FVector(-1000, 380, 0), 0.0f, TEXT("Oak"), TEXT("Iron"));
    SpawnProp(TEXT("kit_chair_1"), TEXT("Servant Stool"), ShatteredCore::PropArchetype::Chair, FVector(-860, 280, 0), -135.0f, TEXT("Oak"), TEXT("Cloth"));
    SpawnProp(TEXT("kit_cabinet"), TEXT("Larder Cabinet"), ShatteredCore::PropArchetype::Cabinet, FVector(-1390, 240, 0), 0.0f, TEXT("Wainscot"), TEXT("Iron"));
    SpawnProp(TEXT("kit_stove"), TEXT("Rusted Range"), ShatteredCore::PropArchetype::BrokenMachinery, FVector(-1380, 560, 0), 0.0f, TEXT("Iron"), TEXT("Brass"));
    SpawnContainer(TEXT("kit_pantry"), TEXT("Pantry Shelf"), FVector(-1060, 40, 0), 90.0f,
        {{TEXT("food"), 4}, {TEXT("glass"), 2}, {TEXT("wax"), 2}, {TEXT("chemicals"), 2}});

    // Basement Stairwell descending from Kitchen north opening (-820, 820, 0 -> -620, 1180, -340)
    SpawnDoorway(TEXT("door_basement"), TEXT("Cellar Door"), FVector(-820, 850, 0), 90.0f);
    SpawnStaircase(FVector(-820, 860, 0), FVector(-820, 1280, -340), 14, 180.0f, TEXT("Stone"));

    // =========================================================================
    // 4. FROZEN STONE BASEMENT (Center: -620, 1100, -340 | Size: 1120 x 920 x 340)
    // =========================================================================
    SpawnRoomShell(FVector(-620, 1100, -340), FVector(1120, 920, 340), TEXT("Stone"), TEXT("Stone"), TEXT("Stone"), false);
    SpawnBox(FVector(-1180, 1100, -170), FVector(24, 940, 350), TEXT("Stone"));
    SpawnBox(FVector(-60, 1100, -170), FVector(24, 940, 350), TEXT("Stone"));
    SpawnBox(FVector(-620, 1560, -170), FVector(1140, 24, 350), TEXT("Stone"));
    SpawnBox(FVector(-620, 640, -170), FVector(1140, 24, 350), TEXT("Stone"));
    // Cold cellar ambient light
    SpawnCandleLight(FVector(-560, 1100, -110), FLinearColor(0.45f, 0.65f, 0.88f), 1400.0f, 820.0f);

    SpawnProp(TEXT("bsmt_generator"), TEXT("Broken Dynamo"), ShatteredCore::PropArchetype::BrokenMachinery, FVector(-260, 1340, -340), 180.0f, TEXT("Iron"), TEXT("Brass"));
    SpawnProp(TEXT("bsmt_artifact"), TEXT("Rift Reliquary"), ShatteredCore::PropArchetype::SupernaturalArtifact, FVector(-960, 1320, -340), 45.0f, TEXT("Stone"), TEXT("Crystal"));
    SpawnProp(TEXT("bsmt_cabinet"), TEXT("Cellar Rack"), ShatteredCore::PropArchetype::Cabinet, FVector(-1100, 980, -340), 0.0f, TEXT("Oak"), TEXT("Iron"));
    SpawnContainer(TEXT("bsmt_footlocker"), TEXT("Vane's Iron Footlocker"), FVector(-440, 1460, -340), -90.0f,
        {{TEXT("electrical"), 4}, {TEXT("ectoplasm"), 3}, {TEXT("arcane_crystal"), 2}, {TEXT("metal"), 4}, {TEXT("food"), 1}});
    SpawnDoc(TEXT("doc_vane_transcript"), TEXT("Audio Transcript #04"), FVector(-440, 1260, -250), 25.0f);
    SpawnBox(FVector(-440, 1260, -300), FVector(90, 90, 80), TEXT("Oak")); // Crate holding transcript

    // =========================================================================
    // 5. CONNECTING HALLWAY (Upper Floor Z=380 | Center: 0, 1340, 380 | Size: 1850 x 440 x 360)
    // =========================================================================
    SpawnRoomShell(FVector(0, 1340, 380), FVector(1850, 440, 360), TEXT("Oak"), TEXT("Damask"), TEXT("Plaster"), true);
    SpawnBox(FVector(-925, 1340, 560), FVector(24, 460, 370), TEXT("Damask"));
    SpawnBox(FVector( 925, 1340, 560), FVector(24, 460, 370), TEXT("Damask"));
    SpawnBox(FVector(-260, 1560, 560), FVector(1350, 24, 370), TEXT("Damask"));
    SpawnBox(FVector(0, 1340, 382), FVector(1680, 170, 4), TEXT("Rug"), FRotator::ZeroRotator, false);
    SpawnCandleLight(FVector(-480, 1340, 660), FLinearColor(0.88f, 0.72f, 0.48f), 1100.0f, 680.0f);
    SpawnCandleLight(FVector( 480, 1340, 660), FLinearColor(1.0f, 0.78f, 0.50f), 1300.0f, 680.0f);

    SpawnProp(TEXT("up_painting_1"), TEXT("Masked Lady"), ShatteredCore::PropArchetype::Painting, FVector(-560, 1544, 590), -90.0f, TEXT("Brass"), TEXT("Portrait"), true);
    SpawnProp(TEXT("up_painting_2"), TEXT("Hollow Atrium"), ShatteredCore::PropArchetype::Painting, FVector(-120, 1544, 590), -90.0f, TEXT("Brass"), TEXT("Portrait"), true);
    SpawnProp(TEXT("up_table"), TEXT("Landing Table"), ShatteredCore::PropArchetype::Table, FVector(-760, 1340, 380), 90.0f, TEXT("Wainscot"), TEXT("Brass"));
    SpawnProp(TEXT("up_lamp"), TEXT("Corridor Lamp"), ShatteredCore::PropArchetype::Lamp, FVector(-760, 1210, 380), 0.0f, TEXT("Brass"), TEXT("Paper"));

    // =========================================================================
    // 6. UPSTAIRS SHELTER BEDROOM (Center: 660, 1800, 380 | Size: 780 x 560 x 360)
    // =========================================================================
    SpawnDoorway(TEXT("door_shelter"), TEXT("Shelter Bedroom Door"), FVector(660, 1560, 380), 90.0f);
    SpawnRoomShell(FVector(660, 1800, 380), FVector(780, 560, 360), TEXT("Oak"), TEXT("Damask"), TEXT("Plaster"), true);
    SpawnBox(FVector(270, 1800, 560), FVector(24, 580, 370), TEXT("Damask"));
    SpawnBox(FVector(1050, 1800, 560), FVector(24, 580, 370), TEXT("Damask"));
    SpawnBox(FVector(660, 2080, 560), FVector(800, 24, 370), TEXT("Damask"));
    SpawnBox(FVector(660, 1800, 382), FVector(420, 320, 4), TEXT("Rug"), FRotator::ZeroRotator, false);
    // Warm comforting hearth/lamp light contrasting with the dark manor outside
    SpawnCandleLight(FVector(660, 1800, 640), FLinearColor(1.0f, 0.78f, 0.45f), 2200.0f, 880.0f, true);

    SpawnProp(TEXT("bed_old_bed"), TEXT("Dusty Guest Bed"), ShatteredCore::PropArchetype::Bed, FVector(880, 1860, 380), 90.0f, TEXT("Oak"), TEXT("Cloth"), false, true);
    SpawnProp(TEXT("bed_chair"), TEXT("Writing Chair"), ShatteredCore::PropArchetype::Chair, FVector(430, 1920, 380), -35.0f, TEXT("Oak"), TEXT("Cloth"), false, true);
    SpawnContainer(TEXT("bed_wardrobe"), TEXT("Caretaker's Trunk"), FVector(400, 1690, 380), 0.0f,
        {{TEXT("wood"), 8}, {TEXT("metal"), 4}, {TEXT("cloth"), 4}, {TEXT("wax"), 3}, {TEXT("oil_flask"), 1}, {TEXT("bandage"), 1}});
    SpawnDoc(TEXT("doc_caretaker_ledger"), TEXT("Caretaker's Ledger"), FVector(880, 1680, 466), -15.0f);
    SpawnBox(FVector(880, 1680, 420), FVector(70, 70, 80), TEXT("Wainscot")); // Nightstand

    EnsureRoomVolumes();
    UE_LOG(LogShatteredHalls, Log, TEXT("ManorBuilderActor constructed Nightwood Manor 6-room vertical slice."));
}
