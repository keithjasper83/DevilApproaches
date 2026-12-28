---
name: devil-release
description: Run local Devil Approaches release gates and produce and smoke-test an explicitly requested Windows archive.
---

Read the [release checklist](../../../docs/production/RELEASE_CHECKLIST.md) and [Development Workflows](../../../docs/production/DEVELOPMENT_WORKFLOWS.md). Run `python tools/devil.py check all` first. Use `python tools/devil.py package --archive <empty-path>` for a local Windows Development package. Keep an existing archive intact.

Launch the archived executable, check the normal startup map and scenario, and verify the save/load path on the actual packaged runtime. List the archive path, gate results, and any release checks still open. Local packaging leaves publishing to the separately requested release step.
