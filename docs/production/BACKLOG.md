# Agentic Production Backlog

States: `queued` | `blocked` | `running` | `reviewing` | `retryable` | `failed` | `completed` | `accepted`  
(Note: `completed` ≠ `accepted`.)

| Job ID | Workstream | Priority | Status | Dependencies | Owner / Target | Description |
|---|---|---|---|---|---|---|
| `JOB-0001` | build/QA | P0 | `completed` | — | Repo | Merge all 11 remote branches into `main`, repair mock headers & `run_tests.sh`, pass 6/6 legacy tests |
| `JOB-0002` | build/QA | P0 | `blocked` | User auth | Host / GitHub | Push `main` and delete 11 merged remote branches on GitHub |
| `JOB-0003` | build/QA | P0 | `completed` | — | Host Windows | Verified complete **UE 5.9** (`++UE5+Release-5.9`, CL `61469031`) at `C:\Users\Keith\Epic Games\UE_5.9` and compiled `DevilApproachesEditor Win64 Development` (`BuildSettingsVersion.V8`) |
| `JOB-0004` | orchestration | P0 | `completed` | — | Alfred SSH / ComfyUI | Connected via SSH (`alfred`); verified live `FLUX.3 Klein` (`:8193`), `TRELLIS.2 / Pixal3D` (`:8190`), `Wan2.2` (`:8188`), `ACE-Step` (`:7860`), and `kj-voice-server` (`:8460`) |
| `JOB-0005` | gameplay/sim | P0 | `completed` | `JOB-0001` | `DevilCore` | Pure C++20 `WorldGrid`, `Economy`, `RoomGraph`, `Creature`, `EncounterDirector`, `DeterministicRng`, `SaveSerializer` + tests |
| `JOB-0006` | orchestration | P0 | `completed` | `JOB-0001` | `data/` | JSON Schemas + machine-readable manifests (15×11 rooms, 8 resources, 8 creatures, research, encounters, campaign, assets) + validator |
| `JOB-0007` | narrative/cinematic | P0 | `completed` | `JOB-0006` | `cinematics/intro/` | 10-min screenplay, 40×15s shot manifest + schema + validator, continuity ledger, audio cue sheet, `intro_en.srt` |
| `JOB-0008` | environment | P1 | `reviewing` | `JOB-0004` | Alfred `FLUX.3` + `TRELLIS.2` | Generated & SHA-256 verified `ENV_LIMESTONE_WALL_MOD_01`, `ENV_BASALT_PILLAR_01`, `ENV_ORE_VEIN_01`, and `PROP_GATE_COLOSSUS_BRAZIER_01` concepts + PBR `.glb` meshes (`M:\DevilApproaches_Masters\`) |
| `JOB-0009` | character/rig | P1 | `reviewing` | `JOB-0004` | Alfred `FLUX.3` + `TRELLIS.2` | Generated & SHA-256 verified full-body A-pose concepts + PBR `.glb` meshes for `C02`–`C06` (`OVERSEER`, `COMMANDER`, `ARCHIVIST`, `ENVOY`, `DEVIL_GATE`) |
| `JOB-0010` | UE rendering & UI | P1 | `reviewing` | `JOB-0003` | `unreal/DevilApproaches/` | Imported all 9 Alfred `.glb` meshes via UE 5.9 Interchange (`0 errors, 0 warnings`), wired `ADungeonPlayerController` (WASD/Arrows pan, Q/E orbit, Scroll zoom, Left-Click dig/claim), placed hero tableau in Dungeon Heart chamber, and compiled cleanly in UE 5.9 (7.82s) |
| `JOB-0011` | gameplay/sim | P1 | `completed` | `JOB-0005` | `DevilCore` | Added hierarchical region pathfinding (`Pathfinder`), worker `JobScheduler`, and `PenSimulation` lifecycle + fuzz tests (all passing under `-Wall -Wextra -Werror`) |
| `JOB-0012` | audio | P2 | `blocked` | `JOB-0004` | Alfred Audio/TTS | Benchmark music/SFX/TTS models; produce gothic orchestral motif palette + C01–C06 voice auditions |
| `JOB-0013` | narrative/cinematic | P2 | `blocked` | `JOB-0008`, `JOB-0009`, `JOB-0012` | Alfred + UE5 Sequencer | Generate 40 low-cost preview keyframes & 600s timed animatic for narrative approval before 4K renders |
| `JOB-0014` | build/QA | P2 | `blocked` | `JOB-0003`, `JOB-0010` | Gauntlet / CI | Automated packaged-build scenario: new campaign → intro skip → dig → claim → room 0–10 → raid → save/load |
| `JOB-0015` | orchestration | P2 | `blocked` | `JOB-0004` | Friday Dashboard | Wire phone-accessible production dashboard to live Alfred job queue (status, previews, retries, pause/cancel) |
