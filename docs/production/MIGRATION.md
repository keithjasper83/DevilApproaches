# Migration & Branch Consolidation Record

## 1. Pre-Migration Baseline & Destructive Branch Merge

Before scaffolding Unreal Engine 5.9 (originally 5.7), all 11 unmerged remote branches on `origin` were merged into `main`.

- **Pre-merge HEAD:** `8738f46ee64babcb81883f5ae6391059729417be` (Merge PR #5)
- **Safety tag created locally:** `pre-merge-baseline-8738f46` → `8738f46`
- **Post-merge HEAD (with test/mock repairs):** `6251134`

| Remote Branch | Tip SHA | Merge Commit | Disposition |
|---|---|---|---|
| `origin/feat/phase-0-and-1-foundation-17550221475772846067` | `684a1f3` | `b37cb62` | Merged (7 commits: claiming, rooms, economy, units, projectiles, spatial grid, AIPlayer, `CONTENT_SCHEMA.md`, 5 new tests) |
| `origin/testing-improvement-level-set-tile-14692975499739590835` | `283456b` | `d62a9f3` | Merged; `tests/test_map.cpp` repaired in `6251134` to keep **both** claiming/room tests and out-of-bounds `setTile` tests |
| `origin/optimize-level-draw-culling-18212345548538143562` | `4a15b7f` | `9034d36` | Merged; `Level.cpp` repaired in `6251134` to keep `claimShape`/`roomShape` + culling; mock `SFML/Window.hpp` updated |
| `origin/performance-fps-calc-666567828461131410` | `988bf31` | `432a43f` | Merged (subsequently superseded in `GameManager.cpp` by `jules-viewport-clamp`) |
| `origin/performance/gamemanager-string-allocation-2944010259652788844` | `319dfc5` | `ea6aa73` | Merged (subsequently superseded in `GameManager.cpp` by `jules-viewport-clamp`) |
| `origin/jules-viewport-clamp-3994316815344949056` | `00434c2` | `de109e4` | Merged |
| `origin/implement-slow-movement-9479945776195386870` | `9369edf` | `287d939` | Merged |
| `origin/refactor/control-manager-slow-movement-7666640473501431622` | `c70c7b8` | `c09cb71` | Merged |
| `origin/clean-code-get-player-movement-10522679842976023928` | `c1cf56b` | `d61d4f9` | Merged |
| `origin/cleanup-player-movement-4976301374353124245` | `f0433aa` | `03fe35c` | Merged |
| `origin/refactor-get-player-movement-3387056371098323575` | `835b3cf` | `76bcf43` | Merged |

### Remote Cleanup Command (User Action)

All 11 branches are confirmed ancestors of local `main`. No local feature branches existed. To push `main` and permanently delete the merged remote branches on GitHub (once authenticated):

```bash
git push origin main && \
git push origin --delete \
  clean-code-get-player-movement-10522679842976023928 \
  cleanup-player-movement-4976301374353124245 \
  feat/phase-0-and-1-foundation-17550221475772846067 \
  implement-slow-movement-9479945776195386870 \
  jules-viewport-clamp-3994316815344949056 \
  optimize-level-draw-culling-18212345548538143562 \
  performance-fps-calc-666567828461131410 \
  performance/gamemanager-string-allocation-2944010259652788844 \
  refactor-get-player-movement-3387056371098323575 \
  refactor/control-manager-slow-movement-7666640473501431622 \
  testing-improvement-level-set-tile-14692975499739590835
```

---

## 2. Baseline Legacy Test Verification

The original `run_tests.sh` failed prior to fixes due to:
1. CRLF line endings causing bash syntax failure on line 19.
2. Missing `-Itests/mocks` include path.
3. Missing `sf::View::getCenter()`, `sf::View::getSize()`, and `sf::RenderWindow::getView()` in mock `SFML/Window.hpp` after merging the frustum-culling branch.

After fixing those in `6251134`, `bash run_tests.sh` passes **6/6 tests**:
- `test_player`: PASS
- `test_map` (digging + bounds + claiming + room placement): PASS
- `test_economy`: PASS
- `test_unit`: PASS
- `test_combat`: PASS
- `test_ai`: PASS

Full syntax check `g++ -std=c++17 -fsyntax-only -I. -Itests/mocks *.cpp`: PASS.

---

## 3. Component Reuse / Replace / Retire Matrix

Note: The original repository was a **C++ / SFML 2.5.1 prototype**, never Unreal Engine. It remains intact at repo root for reference and regression comparison.

| Legacy File(s) | Legacy Role | Unreal Disposition | Target / Rationale |
|---|---|---|---|
| `Level.h/.cpp` (grid, `setTile`, `getTile`, `dig`, `claimTile`, `getTileFaction`, `buildRoom`, `getRoom`) | 2D tile map, ownership, room grid, SFML draw, spatial grid, naive unit update | **Port pure grid/rules → Replace rendering** | Pure simulation ported into `DevilCore::WorldGrid` with separated material/topology/ownership/occupancy/visibility/condition/ore/hazard layers, configurable tile size (default 200 cm), dirty-chunk tracking, and seeded generation. Equivalence tested against legacy rules (`SolidRock` OOB default, `dig` returns true only on `Dirt` → `Empty`, `claimTile` rejects `SolidRock`). SFML `draw()` retired. |
| `Economy.h/.cpp` | `Ore`/`Essence`/`Influence` balances & caps | **Replace with expanded deterministic model** | Replaced by `DevilCore::Economy` with fixed-point integer accounting (milli-units where needed), 8 core resources, atomic transactions, reservations, wages, and zero-negative / zero-duplication invariants. |
| `Room.h/.cpp` | `RoomType` enum (None, Production, Training, Research), single-tile room state | **Replace with graph model** | Replaced by `DevilCore::RoomGraph`: persistent `RoomID`, arbitrary contiguous tile sets, 15 room types, levels 0–10, expand/shrink/merge/split with deterministic lower-level merge policy, damage/repair, upgrade progress. |
| `Unit.h/.cpp` | `Worker`/`Fighter`/`Ranger`, basic HP/morale/combat cooldown | **Replace with living creature model** | Replaced by `DevilCore::Creature`: persistent IDs, species schema, full stat block with ceilings, XP/training/education/research unlocks, needs (hunger, fatigue, morale, loyalty), injuries, traits, roles. |
| `Projectile.h/.cpp` | 2D SFML vector projectile | **Retire → Replace in UE5** | Replaced by Unreal combat simulation & Niagara VFX projectiles inside `DevilApproaches` module. |
| `AIPlayer.h/.cpp` | Naive timer claiming & room building | **Retire → Replace in UE5** | Replaced by Encounter Director, faction AI planner, and job scheduler backed by `DeterministicRng`. |
| `Player.h/.cpp` | Moveable circle avatar | **Retire** | Player is an omniscient dungeon master with a strategy camera, not a moving avatar circle. |
| `GameManager.h/.cpp` | SFML game loop, FPS text, viewport clamp | **Retire** | Replaced by UE5 `UGameInstanceSubsystem` / `AGameModeBase` + fixed-tick simulation runner + UMG HUD. |
| `WindowManager.h/.cpp` | SFML window & text wrapper | **Retire** | Replaced by UE5 viewport & UMG. |
| `ControlManager.h/.cpp` | SFML keyboard/joystick polling | **Retire** | Replaced by UE5 Enhanced Input + remappable strategy camera bindings. |
| `SFML/`, `tests/mocks/SFML/`, `*.vcxproj`, `*.sln`, `packages.config`, `OpenSans-Regular.ttf` | Legacy build/mock/font | **Retain isolated at root; do not import into UE5** | Keep root buildable with `run_tests.sh`; UE5 uses `.uproject` + `.Build.cs` + original licensed fonts/assets. |
