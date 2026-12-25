# Wave 6 Pillar 1 — Law, Courts, Elections, Warrants & Prison Simulation

Status: Implemented (C++ source + headless automation tests; awaiting coordinator UE build & live map placement)

## Files Created
1. `Source/TP_ThirdPerson/Lifecycle/CountyJusticeAndElections.h` / `.cpp`
   - `UCountyJusticeAndElectionsSubsystem` (`UGameInstanceSubsystem`, `TP_THIRDPERSON_API`)
2. `Source/TP_ThirdPerson/Lifecycle/CountyPrisonAndCourthouse.h` / `.cpp`
   - `FCountyPrisonSimulation` (headless pure C++ simulation engine)
   - `ACountyPrisonFacility` (`AActor`, procedural multi-part correctional facility)
   - `ACountyCourthouseBuilding` (`AActor`, procedural classical county courthouse)
3. `Source/TP_ThirdPerson/Lifecycle/CountyJusticeAndElectionsTests.cpp`
   - 11 `IMPLEMENT_SIMPLE_AUTOMATION_TEST` suites under `EnterpriseCounty.Wave6.Justice.*`

## Architecture Overview

### 1. Courthouse Docket & Criminal Justice (`UCountyJusticeAndElectionsSubsystem`)
- **Strict integer-cent math**: All fines, court costs, bail/bonds, surety fees, restitution, campaign budgets, filing fees, fiscal impact projections, and treasury balances use `int64` cents.
- **No-retroactivity guarantee**: Every `FCountyCourtCaseRecord` snapshots `ActivePolicy.LawVersion` into `IncidentLawVersion` on `OpenCase`. Subsequent ordinance enactments increment `LawVersion` without altering pending cases.
- **Penal code catalog**: 19 statutory charges across `Infraction`, `Misdemeanor`, `Felony`, and `CapitalFelony` tiers (matching `LAW_AND_CRIME.md` unlawful-killing seriousness rules).
- **Evidence chain of custody**: Non-negative 64-bit FNV-1a digest (`ComputeEvidenceDigest`), duplicate `SourceEventId` dedupe, seal enforcement, custody-hop transfer validation, forensic lab testing, tampering detection, and fruit-of-the-poisonous-tree suppression when linked warrants are quashed or expired.
- **Warrants**: `Arrest`, `Search`, and `Bench` warrants with probable-cause scoring (`ComputeProbableCauseScore`), judicial conflict-of-interest recusal (`CheckConflictOfInterest`), expiry sweep (`ExpireOverdueWarrants`), execution tracking, and cascading evidence suppression on `QuashWarrant`.
- **Bail & Bond Schedule**: `ReleaseOnOwnRecognizance`, `CashBail`, `SuretyBond` (10% non-refundable premium), and `DeniedNoBail`. Forfeiture credits the treasury and automatically issues a `Bench` warrant.
- **Plea Bargains**: Discounted reduced-charge offers driven by `ComputeEvidenceStrength`, prior convictions, and docket congestion, with judge band validation vetoing out-of-band deals.
- **Jury Pool & Deliberation**: Deterministic `FRandomStream`-seeded juror panels (6 misdemeanor / 12 felony) with multi-round peer persuasion, burden-of-proof thresholds, unanimous `Guilty`/`NotGuilty` verdicts, and `HungJury` outcomes.
- **Sentencing, Appeals & Expungement**: Statutory-band sentencing with pretrial detention credit, victim restitution, appellate panel independence check (trial judge/investigator barred from hearing appeal), reversal/modification fine refunds, and waiting-period/restitution-gated record sealing.
- **Immutable Audit Log**: Every mutation appends `FCountyJusticeAuditEntry` with timestamp, actor, domain, action, entity ID, and detail text.

### 2. County Government & Elections
- **7 Elected Offices**: `Mayor`, `Sheriff`, `DistrictAttorney`, `CountyJudge`, `CouncilDistrict1..3` (NPC incumbents seeded at initialization).
- **8 County Districts**: `HarborView`, `OldTown`, `IndustrialBelt`, `PineRidge`, `Meadowbrook`, `HeartlandMall`, `WestFarmlands`, `CivicCenter` with population, turnout, economic sensitivity, swing propensity, and 7-axis policy leanings.
- **Election Engine**: Candidate residency/fee/felony validation, integer-cent donations and rally spending caps, deterministic debates, ballot revision deduplication, `Plurality` (with automatic top-2 runoff when majority threshold is missed) and `RankedChoice` (IRV round-by-round elimination with exhausted ballot tracking), deterministic tie-breaks, and automatic office-holder certification.
- **Legislation State Machine**: `Draft -> Validated -> PublicComment -> CouncilVote -> Passed/Rejected -> Vetoed/Overridden -> Published -> Effective`. Charter validation rejects retroactive bills, bills of attainder, and out-of-bounds parameter values. Supports executive veto and 2/3 council override.
- **Petitions, Recall & Impeachment**: Implements `max(2, ceil(0.20 * eligible))` signature threshold; successful removal appoints a time-limited interim NPC official and schedules a special election.

### 3. Prison Simulation & Civic Actors (`CountyPrisonAndCourthouse.{h,cpp}`)
- **Dual-Clock Custody (`FCountyPrisonSimulation`)**: Tracks both `ServedCalendarSeconds` and `ServedActiveSeconds` (offline advances calendar only; `Escaped` pauses both clocks per `LAW-10`).
- **Intake & Release Pipelines**: 7-stage booking/intake prevents duplicate active custody records for the same actor. 6-stage release clearance is strictly idempotent (`bPropertyReturnedOnce` ensures escrowed cash, commissary cents, and items are returned once).
- **Daily Schedule & Needs**: `LightsOn`, `Breakfast`, `Yard`, `WorkDetail`, `Lunch`, `Education`, `Dinner`, `LockDown` phases driving staffing requirements, activity permissions, and inmate needs (`Hunger`, `Energy`, `Hygiene`, `Safety`, `Social`, `Morale`, `Stress`).
- **Jobs, Commissary, Contraband & Visitation**: 5 security-gated jobs (`Laundry`, `Kitchen`, `Woodshop`, `LicensePlates`, `Library`) paying commissary cents; 10-item commissary catalog with stock and daily spend cap; shakedown contraband searches; screened visitation requests.
- **Good Behavior, Parole & Abstract Escape Challenge**: Clean-day sentence reductions (capped 30% non-violent / 15% violent), 3-seat deterministic parole board hearings, and strictly non-operational abstract escape challenges with 30-minute cooldowns.
- **Procedural Actors**: `ACountyPrisonFacility` (perimeter walls, 4 corner watch towers, sally port, admin/booking wing, cell blocks A–D, mess hall, workshop, basketball yard, signage, night floodlights) and `ACountyCourthouseBuilding` (raised podium, grand steps, 6 cylindrical portico columns, stepped pediment, cupola dome/lantern/spire, sliding entry doors, interior judge dais/bench, witness stand, jury box, counsel tables, gallery benches, flagpole). Both safely use `/Engine/BasicShapes/Cube.Cube` and `/Engine/BasicShapes/Cylinder.Cylinder` with null guards.

## Automation Test Index
All tests live in `Source/TP_ThirdPerson/Lifecycle/CountyJusticeAndElectionsTests.cpp`:
- `EnterpriseCounty.Wave6.Justice.EvidenceChainAndTampering`
- `EnterpriseCounty.Wave6.Justice.WarrantLifecycleAndSuppression`
- `EnterpriseCounty.Wave6.Justice.BailBondAndForfeiture`
- `EnterpriseCounty.Wave6.Justice.PleaBargainEngine`
- `EnterpriseCounty.Wave6.Justice.JuryDeliberationDeterminism`
- `EnterpriseCounty.Wave6.Justice.SentencingMatrixAndRetroactivity`
- `EnterpriseCounty.Wave6.Justice.AppealsAndExpungement`
- `EnterpriseCounty.Wave6.Justice.ElectionTallyRunoffAndIRV`
- `EnterpriseCounty.Wave6.Justice.LegislationAndPetitions`
- `EnterpriseCounty.Wave6.Justice.PrisonJobsCommissaryContraband`
- `EnterpriseCounty.Wave6.Justice.PrisonDualClockParoleEscapeRelease`

## Future Integration Notes
- Wire `ACountyCourthouseBuilding` and `ACountyPrisonFacility` into level placement scripts and add `ICountyInteractable` doors/podium prompts when ready.
- Persist docket cases, warrants, active law snapshots, office holders, and inmate custody dossiers into `UCountyDurableStore` (SQLite/WAL) using atomic ledger commits as described in `LAW-12`.
- Bridge `UCountyPoliceDispatchSubsystem` citations/arrests into `UCountyJusticeAndElectionsSubsystem::OpenCase` and route convicted jail sentences into `ACountyPrisonFacility::AdmitInmateBP`.
- Connect active ordinance values (`SalesTaxBasisPoints`, `FuelTaxCentsPerGallon`, `BusinessLicenseFeeCents`, `DefaultSpeedLimitMPH`, `CurfewHour`) to economy, gas-station, and traffic subsystems.
