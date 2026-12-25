# Wave 6 — Vehicle Realism, Customization, Financing, Cargo/Towing & HUD

Module: `TP_VehicleAdv`  
Prefixes: `CountyVehRealism`, `CountyVehMod`, `CountyVehFinance`, `CountyCargo`, `CountyTrailer`, `CountyVehHUD`  
Test namespace: `EnterpriseCounty.Wave6.Vehicles.*`

## 1. Files Delivered

| File | Primary Responsibility |
| --- | --- |
| `Source/TP_VehicleAdv/County/CountyVehicleRealismComponent.{h,cpp}` | Powertrain fluids, thermostat/fan/overheat thermal loop, battery/alternator/starter cranking, 4-wheel tire/brake wear & grip, 9-zone collision damage + integer-cents repair quotes, odometer/trips, warning lamps, lights/signals/wipers/cruise/seatbelt. |
| `Source/TP_VehicleAdv/County/CountyVehicleCustomizationAndTuning.{h,cpp}` | 34-color factory paint palette, 7 paint finishes & PBR shader params, 12 rim styles, window tint/aero/exhaust/suspension/engine tune/brakes/tires/horn catalogs, vanity plate validation, derived performance delta calculator, street-legality checks, depreciation, dealership appraisal, exact integer-cents amortization & early payoff, and wholesale auction bidding engine. |
| `Source/TP_VehicleAdv/County/CountyCargoAndTowingComponent.{h,cpp}` | Cargo bed/trunk manifest with mass/volume caps, CoG shift vector, axle weight shift, fragile G-shock damage, tie-down strap decay, cold-chain thermal drift/spoilage, SAE J684 hitch ratings (Class 1–5), trailer sway physics, gooseneck/flatbed vehicle hauling, and tow-truck hookup state machine. |
| `Source/TP_VehicleAdv/County/CountyVehicleHUDModel.{h,cpp}` | Stateless telemetry snapshot builder formatting speed (MPH/KPH), tach/shift-light/gear, fuel/EV range, engine temp/oil/voltage, boost PSI, turn/hazard/beam/wiper indicators, trip/odo, cruise badge, severity-sorted warnings, tire/damage overlays, cargo/tow strip, and engine/turbo/shift-pop audio parameters. |
| `Source/TP_VehicleAdv/Tests/CountyVehicleRealismTests.cpp` | 11 headless automation tests covering every Wave 6 vehicle subsystem. |

## 2. Realism Tuning Constants

### Powertrain, Cooling & Fluids (`UCountyVehicleRealismComponent`)
- **Fuel Grades:** `Octane87`, `Octane89`, `Octane93`, `Diesel`, `ElectricKWh`. Low-octane knock penalty `2.5%` per octane deficit (capped at `22%`); gas/diesel misfuel drops compatibility to `0.28` and blends tank contamination. EV regenerative braking recovers charge during coasting/braking/downhill grades.
- **Thermostat & Fan:** Thermostat opens linearly across `[ThermostatOpenTempC, +9C]` (default `88–97C`). Radiator fan turns **ON** at `98C`, **OFF** at `92C` (hysteresis). Overheat warning fires at `108C`; boiling vents coolant above `112C`; head-gasket/thermal damage accrues above `115C`.
- **Electrical:** Resting 12V battery curve spans `11.45V` (0%) to `12.68V` (100%). Starter cranking draws `185 A` (`-2.65V` dip) and requires `>= 18%` charge. Running alternator targets `14.35V` scaled by `AlternatorHealth` and RPM.
- **Tires & Brakes:** Tread depth `8.0 mm` new (`1.6 mm` legal threshold). Wet hydroplaning drops grip sharply below `3.0 mm`. Brake fade starts at `420C` (+ brake kit bonus) and tapers down to `0.34x` effectiveness over `+260C`.

### Body Damage Zones & Collision Routing
Local-space impulse direction routes automatically to: `FrontBumper`, `Hood`, `Windshield`, `Doors`, `QuarterPanels`, `RearBumper`, `Roof`, `Undercarriage`, and `EngineBay`.
- Severe **Front/Hood** hits bleed damage into `EngineBay` and open a `RadiatorLeakLitersPerMin`.
- **Undercarriage** hits open an `OilLeakLitersPerMin` and induce front-wheel `AlignmentDriftDeg`.
- Severe **Door** hits trip `bAnyDoorAjar`; **Roof** hits propagate into `Windshield`.
- Repair quotes use exact integer `int64` cents (`Parts + Labor + Paint + Fluids + Tires/Brakes + Tax`).

## 3. Customization, Legality & Financial Tables

### Legal Compliance Defaults (`ComputePerformanceReport`)
| System | Default Legal Limit | Flag |
| --- | --- | --- |
| Window Tint | `<= 35%` darkness | `bWindowTintLegal` |
| Exhaust Noise | `<= 95 dB` | `bExhaustNoiseLegal` |
| Tire Compound | DOT street tires (`Slick` illegal) | `bTiresStreetLegal` |
| Ride Height | `-4.5 cm` to `+8.5 cm` | `bSuspensionHeightLegal` |
| Emissions Tune | `Stock / Eco / Street / Sport` legal; `Track / Turbo / Supercharger` off-road only | `bEmissionsLegal` |
| Horn | `TrainHorn` prohibited on public roads | `bHornStreetLegal` |
| License Plate | `2–8` chars, `A–Z 0–9 space -`, profanity/leetspeak filter, reserved prefixes (`GOV`, `PD`, `EMS`, `FD`, `ADMIN`, `POL`) | `FCountyVehModPlateValidation` |

### Credit Tiers & Baseline APR (`GetBaselineAprBps`)
| Tier | Credit Score | New APR | Used APR (+1.15%) | Max LTV |
| --- | --- | --- | --- | --- |
| `SuperPrime` | `780+` | `4.49%` | `5.64%` | `130%` |
| `Prime` | `720–779` | `5.89%` | `7.04%` | `122%` |
| `NearPrime` | `660–719` | `8.25%` | `9.40%` | `115%` |
| `Subprime` | `580–659` | `12.49%` | `13.64%` | `105%` |
| `DeepSubprime` | `< 580` | `17.99%` | `19.14%` | `92%` |

Amortization runs for `12..84` months in integer cents. The final scheduled payment reconciles remaining principal exactly to **`$0.00` (0 cents drift)**.

### Wholesale Auction Fees
- **Buyer Fee:** `<$5k -> $275`, `<$10k -> $425`, `<$20k -> $575`, `<$40k -> $750`, `$40k+ -> 2.5%`.
- **Seller Fee:** `<$10k -> $225`, `<$25k -> $350`, `$25k+ -> 1.75%`.
- **Anti-Sniping:** Bids placed inside `SoftCloseThresholdSeconds` (default `15s`) reset remaining clock to `SoftCloseExtensionSeconds` (`20s`).

## 4. Cargo & Towing Ratings

| SAE Hitch Class | Max Gross Trailer Weight |
| --- | --- |
| `Class1` | `907 kg` (2,000 lb) |
| `Class2` | `1,588 kg` (3,500 lb) |
| `Class3` | `3,629 kg` (8,000 lb) |
| `Class4` | `5,443 kg` (12,000 lb) |
| `Class5` | `9,072 kg` (20,000 lb) |

- **Tongue Weight Safe Band:** `10%–15%` bumper pull / receiver; `15%–25%` gooseneck / fifth-wheel.
- **Sway Oscillator:** Critical speed increases with proper tongue weight, gooseneck geometry, and anti-sway bar. Above critical speed, net damping turns negative and triggers `bSwayWarning` (`>= 6.5°`) and `bJackknifeRisk` (`>= 22°`).
- **Tow-Truck Hookup FSM:** `Idle -> Approaching -> PositioningBoom -> Winching -> SecuringChains -> Towing -> Releasing -> Idle` (transitions to `Faulted` if cable tension exceeds hitch limit × 1.1).

## 5. Chaos Vehicle & UMG Integration Guide

1. **Attach Components:** Add `UCountyVehicleRealismComponent`, `UCountyVehicleCustomizationComponent`, and `UCountyCargoAndTowingComponent` to `ACountyDealershipVehiclePawn` (or Blueprint subclass) with `bAutoTickSimulation = true`.
2. **Push Per-Frame Inputs (Server-Authoritative):**
   - From `UChaosWheeledVehicleMovementComponent`, fill `RealismComp->PendingSimInput`:
     - `SpeedKmh = FMath::Abs(GetForwardSpeed() * 0.036f)`
     - `EngineRpm = GetEngineRotationSpeed()`
     - `ThrottleInput / BrakeInput / SteeringNormalized / CurrentGear`
     - `AdditionalLoadMassKg = CargoComp->GetCargoTelemetry().TotalCargoMassKg + CargoComp->GetTrailerState().TotalTrailerMassKg`
   - Push derived mod multipliers from `CustomizationComp->GetCachedReport()`:
     - `FuelConsumptionMultiplier`, `BrakeFadeThresholdBonusC`, `TireCompoundGripBonus`.
3. **Apply Realism Outputs to Chaos:**
   - Multiply forward throttle input by `State.ThrottleCapMultiplier * State.CurrentTorqueEfficiency`.
   - Apply wheel corner `GripMultiplier` and `EffectiveBrakeMultiplier` to wheel friction/brake torque.
   - Add `State.AlignmentSteeringPull` as mild steering bias.
   - Forward Chaos `NotifyHit` physics impulses into `RealismComp->ApplyCollisionImpulse(NormalImpulse.Size(), LocalDir, SpeedKmh)`.
4. **Drive Materials & Lights:**
   - Bind `CustomizationComp->GetActivePaintShaderParams()` scalars (`Metallic`, `Roughness`, `ClearCoat`, `ClearCoatRoughness`, `PearlescentShift`) and `PrimaryColor`/`SecondaryColor` to a dynamic vehicle body material instance.
5. **Drive HUD & MetaSound Audio:**
   - Call `UCountyVehicleHUDLibrary::BuildHUDSnapshotFromComponents(RealismComp, CargoComp, HudInput)` on the local client (or UI tick at 20–30 Hz).
   - Feed `Snapshot.AudioParams` (`EnginePitchMultiplier`, `EngineLoadFactor`, `TurboWhineGain`, `bWastegateBlowoffTrigger`, `bShiftPopTrigger`, `TireScreechGain`, `BrakeSquealGain`, `RadiatorFanGain`, `bTurnSignalRelayClick`, `bSeatbeltChimeActive`, `WiperSwooshGain`) directly into MetaSound parameters.

## 6. Running Wave 6 Automation Tests

In Unreal Editor / headless Automation Runner:
```text
Automation RunTests EnterpriseCounty.Wave6.Vehicles
```
Tests:
1. `FuelConsumptionVsLoad`
2. `OverheatingAndCoolantLeak`
3. `TirePunctureGripAndBrakeFade`
4. `BodyDamageZonesAndLights`
5. `BatteryStarterAndAlternator`
6. `CustomizationLegalityAndResale`
7. `FinancingAmortizationCents`
8. `WholesaleAuctionBidding`
9. `CargoCoGAndFragileShock`
10. `TrailerSwayAndTowStateMachine`
11. `HUDModelFormatting`
