#include "CoreLogic/CoreTypes.h"
#include "CoreLogic/DataCatalog.h"
#include "CoreLogic/InventoryCraftingSystem.h"
#include "CoreLogic/SkillSystem.h"
#include "CoreLogic/DayNightClock.h"
#include "CoreLogic/SanitySystem.h"
#include "CoreLogic/ShelterBuildSystem.h"
#include "CoreLogic/EnemyBrainCore.h"
#include "CoreLogic/SaveSerializer.h"

#include <cassert>
#include <cmath>
#include <iostream>
#include <string>

using namespace ShatteredCore;

static void TestDataCatalog()
{
    DataCatalog Cat;
    std::string Err;
    const bool bLoaded = Cat.LoadFromDirectory("/home/antigravity/ShatteredHalls/Content/Data", Err);
    if (!bLoaded)
    {
        std::cerr << "DataCatalog error: " << Err << "\n";
    }
    assert(bLoaded);
    assert(Cat.GetItems().size() >= 30);
    assert(Cat.GetRecipes().size() >= 14);
    assert(Cat.GetDocuments().size() == 4);
    assert(Cat.GetEnemies().size() == 8);
    assert(Cat.GetBiomes().size() == 14);
    assert(Cat.FindEnemy("the_hollow") != nullptr && Cat.FindEnemy("the_hollow")->bMilestoneActive);
    assert(Cat.FindEnemy("the_marionette") != nullptr && Cat.FindEnemy("the_marionette")->bMilestoneActive);
    std::cout << "[PASS] TestDataCatalog (" << Cat.GetItems().size() << " items, " << Cat.GetRecipes().size() << " recipes)\n";
}

static void TestInventoryDismantleAndCrafting()
{
    DataCatalog Cat;
    std::string Err;
    assert(Cat.LoadFromDirectory("/home/antigravity/ShatteredHalls/Content/Data", Err));

    SkillSystem Skills;
    InventoryCraftingSystem Inv(24);

    // Dismantle without crowbar vs with crowbar
    const DismantleResult ChairNoTool = InventoryCraftingSystem::ComputeDismantle(PropArchetype::Chair, false, Skills);
    const DismantleResult ChairCrowbar = InventoryCraftingSystem::ComputeDismantle(PropArchetype::Chair, true, Skills);
    assert(ChairCrowbar.DurationSeconds < ChairNoTool.DurationSeconds);

    // Grant dismantled chair + bookshelf + clock + machinery yields
    for (PropArchetype Arch : {PropArchetype::Chair, PropArchetype::Bookshelf, PropArchetype::Clock, PropArchetype::BrokenMachinery, PropArchetype::SupernaturalArtifact})
    {
        const DismantleResult Res = InventoryCraftingSystem::ComputeDismantle(Arch, false, Skills);
        for (const ItemStack& S : Res.Yields) Inv.AddItem(S.ItemId, S.Count, Cat);
        Skills.AddXP(Res.XpSkill, Res.XpReward);
    }
    assert(Inv.GetItemCount("wood") >= 9);
    assert(Inv.GetItemCount("metal") >= 7);
    assert(Inv.GetItemCount("arcane_crystal") >= 2);
    assert(Inv.ComputeCursedSanityDrainRate(Cat) > 0.4); // Holds cursed_fragment

    // Station & skill gating for reinforced barricade
    const RecipeDef* Reinforced = Cat.FindRecipe("recipe_reinforced_barricade");
    assert(Reinforced != nullptr);
    std::string Reason;
    assert(!Inv.CanCraft(*Reinforced, Skills, false, false, &Reason)); // Needs workbench
    assert(!Inv.CanCraft(*Reinforced, Skills, true, false, &Reason));  // Needs Carpentry Lv2
    Skills.AddXP(SkillType::Carpentry, 120);
    assert(Skills.GetLevel(SkillType::Carpentry) >= 2);
    assert(Inv.CanCraft(*Reinforced, Skills, true, false, &Reason));
    const CraftResult CraftRes = Inv.Craft("recipe_reinforced_barricade", Cat, Skills, true, false);
    assert(CraftRes.bSuccess);
    assert(Inv.GetItemCount("reinforced_barricade") == 1);

    // Craft protective ward (requires workbench + occult lv1 + wax + ectoplasm + arcane_crystal)
    Inv.AddItem("wax", 5, Cat);
    const CraftResult WardRes = Inv.Craft("recipe_protective_ward", Cat, Skills, true, false);
    assert(WardRes.bSuccess);
    assert(Inv.GetItemCount("protective_ward") == 1);

    std::cout << "[PASS] TestInventoryDismantleAndCrafting\n";
}

static void TestDayNightCycle()
{
    DayNightClock Clock;
    Clock.SetTimeScale(60.0); // 1 real sec = 2 game minutes -> 12 sec = 24 game hours
    assert(Clock.GetPhase() == TimePhase::Day);

    bool bSawDusk = false, bSawNight = false, bSawWitch = false, bSawDawn = false;
    for (int i = 0; i < 400; ++i)
    {
        const ClockStepEvents Ev = Clock.Advance(0.05);
        if (Ev.bDuskStarted) bSawDusk = true;
        if (Ev.bNightStarted) bSawNight = true;
        if (Ev.bWitchingHourStarted)
        {
            bSawWitch = true;
            assert(Clock.GetThreatMultiplier() > 1.8);
        }
        if (Ev.bDawnSurvived) bSawDawn = true;
    }

    assert(bSawDusk && bSawNight && bSawWitch && bSawDawn);
    assert(Clock.GetNightsSurvived() >= 1);
    assert(Clock.GetDayNumber() >= 2);
    std::cout << "[PASS] TestDayNightCycle (survived=" << Clock.GetNightsSurvived() << ", day=" << Clock.GetDayNumber() << ")\n";
}

static void TestSanityAndShelterContrast()
{
    SkillSystem Skills;
    SanitySystem Sanity;
    ShelterBuildSystem Build;

    // Darkness + enemy aura + cursed fragment drains sanity and triggers hallucinations
    SanityUpdateInput DarkIn;
    DarkIn.DeltaSeconds = 10.0;
    DarkIn.bInDarkness = true;
    DarkIn.bIsNight = true;
    DarkIn.bIsWitchingHour = true;
    DarkIn.EnemyProximityDrain = 2.0;
    DarkIn.CursedItemDrain = 0.5;

    bool bSawHallucination = false;
    for (int i = 0; i < 6; ++i)
    {
        const SanityUpdateResult R = Sanity.Update(DarkIn, Skills);
        if (R.TriggeredHallucination != HallucinationType::None) bSawHallucination = true;
    }
    assert(Sanity.GetVitals().Sanity < 45.0);
    assert(bSawHallucination);

    // Fortified upstairs bedroom shelter boosts comfort & stabilizes room
    Build.PlaceStructure("", StructureType::ShelterBed, "shelter_bedroom", "", {660, 1800, 380}, 0, true, Skills);
    Build.PlaceStructure("", StructureType::StandingLamp, "shelter_bedroom", "", {700, 1750, 380}, 0, true, Skills);
    Build.PlaceStructure("", StructureType::ProtectiveWard, "shelter_bedroom", "", {660, 1600, 380}, 0, true, Skills);
    Build.PlaceStructure("", StructureType::TimberBarricade, "shelter_bedroom", "door_shelter", {660, 1560, 380}, 90, false, Skills);
    const double Comfort = Build.ComputeShelterComfort("shelter_bedroom");
    assert(Comfort >= 80.0);
    assert(Build.IsRoomStabilized("shelter_bedroom"));

    // Resting inside fortified shelter restores sanity & reduces fatigue
    const double Before = Sanity.GetVitals().Sanity;
    Sanity.RestInShelter(120.0, Comfort, Skills);
    assert(Sanity.GetVitals().Sanity > Before + 30.0);
    std::cout << "[PASS] TestSanityAndShelterContrast (comfort=" << Comfort << ")\n";
}

static void TestEnemyAI()
{
    DataCatalog Cat;
    std::string Err;
    assert(Cat.LoadFromDirectory("/home/antigravity/ShatteredHalls/Content/Data", Err));

    // --- THE HOLLOW (Hearing-driven) ---
    HollowBrain Hollow(*Cat.FindEnemy("the_hollow"));
    EnemyPerceptionInput In;
    In.DeltaSeconds = 0.2;
    In.bNightActive = true;
    In.EnemyPos = {0, 0, 0};
    In.PlayerPos = {950, 0, 0};
    In.bPlayerCrouching = true;
    In.bEnemyHasLineOfSightToPlayer = false;
    EnemyDecision Dec = Hollow.Update(In);
    assert(Dec.State == EnemyAIState::Patrol);

    // Loud dismantle noise attracts Hollow
    In.bHeardNoise = true;
    In.NoisePos = {800, 50, 0};
    In.NoiseStrength = 1200.0;
    Dec = Hollow.Update(In);
    assert(Dec.State == EnemyAIState::InvestigateSound);

    // LOS + close range triggers Hunt; blocking barricade triggers AttackBarricade
    In.bHeardNoise = false;
    In.bEnemyHasLineOfSightToPlayer = true;
    In.EnemyPos = {700, 0, 0};
    In.bBlockingBarricadeAhead = true;
    In.BlockingBarricadeId = "bar_1";
    Dec = Hollow.Update(In);
    assert(Dec.State == EnemyAIState::AttackBarricade && Dec.bShouldAttackBarricade);

    // Protective Ward repels Hollow
    In.bBlockingBarricadeAhead = false;
    In.bInsideProtectiveWard = true;
    In.WardPos = {750, 0, 0};
    Dec = Hollow.Update(In);
    assert(Dec.State == EnemyAIState::WardRepelled);

    // --- THE MARIONETTE (Freezes when observed) ---
    MarionetteBrain Marionette(*Cat.FindEnemy("the_marionette"));
    EnemyPerceptionInput MIn;
    MIn.DeltaSeconds = 0.2;
    MIn.bNightActive = true;
    MIn.EnemyPos = {0, 400, 0};
    MIn.PlayerPos = {0, 0, 0};
    MIn.PlayerCameraForward = {0, 1, 0}; // Looking directly at Marionette
    MIn.bPlayerHasLineOfSightToEnemy = true;
    EnemyDecision MDec = Marionette.Update(MIn);
    assert(MDec.State == EnemyAIState::FrozenObserved && MDec.MoveSpeed == 0.0);

    // Player turns away -> Marionette hunts rapidly
    MIn.PlayerCameraForward = {0, -1, 0};
    MDec = Marionette.Update(MIn);
    assert(MDec.State == EnemyAIState::Hunt && MDec.MoveSpeed > 400.0);

    // Snare trap immobilizes Marionette
    MIn.bHitSnareTrap = true;
    MDec = Marionette.Update(MIn);
    assert(MDec.State == EnemyAIState::Trapped && MDec.MoveSpeed == 0.0);

    std::cout << "[PASS] TestEnemyAI (Hollow + Marionette)\n";
}

static void TestSaveLoadRoundTrip()
{
    SaveSnapshot Orig;
    Orig.SchemaVersion = 1;
    Orig.DayNumber = 2;
    Orig.HourOfDay = 6.25;
    Orig.NightsSurvived = 1;
    Orig.TimeScale = 5.0;
    Orig.PlayerPosition = {660.0, 1800.0, 480.0};
    Orig.PlayerYaw = 90.0;
    Orig.CurrentRoomId = "shelter_bedroom";
    Orig.Vitals.Health = 84.5;
    Orig.Vitals.Sanity = 62.0;
    Orig.Vitals.LanternFuel = 48.2;
    Orig.Inventory = {{"wood", 12}, {"protective_ward", 1}};
    Orig.SkillLevels["carpentry"] = 3;
    Orig.SkillXP["carpentry"] = 45;
    Orig.DiscoveredRooms = {"grand_hall", "victorian_library", "shelter_bedroom"};
    Orig.CollectedDocuments = {"doc_architect_notes", "doc_eleanor_diary"};
    Orig.DismantledPropIds = {"hall_chair_l", "lib_shelf_1"};
    Orig.LootedContainerIds = {"bed_wardrobe"};
    PlacedStructureRecord Bar;
    Bar.StructureId = "struct_1";
    Bar.Type = StructureType::ReinforcedBarricade;
    Bar.RoomId = "shelter_bedroom";
    Bar.DoorId = "door_shelter";
    Bar.Position = {660.0, 1560.0, 380.0};
    Bar.CurrentHP = 215.0;
    Bar.MaxHP = 280.0;
    Bar.bReinforced = true;
    Orig.PlacedStructures.push_back(Bar);

    const std::string Json = SaveSerializer::SerializeToJson(Orig);
    SaveSnapshot Loaded;
    std::string Err;
    assert(SaveSerializer::DeserializeFromJson(Json, Loaded, Err));

    assert(Loaded.DayNumber == 2);
    assert(Loaded.NightsSurvived == 1);
    assert(std::abs(Loaded.HourOfDay - 6.25) < 1e-4);
    assert(std::abs(Loaded.Vitals.Sanity - 62.0) < 1e-4);
    assert(Loaded.Inventory.size() == 2 && Loaded.Inventory[0].Count == 12);
    assert(Loaded.SkillLevels["carpentry"] == 3);
    assert(Loaded.CollectedDocuments.size() == 2);
    assert(Loaded.DismantledPropIds.size() == 2);
    assert(Loaded.PlacedStructures.size() == 1);
    assert(std::abs(Loaded.PlacedStructures[0].CurrentHP - 215.0) < 1e-4);
    assert(Loaded.PlacedStructures[0].bReinforced);
    std::cout << "[PASS] TestSaveLoadRoundTrip\n";
}

int main()
{
    TestDataCatalog();
    TestInventoryDismantleAndCrafting();
    TestDayNightCycle();
    TestSanityAndShelterContrast();
    TestEnemyAI();
    TestSaveLoadRoundTrip();
    std::cout << "\nALL CORE SIMULATION TESTS PASSED.\n";
    return 0;
}
