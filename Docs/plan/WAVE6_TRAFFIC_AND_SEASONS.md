# Wave 6 Pillar 2: Ambient Road Traffic, Pedestrian Schedules, Wildlife & 4-Season World Simulation

## Overview

This pillar adds two deterministic, headless-testable Unreal Engine 5.9 `UWorldSubsystem` modules under `Source/TP_ThirdPerson/NPC/`:

1. **`UCountyTrafficDirectorSubsystem`** (`CountyTrafficDirectorSubsystem.h` / `.cpp`)
   - 8-district county road network graph (`Civic`, `MainStreet`, `Residential`, `Industrial`, `Roadside`, `RuralGateway`, `Lakefront`, `HighwayCorridor`) matching the meter/centimeter coordinate frame in `Docs/plan/WORLD_DESIGN.md`.
   - 20 interconnected intersection nodes, bidirectional road segments with school/work/downtown/loading/bridge/highway speed zones, signalized & unsignalized crosswalks, directed lanes with turn permissions & neighbor pointers, and 64 typed parking stalls (`Parallel`, `Angled`, `Perpendicular`, `Compact`, `Handicapped`, `LoadingBay`, `EVCharging`, `EmergencyOnly`).
   - Signal controllers supporting `Uncontrolled`, `YieldControlled`, `TwoWayStop`, `FourWayStop` (strict FIFO arrival queue with single-vehicle clearance box), `FixedCycleLight`, `ActuatedLight` (loop detector extension & gap-out + protected left skip), `Roundabout`, `PedestrianScramble`, and safe emergency-vehicle preemption (`Yellow -> AllRed -> PreemptGreen`).
   - Ambient AI vehicle pool with 10 archetypes (`Sedan`, `SUV`, `Pickup`, `Van`, `Semi`, `Bus`, `Sports`, `Patrol`, `Ambulance`, `Tractor`), **Intelligent Driver Model (IDM)** longitudinal car-following, kinematic stopping-distance scaling by surface friction, MOBIL-inspired adjacent-lane gap acceptance, siren yielding, hazard-light stalls & tow service dispatch, parking stall search/reservation, distance-based LOD tiering (`Full`, `Reduced`, `Virtual`), and deterministic `FRandomStream` seeding.
   - 48 persistent NPC commuters with 24-hour routines (`Sleep`, `CommuteWork`, `WorkShift`, `Lunch`, `Errands`, `Leisure`, `CommuteHome`), integer-cent household budgets, 5 wellness needs (`Hunger`, `Energy`, `Social`, `Safety`, `Fun`), composite mood/stress, directed relationship affinity edges (`Trust`, `Respect`, `Familiarity`), multi-hop gossip diffusion with credibility decay & deduplication, and district pedestrian density curves.

2. **`UCountyWildlifeAndSeasonsSubsystem`** (`CountyWildlifeAndSeasons.h` / `.cpp`)
   - 4-season calendar & astronomical almanac (`Spring`, `Summer`, `Autumn`, `Winter`, day-of-year `1..365`, hemisphere-aware) with NOAA/Spencer-style solar declination, sunrise/sunset/day-length curves, sunrise/sunset compass azimuths, and synodic 29.53-day lunar phase/illumination/moonrise.
   - Asymmetric diurnal ambient temperature curve (coldest ~05:15, warmest ~15:00) with wind chill, heat index, Magnus-Tetens dew point, frost/heat stress scalars, and derived weather alerts (`FrostAdvisory`, `HardFreeze`, `HeatAdvisory`, `ExtremeHeatwave`, `HighPollenAlert`, `HeavySnowAdvisory`, `IceWarning`, `DroughtWatch`).
   - Degree-day + solar + rain-on-snow accumulation/melt physics, seasonal foliage color ramp (`Green -> Gold -> Crimson -> Bare` + `FLinearColor FoliageTintColor`), pollen allergen index, and road ice risk.
   - Agricultural Growing Degree Days (`GDD`, base 10 °C / cap 30 °C), orchard chill hours (`0..7.2 °C`), safe planting window flag, frost damage risk, irrigation demand, and harvest bonus multiplier.
   - 12-species wildlife catalog (`Deer`, `Elk`, `RedFox`, `Rabbit`, `WildTurkey`, `BaldEagle`, `Hawk`, `MallardDuck`, `Coyote`, `BlackBear`, `Bass`, `Trout`) with herds/flocks/packs/schools driven by diurnal/seasonal state machines (grazing, drinking, bedding, foraging, hunting, rutting, migration, hibernation bedding, swimming, alert, spook/flee).
   - Crepuscular (dawn/dusk) & rut-season road-crossing hazard evaluator, Lotka-Volterra-inspired predator-prey balance, player wildlife sighting journal with first-discovery tracking, and 6 regulated hunting/fishing/sanctuary zones (license checks, wrap-around season bounds, federally protected species blocks, bag limits, minimum fish keep lengths, catch-and-release).

---

## Integration Hooks

### 1. `UCountyGraphicsDirectorSubsystem` (`Source/TP_ThirdPerson/Lifecycle/`)
- Feed `UCountyWildlifeAndSeasonsSubsystem::GetSolarAlmanac()` sunrise/sunset hours and `GetCurrentSnowAndFoliage().FoliageTintColor` into time-of-day lighting and `MPC_CountyWeather` foliage tint parameters.
- Feed `GetCurrentSnowAndFoliage().SnowDepthCm`, `GroundAlbedoBoost01`, and `WetnessFromMelt01` into snow-cover material blending and puddle wetness.
- Pass `UCountyGraphicsDirectorSubsystem` rain intensity (`0..1`) into both `UCountyTrafficDirectorSubsystem::AdvanceTrafficSimulation(..., WeatherRainIntensity01, ...)` and `UCountyWildlifeAndSeasonsSubsystem::AdvanceSeasonsAndWildlife(..., PrecipitationMmPerHour, ...)`.

### 2. `CountyFarmAndMarket` (Future / Parallel Pillar)
- Query `UCountyWildlifeAndSeasonsSubsystem::GetCurrentGDD()` for daily crop growth increments (`DailyGDD`), orchard dormancy progress (`CumulativeChillHours`), planting eligibility (`bSafePlantingWindow`), frost damage events (`FrostCropDamageRisk01`), irrigation scheduling (`IrrigationDemand01`), and seasonal yield multipliers (`HarvestBonusMultiplier`).
- Query `UCountyTrafficDirectorSubsystem::EvaluateDistrictFootTraffic(MainStreet / RuralGateway, ...)` to modulate farmers-market and roadside stand shopper volume.

### 3. `UCountyPopulationSubsystem` & `UCountyPoliceDispatchSubsystem`
- Bridge `FCountyCommuterProfile` household IDs and `CurrentDistrict` states with `UCountyPopulationSubsystem` anchor actors when detailed nearby `ACountyResidentCharacter` projections are spawned.
- Forward active patrol/ambulance siren transforms to `SetAgentSirenActive` and `RequestIntersectionPreemption` so ambient traffic pulls right and signals clear safely through `Yellow -> AllRed -> PreemptGreen`.
- Feed `GetHighestRoadCrossingRisk(SimHour)` to roadside caution UI or dispatch advisories during autumn dawn/dusk windows.

---

## Automation Tests

All tests reside in `Source/TP_ThirdPerson/NPC/CountyTrafficDirectorTests.cpp` (`#if WITH_DEV_AUTOMATION_TESTS`, `EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter`):

- `EnterpriseCounty.Wave6.Traffic.IDMBrakingAndStopping`
- `EnterpriseCounty.Wave6.Traffic.LaneChangeGapAcceptance`
- `EnterpriseCounty.Wave6.Traffic.SignalPreemptionAndPedestrianPhase`
- `EnterpriseCounty.Wave6.Traffic.FourWayStopFIFO`
- `EnterpriseCounty.Wave6.Traffic.CommuterScheduleAndGossip`
- `EnterpriseCounty.Wave6.Seasons.YearTemperatureAndDaylightCurves`
- `EnterpriseCounty.Wave6.Seasons.SnowAccumulationMeltAndFoliage`
- `EnterpriseCounty.Wave6.Seasons.DeerCrossingRiskAndHerdSpook`

---

## Future Art, Spline & Physics Notes

- **Road Splines & Intersections:** Bind `FCountyRoadSegment` and `FCountyLaneDefinition` IDs to authored `USplineComponent` road lanes on `/Game/County/Maps/Lvl_CountyDrivingSandbox`; project `LongitudinalMeters` + `LateralOffsetMeters` directly onto spline tangents.
- **Traffic Vehicle Visuals:** Spawn instanced/lightweight proxies for `Reduced` tier agents and full Chaos-wheeled `TP_VehicleAdv` actors only for `Full` tier vehicles inside `FullLODRadiusCm` (default 140 m).
- **Signal Heads & Crosswalks:** Bind `QuerySignalAspectForApproach` directly to emissive signal-head dynamic material instances and pedestrian `WALK`/`DON'T WALK` signage.
- **Wildlife Meshes & Audio:** Pair `ECountyWildlifeSpecies` definitions with CC0/retargeted creature rigs and ambient dawn/dusk calls (elk bugle during rut, mallard flock splashes, hawk cries, frog/cricket night bed).
