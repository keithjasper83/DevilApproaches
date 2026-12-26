# Devil Approaches

Original adult dark gothic single-player underground kingdom management and real-time strategy game transitioning from the legacy C++/SFML 2.5.1 prototype to **Unreal Engine 5.7**.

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

- `docs/production/` — Master implementation status, migration record, UE 5.7 architecture, GDD, economy/balance, art bible, story bible, test plan, release checklist, ADRs, backlog.
- `data/schemas/` & `data/manifests/` — Versioned JSON Schemas and machine-readable game/asset/provider manifests.
- `cinematics/intro/` — Complete 600-second opening film screenplay, 40-shot standalone prompt manifest, schema, continuity ledger, audio cue sheet, and `intro_en.srt`.
- `unreal/DevilApproaches/` — UE 5.7 `.uproject`, config, `DevilCore` pure C++20 simulation module, `DevilApproaches` presentation stub, and test suite.
- `tools/` — Deterministic manifest/cinematic generators, validators, Blender 5.3 prep script, and test runners.
- Root `*.cpp`/`*.h`/`SFML/`/`tests/` — Merged legacy C++/SFML prototype preserved intact for behavioral comparison.

See [`docs/production/MASTER_IMPLEMENTATION.md`](docs/production/MASTER_IMPLEMENTATION.md) for current blockers (full Windows UE 5.7 installation and live Alfred/Friday service endpoints).
