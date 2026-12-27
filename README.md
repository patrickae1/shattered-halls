# Shattered Halls — Unreal Engine 5 Vertical Slice (Milestone 1)

*Supernatural Survival Horror RPG set inside the living Victorian architecture of Nightwood Manor.*

> **During the day, you feel like an explorer and builder. During the night, you feel like an intruder inside something alive.**

---

## Important Note About Building & Running

This project targets **Unreal Engine 5.4+ (compatible with 5.5–5.7)** with a C++20 codebase. Because Unreal Engine 5 requires a local GPU-capable desktop installation and Epic Games account (not installed on this Linux build VM):
- **Verified here:**
  - The pure C++20 core simulation layer (`Source/ShatteredHalls/CoreLogic/`) compiles cleanly with `clang++ -std=c++20 -Wall -Wextra -Werror` and passes the automated test suite (`Tests/run_tests.cpp`).
  - All 10 procedural Victorian PBR textures (512×512 PNGs) and 12 original audio assets (22050Hz 16-bit mono WAVs) were generated and validated.
  - All `.uproject`, `.Target.cs`, `.Build.cs`, `Config/*.ini`, UHT `.generated.h` orderings, internal `#include` paths, and `Content/Data/*.json` cross-references pass `Tools/verify_ue5_project.py`.
- **To play in Unreal Engine 5 locally:**
  1. Right-click `ShatteredHalls.uproject` → **Generate Visual Studio / Xcode / Project Files** (or open directly in UE 5.4+ and accept compiling `ShatteredHalls`).
  2. *(Optional, recommended for textured PBR materials, audio assets, and baked NavMesh)*: Inside Unreal Editor, open **Tools → Execute Python Script…** and run `Tools/setup_unreal_project.py`. This imports all PNG/WAV assets, builds `/Game/Materials/M_Victorian_*`, and creates `/Game/Maps/NightwoodManor_Slice.umap` with `ANavMeshBoundsVolume`.
  3. Press **Play (PIE)**! Even on a blank map, `AShatteredHallsGameMode` automatically constructs the full 6-room Nightwood Manor slice, adaptive audio director, HUD, and night entities.

---

## Vertical Slice Contents (Milestone 1)

1. **6 Interconnected Victorian Rooms:** Grand Entrance Hall, Victorian Library, Victorian Kitchen, Upstairs Shelter Bedroom, Frozen Stone Basement, Connecting Hallway & Staircases.
2. **Third-Person Exploration:** Smooth over-the-shoulder camera (`USpringArmComponent`), walk/sprint/crouch, flickering brass oil lantern + dynamo flashlight, melee shove/crowbar defense.
3. **Enhanced Input (KBM + Gamepad / Steam Deck):** Programmatically bound runtime `UInputMappingContext` supporting both desktop and controller layouts.
4. **Dismantling & Resource Gathering:** Hold `[E]` to dismantle chairs, tables, cabinets, bookshelves, curtains, grandfather clock, lamps, beds, paintings, broken machinery, and supernatural artifacts across all **12 resource categories**.
5. **15 Data-Driven Crafting Recipes** (`Content/Data/recipes.json`): Lantern Oil, Bandage, Timber Barricade, Reinforced Barricade, Carpentry Workbench, Shelter Cot, Oak Storage Chest, Camp Stove, Chamomile Tonic, Hot Broth Ration, Brass Floor Lamp, Iron Crowbar, EMF Resonator, Protective Ward, and Paranormal Snare.
6. **Base Building & Shelter Comfort:** Grid-assisted (`25 cm`) and free placement, automatic door barricade snapping, shelter comfort scoring, bed rest/recovery, and night-shift stability.
7. **Day/Night Cycle & Living Manor Shifts:** 06:00–19:00 Day, Dusk warning, 19:00–06:00 Night (flickering lights, unreliable ambiance), Midnight–03:00 Witching Hour escalation, Dawn survival & non-destructive architectural shifts. Configurable accelerated speed (`1x / 5x / 15x / 60x`).
8. **2 Distinct Supernatural Entities:**
   - **The Hollow** (hears sprinting, dismantling, and slammed doors; hunts sounds; breaches barricades; recoils from Protective Wards).
   - **The Marionette** (freezes instantly when directly observed inside camera FOV with line-of-sight; stalks rapidly when you look away; stopped by Paranormal Snares & Wards).
9. **Psychological Stability System:** Tracks sanity, darkness, isolation, fatigue, cursed items, shelter comfort, and ward protection with **nausea-free** atmospheric effects (subtle vignette, desaturation, whispers, false footsteps, distant knocking, tilting portraits).
10. **4 Discoverable Narrative Documents** (`Content/Data/documents.json`): Uncover Alex Mercer's search for Eleanor and Maya.
11. **Adaptive Procedural Audio:** `USoundWaveProcedural` D-minor cello/piano/rain ambient director plus spatial horror SFX (and imported WAV playback after running `setup_unreal_project.py`).
12. **Full Save/Load System:** Persistent player vitals, inventory, skills, day/time, discovered rooms, collected documents, dismantled props, looted containers, placed structures, and barricade HP (`F5` / `F9`).
13. **Developer Debug Overlay (`F1`):** Jump times, grant materials, spawn entities, adjust sanity, teleport to any room, and toggle AI debug draw.

---

## Project Layout

- `ShatteredHalls.uproject` — UE 5.4+ descriptor
- `Config/` — Engine, Game, Input, and Desktop/Steam Deck Scalability configs
- `Content/Data/` — Data-driven JSON tables (`items`, `recipes`, `enemies`, `documents`, `biomes`)
- `Content/Textures/Raw/` — 10 procedural 512×512 seamless Victorian PBR PNG textures
- `Content/Audio/Raw/` — 12 procedural 22050Hz 16-bit mono WAV SFX/ambience/music assets
- `Source/ShatteredHalls/CoreLogic/` — Pure C++20 engine-agnostic simulation layer
- `Source/ShatteredHalls/Core/` — UE5 subsystems (Day/Night, Architect, Save/Load, GameMode, UserSettings)
- `Source/ShatteredHalls/Player/` — Third-person character, Enhanced Input controller, survival components
- `Source/ShatteredHalls/World/` — Interactables, dismantling, containers, doors, barricades, shelter, `ManorBuilderActor`
- `Source/ShatteredHalls/AI/` — `ShatteredAIController` (Sight+Hearing perception), `TheHollowEnemy`, `TheMarionetteEnemy`
- `Source/ShatteredHalls/Audio/` — `ShatteredAudioDirector`
- `Source/ShatteredHalls/UI/` — Pure-Slate Victorian Gothic HUD & menus
- `Tests/run_tests.cpp` — Standalone C++20 verification suite
- `Tools/generate_assets.py` — Deterministic texture/audio generator
- `Tools/setup_unreal_project.py` — 1-click UE5 Editor asset/material/map setup script
- `Tools/verify_ue5_project.py` — Static UE5 project integrity auditor
- `Docs/` — Architecture, Roadmap, Controls & Mechanics, Playtest Checklist, Changelog, Asset Licenses
