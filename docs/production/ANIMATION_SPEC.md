# Animation Specification — Devil Approaches (P3 Rigging & UE 5.9 Pipeline)

## Overview
Cleared character masters (`.glb` in `M:\DevilApproaches_Masters\meshes\`) are rigged and animated headlessly in Blender 5.3.1 via `tools/blender_prepare_rig.py`, exported as FBX with embedded armature + Actions to `M:\DevilApproaches_Masters\rigged\<ASSET_ID>.fbx`, and imported into UE 5.9 via `tools/ue5_setup_anim_blueprint.py`.

> **Provenance Gate:** `CHR_C06_DEVIL_GATE_MASTER` is **HELD** (`REF_VISUAL_DIR_GATE_COLOSSUS`) and explicitly refused by both Blender and UE5 scripts.

## Scale, Pivot & Export Conventions
- **Humanoid profile:** `1.82 m` height (`182 cm` in UE5)
- **Brute profile:** `1.95 m` height (`195 cm` in UE5)
- **Pivot:** Bottom-center at world origin `(0, 0, 0)`, facing `-Y` in Blender (`+X` forward, `+Z` up on FBX export).
- **Frame Rate:** `30 FPS`
- **Triangle Cap (rig prep):** `25,000` tris default (decimated safely prior to automatic bone-heat weighting).
- **Skinning:** `ARMATURE_AUTO` with deterministic nearest-segment proximity fallback if bone-heat leaves >50% of vertices unweighted.
- **FBX Flags:** `add_leaf_bones=False`, `armature_nodetype='NULL'`, `apply_unit_scale=True`, `global_scale=1.0`, `bake_anim=True`, `bake_anim_use_nla_strips=False`, `bake_anim_use_all_actions=True`.

## Bone Hierarchy (23 bones, UE5-compatible names)
```
root (non-deforming)
└── pelvis
    ├── spine_01
    │   └── spine_02
    │       └── spine_03
    │           ├── neck_01
    │           │   └── head
    │           ├── clavicle_l → upperarm_l → lowerarm_l → hand_l
    │           └── clavicle_r → upperarm_r → lowerarm_r → hand_r
    ├── thigh_l → calf_l → foot_l → ball_l
    └── thigh_r → calf_r → foot_r → ball_r
```

## Procedural Action Table (30 FPS)
| Action | Frames | Duration | Loop | Purpose |
| :--- | :--- | :--- | :--- | :--- |
| `Idle` | 1–60 | 2.00 s | Yes | Breathing torso/head sway |
| `Walk` | 1–32 | 1.07 s | Yes | Opposed leg/arm stride with pelvis bob & twist |
| `Dig` | 1–36 | 1.20 s | Yes | Overhead wind-up and downward pickaxe strike |
| `Attack` | 1–28 | 0.93 s | No | Torso twist wind-up and right-arm swing |
| `HitReact` | 1–16 | 0.53 s | No | Recoil lean back with raised forearms |
| `Death` | 1–42 | 1.40 s | No | Knee buckle and backward collapse to ground |
| `Celebrate` | 1–48 | 1.60 s | Yes | Dual arms-up victory bounce |
| `Annoyed` | 1–40 | 1.33 s | No | Arms-out head shake |

## UE 5.9 AnimBlueprint & Blend Rules
Target folder per character: `/Game/DevilApproaches/Characters/<ASSET_ID>/`
- **BlendSpace1D (`BS_<ASSET_ID>_Locomotion`):** Axis `Speed` (`0–450 cm/s`) blending `Idle` (`0`) → `Walk` (`450`).
- **State Machine (`ABP_<ASSET_ID>`):**
  - `Locomotion` (default) → `Dig` (`bIsDigging == true`, `0.15s` blend)
  - `Locomotion` → `Attack` (`bAttackTriggered`, `0.08s` blend in, `0.15s` out)
  - `Any` (except `Death`) → `HitReact` (`bHitReact`, `0.05s` blend in, `0.12s` out)
  - `Any` → `Death` (`bIsDead == true`, `0.10s` blend, no exit transition)
  - `Locomotion` → `Celebrate` (`bIsCelebrating == true`, `0.20s` blend)
  - `Locomotion` → `Annoyed` (`bIsAnnoyed == true`, `0.15s` blend)
- **Additive/Slot Override:** Use `UpperBody` slot (branched at `spine_01`) for montage interrupts while keeping locomotion responsive.

## Recommended AnimNotifies
| Action | Frame | Notify Name | Trigger |
| :--- | :--- | :--- | :--- |
| `Walk` | 9, 25 | `AN_Footstep_L` / `AN_Footstep_R` | Dust decal & footstep SFX |
| `Dig` | 20 | `AN_DigImpact` | Ore spark VFX, rock hit SFX, mining tick |
| `Attack` | 14 | `AN_AttackHitWindow` | Melee damage query & swoosh SFX |
| `HitReact` | 5 | `AN_HitFlinch` | Optional hit flash |
| `Death` | 26, 42 | `AN_BodyImpact` / `AN_DeathComplete` | Fall thud SFX / ragdoll or despawn hook |
| `Celebrate` | 12, 36 | `AN_CheerPulse` | Optional morale emote VFX |
