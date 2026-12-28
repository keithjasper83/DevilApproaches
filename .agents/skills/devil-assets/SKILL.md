---
name: devil-assets
description: Validate or import approved Devil Approaches textures, materials, rigs, animation, or audio with the existing tools, or prepare a bounded Alfred asset batch.
---

Use the asset and runtime paths in [Source Map](../../../docs/production/SOURCE_MAP.md). Run `python tools/devil.py check content` and check provenance before importing. `python tools/devil.py import-assets heart` prints the Heart commandlet invocation. Use the `heart`, `rigs`, or `sfx` lane with `--apply` for an authorized import. For other asset families use the matching existing importer.

For remote visual work, use the existing [Alfred batch instructions](../../../docs/production/ALFRED_BATCH_READINESS.md) and `tools/Deploy-AlfredBatch.ps1`. Inspect the plan and accepted sources before any generation. Smoke and Run require the shared GPU lease confirmed by the existing launcher. Use asset IDs, source hashes, and the ledger to resume. A rendered or imported asset still needs review before it can be marked accepted. Keep C06 and S39 held.
