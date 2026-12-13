---
noteId: "23227fb3f5e711f1a30b47a8b5ed7f95"
tags: []

---

# Development reference library

Updated 2026-12-11. This index targets the selected Unreal Engine 5.9 baseline and the C++/Linux/WSL workflow. The linked primary sources are kept online by their owners; this repository stores a compact navigation map and implementation notes instead of copying whole documentation sites. Check version selectors before applying instructions to another engine release.

## Start here

| Need | Reference |
|---|---|
| Find the relevant UE 5.9 topic | [UE 5.9 reference map](UNREAL_ENGINE_5_9.md) |
| C++, UBT, compilers, CMake, .NET | [C++ and build toolchain](CPP_AND_BUILD.md) |
| WSL installation, Epic sign-in, MCP | [WSL and Unreal MCP](WSL_AND_MCP.md) |
| Project dependencies, exact plugin/module state | [Dependency registry](../engineering/DEPENDENCIES.md) |
| Framework ownership and reuse decisions | [Framework usage guide](../engineering/FRAMEWORK_USAGE.md) |
| Asset import, provenance and validation | [Asset pipeline](../engineering/ASSET_PIPELINE.md) |
| Build, test, profiling and editor tools | [Development tools](../engineering/DEVELOPMENT_TOOLS.md) |
| Persistent technical decisions and change history | [Architecture decisions](../engineering/ARCHITECTURE_DECISIONS.md), [dependency changelog](../engineering/DEPENDENCY_CHANGELOG.md) |
| Project and feature requirements | [Design pack](../plan/README.md) |
| Gameplay Framework, modular components, data-driven and decoupled design | [Production architecture rules](../plan/CORE_ARCHITECTURE.md) |
| Regression suites and test acceptance gates | [Testing specification](../plan/TESTING_SPECIFICATION.md) |
| What's actually installed or verified | [Phase 0 status](../PHASE_0_STATUS.md) |

## Reference policy

- Prefer Epic's versioned UE 5.9 documentation and local engine headers/source when they disagree with older tutorials.
- Use C++ references for language behavior; use Unreal documentation for Unreal's macros, reflection, lifetime, threading, and build rules.
- Treat Unreal MCP as an experimental local editor interface. Use loopback, project instructions, and scoped operations; do not expose its port to a LAN or WAN.
- Do not vendor full copyrighted documentation sets. Store short project-specific notes and direct links; date any downloaded reference snapshot and retain its license/attribution.
- Recheck links and engine version when updating this library.
