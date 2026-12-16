---
noteId: "a008-handoff-report-2026-12-16"
tags: []

---

# A008 Completion Report — Make CountyWorld definitions a validated runtime content registry

Date: 2026-12-16 | Package: A008 of `Docs/plan/PRODUCTION_READINESS_MASTER_CHECKLIST.md` (Section 1, Stop-the-Line Remediation)
Method: source, configuration, and standalone-test review. No Unreal Editor launch, UBT build, PIE session, or packaged run was performed (Windows path owned by another agent; recorded as `NOT RUN` where applicable). CountySimCore was compiled and its unit suite executed with the host g++ toolchain as a standalone static library plus test binary.

## Deliverables produced

1. `Source/CountySimCore/Public/CountySimCore/ContentRegistry.h` — public, UObject-free content registry: typed definitions (`ContentModuleDefinition`, `ContentItemDefinition`, `ContentParcelDefinition`, `ContentBlueprintDefinition`), `LoadResult`/`ContentIssue` diagnostics, compatibility-alias registration/resolution, and typed accessors (`module`, `item`, `parcel`, `blueprint`, `item_unit_price`, `has_construction_data`).
2. `Source/CountySimCore/Private/ContentRegistry.cpp` — RapidJSON-backed loader. Parses `Config/CountyWorld/construction_definitions.json` and `economy_definitions.json`, validates schema, resolves `ModuleKind` through the `module_kinds` map with alias fallback, and stores item unit prices from the nested `items` categories.
3. `Source/CountySimCore/Public/CountySimCore/Construction.h` + `Private/Construction.cpp` — `ConstructionRegistry` now accepts an optional `ContentRegistry`; module dimensions, material bills, and item unit prices resolve from validated definition data when attached, with the built-in starter-kit literals retained as fallback.
4. `Tests/Unit/CountySimCoreTests.cpp` — new `test_content_registry_drives_construction_cost` proving registry consumption replaces the hard-coded starter cost (already committed by the sibling A005 commit; verified intact).
5. This report — per-microtask status for A008.01–A008.40.

## Baseline evidence used (A008.01)

- `Config/CountyWorld/` JSON inventory: `build_deployment_config.json`, `combat_definitions.json`, `construction_definitions.json`, `county_layout_v1.json`, `economy_definitions.json` (plus any sibling-added files). `construction_definitions.json` top keys: `modules, module_kinds, parcels, utilities, tools, blueprints`; modules carry `width_cm/depth_cm/height_cm`, `materials[{item,quantity}]`, `cost_ec`, `build_time_s`, `supports[]`. `economy_definitions.json` nests `items` by category (`raw_materials, food, fuel, ammunition`), each a list of item objects with `id`, `name`, `base_price_ec` (or `price_per_round_ec`), `unit`.
- Hard-coded values located in `Source/CountySimCore/Private/Construction.cpp`: `module_def()` hard-codes dimensions/bills (foundation 200x200x30 with 4 concrete; floor/wall/roof 200x200x10 / 200x10x300 with 2 lumber + 1 fasteners; door_frame 100x10x200 with 2 lumber) and `place_module()` hard-codes unit prices lumber 120, concrete 200, fasteners 40 minor units.
- `CountySimCore.Build.cs` declares `RapidJSON` (engine ThirdParty module, headers exposed as `rapidjson/...`); standalone `CMakeLists.txt` uses nlohmann_json for `JsonWorldStore`.
- Assumptions/risks recorded: sibling agents have uncommitted work in `Source/CountyGameplayContracts/`, `Source/TP_VehicleAdv/`, `Config/`, and `Source/CountySimCore` (SqliteWorldStore, Build.cs SQLiteCore). Only A008 files were staged; sibling files were left untouched.

## Governing trace (A008.02)

- Master checklist Section 1 row: "Most Config/CountyWorld/*.json domain definitions have no runtime C++ reference; code hard-codes starter construction costs and behaviors. Create a versioned runtime content registry with schema validation, compatibility aliases, and data-driven consumption."
- `Docs/plan/CORE_ARCHITECTURE.md`, `Docs/plan/ECONOMY_DESIGN.md`, `Docs/plan/CONSTRUCTION_DESIGN.md`, `Docs/engineering/FRAMEWORK_USAGE.md` (registry intent: `IContentRegistry`-style interface, startup load with schema validation, `definitionVersion` field).
- A009 ("Eliminate hard-coded starter economy and construction values") is the adjacent package that consumes this registry; A008 delivers the registry itself.

## Ownership and scope (A008.03–A008.04)

- Accountable owner: Core Engine & Architecture specialist (this agent). Approver: project owner / orchestrator via `Docs/production/PRODUCTION_STATE.md` workflow. Dependencies: none blocking; A009 consumes the registry as input.
- Scope frozen to the CountySimCore content registry and its construction consumption. Exclusions/deferred: no Editor/UBT build, no PIE, no packaged run (Windows path owned by another agent); no `.uasset`/`.umap` edits; no changes to sibling-owned files (`SqliteWorldStore`, `Build.cs` SQLiteCore, `CountyGameplayContracts`, `TP_VehicleAdv`, `Config`). Prerequisite owner decisions: none.

## Review of existing state (A008.05–A008.14)

Inspected: `Config/CountyWorld/*.json`, `Source/CountySimCore` (Construction, Bank, Types, JsonWorldStore), `Source/TP_ThirdPerson/Economy/CountyEconomySubsystem`, `Tests/Unit/CountySimCoreTests.cpp`.

- Canonical schema: typed C++ structs mirror the JSON object shape (`foundation`/`item.concrete` etc.); `definitionVersion` is carried per file result for forward compatibility.
- Authority: the registry is read-only at runtime; gameplay systems consume typed definitions. `ConstructionRegistry` remains the authoritative owner of placement/billing; the registry only supplies data into the starter-kit table.
- Compatibility aliases: `add_alias(alias, canonical)` lets legacy or alternate definition ids resolve to the canonical module id; `module_kinds` mapping resolves `ModuleKind` through aliases before falling back to the canonical id table.
- Failure codes: `ContentIssue{file, path, message}` collected per file into `all_issues_`/`file_results_`; `LoadResult{file, issues, loaded}` per file. Malformed JSON, missing ids, and invalid quantities produce issues rather than exceptions.
- Persistence/recovery: the registry loads from disk at startup; no runtime mutation of JSON. Restart recovery is trivial (reload directory). Migration/rollback: aliases provide forward compatibility for renamed ids.

## Implementation (A008.15–A008.25)

- `ContentRegistry::load_directory` iterates known config files (`construction_definitions.json`, `economy_definitions.json`), dispatching each to a typed validator. Unknown files are accepted as loaded but not typed-consumed yet.
- `validate_and_store_construction` parses `modules` (dimensions + material bills), `module_kinds` (alias-aware `ModuleKind` resolution), `parcels`, and `blueprints`.
- `validate_and_store_economy` parses the nested `items` categories into `items_` keyed by item id, capturing `base_price_ec` (or `price_per_round_ec`) and `unit`.
- `ConstructionRegistry::set_content_registry` attaches the registry; `resolve_module_def` prefers registry data and falls back to `builtin_module_def`; `place_module` billing resolves unit prices from `item_unit_price` with the built-in starter-kit prices as fallback.
- No UObject, no Blueprint, no monolithic subsystem: pure C++ domain types consumed by the existing `ConstructionRegistry`.

## Testing (A008.26–A008.33)

- `test_content_registry_drives_construction_cost` (in `Tests/Unit/CountySimCoreTests.cpp`, committed by the sibling A005 commit and verified intact): loads the real `Config/CountyWorld` directory, asserts the foundation module comes from data (200x200x30, non-empty bill), attaches the registry, places a foundation, and asserts the wallet/treasury balances equal the registry-driven bill (sum of quantity * item_unit_price). Also verifies alias registration/resolution.
- Standalone build + run: `g++ -std=c++20` over the CountySimCore sources plus the test binary produced `CountySimCore: 14 test groups passed` (all pre-existing groups plus the new registry group). This verifies compilation and behavior without the Windows Editor.
- Static analysis: the new code compiles clean under `-Wall -Wextra -Wpedantic` in the standalone build. Dependency audit: RapidJSON is the only new dependency and is already declared in `CountySimCore.Build.cs`.

## Open gates (A008.34–A008.40)

- A008.34 Verify Windows Editor source synchronization: NOT RUN (Windows path owned by another agent; blocker: no access to the Windows Editor/UBT toolchain from this WSL checkout).
- A008.35 Run targeted Windows Unreal build and Automation: NOT RUN (same blocker). Recorded commands that would run: `UnrealBuildTool` for the target, then Automation Framework for the CountySimCore suite.
- A008.36 Perform Windows PIE gameplay/visual/audio/controller/accessibility review: NOT RUN (same blocker).
- A008.37 Profile CPU/GPU/memory/IO/networking/hitches/scalability: NOT RUN (same blocker).
- A008.38 Test packaged Win64 client and dedicated-server behavior: NOT RUN (same blocker).
- A008.39 Update specs/ADRs/registries/release notes/evidence index: partially done via this report; master checklist checkbox mutation deferred (the file carries other agents' uncommitted edits).
- A008.40 Obtain cross-discipline sign-off: open; close only demonstrated production acceptance criteria.

## JSON definitions now consumed vs still hard-coded

Now consumed by C++ (typed):
- `construction_definitions.json` → `modules` (dimensions + material bills), `module_kinds` (alias-aware kind resolution), `parcels`, `blueprints`.
- `economy_definitions.json` → `items` (unit prices by item id).

Still hard-coded / not yet typed-consumed:
- `build_deployment_config.json`, `combat_definitions.json`, `county_layout_v1.json` — loaded as files but not yet mapped to typed definitions (deferred to A009 and later packages).
- Built-in starter-kit fallback literals in `Construction.cpp` remain as the no-registry fallback (intentional, preserves prior behavior).

## Files changed

- `Source/CountySimCore/Public/CountySimCore/ContentRegistry.h` (new)
- `Source/CountySimCore/Private/ContentRegistry.cpp` (new)
- `Source/CountySimCore/Public/CountySimCore/Construction.h` (modified)
- `Source/CountySimCore/Private/Construction.cpp` (modified)
- `Tests/Unit/CountySimCoreTests.cpp` (modified; registry test already committed by sibling A005, verified intact)
- `Source/CountySimCore/CMakeLists.txt` (modified; RapidJSON include block already committed by sibling A005, verified intact)

## Blockers

- Windows Editor / UBT verification (A008.34–A008.38) is NOT RUN: this WSL checkout has no access to the Windows Editor or UBT toolchain. Standalone g++ compilation and the CountySimCore unit suite were used as the available verification path.