# Devil Approaches

Original adult dark gothic single-player underground kingdom management and real-time strategy game transitioning from the legacy C++/SFML 2.5.1 prototype to **Unreal Engine 5.9**.

## Current Windows playable build

Use [Development Workflows](docs/production/DEVELOPMENT_WORKFLOWS.md) for repeatable builds, isolated game launches, native playthroughs, captures, crash triage, asset checks, and packaging. Start with `python tools/devil.py --help`.

Start with [Visual Finish](docs/production/VISUAL_FINISH.md) for the Windows build and launch commands, verified gameplay baseline, and ordered visual passes. The [source map](docs/production/SOURCE_MAP.md) links the active Unreal code, native tests, and searchable symbol index. Antigravity discovers [AGENTS.md](AGENTS.md) and the workspace `/devil-visual-finish` skill.

## Quick Start & Verification (Current Host)

- **Legacy SFML Regression Suite (6/6 passing):**
  ```bash
  bash run_tests.sh
  ```
- **Engine-Independent `DevilCore` C++20 Simulation Tests (`-Wall -Wextra -Werror`):**
  ```bash
  bash tools/run_core_tests.sh
  ```
- **Data Manifest Validator (15 rooms × levels 0–10, 8 resources, 11 species, acyclic research DAG):**
  ```bash
  python3 tools/validate_manifests.py
  ```
- **10-Minute Opening Cinematic Validator (40 × 15s shots, 14,400 frames @ 24 fps):**
  ```bash
  python3 tools/validate_cinematic.py
  ```

## Project Layout

- `docs/production/` — Master implementation status, migration record, UE 5.9 architecture, GDD, economy/balance, art bible, story bible, test plan, release checklist, ADRs, backlog.
- `data/schemas/` & `data/manifests/` — Versioned JSON Schemas and machine-readable game/asset/provider manifests.
- `cinematics/intro/` — Complete 600-second opening film screenplay, 40-shot standalone prompt manifest, schema, continuity ledger, audio cue sheet, and `intro_en.srt`.
- `unreal/DevilApproaches/` — Active UE 5.9 game, Slate HUD, and `DevilCore` C++20 simulation and tests.
- `tools/` — Deterministic manifest/cinematic generators, validators, Blender 5.3 prep script, and test runners.
- Root `*.cpp`/`*.h`/`SFML/`/`tests/` — Merged legacy C++/SFML prototype preserved intact for behavioral comparison.

See the [implementation ledger](docs/production/MASTER_IMPLEMENTATION.md) for production history and the [test plan](docs/production/TEST_PLAN.md) for release gates.
