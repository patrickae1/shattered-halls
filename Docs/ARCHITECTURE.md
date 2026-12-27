# Architecture — Shattered Halls (UE5)

## Dual-Layer Modular Design

```
+-------------------------------------------------------------------+
|  Content/Data/*.json (items, recipes, enemies, documents, biomes) |
+-------------------------------------------------------------------+
                                  |
                                  v
+-------------------------------------------------------------------+
|  CoreLogic/  (Pure C++20, ZERO Unreal headers)                    |
|  - CoreTypes        - MiniJson         - DataCatalog              |
|  - SkillSystem      - DayNightClock    - SanitySystem             |
|  - ShelterBuildSys  - EnemyBrainCore   - SaveSerializer           |
|  - InventoryCraftingSystem                                        |
+-------------------------------------------------------------------+
         ^                                                 ^
         | (linked & unit-tested via clang++)              | (compiled into UE5 module)
+------------------------+                 +----------------------------------------+
|  Tests/run_tests.cpp   |                 |  Unreal Engine 5 Gameplay Layer        |
+------------------------+                 |  - Core/   (Subsystems, GameMode, INI) |
                                           |  - Player/ (Character, Enhanced Input) |
                                           |  - World/  (ManorBuilder, Props, Doors)|
                                           |  - AI/     (Perception, Hollow, Mar.)  |
                                           |  - Audio/  (USoundWaveProcedural Dir.) |
                                           |  - UI/     (Pure-Slate HUD & Overlays) |
                                           +----------------------------------------+
```

## Key Architectural Decisions

- **Engine-Agnostic Simulation (`CoreLogic/`)**: All math, crafting validation, skill curves, time phase rules, sanity drain/recovery, hallucination scheduling, barricade/ward/trap logic, enemy state machines, and save JSON serialization live in plain C++20 so they can be unit-tested in milliseconds without launching Unreal Editor.
- **Zero `.uasset` Launch Blockers**: `AShatteredHallsGameMode` automatically spawns `AManorBuilderActor` and `AShatteredAudioDirector`, `AShatteredHallsPlayerController` builds Enhanced Input mappings in C++, and `SShatteredHallsHUD` builds all overlays in Slate.
- **Data-Driven Expansion**: Adding a new item, recipe, document, enemy profile, or biome requires only editing `Content/Data/*.json`.
- **Steam Deck & VR Readiness**:
  - `UShatteredHallsUserSettings` tunes Lumen/VSM/VolumetricFog via `DefaultScalability.ini`.
  - Candle sconces disable cast shadows to preserve frame budgets.
  - Sanity post-processing explicitly avoids camera roll, FOV warping, or aggressive shake (crucial for both motion-sickness safety and future VR ports).
