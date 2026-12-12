---
noteId: "23227fb4f5e711f1a30b47a8b5ed7f95"
tags: []

---

# Unreal Engine 5.9 reference map

Use the 5.9 selector for API-sensitive instructions. The release and local engine source are the authority for this project.

## Engine, project, and C++

- [UE 5.9 documentation index](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-9-documentation?application_version=5.9)
- [UE 5.9 release notes](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-9-release-notes?application_version=5.9)
- [Install Unreal Engine](https://dev.epicgames.com/documentation/en-us/unreal-engine/install-unreal-engine?application_version=5.9)
- [Linux development requirements](https://dev.epicgames.com/documentation/en-us/unreal-engine/linux-development-requirements-for-unreal-engine?application_version=5.9)
- [Programming with C++ in Unreal](https://dev.epicgames.com/documentation/en-us/unreal-engine/programming-with-cpp-in-unreal-engine?application_version=5.9)
- [Unreal Build Tool](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-build-tool-in-unreal-engine?application_version=5.9)
- [Build configurations](https://dev.epicgames.com/documentation/en-us/unreal-engine/build-configurations-reference-for-unreal-engine?application_version=5.9)
- [Unreal Header Tool](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-header-tool-for-unreal-engine?application_version=5.9)

## Player, input, camera, and vehicles

- [Enhanced Input](https://dev.epicgames.com/documentation/en-us/unreal-engine/enhanced-input-in-unreal-engine?application_version=5.9)
- [Character Movement Component](https://dev.epicgames.com/documentation/en-us/unreal-engine/character-movement-component-in-unreal-engine?application_version=5.9)
- [Player cameras](https://dev.epicgames.com/documentation/en-us/unreal-engine/player-cameras-in-unreal-engine?application_version=5.9)
- [Camera components and camera rigs](https://dev.epicgames.com/documentation/en-us/unreal-engine/cameras-in-unreal-engine?application_version=5.9)
- [Networking and multiplayer](https://dev.epicgames.com/documentation/en-us/unreal-engine/networking-and-multiplayer-in-unreal-engine?application_version=5.9)
- [Chaos Vehicles](https://dev.epicgames.com/documentation/en-us/unreal-engine/chaos-vehicles-in-unreal-engine?application_version=5.9)

Project view contract: the on-foot character switches first-/third-person views at runtime; vehicle cockpit/chase views are independent. The camera changes local presentation only and must not change server-authoritative movement or interaction checks.

## World, lighting, materials, and performance

- [Landscape outdoor terrain](https://dev.epicgames.com/documentation/en-us/unreal-engine/landscape-outdoor-terrain-in-unreal-engine?application_version=5.9)
- [World Partition](https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partition-in-unreal-engine?application_version=5.9)
- [Lumen GI and reflections](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-global-illumination-and-reflections-in-unreal-engine?application_version=5.9)
- [Nanite virtualized geometry](https://dev.epicgames.com/documentation/en-us/unreal-engine/nanite-virtualized-geometry-in-unreal-engine?application_version=5.9)
- [Materials](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-materials?application_version=5.9)
- [Scalability and performance](https://dev.epicgames.com/documentation/en-us/unreal-engine/scalability-and-performance-in-unreal-engine?application_version=5.9)
- [Unreal Insights](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-insights-in-unreal-engine?application_version=5.9)

## UI, persistence, scripting, and tests

- [UMG UI Designer](https://dev.epicgames.com/documentation/en-us/unreal-engine/umg-ui-designer-in-unreal-engine?application_version=5.9)
- [Common UI plugin](https://dev.epicgames.com/documentation/en-us/unreal-engine/common-ui-plugin-for-advanced-user-interfaces-in-unreal-engine?application_version=5.9)
- [Save Game system](https://dev.epicgames.com/documentation/en-us/unreal-engine/saving-and-loading-your-game-in-unreal-engine?application_version=5.9)
- [Python scripting in Unreal](https://dev.epicgames.com/documentation/en-us/unreal-engine/scripting-the-unreal-editor-using-python?application_version=5.9)
- [Automation testing](https://dev.epicgames.com/documentation/en-us/unreal-engine/automation-test-framework-in-unreal-engine?application_version=5.9)
- [Functional testing](https://dev.epicgames.com/documentation/en-us/unreal-engine/functional-testing-in-unreal-engine?application_version=5.9)
- [Command-line arguments](https://dev.epicgames.com/documentation/en-us/unreal-engine/command-line-arguments-in-unreal-engine?application_version=5.9)

## MCP and editor automation

- [Epic Unreal MCP in the Editor](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-mcp-in-unreal-editor?application_version=5.9)
- [Epic MCP and PCG workflows](https://dev.epicgames.com/documentation/en-us/unreal-engine/working-with-pcg-and-llms-using-unreal-mcp-in-unreal-engine?application_version=5.9)
- [Epic Linux engine downloads](https://www.unrealengine.com/linux)
- [Epic Unreal Engine GitHub repository](https://github.com/EpicGames/UnrealEngine) (requires the account/access terms applicable to the selected release)

MCP default in the UE 5.9 docs: `http://127.0.0.1:8000/mcp`. The editor can generate Codex client configuration with `ModelContextProtocol.GenerateClientConfig Codex`. Verify the generated config and live tool response; don't assume a successful config write proves connectivity.
