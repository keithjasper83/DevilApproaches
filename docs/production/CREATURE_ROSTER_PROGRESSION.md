# Devil Approaches — Full Creature Roster & Progression

**Authoritative Data:** [creature_progression.json](../../data/manifests/creature_progression.json)  
**Base Manifest:** [creatures.json](../../data/manifests/creatures.json)

## 1. Level 1–20 XP Curve (5-Hour 1× Skirmish Target)
- **Level Cap:** `20` (`21,240` total XP)
- **Monotonic Curve:** Every level requires strictly more XP than the previous (`120`, `160`, `220`, `280`, `360`, ..., `2,900` for Lv 19→20).
- **Skirmish Endgame:** Standard skirmishes resolve at `18,000s` (5 hours at 1× speed); Victory if Heart HP > 0, Defeat if Heart HP ≤ 0, deterministic tie-break on Heart HP → active crew + rooms → Gold.
- **Anti-Farming:** Idle ticks, cancelled orders, repeat discoveries, and no-op cycles grant `0` XP. Late recruits receive a `1.35×` catch-up XP multiplier.

## 2. Creature-by-Room Progression Matrix

| Species ID | Role | Primary Upgrade Rooms | Ordinary Need Rooms |
| :--- | :--- | :--- | :--- |
| `sp_delver` | Worker | Fieldwork, Forge | Lair, Animal Pen |
| `sp_ironclad` | Heavy Defender | Training Chamber | Lair, Animal Pen |
| `sp_nightrunner` | Scout | Fieldwork, Training Chamber | Lair |
| `sp_glyphscribe` | Caster | Archive, Ritual Chamber | Lair |
| `sp_arbalest` | Ranged DPS | Training Chamber | Lair |
| `sp_ashmarshal` | Support Commander | Training Chamber | Lair |
| `sp_deepsapper` | Demolitions | Forge, Fieldwork | Lair |
| `sp_runesmith` | Crafter | Forge | Lair |
| `sp_alchemist` | Support / Debuff | Archive, Ritual Chamber | Lair |
| `sp_cryptwarden` | Heavy Defender | Training Chamber, Ritual Chamber | Lair |
| `sp_houndmaster` | Beast Handler | Animal Pen, Training Chamber | Lair |
| `sp_veilweaver` | Caster | Archive, Ritual Chamber | Lair |
| `sp_pionier` | Engineer | Forge, Fieldwork | Lair |
| `sp_omenseer` | Support Caster | Archive, Ritual Chamber | Lair |
| `sp_pyreexec` | Heavy DPS | Training Chamber | Lair, Animal Pen |
