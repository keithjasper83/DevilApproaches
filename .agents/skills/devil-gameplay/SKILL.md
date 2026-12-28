---
name: devil-gameplay
description: Implement a scoped Devil Approaches change to simulation rules, units, rooms, economy, jobs, or player input and run the affected checks.
---

Open the relevant row in [Source Map](../../../docs/production/SOURCE_MAP.md). Put authoritative simulation behavior in DevilCore and use the Unreal controller and HUD for input and presentation. Preserve save compatibility and the existing job order unless the task changes them.

Run `python tools/devil.py check core` for simulation edits. For native player behavior, use `python tools/devil.py launch --profile input --build` followed by the relevant suite in [Development Workflows](../../../docs/production/DEVELOPMENT_WORKFLOWS.md). A first-playable regression is `python tools/devil.py verify playthrough` on a fresh run. Report the actual in-game effect and any uncovered case.
