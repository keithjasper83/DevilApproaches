# Devil Approaches — Economy & Balance Specification

## 1. Deterministic Fixed-Point Resource Model

All resource quantities in `DevilCore` use signed 64-bit integers scaled by **`1000` (milli-units)** (`1.000` displayed = `1000` raw) to guarantee exact accounting, atomic transactions, and zero floating-point drift.

| Resource ID | Category | Primary Sources | Primary Sinks | Default Starter Cap |
|---|---|---|---|---|
| `gold` | Currency | Ore mining/smelting, tribute, loot | Wages, recruitment, training, upgrades, trade | 5,000 |
| `stone` | Construction | Excavating Dirt/SolidRock veins | Walls, room masonry, repairs | 2,000 |
| `ore` | Industrial | Finite `OreVein` cells | Forge tools, weapons, armor, traps, levels 4–10 | 1,000 |
| `fungal_timber` | Organic/Fuel | Fungal cavern harvests | Supports, beds, forge fuel, pen bedding | 1,000 |
| `food` | Sustenance | Animal pen harvest, fungal rations | Daily creature diets, training drills, emergencies | 800 |
| `water` | Sustenance | Underground springs, cisterns | Livestock, creatures, alchemy/forge cooling | 800 |
| `arcane_essence` | Arcane | Ritual chamber, relics, breach residue | Research, wards, portals, high-tier rituals | 400 |
| `knowledge` | Research | Archive study, interrogation, tablets | Tech tree unlocks, creature curricula | Uncapped |

### Core Accounting Invariants (Enforced by `DevilCore::Economy` + Fuzz Tests)

1. **No negative balance:** `balance >= reserved >= 0` at all times.
2. **No double-spend:** Reservations lock funds before worker haul/build begins; cancellation releases exact reservation.
3. **No duplication:** `commit()` transfers or consumes atomically; save/load preserves exact `balances`, `capacities`, and `reservations`.
4. **No generation from nothing:** Animal pen output requires living stock + feed + water + elapsed maturation ticks. Emergency ration conversion (e.g., fungal slurry at low morale penalty) prevents inescapable soft-locks.

## 2. Livestock Lifecycle (`animal_pen` → `feed_hall`)

- Stages: `Juvenile` → `Mature` → `Breeding` / `Harvestable` → `Spoiled` (if unrefrigerated/uncollected).
- Constraints: `density <= max_capacity_per_tile * room_tiles`, feed/water consumption per tick, sanitation decay → disease risk (mitigated by level upgrades & infirmary/vet staff).
- Alternative path: Low-morale fungal rations cover basic calories if livestock collapses, giving the player a visible recovery route instead of instant starvation loss.

## 3. Wage Cycle, Morale & Loyalty

- Pay period: Every `600` sim seconds (10 game-minutes at `1x`, configurable).
- Unpaid wage escalation:
  1. First missed cycle: Warning alert + morale drop (`-15`).
  2. Second missed cycle: Work speed `-30%`, refusal of non-critical jobs, loyalty drop (`-25`).
  3. Third missed cycle: Desertion, treasury theft attempt, or defection to rival/Nether.
- Recovery: Partial emergency payout, double rations, amnesty decree, or guard-post suppression (carries long-term fear/loyalty cost).

## 4. Progression Curves (Non-Exponential)

- Room upgrade cost scaling (base × level factor): smooth polynomial curve (`1.0, 1.35, 1.75, 2.2, 2.75, 3.4, 4.15, 5.0, 6.0, 7.2` relative to Level 1 base), plus research prerequisites at levels 3, 5, 7, 9, 10.
- Room output scaling: sublinear per level (`+18%` to `+22%` efficiency plus discrete station/synergy unlocks) balanced against rising maintenance/staff/power costs so Level 10 requires a healthy empire rather than trivial spam.
- Creature XP: `xp_to_next = 100 * level^1.65` with diminishing returns on trivial/repeated tasks and strict zero-XP guard on no-op actions or invulnerable targets.

## 5. Initial Balance & Fairness Guardrails

- Early-game grace period: `900 s` (`15 min` @ `1x`) before first lethal Nether breach (minor scout probes only after `480 s`).
- Starter map guarantee: ≥ `1,200` gold-equivalent ore, ≥ `600` stone, ≥ `1` water seep, and ≥ `1` fungal grove within 18 tiles of Dungeon Heart.
- Benchmark target: Run headless economic soak simulating 2 hours of `1x` ticks with zero negative/NaN/overflow states.
