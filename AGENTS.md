---
noteId: "232258a0f5e711f1a30b47a8b5ed7f95"
tags: []

---

# Repository agent instructions

Read `Docs/plan/README.md` for the design pack and `Docs/PHASE_0_STATUS.md` for verified setup state. The source design is `Docs/plan/Enterprise_County_GDD_v0.2.md`; implementation defaults and owners are in the companion specs under `Docs/plan/`.

## Project rules

- Keep project source in the Ubuntu 24.04 WSL2 checkout, but do not launch or build with the Linux Unreal Engine. The Linux Editor and command-line launchers are disabled at the user's request because the WSL graphics path is unreliable. Use the configured Windows Unreal installation. The local Unreal MCP bridge is preferred for automation, but agents may start the Windows Editor or game directly through Windows when MCP is unavailable. Resolve the actual Windows Editor/project paths from the configured environment or Windows installation; do not guess. Before using the Windows copy for a build, PIE run, or screenshot verification, verify it contains the current WSL source changes. Starting the Editor for inspection does not count as build or gameplay verification.
- Use Unreal C++ for authoritative gameplay and the pure C++ `CountySim` domain. Use Blueprints for configuration and presentation. The simulation core must not depend on UObject or renderer APIs.
- Follow [CORE_ARCHITECTURE.md](Docs/plan/CORE_ARCHITECTURE.md): assign behavior to the right Gameplay Framework owner, compose reusable Actor Components, decouple with interfaces/delegates/subsystems, keep static definitions data-driven, and organize assets by feature. Avoid monolithic Character and Level Blueprints.
- The controllable character supports switching between first-person and third-person views on foot. Default key: V. Vehicle cockpit/chase cameras are independent and use C. The view choice is local presentation state.
- Server authority owns funds, stock, property, ownership, health, cases, and task leases. UI and animation do not create authoritative state.
- Use checked integer currency and quantities, stable IDs, idempotent commands, revisions, and server-side permission checks. Preserve the document's safety and license requirements.
- Record actual build/test results. Mark unavailable Unreal/editor work as NOT RUN with the concrete blocker.
- For every rendered gameplay regression run, record the real Windows Editor/package session and retain its MP4, test report, logs, and telemetry. Use the LocalLLM `gameplay-video-mcp` MCP to analyze the MP4 with the configured local Qwen 4 vision backend; follow [the Gameplay Video QA SOP](Docs/engineering/GAMEPLAY_VIDEO_QA_SOP.md). Treat model findings as triage evidence: inspect each cited timestamp and confirm against test assertions/logs before filing or fixing a bug.
- Use the official Unreal MCP plugin in the Windows Editor through the configured private loopback relay. Keep MCP disabled or loopback-only outside active local development; never expose the editor or project files to the network.
- Before implementing a feature, read [the dependency registry](Docs/engineering/DEPENDENCIES.md) and [framework ownership guide](Docs/engineering/FRAMEWORK_USAGE.md), inspect the existing owner, and prefer installed Unreal frameworks. Do not add a parallel system or a plugin just because it is available.
- Before enabling or adding a dependency, verify its identifier, modules, UE 5.9 support, platform and license against the installed engine/plugin descriptor and official documentation. Record it in `Docs/engineering/dependencies.json` and the dependency changelog; keep editor-only modules out of runtime targets.
- Treat plugin states separately: installed, enabled, configured, and actually used. Compilation alone does not prove runtime integration. Run `python3 Scripts/audit_dependencies.py` after dependency changes, then build and run relevant Unreal tests.
- For dependency discovery, framework selection, plugin/module integration and registry maintenance, follow the repository skill at [`.agents/skills/unreal-dependency-management/SKILL.md`](.agents/skills/unreal-dependency-management/SKILL.md).
- Preserve existing player movement/customization (including male/female body compatibility), vehicles, animation, combat, health, inventory, UI, save data, and test maps while integrating new frameworks. Before a migration, record the current owner and consumers, justification, migration/regression/compatibility/rollback plan, and targeted test gates in an ADR; do not replace working systems as part of dependency setup alone.
- Use the checked-in engineering workflow for assets, MCP, tools, architectural decisions, and maintenance. Do not install every evaluated framework at once; document future candidates without enabling them until a feature requires them.

## Quick references

- [Design pack](Docs/plan/README.md)
- [Phase 0 setup status](Docs/PHASE_0_STATUS.md)
- [Development references](Docs/references/README.md)
- [Production architecture](Docs/plan/CORE_ARCHITECTURE.md)
- [Current vehicle platform goal and gates](Docs/plan/VEHICLE_PLATFORM_GOAL.md)
- [Character creation and appearance compatibility spec](Docs/plan/CHARACTER_CUSTOMIZATION_DESIGN.md)
- [Regression test gates](Docs/plan/TESTING_SPECIFICATION.md)
- [UE 5.9 reference map](Docs/references/UNREAL_ENGINE_5_9.md)
- [C++ and toolchain](Docs/references/CPP_AND_BUILD.md)
- [WSL and MCP](Docs/references/WSL_AND_MCP.md)
- [Dependency registry](Docs/engineering/DEPENDENCIES.md)
- [Framework ownership and reuse](Docs/engineering/FRAMEWORK_USAGE.md)
- [Asset pipeline and provenance](Docs/engineering/ASSET_PIPELINE.md)
- [Development tools](Docs/engineering/DEVELOPMENT_TOOLS.md)
- [Gameplay video QA SOP](Docs/engineering/GAMEPLAY_VIDEO_QA_SOP.md)
- [Architecture decisions](Docs/engineering/ARCHITECTURE_DECISIONS.md)
- [Dependency management workflow](.agents/skills/unreal-dependency-management/SKILL.md)
- [CC0 Asset Inventory](outside_resources/cc0/ASSET_INVENTORY.md) — **Review before designing new assets: pre-integrated CC0 libraries for buildings, vehicles, equipment, props, foliage, roads, textures, characters**

## CC0 Asset Integration Reminders

**Before designing any new asset, check `outside_resources/cc0/` for existing CC0-licensed assets that can be integrated into UE5:**

| Category | Source | Location | Key Assets | UE5 Ready |
|---|---|---|---|---|
| **Modular Buildings** | Base Meshes (M3-org) | `outside_resources/cc0/buildings/base_meshes/models/` | 900+ architectural elements, architraves, beams, structural pieces | ✅ GLB/FBX, cm scale |
| **Low-Poly Buildings** | Retro3D (M3-org) | `outside_resources/cc0/buildings/retro3d/Buildings/` | Modular house kits, diner, abandoned buildings, skyscraper pack, retro modular house | ✅ GLB/Blend, modular |
| **Urban/Transit** | Polygonal Mind | `outside_resources/cc0/buildings/polygonal_mind/PolygonalMind_OpenSource/` | SouthDCL (transit, towers), CrystalCrossroads (sci-fi modular), LowPolyStore | ✅ FBX + textures |
| **Vehicles** | Retro3D | `outside_resources/cc0/buildings/retro3d/Vehicles/` | PSX-style cars, forklift, vintage bike, Volvo, car ramps | ⚠️ Blend/GLB, needs rigging |
| **Characters** | 100Avatars (madjin) | `outside_resources/cc0/characters/avatars/` | 300 VRM+FBX avatars, compatible rig, 6+ appearance combos each | ✅ VRM/FBX, retargetable |
| **Furniture/Props** | Retro3D | `outside_resources/cc0/buildings/retro3d/Furniture/` | Armchairs, cabinets, chairs, kitchen electronics, shelves, bath hygiene | ✅ GLB, modular |
| **Industrial/Equipment** | Retro3D | `outside_resources/cc0/buildings/retro3d/Industrial/` | Plumbing/wiring, shacks/sheds, fire extinguisher, guard rail, pump station, traffic cones | ✅ Blend/GLB |
| **Foliage/Nature** | Retro3D | `outside_resources/cc0/buildings/retro3d/Nature/` | Trees, bushes, hedges, camping gear, alpaca/capybara models | ✅ GLB/Blend |
| **Roads/Streets** | Retro3D | `outside_resources/cc0/buildings/retro3d/Road/` | Road pieces, barriers, materials, rocks | ✅ Modular GLB |
| **Tools/Blender** | Awesome Blender | `outside_resources/cc0/tools/awesome_blender/` | Curated Blender addons, pipeline tools | Reference only |

**Audio Policy**: Do NOT pull CC0 sound libraries. Generate SFX/music via project's internal audio tooling (see `Docs/plan/ART_DIRECTION.md` ART-05). Only reference external CC0 audio for placeholder validation.

**Integration Workflow**:
1. Check `outside_resources/cc0/ASSET_INVENTORY.md` for evaluated assets
2. Validate license (CC0 = public domain, no attribution required)
3. Convert to UE5 format (FBX/GLB → UE5 Static/Skeletal Mesh)
4. Apply project conventions: cm scale, standard pivots, collision, LODs, Nanite-ready
5. Record in `Docs/engineering/DEPENDENCIES.md` and asset manifest

## Definition of done

A feature is complete only when its source, configured assets, actual UE build, relevant meaningful tests, and gameplay/visual checks pass. Distinguish implemented, build-verified, tested, playtested, polished, and released.

At the end of every implementation task, report frameworks reused, dependencies introduced or modified (or none), documents updated, tests actually run, and remaining gates with concrete blockers.
