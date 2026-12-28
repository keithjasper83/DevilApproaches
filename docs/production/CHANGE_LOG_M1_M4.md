# Devil Approaches — Master Implementation Change Log (M0–M4)

**Target:** Unreal Engine 5.9 (`unreal/DevilApproaches/DevilApproaches.uproject`, `DevilApproachesEditor Win64 Development`) + `DevilCore` (C++20)
**Provenance Holds Maintained:** `CHR_C06_DEVIL_GATE_MASTER` and `CIN_INTRO_S39_KF` remain strictly excluded.

---

## Milestone 0 — `/learn` Guardrail Rule (R1)
- **`.agents/rules/rig_and_perf_guardrails.md` (created):**
  - **Blender FBX Export NLA Isolation & Full-Rig Keying:** Keep NLA tracks muted (`track.mute = True`) during `bake_anim_use_all_actions=True` and `bake_anim_use_nla_strips=False`, call `reset_pose(arm_obj)` before `export_scene.fbx`, key all 23 armature bones across every non-Death action, clear the target character folder before UE 5.9 Interchange re-import so stale `AnimSequence` tracks are not retained, and validate `head.z > pelvis.z` across every sampled frame of every non-Death clip.
  - **Point-Light Shadow Budget (2560 × 1440):** Keep at most one primary volumetric shadow-casting point light (`HeartLight`) paired with an angled directional light shaft, and keep all secondary brazier, wall-lantern, and hand-lantern lights non-shadow-casting (`SetCastShadows(false)`, `SetCastVolumetricShadow(false)`).

---

## Milestone 1A — Rig/Idle Re-Bake, All-Frame Validation & `M_Floor_Claimed` Rebuild (R2.1, R2.4)
- **`tools/blender_prepare_rig.py`:**
  - Updated `key_pose()` (`key_all_bones=True` default) to explicitly key `root` loc+rot, `pelvis` loc+rot, and all 23 armature bones across every action (`Idle`, `Walk`, `Dig`, `Attack`, `HitReact`, `Death`, `Celebrate`, `Annoyed`), eliminating alphabetical action-bleed from `Death` (`pelvis` `-86 deg`).
  - Replaced `idle_fn` (60 frames @ 30 FPS) with a grounded upright pose (`pelvis` rot `(0,0,0)` on every frame, subtle breathing `pelvis_loc.z` in `[-0.008m, +0.008m]`), arms crossed across chest (`upperarm_{l,r}`, `lowerarm_{l,r}`, `hand_{l,r}`), and an occasional subtle right foot-tap (`foot_r`, `ball_r` across frames `36..54`).
  - Removed the pre-export NLA unmute loop so all NLA tracks remain `track.mute = True` during `export_scene.fbx(..., bake_anim_use_all_actions=True, bake_anim_use_nla_strips=False)` and called `reset_pose(arm_obj)` prior to export.
  - Re-baked `CHR_C02_COMMANDER_MASTER` (`--profile brute`, 1.950m) and `CHR_C03_ARCHIVIST_MASTER`, `CHR_C04_OVERSEER_MASTER`, `CHR_C05_ENVOY_MASTER` (`--profile humanoid`, 1.820m) via Blender 5.3.1 to `M:\DevilApproaches_Masters\rigged\`.
- **`tools/ue5_import_rigged_fbx.py`:**
  - Cleared each character's destination folder (`/Game/DevilApproaches/Characters/<ID>`) prior to `import_asset_tasks()` so UE 5.9 Interchange cleanly replaces all `AnimSequence` tracks.
  - Upgraded `validate_character_folder()` to validate `head.z > pelvis.z` across **all** sampled frames (`0..num_frames-1`) of all 7 non-Death clips (`Idle`, `Walk`, `Dig`, `Attack`, `HitReact`, `Celebrate`, `Annoyed`), plus `Idle` minimum `head.z - pelvis.z >= 30.0 cm`.
  - Executed UE 5.9 `UnrealEditor-Cmd.exe` re-import: **1,012 total frames validated (253 frames per character × 4 characters: C02 min `Idle` delta `71.13 cm`, C03/C04/C05 min `Idle` delta `66.39 cm`), 0 failures, 0 errors.**
- **`tools/ue5_import_heart_materials.py`:**
  - Rebuilt `M_Floor_Claimed` (`158` expressions, `ISM=True`, `Nanite=True`) with 4 stone flagstone quadrants, subtle per-quadrant stone tone variation from `T_Floor_Claimed_D`, beveled UV mortar seams (`SmoothStep` groove mask), and a centered, muted, non-glowing matte `OwnerColor` inset diamond (`roughness ~0.82`, `metallic ~0.04`, zero emissive on diamond), blended cleanly with radial blood channels relative to `MPC_DungeonHeart.HeartWorldXY`.
  - Executed UE 5.9 `UnrealEditor-Cmd.exe` with `-AllowCommandletRendering`: compiled and saved `MPC_DungeonHeart`, `M_BloodChannel_Flow` (63 exprs), `M_Floor_HeartChannel` (107 exprs), `M_Floor_Claimed` (158 exprs), and `ENV_HEART_SHRINE_DAIS` with **0 errors, 0 warnings**.


---

## Milestone 1B — UE Visuals, Lighting & Medallions (R2.2–R2.5)
- *Verification:* `python tools/devil.py check quick` (`tests/test_unified_overhaul_acceptance.py --static`) **10/10 PASS**.
- **`unreal/DevilApproaches/Source/DevilApproaches/Private/UI/SDevilUnitMedallion.cpp`:**
  - Collapsed `BreakoutImage` / `M_UI_MedallionMotion` and disabled `bAnimateInnerScale` / `Breath` pulse so all 15 crew portrait boxes remain static and uniform except for the centered portrait image.
- **`unreal/DevilApproaches/Source/DevilApproaches/Public/DungeonPlayerController.h` & `Private/DungeonPlayerController.cpp`:**
  - Attached an emissive hand lantern and non-shadow-casting Channel-0 warm `UPointLightComponent` to `hand_r` on spawned Delver actors, with visibility synchronized across held, possessed, and dead states.
- **`unreal/DevilApproaches/Source/DevilApproaches/Public/ChunkVisualBuilder.h` & `Private/ChunkVisualBuilder.cpp`:**
  - Removed floating `ClaimedDiamond*` cubes and `WallWashInstances` cubes; bound `FloorClaimedDyn` (`OwnerColor`) to claimed floor and room slabs.
  - Fixed `StaleChunks` cleanup for `BedrockInstances` and `GoldSeamInstances`.
  - Added pooled non-shadow-casting warm wall-lantern `APointLight`s (`kMaxWallLanternLights=28`) on every-4th exposed walls with `EndPlay` and `bFullRebuild` cleanup.
- **`unreal/DevilApproaches/Source/DevilApproaches/Private/DevilApproachesGameMode.cpp` & `tests/test_unified_overhaul_acceptance.py`:**
  - Disabled cubemap shadow casting on secondary `BrazierLights`, retained `HeartLight` as the single volumetric shadow-casting point light paired with an angled directional volumetric shaft and `ExponentialHeightFog` volumetric mist, and updated `static.gamemode_shadow_guards`.

---

## Milestone 2A — `DevilCore` Economy, Food/Supply, Heart Queue, Hauling, Wall Levels 0..10 & Save v4 (R3.1–R3.5)
- *Verification:* `bash tools/run_core_tests.sh` **29/29 PASS** under `-Wall -Wextra -Werror`.
- **`unreal/DevilApproaches/Source/DevilCore/Private/Economy.cpp`:**
  - Set Dungeon Heart base capacities to `1000 Gold / 1000 Stone / 1000 Ore / 400 Wood`, expanded dynamically by Treasury and Stockpile rooms in `CampaignSim::recalculateStorageCapacities()`.
- **`unreal/DevilApproaches/Source/DevilCore/Public/RosterUtils.hpp`, `Private/RosterUtils.cpp`, `Public/CampaignSim.hpp` & `Private/CampaignSim.cpp`:**
  - Implemented per-class Food/min consumption using a double-precision float accumulator, separate Heart+Pen Supply Cap, recruitment gating (`canQueueUnitSpawn`), food runway accessors, and FIFO Heart spawn queue (`SpawnQueueEntry`, `10s` Delver .. `35s` Pyre Executioner).
- **`unreal/DevilApproaches/Source/DevilCore/Public/JobScheduler.hpp` & `CampaignSim.hpp/.cpp`:**
  - Implemented 2-phase physical `Haul` -> `Deposit` using `workerCarryGold_` with carry conservation on `Dig` preemption, pickup, possession, death, and desertion.
- **`unreal/DevilApproaches/Source/DevilCore/Public/WorldGrid.hpp`, `Private/WorldGrid.cpp`, `Public/SaveSerializer.hpp`, `Private/SaveSerializer.cpp` & `docs/production/WALL_STAGES_1_TO_10.md`:**
  - Added `CellState::wallLevel` (`0..10`), `upgradeWallTile`, Pass-2 wall upgrade progression, and `SaveBlob` v4 with full v2/v3 backward compatibility (preserving serialized v2/v3 capacities).
- **`unreal/DevilApproaches/Source/DevilCore/Tests/DevilCoreTests.cpp`:**
  - Updated v3, `kCellBytes`, and haul assertions and added 5 new test suites (**29/29 PASS**).


---

## Milestone 2B — UE Gameplay, 10-Stage Walls, HUD & Live Driver Hooks (R3.1–R3.5)
- *Verification:* `python tools/devil.py check quick` (`tests/test_unified_overhaul_acceptance.py --static`) **10/10 PASS**.
- **`unreal/DevilApproaches/Source/DevilApproaches/Public/DungeonSimSubsystem.h` & `Private/DungeonSimSubsystem.cpp`:**
  - Exposed resource caps (`GetGoldCap`, `GetStoneCap`, `GetOreCap`, `GetTimberCap`, `GetFoodCap`), `GetFoodConsumptionPerMin`, `GetFoodRunwaySeconds`, `GetQueuedSpawnCount`, `GetSpawnQueue`, `CanQueueUnitSpawn`, `EnqueueUnitSpawn`, `GetWorkerCarryGold`, `ConsumeRecentlyEmergedIds`, `QueueWallUpgrade`, `BuildRoomWithCost`, and `GetFortifiedWallsMaxLevel`.
- **`unreal/DevilApproaches/Source/DevilApproaches/Public/ChunkVisualBuilder.h` & `Private/ChunkVisualBuilder.cpp`:**
  - Added `RoomStockpileInstances` and Stockpile room light color.
  - Implemented 10-stage 3-tier wall HISMs (`FortifiedTier1Instances` Lv 1–3, `FortifiedTier2Instances` Lv 4–7, `FortifiedTier3Instances` Lv 8–10, `FortifiedTrimInstances`, `FortifiedCrownInstances`) with per-level scale/finish steps and PBR materials.
- **`unreal/DevilApproaches/Source/DevilApproaches/Public/DungeonPlayerController.h` & `Private/DungeonPlayerController.cpp`:**
  - Added `EBuildTool::Stockpile` (hotkey `7`), routed `HireCreature` through `EnqueueUnitSpawn`, added Heart emergence animation (`0.60s` rise + `Celebrate` + cleared `SFX_CLAIM_CHIME_01`), added `(Reserve: %d)` and `(Wall Lv.%d)` hover telemetry, and attached physical gold carry mesh to `hand_l` for `workerCarryGold`.
- **`unreal/DevilApproaches/Source/DevilApproaches/*/UI/DevilUnitCatalog.*`, `SDevilTopBar.*`, `SDevilCommandSidebar.*`, `SDevilApproachesRootWidget.*`, `DevilApproachesHUD.*`:**
  - Added Food consumption/runway and Heart spawn queue/progress inside existing HUD bounds (preserving `1600x900` rect invariants), recruitment gating & tooltips, `Stockpile` Glossary/tool wiring, and `NewGameButton` rect telemetry.
- **`unreal/DevilApproaches/Source/DevilApproaches/Private/DebugRuntimeApiSubsystem.cpp`:**
  - Exposed `menuFlowPhase`, `queuedCrewCount`, `spawnQueue`, `fortifiedWallsMaxLevel`, resource caps/food metrics, `uiLayout.newGameRect`, and `menu start|continue`, `build`, `hire`, `upgrade_wall` commands.

---

## Milestone 3 — Automated Playthrough Test AI (R4)
- *Verification:* Stage A verified across **100 missions + 10 bosses**.
- **`tools/playthrough_soak_harness.cpp`:**
  - Pure C++20 `DevilCore` campaign soak binary running Missions 1..100 and all 10 bosses (including Mission 10 `boss_bellback` and Mission 100 `boss_hollow_sovereign`) with tactical AI at `4x` speed.
- **`tools/playthrough_ai_bot.py`:**
  - Orchestrates Stage A headless soak + Stage B live UE menu-to-gameplay driver, emitting `PLAYTHROUGH_AI_REPORT.json` & `.md`.
- **`tests/test_deephold_playthrough.py`:**
  - Updated Ironclad hire test to wait at `speed 4` for Heart spawn queue completion.

---

## Milestone 4 — Runtime API, Launcher & Gate 1/2 Repairs
- **`unreal/DevilApproaches/Source/DevilApproaches/Private/DebugRuntimeApiSubsystem.cpp`:**
  - Declared `extern ENGINE_API float GAverageFPS;` and exposed `"averageFps"` (rounded to 2 decimal places) at top-level in `BuildStateJsonObject()`.
  - Added `"save"` and `"load"` commands (and listed them in `help`), invoking `PC->QuickSave()` and `PC->QuickLoad()` + `SyncWorldVisualsAfterCommand()`.
- **`tools/devil.py`:**
  - Added `post_command()` helper and updated `launch()` to send `menu start` when `state.get("menuFlowPhase") == "MainMenu"` and wait until `menuFlowPhase == "InGame"` with populated `topBarRect` and viewport dimensions.
  - Updated `activate_game()` to use `AttachThreadInput` + `BringWindowToTop` before `SetForegroundWindow`, releasing `ALT` before `SetForegroundWindow` on fallback so no stray `WM_SYSKEYUP` activates the system menu.
- **`tools/playthrough_ai_bot.py`:**
  - Updated Stage B (`run_stage_b_live`) to sample `averageFps` after raid/combat gameplay (polling briefly if initially unpopulated) and to execute and gate on the `save`/`load` round-trip (`saveLoadChecked` and `saveLoadOk`).
- **`unreal/DevilApproaches/Source/DevilApproaches/Public/DungeonPlayerController.h` & `Private/DungeonPlayerController.cpp`:**
  - Switched `HandLanternMesh` (`hand_r`) and `CarryGoldMesh` (`hand_l`) to `SetUsingAbsoluteScale(true)` with `SetRelativeLocation(FVector::ZeroVector)`, and zeroed `HandLanternLight` relative offset, avoiding 100x FBX bone socket scaling.
  - Extended `CountCompletedJobsByKind()` with `JobKind::Deposit` and added `LastDepositCompletedSeen` (reset in `RestartAfterOutcome()` and synced in `QuickLoad()`) so `"Gold deposited!"` toast and `SFX_COIN_DEPOSIT_01` fire on actual Treasury/Heart deposit rather than haul pickup.
  - Called `RestoreStrategyInput()` when `CameraGlideToRTS` completes into `EMenuFlowPhase::InGame`.
- **`unreal/DevilApproaches/Source/DevilApproaches/Private/UI/SDevilModals.cpp`:**
  - Added `RoomType::Stockpile` (`[7] 45G 15S`) to `TryGetRoomCostLabel()` and updated the Glossary rooms header to `6 BUILDABLE TOOLS + 9 REFERENCE ROOMS`.
- **`unreal/DevilApproaches/Config/DefaultInput.ini`:**
  - Set `bCaptureMouseOnLaunch=False`, `DefaultViewportMouseCaptureMode=CaptureDuringMouseDown`, and `DefaultViewportMouseLockMode=DoNotLock`.

