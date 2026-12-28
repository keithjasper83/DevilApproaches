---
name: devil-qa
description: Run the Devil Approaches native or static checks, capture runtime evidence, or correlate a reported crash with its game session.
---

Use [Development Workflows](../../../docs/production/DEVELOPMENT_WORKFLOWS.md) for the requested test or crash action. Use a fresh isolated input run for a playthrough. For a crash, start with `python tools/devil.py crash` and use `--saved` for an older session outside the toolkit. Match the report to the game log by run and timestamp before drawing a conclusion.

Record the exact suite, viewport, result, and evidence path. Keep a static pass distinct from a playable run and a Development run distinct from a packaged test.
