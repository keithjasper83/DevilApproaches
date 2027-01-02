# Devil Approaches workspace

- The active game is [Unreal Engine 5.9](unreal/DevilApproaches/DevilApproaches.uproject). The root SFML project is a legacy reference. Develop the Unreal game unless the task explicitly names SFML.
- Route routine build, gameplay, QA, asset and package work through [Development Workflows](docs/production/DEVELOPMENT_WORKFLOWS.md). Use the existing commands and named suites before writing new harnesses.
- Route procedural Gothic 3D/2D asset generation, Blender `bmesh` kits (`tools/gothic_arch_kit.py`, `tools/generate_gallery_sanctum.py`, `tools/generate_gothic_assets.py`), and separated lighting hook exports to the `gothic-graphics` custom agent ([gothic-graphics.md](.agents/agents/gothic-graphics.md)).
- For the current visual work, use [Visual Finish](docs/production/VISUAL_FINISH.md) and the `/devil-visual-finish` skill. That brief already contains the priority order, review resolution, controls, evidence, and acceptance checks. Start the requested pass without repeating planning, repository discovery, or remote provider checks.
- Find the owning component in the [source map](docs/production/SOURCE_MAP.md). Search for specific declarations in the [symbol index](docs/production/SYMBOL_INDEX.md) and open the relevant source. The Unreal sources and live runtime are authoritative.
- Preserve the existing HUD artwork, gameplay loop, save compatibility, and unrelated working-tree changes. Follow the [UE and simulation guardrails](.agents/rules/ue59_visual_and_sim_guardrails.md). Keep C06 and S39 provenance holds in force.
- Review one resolution and one visual pass at a time. The current review target is 2560 × 1440. Use the actual game at a matched camera angle for before and after evidence.
