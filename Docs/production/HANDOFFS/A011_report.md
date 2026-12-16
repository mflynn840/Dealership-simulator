---
noteId: "f5dda460f91c11f1b861c33cdc2f50c7"
tags: []

---

# A011 — Audit runtime targets for UMG, Slate, editor, and template leakage

Date: 2026-12-16 | Agent: Core Engine & Architecture specialist | Package: A011
Method: static analysis only (grep/read/Build.cs inspection). No Unreal Editor,
no builds, no .uasset/.umap modification, per task constraints.

## Baseline evidence (A011.01)

- Repo: `/home/michael/Code/Dealership-simulator`, branch `main`, HEAD `23bbe253`
  at audit start, with pre-existing uncommitted work present (preserved; only
  A011 changes committed).
- Targets: `Source/EnterpriseCounty.Target.cs` (Game),
  `Source/EnterpriseCountyEditor.Target.cs` (Editor),
  `Source/EnterpriseCountyServer.Target.cs` (Server). All three list the same
  four modules: `CountySimCore`, `CountyGameplayContracts`, `TP_ThirdPerson`,
  `TP_VehicleAdv`. `CountySimUI` is a Runtime module declared in
  `EnterpriseCounty.uproject` (pulled transitively via TP_ThirdPerson /
  TP_VehicleAdv public dependencies).
- Dependency audit script run: `python3 Scripts/audit_dependencies.py` →
  "Dependency audit passed: 19 plugins and 5 project modules checked; engine
  descriptor validation=not_run." WARN: engine descriptor validation NOT RUN
  because `~/.local/opt/UnrealEngine-5.9/Engine/{Plugins,Source}` is absent on
  this host. Re-run after the A011 fix also passed (status: passed, errors: []).
- Shipping configuration: `Config/DefaultEngine.ini:2-4` sets
  GameDefaultMap/EditorStartupMap to `/Game/County/Maps/Lvl_CountyDrivingSandbox`
  and GlobalDefaultGameMode to
  `/Game/County/Blueprints/BP_CountySandboxGameMode`.

## Per-microtask findings (A011.01–A011.40)

The checklist microtasks are the generic 40-gate delivery template repeated in
every package. For an audit package the meaningful gates are evidence,
tracing, review, dependency audit, documentation and sign-off; runtime-build,
PIE, profiling and packaged-test gates cannot be satisfied under this task's
static-only constraint and are recorded as NOT RUN with the concrete blocker.

### A011.01 Baseline evidence, assumptions, risks, missing verification — DONE
Evidence above. Assumptions: UE 5.9 (`EnterpriseCounty.uproject` EngineAssociation);
UBT auto-adds each module's `Public/` to the include path, so a header under
`Public/` and an identical header under an explicit include root can collide.
Risks: template leakage inflates dedicated-server link graph and cook; duplicate
headers cause ambiguous include resolution. Missing verification: no engine
descriptor validation, no compile, no PIE (static-only task).

### A011.02 Trace to governing docs — DONE
- Section 1 table row for A011 (template variants, stubbed GameModes/AI,
  duplicate-style headers, broad UI/editor deps; quarantine/delete/finish;
  feature modules, clean targets, dedicated-server dependency audit).
- `Docs/plan/MULTIPLAYER_ARCHITECTURE.md:16` — dedicated server target headless,
  Linux headless target, Windows client/editor.
- `Docs/plan/Enterprise_County_GDD_v0.2.md:18,106` — dedicated-server modes,
  persistent world clock.
- `Docs/engineering/DEPENDENCIES.md:23` — JSON library inconsistency (see A011.33).
- `Docs/production/HANDOFFS/A003_quarantine_plan.md` — prior quarantine design
  (relocation-not-deletion); A011 is its audit companion.

### A011.03 Owners/approvers/sequence — DONE (recommendation)
Owner: Core Engine & Architecture. Backup: Integration/orchestrator. Approver:
product owner for quarantine deletions. Dependencies: A003 quarantine plan,
A007 persistence decision (JSON/SQLite), A005 command context. Sequence: audit
(this package) → owner sign-off on quarantine list → relocation in a later
content-safe pass → dedicated-server build verification on the Windows host.

### A011.04 Scope boundaries — DONE
In scope: runtime module Build.cs dependency audit, template/stub/duplicate
header audit, dedicated-server dependency review, minimal safe fixes.
Exclusions/deferred: deleting or relocating Variant_* content (binary .uasset/
.umap — editor review required), changing GameMode parent chains, resolving the
JSON persistence decision (A007), any Editor/PIE/build execution.

### A011.05 Review existing source/consumers/history — DONE
Full source inventory reviewed (see A011.33 table). Consumers of template
GameModes traced via `strings` on .uasset parent-class records (read-only):
- `BP_CountySandboxGameMode` → parent `TP_VehicleAdvGameMode` (shipping chain).
- `BP_CountySandboxPlayerController` → parent `TP_VehicleAdvPlayerController`.
- `BP_CountyVehicleHUD` → parent `TP_VehicleAdvUI`.
- `BP_CountyStarterCar` → parent `CountyStarterCarPawn`.
- Variant maps reference variant GameMode BPs whose parents are the variant C++
  GameModes (CombatGameMode, PlatformingGameMode, SideScrollingGameMode,
  TimeTrialGameMode, OffroadGameMode, TP_ThirdPersonGameMode).
- Sandbox map external actor references `BP_ThirdPersonCharacter`
  (→ `TP_ThirdPersonCharacter`), so the base third-person character is shipping.
- No County content references CombatCharacter/PlatformingCharacter/
  SideScrollingCharacter/CombatEnemy/SideScrollingNPC C++ classes.

### A011.06 Correct Gameplay Framework owner — DONE (finding)
Shipping authority chain is `BP_CountySandboxGameMode` (Blueprint) →
`ATP_VehicleAdvGameMode` (TP_VehicleAdv). This is a single owner but sits in a
template-named module; recommend a future rename/re-home to a neutral feature
module (e.g. CountyGame) once content references are re-pointed. No parallel
ownership found.

### A011.07 Pure-domain vs presentation bridge — DONE (finding)
`CountySimCore` is pure C++20 (no UObject/engine includes; verified by grep for
UCLASS/USTRUCT/Engine includes — none). `CountyGameplayContracts` is the
reflected bridge (USTRUCT/UINTERFACE present). `CountySimUI` is presentation
(UMG/Slate). Boundary is clean; recommend keeping CountySimCore UObject-free
(ADR-0002) when quarantine work lands.

### A011.08 Canonical schema/IDs/versions — N/A for this audit package
Data-schema gates belong to A007/A008; no A011-specific schema change made.

### A011.09 Authority/roles/validation — N/A (audit package); noted that
template GameModes carry no server-side validation logic (stub constructors).

### A011.10 States/transitions/invariants — N/A (audit package).

### A011.11 Idempotent command payloads — N/A (audit package); covered by A005.

### A011.12 Events/receipts/observability — N/A (audit package).

### A011.13 Persistence/commit/recovery — N/A (audit package); JSON/SQLite
decision deferred to A007 (see A011.33 finding).

### A011.14 Privacy/security/anti-cheat/legal — DONE (finding)
Template heritage carries Epic copyright headers (TP_ThirdPerson, TP_VehicleAdv,
Target.cs files) — redistribution is fine under the project EULA, but template
provenance should be noted in credits. No license blockers found in code.

### A011.15 Data definitions/schema validation — N/A (audit package).

### A011.16 Presentation requirements — DONE (finding)
UMG/Slate dependencies are justified by runtime widgets (see A011.33 table);
no editor-only UI dependency found in runtime modules.

### A011.17 Asset license/compatibility audit — PARTIAL (static only)
Template Variant_* content folders exist (Content/Variant_Combat 31 files,
Variant_OffRoad 3, Variant_Platforming 11, Variant_SideScrolling 19,
Variant_TimeTrial 6, VehicleTemplate 37, ThirdPerson 5). Binary assets not
opened; license/compat review deferred to content pass. Recommendation: quarantine
these folders together with their C++ counterparts after editor review.

### A011.18 Add approved assets — N/A (audit package).

### A011.19 UX/errors/undo/tutorials — N/A (audit package).

### A011.20 Accessibility/input/localization — N/A (audit package).

### A011.21 Domain rules in authoritative C++ owner — DONE (finding)
Template GameMode constructors are stubs (`// stub`, e.g.
`Source/TP_ThirdPerson/TP_ThirdPersonGameMode.cpp:8`,
`Source/TP_ThirdPerson/Variant_Combat/CombatGameMode.cpp:12`,
`Source/TP_VehicleAdv/Variant_OffRoad/OffroadGameMode.cpp:12`). They add no
domain logic; shipping domain lives in CountySimCore/CountyGameplayContracts.
Recommend finishing or quarantining these stubs per the A003 plan.

### A011.22 Components/interfaces/subsystems/delegates — DONE (finding)
No monolithic Blueprint ownership found in C++; subsystems
(UCountyDispatchSubsystem, UCountyCombatSubsystem, UCountyBankSubsystem moved to
TP_ThirdPerson/Economy in uncommitted work) are proper UWorldSubsystem owners.

### A011.23 Server command routing — DONE (finding)
`UCountyCommandContext` (uncommitted, CountyGameplayContracts) resolves identity
from PlayerState chain; template GameModes do not bypass this. No client-authority
leak found in audited template code.

### A011.24 Replicated read projections — N/A (audit package).

### A011.25 Non-authoritative feedback wiring — N/A (audit package).

### A011.26 Deterministic fixtures — N/A (audit package).

### A011.27 Unit tests — DONE (finding)
Automation tests present and guarded: `WITH_DEV_AUTOMATION_TESTS` in
CountyCharacterAppearanceTests.cpp:3, CountyFallDamagePolicyTests.cpp:7,
CountyFirearmDefinitionTests.cpp:3, CountyHealthComponentTests.cpp:3,
TutorialGuideTests.cpp:3; `WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS` in
VehicleFeatureRegressionTests.cpp:1 and CountyFirearmPresentationTests.cpp:3.
Standalone C++ tests in Tests/Unit/CountySimCoreTests.cpp (CMake). Not executed
here (static-only).

### A011.28 Property/fuzz/concurrency tests — N/A (audit package).

### A011.29 Persistence tests — N/A (audit package); A007 gate.

### A011.30 Two-client functional tests — N/A (audit package); requires Editor/PIE.

### A011.31 End-to-end scenarios — N/A (audit package); requires Editor/PIE.

### A011.32 Content validation — PARTIAL (static only)
Variant_* content folders and their __ExternalActors__/__ExternalObjects__
counterparts identified; orphan-ID/license validation deferred to content pass.

### A011.33 Static analysis + dependency-registry audit — DONE
`Scripts/audit_dependencies.py` passed (19 plugins, 5 modules; engine descriptor
validation not run — see A011.01). Module dependency audit (post-fix state;
Slate/SlateCore are still linked into every target transitively via UMG, but the
redundant explicit declarations were removed in the resume pass):

| Module | UMG | Slate (explicit) | Editor-only | Notes |
|---|---|---|---|---|
| CountySimCore | – | – | – | Pure C++; deps Core+RapidJSON. JSON inconsistency vs nlohmann (DEPENDENCIES.md:23). |
| CountySimUI | ✔ | – | – | UMG explicit; Slate/SlateCore arrive transitively via UMG. Justified by UUserWidget subclasses. |
| CountyGameplayContracts | – | – | – | Core/CoreUObject/Engine + CountySimCore; reflected bridge. |
| TP_ThirdPerson | ✔ | – | UnrealEd gated by `Target.bBuildEditor` (Build.cs:36-41) | UMG justified by HUD widgets; Slate was redundant; IKRig dep unused in C++ (used by content IK riggers); Niagara/StateTree/AIModule justified. |
| TP_VehicleAdv | ✔ | – | UnrealEd gated by `Target.bBuildEditor` (Build.cs:43-46) | UMG justified by vehicle HUD/tutorial widgets; Slate was redundant; ChaosVehicles justified. |

Editor leakage check: `UnrealEd` is added only under `if (Target.bBuildEditor)`
in both TP modules, so Game/Server targets do not link it. `GEditor` appears only
in test files already guarded by `WITH_EDITOR`. No editor-only dependency leaks
into runtime targets found.

Duplicate-header finding (FIXED): `Source/TP_ThirdPerson/Public/Combat/DispatchSubsystem.h`
was byte-identical (md5 69b7df8aec2dd1a80cf2b6cc819532f3) to
`Source/TP_ThirdPerson/Combat/DispatchSubsystem.h`, both declaring
`UCountyDispatchSubsystem`. With `TP_ThirdPerson/Combat` and the auto-added
`Public/` both on the include path, `#include "Combat/DispatchSubsystem.h"` was
ambiguous. Removed the redundant `Public/Combat/` copy (the `Combat/` copy is the
one included by DispatchSubsystem.cpp:3). No file referenced `Public/Combat`
explicitly (grep clean).

### A011.34 Windows Editor source sync — NOT RUN
Blocker: static-only task; no Editor launch authorized. Record for the Windows
host pass before any Editor build/PIE.

### A011.35 Targeted Windows build + Automation — NOT RUN
Blocker: no builds authorized in this task. Recommend running
EnterpriseCounty (Game), EnterpriseCountyServer (Server) and Automation on the
Windows host after quarantine decisions land.

### A011.36 Windows PIE review — NOT RUN (blocker: no Editor/PIE authorized).

### A011.37 Profiling — NOT RUN (blocker: no runtime execution authorized).

### A011.38 Packaged Win64 client/dedicated-server test — NOT RUN
(blocker: no packaging authorized). Dedicated-server dependency review done
statically: Server target links the same four modules; UMG/Slate are acceptable
on a headless server but add link weight — recommend confirming the Server target
builds clean on the Windows/Linux host and considering trimming UI-only deps if
server binary size matters.

### A011.39 Update specs/ADRs/registries/evidence — DONE
This report is the evidence artifact. Recommend linking it from
`Docs/production/PRODUCTION_STATE.md` and the A003 quarantine plan when the
orchestrator integrates.

### A011.40 Cross-discipline sign-off — OPEN
Quarantine/deletion recommendations below require owner approval before code or
content removal.

## Recommendations (quarantine vs delete)

1. **Quarantine (recommend, do not delete yet):** Variant_* C++ directories
   (TP_ThirdPerson: Variant_Combat, Variant_Platforming, Variant_SideScrolling;
   TP_VehicleAdv: Variant_OffRoad, Variant_TimeTrial) and their Content/
   counterparts. Rationale: shipping config does not reference them, but variant
   maps/BPs still parent to their C++ classes, so deletion would break those maps
   until re-pointed. Follow A003 relocation-not-deletion plan.
2. **Finish or quarantine stub GameModes:** ATP_ThirdPersonGameMode and the
   variant GameModes are stub constructors. Either finish them as real feature
   GameModes or quarantine with their variants. ATP_VehicleAdvGameMode is in the
   shipping parent chain — do not delete without re-pointing BP_CountySandboxGameMode.
3. **Keep** ATP_ThirdPersonCharacter (sandbox map references BP_ThirdPersonCharacter).
4. **Resolve JSON dependency (A007):** CountySimCore lists RapidJSON in Build.cs
   but JsonWorldStore.cpp includes <nlohmann/json.hpp>; CMake uses nlohmann_json.
   Pick one library and wire it into both build systems.
5. **Dedup headers:** done for DispatchSubsystem.h (this package). Watch for the
   same Public/-vs-explicit-root collision pattern when adding headers.
6. **Dedicated-server audit:** after quarantine, build EnterpriseCountyServer on
   the target host and confirm no UMG/Slate/UnrealEd link errors; consider moving
   UI-only deps to a feature module if server binary size matters.

## Files modified by A011

- Deleted: `Source/TP_ThirdPerson/Public/Combat/DispatchSubsystem.h`
  (byte-identical duplicate of `Source/TP_ThirdPerson/Combat/DispatchSubsystem.h`).
- Modified: `Source/CountySimUI/CountySimUI.Build.cs`,
  `Source/TP_ThirdPerson/TP_ThirdPerson.Build.cs`,
  `Source/TP_VehicleAdv/TP_VehicleAdv.Build.cs` (resume pass: removed redundant
  explicit `Slate`/`SlateCore` declarations; see below).
- Modified: `Docs/engineering/dependencies.json` (resume pass: synced the three
  affected `module_owners` records so the dependency audit stays consistent).
- Added: this report.

No Target.cs, .ini, or .uasset/.umap files were changed. Pre-existing
uncommitted work was preserved and not committed.

## Resume pass (2026-12-16): UMG/Slate redundancy fix

The original audit recorded UMG+Slate dependencies as "justified" but did not
remove the redundancy. Resume-pass analysis established the precise dependency
shape:

- No C++ source file in any runtime module includes a Slate header directly
  (`grep -rni 'Slate'` over includes returned zero hits). Every Slate type used
  in this codebase (`FSlateColor`, `FSlateFontInfo`, `FCoreStyle`,
  `FSlateChildSize`, `ESlateSizeRule`, `ESlateVisibility`) is reached through
  UMG widget headers, and the UMG module publicly depends on Slate/SlateCore.
- Therefore the explicit `Slate` entries in CountySimUI (public), TP_ThirdPerson
  (public) and TP_VehicleAdv (public), plus `SlateCore` in TP_ThirdPerson
  (private), were redundant declarations. Removing them does not change the
  effective link graph — UMG still pulls Slate and SlateCore into every target
  that links these modules — but it records the true direct dependencies and
  trims the declared surface for future dependency reviews and the dedicated
  server audit (A011.38).
- Changes applied: `Source/CountySimUI/CountySimUI.Build.cs` (dropped
  `Slate`, `SlateCore` from public deps), `Source/TP_ThirdPerson/TP_ThirdPerson.Build.cs`
  (dropped `Slate` from public, `SlateCore` from private),
  `Source/TP_VehicleAdv/TP_VehicleAdv.Build.cs` (dropped `Slate` from public).
- `Docs/engineering/dependencies.json` `module_owners` records for those three
  modules were updated to match, because `Scripts/audit_dependencies.py`
  validates that every listed dependency appears in the Build.cs.
- Verification: `python3 Scripts/audit_dependencies.py` re-run after the edits →
  "Dependency audit passed: 19 plugins and 5 project modules checked" (same
  expected engine-descriptor NOT RUN warning as A011.01).
- Remaining known inconsistency left for A007 (not touched here): CountySimCore
  lists `RapidJSON` in Build.cs while `JsonWorldStore.cpp` includes
  `<nlohmann/json.hpp>`; the CMake path uses `nlohmann_json`. Recorded in
  recommendation 4 above.
