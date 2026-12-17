---
noteId: "a0c52b00f6ac11f1830d93fc53eec03a"
tags: []
name: "unreal-dependency-management"
description: "Audit, select, integrate, document, and verify Unreal Engine dependencies and framework reuse in Enterprise County."

---

# Unreal dependency management

Use this workflow before adding/enabling a plugin, external library, engine module, asset framework, or tool integration, and after significant architecture changes.

## Before selecting a dependency

1. Read `AGENTS.md`, `Docs/engineering/DEPENDENCIES.md`, `Docs/engineering/FRAMEWORK_USAGE.md`, the owning subsystem specification, and relevant architecture decisions.
2. Inspect the actual UE association/version, `.uproject`, engine/project `.uplugin` descriptors, all `Build.cs` and `Target.cs` files, assets and existing integration points. Check `git status`; preserve unrelated work.
3. Search the existing owner and installed UE framework first. Do not add a second system for the same job without a written ADR that explains the requirement and migration/rollback risks.
4. Verify exact plugin and module IDs, UE 5.9 compatibility, target platforms, runtime/editor classification, official docs, license, supported APIs and descriptor state. Record evidence URLs and local descriptor paths. Do not install, purchase, accept terms, or enable unrelated candidates.

## Integrate only what the feature needs

1. Add a plugin only when the implementation requires it. Configure `.uproject` plugin entries and plugin dependencies using verified identifiers.
2. Add the smallest required module set to the owning module's public/private `Build.cs` dependencies. Keep editor-only code and modules out of runtime targets.
3. Configure required assets/settings and use the owning Gameplay Framework class, reusable Actor Component, interface/delegate/subsystem, or data asset. Preserve existing save, input, character, vehicle, and UI behavior.
4. Record adoption separately as installed, configured, and actively used. Compilation alone does not prove runtime use.

## Update the registry and verify

1. Update `Docs/engineering/dependencies.json`, `DEPENDENCIES.md`, `FRAMEWORK_USAGE.md` and `DEPENDENCY_CHANGELOG.md`; update the subsystem spec, ADR, asset provenance register, or roadmap when relevant.
2. Run `python3 Scripts/audit_dependencies.py` and review the structured output. Do not weaken checks to make an invalid manifest pass.
3. Build the relevant UE targets and run targeted automation, functional, gameplay, visual, and performance checks required by the feature. Record exact command, result, log, and artifact. Mark unavailable work `NOT RUN` with its concrete blocker.
4. Use the configured Windows Unreal installation; never run the disabled Linux Editor/build/automation scripts. Prefer the OpenHands private MCP relay for editor automation. If MCP is unavailable, agents are authorized to start the Windows Editor or game directly using the verified Windows executable and project copy. Discover live toolsets and schemas before MCP use; keep the service loopback-only. Verify the Windows project copy contains source changes before a build or gameplay test, and do not claim a tool operation works unless it was exercised.
5. Review the final diff for license/provenance, runtime/editor leakage, duplicate ownership, source assets, ignored/generated files, and compatibility regressions.

## Required report

Report dependencies added/changed (or none), frameworks reused, docs/manifest/ADR updates, audit/build/test results, unrun gates and blockers, and unresolved compatibility or license evidence. Never describe a recommendation as an adopted integration.
