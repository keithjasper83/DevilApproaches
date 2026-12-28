# Alfred batch readiness — first playable

The image and mesh worker is **staged on Alfred**. SSH with the configured `alfred` alias, strict host-key checking, matching upload hashes, and the remote plan were verified. Live preflight found 602.9 GiB free, idle FLUX and TRELLIS queues, and the workflow nodes and advertised model choices on both providers. The one-job smoke test is pending GPU time from Friday. Preflight does not load weights or prove a new render will complete.

The voice readiness API on `:8460` reports `nvidia/nemotron-speech-streaming-en-0.6b`. No project TTS endpoint is configured. The standard ACE-Step container is healthy and exposes `/generation_wrapper` on `:7860`. The XL container exited 137, with Docker reporting `OOMKilled=false`. The `:8188` ComfyUI queue responded and was idle. The 40-shot Wan workflow was outside this preflight.

## Decisions recommended (not approval records)

- First playable: 15–25 minute Act 1–2 vertical slice, menu → skippable short animatic → expand/feed/train → raid and an appropriately scoped Nether boss (not final-campaign C06) → victory/defeat → restart. Retain five-act architecture. Full ten-minute intro (40 shots) remains separate post-slice production.
- Keep canonical IDs C01–C06; use role IDs in test barks, keep ADR-009 proposed until proper names are accepted. Existing subtitles, screenplay and cue sheet are inputs, not final acceptance.
- Kokoro-82M on CPU is the first TTS audition candidate. Pin the revision and confirm the selected voices and dependencies before provisioning a private endpoint. Record voice provenance. [Kokoro model card](https://huggingface.co/hexgrad/Kokoro-82M)
- Keep standard ACE-Step 1.5 as the score candidate. Record exact weight revisions, image digest, licensing and API inputs before submitting score tasks. XL remains stopped pending a separate investigation.
- The staged plan excludes C06 and S39. Keep both on packaging hold, redesign C06 without the restricted reference, and verify visual and input provenance before releasing the hold. The declared reference dependency is the provenance issue. The shared seed 42 is a reproducibility detail. GLBs must also pass geometry, material, rig and animation checks as appropriate.
- The live remote has 11 legacy branch tips that are ancestors of local `main`. None are ancestors of published `origin/main`, which is 30 commits behind local `main`. Push and branch retirement require separate approval. If approved, verify the new published tip contains each branch tip before retiring any branch.

## Deploy and run from the repository

```powershell
ssh -o BatchMode=yes -o StrictHostKeyChecking=yes alfred hostname
.\tools\Deploy-AlfredBatch.ps1 -Mode Preflight
.\tools\Deploy-AlfredBatch.ps1 -Mode Plan
# Only after obtaining exclusive GPU time through Friday / the existing scheduler:
.\tools\Deploy-AlfredBatch.ps1 -Mode Smoke -GpuLeaseConfirmed
.\tools\Deploy-AlfredBatch.ps1 -Mode Status
# After inspecting smoke output:
.\tools\Deploy-AlfredBatch.ps1 -Mode Run -Limit 4 -GpuLeaseConfirmed
```

The launcher defaults to the configured `alfred` SSH alias and can take a different trusted SSH target via `-SshTarget`. Preflight stages the scripts. Plan reads the staged job list without submitting it. Smoke runs at most one new completion. Run resumes the staged batch with the optional limit shown above. Status reads the worker log and ledger.

The SSH upload places two Python scripts in `~/devil-approaches-batch`. Outputs and persistent ledger live in `~/devil-approaches-batch/outputs`; `batch.log` records progress. An operator can select a larger Alfred volume by invoking the worker with `--root /authorized/path`; the default requires 100 GiB free. Retrieve selected outputs via SCP after review. No original project masters or asset manifest are overwritten.

The 20-job candidate batch (12 images, 8 dependent meshes) reuses the repository's FLUX/TRELLIS workflow builders. The worker uses a single project lock, verifies both queues are idle before new jobs, runs jobs serially, persists prompt IDs, checks output file headers and hashes, and puts outputs into `reviewing`, never `accepted`. A lost submission acknowledgement or provider error deliberately requires operator reconciliation before retry; a normal timeout with a known prompt ID resumes polling. The project lock does **not** replace a global Friday GPU lease: other Alfred services may submit workloads independently. Node checks do not certify model weights or performance.

Use this worker for the staged batch. The legacy `alfred_generate_assets.py` CLI includes held jobs when invoked directly, and `ue5_import_alfred_glbs.py` explicitly lists C06. The batch hold applies to generation through this worker. Packaging remains pending provenance review and a manifest-aware import gate.

## Follow-on batch gates

| Batch | Scope | Release gate |
| --- | --- | --- |
| P0 | FLUX concepts and four non-held keyframes | SSH and provider smoke test, exclusive GPU time |
| P1 | Eight corresponding TRELLIS meshes | Valid source image hashes, model/asset review before packaging |
| P2 | Rigging and locomotion, idle, work, hit, death, approval/disapproval animations | Skeleton and topology validation; choose existing animation pipeline |
| P3 | TTS auditions: commander, archivist, overseer; event barks for orders, hunger, morale, raid, victory/defeat | Verified separate TTS endpoint, approved voices; canonical names only for final scripts after ADR-009 |
| P4 | Original menu, exploration, tension, raid, outcome score cues; SFX and ambience as distinct work | Verified ACE weights/terms, API contract, licensed SFX route, source hashes; audio QA |
| P5 | Short skippable animatic, VO and subtitles | Approved keyframes and recorded audio, timeline and subtitle sync |
| P6 | Wan video and full 40-shot sequence | Deferred until after first playable; separate GPU lease and approved continuity |

P2–P6 are planning gates, not executable tasks yet; do not submit invented provider payloads. All production outputs require rights, technical checks and human/approved QA before acceptance.
