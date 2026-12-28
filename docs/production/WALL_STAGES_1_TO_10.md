# Devil Approaches — Dungeon Wall Stages (0 to 10)

This specification defines the 10-stage dungeon wall fortification system implemented in `DevilCore` (`WorldGrid`, `Creature`, `CampaignSim`, `SaveSerializer` v4) and rendered across 3 sculpted visual tiers in `AChunkVisualBuilder`.

---

## 1. Data Model & Progression Rules (`DevilCore`)

- **Field:** `CellState::wallLevel` (`uint8_t`, range `0..10`) in `WorldGrid.hpp`.
- **Save Compatibility (`SaveSerializer` v4):**
  - `v4` serializes `wallLevel` directly per cell (`0..10`, clamped on deserialize).
  - `v2` / `v3` saves derive `wallLevel = fortified ? 1 : 0` on load.
- **Mutations (`WorldGrid`):**
  - `WorldGrid::fortifyTile(x, y, faction)`: Converts an adjacent Neutral or owned excavatable wall (`Material::Dirt`, `OreVein`, `GoldSeam`, `Rubble`, `FungalGround`, `WaterSeep`) to `fortified = true`, `wallLevel = max(1, wallLevel)`, `condition = 1000`.
  - `WorldGrid::upgradeWallTile(x, y, faction)`: Requires `fortified == true`, `owner == faction`, and `wallLevel < 10`; increments `wallLevel` by `+1` and restores `condition = 1000`.
  - `WorldGrid::digTile(x, y)`: Resets `fortified = false` and `wallLevel = 0`.
- **Auto-Fortify & Upgrade Queue (`CampaignSim`):**
  - **Pass 1 (`wallLevel == 0`):** When no Player `Dig`, `Haul`, `Deposit`, `Claim`, `TendPen`, or `Fortify` jobs are active/queued, `scanAndQueueAutoFortify()` queues one `JobKind::Fortify` (`priority = 40`, `requiredWork = 6000`) on the nearest unfortified perimeter `Dirt` tile adjacent to reachable Player floor.
  - **Pass 2 (`wallLevel 1..9 -> 10`):** Once all Pass-1 perimeter dirt is fortified, idle Delvers upgrade the lowest-level Player fortified wall (`wallLevel < 10`, tie-broken by closest Manhattan distance to the Heart), or any tile queued explicitly via `CampaignSim::queueWallUpgrade(coord)`.
  - **Multi-Worker Cooperative Rate:** `Creature::sharedWallUpgradeRate(workers) = 1.0 + 0.33 * max(0, workers - 1)`.

---

## 2. Stage-by-Stage Table (Levels 0 to 10)

The base work duration follows `Creature::wallUpgradeDurationSeconds(targetLevel) = 60.0 + 540.0 * (targetLevel - 1) / 9.0` (scaled to `JobRecord::requiredWork = round(durationSec * 100)` against the worker's `120 + 20 * digging` work/sec rate).

| Stage (`wallLevel`) | Visual Tier | Architectural Name | Base Duration (`wallUpgradeDurationSeconds`) | `requiredWork` (`Fortify` Job) | Structural Condition (`CellState::condition`) | Visual & Material Treatment (`ChunkVisualBuilder`) |
|---:|---|---|---:|---:|---|---|
| **0** | Unfortified | Raw Excavated Earth | — | — | `1000` (raw) | Rough organic dirt/earth variant (`WallInstances` / `WallVarBInstances`), no masonry trim |
| **1** | **Tier 1** | Reinforced Dirt & Timber I | `60.0 s` | `6,000` | `1000` | Shored earth face with rough timber bracing posts and iron corner pegs |
| **2** | **Tier 1** | Reinforced Dirt & Timber II | `120.0 s` | `12,000` | `1000` | Double timber cross-braces, packed stone footing, slightly taller slab scale |
| **3** | **Tier 1** | Reinforced Dirt & Timber III | `180.0 s` | `18,000` | `1000` | Heavy timber cribbing with iron straps and recessed dirt-stone mortar seams |
| **4** | **Tier 2** | Dressed Basalt I | `240.0 s` | `24,000` | `1000` | Dressed dark basalt ashlar blocks replacing raw earth, recessed mortar joints |
| **5** | **Tier 2** | Dressed Basalt II | `300.0 s` | `30,000` | `1000` | Coursed basalt ashlar with beveled plinth base and iron sconce brackets |
| **6** | **Tier 2** | Dressed Basalt III | `360.0 s` | `36,000` | `1000` | Reinforced basalt pilasters at tile corners and crimson-tinted mortar inlay |
| **7** | **Tier 2** | Dressed Basalt IV | `420.0 s` | `42,000` | `1000` | Heavy beveled basalt masonry with upper cornice cap and iron tie-plates |
| **8** | **Tier 3** | Sovereign Bastion I | `480.0 s` | `48,000` | `1000` | Monumental sculpted bastion wall with flared buttress base and brass/iron trim |
| **9** | **Tier 3** | Sovereign Bastion II | `540.0 s` | `54,000` | `1000` | High-relief sovereign pilasters, carved gothic cresting, and deep metallic sheen |
| **10** | **Tier 3** | Sovereign Bastion III (Apex) | `600.0 s` | `60,000` | `1000` | Full Sovereign Bastion apex: crowned parapet trim, crimson-bronze inlays, maximum height/mass |

---

## 3. Sculpted Visual Tiers (`AChunkVisualBuilder`)

1. **Tier 1 (`wallLevel` 1–3) — Reinforced Dirt / Timber:**
   - Warm earthy timber & packed soil palette; progressive scale step (`0.96 -> 1.00`) and timber reinforcement trim.
2. **Tier 2 (`wallLevel` 4–7) — Dressed Basalt / Fortified:**
   - Clean cut basalt blocks (`SM_FortifiedWall` / dressed masonry mesh) with sharper bevels, deeper roughness contrast, and per-level height/trim progression.
3. **Tier 3 (`wallLevel` 8–10) — Sovereign Bastion:**
   - Heavy gothic bastion profile with buttressed base, dark metallic trim accent, and apex crown relief at `wallLevel == 10`.
