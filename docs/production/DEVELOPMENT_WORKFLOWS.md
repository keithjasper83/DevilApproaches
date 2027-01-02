# Devil Approaches development workflows

Run these commands from the repository root in Windows PowerShell. `tools/devil.py --help` lists each operation. Windows Python 3.11 or later runs the development commands. The symbol index uses Python 3.13 and the parser packages listed in the [source map](SOURCE_MAP.md). UE 5.9 is selected from the local install or `DEVIL_UE_ROOT`. The pure C++ suite uses WSL.

| Request | Skill | Direct action |
| --- | --- | --- |
| Finish an in-engine visual pass | `/devil-visual-finish` | Follow [Visual Finish](VISUAL_FINISH.md). Launch the review profile and capture matching before and after views. |
| Change a simulation rule, room, unit, job, or input | `/devil-gameplay` | Open its owner in the [source map](SOURCE_MAP.md), change the narrow behavior, run core or input coverage, then a fresh playthrough if the loop is affected. |
| Verify a build or investigate a crash | `/devil-qa` | Use a named native suite or the crash command. Each fresh run has a separate log and save directory. |
| Import or validate approved assets | `/devil-assets` | Validate the content and use the existing importer for the affected asset family. Remote generation uses the existing batch tools and reviewed recipes. |
| Upgrade procedural Gothic meshes, kits, or 2D PBR/UI generators | `gothic-graphics` ([gothic-graphics.md](../../.agents/agents/gothic-graphics.md)) | Run headless Blender 5.3+ (`generate_gallery_sanctum.py` and `generate_gothic_assets.py -- --meshes-only` with `--python-exit-code 1`), verify dais clearances and `gallery_lighting_hooks.json`, then re-import via UE 5.9. |
| Make a Windows package | `/devil-release` | Run the local gates and package to a new archive directory. Smoke-test the packaged executable before reporting it as verified. |

## Build, run and capture

```powershell
python tools/devil.py preflight
python tools/devil.py check quick
python tools/devil.py build
python tools/devil.py launch --profile review
python tools/devil.py capture chamber-before
# After the specific visual edit and a clean rebuild, launch the same review profile.
python tools/devil.py capture chamber-after
python tools/devil.py record heart-pulse --seconds 5
```

The review profile is 2560 × 1440 fullscreen. The input profile is 1600 × 900 windowed. A launch waits for the live HUD and prints its run ID. Run records, saves, and evidence are under `%LOCALAPPDATA%\DevilApproaches\DevRuns`. Use `--run <id>` to target a specific run. Capture and native input checks require that game to be in the foreground. Use the matching camera and cursor position for visual comparisons. Recording uses Pillow and creates a silent animated WebP. Close a toolkit run with `python tools/devil.py stop --run <id>` before rebuilding in place. Do not run click-driven suites concurrently.

## Gameplay and native checks

```powershell
python tools/devil.py check core
python tools/devil.py launch --profile input --verify playthrough
```

The playthrough uses the player controls to place an Animal Pen and Treasury, recruit, dig, survive three manually triggered raids, reach Victory, restart, then load its isolated save. It captures the checkpoint and Victory screen. It uses the Development API for inspection and time control. It requires a fresh run and covers the current starter chamber. Native suite results are recorded as JSON alongside the captures.

Use separate fresh input runs as needed for `verify sidebar`, `verify eyes` and `verify display --native-size 2560 1440 --monitor-switch`. Run `verify terrain` at the resolution under review. Without `--monitor-switch` the display suite can run on one monitor. Only supply a native size the monitor advertises.

## Crash triage

```powershell
python tools/devil.py status
python tools/devil.py crash
python tools/devil.py crash --run <id>
python tools/devil.py crash --saved C:\path\to\Saved
```

Compare report and game log timestamps. A newer interrupted session can be separate from an older open crash reporter. Attach the matching crash context, log path, and reproduction when available. A log ending without a fatal line or orderly shutdown leaves the cause open.

## Data, assets and packaging

```powershell
python tools/devil.py check content
python tools/devil.py import-assets heart
python tools/devil.py check all
python tools/devil.py package --archive M:\DevilApproaches_Build\VisualReview-01
py -3.13 tools/devil.py index --compile-db
```

`check all` runs static, core, and content checks. It does not launch a live game. `import-assets` previews the command for the selected `heart`, `rigs`, or `sfx` importer. Add `--apply` for an authorized Content update. Packaging starts the Unreal build, cook and archive pipeline for Win64 Development. Verify the resulting executable separately. Index refresh reads project source locally and can also generate the machine-specific Unreal compilation database.
