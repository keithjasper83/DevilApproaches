# Devil Approaches — Test Plan & Quality Gates

## Verified local baseline

The 2026-12-26 Windows Development run reached Victory after digging and claiming, building two rooms, hiring a fifth creature, and surviving three manually triggered raids. HUD Save/Load and restart worked. `wsl.exe --cd /mnt/c/Dev/DevilApproaches bash tools/run_core_tests.sh` passed. The [visual handoff](VISUAL_FINISH.md) records what remains unverified.

Run each native test against a foreground standalone Development game and its loopback port. Start in a 1600 × 900 window for these input tests. Review final visuals separately at the chosen 2560 × 1440 checkpoint.

```powershell
python tests/test_variant_c_sidebar.py 18785 --res 1600x900
python tests/test_world_tile_hover.py 18785
python tests/test_crew_first_person.py 18785
python tests/test_display_options.py 18785 --native-size 2560 1440 --check-monitor-switch
```

## 1. Automated Fast Tests (Current — Runs on Linux/CI without UE5)

1. **Legacy SFML Regression Suite** (`bash run_tests.sh`):
   - `test_player`, `test_map` (dig/bounds/claim/room), `test_economy`, `test_unit`, `test_combat`, `test_ai`.
   - Current result: **6/6 PASS** (`6251134`).
2. **`DevilCore` C++20 Domain Suite** (`bash tools/run_core_tests.sh`):
   - Legacy equivalence: compares `WorldGrid` OOB/`dig`/`claimTile` rules directly against legacy `Level` semantics.
   - Seeded generation: verifies **120 distinct seeds** satisfy connected heart-to-ore/food/water reachability and zero invalid starts.
   - Chunk dirtying: verifies digging/claiming/fortifying marks only affected chunk(s) and edge neighbors.
   - Economy invariants: atomic reserve/commit/cancel, zero negatives, zero double-spend, capacity clamps, randomized fuzz loop (2,000 ops).
   - Room graph invariants: expand/shrink/merge/split across irregular concave/L/T shapes, lower-level merge retention (no free upgrade), 0–10 level cap, damage/repair without level reset, randomized fuzz loop (500 ops).
   - Creature progression: XP, training, education, research unlocks, stat ceilings, zero-XP no-op protection, needs decay/recovery across all **15 recruitable species** (`0..14`).
   - Encounter director: deterministic replay on identical seed + divergence across distinct seeds + grace window + max concurrent threat cap.
   - Save/load round-trip: serialize → deserialize → verify identical state, checksum mismatch detection, corrupted payload rejection, strict out-of-range `SpeciesId >= SpeciesId::Count` rejection, identical future RNG sequence.
3. **Data, Portrait & Cinematic Validators**:
   - `python tools/validate_manifests.py`: validates 15×11 = 165 room entries, resources, `>= 15` recruitable creatures, `unit_portraits.json` parity, research prerequisites (DAG acyclicity), encounters, campaign, asset provenance rules (`CHR_C06_DEVIL_GATE_MASTER` & `CIN_INTRO_S39_KF` strictly excluded).
   - `python tools/validate_cinematic.py`: validates **all 40 shots**, exact `600.0 s` / `14,400 frames` @ `24 fps`, standalone prompt completeness, continuity links, dialogue/SRT alignment.
   - `python tools/run_first_playable_qa.py`: verifies manifest/cinematic/audio validators, `DevilCore` tests, 8 SFX WAVs, 4 cleared skeletal FBXs (`CHR_C02..C05`), and provenance holds.
   - `python tests/test_unified_overhaul_acceptance.py --static --style-sheet`: verifies `DefaultEngine.ini` (`r.Shadow.Virtual.Enable=0` + 5-point `UIScaleCurve`), `MPC_DungeonHeart` / `ENV_HEART_SHRINE_DAIS` / `HazardFloorInstances` / `CastShadows=false` invariants, `>= 15` unit portraits & split layers, and both `UI_STYLE_SHEET.html` and `UI_STYLE_SHEET_C.html` (0 broken links, 0 404s, `>= 15` portrait cards).

## 2. UE5 Integration, Multi-Resolution UI & Packaged Tests (UE 5.9 Windows)

| Area | Proof Required | Tooling |
|---|---|---|
| Terrain/Chunk visuals | Collision/mesh/nav matches `WorldGrid` after digging & collapses; zero chunk seams; `HazardFloorInstances` split from `RoomHeartInstances` (`bCastShadow=false`); single floor slab per tile | `ChunkVisualBuilder` + `test_unified_overhaul_acceptance.py --static` |
| 3D Dungeon Heart & blood channels | `ENV_HEART_SHRINE_DAIS` (`r >= 115 cm` plinth cutout, `45°` diagonal troughs + cardinal archways) + `M_Floor_HeartChannel` / `M_Floor_Claimed` radial veins synchronized via `MPC_DungeonHeart`; freezes instantaneously on `[Space]` / `Options [O]`; `CastShadows=false` on Heart/braziers/dais | Live UE5 game (`--live-api` `speed 0` / `options open` + visual inspection) |
| Dynamic rooms 0–10 | Every room type rendered at levels 0–10 in multiple concave/merged shapes; zero decoration overlap/floating; `Archive [6]` tooltip aligned (`100G, 35S`) | Automation screenshot + bounds validator |
| 15-Species Crew & Controller | All 15 species have their own tokens. The three-row drawer scrolls continuously by wheel or thumb; offscreen entries become clickable when brought into view. The minimap stays under the title when the drawer tucks. | `test_unified_overhaul_acceptance.py --live-api` and `test_variant_c_sidebar.py <port> --res 1600x900` |
| Worker order and crew handling | A reachable queued dig can interrupt a lower-priority job without discarding its work. Haul clears gold before claiming the same tile. Left click picks up a player unit and releases its assignment. Right click drops it only on owned, walkable floor outside the Heart keep-out. | DevilCore regression and live Windows mouse input |
| Multi-Resolution DPI & 3-State Drawer | `uiLayout` reports `clippedLabelCount == 0`, `overlapCount == 0`, `crewCatalogCount >= 15`; 3-state drawer (`Expanded`, `Mid-Transition` live-rect click rejection, `Tucked` cached-rect click rejection, `Tab` reopen, `Roster [C]`) verified across 5-resolution matrix | `python tests/test_variant_c_sidebar.py <port> --all-resolutions` |
| Strategy camera | Orbit/pan/zoom/rotate, roof/wall cutaway, HUD legibility at 720p/900p/1080p/1440p/4K | `test_variant_c_sidebar.py --all-resolutions` + screenshots |
| AI/Navigation | 100 then 500 active creatures reroute after dynamic wall/door edits; zero deadlocks | Headless soak + perf trace |
| Audio | 48 kHz/24-bit WAV provenance, loop click checks, loudness targets, bus/ducking, subtitle sync | Automated audio QA script |
| Cinematic playback | Native UHD/encoded playback of exact 600s movie, pause/skip/resume, seamless handoff to gameplay (cleared beats `S01/S10/S20/S30`) | Packaged build smoke run |
| Performance baseline | 256×256 map, 100→500 creatures, heavy combat; log avg FPS, 1% lows, CPU/GPU ms, VRAM, hitches | Unreal Insights + CSV trace |
| Mandatory playable scenario | New campaign → intro skip → dig → claim → haul → build treasury/pen/feed hall/lair/training/research → recruit → pay/feed → train/research/XP → expand irregular room → upgrade 0–10 (harness) → defend raid → repair/claim → save/relaunch/resume → advance story → win/lose + alternate starvation/unpaid/lost-room runs | Recorded packaged build run |

### 2.1 Five-Resolution × Three-Drawer-State Verification Matrix

Release verification matrix using live `GET /api/state` (`uiLayout`) and on-demand resolution checks. Recheck one resolution at a time. The current display does not advertise native 4K.

| Resolution | Mode | DPI Scale | Drawer States & Invariants |
|---|---|---:|---|
| `1280×720` | Windowed (`w`) | `0.720` | `Expanded`, `Mid-Transition` (hit-test gated), `Tucked` (collapsed/zeroed); Top Bar fits `1662u <= 1777.8u` with `clippedLabelCount == 0`, `overlapCount == 0`. |
| `1600×900` | Windowed (`w`) | `0.850` | `Expanded`, `Mid-Transition`, `Tucked`, `Tab` reopen, `Roster [C]`, continuous 15-species crew scrollbar, and the fixed minimap. |
| `1920×1080` | Windowed (`w`) / Fullscreen | `1.000` | `Expanded`, `Mid-Transition`, `Tucked`; 1:1 visual parity against reference UI & 3D Heart blood channels. |
| `2560×1440` | Fullscreen (`f`) | `1.333` | `Expanded`, `Mid-Transition`, `Tucked`; crisp gothic serif & tabular typography, `clippedLabelCount == 0`, `overlapCount == 0`. |
| `3840×2160` | Fullscreen (`f`) or `dpi_probe 3840 2160` | `2.000` | Fullscreen if `EnumDisplaySettingsW` supports `3840×2160`, else deterministic `dpi_probe 3840 2160` asserting `2.000×` scale and `1920×1080` virtual Top Bar fit. |

## 3. Failure Categories for Inference Jobs

`geometry_divergence` | `invalid_reconstruction` | `texture_artifacts` | `style_drift` | `rig_failure` | `animation_defect` | `cinematic_discontinuity` | `provider_error` | `resource_exhaustion` | `build_test_regression`

Every retry logs exact category, seed, model version, input hash, and fix verified—never blind re-rolls or silent fallback to placeholders.
