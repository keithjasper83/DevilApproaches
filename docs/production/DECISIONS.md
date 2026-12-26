# Architecture & Production Decisions Log

| ID | Date | Status | Decision | Rationale & Alternatives Considered |
|---|---|---|---|---|
| ADR-001 | 2026-12-26 | Accepted | Merge all 11 legacy branches locally into `main`, tag pre-merge `8738f46` | Honors user instruction to merge all branches destructively before UE transition while preserving rollback locally. Remote branch deletion deferred until GitHub auth is verified. |
| ADR-002 | 2026-12-26 | Accepted | Target **Unreal Engine 5.7** (do not assume UE 5.9) | `M:\UNREAL-ENGINE\UE_5.7` is the only version referenced on host. Current install lacks Windows `Engine\Build` and `UnrealEditor.exe`; must be repaired via Epic Games Launcher. |
| ADR-003 | 2026-12-26 | Accepted | Isolate pure C++20 `DevilCore` library from UE5 headers | Enables immediate compilation, unit tests, 100-seed generation checks, fuzz tests, and legacy-equivalence verification on Linux/CI without requiring a live UE editor. |
| ADR-004 | 2026-12-26 | Accepted | Keep legacy SFML prototype intact at repo root | Allows reproducible legacy-vs-new behavioral comparison (`run_tests.sh` 6/6 passing) while keeping UE5 cleanly isolated under `unreal/DevilApproaches/`. |
| ADR-005 | 2026-12-26 | Accepted | Fixed-point integers (milli-units, `int64_t`) for economy & reserves | Eliminates floating-point drift, rounding exploits, negative balances, and save/load precision loss. |
| ADR-006 | 2026-12-26 | Accepted | Merge policy: retain **lower room level** when merging incompatible-level rooms | Prevents free-upgrade exploits where a player expands a level 0 room by touching a single tile of a level 10 room. Player pays exact delta to equalize. |
| ADR-007 | 2026-12-26 | Accepted | Stage uploaded visual direction image as **reference only** | `docs/production/references/visual_direction_gate_colossus.jpg` informs `ART_BIBLE.md` mood, scale, iron portcullis, chains, and ember lighting; never imported as a shipped asset. |
| ADR-008 | 2026-12-26 | Proposed (Awaiting Approval) | Use `M:\` (960 GiB free) for UE 5.7 install & heavyweight master media storage | `C:\` has 271 GiB free; a full UE 5.7 + DDC + 4K cinematic masters will exhaust `C:\`. |
| ADR-009 | 2026-12-26 | Proposed (Awaiting Approval) | Canonical proper names for C01–C06, factions, and biomes | See `STORY_BIBLE.md` (3 options each) before locking voice scripts and shot manifests. |
| ADR-010 | 2026-12-26 | Blocked | Alfred / Friday scheduler & inference provider routing | Live endpoints, credentials, and model inventory are not present in this session. Benchmark candidate local vs approved cloud routes once connected. |
| ADR-011 | 2026-12-26 | Accepted | Exact 600s cinematic editorial spec: 40 × 15s shots, 14,400 frames @ 24 fps, UHD 3840×2160 delivery | Keeps native generation resolution metadata separate from upscale/interpolation provenance. Master carries zero burned-in captions; `.srt` kept separate. |
