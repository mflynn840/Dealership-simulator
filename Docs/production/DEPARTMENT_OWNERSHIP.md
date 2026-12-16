---
noteId: "8c7c13d0f8ef11f1b861c33cdc2f50c7"
tags: []

---

# Enterprise County — Department Ownership Map

> File/subsystem ownership boundaries for safe concurrent development.
> Parallel agents must not modify files outside their ownership scope without
> coordination through the Integration & Release Director.

## Exclusive ownership rules

- `.uasset`/`.umap` files are nonmergeable binaries: one owner at a time,
  coordinated via the task store lease.
- Shared C++ headers (`Source/CountyGameplayContracts/`, public headers of
  CountySimCore) require Technical Director review before dependents proceed.
- `Config/*.ini`, `*.uproject`, `*.Build.cs` — single owner per change window.
- Windows Editor/MCP access is serialized: one agent session at a time,
  claimed via task store.

## Ownership by area

| Area | Owner department | Notes |
|---|---|---|
| `Source/CountySimCore/` | Core Engine & Architecture | Pure C++ domain; no UObject/renderer deps |
| `Source/CountyGameplayContracts/` | Core Engine & Architecture | TD review for API changes |
| `Source/CountySimUI/` | UI & UX Design | UMG/Slate presentation only |
| `Source/TP_ThirdPerson/` | Gameplay Systems | Character, combat, interaction |
| `Source/TP_VehicleAdv/` | Vehicle Engineering | Economy code must migrate out (A004) |
| `Config/CountyWorld/*.json` | Economic Simulation | Runtime registry consumption per B007 |
| `Config/*.ini`, `*.uproject` | Build Infrastructure & DevOps | TD approval for engine-facing changes |
| `Content/County/` | World Design | Maps, World Partition, data layers |
| `Content/Fab/`, imported art | Environment Art + Asset Management | Provenance in ASSET_REGISTRY.md |
| `Content/Characters/`, animation sets | Character Systems & Animation | Skeleton compatibility checks |
| `Content/Vehicles/` | Vehicle & Machinery Art | Chaos Vehicles config coordination |
| `Scripts/`, `Tools/` | Tools & Editor Automation | Python/shell automation |
| `Tests/`, automation tests | Automated Testing | QA Director sign-off |
| `Docs/plan/PRODUCTION_READINESS_MASTER_CHECKLIST.md` | Documentation & Traceability (EP-authorized) | Only after evidence gates pass |
| `Docs/production/*` | EP / Integration & Release | Studio artifacts |

## Escalation for ownership conflicts

Department leads negotiate; unresolved conflicts escalate to EP with a written
recommendation. Integration & Release Director holds merge ordering authority
for the integration branch (`main` until a develop branch is established by ADR).
