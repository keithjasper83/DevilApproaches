# Devil Approaches — First Playable Release

For the locally verified Windows Development build, see [Visual Finish](VISUAL_FINISH.md). The archive location and commands below describe the packaging gate. The Development playthrough did not verify a packaged release.

## Packaged Build Location
- **Output directory:** `M:\DevilApproaches_Build\FirstPlayable`
- **Packaging script:** [package_windows.bat](file:///c:/Dev/DevilApproaches/tools/package_windows.bat)
- **Target configuration:** UE 5.9 `Win64 Development` (`-build -cook -stage -pak -archive -unattended -utf8output -nocompileeditor`)

## Offline Verification Steps
1. Run the automated QA gate before and/or after packaging:
   ```powershell
   python tools/run_first_playable_qa.py
   ```
   Verify all checks pass (`exit 0`) and inspect the structured report at:
   `unreal/DevilApproaches/Saved/QA/first_playable_qa_report.json`
2. Build and archive the Windows x64 package (offline, no inference services required at runtime):
   ```powershell
   tools\package_windows.bat
   ```
3. Launch the archived executable from `M:\DevilApproaches_Build\FirstPlayable\Windows\` with network disconnected.
4. Confirm in-game:
   - Dungeon Heart chamber renders with post-process filmic contrast, mist, and flickering ember brazier lights.
   - Digging, room placement, unit hiring, `[B]` test raid, Victory/Defeat transitions, `[Enter]` restart, and `[F5]`/`[F9]` Quick Save/Load all function without errors.
   - Audio cues play cleanly and music states transition (`Calm` / `Combat` / `Victory` / `Defeat`).
   - Held asset `CHR_C06_DEVIL_GATE_MASTER` is excluded from active import/runtime.

## Controls

| Input | Action |
|---|---|
| `WASD` / `Arrow Keys` | Pan camera |
| `Q` / `E` | Rotate camera yaw |
| `Mouse Wheel` | Zoom camera in / out |
| `Left Click` | Apply active tool to hovered tile |
| `1` | Tool: Dig / Claim |
| `2` | Tool: Treasury (50G, 20S) |
| `3` | Tool: Lair (40G, 20S) |
| `4` | Tool: Animal Pen (60G, 25S) |
| `5` | Tool: Training Chamber (80G, 30S) |
| `6` | Tool: Archive (100G, 35S) |
| `R` | Hire Delver |
| `T` | Hire Ironclad Brute |
| `B` | Trigger test raid (combat & Heart defense test) |
| `Enter` | Restart campaign from Victory / Defeat screen |
| `Space` | Pause / Resume simulation |
| `-` / `=` | Decrease / Increase simulation speed |
| HUD Save / Load | Save or restore `Saved/DevilApproaches_QuickSave.bin` |
| `F5` / `F9` | Save/load shortcuts. Prefer HUD buttons in Development because Unreal also binds F5 to shader-complexity view. |
| `O` | Options and display controls |
| Shift + left-click, then Eyes | Select an owned creature and enter first-person control. WASD moves, mouse looks, Esc returns to RTS. |

## Performance Target
- **First-draft target:** `>= 30 FPS @ 1440p` (Win64 Development build, offline, single-player simulation at 20 Hz tick).

## Provenance Note
- `CHR_C06_DEVIL_GATE_MASTER` remains **held** per provenance review and is explicitly excluded from the active import list in [ue5_import_alfred_glbs.py](file:///c:/Dev/DevilApproaches/tools/ue5_import_alfred_glbs.py).
- Cleared playable character masters for this slice: `C02` (Commander), `C03` (Archivist), `C04` (Overseer), `C05` (Envoy).

## Deferred Post-Slice Backlog
- Final 15 rooms × levels 0–10 distinct visual upgrade tiers (165 states).
- ACE-Step orchestral music masters (8 states) & Kokoro 82M VO pilot renders (`C02`–`C05`).
- 10-minute UHD opening cinematic render (`600.0 s` / `14,400 frames` @ `24 fps`) & Sequencer integration.
- Full key remapping, accessibility sliders, subtitles, and mature-content toggle UI.
- 2-hour headless soak, 256×256 stress profiling (100→500 creatures), and 1080p 60 fps / 4K Shipping benchmarks.
- Provenance resolution / replacement for `CHR_C06_DEVIL_GATE_MASTER`.
