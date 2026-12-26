# Devil Approaches — Release Candidate Checklist (M6 Gate)

Nothing may be checked until verified with reproducible logs, hashes, or packaged-build captures.

- [ ] **Build & Offline Integrity:** Fresh checkout → clean cook → Windows x64 package → launches and plays offline with zero inference/dev dependencies or embedded credentials.
- [ ] **Content Completeness:** All 15 rooms × levels 0–10 (165 states) have distinct accepted silhouettes, material changes, and functional effects (no recolor-only level 10s).
- [ ] **Zero Placeholders / Provenance:** 100% of shipped creative assets registered in `data/manifests/assets.json` with `origin: "inference"`, license, hashes, and `status: "accepted"`. Visual direction reference image excluded from packaged build.
- [ ] **Core Gameplay & Invariants:** Legacy equivalence, 100+ seed gen, fuzz tests, 2-hour headless soak, and mandatory playable scenario (plus starvation/unpaid/lost-room scenarios) all PASS.
- [ ] **10-Minute Opening Cinematic:** Exact `600.0 s` / `14,400 frames` @ `24 fps`, UHD 3840×2160 delivery master (upscale provenance documented if applicable), clean/no-text version, dialogue/music/SFX stems, `.srt` subtitles, skip/pause/resume verified in packaged build.
- [ ] **Audio QA:** Original inferred score + SFX + voices (no imitations), 48 kHz/24-bit masters, click-free loops, loudness/true-peak verified, accessibility sliders & subtitles functional.
- [ ] **Performance on Declared Hardware:** Recorded 1080p 60 fps target + 1440p/4K tier metrics (1% lows, CPU/GPU ms, VRAM, hitches, load & save times) on RTX 5080 reference host at 256×256, 100→500 creatures.
- [ ] **Save / Load Resilience:** Round-trip identical world & future RNG schedule, schema migration test, atomic write interruption & corrupted-backup recovery.
- [ ] **Accessibility & Controls:** Remappable keys, text scaling, subtitles, photosensitivity toggle, master/music/SFX/voice sliders, adjustable graphic content toggles.
- [ ] **Classification & IP Review:** PEGI 18-style mature content review, trademark/similarity check on final proper names, third-party engine/library license notices.
- [ ] **Rollback Build:** Previous signed working build archived alongside release notes and known-issues list.
