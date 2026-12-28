---
name: devil-visual-finish
description: Continue the Devil Approaches visual finish from the verified Windows playable baseline. Use for a bounded in-engine visual pass. Keep campaign expansion, balance, packaging, and asset batch production outside this skill.
---

Read [the visual handoff](../../../docs/production/VISUAL_FINISH.md) and only the relevant rows of [the source map](../../../docs/production/SOURCE_MAP.md). The worklist is already ordered. If invoked with no specific pass, execute Pass 1 at 2560 × 1440.

Use `python tools/devil.py launch --profile review` and `python tools/devil.py capture chamber-before` for the baseline. Use the same camera for the next capture. Reuse the current art, asset slots, lighting, and animation paths. Preserve gameplay and the approved HUD. The build, capture and native test commands are in [Development Workflows](../../../docs/production/DEVELOPMENT_WORKFLOWS.md).

Complete the requested pass through Unreal build, native launch, matching before and after captures, motion evidence where relevant, and the pass checks. Report the build and evidence paths and concrete remaining defects. Stop at the review point before starting the next pass.
