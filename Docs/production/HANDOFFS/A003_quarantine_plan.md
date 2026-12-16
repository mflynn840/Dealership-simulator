---
noteId: "5adf2910f8f011f1b861c33cdc2f50c7"
tags: []

---

# A003 Quarantine Plan — Template & Stub Gameplay Code

Date: 2026-12-16 | Agent: EP-Orchestrator | Package: A003 (Quarantine template and stub gameplay code from shipping modules)

## Baseline survey (A003.01–A003.05)

### Template GameMode classes found in shipping modules

| Class | File | Module |
|---|---|---|
| APlatformingGameMode | Source/TP_ThirdPerson/Variant_Platforming/PlatformingGameMode.h | TP_ThirdPerson |
| ACombatGameMode | Source/TP_ThirdPerson/Variant_Combat/CombatGameMode.h | TP_ThirdPerson |
| ASideScrollingGameMode | Source/TP_ThirdPerson/Variant_SideScrolling/SideScrollingGameMode.h | TP_ThirdPerson |
| ATP_ThirdPersonGameMode | Source/TP_ThirdPerson/TP_ThirdPersonGameMode.h | TP_ThirdPerson |
| ATP_VehicleAdvGameMode | Source/TP_VehicleAdv/TP_VehicleAdvGameMode.h | TP_VehicleAdv |
| AOffroadGameMode | Source/TP_VehicleAdv/Variant_OffRoad/OffroadGameMode.h | TP_VehicleAdv |
| ATimeTrialGameMode | Source/TP_VehicleAdv/Variant_TimeTrial/TimeTrialGameMode.h | TP_VehicleAdv |

### Template variant source directories

- Source/TP_ThirdPerson/: Variant_Combat, Variant_Platforming, Variant_SideScrolling
- Source/TP_VehicleAdv/: Variant_OffRoad, Variant_TimeTrial

### Corresponding content folders (binary assets — do not delete without editor review)

- Content/Variant_Combat, Variant_Platforming, Variant_SideScrolling,
  Variant_OffRoad, Variant_TimeTrial

### Active shipping configuration

- `Config/DefaultEngine.ini`: GlobalDefaultGameMode =
  `/Game/County/Blueprints/BP_CountySandboxGameMode` (Blueprint-based, NOT any
  template GameMode). Template GameModes are not referenced by shipping config.

### Economy code living in vehicle module (feeds A004)

- Source/TP_VehicleAdv/Economy/CountyBankSubsystem.{h,cpp}

### Stub/TODO markers

- grep for TODO/FIXME/Stub/placeholder in Source/ returned no files — template
  code is complete-but-irrelevant rather than stubbed.

## Quarantine decision (A003.06–A003.10 design gates)

**Recommendation: quarantine by relocation, not deletion.**

1. Move the five `Variant_*` source directories under a new
   `Source/TP_ThirdPerson/Quarantine/` and `Source/TP_VehicleAdv/Quarantine/`
   grouping OR exclude them from shipping targets via Build.cs
   (`...ExcludeFromPaks`/target-specific compile defines). Lowest-risk first
   step: verify no shipping Blueprint references them, then mark editor-only.
2. Keep `ATP_ThirdPersonGameMode`/`ATP_VehicleAdvGameMode` until BP_CountySandboxGameMode
   is confirmed as their replacement parent chain; then retire templates in a
   follow-up with an ADR (A013 owns shipping-map/GameMode ownership policy).
3. Content `Variant_*` folders: leave in place (binary assets, nonmergeable);
   flag for editor-side redirector-safe relocation during A013 map ownership work.
4. Economy relocation (A004) is a separate package; A003 only records the boundary.

## Risks & missing verification

- Windows Editor build must confirm quarantine compiles (A003.35 gate) — NOT RUN.
- Blueprint references to template classes cannot be fully verified without
  editor asset registry query — pending MCP asset-reference audit.
- No production content deleted; all changes reversible via git.

## Execution status

- A003.01–A003.10: completed by this survey (evidence: this file).
- A003.11–A003.40: pending implementation + Windows verification wave.
