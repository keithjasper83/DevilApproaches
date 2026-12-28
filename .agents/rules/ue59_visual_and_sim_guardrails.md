---
trigger: always_on
description: Preserve the Unreal 5.9 rendering invariants, deterministic simulation, and asset provenance holds.
---

# UE 5.9 & DevilCore Guardrails

- **No Full-Map HISM Clears:** Never call `ClearInstances()` across the entire grid or recreate `UMaterialInstanceDynamic` objects on single-tile mutations. Cache materials once and update only dirty chunks/tiles.
- **No Coplanar Stacked Cubes:** Render **one** floor slab per tile (selected by priority: Room > Player > Enemy > Neutral) with non-overlapping Z separation; never stack coplanar `BasicShapes/Cube` layers that cause z-fighting or checkerboard leaks.
- **3D Picking & Mouse Wheel:** Always use `GetHitResultUnderCursor` (with wall-top `Z` fallback) for 3D tile games—never raycast only `Z = 0` behind tall walls. Read `GetInputAxisKeyValue(EKeys::MouseWheelAxis)` for zoom instead of `WasInputKeyJustPressed(MouseScrollUp/Down)`.
- **Use Imported Skeletal Assets:** When rigged `SkeletalMesh` + `AnimSequence` assets exist in `Content/DevilApproaches/Characters/`, spawn `ASkeletalMeshActor` and drive animations (`Idle`, `Walk`, `Dig`, `Celebrate`, `Attack`) rather than static `.glb` meshes.
- **Fixed-Tick Accumulators & Reachable Queues:** Never clamp sub-second deltas with `std::max(1, int(dt * rate))` in a 20 Hz tick—always use float accumulators. Always check `Pathfinder::isReachable()` before blocking a worker on job `#1`.
- **Provenance Holds:** Never re-add `CHR_C06_DEVIL_GATE_MASTER` or `CIN_INTRO_S39_KF` to active importers/spawners until formally cleared.
