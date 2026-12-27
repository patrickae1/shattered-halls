# Changelog

## 0.1.0-milestone1 — 2026-12-26
### Added
- Complete Unreal Engine 5.4+ C++ project scaffold (`ShatteredHalls.uproject`, `Target.cs`, `Build.cs`, `Config/*.ini`).
- Data-driven JSON tables under `Content/Data/` (32 items, 15 recipes, 4 narrative documents, 8 enemy profiles, 14 biome/room definitions).
- Pure C++20 engine-agnostic simulation layer under `Source/ShatteredHalls/CoreLogic/` with zero Unreal dependencies.
- 10 procedural 512×512 seamless Victorian PBR PNG textures and 12 procedural 22050Hz 16-bit mono WAV audio files (`Tools/generate_assets.py`).
- Full UE5 C++ gameplay, world, AI, audio, and pure-Slate UI implementation (`ManorBuilderActor`, `ShatteredHallsCharacter`, programmatic Enhanced Input for KBM + Steam Deck, `TheHollowEnemy`, `TheMarionetteEnemy`, `ShatteredAudioDirector`, `SShatteredHallsHUD`).
- 1-click Unreal Editor Python importer and map generator (`Tools/setup_unreal_project.py`).
- Standalone C++20 verification test suite (`Tests/run_tests.cpp`) and static UE5 project audit script (`Tools/verify_ue5_project.py`).
- Full documentation suite under `Docs/` and `README.md`.
