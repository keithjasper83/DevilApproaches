---
trigger: always_on
description: Enforce Blender FBX NLA isolation, all-frame upright rig validation, and 1440p point-light shadow budget guardrails.
---

# Rigging, Animation Export & 1440p Lighting Guardrails

- **Blender FBX Export NLA Isolation & Full-Rig Keying:** Always keep NLA tracks muted (`track.mute = True`) when exporting with `bake_anim_use_all_actions=True` and `bake_anim_use_nla_strips=False`, call `reset_pose(arm_obj)` before `export_scene.fbx`, and key **all** armature bones across every non-Death action so unkeyed channels never inherit alphabetical action-bleed (e.g., `Death` `pelvis` `-86 deg` bleeding into `Idle`). On UE 5.9 re-import, clear the target character folder before `AssetImportTask` so Interchange does not retain stale `AnimSequence` tracks, and validate `head.z > pelvis.z` across **every** sampled frame of every non-Death clip (never only frame 0).
- **Point-Light Shadow Budget (2560 × 1440):** Never enable cubemap shadow casting (`SetCastShadows(true)` / `SetCastVolumetricShadow(true)`) on multiple secondary point lights simultaneously at 1440p. Keep at most one primary volumetric shadow-casting point light (`HeartLight`) paired with an angled directional light shaft, and keep all secondary wall/brazier/hand-lantern lights non-shadow-casting (`SetCastShadows(false)`, `SetCastVolumetricShadow(false)`).
