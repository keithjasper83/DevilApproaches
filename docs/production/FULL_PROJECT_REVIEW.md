# Devil Approaches — Full Project Review & Readiness Audit

**Review Date:** 2027-01-01  
**Active Target:** Unreal Engine 5.9 (`unreal/DevilApproaches/DevilApproaches.uproject`)  
**Legacy Reference:** Root SFML project (kept for equivalence testing only)

---

## 1. Executive Summary & Health Snapshot

*Devil Approaches* has a solid, deterministic C++20 simulation core (`DevilCore`) and a working UE 5.9 vertical slice with an ornate Slate HUD, 39 rigged 3D characters, 221 imported SFX `.uasset`s, and automated verification tooling.

- **Automated Checks (`python tools/devil.py check all`):** **100% PASS**
  - `10/10` static acceptance checks (`test_unified_overhaul_acceptance.py --static`)
  - All `34` `DevilCore` C++20 unit, fuzz, and soak suites (`tools/run_core_tests.sh`)
  - Manifest validation (`15` rooms × `11` levels = `165` states, `8` resources, `20` species, `12` research nodes, `7` encounter types, `5` acts, `15` asset records)
  - Cinematic validation (`40/40` standalone shots, `600.0 s` / `14,400 frames` @ `24 fps`, `.srt` present)
  - Audio validation (`8` SFX WAV masters at `48 kHz / 24-bit`, `4` VO pilots staged, `8` music states catalogued)
- **Live 2560 × 1440 Performance:** ~`57–60 FPS` in the starting Heart chamber with `1` shadow-casting `HeartLight`, `1` angled directional light, and non-shadow-casting braziers.

---

## 2. What's Working Well (Strengths)

1. **Pure-C++20 `DevilCore` Simulation:**
   - 20 Hz fixed-tick float accumulators, hierarchical cluster A* `Pathfinder`, `JobScheduler` (with reachability checks and priority preemption), `RoomGraph` (levels `0–10`), `PenSimulation`, `EncounterDirector`, and `SaveSerializer` v5 (with v2–v4 backward compatibility and corruption/OOM rejection).
2. **Mature Slate HUD & 2.5D Portraits:**
   - `SDevilApproachesRootWidget`, `SDevilTopBar`, `SDevilCommandSidebar`, `SDevilUnitMedallion`, and `SDevilModals` closely match Style Sheet C.
   - Includes `45` split 2.5D portrait layers (`RING`, `INNER`, `BREAKOUT`), blood drips, animated Heart health bar, 3-column scrollable crew roster, and multi-monitor `2560 × 1440` display settings.
3. **Rich 3D Character & SFX Library:**
   - `39` rigged FBX characters staged (`15` crew, `10` bosses, `4` enemies, `DEVIL_OVERLORD`, plus `C02`–`C05`), `221` imported `.uasset` SFX (including `5` sinister `SFX_VO_UNDER_ATTACK_*` alerts), and `19` PBR textures.
4. **Disciplined Tooling & Isolation:**
   - `tools/devil.py` orchestrates preflight, static/core/content checks, isolated `DevRuns` captures, and `DebugRuntimeApiSubsystem` loopback inspection.

---

## 3. What's Missing (Critical Gaps)

1. **Music & Full Voice Acting:**
   - `DungeonAudioSubsystem.cpp` defines `8` music states (`MUS_MAIN_MENU_01`, `MUS_INTRO_01`, `MUS_PILOT_CALM_01`, `MUS_EXPLORE_01`, `MUS_TENSION_01`, `MUS_COMBAT_01`, etc.), but **`0` `MUS_*` `.uasset` files exist** in `unreal/DevilApproaches/Content/DevilApproaches/Audio/`.
   - Only `5` sinister alert VO cues exist; full `C02`–`C05` voice acting is missing.
2. **10 of 15 Rooms Missing from Build UI & 165-State Visual Upgrades:**
   - `data/manifests/rooms_0_to_10.json` defines `15` rooms × `11` levels (`165` states), but `SDevilCommandSidebar.cpp` only exposes `5` buildable rooms (`Treasury`, `Lair`, `Animal pen`, `Training`, `Archive`) plus `Dig & claim`.
   - Distinct visual upgrade tiers (levels `0–10`) are not yet built.
3. **10-Minute Opening Cinematic:**
   - Screenplay, `40`-shot manifest, `.srt`, and `4` cleared preview keyframes (`S01`, `S10`, `S20`, `S30`) exist, but no rendered video, animatic, or UE5 Sequencer playback exists yet.
4. **Packaged Offline Windows Release:**
   - `M:\DevilApproaches_Build\FirstPlayable` / `tools/package_windows.bat` offline smoke-test and Shipping `1080p`/`1440p`/`4K` benchmarks remain unverified. `docs/production/RELEASE_CHECKLIST.md` has `0/11` items checked.
5. **Accessibility & Polish Settings:**
   - Remappable keys, text scaling, subtitles UI, photosensitivity toggle, and mature-content toggles are not yet implemented.
6. **Provenance Holds Unresolved:**
   - `CHR_C06_DEVIL_GATE_MASTER` and `CIN_INTRO_S39_KF` remain held and excluded from active import/runtime and marketing.
7. **Marketing / Web Infrastructure:**
   - No `marketing/` kit or website existed prior to this review, and `ffmpeg` is not installed in `PATH` for automated MP4/WebM trailer encoding.

---

## 4. What Should Be Better (High-Impact Improvements)

1. **Campaign & Boss Balance (Urgent):**
   - `docs/production/PLAYTHROUGH_AI_REPORT.md` shows the 100-mission headless soak yields `53` Victories / `47` Defeats, with **`8` of `10` bosses (Missions 30–100) ending in Defeat** and missions `52–100` collapsing almost entirely. Mid/late-game progression, economy scaling, and boss tuning need a dedicated balance pass.
2. **In-World Environment & Prop Fidelity (Visual Finish Passes 1–2):**
   - Live `1440p` captures show primitive blocky/placeholder geometry for room props and gold veins contrasting sharply against the sculpted Heart dais.
   - Surrounding dungeon walls are uniform dark blocks that fade into flat black; they need beveled/organic silhouettes, rim readability, and biome variation across the `7` Art Bible biomes.
3. **Creature Readability at RTS Zoom:**
   - Crew silhouettes in the Heart chamber are dark against the dark stone/blood floor; add subtle rim lighting, emissive accents, or material value separation so units pop at normal RTS zoom.
4. **Repository Hygiene:**
   - `135` files under `unreal/DevilApproaches/Intermediate/`, `Saved/`, and `Binaries/` are currently tracked in Git, and `TASKS.md` / `docs/production/BACKLOG.md` are stale relative to actual UE 5.9 progress. Untrack generated Unreal artifacts and update `.gitignore`.
5. **UX Paper Cuts:**
   - The HUD Save button advertises `F5`, which also triggers Unreal's shader-complexity view in Development builds.
   - Natural raid cadence (`8` min first wave) and extended soak stability remain unverified in live play.
   - A clean HUD-toggle / photo-mode hotkey is needed for marketing captures.

---

## 5. Prioritized Action Roadmap

- **P0 (Immediate):**
  - Execute Visual Finish Passes 1–2 (room props, wall silhouettes, creature readability at RTS zoom).
  - Run a mid/late-game campaign & boss balance pass to fix Missions `30–100` defeat collapse.
- **P1 (Near-Term):**
  - Generate and import the `8` orchestral music states (`MUS_*`).
  - Wire the remaining `10` rooms into `SDevilCommandSidebar.cpp`.
  - Clean up Git-tracked `Intermediate/`, `Saved/`, and `Binaries/` files.
- **P2 (Release & Marketing):**
  - Produce and smoke-test the packaged offline Windows build (`RELEASE_CHECKLIST.md`).
  - Resolve `C06` / `S39` provenance holds.
  - Install `ffmpeg` and render the intro animatic, 360° Blender turntables, and reveal trailer.
