# Devil Approaches — UI Overhaul, 3D Heart Blood Channels & DPI Scaling Engineering Plan

> Historical implementation proposal. Use the [current visual handoff](VISUAL_FINISH.md) and [source map](SOURCE_MAP.md) for present behavior and next actions. The crew pages in this proposal have been replaced by the continuous scrollbar.

**Status:** Production Engineering Blueprint (Plan-Only Deliverable)  
**Target Engine & Build:** Unreal Engine 5.9 (`DevilApproaches` + `DevilCore` C++20)  
**Primary Visual Reference:** `C:/Users/Keith/.gemini/antigravity/brain/9e900e5a-4fa2-4286-882e-38aff9cb7aea/.user_uploaded/media_1798292929111_d92b1566.jpg`  
**Governing Rules & Standards:**  
- `.agents/rules/ue59_visual_and_sim_guardrails.md`  
- `docs/production/ART_BIBLE.md`  
- `docs/production/TEST_PLAN.md`  

---

## Executive Summary

This document defines the complete, repository-grounded engineering implementation plan to overhaul **Devil Approaches** across three tightly coupled pillars:

1. **Full Animated Reference-Matched UI & 15+ Unit Scalability (R2):** Migrate the immediate-mode `UCanvas` HUD (`ADevilApproachesHUD`) to a pure C++ Slate widget hierarchy (`SCompoundWidget` + `SDPIScaler`) driven by custom `MD_UI` shaders, OFL gothic serif/tabular fonts, and `UDungeonSimSubsystem` live bindings—reproducing the reference's continuous obsidian/bronze-gold Top Bar, 7 resource slots with Gold glimmer, iron-capped blood-vial Dungeon Heart bar, toggleable animated blood drips (`Options [O]` + debug command `blood on|off|toggle`), `"Dungeon Command"` right sidebar (`Deep map`, 2×3 `BUILD ORDERS` with aligned `100G, 35S` Archive cost, `CREW` carousel with 2.5D frame-breaking medallions scalable to **≥ 15 hireable species** across `DevilCore`/manifests/assets/UE5, and `SESSION` speed/clock + 4-button row), and bottom-left `Objectives` card.
2. **3D Dungeon Heart Blood Channels (R3):** Preserve the sculpted 3D Dungeon Heart shrine (`ENV_HEART_SCULPTED` + obsidian plinth + collar + flanking basalt pillars & braziers) while introducing a stepped gothic dais (`ENV_HEART_SHRINE_DAIS`) with `45°` diagonal troughs + cardinal under-arch sluices and a seamless `MPC_DungeonHeart`-driven polar radial vein shader (`M_Floor_HeartChannel` + `M_Floor_Claimed`) pouring glowing, wet crimson blood channels across the `3×3` Heart room and into the immediately surrounding `5×5` floor squares—frozen cleanly on pause and strictly compliant with `CastShadows=false`, zero coplanar cubes, and zero full-map HISM clears.
3. **Bulletproof Resolution & DPI Scaling (R4):** Configure UE5's `[/Script/Engine.UserInterfaceSettings]` 5-point `UIScaleCurve` (`1280×720`, `1600×900`, `1920×1080`, `2560×1440`, `3840×2160`) paired with `SDPIScaler`, explicit horizontal budgets, typography/border physical-pixel floors, and 3-state drawer clipping & hit-test gating (`Expanded`, `Mid-Transition`, `Tucked`), verified by extending `tests/test_variant_c_sidebar.py`, `tests/test_unified_overhaul_acceptance.py`, and `docs/production/TEST_PLAN.md`.

---

## 1. Hard Project Guardrails & Provenance Holds (R5)

Every workstream and verification check **must** enforce the non-negotiable holds and engine guardrails below.

| Guardrail / Hold | Authoritative Enforcement Target | Concrete Invariant |
|---|---|---|
| **Provenance Hold: `CHR_C06_DEVIL_GATE_MASTER`** | `tools/ue5_import_alfred_glbs.py` (`HELD_ASSETS`), `tools/ue5_import_gothic_assets.py` (`HELD_ASSET_IDS`), `DungeonPlayerController.cpp`, `Content/DevilApproaches/`, `M:\DevilApproaches_Masters\rigged\` | Must remain strictly excluded from all active importers, spawners, character folders, and packaged content. Only `CHR_C02`, `CHR_C03`, `CHR_C04`, `CHR_C05` are active skeletal rigs. |
| **Provenance Hold: `CIN_INTRO_S39_KF`** | `Private/DevilApproachesHUD.cpp` (`GIntroBeats`), `tools/ue5_import_gothic_assets.py`, `Content/DevilApproaches/` | Intro animatic remains strictly restricted to cleared beats `S01`, `S10`, `S20`, `S30`. `CIN_INTRO_S39_KF` must never appear in active code or `/Game/DevilApproaches/`. |
| **Virtual Shadow Maps Disabled** | `unreal/DevilApproaches/Config/DefaultEngine.ini` (`[/Script/Engine.RendererSettings]`) | Preserve `r.Shadow.Virtual.Enable=0`. Never set `r.Shadow.Virtual.Enable=1`. |
| **Shadow-Free Heart, Braziers & Emissives** | `Private/DevilApproachesGameMode.cpp`, `Private/ChunkVisualBuilder.cpp` | Preserve `SetCastShadows(false)` on `HeartLight`, `LeftBrazierLight`, `RightBrazierLight`, and `RoomLights`; preserve `SetCastShadow(false)` on `PlinthActor`, `CollarActor`, `HeartActor`, `ENV_HEART_SHRINE_DAIS`, and all blood-channel meshes/decals. Never introduce `SetCastShadows(true)` or `SetCastShadow(true)` in `DevilApproachesGameMode.cpp`. |
| **Guardrail 1: No Full-Map HISM Clears** | `Private/ChunkVisualBuilder.cpp` (`SyncFromSubsystem`, `RebuildChunk`, `EnsureCachedMaterials`) | Never call `ClearInstances()` across the entire grid or recreate `UMaterialInstanceDynamic` objects on single-tile mutations. Cache materials once in `EnsureCachedMaterials()` and rebuild only `consumeVisualDirtyChunks()`. Update blood pulse globally via `MPC_DungeonHeart`. |
| **Guardrail 2: No Coplanar Stacked Cubes** | `Private/ChunkVisualBuilder.cpp` (`RebuildChunk`) | Render **exactly one** floor slab per tile (priority: `WaterSeep` / `Lava` / `Breach` / `Room > Player > Enemy > Neutral`) at `Z = -10.0 cm` (top face `Z = 0.0 cm`). Never layer coplanar `/Engine/BasicShapes/Cube` overlays for blood veins; project surrounding floor veins inside `M_Floor_HeartChannel` and `M_Floor_Claimed`. |
| **Guardrail 3: 3D Picking & Mouse Wheel** | `Private/DungeonPlayerController.cpp` (`UpdateHoveredTile`, `SetupInputComponent`, `HandleMouseWheelAxis`) | Keep `GetHitResultUnderCursor(ECC_Visibility, ...)` with wall-top `Z = 220.0f` plane fallback (never `Z = 0`-only raycasts). Keep `EKeys::MouseWheelAxis` axis binding, adding only a hover-region branch when cursor is over the `CREW` carousel. |
| **Guardrail 4: Imported Skeletal Assets** | `Private/DungeonPlayerController.cpp` (`SyncUnitActors`), `Private/DevilApproachesGameMode.cpp` | Spawn `ASkeletalMeshActor` with `Idle` / `Walk` / `Dig` / `Celebrate` / `Attack` `UAnimSequence` playback from `/Game/DevilApproaches/Characters/CHR_C02..C05/`, rather than static `.glb` meshes. |
| **Guardrail 5: Fixed-Tick Accumulators & Reachability** | `DevilCore/Private/Core/CampaignSim.cpp`, `Pathfinder.cpp` | Keep `CampaignSim::advanceTime()` 20 Hz float accumulator (`fixedDtSeconds = 0.05`) and `Pathfinder::isReachable()` queue checks untouched. |
| **Guardrail 6: Zero `BasicShapeMaterial` Terrain** | `Private/ChunkVisualBuilder.cpp`, `tools/ue5_import_gothic_assets.py` | Keep `ChunkVisualBuilder.cpp` free of `BasicShapeMaterial`; all terrain/Heart/blood materials reside under `/Game/DevilApproaches/Materials/` with `used_with_instanced_static_meshes = True`. |

---

## 2. Verified Codebase Inventory & Current-State Gaps

| Subsystem / File | Verified Current Implementation | Gap Relative to Overhaul Targets (R2–R4) |
|---|---|---|
| `unreal/DevilApproaches/Source/DevilApproaches/DevilApproaches.Build.cs` | `PublicDependencyModuleNames`: `Core`, `CoreUObject`, `Engine`, `InputCore`, `EnhancedInput`, `UMG`, `DevilCore`. | Missing `"Slate"` and `"SlateCore"` needed for pure C++ `SCompoundWidget` / `SDPIScaler` UI. |
| `Public/DevilApproachesHUD.h` & `Private/DevilApproachesHUD.cpp` (2,512 lines) | Immediate-mode `UCanvas` (`DrawHUD`, `AddHitBox`), `GEngine->GetMediumFont()`, ad-hoc `Scale = Min(Clamp(W/1600, 0.80, 1.85), Clamp(H/900, 0.80, 1.85))`. | Bitmap-scaled default font; Top Bar lacks `"Devil Approaches / THE DEEPHOLD"` title plate, Gold glimmer, iron-capped blood-vial Heart bar, and crisp drips (`UI_BloodDrip_Sheet`); Top Bar crowds `CREW` & `SPEED/CLOCK` into resource space. Sidebar header says `"Dungeon controls"` instead of `"Dungeon Command"`, lacks scrollwork/grid minimap, `Archive [6]` tooltip says `70G, 25S` (`DevilApproachesHUD.cpp:1514`) instead of `100G, 35S` (`DungeonPlayerController.cpp:296, 1615`), `CREW` is fixed to 3 tiles (`Hire_Delver [R]`, `Hire_Brute [T]`, `Toggle_Roster [C]` using `Unit_CinderArbalest`), `SESSION` uses 2 rows instead of 4 buttons (`Raid [B]`, `Pause [Space]`, `Save [F5]`, `Load [F9]`), `Objectives` is top-left instead of bottom-left. |
| `Public/DungeonSimSubsystem.h` & `Private/DungeonSimSubsystem.cpp` (338 lines) | Authoritative UI/sim state (`bSidebarCollapsed`, `bMenuBarOpen`, `bCrewRosterOpen`, `bDebugQueueOverlayOpen`, `bOptionsOpen`, `bPausedByOptions`, `IsBloodDripsEnabled()`, `InspectedUnitId`, `DebugLogLines`). | Already complete; Slate widgets bind directly to `UDungeonSimSubsystem` without duplicating state. |
| `Public/DebugRuntimeApiSubsystem.h` & `Private/DebugRuntimeApiSubsystem.cpp` (806 lines) | Localhost HTTP/JSON API (`127.0.0.1:18765..18774`, `Saved/QA/runtime_api_info.json`), `/api/health`, `/api/state`, `/api/command` (`blood`, `speed`, `pause`, `resume`, `options`, `sidebar`, `roster`, `inspect`, `spawn`, `raid`, `dig`, `fortify`, `gold`). | `TryParseSpeciesToken` only recognizes 6 species; `BuildStateJsonObject()` lacks `uiLayout` client-pixel rects, `crewCatalogCount`, `clippedLabelCount`, and `overlapCount` needed by multi-resolution QA. |
| `Public/DungeonPlayerController.h` & `Private/DungeonPlayerController.cpp` (1,663 lines) | Hotkeys `[1]`–`[6]`, `[R]`, `[T]`, `[C]`, `[G]`, `[B]`, `[Tab]`, `[Space]`, `[-]`/`[=]`, `[O]`, `[F12]`, `[F5]`, `[F9]`, `[Esc]`, `[Enter]`; `MouseWheelAxis` zoom; `IsPointInHUDChrome`; `SyncHUDAndAudio` (`ObjectiveText`). | `UnitCharacterFolder` / `UnitArchetypeId` / `SpeciesMoveSpeedCmPerSec` handle only 6 species; `HandleMouseWheelAxis` always zooms camera even over `CREW` strip; `SyncHUDAndAudio` formats `Dig/Claim ... | Rooms ... | Hire ... | Waves ...` instead of reference labels. |
| `Private/DevilApproachesGameMode.cpp` (441 lines) | Spawns 2× `ENV_BASALT_PILLAR_01` (`±190 cm X`), 2× `PROP_GATE_COLOSSUS_BRAZIER_01` (`±190 cm Y`), `PlinthActor` (`Z=18 cm`), `CollarActor` (`Z=42 cm`), `HeartActor` (`ENV_HEART_SCULPTED`, `Z=54 cm`, `M_Heart_Veined`), `HeartLight` (`Z=240 cm`), 2× brazier lights (`CastShadows=false`), `0.03s` lub-dub timer using `W->GetTimeSeconds()`. | No stepped dais/blood runnels (`ENV_HEART_SHRINE_DAIS`), no `MPC_DungeonHeart` broadcast to surrounding floor tiles, and `W->GetTimeSeconds()` continues pulsing Heart/lights when simulation is paused (`0x` or Options lock). |
| `Public/ChunkVisualBuilder.h` & `Private/ChunkVisualBuilder.cpp` (1,061 lines) | `16×16` chunk `FChunkHISMSet`; single floor slab (`Z = -10 cm`, top `0 cm`) per tile; `RoomHeartInstances` uses `FloorEnemyPBR` (`M_Floor_Enemy`) and is shared by `Material::Lava` / `Material::Breach` (`RebuildChunk` lines `956–959`). | `Lava`/`Breach` hazard tiles collide with `RoomHeartInstances`, preventing dedicated `M_Floor_HeartChannel` assignment; `ChunkRoomHeart` HISM currently sets `bCastShadow = true`; `M_Floor_HeartChannel` & `M_Floor_Claimed` lack radial Heart blood-channel projection. |
| `Config/DefaultEngine.ini` & `Config/DefaultGame.ini` | `DefaultEngine.ini` has `r.Shadow.Virtual.Enable=0`, Lumen GI/Reflections, Distance Fields, Windows SM5/SM6. `DefaultGame.ini` only cooks `/Game/DevilApproaches/UI/VariantC`. | `DefaultEngine.ini` lacks `[/Script/Engine.UserInterfaceSettings]` (`UIScaleRule`, `UIScaleCurve`); `DefaultGame.ini` must also add `/Game/DevilApproaches/UI/Fonts`, `/Game/DevilApproaches/UI/Materials`, `/Game/DevilApproaches/UI/Portraits`, `/Game/DevilApproaches/UI/Chrome`, `/Game/DevilApproaches/UI/Icons`, `/Game/DevilApproaches/UI/IconsAnim`, and `/Game/DevilApproaches/Materials` to `DirectoriesToAlwaysCook`, plus `data/manifests/unit_portraits.json` to `DirectoriesToAlwaysStageAsUFS` (or mirror in `UDataTable` / `UnitCatalog`). |
| `DevilCore` (`CoreTypes.hpp`, `Creature.cpp`, `RosterUtils.cpp`, `SaveSerializer.{hpp,cpp}`) & `data/manifests/creatures.json` | `SpeciesId` defines 6 hireable species (`Delver..AshMarshal`); `creatures.json` has 6 recruitable + 2 livestock + 3 hostile = 11 total. | Hard cap of 6 recruitable species blocks `>= 15` unit scalability requirement. |
| `tools/build_variant_c_25d_assets.py` (469 lines), `tools/ue5_import_gothic_assets.py` (441 lines), `docs/design/UI_STYLE_SHEET_C.html` (816 lines) | Generates chrome, 8 resource/crew icons, and 6× `1024×256` RGBA sheets (`ICO_ANIM_Unit_*.png`) from `docs/design/assets/variant_c/split/` + `archer_firing.mp4`; imports fixed lists into `/Game/DevilApproaches/UI/`. | Hardcoded 6-unit dictionary; bakes inner/ring/breakout into one sheet instead of supporting both combined and split runtime layers (`PORTRAIT_INNER_*`, `PORTRAIT_RING_*`, `PORTRAIT_BREAKOUT_*`) for 15+ units. |

---

## 3. Reference-Matched UI Architecture & Region Breakdown (R2)

### 3.1 Rendering Backbone: Pure C++ Slate (`SCompoundWidget` + `SDPIScaler`)

We migrate HUD rendering from `UCanvas` (`AHUD::DrawHUD`) to a **pure C++ Slate widget tree** mounted once onto `UGameViewportClient`:

- **Build Module Wiring (`DevilApproaches.Build.cs`):** Add `"Slate"` and `"SlateCore"` to `PublicDependencyModuleNames`. Zero `.uasset` WidgetBlueprints are required.
- **Root Hierarchy (`SDevilApproachesRootWidget : public SCompoundWidget`):**
  - Wrapped in `SDPIScaler` whose `DPIScale` attribute queries `GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(ViewportSize)` dynamically on every layout pass (`1920×1080` virtual design unit `u = 1.0`).
  - Layer stack (`SOverlay`):
    - `Z=0`: World-projected `DebugQueueOverlay` (`[G]`) canvas/overlay pills (only rendered when `IsDebugQueueOverlayOpen()` and point is outside HUD chrome).
    - `Z=1`: Bottom-Left `SDevilObjectivesCard` + adjacent Hover Tile Pill.
    - `Z=5`: Outer playfield drawer wrapper below `TopBarH` (`Clipping = EWidgetClipping::ClipToBounds` so sliding drawer never bleeds above Top Bar), housing `SDevilCommandSidebar` (`ClipToBounds = false` on the sidebar itself so `±18%` `SDevilUnitMedallion` breakout FX on edge medallions never clip).
    - `Z=10`: Top-Stretch `SDevilTopBar` (always above the drawer) + bottom-rail `M_UI_BloodDrip` strip.
    - `Z=20`: `SDevilMenuDropdown` (when `IsMenuBarOpen()`).
    - `Z=30`: Modals (`SDevilCrewRosterModal`, `SDevilDebugPanel`, `SDevilOptionsModal`, `SDevilFlowOverlay` for Main Menu / Intro Animatic / Victory / Defeat).
    - `Z=40`: `SDevilTooltipLayer` (clamped across the virtual canvas: Top Bar tooltips spawn below `TopBarH + 8u`; sidebar/bottom tooltips clamp `TipX ∈ [12u, VirtualW - TipW - 12u]` and `TipY ∈ [TopBarH + 8u, VirtualH - TipH - 12u]`) + `SDevilToastBanner`.
- **Lifecycle, Coordinate Space & Input Focus Guard:**
  - Attach in `ADevilApproachesHUD::BeginPlay()` (when `GEngine && GEngine->GameViewport`), tear down cleanly in `ADevilApproachesHUD::EndPlay(const EEndPlayReason::Type)` via `UGameViewportClient::RemoveViewportWidgetContent(...)` and `.Reset()` on all `TSharedPtr`s.
  - **`IsPointInHUDChrome` & `uiLayout` Physical Coordinate Contract:** All Slate hit-test bounds and `DebugRuntimeApiSubsystem` `uiLayout` rects **must** read `FGeometry::GetRenderBoundingRect()` (never `GetLayoutBoundingRect()`, which ignores `RenderTransform.Translation.Y` during drawer slide), converted via `ViewportGeometry.AbsoluteToLocal(...) * ViewportScale` into **physical viewport client pixels** `(0..ResX, 0..ResY)` so `GetMousePosition` and `test_variant_c_sidebar.py`'s `ClientToScreen`/`SetCursorPos` align across all 5 resolutions and 3 drawer states.
  - Every interactive Slate widget (`SButton`, plaques, medallions, carousel `<`/`>`, dropdown items) **must** set `.IsFocusable(false)`. Add `SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock))` in `ADungeonPlayerController::BeginPlay()` (not currently called) so `ADungeonPlayerController` hotkeys (`1–6`, `WASD`, `Space`, `Tab`, `O`, `F12`, `F5`, `F9`) and `DebugInputBuffer` never lose focus.
  - Preserve `ADevilApproachesHUD`'s public C++ / `BlueprintCallable` surface (`SetFlowState`, `SetObjectiveText`, `ToggleCrewRoster`, `IsCrewRosterOpen`, `ToggleDebugQueueOverlay`, `IsDebugQueueOverlayOpen`, `IsPointInHUDChrome`, `ShowToast`) as the authoritative bridge to `DungeonPlayerController` and `DebugRuntimeApiSubsystem`.

### 3.2 Typography & UI Materials (`ART_BIBLE.md` Compliance)

- **OFL Fonts (`/Game/DevilApproaches/UI/Fonts/`):**
  - `F_GothicSerif` (`UFont` / `UFontFace` using OFL-licensed **Cinzel** `Cinzel-SemiBold.ttf` & `Cinzel-Bold.ttf`) for `"Devil Approaches"`, `"THE DEEPHOLD"`, `"Dungeon Command"`, `"OBJECTIVES"`, plaque titles, and unit names.
  - `F_GothicTabular` (`UFont` / `UFontFace` using OFL-licensed **Inter** or **Cascadia Mono** tabular numerals) for resource counters, HP (`1,000 / 1,000`), speed/clock (`1x · 04:12`), and telemetry readouts—preventing digit jitter.
- **UI Domain Materials (`MaterialDomain = MD_UI`, `/Game/DevilApproaches/UI/Materials/`):**

| Material Asset | Parameters & Visual Behavior | Reference & `ART_BIBLE.md` Target |
|---|---|---|
| `M_UI_ObsidianFrame` | Obsidian slate fill (`#0B0C10`–`#16171C`), inner bevel shadow, double antique bronze-gold hairline border (`#8F6B32` / `#C29140`), diamond corner filigree mask, outer contact drop shadow (`Alpha 0.72`). | Continuous Top Bar, `"Dungeon Command"` frame, `"Objectives"` card, modals. |
| `M_UI_GoldGlimmer` | Wraps `ICO_Gold` with a periodic crisp diagonal specular sweep (`CycleSec = 4.5`, `SweepSec = 0.45`, warm `#FFF4C8` glint masked to medallion disc). | Reference Top Bar `GOLD` medallion periodic glint. |
| `M_UI_BloodVial` | Dark-iron end-caps + beveled glass capsule driven by `HealthRatio` (`0..1`), `HeartFlowPhase`, `LubDubPulse` (`0..1`). Renders scrolling venous ripples, glowing crimson core (`#B3190E` → `#FF4D1A` peak), specular glass highlight, and dark meniscus. | Top Bar `DUNGEON HEART` blood-vial health bar synced to 3D Heart beat. |
| `M_UI_BloodDrip` | Smooth glossy dark-crimson animated droplets (`#8F1111` body, `#EB5A5A` specular highlight, gravity neck stretch & fall) modulated by `BloodEnabled` (`0` or `1`, plus `EVisibility::Collapsed` when disabled). | Bottom rail of Top Bar, bottom edge of `"Dungeon Command"`, modal dividers. |
| `M_UI_BuildPlaque` | Chamfered obsidian/bronze plaque with `State` (`0=Normal`, `1=Hover`, `2=Active`). Active state emits warm crimson-ember inner radial glow (`#B3190E` / `#FF4D1A`) matching `Dig & claim [1]` in the reference. | `BUILD ORDERS` 2×3 plaques (`[1]`–`[6]`) & `SESSION` `Raid [B]` button. |
| `M_UI_MedallionPortrait` | Radial inner aperture clip (`r <= 0.345`) + subtle animated portrait UV/transform behind stationary barbed-wire ring. | `CREW` 2.5D frame-breaking medallions. |

### 3.3 Full Screen Layout & Region Breakdown

```text
+----------------------------------------------------------------------------------------------------------+
| <> Devil Approaches | [G]  [S]  [O]  [W]  [F]  [Wa] [E]  | DUNGEON HEART  1,000/1,000 | MENU | TILES ^ |
|    THE DEEPHOLD     |1,500 600  250  400  500  500  100  | [=====Blood-Vial Pulse====]|      |   TAB   |
+------v---------v---------v----------------v-------------------------v----------v-------------------------+
       | (blood drips along bottom rail)    |                         |          |  Z=10 TopBar (clips
                                                                                    sliding drawer behind)
                                                                                 +-------------------------+
                                                                                 | <> Dungeon Command      |
                                                                                 | +---------------------+ |
                                                                                 | | Deep map  +-------+ | |
                                                                                 | | <> Heart  | Grid  | | |
                                                                                 | | <> Crew   | Mini- | | |
                                                                                 | | <> Ore    | map   | | |
                                                                                 | |           +-------+ | |
                                                                                 | +---------------------+ |
                                                                                 | BUILD ORDERS ---------- |
                                                                                 | [Dig&claim 1][Treas. 2] |
                                                                                 | [Lair      3][Pen    4] |
                                                                                 | [Training  5][Arch.  6] |
                                                                                 | CREW [4/8][<1/5>][Ros C]|
                                                                                 | (Delver) (Brute) (Stlk) |
                                                                                 |   [R]      [T]          |
                                                                                 | SESSION --- [1x · 04:12]|
                                                                                 | [Raid B][Pause][F5][F9] |
+-----------------------------+ +----------------------------------+             +---v----------------v----+
| Objectives                  | | (Hover Tile Pill @ 340u, 24u)    |                 | (bottom drips)
| <> Dig and claim        0/3 | | (22, 31) Floor | Room: Treasury  |
| <> Build rooms          0/2 | +----------------------------------+
| <> Recruit crew         0/1 |
| <> Survive waves        0/3 |
+-----------------------------+
```

| UI Region & Widget Class | Layout & Visual Fidelity | Live Game-State Binding & Interaction | Hover Tooltip / Notes |
|---|---|---|---|
| **Top Bar (`SDevilTopBar`)** | Full-width `68u` obsidian bar (`M_UI_ObsidianFrame`), antique bronze-gold double hairline, diamond corner filigree, bottom `M_UI_BloodDrip` rail. Left `260u` plate: crimson diamond + `"Devil Approaches"` + `"THE DEEPHOLD"`. | Anchored `Top-Stretch`, `ZOrder=10`. Always visible in `Playing`. | Bottom-rail drips collapse cleanly when `UDungeonSimSubsystem::IsBloodDripsEnabled() == false`. Top Bar tooltips spawn below `TopBarH + 8u` and clamp `TipX ∈ [12u, VirtualW - TipW - 12u]`. |
| **7 Resource Slots** | `GOLD`, `STONE`, `ORE`, `WOOD` (`ResourceType::FungalTimber`), `FOOD`, `WATER`, `ESSENCE` (`ResourceType::ArcaneEssence`). Circular bronze-rimmed `ICO_*` (`36u`), muted uppercase label, crisp parchment tabular integer. | `Economy::getBalance(type) / kMilliScale` (formatted with thousands comma e.g. `1,500`). `GOLD` uses `M_UI_GoldGlimmer` periodic glint. | Tooltip (below `TopBarH + 8u`) shows exact capacity (`bal / cap`), net production/wage note, and resource role. |
| **Blood-Vial Heart Bar** | `240u` block: `"DUNGEON HEART"` + `"{HP} / {MaxHP}"` above horizontal dark-iron capped glass vial (`M_UI_BloodVial`). | Driven by `Sim.dungeonHeartHP() / Sim.maxDungeonHeartHP()` + shared `LubDubPulse` & `HeartFlowPhase` (freezes when `IsEffectivePaused()`). | Tooltip shows Heart integrity & active wave alert status. |
| **`MENU` & `TILES ^ TAB`** | `MENU` (`92u`) opens `SDevilMenuDropdown` (`Options [O]`, `Crew Roster [C]`, `Debug Panel [F12]`, `Quick Save [F5]`, `Quick Load [F9]`). `TILES ^ TAB` (`150u`) shows `^` expanded / `v` collapsed. | `UDungeonSimSubsystem::ToggleMenuBar()` / `ToggleSidebarCollapsed()`. | `TILES ^ TAB` updates immediately on click or `[Tab]`. |
| **Right Sidebar (`SDevilCommandSidebar`)** | `392u` wide obsidian double-bordered frame, corner scrollwork, title `"Dungeon Command"` with crimson diamond, bottom `M_UI_BloodDrip` rail. `ClipToBounds = false` on sidebar (clipped only by outer drawer wrapper at `Y = TopBarH`). | `ZOrder=5`, slides vertically under Top Bar over `0.34s` (`SidebarReveal`). Hit-test gated across 3 states (see §6.3). | Tooltip cards for all sidebar buttons spawn cleanly to the left and clamp `TipX ∈ [12u, VirtualW - TipW - 12u]`, `TipY ∈ [TopBarH + 8u, VirtualH - TipH - 12u]`. |
| **`Deep map` Legend + Minimap** | Left column: `"Deep map"` + 3 diamond swatches (`Heart` crimson, `Crew` cyan, `Ore` amber). Right `122u×122u` square minimap with subtle grid lines overlay. | Dynamic `UTexture2D` (`PF_B8G8R8A8`, `64×64` or `128×128`) updated throttled at `10–15 Hz` or on dirty chunk; displays terrain, rooms, Heart diamond, crew dots, raider pulses, camera frustum box. Left-click/drag pans `ADungeonPlayerController` camera. | Hover tooltip explains click-to-pan navigation and legend swatches. |
| **`BUILD ORDERS` (`2×3` Plaques)** | 2 columns × 3 rows of chamfered plaques (`M_UI_BuildPlaque`) with animated room/pick icons & hotkey corner badges: `Dig & claim [1]` (crimson-ember active glow), `Treasury [2]`, `Lair [3]`, `Animal pen [4]`, `Training [5]`, `Archive [6]`. | Calls `ADungeonPlayerController::SelectTool(EBuildTool)`. Active tool drives crimson-ember shader glow. | **Cost Alignment Fix:** `Archive [6]` tooltip displays `Cost: 100G, 35S / tile` (matching `DungeonPlayerController.cpp:296, 1615` and `DevilApproachesHUD.cpp:152`, fixing the stale `70G, 25S` string in `DevilApproachesHUD.cpp:1514`). |
| **`CREW` Header + 2.5D Medallions** | Header bar: `CREW` label, `{Active}/{Max}` capacity pill (e.g. `4/4`), carousel pager `< 1/5 >`, and dedicated **`Roster [C]`** antique-bronze clasp button. Below: 3 circular barbed-wire/bronze medallions with 2.5D frame-breaking overhangs. | Scales cleanly to `>= 15` species via 5 carousel pages of 3 medallions + mouse-wheel hover paging. Clicking a medallion hires 1 unit (`HireSpecies()`); right-clicking opens `[C]` Roster focused on that species. `Roster [C]` opens `SDevilCrewRosterModal`. | `[R]` badge on Delver, `[T]` badge on Ironclad Brute; `[C]` exclusively toggles Roster. Hover tooltip shows Gold cost, Lv.1 HP/Speed, and role. |
| **`SESSION` Header + 4-Button Row** | Header bar: `SESSION` label on left + compact `{Speed}x · {MM:SS}` (or `PAUSED · {MM:SS}`) badge on right. Below: 4 equal chamfered buttons: `Raid [B]` (crimson accent), `Pause [Space]`, `Save [F5]`, `Load [F9]`. | Calls `TriggerTestRaid()`, `TogglePause()`, `QuickSave()`, `QuickLoad()`. `Pause` shows disabled/locked state if `IsPausedByOptions()`. `[-]`/`[=]` hotkeys and Options speed selector remain active. | Each button displays a gothic hover tooltip clamped inside `[TopBarH + 8u, VirtualH - TipH - 12u]` so bottom-row tooltips never clip below viewport edge. |
| **Bottom-Left `Objectives` Card & Hover Pill** | `SDevilObjectivesCard` at `(24u, 24u)` Bottom-Left (`300u` wide), translucent obsidian double-border + corner scrollwork, `"OBJECTIVES"` (or `"RAID ALERT"` in crimson), 4 diamond-bulleted rows (`Dig and claim 0/3`, `Build rooms 0/2`, `Recruit crew 0/1`, `Survive waves 0/3`). | Update `ADungeonPlayerController::SyncHUDAndAudio()` string formatting to emit reference-matching labels; `SetObjectiveText()` continues to drive live counts (`ObjectiveProgress`). Hover tile readout pill mounts at `(340u, 24u)`—never overlapping `Objectives`. | Hover pill hides when `DebugPanel` is open or no tile is hovered. |
| **Blood-Drip Toggle & Modals** | `Options [O]` modal includes `"Blood Drips (Visual Gore)"` toggle (`Opt_ToggleBlood`), `Resume Game Speed`, `Master Audio`. `Debug [F12]` supports `blood on\|off\|toggle`. | Delegates to `UDungeonSimSubsystem::ToggleBloodDrips()` / `CampaignSim::bloodDripsEnabled_`; persisted in `SaveBlob` v3 (`SaveSerializer.cpp:294, 665`). | `MainMenu`, `IntroAnimatic` (`S01/S10/S20/S30` only), `CrewRoster` (`[C]`), `DebugPanel` (`[F12]`), `Victory`/`Defeat`, and `Toast` retain full functional parity in Slate. |

---

## 4. Cross-Layer `>= 15` Unit Scalability & 2.5D Medallion Pipeline (R2)

Designing for `>= 15` hireable unit types requires eliminating the hardcoded 6-species cap simultaneously across **DevilCore C++20**, **JSON manifests**, **2.5D portrait generation & UE5 import**, **PlayerController & Debug API**, and the **CREW UI carousel**.

### 4.1 Full-Stack `>= 15` Species Architecture Table

| Layer | Concrete Files | Required Changes & Invariants |
|---|---|---|
| **`DevilCore` Species Enum** | `Source/DevilCore/Public/Core/CoreTypes.hpp` | Preserve `Delver=0`, `IroncladBrute=1`, `VeinStalker=2`, `GlyphScribe=3`, `CinderArbalest=4`, `AshMarshal=5` invariant. Append 9 new hireable species (`6..14`): `DeepSapper=6`, `Runesmith=7`, `BlightAlchemist=8`, `CryptWarden=9`, `HoundMaster=10`, `VeilWeaver=11`, `IronPionier=12`, `OmenSeer=13`, `PyreExecutioner=14`, `Count=15`. |
| **`DevilCore` Stats & Roster** | `Source/DevilCore/Private/Core/Creature.cpp`, `RosterUtils.cpp` | Add `initSpeciesDefaults()` (`stats_`, `ceilings_`) cases for `6..14`; add per-species epithet arrays (`k*Epithets`), `speciesDisplayName()`, `speciesRoleName()`, and return all 15 species in `RosterUtils::allHireableSpecies()`. |
| **`DevilCore` Save Compatibility** | `Source/DevilCore/Public/Core/SaveSerializer.hpp`, `Private/Core/SaveSerializer.cpp` | Keep `SaveBlob::kCurrentVersion = 3` binary layout compatible (`SpeciesId` stays `uint8_t`, `0..5` unchanged). Add deserialization validation: strictly reject (`return false`, never clamp) corrupt `static_cast<uint8_t>(species) >= static_cast<uint8_t>(SpeciesId::Count)` so fuzz/corruption tests pass cleanly. |
| **JSON Data Manifests** | `data/manifests/creatures.json`, `data/manifests/unit_portraits.json` (new), `tools/validate_manifests.py` | Add 9 recruitable species (`recruitable: true`, valid `research_unlock` from `data/manifests/research_tree.json`, `base_stats <= stat_ceilings`); update `tools/validate_manifests.py:86` (`len(recruitable) < 6` → `< 15`). Create `data/manifests/unit_portraits.json` as the single source of truth for portrait build/import/UI metadata (`species_id`, `species_enum`, `display_name`, `role`, `hotkey_badge`, `hire_cost_gold`, `accent_color`, `rig_archetype`, `ring_template`, `breakout_fx_style`, `portrait_asset`, `frame_cols`, `frame_rows`, `fps`, `breakout_margin_pct`), preserving `ICO_ANIM_Unit_Brute.png` filename for `IroncladBrute` (`EXPECTED_UNIT_SPRITES` compatibility). |
| **Controller & Rig Mapping** | `Source/DevilApproaches/Public/DungeonPlayerController.h`, `Private/DungeonPlayerController.cpp` | Map all 15 species in `UnitCharacterFolder()`, `UnitArchetypeId()`, `SpeciesMoveSpeedCmPerSec()`, `TargetH` scaling, and `bCombatDefender` onto the 4 cleared upright skeletal rigs (`CHR_C02_COMMANDER_MASTER`, `CHR_C03_ARCHIVIST_MASTER`, `CHR_C04_OVERSEER_MASTER`, `CHR_C05_ENVOY_MASTER` — **never `CHR_C06`**) with per-species scale & subtle tint variation. Add `HireSpecies(devil::core::SpeciesId)` driven by cost table (keeping `HireDelver()` and `HireBrute()` as wrappers). Raise Heart keep-out radius (`DungeonPlayerController.cpp:1174, 1319`) from `135 cm` to `>= 235 cm` (spawn `~245 cm`) so minions never walk through the `r = 220 cm` dais. In `HandleMouseWheelAxis`, use a float delta accumulator (`±1.0f` threshold) gated on `!bSidebarCollapsed && SidebarReveal >= 1.0f` and no open modal/dropdown (`!IsMenuBarOpen() && !IsOptionsOpen() && !IsDebugPanelOpen() && !IsCrewRosterOpen()`) to page the `CREW` carousel when hovering the `CREW` strip. |
| **Debug & Live QA API** | `Source/DevilApproaches/Private/DebugRuntimeApiSubsystem.cpp` | Extend `TryParseSpeciesToken()` and `help` output to support all 15 species tokens (`spawn <token> [free]`). Emit `crewCatalogCount` (`>= 15`) and `crewMedallionRects` in `GET /api/state`. |
| **Portrait Asset Pipeline** | `tools/build_variant_c_25d_assets.py`, `tools/ue5_import_gothic_assets.py`, `docs/design/UI_STYLE_SHEET_C.html` | Refactor `build_unit_sheets()` and `ue5_import_gothic_assets.py` to iterate `data/manifests/unit_portraits.json` (no hardcoded 6-unit dict). Extend `docs/design/UI_STYLE_SHEET_C.html` in place to showcase all 15 units. |
| **Acceptance Test Constants** | `tests/test_unified_overhaul_acceptance.py` | Expand `VALID_SPECIES_NAMES` and `EXPECTED_UNIT_SPRITES` to validate all 15 hireable species and their sprite sheets. |

### 4.2 Sourcing Units #7–#15+ & Split 2.5D Layer Pipeline (`build_variant_c_25d_assets.py`)

Currently `docs/design/assets/variant_c/split/` provides 7 `INNER_PORTRAIT_*_C.png` and 7 `RING_PORTRAIT_*_C.png` files (covering the first 6 units + Delver variant) plus `archer_firing.mp4`. To scale to **15+ units** cleanly without waiting on external manual uploads or reusing identical placeholders:

1. **Units #1–#6 (Existing Split Masters):** Retain the existing `split/INNER_PORTRAIT_*_C.png`, `split/RING_PORTRAIT_*_C.png`, and `archer_firing.mp4` extraction path.
2. **Units #7–#15+ (Deterministic Studio Portrait + Cleared Ring + Breakout FX):**
   - When an Alfred portrait master (`PORTRAIT_<UnitId>_C.png`) exists in `docs/design/assets/variant_c/`, `build_variant_c_25d_assets.py` keys/crops it into `INNER_PORTRAIT_<UnitId>_C.png`.
   - When absent, a headless Blender 5.3 (`C:\Program Files\Blender Foundation\Blender 5.3\blender.exe`) portrait-booth pass in `build_variant_c_25d_assets.py` (modeled on `tools/generate_gothic_assets.py`) renders a `512×512` bust portrait from the unit's cleared `CHR_C02..CHR_C05` skeletal rig (`M:\DevilApproaches_Masters\rigged\`) using class-specific pose frame, rim lighting color, and metallic/fabric tint defined in `unit_portraits.json`.
   - Each unit #7–#15+ pairs with one of the 5 cleared barbed-wire/bronze `RING_PORTRAIT_*_C.png` templates by role archetype and runs a dedicated procedural **breakout FX pass** (`breakout_fx_style` in `unit_portraits.json`: forge sparks, sapper detonator embers, runic anvil arcs, alchemical toxic wisps, bone-shield shockwaves, hound-chain sparks, veil lightning, pionier drill glint, omen-seer astral arcs, pyre flames) constrained within the `RING_DRAW_SIZE = 210` / `TILE_SIZE = 256` (`±18%` overhang) envelope.
3. **Dual Export for UE5 Slate & HTML Style Sheet:**
   - Export combined `1024×256` (`4×1`) `ICO_ANIM_Unit_<Id>.png` (for `UI_STYLE_SHEET_C.html` and fallback) **plus** split runtime textures (`PORTRAIT_INNER_<Id>.png`, `PORTRAIT_RING_<Id>.png`, `PORTRAIT_BREAKOUT_<Id>.png`) imported into `/Game/DevilApproaches/UI/Portraits/` with `TEXTUREGROUP_UI`, `sRGB=True`, `never_stream=True`.

### 4.3 `SDevilUnitMedallion` Layer Stack & Click/Hotkey Semantics

- **4-Layer Widget Stack (Matches `UI_STYLE_SHEET_C.html` Fidelity):**
  - **Layer 0 (`ClipToBounds = true`, circular aperture mask `r <= 0.345`):** `PORTRAIT_INNER_<Id>` animated via subtle idle breath / shrug / action transform.
  - **Layer 1 (Stationary Locked Frame):** `PORTRAIT_RING_<Id>` with drop shadow—never moves or scales during inner idle/shrug motion.
  - **Layer 2 (`ClipToBounds = false`, sized `136%` (`±18%` overhang), `ZOrder > Layer 1`):** `PORTRAIT_BREAKOUT_<Id>` 4-frame animated VFX layer breaking visibly outside the stationary barbed-wire ring.
  - **Layer 3 (Chrome Overlays):** Top-right corner hotkey badge (`[R]`, `[T]`, or slot index) + bottom Gothic serif short name + Gold cost pill on hover.
- **Click & Hotkey Semantics (No Slot-3 Collision):**
  - **Left-clicking any visible `CREW` medallion** (across all 5 pages of the 15-unit carousel) hires 1 unit of that medallion's species (`ADungeonPlayerController::HireSpecies(Species)`), spending Gold, enforcing `canRecruitCreature()`, playing `SFX_COIN_DEPOSIT_01` or `SFX_ERROR_BUZZ_01`, and showing a Toast.
  - **Right-clicking a medallion** opens the `[C]` Crew Roster & Glossary modal scrolled to that species' Glossary entry.
  - **Hotkeys:** `[R]` stays bound to `HireDelver()`, `[T]` stays bound to `HireBrute()`, and **`[C]` exclusively toggles the Crew Roster & Glossary modal** (`ToggleCrewRoster()`). The dedicated **`Roster [C]`** clasp button in the `CREW` header bar provides the mouse trigger for the Roster modal (`crewRosterOpen == true`).

---

## 5. 3D Dungeon Heart Blood Channels (R3)

### 5.1 Spatial Architecture & Shrine Clearance

In `DevilApproachesGameMode.cpp:114-149`, `HeartWorld` sits at `((heartCoord.x + 0.5f) * 200.0f, (heartCoord.y + 0.5f) * 200.0f, 0.0f)` (`(6500, 6500, 0)` on the `64×64` grid), surrounded by a `5×5` carved cavern (`WorldGrid.cpp:207–209`, `dx, dy ∈ [-2, 2]`) whose inner `3×3` (`dx, dy ∈ [-1, 1]`, `±300 cm`) is `RoomType::DungeonHeart` (`CampaignSim.cpp:69–79`) and whose outer ring (`±300..500 cm`) consists of player-claimed `Material::Empty` floor squares (`M_Floor_Claimed`). Currently, 2× `ENV_BASALT_PILLAR_01` sit at `HeartWorld + (±190, 0, 0)` (`0°`/`180°`) and 2× `PROP_GATE_COLOSSUS_BRAZIER_01` sit at `HeartWorld + (0, ±190, 0)` (`90°`/`270°`), and `PlinthActor` (`Cube` scale `1.55×1.55×0.36`, `XY ∈ [-77.5, +77.5] cm`, corner radius `109.6 cm`, `Z ∈ [0, 36] cm`) anchors the center.

```text
                    5x5 Surrounding Floor Ring (r <= 520 cm, M_Floor_Claimed)
        +---------+---------+---------+---------+---------+
        | (-2,+2) |         |  N 90°  |         | (+2,+2) |
        |   \     |    3x3 Heart Room (M_Floor_HeartChannel)
        +----+----+---------+---------+---------+----+----+
        |    |  \ |   45°   | [Braz.] |  135°   | /  |    |
        |    |    |    \    | (0,+190)|    /    |    |    |
        +----+----+---------+---------+---------+----+----+
        | W  |    | [Pillar]| (HEART) |[Pillar] |    |  E |
        |180°|====|(-190,0)=|=[Dais]==|=(+190,0)|====| 0° |
        +----+----+---------+---------+---------+----+----+
        |    |    |    /    | [Braz.] |    \    |    |    |
        |    |  / |  225°   |(0,-190) |  315°   | \  |    |
        +----+----+---------+---------+---------+----+----+
        | (-2,-2) |         |  S 270° |         | (+2,-2) |
        +---------+---------+---------+---------+---------+
  (45°/135°/225°/315° diagonal runnels bisect pillars/braziers cleanly;
   0°/90°/180°/270° recessed sluices pass under cardinal dais archways)
```

| Component | Asset / Class | Placement & Spatial Clearance | Material & Shadow Rules |
|---|---|---|---|
| **Sculpted Heart Core** | `ENV_HEART_SCULPTED` (`DevilApproachesGameMode.cpp:133`) | `HeartWorld + (0, 0, 54 cm + BobZ)`, base scale `1.32 * Beat` | `M_Heart_Veined` (`PulseEmissive`, `EmissiveTint`), `NoCollision`, `SetCastShadow(false)` |
| **Plinth & Collar** | `PlinthActor`, `CollarActor` (`DevilApproachesGameMode.cpp:139-174`) | `Plinth` at `Z=18 cm`, `Collar` at `Z=42 cm` | `M_Wall_Basalt` / `M_Wall_Fortified`, `NoCollision`, `SetCastShadow(false)` |
| **Stepped Gothic Dais** | `ENV_HEART_SHRINE_DAIS.glb` (new Blender asset in `tools/generate_gothic_assets.py` -> `/Game/DevilApproaches/Meshes/Gothic/ENV_HEART_SHRINE_DAIS`) | `HeartWorld + (0, 0, 0)`: inner cutout starts outside `PlinthActor` (`r >= 115 cm`, outer tiers kept `Z <= 32.0 cm` below plinth top `36.0 cm`), outer octagonal skirt embeds down to `Z = -1.0 cm` into the `Z = 0.0 cm` floor slab (zero floating gap or z-fighting), with `45°`/`135°`/`225°`/`315°` diagonal troughs + 4 low cardinal archways (`0°`/`90°`/`180°`/`270°`) stepping channel exit lips cleanly down to `Z = +0.5 cm` at `r = 220 cm` | Slot 0: `M_Wall_Fortified` (stone dais); Slot 1: `M_BloodChannel_Flow` (inset concave blood troughs). `NoCollision`, `SetCastShadow(false)` |
| **Pillars & Braziers** | `ENV_BASALT_PILLAR_01` (`±190, 0`), `PROP_GATE_COLOSSUS_BRAZIER_01` (`0, ±190`) | Seated onto raised cardinal dais piers (`Z = +28 cm`, or stepped cleanly outward to `r = 250 cm`) so pedestals sit flush on stone with **zero clipping** against diagonal blood troughs | Existing PBR meshes; `HeartLight` (`Z=240 cm`) & both `HeartBrazierLight`s preserve `SetCastShadows(false)` |

### 5.2 `MPC_DungeonHeart` Pulse Synchronization & Pause Freeze

1. **Material Parameter Collection (`/Game/DevilApproaches/Materials/MPC_DungeonHeart`):**
   - `HeartWorldXY` (`FLinearColor(HeartWorld.X, HeartWorld.Y, TileCm, 520.0f)`) — `X, Y` center, `Z = 200 cm` tile size, `W = 520 cm` max bleed radius across the `5×5` ring.
   - `LubDubPulse` (`float 0..1`) — instantaneous double-beat systolic amplitude.
   - `HeartFlowPhase` (`float`) — monotonically accumulating advection phase (`+= SimTimerDt * SpeedMult * (0.55f + 0.95f * LubDubPulse)`).
   - `HeartHealthRatio` (`float 0..1`) — `dungeonHeartHP / maxDungeonHeartHP` (dims/flickers vein radiance as Heart takes damage).
2. **Pause-Freeze & Lifecycle Refresh Contract (`DevilApproachesGameMode.cpp` & `DungeonPlayerController.cpp`):**
   - Initialize `MPC_DungeonHeart` (`HeartWorldXY`, `LubDubPulse`, `HeartFlowPhase`, `HeartHealthRatio`) immediately at `t = 0` in `ADevilApproachesGameMode::BeginPlay()`, and refresh `HeartWorldXY` on `ADungeonPlayerController::QuickLoad()` / `RestartAfterOutcome()` so loaded/restarted seeds match the active Heart coordinates on frame 0.
   - Replace `const float T = W->GetTimeSeconds();` inside the `0.03s` `FTimerHandle` lambda (`DevilApproachesGameMode.cpp:290`) with a persistent `HeartSimTimeAccum` stepped by `0.03f * static_cast<float>(SimSub->GetSim().speedMultiplier())` **only when `!SimSub->IsEffectivePaused()`**.
   - Drive `LubDubPulse`, `HeartFlowPhase`, `HeartCore` bob/spin/scale, `PulseEmissive`, and `HeartLight` intensity/color from `HeartSimTimeAccum` and push to `MPC_DungeonHeart` via `UKismetMaterialLibrary::SetScalarParameterValue` / `SetVectorParameterValue` (`O(1)` per tick, zero HISM rebuilds). Under `[Space]` `0x` or `[O]` Options lock, all Heart pulsing, dais troughs, and floor blood veins freeze instantaneously.

### 5.3 Surrounding Floor Square Projection (`ChunkVisualBuilder` + Shaders)

- **Separate Hazard HISM & Shadow Flag (`ChunkVisualBuilder.h` & `ChunkVisualBuilder.cpp`):**
  - Currently `ChunkVisualBuilder.cpp:956–959` maps `Material::Lava` and `Material::Breach` onto `Set.RoomHeartInstances`, and `GetOrCreateChunkHISMs` (`ChunkVisualBuilder.cpp:259, 300`) creates `ChunkRoomHeart` with `bCastShadow = true`.
  - Add `UPROPERTY() UHierarchicalInstancedStaticMeshComponent* HazardFloorInstances = nullptr;` to `FChunkHISMSet` (`FloorEnemyPBR` / `M_Floor_Enemy`) for `Lava` and `Breach`, wiring all 4 `FChunkHISMSet` lifecycle touchpoints (`GetOrCreateChunkHISMs`, `ConfigureChunkHISMs`, `ClearChunkHISMs`, and `SyncFromSubsystem` stale-chunk `DestroyComp`) cleanly.
  - Dedicate `Set.RoomHeartInstances` **exclusively** to `RoomType::DungeonHeart` (`M_Floor_HeartChannel`) and change `CreateChunkHISM(TEXT("ChunkRoomHeart"), true, false)` (`bCastShadow = false`) to enforce `CastShadows=false` on emissive Heart surfaces.
  - Keep the single floor slab per tile (`Z = -10.0 cm`, scale `(2.0, 2.0, 0.20)`, top face `Z = 0.0 cm`) — **zero coplanar stacked cubes**.
- **Seamless Radial Vein Shader (`M_Floor_HeartChannel` & `M_Floor_Claimed`):**
  - Built in `tools/ue5_import_gothic_assets.py` with `used_with_instanced_static_meshes = True` and `used_with_nanite = True`.
  - Both materials compute `DeltaXY = float2(AbsoluteWorldPosition.XY) - float2(MPC_DungeonHeart.HeartWorldXY.XY)` (masked `Float2` handling UE5 LWC world coordinates cleanly), polar distance `r = length(DeltaXY)`, and angle `theta = atan2(DeltaXY.y, DeltaXY.x)`.
  - **Radial Vein Mask:** Combine 8 sinuous arterial channels (`4` primary diagonal streams aligned to `45°/135°/225°/315°` + `4` cardinal streams aligned to `0°/90°/180°/270°`, warped subtly by world-space tileable noise) with flagstone mortar groove seepage (`T_Floor_Claimed_R` / mortar mask), attenuated by `Falloff = 1.0 - SmoothStep(220.0, 520.0, r)` (monotonic `edge0 < edge1` HLSL args) so channels pour intensely across the `3×3` Heart room (`r <= 300 cm`), taper organically into the mortar seams of the surrounding `5×5` squares (`300 < r <= 520 cm`), and evaluate to exact `0.0` beyond `520 cm`.
  - **Wall Occlusion:** Unexcavated Dirt/Rock tiles use `M_Wall_Basalt` / `M_Wall_Fortified` (which never sample `MPC_DungeonHeart`), so blood channels appear strictly on open surrounding floor squares.
  - **Traveling Pulse & Wet Specular:** Scroll vein flow along `(r / 160.0) - HeartFlowPhase`, modulate emissive by `BaseCrimson * (1.15 + 2.85 * LubDubPulse * SystolicWave(r, HeartFlowPhase))`, and blend `Roughness` down to `0.08` inside wet channels (`0.55–0.85` on dry stone) for `ART_BIBLE.md`-grade glossy liquid contrast without flat unlit neon.

---

## 6. Resolution & DPI Scaling Specification (R4)

### 6.1 `DefaultEngine.ini` DPI Curve & `SDPIScaler`

Add `[/Script/Engine.UserInterfaceSettings]` to `unreal/DevilApproaches/Config/DefaultEngine.ini` (keeping `r.Shadow.Virtual.Enable=0` intact):

```ini
[/Script/Engine.UserInterfaceSettings]
RenderFocusRule=Never
UIScaleRule=ShortestSide
ApplicationScale=1.000000
UIScaleCurve=(EditorCurveData=(Keys=((Time=720.000000,Value=0.720000),(Time=900.000000,Value=0.850000),(Time=1080.000000,Value=1.000000),(Time=1440.000000,Value=1.333333),(Time=2160.000000,Value=2.000000))))
```

| Target Display | Mode | DPI Scale | Virtual Canvas (`u`) | TopBar Height (`px`) | Sidebar Width (`px`, %W) |
|---|---|---:|---:|---:|---:|
| `1280×720` | Windowed (`16:9`) | `0.720` | `1777.8u × 1000.0u` | `49 px` (`68u`) | `282 px` (`22.0%`) |
| `1600×900` | Windowed (`16:9`, `launch_game.bat`) | `0.850` | `1882.4u × 1058.8u` | `58 px` (`68u`) | `333 px` (`20.8%`) |
| `1920×1080` | Fullscreen (`16:9` Reference) | `1.000` | `1920.0u × 1080.0u` | `68 px` (`68u`) | `392 px` (`20.4%`) |
| `2560×1440` | Fullscreen (`16:9`) | `1.333` | `1920.0u × 1080.0u` | `91 px` (`68u`) | `523 px` (`20.4%`) |
| `3840×2160` | Fullscreen (`16:9` 4K) | `2.000` | `1920.0u × 1080.0u` | `136 px` (`68u`) | `784 px` (`20.4%`) |

*Note:* Setting `720 -> 0.72` (instead of `0.667`) and `900 -> 0.85` boosts small-screen typography/bevel legibility while `2160 -> 2.00` removes the legacy `1.85` clamp shrink on 4K.

### 6.2 `1280×720` Top Bar Horizontal Budget & Typography / Bevel Floors

At `1280×720` (`Scale = 0.72`), the virtual canvas width is `1280 / 0.72 = 1777.8u`. All Top Bar children fit strictly inside `1662u`, leaving **`115.8u` (`83.4 px`) of flexible slack** so zero labels clip or overlap. For non-16:9 `ShortestSide` fallback (e.g., `16:10` `1280×800`, where `Time=800` interpolates `Scale ≈ 0.778` → `1645.7u` virtual width), wrapping the Top Bar row in an outer `SScaleBox` (`EStretch::ScaleToFit`, `EStretchDirection::DownOnly`) and allowing resource slots to flex `106u..120u` prevents horizontal overflow:

| Top Bar Slot | Virtual Width (`u`) | Physical @ 720p (`0.72×`) | Physical @ 1080p (`1.00×`) | Physical @ 4K (`2.00×`) | Fitting / Overflow Guard |
|---|---:|---:|---:|---:|---|
| Outer Margins (`2 × 16u`) | `32u` | `23 px` | `32 px` | `64 px` | Fixed padding inside bronze rim |
| Title Plate (`Devil Approaches / THE DEEPHOLD`) | `260u` | `187 px` | `260 px` | `520 px` | Diamond emblem + 2-line `SScaleBox` (`DownOnly`) |
| 7 Resource Slots (`7 × 120u + 6 × 4u` gaps) | `864u` | `622 px` | `864 px` | `1728 px` | `36u` icon + `80u` label/number (`SScaleBox DownOnly`) |
| Flexible Spacer / Vertical Rule | `>= 24u` | `>= 17 px` | `>= 24 px` | `>= 48 px` | Absorbs `115.8u` slack at 720p; `258u` at 1080p+ |
| Dungeon Heart Blood Vial (`240u`) | `240u` | `173 px` | `240 px` | `480 px` | `"DUNGEON HEART"` + `"1,000 / 1,000"` + `M_UI_BloodVial` |
| `MENU` Button | `92u` | `66 px` | `92 px` | `184 px` | Chamfered button, `.IsFocusable(false)` |
| `TILES ^ TAB` Toggle Clasp | `150u` | `108 px` | `150 px` | `300 px` | `^`/`v` glyph + `TAB` badge |
| **Total Minimum Required** | **`1662u`** | **`1196.6 px`** | **`1662 px`** | **`3324 px`** | **Zero overflow (`1662u <= 1777.8u`)** |

- **Typography Physical Floors (at `1280×720`, `0.72×`):**
  - Resource labels (`GOLD..ESSENCE`, badges): `14u` (`~10.1 px` @ 720p).
  - Resource & Heart numerals: `20u` (`~14.4 px` @ 720p).
  - Section headers (`BUILD ORDERS`, `CREW`, `SESSION`): `15u` (`~10.8 px` @ 720p).
  - Plaque / button titles & gothic tooltips: `17u` (`~12.2 px` @ 720p).
  - Every `STextBlock` uses `OverflowPolicy(ETextOverflowPolicy::Ellipsis)` inside `SScaleBox` (`Stretch(EStretch::ScaleToFit)`, `StretchDirection(EStretchDirection::DownOnly)`).
- **720p Bevel, Recess & Contact-Shadow Readability (`ART_BIBLE.md`):**
  - Double-hairline borders clamp stroke thickness with `FMath::Max(1.0f, NominalStrokePx)` so antique-bronze rims (`#8F6B32`/`#C29140`) never sub-pixel-vanish at `720p`.
  - Contact drop shadows (`Offset = (0, 3u)`, `Alpha = 0.72`) separate dark obsidian frames (`#0B0C10`) from dungeon basalt without bright bloom or competing HUD luminance (`BackgroundAlpha = 0.92`, muted bronze trim).

### 6.3 Three-State Drawer Clipping & Hit-Test Integrity

| Drawer State | Condition | Transform & Clipping | Slate `EVisibility` & World Clicks |
|---|---|---|---|
| **1. Expanded** | `!bSidebarCollapsed && SidebarReveal >= 1.0f` | `RenderTransform.Translation.Y = 0` (`Y = TopBarH + 12u`). Playfield drawer wrapper below `TopBarH` has `Clipping = EWidgetClipping::ClipToBounds`; `SDevilCommandSidebar` itself keeps `ClipToBounds = false` so `±18%` portrait breakouts stay unclipped. | Root: `SelfHitTestInvisible`; children (`Deep map`, `BUILD ORDERS`, `CREW` medallions, `<`/`>`, `Roster [C]`, `SESSION` 4 buttons): `Visible` (or `HitTestInvisible` when any modal/overlay is open: `IsMenuBarOpen() \|\| IsOptionsOpen() \|\| IsDebugPanelOpen() \|\| IsCrewRosterOpen()`). `IsPointInHUDChrome` uses `FGeometry::GetRenderBoundingRect()` mapped to client pixels to block world clicks over `SidebarRect`. |
| **2. Mid-Transition** | `0.0f < SidebarReveal < 1.0f` (`0.34s` ease) | `Translation.Y = -(SidebarH + 24u) * (1.0f - SmoothStep(SidebarReveal))`. `TopBar` (`ZOrder=10`) sits above `Sidebar` (`ZOrder=5`) and `ClipToBounds` on the playfield wrapper crops anything above `TopBarH` so zero pixels bleed over the Top Bar. | All interactive sidebar children switch to **`EVisibility::HitTestInvisible`**—preventing accidental hires, room tool changes, or `Roster [C]` opens mid-slide. `IsPointInHUDChrome` and `uiLayout.sidebarRect` read `GetRenderBoundingRect()` clamped to `[TopBarH, ResY]`. |
| **3. Fully Tucked** | `bSidebarCollapsed && SidebarReveal <= 0.0f` | Hidden cleanly above `TopBarH`. | Drawer root set to **`EVisibility::Collapsed`** (zero layout footprint, zero Slate hit-test entries). `SidebarRect` is zeroed so `IsPointInHUDChrome` returns `false` and 100% of clicks pass through to the 3D dungeon underneath. |

---

## 7. Phased Workstreams, Dependencies, Ownership & Risks

### 7.1 Dependency Graph

```text
  [WS1: DevilCore 15+ Species, Manifests & 2.5D Asset Pipeline]
                 |                               |
                 v                               v
  [WS2: DPI Config & Pure C++ Slate UI]   [WS3: 3D Heart Blood Channels]
                 \                               /
                  +--------------+--------------+
                                 |
                                 v
        [WS4: Controller, Debug API & Multi-Res Acceptance Suites]
```

### 7.2 Workstream Breakdown & Disjoint File Ownership

| Workstream | Concrete Deliverables | Disjoint Owned Files |
|---|---|---|
| **WS1: `DevilCore` 15+ Species, Manifests & 2.5D Asset Pipeline** | Expand `SpeciesId` (`0..14`, `Count=15`), `Creature::initSpeciesDefaults`, `RosterUtils` (`epithetsForSpecies`, display/role names, `allHireableSpecies`), `SaveSerializer` strict reject on unknown species; add 9 recruitable species to `creatures.json` (`ICO_ANIM_Unit_Brute.png` preserved) + update `validate_manifests.py:86` (`< 15`) + create `unit_portraits.json`; refactor `build_variant_c_25d_assets.py` (Blender portrait booth + cleared rings + breakout FX -> combined + split layers for 15+ units) & `ue5_import_gothic_assets.py` (`used_with_instanced_static_meshes=True`, `used_with_nanite=True`); extend `UI_STYLE_SHEET_C.html` (816 lines) in place; import OFL fonts & build `M_UI_*` materials. | `Source/DevilCore/Public/Core/CoreTypes.hpp`, `SaveSerializer.hpp`, `Source/DevilCore/Private/Core/Creature.cpp`, `RosterUtils.cpp`, `SaveSerializer.cpp`, `data/manifests/creatures.json`, `data/manifests/unit_portraits.json`, `tools/validate_manifests.py`, `tools/build_variant_c_25d_assets.py`, `tools/ue5_import_gothic_assets.py`, `docs/design/UI_STYLE_SHEET_C.html`, `unreal/DevilApproaches/Content/DevilApproaches/UI/**` |
| **WS2: DPI Config & Pure C++ Slate UI Overhaul** | Add `"Slate"`, `"SlateCore"` to `DevilApproaches.Build.cs`; add 5-point `UIScaleCurve` + `RenderFocusRule=Never` (`[/Script/Engine.UserInterfaceSettings]`) to `DefaultEngine.ini` + add `/Game/DevilApproaches/UI/{Fonts,Materials,Portraits,Chrome,Icons,IconsAnim}` & `/Game/DevilApproaches/Materials` to `DirectoriesToAlwaysCook` + `data/manifests/unit_portraits.json` to `DirectoriesToAlwaysStageAsUFS` in `DefaultGame.ini`; implement `SDevilApproachesRootWidget`, `SDevilTopBar`, `SDevilCommandSidebar`, `SDevilUnitMedallion`, `SDevilObjectivesCard`, `SDevilMenuDropdown`, `SDevilTooltipLayer`, modals under `Source/DevilApproaches/{Public,Private}/UI/`; refactor `ADevilApproachesHUD` (`EndPlay` removal, `GetRenderBoundingRect` physical pixel chrome check, compatibility bridge). | `unreal/DevilApproaches/Config/DefaultEngine.ini`, `unreal/DevilApproaches/Config/DefaultGame.ini`, `Source/DevilApproaches/DevilApproaches.Build.cs`, `Public/DevilApproachesHUD.h`, `Private/DevilApproachesHUD.cpp`, `Public/UI/*.h`, `Private/UI/*.cpp` |
| **WS3: 3D Dungeon Heart Blood Channels** | Add `ENV_HEART_SHRINE_DAIS.glb` (`r >= 115 cm` cutout clearing `PlinthActor`, `Z = -1.0..+32.0 cm` skirt, `45°` diagonal troughs + cardinal archways/piers) to `generate_gothic_assets.py`; create `MPC_DungeonHeart`, `M_BloodChannel_Flow`, `M_Floor_HeartChannel`, and upgrade `M_Floor_Claimed` (`1.0 - SmoothStep(220.0, 520.0, r)`) via `ue5_import_gothic_assets.py` (coordinated with WS1); update `DevilApproachesGameMode.cpp` (init `MPC_DungeonHeart` at `t=0`, `HeartSimTimeAccum` pause-freeze, dais spawn, pillar/brazier pier clearance, `CastShadows=false`); split `HazardFloorInstances` from `RoomHeartInstances` across all 4 `FChunkHISMSet` methods and set `ChunkRoomHeart` `bCastShadow = false` in `ChunkVisualBuilder.{h,cpp}`. | `Private/DevilApproachesGameMode.cpp`, `Public/ChunkVisualBuilder.h`, `Private/ChunkVisualBuilder.cpp`, `tools/generate_gothic_assets.py` (Heart dais mesh only), `Content/DevilApproaches/Materials/MPC_DungeonHeart*`, `M_BloodChannel_Flow*`, `M_Floor_HeartChannel*`, `M_Floor_Claimed*` |
| **WS4: Controller, Debug API & Verification Suites** | Extend `DungeonPlayerController.cpp` (`SetInputMode(FInputModeGameAndUI)` in `BeginPlay`, 15-species rig/speed/hire/`TargetH`/`bCombatDefender` routing onto `CHR_C02..C05`, `>= 235 cm` Heart keep-out, `CREW` hover wheel accumulator, `QuickLoad`/`RestartAfterOutcome` `MPC` refresh, `SyncHUDAndAudio` objective labels); extend `DebugRuntimeApiSubsystem.cpp` (15-species `spawn` tokens, `res <W> <H>` resolution command, `GetRenderBoundingRect()` physical-pixel `uiLayout` rects + `crewCatalogCount` + `clippedLabelCount` + `overlapCount` in `GET /api/state`); upgrade `tests/test_variant_c_sidebar.py`, `tests/test_unified_overhaul_acceptance.py`, and `docs/production/TEST_PLAN.md`. | `Public/DungeonPlayerController.h`, `Private/DungeonPlayerController.cpp`, `Public/DebugRuntimeApiSubsystem.h`, `Private/DebugRuntimeApiSubsystem.cpp`, `tests/test_variant_c_sidebar.py`, `tests/test_unified_overhaul_acceptance.py`, `docs/production/TEST_PLAN.md` |

### 7.3 Key Technical Risks & Mitigations

| Risk | Impact | Concrete Mitigation |
|---|---|---|
| **Slate widget focus stealing controller hotkeys** | `[1]`–`[6]`, `[Tab]`, `[Space]`, `WASD` stop firing after clicking HUD. | Enforce `.IsFocusable(false)` on all Slate controls; call `SetInputMode(FInputModeGameAndUI)` in `ADungeonPlayerController::BeginPlay()`; verify via live Windows input in `test_variant_c_sidebar.py` (`Tab` after click). |
| **Hardcoded coordinates breaking `test_variant_c_sidebar.py`** | Clicking `(1555, 43)` or `(1540, 550)` misses under new DPI scale or layout. | Emit exact `uiLayout` client-pixel rects (`headerToggleRect`, `crewRosterToggleRect`, `crewMedallionRects`) from `GET /api/state` and read them dynamically in `test_variant_c_sidebar.py`. |
| **Blood channel seam or clipping with pillars/braziers** | `±190 cm` pillars/braziers intersect blood troughs; seam between dais and floor tiles. | Route primary sculpted channels at `45°/135°/225°/315°`, seat pillars/braziers on raised cardinal piers (`Z = +28 cm` or `r = 250 cm`), and drive both `M_Floor_HeartChannel` and `M_Floor_Claimed` from identical `AbsoluteWorldPosition.XY - MPC_DungeonHeart.HeartWorldXY.XY` polar math. |
| **Save-game regression from 15 `SpeciesId` enum values** | Existing v2/v3 saves or fuzz tests fail validation. | Keep `SpeciesId` `0..5` invariant (`uint8_t`), strictly reject (`return false`) out-of-range `SpeciesId >= SpeciesId::Count` on `SaveSerializer::deserializeSnapshot`, and run `bash tools/run_core_tests.sh`. |
| **15-unit portrait visual inconsistency** | Units #7–#15 look out of place next to Variant C units #1–#6. | Render #7–#15 inner busts through a fixed Blender studio booth from cleared `CHR_C02..C05` rigs, composite inside the 5 cleared `RING_PORTRAIT_*_C.png` frames, and inspect all 15 side-by-side in `UI_STYLE_SHEET_C.html`. |

---

## 8. Verification & Acceptance Strategy

### 8.1 Extending Existing Automated Suites

1. **`tests/test_unified_overhaul_acceptance.py` Extensions:**
   - `--static`:
     - Confirm `DefaultEngine.ini` preserves `r.Shadow.Virtual.Enable=0` **and** defines the 5-point `[/Script/Engine.UserInterfaceSettings]` `UIScaleCurve` (`720`, `900`, `1080`, `1440`, `2160`).
     - Confirm `CHR_C06_DEVIL_GATE_MASTER` and `CIN_INTRO_S39_KF` remain excluded across all new C++/Python/Content files.
     - Confirm `MPC_DungeonHeart`, `M_Floor_HeartChannel`, `M_BloodChannel_Flow`, `ENV_HEART_SHRINE_DAIS`, `HazardFloorInstances` split, and `>= 15` unit portrait manifests/textures exist; confirm `CastShadows=false` / `SetCastShadow(false)` in `DevilApproachesGameMode.cpp` and `ChunkVisualBuilder.cpp`.
     - Expand `VALID_SPECIES_NAMES` and `EXPECTED_UNIT_SPRITES` to validate all 15 hireable species.
   - `--style-sheet`:
     - Validate `docs/design/UI_STYLE_SHEET_C.html` (in addition to `UI_STYLE_SHEET.html`) for zero broken `./assets/` links, `>= 15` unit portrait cards, and clean headless Edge/Chrome DOM + screenshot capture (`0` 404s).
   - `--live-api`:
     - Assert `crewCatalogCount >= 15`, `uiLayout` rect validity (`clippedLabelCount == 0`, `overlapCount == 0`), `blood on/off/toggle`, `speed 0` pause freeze, `options open/close` pause lock, `sidebar`, `roster`, and `spawn` across new species tokens.

2. **`tests/test_variant_c_sidebar.py` Extensions:**
   - **Backward-Compatible CLI & Multi-Resolution Mechanism:** Retain `python tests/test_variant_c_sidebar.py <port>` (defaults to `1600×900` client assertion) while adding `--res WxH` and `--all-resolutions`. In `--all-resolutions` mode, the test invokes the `res <W> <H>` debug API command (`DebugRuntimeApiSubsystem` executing `UGameUserSettings::SetScreenResolution` + `ApplyResolutionSettings(false)` / `r.SetRes`) across `1280×720`, `1600×900`, `1920×1080`, `2560×1440`, `3840×2160` (and verifies `GetClientRect` matches each target; packaged fullscreen builds are additionally verified via explicit `-ResX/-ResY -fullscreen` launches).
   - **Dynamic `uiLayout` Targeting & 3-State Click Gating:**
     - Query `GET /api/state` -> `uiLayout.sidebarRect`, `uiLayout.headerToggleRect`, `uiLayout.crewRosterToggleRect`, `uiLayout.crewMedallionRects`, `uiLayout.buildOrderRects` (all physical viewport client pixels via `FGeometry::GetRenderBoundingRect()`).
     - Verify **Expanded** state: clicking `crewRosterToggleRect` opens Roster (`crewRosterOpen == True`); close Roster; clicking `headerToggleRect` starts collapse.
     - Verify **Mid-Transition** state (`~0.12s` after clicking `headerToggleRect`): re-query live `GET /api/state` -> `uiLayout` and click inside the **live mid-slide** `uiLayout.sidebarRect` (e.g., live mid-slide `buildOrderRects[4]` or live `crewRosterToggleRect`, NOT stale pre-collapse expanded coordinates below the sliding drawer) -> assert `crewRosterOpen == False` and `crewCount` / `gold` unchanged (proving `HitTestInvisible` mid-slide gating).
     - Verify **Fully Tucked** state (`~0.55s` after click): assert `sidebarCollapsed == True`; click the cached expanded `crewRosterToggleRect`, `crewMedallionRects[0]`, and `buildOrderRects[0]` -> assert zero UI reactions (`crewRosterOpen == False`, `crewCount` / `gold` unchanged).
     - Press `Tab` (`0x09`) -> assert `sidebarCollapsed == False` (`Expanded` restored) and `crewRosterToggleRect` opens Roster again.

### 8.2 Concrete 5-Resolution × 3-Drawer-State Capture & Check Matrix

Run across windowed (`1280×720`, `1600×900`) and fullscreen (`1920×1080`, `2560×1440`, `3840×2160`) launches (using `-ResX=<W> -ResY=<H>` `-windowed` / `-fullscreen` + `DebugRuntimeApiSubsystem`):

| Resolution | Mode | Scale | Drawer States Captured | Required Functional & Visual Checks (`TEST_PLAN.md` + `ART_BIBLE.md`) |
|---|---|---:|---|---|
| `1280×720` | Windowed | `0.720` | `Expanded`, `Mid-Transition`, `Tucked`, `Blood OFF`, `Heart Peak/Trough` | Zero clipped labels (`clippedLabelCount == 0`), zero HUD overlaps (`overlapCount == 0`), Top Bar fits with slack (`1662u <= 1777.8u`), `Objectives` & hover pill non-overlapping, hidden/transitioning tiles reject clicks, `ART_BIBLE.md` 720p bevels/recesses/contact shadows legible without washing out dungeon view. |
| `1600×900` | Windowed | `0.850` | `Expanded`, `Mid-Transition`, `Tucked`, `CREW Page 1..5`, `Roster [C]` | `test_variant_c_sidebar.py <port>` passes live Windows input (`headerToggleRect`, mid-slide & tucked click rejection, `Tab` reopen, `Roster [C]`), mouse wheel over `CREW` cycles pages without camera zoom. |
| `1920×1080` | Fullscreen | `1.000` | `Expanded`, `Mid-Transition`, `Tucked`, `Heart Peak/Trough`, `Options [O]` | 1:1 reference framing vs uploaded target image (`media_1798292929111_d92b1566.jpg`); 3D Heart dais & `3×3` + `5×5` blood channels pulse synchronously on lub-dub beat and freeze cleanly under `[Space]` / `Options [O]`. |
| `2560×1440` | Fullscreen | `1.333` | `Expanded`, `Mid-Transition`, `Tucked` | Crisp vector typography (`F_GothicSerif` / `F_GothicTabular`), zero sub-pixel rim gaps, `uiLayout` rect hit-testing exact. |
| `3840×2160` | Fullscreen | `2.000` | `Expanded`, `Mid-Transition`, `Tucked` | Full `2.0×` proportional scaling (no `1.85` clamp shrink), `TEST_PLAN.md` 4K HUD legibility gate satisfied. |

### 8.3 Mandatory Regression Gates (Every Implementation Milestone)

- `python tools/validate_manifests.py` — validates `>= 15` recruitable species, acyclic `research_tree.json` prerequisites, 15×11 rooms, and asset provenance.
- `bash tools/run_core_tests.sh` (via WSL) — compiles `DevilCore` + tests under `-std=c++20 -Wall -Wextra -Werror` and verifies all simulation, species, and `SaveSerializer` invariants.
- `python tools/run_first_playable_qa.py` — verifies manifest/cinematic/audio validators, `run_core_tests_wsl`, 8 SFX WAVs, 4 cleared FBXs (`C02..C05`), and `CHR_C06_DEVIL_GATE_MASTER` exclusion.
- `python tests/test_unified_overhaul_acceptance.py --all` — verifies static guardrails, `UI_STYLE_SHEET_C.html`, and live runtime API.
- `python tests/test_variant_c_sidebar.py <port> --all-resolutions` — verifies live Windows input, 3-state drawer click-gating, and `uiLayout` zero-clip/zero-overlap invariants across all 5 resolutions.
