# Agentic Production Backlog

States: `queued` | `blocked` | `running` | `reviewing` | `retryable` | `failed` | `completed` | `accepted`  
(Note: `completed` ≠ `accepted`.)

| Job ID | Workstream | Priority | Status | Dependencies | Owner / Target | Description |
|---|---|---|---|---|---|---|
| `JOB-0001` | build/QA | P0 | `completed` | — | Repo | Merge all 11 remote branches into `main`, repair mock headers & `run_tests.sh`, pass 6/6 legacy tests |
| `JOB-0002` | build/QA | P0 | `blocked` | User auth | Host / GitHub | Push `main` and delete 11 merged remote branches on GitHub |
| `JOB-0003` | build/QA | P0 | `blocked` | User install | Host Windows | Repair/install complete Windows UE 5.7 on `M:\UNREAL-ENGINE\UE_5.7` |
| `JOB-0004` | orchestration | P0 | `blocked` | User config | Alfred / Friday | Register real Alfred/Friday endpoints, GPU lease API, model inventory, shared storage path & quotas |
| `JOB-0005` | gameplay/sim | P0 | `completed` | `JOB-0001` | `DevilCore` | Pure C++20 `WorldGrid`, `Economy`, `RoomGraph`, `Creature`, `EncounterDirector`, `DeterministicRng`, `SaveSerializer` + tests |
| `JOB-0006` | orchestration | P0 | `completed` | `JOB-0001` | `data/` | JSON Schemas + machine-readable manifests (15×11 rooms, 8 resources, 8 creatures, research, encounters, campaign, assets) + validator |
| `JOB-0007` | narrative/cinematic | P0 | `completed` | `JOB-0006` | `cinematics/intro/` | 10-min screenplay, 40×15s shot manifest + schema + validator, continuity ledger, audio cue sheet, `intro_en.srt` |
| `JOB-0008` | environment | P1 | `blocked` | `JOB-0004` | Alfred + Blender 5.3 + RealityScan 2.2 | Benchmark image-to-3D vs multi-view photogrammetry on 1 limestone wall + 1 basalt pillar + 1 ore vein |
| `JOB-0009` | character/rig | P1 | `blocked` | `JOB-0004` | Alfred + Blender 5.3 | Generate canonical turnaround sheets & 3D master for Worker caste (`C04`) + Veteran Commander (`C02`) |
| `JOB-0010` | UE rendering & UI | P1 | `blocked` | `JOB-0003` | `unreal/DevilApproaches/` | Compile UE 5.7 project, verify `ChunkVisualBuilder`, cutaway strategy camera, HUD prototype |
| `JOB-0011` | gameplay/sim | P1 | `queued` | `JOB-0005` | `DevilCore` | Add hierarchical region pathfinding (cluster A*), worker job scheduler, animal pen lifecycle simulation + fuzz tests |
| `JOB-0012` | audio | P2 | `blocked` | `JOB-0004` | Alfred Audio/TTS | Benchmark music/SFX/TTS models; produce gothic orchestral motif palette + C01–C06 voice auditions |
| `JOB-0013` | narrative/cinematic | P2 | `blocked` | `JOB-0008`, `JOB-0009`, `JOB-0012` | Alfred + UE5 Sequencer | Generate 40 low-cost preview keyframes & 600s timed animatic for narrative approval before 4K renders |
| `JOB-0014` | build/QA | P2 | `blocked` | `JOB-0003`, `JOB-0010` | Gauntlet / CI | Automated packaged-build scenario: new campaign → intro skip → dig → claim → room 0–10 → raid → save/load |
| `JOB-0015` | orchestration | P2 | `blocked` | `JOB-0004` | Friday Dashboard | Wire phone-accessible production dashboard to live Alfred job queue (status, previews, retries, pause/cancel) |
