# Devil Approaches — Master Implementation & Status Ledger

**Current status, 2026-12-26 UTC.** The Windows UE 5.9 Development game builds and has a verified playable Deephold scenario. See the [runtime baseline and next visual pass](VISUAL_FINISH.md), [source map](SOURCE_MAP.md), and [current test evidence](TEST_PLAN.md). The original milestone and blocker tables below are migration history. Windows UE 5.9 installation and the initial gameplay/UI bring-up are complete. Packaged release and production asset gates remain separate.

**Date:** 2026-12-26  
**Repository:** `https://github.com/keithjasper83/DevilApproaches`  
**Pre-merge baseline HEAD:** `8738f46ee64babcb81883f5ae6391059729417be` (tag: `pre-merge-baseline-8738f46`)  
**Post-merge HEAD before UE scaffold:** `6251134` (all 11 remote branches merged into `main`)  
**Initial Target Platform:** Windows PC (x64), portability retained via engine-independent C++20 `DevilCore`  
**Audience / Tone:** Adult, PEGI 18-style mature gothic horror (subject to formal classification)

---

## 1. Verified Host Environment & Capabilities

All entries below were measured directly on this host on 2026-12-26. Nothing is assumed.

| Component | Measured Value | Status |
|---|---|---|
| OS / Shell | Linux WSL2 `6.18.33.2-microsoft-standard-WSL2` over Windows host | Verified |
| CPU Threads | 16 logical threads | Verified |
| RAM (WSL2 visible) | 15 GiB total (14 GiB available during audit) | Verified |
| GPU | NVIDIA GeForce RTX 5080, 16,303 MiB VRAM (~4.2 GiB in use at idle), Driver 610.57.01, CUDA UMD 13.3 | Verified |
| Disk (`C:\` / `/mnt/c`) | 931 GiB total, 271 GiB available (71% used) | Verified |
| Disk (`M:\` / `/mnt/m`) | 1.9 TiB total, 960 GiB available (49% used) | Verified |
| Compilers (WSL) | `gcc`/`g++` 15.2.0 (`clang`, `cmake`, `ninja`, `dotnet`, `node`, `git-lfs`, `blender`, `colmap` not installed in WSL) | Verified |
| Windows Dev Tools | Visual Studio 18 Community, CMake, Go, Git, GitHub CLI (`gh.exe`), GPUStack | Present on Windows |
| DCC / Photogrammetry | Blender 5.3 (`C:\Program Files\Blender Foundation\Blender 5.3`), RealityScan 2.2 (`C:\Program Files\Epic Games\RealityScan_2.2`), RealityScan 2.1 (`M:\Epic Games\RealityScan_2.1`) | Present on Windows |
| Media / Scripting (WSL) | Python 3.14.4, `ffmpeg` 8.0.1, Docker 29.5.3 | Verified |
| **Unreal Engine** | **UE 5.9** (`++UE5+Release-5.9`, CL `61469031`) verified at **`C:\Users\Keith\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe`** (`DevilApproachesEditor Win64 Development` compiled cleanly with `BuildSettingsVersion.V8`) | **VERIFIED & COMPILED** |
| **Alfred / Friday Services** | No Alfred/Friday environment variables, endpoints, or MCP tools configured in this session. `/mnt/z/alfred-20261122-080544` appears to be a backup archive, not a live service config. | **BLOCKER — awaiting authorized endpoint catalog** |
| **Remote Branch Deletion** | All 11 remote branches merged locally into `main`. GitHub push/delete not executed from WSL because non-interactive `gh.exe` auth check hung and remote deletion is irreversible without verified credentials/confirmation. | **Pending user action / confirmation** |

---

## 2. Hard Blockers Requiring User Input

1. **Unreal Engine 5.9 Windows Installation:** Install a full Windows **UE 5.9** build (via Epic Games Launcher or source) so `UnrealEditor.exe`, `UnrealBuildTool`, and `Build.version` exist. Note: `M:\` has 960 GiB free and is the recommended drive (existing `M:\UNREAL-ENGINE\UE_5.7` is incomplete and non-runnable).
2. **Alfred / Friday Live Access:** Provide authorized base URLs / MCP config / GPU scheduler endpoint, available inference models (image, multi-view/3D, video, audio/music/TTS), storage quotas, and approved external providers (if any). Do **not** commit credentials into this repository.
3. **Git Push & Remote Branch Cleanup:** Verify GitHub auth and execute the exact push/cleanup command reported in `MIGRATION.md` if you want all 11 merged remote branches deleted on GitHub.
4. **Canonical Proper Names Approval:** `STORY_BIBLE.md` proposes 3 original name options per major character (C01–C06), faction, and biome. Confirm selections before locking voice/shot generation.

---

## 3. Milestone Status Matrix

| Milestone | Scope | Current Status | Evidence / Notes |
|---|---|---|---|
| **M0 — Recovery** | Repo audit, branch merges, baseline tests, migration plan, host/tool inventory, license/provenance policy, data contracts | **Partial (Complete locally; Alfred/UE5 blocked)** | All 11 branches merged, 6/6 legacy tests passing, `MIGRATION.md`, `DECISIONS.md`, `data/schemas/`, `data/manifests/` validated |
| **M1 — Foundation** | UE5 project scaffold, ported `DevilCore` grid/dig/claim/chunk/room/economy/creature/RNG sim + tests; inferred terrain kit | **Core Sim Complete & Tested; UE5 Compile & Terrain Asset Blocked** | `unreal/DevilApproaches/` scaffolded for UE 5.9; `DevilCore` C++20 compiles and passes unit/property/fuzz/equivalence tests under g++ 15.2.0. UE5 Editor launch awaits full UE 5.9 install. Terrain inference awaits Alfred. |
| **M2 — Playable Economy** | Worker jobs, stockpile/treasury, pen/feeding, dynamic rooms 0–10, saves | **Data & Core Primitives Only** | `Economy`, `RoomGraph` (0–10, expand/shrink/merge/split), `Creature` progression implemented in `DevilCore`; 15×11 room manifest complete; UE5 gameplay UI/visuals pending |
| **M3 — Art / Character Slice** | Art bible, representative biome, rigged creatures, combat & raid slice, benchmarks | **Bible & Manifests Complete; Assets Blocked** | `ART_BIBLE.md` anchored to visual direction reference (`docs/production/references/visual_direction_gate_colossus.jpg`); 3D/texture/rig generation awaits Alfred |
| **M4 — Campaign + Production** | Full room/creature/biome/campaign, 40-shot screenplay, prompt manifest, keyframes, 600s animatic | **Screenplay, Shot Manifest (40×15s), Continuity Ledger & SRT Complete; Keyframes/Animatic Pending** | `cinematics/intro/` validated to exact 600.0 s / 14,400 frames @ 24 fps |
| **M5 — Cinematic & Integration** | Accepted assets, 40 final shots, original audio/voices/music, 4K movie, in-game playback | **Pending (Blocked on Alfred + UE 5.9)** | — |
| **M6 — Release Candidate** | End-to-end packaged scenarios, performance gates, offline build, QA sign-off | **Pending (Blocked on UE 5.9 + Assets)** | — |

---

## 4. Requirement-to-Evidence Mapping

| Requirement | Implementation / Artifact | Verification Status |
|---|---|---|
| Destructive merge of all branches (local) | Merged all 11 remote branches into `main` (`6251134`) | Verified via `git merge-base --is-ancestor` (12/12 including `origin/main`) |
| Legacy tests run & archived | Fixed `run_tests.sh` (LF, `-Itests/mocks`) & `SFML/Window.hpp` mock getters | **6/6 PASS** (`test_player`, `test_map`, `test_economy`, `test_unit`, `test_combat`, `test_ai`) |
| Pure C++ domain isolated from UE/presentation | `unreal/DevilApproaches/Source/DevilCore/` | **Compiles & PASS** via `tools/run_core_tests.sh` |
| Authoritative 2D grid, 200 cm default tile, dirty chunks, seeded gen + connectivity check | `WorldGrid.hpp/.cpp` | **Tested across 100+ seeds + legacy equivalence** |
| 15 room types × levels 0–10 (165 entries) | `data/manifests/rooms_0_to_10.json` + `RoomGraph.hpp/.cpp` | **Schema-validated & fuzz-tested (expand/shrink/merge/split)** |
| Atomic fixed-point economy & reservations | `Economy.hpp/.cpp` + `data/manifests/resources.json` | **Unit & invariant-tested (zero negative/duplication)** |
| Individual creatures with XP, training, education, research-linked progression | `Creature.hpp/.cpp` + `data/manifests/creatures.json` | **Unit-tested for all recruitable species** |
| Seeded independent RNG streams | `DeterministicRng.hpp` | **Replay & multi-seed divergence tested** |
| Dark gothic art bible (original, PEGI 18-style) | `docs/production/ART_BIBLE.md` + staged visual reference | Authored; awaits user approval & concept renders |
| Narrative spine C01–C06, 5 acts, 3 name options each | `docs/production/STORY_BIBLE.md` + `data/manifests/campaign.json` | Authored; awaits name selection approval |
| 600s / 14,400f @ 24 fps intro film manifest (40 × 15s standalone prompts) | `cinematics/intro/shot_manifest.json` + `SCREENPLAY.md` + `intro_en.srt` + `CONTINUITY_LEDGER.md` | **Schema & frame-budget validated (`tools/validate_cinematic.py`)** |
| Inferred 3D assets, textures, music, voices, video | Not generated yet | **Blocked on Alfred / approved inference endpoints** |
| UE 5.9 Editor compile, cook, package, Sequencer render | Project scaffolded (`unreal/DevilApproaches/`) targeting `5.9` | **Blocked on full Windows UE 5.9 installation** |

---

## 5. Provenance & Zero-Placeholder Policy

- `docs/production/references/visual_direction_gate_colossus.jpg` (SHA-256: `39432b31a38fe352b8079eadd1d0efb01edfba9c008bbb3963a5a9d8574c8025`) is a **visual direction reference only** — it must **never** be imported or shipped as a game or cinematic asset.
- Every shipped creative asset (mesh, texture, concept, rig, animation source, voice, music, SFX, VFX flipbook, cinematic shot, UI artwork) must have an entry in `data/manifests/assets.json` with `origin: "inference"`, provider, model version, seed, license, input/output hashes, and QA gate status `"accepted"`.
- No purchased asset packs, stock media, or unauthorized external uploads of private references.
