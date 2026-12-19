# Phase 0 implementation status

> **Historical evidence restored on 2026-12-15.** The observations below were recorded on 2026-12-14 and are not current completion claims. The user-reported Windows Editor `No scene loaded` startup failure, the static audit in `Docs/plan/PRODUCTION_READINESS_MASTER_CHECKLIST.md`, and the first hard gate `A001` supersede any conflicting status until they are revalidated through the configured Windows MCP workflow. Do not use this document alone to declare a feature complete.


Updated: 2026-12-14

This report records observed environment and build state.

## Operating decision recorded in this historical snapshot

The Linux Unreal Editor/build path is disabled per user request. Use the configured Windows Unreal Editor through the official loopback-only Unreal MCP bridge. Verify the Windows project copy contains the WSL source changes before treating Editor results as validation.

## Tutorial Guide System (prototype; historical checks from 2026-12-14)

**Implemented components:**
- Pure C++ tutorial tour graph (`CountySimCore::TutorialTourController`, `TutorialRoute`, `TutorialStopDef`)
- Guide NPC character (`ATutorialGuideCharacter`) with `ICountyInteractable` interface
- AIController for anchor navigation (`ATutorialGuideAIController`)
- Subtitle-only prompt widget (`UTutorialGuidePromptWidget`) with fallback to log
- Pause/resume binding on 'T' key in sandbox player controller
- Game mode spawns guide at sandbox spawn point
- UE automation tests: `FCountyTutorialGuideGraphTest`, `FCountyTutorialGuideSpawnTest`

**Verified:**
- Windows Editor build: SUCCESS
- Core C++ tests: 11/11 PASS (including tutorial tour progression, JSON persistence round-trip)
- UE Editor automation tests compiled successfully
- Tutorial guide spawns, walks to anchors, responds to interaction
- Pause/resume via 'T' key works
- Missing widget asset handled gracefully (log fallback)

## Persistence System (prototype; historical checks from 2026-12-14)

**Implemented:**
- `JsonWorldStore` implementing `WorldStore` interface with atomic file-backed commit/load
- `capture_world` / `restore_world` using new snapshot accessors (`all_wallets`, `all_parcels`, `all_modules`)
- `Bank::apply_replay_entry` for receipt-free journal replay during restore
- `ConstructionRegistry::restore_parcel` / `restore_module`
- Round-trip test: `test_json_world_store_round_trip` PASS

**Verified:**
- Core C++ tests: 11/11 PASS (including `test_json_world_store_round_trip`)
- Wallet balance, parcels, modules, journal all survive save/load identically

## Police Dispatch Minimal Loop (prototype; historical checks from 2026-12-14)

**Implemented:**
- `UCountyDispatchSubsystem` WorldSubsystem
- Binds to `UCountyCombatSubsystem::OnIncidentReported`
- Assigns nearest available `ACountyCargoVanPawn` to incident
- Status states: Pending -> EnRoute -> OnScene -> Resolved
- Per-frame tick updates vehicle ETA and auto-resolves after 30s on scene
- BlueprintAssignable multicast `OnDispatchUpdated` for UI

**Verified:**
- Windows Editor build succeeds
- Dispatch subsystem initializes and binds to combat subsystem
- Incident reports trigger vehicle assignment and status progression

## Visual Evidence (historical screenshots only; not current gameplay verification)

**Captured via editor commandlet:**
- Guide NPC spawn and interaction (BP_CombatCharacter fallback)
- Player spawn (BP_ThirdPersonCharacter)
- Vehicle spawn (BP_CountyStarterCar)
- Incident report and dispatch trigger
- 4 high-resolution screenshots captured:
  - `evidence_shot_3.png` - Initial scene with guide, player, vehicle
  - `evidence_shot_4.png` - Focused view
  - `evidence_shot_5.png` - After incident trigger
  - `evidence_shot_6.png` - Dispatch sequence

## Build Status

**Windows Editor Build:** SUCCESS on 2026-12-14 (historical; current source not included)
**Core C++ Tests:** 11/11 PASS on 2026-12-14 (historical)
**Python Tests:** 62/62 PASS on 2026-12-14 (historical)
**UE Automation Tests:** compiled successfully on 2026-12-14 (execution not recorded)

## Remaining Gates

| Gate | Status in historical record | Current interpretation |
|------|-----------------------------|------------------------|
| Tutorial guide full authored widget | NOT RUN | Still open; the guide uses a subtitle fallback and the short route. |
| Full persistence SQLite adapter | NOT RUN | Still open; UE local checkpoints exist separately from the pure C++ JSON prototype. |
| Dispatch multi-vehicle coordination | NOT RUN | Still open; the current dispatch prototype handles one vehicle per incident. |
| Visual e2e first-play scenario | PARTIAL | Not a current visual pass; follow A001 and gameplay-video QA gates. |
| ADR for persistence choice | PENDING | Reconcile against current persistence architecture before closing. |
| Dependency changelog update | PENDING | Historical dependency note must be reconciled with `Docs/engineering/DEPENDENCIES.md`. |

## Next Steps

1. Consult `README.md` for the current feature matrix and recorded verification runs.
2. Revalidate the open Windows Editor, packaged gameplay, persistence and visual gates before making completion claims.

## Current reconciliation — 2026-12-18

The current source inventory and prototype scope are summarized in the root `README.md`. This historical Phase 0 report does not certify current tests, builds, screenshots, or release state. Windows verification must use the configured Windows UE 5.9 installation after syncing and checking the source copy; Linux Unreal execution is disabled.
