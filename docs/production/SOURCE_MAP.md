# Devil Approaches source map

Start with [Visual Finish](VISUAL_FINISH.md) for the current pass. Search for exact definitions in the [generated symbol index](SYMBOL_INDEX.md). The Unreal project is the runtime. The root SFML sources and `tests/mocks/` are historical and used for equivalence tests.

| Area | Entry point and ownership |
| --- | --- |
| Startup, Heart scene and light | [DevilApproachesGameMode.cpp](../../unreal/DevilApproaches/Source/DevilApproaches/Private/DevilApproachesGameMode.cpp) owns scene assembly, Heart pulse and material parameters, brazier lights, and post-process. [Heart importer](../../tools/ue5_import_heart_materials.py) defines the generated Heart and floor material graphs. |
| Floor, walls, highlights, room lighting | [ChunkVisualBuilder.cpp](../../unreal/DevilApproaches/Source/DevilApproaches/Private/ChunkVisualBuilder.cpp) owns `RebuildChunk`, `SyncFromSubsystem`, `UpdateHoverReticle`, `UpdateDragSelectionPreview`, `UpdateSelectedRoomHighlight`, `SyncQueuedJobHighlights`, and `SyncRoomLights`. Meshes and materials are selected here from authoritative grid state. |
| Input, RTS / Eyes camera, unit actors | [DungeonPlayerController.cpp](../../unreal/DevilApproaches/Source/DevilApproaches/Private/DungeonPlayerController.cpp) owns `UpdateHoveredTile`, `CommitDragSelection`, `SyncUnitActors`, `EnterCreatureView`, `UpdateCreatureView`, `ExitCreatureView`, and Quick Save/Load. Reuse its current input dispatch and imported skeletal animation assets. |
| Simulation | [DungeonSimSubsystem.cpp](../../unreal/DevilApproaches/Source/DevilApproaches/Private/DungeonSimSubsystem.cpp) is the Unreal bridge. [CampaignSim.cpp](../../unreal/DevilApproaches/Source/DevilCore/Private/Core/CampaignSim.cpp) owns jobs and creature decisions, combat, outcomes, and orchestration of save/load. [WorldGrid.cpp](../../unreal/DevilApproaches/Source/DevilCore/Private/Core/WorldGrid.cpp) owns tile/material/visibility state. [EncounterDirector.cpp](../../unreal/DevilApproaches/Source/DevilCore/Private/Core/EncounterDirector.cpp) schedules natural raids. |
| HUD composition and layout | [DevilApproachesHUD.cpp](../../unreal/DevilApproaches/Source/DevilApproaches/Private/DevilApproachesHUD.cpp) mounts the Slate HUD and loads style resources. [SDevilApproachesRootWidget.cpp](../../unreal/DevilApproaches/Source/DevilApproaches/Private/UI/SDevilApproachesRootWidget.cpp) owns visibility, tooltip routing, selected creature, minimap placement, FPS badge, and layout telemetry. |
| HUD pieces | [SDevilTopBar.cpp](../../unreal/DevilApproaches/Source/DevilApproaches/Private/UI/SDevilTopBar.cpp) owns resources and the Heart bar. [SDevilCommandSidebar.cpp](../../unreal/DevilApproaches/Source/DevilApproaches/Private/UI/SDevilCommandSidebar.cpp) owns tools, crew scrollbar, and session controls. [SDevilUnitMedallion.cpp](../../unreal/DevilApproaches/Source/DevilApproaches/Private/UI/SDevilUnitMedallion.cpp) owns independent portrait/rim sizing and animated layers. [SDevilMinimapWidget.h](../../unreal/DevilApproaches/Source/DevilApproaches/Private/UI/SDevilMinimapWidget.h) owns the minimap paint and input path. |
| Options, display and outcome screens | [SDevilModals.cpp](../../unreal/DevilApproaches/Source/DevilApproaches/Private/UI/SDevilModals.cpp) owns display presets, monitor selection and preview, FPS preference, roster/glossary, and outcome presentation. Confirmed video settings go through `UGameUserSettings`. |
| Art and data | [HUD reference](../design/assets/hud_reference/HUD_Full_Reference.png), [Style Sheet C](../design/UI_STYLE_SHEET_C.html), [asset manifest](../../data/manifests/assets.json), [portrait manifest](../../data/manifests/unit_portraits.json), and its [runtime mirror](../../unreal/DevilApproaches/Content/DevilApproaches/Data/unit_portraits.json). The actual game loads compiled Unreal assets under `/Game/DevilApproaches/`. |
| Verification | [DebugRuntimeApiSubsystem.cpp](../../unreal/DevilApproaches/Source/DevilApproaches/Private/DebugRuntimeApiSubsystem.cpp) exposes loopback Development state and `uiLayout`. Use [Test Plan](TEST_PLAN.md) for native and pure C++ checks. |

## Refresh the index without a model

The checked-in index uses repository-relative paths and declaration/definition lines. It is a text lookup for agent sessions and does not depend on an IDE index. Generate or validate it locally:

```powershell
py -3.13 -m pip install tree-sitter==0.25.2 tree-sitter-cpp==0.23.4
py -3.13 tools/generate_symbol_index.py
py -3.13 tools/generate_symbol_index.py --check
```

For C++ language servers that consume a compilation database, generate the local Unreal database at the checkout root. UnrealBuildTool uses the project's installed MSVC toolchain. The database and its response files use host paths and should stay local.

```powershell
$ue = 'C:\Users\Keith\Epic Games\UE_5.9'
$project = (Resolve-Path 'unreal/DevilApproaches/DevilApproaches.uproject').Path
& "$ue\Engine\Build\BatchFiles\Build.bat" -Mode=GenerateClangDatabase DevilApproachesEditor Win64 Development "-Project=$project" "-OutputDir=$((Get-Location).Path)" '-Include=.../DevilApproaches/Source/...' -NoExecCodeGenActions -Compiler=VisualStudio2026
```

Antigravity discovers the root [AGENTS.md](../../AGENTS.md), workspace [guardrails](../../.agents/rules/ue59_visual_and_sim_guardrails.md), and [visual-finish skill](../../.agents/skills/devil-visual-finish/SKILL.md) from the repository. Use `/devil-visual-finish` or tell it to read the skill and execute Pass 1. The CLI on the Windows host supports `agy --effort none` for a session with the lowest configured reasoning effort. Running an agent still uses the chosen model and its applicable quota. These files require no model request to generate or refresh.
