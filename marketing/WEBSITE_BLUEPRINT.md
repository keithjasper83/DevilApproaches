# Devil Approaches — Marketing Website Production Blueprint

**Target:** Full graphical takeover, interactive 3D/WebGL, 2.5D parallax, video & audio experience  
**Asset Kit:** `marketing/kit/` (indexed in `marketing/kit/manifest.json`)

---

## 1. Visual Direction & Tech Stack

- **Framework:** Next.js (App Router) or Vite + React + TypeScript
- **3D / Shaders:** Three.js / React Three Fiber (`@react-three/fiber`, `@react-three/drei`) for real-time `.glb` showcase and custom GLSL ember/ash/volumetric-mist particle overlays
- **Motion & Scroll:** GSAP (`ScrollTrigger`) + Lenis smooth scroll
- **Audio:** Web Audio API interactive soundscape (heartbeat pulse, hover/click SFX from `marketing/kit/audio_sfx/`)
- **Palette (`ART_BIBLE.md`):**
  - Basalt / Void: `#121114` – `#242126`
  - Tarnished Ritual Gold: `#8F6B32` – `#C29140`
  - Magma / Threat Crimson: `#FF4D1A` – `#B3190E`
  - Nether Breach Accent: `#3B4D7A` – `#6E4B8A`
- **Typography:** `Crimson Text` (bundled in `marketing/kit/fonts/`)

---

## 2. Signature Interactive Sections (Mapped to `marketing/kit/`)

1. **Hero Takeover:**
   - Full-viewport looping Dungeon Heart backdrop (`loops_webp/` → upgrade to 4K/1440p MP4/WebM) with custom GLSL ember/ash/mist shader, subtle heartbeat audio toggle, and blood-drip CTA.
2. **Interactive 3D Armory & Cast Showcase (Three.js / WebGL):**
   - Real-time orbitable `.glb` viewers using `models_3d_glb/` (`CHR_C02`–`C05`, `PROP_GATE_COLOSSUS_BRAZIER_01`, `ENV_*`) with volcanic rim-lighting shaders. *(Note: `C06` remains excluded under provenance hold.)*
3. **2.5D Parallax Crew Roster:**
   - All `15` playable crew rendered as mouse-tilted depth cards using the `45` split `PORTRAIT_RING_*`, `PORTRAIT_INNER_*`, and `PORTRAIT_BREAKOUT_*` layers in `portraits_25d/`, backed by `lore_data/unit_portraits.json` and `lore_data/creatures.json`.
4. **The 10 Bosses of the Deephold:**
   - Scroll-triggered boss dossier fed from `lore_data/campaign_bosses.json`, ready for 360° Blender WebM/MP4 turntables rendered from the `10` rigged `BOSS_*.fbx` files.
5. **15 Rooms / 11 Tiers Architectural Matrix:**
   - Interactive room showcase using the `ICO_ANIM_Room_*.png` icons in `icons/` and `lore_data/rooms_0_to_10.json`.
6. **Live Gameplay & First-Person "Eyes" Mode Reel:**
   - Full-bleed video showcase (RTS command → Eyes possession → Raid defense) backed by `screenshots_1440p/`, `loops_webp/`, and `video_clips/`.

---

## 3. Missing Heavy-Duty Media Production Checklist

1. **Install `ffmpeg` in `PATH`:** Required for H.264 MP4 + VP9/AV1 WebM transcoding and audio muxing.
2. **Capture HUD-less 4K/1440p 60fps Hero Gameplay Footage:** Heart chamber slow orbit, digging/claiming, raid combat, and Eyes mode (after adding a clean HUD-hide toggle).
3. **Batch-Render 360° Turntables in Blender 5.3:** Use `C:\Program Files\Blender Foundation\Blender 5.3` to render dark-lit 360° WebM/MP4 turntables and transparent hero renders of all `10` bosses and `15` crew from `M:\DevilApproaches_Masters\rigged_cast_approved\*.fbx`.
4. **Generate/Master Signature Orchestral Music:** Produce at least `MUS_MAIN_MENU_01` and `MUS_COMBAT_01` for the trailer and website audio toggle.
5. **Produce 60–90s Reveal Teaser:** Cut from the 40-shot intro screenplay / UE5 Sequencer (excluding held `S39` and `C06` until cleared).
