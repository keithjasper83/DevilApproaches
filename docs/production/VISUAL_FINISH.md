# Devil Approaches visual finish handoff

## Start here

Work in the Unreal 5.9 project at `C:\Dev\DevilApproaches\unreal\DevilApproaches\DevilApproaches.uproject`. Start with **Pass 1**, using a single **2560 × 1440** review viewport. These priorities are set. Use the [source map](SOURCE_MAP.md) to open the relevant files and capture the current game before making changes.

- [Approved HUD direction](../design/assets/hud_reference/HUD_Full_Reference.png) is the full reference supplied for UI appearance. The environment in that image is visual direction, separate from the live map and camera.
- [Live starting chamber](references/deephold-playable-baseline.png) and [live Victory screen](references/deephold-playable-victory.png) show the December 26 Development playtest at 1600 × 900. Use a fresh 2560 × 1440 capture for the next comparison.
- The approved layout has a fixed, legend-free minimap under the title, FPS beside it, a right-side three-column crew list with continuous scrolling, and a creature card under the minimap. Retain the approved art, button functionality, breakout animation, and existing sidebar behavior.

## Runtime baseline

On 2026-12-26 UTC the current Windows Development playtest dug and claimed tiles, built an Animal Pen and Treasury, recruited an Ironclad, repelled three player-triggered test raids, and reached Victory with 5/6 crew and 1,000 Heart HP. The on-screen Save and Load buttons restored the checkpoint. Restart restored the initial campaign. All DevilCore tests passed. Earlier native checks verified Eyes entry, WASD, mouse look and Escape, and switching between two H27T27 displays at their 2560 × 1440 native resolution, including rollback and saved selection on relaunch.

The first scheduled raid starts at eight minutes of sim time. The live Victory test used the test-raid control. Natural-wave balance, a packaged Windows release, and an extended stable session remain unverified. A later test session last logged activity at 17:33:25 UTC without a corresponding crash report or shutdown record. The 16:32 UTC Slate glossary crash was a separate event, reproduced and addressed by reserving the card arrays before binding brush pointers. Later scrolled glossary checks passed.

F5 in Development both saves and invokes Unreal’s shader-complexity view. The floor turns flat green and displays a complexity scale. F3 restores Lit. Use the HUD Save and Load buttons during visual capture.

The separate flashing tile patches were traced to the default Unreal Open World template landscape intersecting the procedural floor. A same-build A/B launch at 2560 × 1440 removed the patches and revealed the stone and blood channels when using the empty Entry map. [Floor comparison](references/deephold-floor-map-comparison.png). `DefaultEngine.ini` now sets Entry for game and editor startup. Preserve an empty startup map while the dungeon is built in `ADevilApproachesGameMode::BeginPlay`.

## Pass 1 — Heart chamber and floor

1. Capture the starting room in Lit with a fixed camera at 2560 × 1440. Record the floor with the cursor over UI, over a floor tile, and over an exposed wall face. Pause the sim and compare an idle tile with a queued tile. Use `GET /api/state` → `hoveredTile` and `jobs` to correlate the visible marker. `UpdateHoverReticle` draws the outline and wall faces. `SyncQueuedJobHighlights` draws corner markers. `RebuildChunk` chooses the actual floor.
2. Start from the corrected map. Preserve one floor slab per tile. Keep the floor hover faint and extend the muted wall selection down the visible faces. Preserve intended dig-order feedback.
3. Bring the existing stone, Heart dais, torches, and light together at normal RTS zoom. The Heart should visibly pump and softly pulse, with liquid moving into the immediately surrounding tiles. Preserve the sculpted Heart, the camera, grid and gameplay. Check the floor in Eyes view as well.
4. Show matched before/after captures and a short in-engine clip of the Heart, light, and wall hover. Stop for visual review before Pass 2.

## Passes 2–4

| Pass | Work and review evidence |
| --- | --- |
| 2. Creatures, rooms and raids | Improve creature material readability and silhouettes using existing rigged actors. Check idle, walk, dig, haul and combat transitions, plus room and raid feedback. Check the same scene from Eyes. Capture representative motion in the live game. |
| 3. HUD and screens | Polish the existing blood drips, pumping Heart health bar, occasional gold glimmer, portrait motion, tooltips, readability, Options, roster and outcomes. Keep equal frames, protruding effects and a continuous scroll list. Check the approved reference against the live composition. |
| 4. Integrated review | From a fresh run, dig and claim, build two rooms, recruit, survive three test raids, win, save/load and restart. Recheck Eyes, monitor selection, and 2560 × 1440. Review any secondary resolution separately. Record build path, exact checks, and remaining defects. |

Keep mechanics, balance, campaign scope, approved artwork, other workstreams, and asset provenance boundaries intact throughout.

## Run commands

From the repository root on Windows with UE 5.9 installed:

```powershell
$ue = 'C:\Users\Keith\Epic Games\UE_5.9'
$project = (Resolve-Path 'unreal/DevilApproaches/DevilApproaches.uproject').Path
& "$ue\Engine\Build\BatchFiles\Build.bat" DevilApproachesEditor Win64 Development "-Project=$project" -WaitMutex -FromMsBuild
& "$ue\Engine\Binaries\Win64\UnrealEditor.exe" $project -game -fullscreen -ResX=2560 -ResY=1440 -DevilApiPort=18785 "-UserDir=$env:TEMP\DevilApproaches-VisualReview"
```

Use an isolated `-UserDir` and an unused loopback port when checking saves or display settings. The native click tests have their own baseline at 1600 × 900 windowed, listed in [Test Plan](TEST_PLAN.md). The game starts with four crew at capacity. Build an Animal Pen on empty floor to raise the cap before recruiting. Use Space to resume, B for a test raid, and Enter on Victory or Defeat to restart.
