# Devil Approaches — Unreal Engine 5.9 Architecture

For current source ownership and entry points, use the [source map](SOURCE_MAP.md). The implemented runtime uses `ADungeonPlayerController` for both cameras and `AChunkVisualBuilder` for chunk, floor and room presentation. The tree below describes the original architecture proposal.

## 1. Module Split & Dependency Rules

```
unreal/DevilApproaches/
├── DevilApproaches.uproject          # UE 5.9 descriptor (Windows x64 primary, portable)
├── Config/
│   ├── DefaultEngine.ini             # Lumen/Nanite/VSM scalable defaults + Enhanced Input
│   └── DefaultGame.ini               # Project metadata, version, asset registry rules
└── Source/
    ├── DevilCore/                    # Pure C++20 simulation module (NO Unreal headers in Core/)
    │   ├── DevilCore.Build.cs
    │   └── Public/ & Private/
    │       ├── CoreTypes.hpp         # IDs, Fixed64, FactionId, MaterialId, ResourceType, TileCoord
    │       ├── DeterministicRng.hpp  # SplitMix64 / Xoshiro256** independent named streams
    │       ├── WorldGrid.hpp/.cpp    # 2D authoritative grid, layers, dirty chunks, dig/claim/fortify, seeded gen
    │       ├── Economy.hpp/.cpp      # Atomic fixed-point balances, caps, reservations, wages
    │       ├── RoomGraph.hpp/.cpp    # Persistent rooms, arbitrary shapes, 0-10 levels, merge/split/resize
    │       ├── Creature.hpp/.cpp     # Individual stats, XP, training, education, research unlocks, needs
    │       ├── EncounterDirector.hpp/.cpp # Seeded raids, grace window, threat budget, warning telemetry
    │       └── SaveSerializer.hpp/.cpp    # Versioned checksummed binary/JSON-safe snapshot schema
    └── DevilApproaches/              # UE5 presentation & orchestration module
        ├── DevilApproaches.Build.cs
        ├── DevilApproachesGameMode.h/.cpp
        ├── DungeonSimSubsystem.h/.cpp      # Fixed-tick wrapper around DevilCore
        ├── DungeonCameraPawn.h/.cpp        # Orbit/pan/zoom/rotate + cutaway plane control
        ├── ChunkVisualBuilder.h/.cpp       # Dirty-chunk HISM / dynamic mesh builder (200 cm default tile)
        └── RoomVisualBuilder.h/.cpp        # Adjacency-signature modular assembly + level 0-10 dressing
```

**Hard Boundary Rule:** `DevilCore/Public/Core/` and `DevilCore/Private/Core/` must compile cleanly with standard C++20 (`g++ -std=c++20`, MSVC `/std:c++20`, Clang) with **zero** Unreal Engine, SFML, or OS GUI headers. This enables sub-second unit, property, fuzz, and headless soak testing in CI and on Linux hosts without needing an Unreal Editor license.

## 2. World Representation & Coordinate Convention

- **Authoritative Simulation Grid:** Discrete 2D cell grid `(x, y)` with configurable `TileSizeCm` (default `200.0f` = 2 m). **Never infer simulation state from rendered meshes.**
- **Verticality (post-core-gate):** Multi-strata Z-layers linked by explicit stairs, shafts, elevators, or Nether breach portals only after single-strata stability passes M3.
- **Separated Per-Cell Layers:**
  1. `Material` (`Bedrock`, `SolidRock`, `Dirt`, `OreVein`, `Empty`, `Rubble`, `Lava`, `Water`, `Breach`)
  2. `Topology` (openness, wall reinforcement tier, fortified flag, doorway/choke tag)
  3. `Ownership` (`FactionId`: Neutral, Player, Rival1..N, Nether)
  4. `Occupancy` (`RoomID`, structure ID, hazard ID, trap ID)
  5. `Visibility` (`Unexplored`, `Shrouded`, `Visible` per faction)
  6. `Condition` (`0..1000` structural integrity)
  7. `Reserve` (finite extractable ore/gold/stone/fungal units)
  8. `Hazard` (`None`, `CollapseRisk`, `Gas`, `Heat`, `NetherMiasma`, `BreachActive`)
- **Chunking:** Default `16 x 16` tiles per chunk (`32 m x 32 m`). Mutations mark only the containing chunk (and immediate neighbor chunks on edge cells) dirty. `ChunkVisualBuilder` rebuilds only dirty chunks and updates local navigation tiles without full-map rebuilds.

## 3. Fixed-Tick Simulation & Determinism

- Fixed simulation step: `20 Hz` (`dt = 50 ms`) with speed multipliers (`0x` Pause, `1x`, `2x`, `4x`) and render interpolation in UE5.
- Independent deterministic RNG streams per subsystem:
  - `Stream::WorldGen`
  - `Stream::AiChoice`
  - `Stream::Loot`
  - `Stream::Encounter`
  - `Stream::Decoration`
- Determinism scope: Identical build, platform, seed, and ordered command stream yields identical world state and future encounter schedule. Cross-platform bit-identity is **not** claimed until proven by automated CI matrix.

## 4. Dynamic Rooms (Levels 0–10) & Procedural Assembly

- Arbitrary contiguous tile sets (including concave/L/T/narrow corridors subject to facility rules).
- Deterministic merge rule when adding a tile bridging two compatible rooms: keep the **older/lower `RoomID`** and **retain the lower level** (no free upgrade! Player pays the delta cost to upgrade the merged room). Stored resources, worker assignments, and active facilities are remapped atomically.
- Split rule when removing a bridging tile: connected-component BFS partitions cells; original `RoomID` stays with the largest component (tie-break: lowest cell index); new component receives a fresh `RoomID` at the same level with proportionally split capacity and intact local decorations.
- Visual assembly uses 4-bit / 8-bit adjacency bitmasks for floors, straight walls, inner/outer corners, pillars, arches, lintels, trims, doors, and damage decals — never uniform scaling or stretched UVs. Level progression (`0..10`) swaps/adds equipment kits and material instance parameters (world-aligned base stone + masks), never 11 duplicated 8K texture sets.

## 5. Rendering, Audio, UI & Offline Guarantee

- **Rendering (scalable tiers):** Lumen GI + Nanite static architecture + Virtual Shadow Maps on High/Epic; HISM instancing for repeated props; graceful shadow/GI fallback tiers for lower GPUs. Strategy camera roof/wall cutaway hides occluding geometry strictly visually without altering collision or ownership.
- **Navigation:** Authoritative grid/region hierarchical pathfinding (cluster A*) + local steering, batched across ticks; door/wall/breach updates invalidate only affected regions.
- **Audio:** 48 kHz / 24-bit WAV sources; MetaSounds / Sound Cues with dynamic intensity stems, occlusion, reverb zones, concurrency limits, ducking, and loudness targets.
- **Save/Load:** Versioned schema (`SaveVersion = 1`) with header magic, checksum (FNV-1a 64 / SHA-256 in UE), atomic temp-write + rename, rolling backups (3 slots), migration hooks, and full RNG stream state persistence.
- **Offline Runtime:** Packaged Windows builds contain cooked assets and play fully offline with zero runtime dependency on Alfred, Friday, or external APIs.
- **Source Asset Hygiene:** Heavyweight masters (4K–8K textures, high-poly meshes, EXR cinematic sequences, lossless stems) live outside normal Git checkouts in approved binary/shared storage indexed by SHA-256 hashes in `data/manifests/assets.json`.
