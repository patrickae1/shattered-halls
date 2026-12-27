# Roadmap & Next 5 Highest-Value Improvements

## Milestone 1 — Vertical Slice (Completed)
- 6 interconnected rooms (Grand Hall, Library, Kitchen, Shelter Bedroom, Frozen Basement, Connecting Hallway & Staircases).
- Third-person character, Enhanced Input (KBM + Gamepad/Steam Deck), lantern & flashlight.
- Dismantling (11 prop archetypes), 12 resource categories, 15 data-driven crafting recipes.
- Base building, grid snap, door barricades, shelter comfort, beds, wards, snare traps.
- Day/Night cycle (with 1x/5x/15x/60x acceleration), Witching Hour (00:00–03:00), dawn survival shifts.
- 2 distinct entities (`The Hollow` and `The Marionette`).
- Sanity system with safe non-nauseating atmospheric hallucinations.
- 4 narrative documents, 9 RPG skill trees, procedural adaptive audio, Save/Load, Debug menu (`F1`).

## Future Milestones
- **Milestone 2 (Living Biomes):** Procedural room-graph generator activating `Rotwood Conservatory`, `Ashen Parlor`, `Bleeding Library`, and `Frozen Cellar`.
- **Milestone 3 (Full Entity Roster):** Activate `The Watcher`, `The Mimic`, `The Weeping Woman`, `The Collector`, `The Shadow`, and `The Architect`.
- **Milestone 4 (Art, Rigging & Narrative):** Replace procedural primitives with authored Gothic modular meshes, rigged character/enemy skeletal meshes + Animation Blueprints, MetaSounds, ghostly reenactments, and electrical generator grid.
- **Milestone 5 (Multiple Endings & Polish):** Implement all 5 endings (Escape, Rescue Family, Destroy Heart, Become Caretaker, Uncover Truth), full controller cursor/focus polish, Steam Deck Verified certification, and optional OpenXR VR prototype mode.

## Next 5 Highest-Value Improvements
1. **Replace Blockout Meshes with Modular Victorian Kit + Skeletal Character/Enemy Rigs:** Author or import CC0 Gothic architectural trims, arched glass mullions, and rigged animations for Alex Mercer, The Hollow, and The Marionette while preserving exact collision bounds and tags.
2. **Full Gamepad UI Navigation Focus:** Add D-pad/stick focus ring traversal inside Slate Inventory, Crafting, Journal, and Settings panels so Steam Deck players never need the trackpad.
3. **Interactive Electrical Generator & Circuit Breakers:** Add a basement fuel generator that powers mansion lights and degrades over time during Witching Hour, tying room-by-room power restoration to `Engineering`.
4. **Add `The Watcher` and `The Mimic`:** Their data profiles already exist in `Content/Data/enemies.json`; adding their actors expands both daytime tension (Mimics mimicking ordinary furniture checked via EMF) and outdoor/hallway dread (The Watcher vanishing when looked at).
5. **Procedural Room-Graph Shifter for Hallway Doors:** Expand `UMansionArchitectSubsystem` so outer non-shelter doors swap between 2–3 curated biome wings (starting with `Rotwood Conservatory` and `Ashen Parlor`) each dawn while guaranteeing every path remains navigable and shelters remain untouched.
