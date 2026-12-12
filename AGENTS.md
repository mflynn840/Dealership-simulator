---
noteId: "232258a0f5e711f1a30b47a8b5ed7f95"
tags: []

---

# Repository agent instructions

Read `Docs/plan/README.md` for the design pack and `Docs/PHASE_0_STATUS.md` for verified setup state. The source design is `Docs/plan/Enterprise_County_GDD_v0.2.md`; implementation defaults and owners are in the companion specs under `Docs/plan/`.

## Project rules

- Target Unreal Engine 5.9 in the Ubuntu 24.04 WSL2 environment. Do not claim the engine or editor is ready until the editor launches and the C++ project builds.
- Use Unreal C++ for authoritative gameplay and the pure C++ `CountySim` domain. Use Blueprints for configuration and presentation. The simulation core must not depend on UObject or renderer APIs.
- Follow [CORE_ARCHITECTURE.md](Docs/plan/CORE_ARCHITECTURE.md): assign behavior to the right Gameplay Framework owner, compose reusable Actor Components, decouple with interfaces/delegates/subsystems, keep static definitions data-driven, and organize assets by feature. Avoid monolithic Character and Level Blueprints.
- The controllable character supports switching between first-person and third-person views on foot. Default key: V. Vehicle cockpit/chase cameras are independent and use C. The view choice is local presentation state.
- Server authority owns funds, stock, property, ownership, health, cases, and task leases. UI and animation do not create authoritative state.
- Use checked integer currency and quantities, stable IDs, idempotent commands, revisions, and server-side permission checks. Preserve the document's safety and license requirements.
- Record actual build/test results. Mark unavailable Unreal/editor work as NOT RUN with the concrete blocker.
- Use the official Unreal MCP plugin on the loopback interface. Keep MCP disabled or loopback-only outside active local development; never expose the editor or project files to the network.

## Quick references

- [Design pack](Docs/plan/README.md)
- [Phase 0 setup status](Docs/PHASE_0_STATUS.md)
- [Development references](Docs/references/README.md)
- [Production architecture](Docs/plan/CORE_ARCHITECTURE.md)
- [Regression test gates](Docs/plan/TESTING_SPECIFICATION.md)
- [UE 5.9 reference map](Docs/references/UNREAL_ENGINE_5_9.md)
- [C++ and toolchain](Docs/references/CPP_AND_BUILD.md)
- [WSL and MCP](Docs/references/WSL_AND_MCP.md)

## Definition of done

A feature is complete only when its source, configured assets, actual UE build, relevant meaningful tests, and gameplay/visual checks pass. Distinguish implemented, build-verified, tested, playtested, polished, and released.
