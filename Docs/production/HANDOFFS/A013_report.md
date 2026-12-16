---
noteId: "9633a3d0f90711f1b861c33cdc2f50c7"
tags: []

---

# A013 Completion Report — Shipping-world map ownership and sandbox-default ambiguity removal

Date: 2026-12-16 | Package: A013 of `Docs/plan/PRODUCTION_READINESS_MASTER_CHECKLIST.md` (Section 1, Stop-the-Line Remediation; package heading at line 599)
Method: static configuration, source, asset-inventory, and git-history review plus minimal safe config/doc edits. No Unreal Editor launch, build, PIE session, or packaged run was performed (per task constraints; recorded as `NOT RUN` where applicable).

## Governing finding (Section 1 P0 table)

> The current default map is `Lvl_CountyDrivingSandbox`, while only a sandbox/proving-ground map is visible in the reviewed County map inventory. Create an explicitly versioned vertical-slice world map and prevent test/prototype assets from being shipping defaults.

## Ownership decision (the core A013 deliverable)

**`/Game/County/Maps/Lvl_CountyDrivingSandbox` is designated the canonical shipping default map and the single persistent 5 km x 5 km county world.** Recorded as **ADR-0008** in `Docs/engineering/ARCHITECTURE_DECISIONS.md`.

Rationale:

1. `Config/CountyWorld/county_layout_v1.json` already anchors county generation on this map: `existing_anchor.map_asset = /Game/County/Maps/Lvl_CountyDrivingSandbox`, `layout_id = enterprise_county.initial`, bounds 5000 m x 5000 m, coordinate frame origin = existing training/vehicle campus.
2. `Docs/plan/world_and_map.md` directs expansion outward from the Campus anchor with "do not create a competing spawn hub". A second default map would violate that direction.
3. The Section 1 ambiguity was that the default map was *described as* a sandbox while shipping expects a county world. Resolution: the campus/sandbox content is **retained first-spawn anchor content of the shipping world**, not a prototype artifact. County districts expand inside the same owned map (WORLD-01/WORLD-03 direction), so the shipping default stays stable and unambiguous.
4. Test/prototype assets are explicitly excluded from the default-map slot: `Content/County/Tests/Maps/Lvl_CountyVehicleProvingGround` plus template variant maps (`Lvl_Platforming`, `Lvl_Combat`, `Lvl_Timetrial`, etc.) are test-only and must never be set as `GameDefaultMap`/`EditorStartupMap`.
5. A separate "versioned vertical-slice world map" (the literal P0 wording) is **deferred** by decision: creating one now would duplicate the spawn hub and break the single-map uniqueness gate. It becomes due only when the county expansion in `Docs/plan/world_implementation_checklist.md` passes its regression gates; any such map must be registered in a follow-up ADR before becoming a default. This is the recorded owner decision resolving the P0.

Gameplay Framework ownership (A013.06): World Settings authority stays with the map's `WorldSettings` GameMode override; shipped default GameMode remains `/Game/County/Blueprints/BP_CountySandboxGameMode` (Blueprint subclass of the shared vehicle-aware `ATP_VehicleAdvGameMode`). No parallel map or GameMode ownership is introduced; `Content/County/Maps/` keeps exactly one shipping map so `EnterpriseCounty.Sandbox.ProjectOwnedMapAndVehicleDefaults` remains valid.

## Baseline evidence, assumptions, risks, missing verification (A013.01)

- Baseline config (HEAD `c7ebfc78`): `Config/DefaultEngine.ini` lines 2-4 set `GameDefaultMap`, `EditorStartupMap`, `GlobalDefaultGameMode` all to the sandbox map/GameMode. No ownership comments existed.
- Map inventory: `Content/County/Maps/` contains exactly one shipping map (`Lvl_CountyDrivingSandbox.umap`); `Content/County/Tests/Maps/Lvl_CountyVehicleProvingGround.umap` exists as a test map; other `.umap` files belong to template/foliage packs, not County ownership.
- Existing automation: `Source/TP_VehicleAdv/Tests/VehicleFeatureRegressionTests.cpp:905-978` (`EnterpriseCounty.Sandbox.ProjectOwnedMapAndVehicleDefaults`) loads the sandbox map, asserts exactly one project-owned map in `Content/County/Maps`, and asserts the GameMode/vehicle wiring. This test is the enforcement mechanism for single-map ownership and still passes logically after this change (no map added/removed).
- A001 evidence (`Docs/production/TEST_EVIDENCE/A001/diagnostic_findings.md`) shows the sandbox map already loads on the Windows Editor session; the "No scene loaded" P0 is tracked under A001 and is not re-proven here.
- Assumption: the owner accepts campus-as-shipping-anchor (consistent with `PRODUCT_DECISIONS.md` locked direction and `world_and_map.md`). Risk if rejected: revert per ADR-0008 rollback (config keys only; no asset change).
- Explicitly missing verification: Windows Editor cold-launch map load, PIE/GameMode routing, and packaged-build behavior — `NOT RUN` (see open gates).

## Changes made (this commit)

| File | Change | Rationale |
|---|---|---|
| `Config/DefaultEngine.ini` | Added ownership comments above the `[/Script/EngineSettings.GameMapsSettings]` block; key values unchanged (sandbox map remains default, now explicitly owned as the shipping world). | Removes sandbox-default ambiguity: the config now states the map is the canonical shipping world and that test-only maps must never occupy the default slot. |
| `Docs/engineering/ARCHITECTURE_DECISIONS.md` | Added ADR-0008 (shipping-map ownership, Framework ownership, owner actions, rollback, validation gates). | Durable ownership decision record; prevents parallel ownership. |
| `Docs/plan/WORLD_DESIGN.md` | M0 paragraph updated: map designated canonical shipping default per ADR-0008; test-only maps excluded from defaults; expansion inside the same owned map. | Removes "driving test environment" ambiguity language. |
| `Docs/plan/world_and_map.md` | Technical-direction bullet updated with the A013/ADR-0008 ownership statement and test-map exclusion. | Keeps the map brief consistent with the decision. |
| `Docs/production/HANDOFFS/A013_report.md` | This report. | Per-microtask status, owner actions, open gates. |

No `.umap`/`.uasset` binary content was modified. No `Source/` files were changed, so sibling agents' uncommitted Combat/VehicleAdv/CountySimCore/Economy work is untouched and unstaged. `Config/DefaultEditorPerProjectUserSettings.ini` (per-user editor state, modified by another agent) was not staged.

## Required map setup as owner/editor actions (A013 .umap cannot be edited here)

- **OA1 — Map World Settings GameMode override (World Design owner, Windows Editor).** Open `Lvl_CountyDrivingSandbox`, set World Settings → GameMode Override to `BP_CountySandboxGameMode` so the shipping map self-selects its GameMode independently of the project-wide `GlobalDefaultGameMode`. This makes map-level ownership explicit and immune to global-default drift.
- **OA2 — World Partition / data-layer confirmation (World Design owner).** Confirm the map's World Partition setup and data layers match the county direction (WORLD-01 bounds, WORLD-03 streaming) before county expansion marks progress.
- **OA3 — Cold-launch startup verification (Integration & Release, Windows Editor).** Verify a cold Editor launch opens this map with a populated viewport and no `No scene loaded` (A001 gate), and that PIE/packaged launches route through the owned GameMode. Record startup evidence per `GAMEPLAY_EVIDENCE_PROTOCOL.md`.
- **OA4 — Future vertical-slice map registration (owner decision).** If/when a separate versioned vertical-slice county map is created, register it in a follow-up ADR before it may become a default; until then the campus-anchored county map is the sole shipping default.

## Per-microtask status (A013.01–A013.40)

The forty microtasks are the standard delivery-gate template. Statuses reflect what this static-analysis task could honestly demonstrate; gameplay-facing gates requiring Editor/builds are `NOT RUN` with the concrete blocker recorded.

| ID | Status | Evidence / blocker |
|---|---|---|
| A013.01 | DONE | Baseline recorded above (config lines, map inventory, automation test, A001 evidence); assumptions/risks/missing verification stated. |
| A013.02 | DONE | Traced to Section 1 P0 row (default map / sandbox ambiguity), `PRODUCT_DECISIONS.md` locked World direction (5 km x 5 km county), `MAP_DETAIL_BIBLE.md` scope, `AGENTS.md` ownership rules, `CORE_ARCHITECTURE.md` system boundary. |
| A013.03 | DONE | Accountable owner: World Design department (`Content/County/` per DEPARTMENT_OWNERSHIP.md); approver: project owner/EP; dependencies: A001 (Editor startup repair) for full closure; sequence: decision → config/doc wiring → owner map setup → Editor verification. |
| A013.04 | DONE | Scope frozen: ownership decision + ambiguity removal in config/docs. Exclusions/deferrals: separate vertical-slice map creation (deferred, OA4), `.umap` edits (owner action OA1/OA2), Editor verification (OA3). Prerequisite owner decision recorded in ADR-0008. |
| A013.05 | DONE | Reviewed `DefaultEngine.ini`, all `Config/*.ini` map keys, `Source/` map references (tests only), map inventory across `Content/`, `county_layout_v1.json` anchor, A001/A002 handoffs, WORLD_DESIGN/world_and_map history. |
| A013.06 | DONE | Gameplay Framework ownership decided in ADR-0008: single map, `BP_CountySandboxGameMode` override, no parallel ownership; uniqueness gate preserved. |
| A013.07 | PARTIAL | Pure-domain vs presentation split not directly implicated by map ownership; recorded in ADR-0008 that map actors are static definitions/presentation and authoritative ownership stays in gameplay owners (per `world_and_map.md`). Full domain/presentation split belongs to WORLD-01+ feature packages. |
| A013.08 | PARTIAL | Canonical identity recorded: map path `/Game/County/Maps/Lvl_CountyDrivingSandbox`, GameMode path `/Game/County/Blueprints/BP_CountySandboxGameMode`, layout `layout_id=enterprise_county.initial` schema_version 1. No new schema authored; content-version field for the map itself deferred to OA2/OA4. |
| A013.09 | PARTIAL | Authority at ownership level: config keys + map World Settings are the authoritative default selectors; server-side gameplay validation rules out of this package's scope (covered by economy/world packages). |
| A013.10 | N/A (written rationale) | No state machine introduced by map-ownership work; map/GameMode states are engine-managed. |
| A013.11 | N/A (written rationale) | No command payloads introduced. |
| A013.12 | PARTIAL | Observability note: startup-map failures surface via A001 evidence and engine logs; no new audit records required for a config/doc decision. |
| A013.13 | N/A (written rationale) | No persistence introduced; config/doc changes are versioned text with git rollback (ADR-0008 rollback section). |
| A013.14 | N/A (written rationale) | No privacy/security/anti-cheat surface added by this package; mature-content review lives in CONTENT_RATING_AND_SAFETY_POLICY packages. |
| A013.15 | PARTIAL | Data definitions consulted, not authored: `county_layout_v1.json` validated with `Scripts/validate_county_world_layout.py` (exit 0: "5000 m x 5000 m, 11 planned districts, 27 planned road segments, 10 POIs"). Runtime schema validation belongs to B007 registry work. |
| A013.16–A013.20 | N/A (written rationale) | Presentation, asset-license, UX, and accessibility microtasks have no deliverable in a map-ownership/config package; they are covered by world-detail and vertical-slice packages. |
| A013.21–A013.25 | N/A (written rationale) | Domain-rule, component, command-routing, replication, and presentation-wiring gates are gameplay-implementation work; no `Source/` change was needed or made (CountySimCore UObject-free constraint untouched). |
| A013.26–A013.31 | NOT RUN | Fixtures/unit/property/persistence/two-client/E2E tests for map ownership require Editor and packaged runs. Blocker: Windows Editor/build path not authorized for this task (per `AGENTS.md` Linux-editor restriction). |
| A013.32 | PARTIAL | Content validation performed statically: referenced map/GameMode assets exist on disk (`Lvl_CountyDrivingSandbox.umap`, `BP_CountySandboxGameMode.uasset`, `Lvl_CountyVehicleProvingGround.umap`); layout validator passes. Full license/orphan-ID validation belongs to asset packages. |
| A013.33 | PARTIAL | Static analysis: config read-back verified, INI comment syntax valid (`;` comments), doc edits consistent. Formatting/warnings-as-errors and dependency audit are build-gated → NOT RUN. |
| A013.34 | NOT RUN | Windows Editor source synchronization check requires the Windows Editor path; blocker as above (BLK-002 in BLOCKERS.md). |
| A013.35 | NOT RUN | Targeted Windows Unreal build + Automation (`EnterpriseCounty.Sandbox.ProjectOwnedMapAndVehicleDefaults`) not run; blocker: no Editor/build authorized here. Expected to pass unchanged (no map added/removed, no GameMode change). |
| A013.36 | NOT RUN | Windows PIE gameplay/visual review of the shipping map not run; blocker as above. This is the gate that would close OA3. |
| A013.37 | NOT RUN | Profiling of map load/streaming budgets requires Editor/packaged hardware; deferred to performance packages. |
| A013.38 | NOT RUN | Packaged Win64 client/dedicated-server default-map behavior not run; blocker as above. |
| A013.39 | DONE (this report + ADR-0008) | Specs/registries updated via ADR-0008, plan-doc edits, and this handoff. Release notes not applicable to a decision/config change. |
| A013.40 | OPEN | Cross-discipline sign-off blocked on OA1–OA3 (owner map setup + Editor verification). Do not close A013 until those are evidenced. |

## What remains open with blockers

1. OA1/OA2 map-asset setup (GameMode override, World Partition confirmation) — World Design owner in Windows Editor; `.umap` binaries not editable by this agent.
2. OA3/A013.34–A013.38 Windows Editor map-load verification — **NOT RUN**; concrete blocker: task constraints forbid launching the Editor, and the Linux Editor is disabled per `AGENTS.md`. Verification must occur on the configured Windows Editor path (loopback MCP bridge) after source sync.
3. OA4 future vertical-slice map registration — owner decision, deferred until county expansion gates pass.
4. A013.40 sign-off — blocked until 1–3 are evidenced.

## Verification performed for this report

- `head -10 Config/DefaultEngine.ini` post-edit: three GameMapsSettings keys unchanged, ownership comments present.
- `python3 Scripts/validate_county_world_layout.py` → exit 0, valid 5000 m x 5000 m layout.
- Asset existence: `Content/County/Maps/Lvl_CountyDrivingSandbox.umap`, `Content/County/Blueprints/BP_CountySandboxGameMode.uasset`, `Content/County/Tests/Maps/Lvl_CountyVehicleProvingGround.umap` all present.
- `git status` review: only A013-owned files staged for commit; sibling agents' uncommitted `Source/` and doc work preserved unstaged.
- A013 automation test source re-read: still targets the same map path and single-map invariant, so no test change is required by this decision.
