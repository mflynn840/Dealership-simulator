---
noteId: "23227fb6f5e711f1a30b47a8b5ed7f95"
tags: []

---

# Enterprise County

An Unreal Engine 5.9 cooperative economic sandbox. The current milestone establishes the playable foundation and development environment; the full game design remains in [Docs/plan/](Docs/plan/README.md).

The player can switch between first-person and third-person views while on foot (V). Vehicle cockpit and chase views are separate (C).

## Current setup status

See [Phase 0 status](Docs/PHASE_0_STATUS.md). The project targets the native Linux Unreal Editor in WSL2. Do not assume the engine, editor, or MCP connection is ready until the status report records a successful launch and validation.

After the editor is built, run the project with `Scripts/run_editor.sh`; set `UE_ROOT` if the engine lives elsewhere.

## Documentation

- [Game design and system specifications](Docs/plan/README.md)
- [Unreal, C++, WSL, and MCP references](Docs/references/README.md)
- [Phase 0 status and blockers](Docs/PHASE_0_STATUS.md)
