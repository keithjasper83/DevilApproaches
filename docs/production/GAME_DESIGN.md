# Devil Approaches — Game Design Document

## 1. Fantasy & Pillars

The player is a **dungeon master**, ruling a living subterranean empire from beneath the world—not a lone controllable avatar. The dungeon itself is the player's body; logistics, economy, morale, territory, and fortification are its vital organs.

1. **Ruling from Below:** Strategy camera orbit/pan/zoom/rotate with visual roof/wall cutaway, direct digging/claiming/fortification orders, and optional autonomous worker scheduling.
2. **Living Creatures, Not Icons:** Every recruitable creature species has persistent individual IDs, needs (hunger, fatigue, health, morale, loyalty, fear, discipline), diets, habitats, roles, XP, training, education, and research-linked progression.
3. **11-State Dynamic Rooms (0–10):** Arbitrary contiguous shapes expand, shrink, merge, and split seamlessly. Size drives station count and capacity; **level** (`0..10`) drives effectiveness, unlocks, machinery silhouettes, materials, and upkeep tradeoffs.
4. **Impending Dread:** Randomized Nether incursions, rival subterranean factions, and a milestone-driven escalation of the Devil's influence culminating in submit, deceive, oppose, or usurp endings.
5. **Adult Dark Gothic Tone:** PEGI 18-style mature horror centered on consequence, war, betrayal, attrition, and ambition. Entirely original world, factions, creatures, glyphs, and symbols.

## 2. Core Campaign Loop

1. Survey fogged strata → issue cancelable, prioritized dig/claim/fortify orders.
2. Workers excavate, discover veins, caves, relics, rival holdings, breeding grottos, and Nether fractures.
3. Extract, haul, store, and allocate resources; build and resize rooms connected by supply corridors.
4. Attract recruits through habitat infrastructure, pay wages, feed species-appropriate diets, assign roles, train, and research.
5. Read threat warnings, harden chokepoints, deploy traps and patrols, repel seeded incursions, repair damage, and seize territory.
6. Push into deeper strata, navigate infernal politics/alliances/betrayal as the Devil's shadow grows.
7. Confront the approaching sovereign via one of four strategic resolutions (Submit, Deceive, Oppose, Usurp).

## 3. World Simulation & Claim Rules

- **Authoritative 2D Grid:** Default tile = `200 cm` (2 m). Layers: material, topology, ownership, occupancy, visibility, structural condition, resource reserves, hazard metadata.
- **Materials:** `Bedrock` (indestructible), `SolidRock` (impassable/unmineable at base tier), `Dirt` (excavatable), `OreVein` (finite gold/iron/stone deposits), `Empty` (traversable), `Rubble`, `Lava`, `Water`, `Breach`.
- **Digging:** Only valid excavatable tiles adjacent to reachable owned/explored space. Exposes neighbors, alters nav/collision, may drop ore, collapse unstable strata, or breach hazards.
- **Claiming:** Propagates only along valid adjacency from owned tiles/heart; contested tiles flip ownership through work/combat. Isolated territory decays in morale/supply efficiency until reconnected. Claiming, room placement, fortification, and territory capture are distinct operations.
- **Map Validation:** Seeded generator guarantees connected starter cavern, reachable starter gold/food/stone veins, defensible chokepoints, and zero impossible starts (verified across ≥100 seeds).

## 4. Room Catalog (15 Types × Levels 0–10)

All 165 entries (15 rooms × levels 0–10) are defined in `data/manifests/rooms_0_to_10.json`.

| Room ID | Purpose | Key Constraint |
|---|---|---|
| `dungeon_heart` | Command seat, influence anchor, core defeat condition | Protected unique core; never destroyed by player resize |
| `treasury` | Gold vaulting, payroll distribution, theft defense | High security value; targeted by raids |
| `stockpile` | Bulk stone, ore, timber/fungus logistics & storage | Needs clear haul corridors |
| `lair` | Beds, rest, recovery, species-preferred habitats | Privacy/comfort affects morale & loyalty |
| `animal_pen` | Breed subterranean livestock (birth → age → harvest) | Requires feed, water, sanitation, density control, vet upkeep |
| `feed_hall` | Process harvested livestock/fungi into rations & distribute | Diet matching, spoilage timers, waste management |
| `training_chamber` | Drills, sparring, instructor-led skill growth | Costs time, food, equipment wear |
| `archive` | Research, teaching, deciphering relics & forbidden lore | Unlocks curricula & room specializations |
| `forge` | Tools, weapons, armor, traps, upgrade kits | Fuel/heat & ore consumption |
| `infirmary` | Treat injuries, disease, exhaustion, casualties | Reduces permanent loss after raids |
| `guard_post` | Patrol staging, readiness, choke defense supply | Extends alert response window |
| `ritual_chamber` | Arcane essence channeling, wards, risky pacts | Corruption/misfire risk at high levels |
| `gatehouse` | Fortified doors, chokepoint traps, breach containment | Controls enemy traversal |
| `recruitment_portal` | Attract & admit creature species matching room/reputation | Tied to kingdom state & wage reliability |
| `prison` | Hold captured enemies, interrogation, story flags | Escape/betrayal risk if underguarded |

### Common Level 0–10 Visual & Functional Ladder

- **0:** Cleared rough footprint, chalk/iron stakes; designated site only.
- **1:** Primitive stone & improvised fixtures; single core function unlocked.
- **2:** Organized surfaces & crude storage; increased capacity/reliability.
- **3:** Reinforced masonry & functional lighting; second station/role bonus.
- **4:** Dedicated apparatus & iron trim; higher throughput, lower waste.
- **5:** Monumental gothic accents & larger machinery; specialization choice & new ability.
- **6:** Advanced ironwork & integrated conduits; staff efficiency & resilience.
- **7:** Ritual engravings & specialist stations; advanced output/automation.
- **8:** Rare basalt/obsidian/brass materials & defensive detailing; cross-room synergy.
- **9:** Elaborate readable machinery & ornate vaulted framing; elite capacity.
- **10:** Apex unique centerpiece & complete kit; master capability with explicit upkeep/tradeoffs.

## 5. Combat, Encounters & Endgame

- **Encounter Director:** Independent seeded RNG stream. Scales raids by depth, wealth, territory, vulnerability, story act, and difficulty. Enforces **early-game grace period**, max concurrent threats, telegraph warnings, and guaranteed recovery windows.
- **Threat Types:** Nether breaches (telegraphed fissures—never silent spawns inside sealed bases), tunnel sappers, treasury/food raiders, rival expansion armies, and siege bosses.
- **Endgame Choices (Act 5):**
  - *Submit:* Pledge vassalage — oppressive tribute economy, brutal loyalty test.
  - *Deceive:* Feign loyalty while secretly fortifying & researching counter-seals.
  - *Oppose:* Open multi-front war against the arriving sovereign's vanguard.
  - *Usurp:* Forbidden ritual path aiming to seize the ancient throne itself.
