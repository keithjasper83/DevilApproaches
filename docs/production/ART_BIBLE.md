# Devil Approaches — Canonical Art Bible (v1.0)

**Visual Direction Reference (NOT a shippable asset):**  
[`docs/production/references/visual_direction_gate_colossus.jpg`](references/visual_direction_gate_colossus.jpg)  
*(SHA-256: `39432b31a38fe352b8079eadd1d0efb01edfba9c008bbb3963a5a9d8574c8025`)*

The reference establishes the core visual signature: **monumental vertical scale**, a **colossal spiked wrought-iron portcullis gate suspended by towering chains**, **deep basalt chasm walls**, **oppressive ember/magma backlighting** casting hard rim silhouettes across **an incomprehensibly vast horned sovereign (C06)**, and a **lone dark cloaked figure** in the foreground grounding scale.

---

## 1. Visual Pillars & Tone

- **Dark Gothic Subterranean Civilization:** Heavy stratified basalt, eroded limestone, obsidian veins, pitted black iron, damp soot-stained masonry, ribbed vaults, monumental chains, ash, heat haze, and infernal mineral light.
- **Physically Plausible PBR:** Realistic micro-roughness variation, wet/dry rock contrast, oxidized/pitted iron, soot accumulation in crevices, believable contact shadows, zero cartoon shading, zero neon fantasy glow.
- **Strategy-Camera Readability:** Silhouettes, lighting accents, subtle floor rims, and faction borders must remain instantly legible from min to max zoom without washing out the oppressive mood.
- **100% Original Iconography:** Custom angular subterranean runes, fracture-crown motifs, and kiln-stamped iron crests. **Forbidden:** real-world religious/denominational symbols, borrowed dungeon-game visual layouts, horns/silhouettes copied from existing franchises, or AI-generated malformed lettering.

## 2. Color Palette & Material Rules

| Role | Color Guidance | Hex Reference | PBR / Roughness |
|---|---|---|---|
| Base Chasm / Basalt | Deep charcoal-black stratified stone | `#121114` – `#242126` | Roughness `0.72–0.92` (damp veins `0.25–0.45`) |
| Worn Masonry / Limestone | Warm ash-slate, soot-edged | `#3A3535` – `#58504C` | Roughness `0.68–0.88` |
| Pitted Black Iron / Chains | Forged dark iron, slag pits, rust hints | `#1E1F23` – `#3B3838` | Metallic `0.85–0.95`, Roughness `0.42–0.70` |
| Aged Bone / Parchment | Muted ochre-grey, dry porous | `#8A7D6A` – `#A99A82` | Roughness `0.70–0.88` |
| Brass / Ritual Gold | Tarnished antique bronze/gold | `#8F6B32` – `#C29140` | Metallic `0.90–0.96`, Roughness `0.28–0.52` |
| Ember / Forge / Threat Light | Magma orange to volcanic crimson | `#FF4D1A` – `#B3190E` | Emissive physical intensity only; never flat unlit red |
| Nether Breach / Omen Accent | Cold desaturated abyssal blue-violet | `#3B4D7A` – `#6E4B8A` | Sparse contrast accent breaking warm empire lighting |

## 3. Biomes (7 Core Subterranean Zones)

1. **Limestone Mine Caverns** (`biome_limestone`) — Starter strata; dusty strata seams, timber/fungal shoring, faint oil lanterns.
2. **Basalt Forge Tunnels** (`biome_basalt_forge`) — Hexagonal fractured basalt, ember glow vents, slag pits, heavy chains.
3. **Fungal Feeding Caverns** (`biome_fungal`) — Damp terraced ledges, pale bioluminescent shelf caps, organic moisture sheen.
4. **Drowned Crypts** (`biome_crypt`) — Flooded flagstone chambers, cold mist, collapsed rib vaults, rusted portcullises.
5. **Bone & Mineral Fields** (`biome_bone_mineral`) — Ancient calcified giant ribs embedded in obsidian/ore strata.
6. **Chasm / Nether Breach Zones** (`biome_breach`) — Split vertical cliffs, jagged floating ash, violet-blue fractures fighting magma rim light.
7. **Ancient Monumental Chambers** (`biome_ancient`) — Fallen empire plinths, towering spiked gates, colossal chains, pre-cataclysm glyphs (matching the visual direction reference).

## 4. Scale, Modular Dimensions & Camera Standards

- **World Unit:** `1 tile = 200 cm × 200 cm` (2 m × 2 m). Standard corridor ceiling height: `450 cm`; vaulted room ceiling: `600–900 cm`; monumental gate/throne chambers: `1800–3200 cm`.
- **Snap Grid:** Pivots at bottom-center or modular corner (documented per asset class); zero floating geometry; `-Z` / `+Z` strictly UE convention (`+Z` up, `+X` forward, left-handed, cm).
- **Scale Benchmarks:**
  - Worker (`C04`): `145 cm` tall, compact hunched foreman silhouette + brass mining lamp.
  - Heavy Defender / Veteran Commander (`C02`): `225 cm` tall, broad segmented dark-iron pauldrons, scarred brow.
  - Archivist (`C03`): `240 cm` tall, gaunt angular posture, cloak, hooked glyph staff.
  - Captured Envoy (`C05`): `205 cm` tall, fractured obsidian-slate armor leaking cold ember-violet light.
  - **The Devil (`C06`):** Monumental ~`1800–2400 cm` implied upper torso behind colossal spiked gate (`3000+ cm` opening). Full form concealed behind smoke, iron bars, ash, and backlight until narratively earned.
- **Cutaway Readability:** Walls/ceilings north/camera-side of active focus slice cleanly at `110 cm` skirt height (or smooth dithering fade) so rooms remain fully inspectable without altering collision.

## 5. Asset Pipeline & Quality Gates (Alfred-First)

- **No raw uncleaned AI meshes shipped.** Every asset passes: concept sheet → locked turnaround/multi-view → reconstruction/mesh gen → cleanup/retopology/LODs (or Nanite) → clean UV & PBR bake (`sRGB` BaseColor/Emissive, linear `ORM` [AO/Rough/Metal], DX normal convention) → UE5 import & collision → standard contact sheet (neutral, grazing, game cam, wireframe, UV, silhouette) → accepted hash in `data/manifests/assets.json`.
- **Source Masters vs Runtime:** Retain 4K–8K source textures & high-poly masters outside Git; ship 1K–4K profiled runtime derivatives per class budget.
- **Forbidden Drift Checklist:** No smooth plastic clay look; no floating teeth/horns/extra fingers; no mixed lighting directions baked into BaseColor; no non-manifold holes on watertight props; no modern/sci-fi greebles; no copied franchise armor motifs.
