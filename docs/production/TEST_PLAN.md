# Devil Approaches — Test Plan & Quality Gates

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
   - Creature progression: XP, training, education, research unlocks, stat ceilings, zero-XP no-op protection, needs decay/recovery across every recruitable species.
   - Encounter director: deterministic replay on identical seed + divergence across distinct seeds + grace window + max concurrent threat cap.
   - Save/load round-trip: serialize → deserialize → verify identical state, checksum mismatch detection, corrupted payload rejection, identical future RNG sequence.
3. **Data & Cinematic Validators**:
   - `python3 tools/validate_manifests.py`: validates 15×11 = 165 room entries, resources, creatures, research prerequisites (DAG acyclicity!), encounters, campaign, asset provenance rules.
   - `python3 tools/validate_cinematic.py`: validates **all 40 shots**, exact `600.0 s` / `14,400 frames` @ `24 fps`, standalone prompt completeness, continuity links, dialogue/SRT alignment.

## 2. UE5 Integration & Packaged Tests (Gated on Full Windows UE 5.7 Install)

| Area | Proof Required | Tooling |
|---|---|---|
| Terrain/Chunk visuals | Collision/mesh/nav matches `WorldGrid` after digging & collapses; zero chunk seams | UE Automation + Functional Test Level |
| Dynamic rooms 0–10 | Every room type rendered at levels 0–10 in multiple concave/merged shapes; zero decoration overlap/floating | Automation screenshot + bounds validator |
| Strategy camera | Orbit/pan/zoom/rotate, roof/wall cutaway, HUD legibility at 1080p/1440p/4K | Gauntlet / Functional UI test |
| AI/Navigation | 100 then 500 active creatures reroute after dynamic wall/door edits; zero deadlocks | Headless soak + perf trace |
| Audio | 48 kHz/24-bit WAV provenance, loop click checks, loudness targets, bus/ducking, subtitle sync | Automated audio QA script |
| Cinematic playback | Native UHD/encoded playback of exact 600s movie, pause/skip/resume, seamless handoff to gameplay | Packaged build smoke run |
| Performance baseline | 256×256 map, 100→500 creatures, heavy combat; log avg FPS, 1% lows, CPU/GPU ms, VRAM, hitches | Unreal Insights + CSV trace |
| Mandatory playable scenario | New campaign → intro skip → dig → claim → haul → build treasury/pen/feed hall/lair/training/research → recruit → pay/feed → train/research/XP → expand irregular room → upgrade 0–10 (harness) → defend raid → repair/claim → save/relaunch/resume → advance story → win/lose + alternate starvation/unpaid/lost-room runs | Recorded packaged build run |

## 3. Failure Categories for Inference Jobs

`geometry_divergence` | `invalid_reconstruction` | `texture_artifacts` | `style_drift` | `rig_failure` | `animation_defect` | `cinematic_discontinuity` | `provider_error` | `resource_exhaustion` | `build_test_regression`

Every retry logs exact category, seed, model version, input hash, and fix verified—never blind re-rolls or silent fallback to placeholders.
