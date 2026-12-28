# Devil Approaches — Combat Animation Brief

**Status:** Designed (implementation pending; damage remains authoritative in `DevilCore::CampaignSim`).  
**Scope:** Every combat-capable crew and enemy archetype in Devil Approaches, covering both **RTS zoom** and **Eyes (first-person)** readability.

---

## 1. Authoritative Simulation Boundary
- All hit detection, damage, stagger thresholds, retreat triggers, and death are computed deterministically in `devil::core::CampaignSim::tickCombat(float dt)` (20 Hz fixed tick).
- Unreal skeletal actors (`ASkeletalMeshActor` driven by `ADungeonPlayerController::SyncUnitActors`) are **purely visual**: they read authoritative unit state, position, facing, and combat events from `UDungeonSimSubsystem` and trigger montages/sequences without driving gameplay outcomes.

---

## 2. Archetypes & Rig Mapping

| Archetype | Role | Rig Folder (`Content/DevilApproaches/Characters/`) | Usable Clips | Missing / Needed Clips |
| :--- | :--- | :--- | :--- | :--- |
| **Ironclad Brute, Runesmith, Crypt Warden** | Heavy Melee / Tank | `CHR_C02_COMMANDER_MASTER` | `Idle`, `Walk`, `Dig`, `Celebrate`, `Attack` | `Alert`, `ReadyStance`, `HitReact`, `Stagger`, `Retreat`, `Death` |
| **Delver, Vein Stalker, Deep Sapper, Hound Master, Iron Pionier** | Light Melee / Skirmisher / Worker | `CHR_C04_OVERSEER_MASTER` | `Idle`, `Walk`, `Dig`, `Celebrate`, `Attack` | `Alert`, `ReadyStance`, `HitReact`, `Stagger`, `Retreat`, `Death` |
| **Cinder Arbalest, Ash Marshal, Pyre Executioner** | Ranged / Crossbow / Pyre | `CHR_C05_ENVOY_MASTER` | `Idle`, `Walk`, `Dig`, `Celebrate`, `Attack` | `Alert`, `ReadyStance`, `Aim`, `Reload`, `HitReact`, `Stagger`, `Retreat`, `Death` |
| **Glyph Scribe, Blight Alchemist, Veil Weaver, Omen Seer** | Caster / Support | `CHR_C03_ARCHIVIST_MASTER` | `Idle`, `Walk`, `Dig`, `Celebrate`, `Attack` | `Alert`, `ReadyStance`, `CastWindup`, `HitReact`, `Stagger`, `Retreat`, `Death` |
| **Raiders / Hostile Pockets** *(Scout, Bruiser, Arbalest)* | Enemy Wave / Spatial | Shares `CHR_C02` / `CHR_C04` / `CHR_C05` rigs (or dedicated enemy retargets) | `Idle`, `Walk`, `Attack` | `Alert`, `HitReact`, `Stagger`, `Death` |

**Retargeting:** All four master rigs share a compatible humanoid biped hierarchy (`_Armature`), allowing shared `HitReact`, `Stagger`, `Retreat`, and `Death` sequences to be retargeted across archetypes if authored once per weight class (Heavy / Light / Ranged / Caster).

---

## 3. State Machine & Transitions

```text
Idle ──(enemy in aggro range)──> Alert ──(0.25s)──> Approach ──(in attack range)──> ReadyStance
  ^                                                                                      │
  │ (no targets / combat end)                                                            v
ReturnToIdle <──(recovery)── [Melee: WindUp -> Contact -> Recovery] / [Ranged: Aim -> Release -> Reload]
                                    │                                    │
                                    └──(damage taken >= threshold)──> HitReact / Stagger
                                    └──(morale/HP low)──────────────> Retreat
                                    └──(HP <= 0)────────────────────> Death (terminal)
```

---

## 4. Timing, Markers & Readability

| State | Duration (sec / frames @ 30fps) | Markers / Events | Facing & Movement | RTS Zoom Readability | Eyes (1st-Person) Readability |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Alert** | `0.25s` (8f) | `SFX_Alert` at `0.05s` | Snap-turn toward threat (`720 deg/s`) | Sharp head/torso turn + brief weapon raise | Clear chest/shoulder flare |
| **Approach** | Variable | Footstep notifies | Move along `Pathfinder` path; face velocity | Exaggerated stride + weapon held forward | Smooth bob, no foot sliding |
| **Ready Stance** | `0.20s`–`0.40s` loop | — | Continuously face target | Distinct combat crouch/guard vs relaxed `Idle` | Weapon visible in lower-right periphery |
| **Melee Wind-Up** | `0.30s` (9f) | `0.00s` start | Locked on target | High overhead/backswing silhouette | Clear telegraph before swing |
| **Melee Contact** | `0.10s` (3f) | `Notify_HitContact` at `0.32s` | Forward lunge (`30 cm`) | Crisp arc + spark/impact VFX at contact | Camera micro-shake + hitstop feel |
| **Melee Recovery** | `0.35s` (11f) | — | Return to `ReadyStance` | Follow-through settle | Smooth return to guard |
| **Ranged Aim** | `0.35s` (11f) | — | Track target yaw | Raised crossbow/staff silhouette | Steady aim posture |
| **Ranged Release** | `0.10s` (3f) | `Notify_ProjectileSpawn` at `0.35s` | Locked | Muzzle/bolt flash | Recoil kick |
| **Ranged Reload** | `0.65s` (20f) | `SFX_Reload` at `0.55s` | Can strafe/step back | Distinct crank/draw motion | Visible reload cycle |
| **Hit Reaction** | `0.25s` (8f) | `SFX_Hit` at `0.00s` | Brief knockback (`15 cm`) | Upper-body flinch + brief emissive flash | Screen-edge vignette pulse |
| **Stagger** | `0.60s` (18f) | Interrupts wind-up/aim | Rooted | Deep hunch + weapon drop | Heavy sway |
| **Retreat** | Variable | — | Face away from threat, flee toward Heart | Fast hurried run | Rapid footsteps |
| **Death** | `0.85s` (26f) | `Notify_DeathComplete` at `0.85s` | Collapse in place | Clear fall-to-ground silhouette | Fade/exit Eyes to RTS |
| **Return to Idle** | `0.30s` (9f) | — | Blend to `Idle` | Weapon lowered | Relaxed posture |

---

## 5. Implementation Status
- **Designed:** Full state machine, timings, markers, and archetype rig mapping above.
- **Implemented:** Existing `Idle`, `Walk`, `Dig`, `Celebrate`, and `Attack` single-node `UAnimSequence` playback in `ADungeonPlayerController::SyncUnitActors`. Full combat montage graph, `HitReact`, `Stagger`, `Retreat`, `Death`, and spatial enemy actors remain **pending** (see `walkthrough.md`).
