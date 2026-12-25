# Enterprise County — Wave 6 Pillar 4: Advanced Graphics, Atmosphere, Lakefront Water, Decals, Adaptive Audio & Frame Profiler

This document specifies the UE 5.9 C++ architecture, shader/`MPC_CountyWeather` parameter contract, surface decal & VFX pool budgets, acoustic/music mix pipeline, and per-domain frame profiling targets implemented in Wave 6 Pillar 4.

## Added Source Files

| File | Primary Export | Scope |
|---|---|---|
| `Source/TP_ThirdPerson/Lifecycle/CountyAtmosphereAndWaterDirector.{h,cpp}` | `UCountyAtmosphereAndWaterDirector` (`UWorldSubsystem`) | Physical celestial/sky solver, multi-octave Gerstner lakefront water, 4-point buoyancy solver, Beer-Lambert optical water model, `MPC_CountyWeather` snapshot builder |
| `Source/TP_ThirdPerson/Lifecycle/CountySurfaceDecalsAndVFX.{h,cpp}` | `UCountySurfaceDecalPoolSubsystem` (`UWorldSubsystem`) | Pooled decal ring-buffer with memory/cap/priority/distance eviction, surface compatibility matrix, tire-skid ribbon continuity, rain-wash decay, LOD report, bounded VFX trigger queue |
| `Source/TP_ThirdPerson/Lifecycle/CountyAudioAndMixDirector.{h,cpp}` | `UCountyAudioAndMixDirector` (`UGameInstanceSubsystem`) | 11-surface footstep/tire foley matrix, Doppler/occlusion/rolloff/air-absorption 3D acoustics, 12 reverb zone presets, 11-layer adaptive music stem director, 5 ducking triggers, 8-bus mixer |
| `Source/TP_ThirdPerson/Lifecycle/CountyPerformanceProfilerSubsystem.{h,cpp}` | `UCountyPerformanceProfilerSubsystem` (`UGameInstanceSubsystem`) | Rolling 600-sample frame ring buffer (`p50`/`p95`/`p99`/`1% low`/`0.1% low`), 10-domain budgets for 30/60/90/120 FPS, PID dynamic-resolution governor with hysteresis, PSO hitch & texture streaming alerts, CSV/Markdown reports |
| `Source/TP_ThirdPerson/Lifecycle/CountyAtmosphereAndWaterTests.cpp` | `EnterpriseCounty.Wave6.*` | Headless UE automation test suite |

---

## 1. Physical Celestial & Atmospheric Sky Model

Implemented as deterministic pure C++ static solvers on `UCountyAtmosphereAndWaterDirector` (zero GPU/RHI requirement for headless tests):

- **Solar Geometry:** Cooper (1969) solar declination + Equation of Time + hour angle + azimuth (clockwise from North) + atmospheric-refraction sunrise/sunset (`90.833°` zenith).
- **Twilight Phases:** `Day` (`> 6°`), `GoldenHour` (`0°..6°`), `CivilTwilight` (`-6°..0°`), `NauticalTwilight` (`-12°..-6°`), `AstronomicalTwilight` (`-18°..-12°`), `Night` (`<= -18°`).
- **Optical Scattering:** Kasten & Young (1989) air-mass model driving `RayleighOpticalDepth`, `MieOpticalDepth`, `OzoneOpticalDepth`, Henyey-Greenstein `MieAnisotropyG`, Chappuis-band `OzoneAbsorptionTint`, and `AerialPerspectiveDistanceScale`.
- **Lunar Model:** Synodic lunar age (`0..29.530588d`), phase fraction `0..1`, illuminated disc fraction, opposition surge irradiance (`mW/m²`), and sky washout suppression of `StarfieldVisibility01` and `MilkyWayFade01`.
- **Effects & Exposure:** Crepuscular god-ray intensity bell curve (`2°..18°` elevation), continuous wind-driven cloud shadow UV scroll offset, ground heat shimmer scalar, horizon haze, and physical EV100 auto-exposure curve (`-2.5` starlight to `+14.6` sunny-16, indoor clamp `4.5..8.2`).

## 2. Multi-Octave Gerstner Lakefront Water System

- **Beaufort Scale (`0..10`):** Maps wind speed (`0.2..26.8 m/s`) and lake fetch (`km`) to a 2–8 octave JONSWAP/Pierson-Moskowitz-inspired Gerstner wave spectrum with finite-depth dispersion $\omega = \sqrt{gk\tanh(kd)}$.
- **Non-Looping Safety:** Enforces $\sum Q_i k_i A_i \le 0.88$ so crests sharpen naturally without folding inside-out.
- **Exact Analytical Evaluation:**
  - `EvaluateWaterDisplacement` (horizontal Gerstner pinch + vertical wave + deterministic raindrop concentric ripples)
  - `EvaluateWaveHeight` (2-iteration fixed-point inversion correcting horizontal pinch at crests)
  - `EvaluateWaveNormal` (exact tangent cross product from analytical partial derivatives)
  - `EvaluateWaterSample` (Jacobian determinant, shoreline + whitecap foam, Beer-Lambert transmittance, refracted caustic filaments, Schlick Fresnel with freshwater `IOR = 1.333`, underwater fog density/tint)
- **4-Point Buoyancy Force & Torque Solver:** `SolveBuoyancy4Point` evaluates 4 symmetric hull/pontoon probes, computes Archimedes force in Newtons, restoring torque `r × F` in Newton-meters, linear/heave/angular hydrodynamic drag, and floating/submerged flags.

## 3. `MPC_CountyWeather` Shader Parameter Contract

`UCountyAtmosphereAndWaterDirector::PushSnapshotToMPC` writes these exact names:

### Scalar Parameters
`Wetness`, `PuddleLevel`, `SnowCover`, `FrostAmount`, `DustHaze`, `RainStreakIntensity`, `RainRippleStrength`, `WindSpeedMS`, `WindGustStrength`, `CloudCoverage`, `LightningFlash`, `FogDensityScale`, `HeatShimmer`, `TemperatureCelsius`, `SunColorTempKelvin`, `SunElevationDeg`, `AerialPerspectiveScale`, `StarfieldVisibility`, `WetRoughnessOverride`, `DryDarkeningFactor`, `WaterBaseLevelZ`.

### Vector Parameters
- `WindVector`: `(DirX, DirY, WindSpeedMS, WindGustStrength)`
- `CloudShadowOffset`: `(UVOffsetX, UVOffsetY, ScrollVelX, ScrollVelY)`
- `SunColor`: linear RGB from blackbody curve
- `OzoneTint`: linear RGB Chappuis twilight multiplier

## 4. Surface Decals & VFX Trigger Queue

### Decal Pool Categories (Default Caps & Memory)

| Category | Cap | Est. Bytes | Lifetime (s) | Rain-Wash Mult | Max Draw (cm) | Default Priority |
|---|---|---|---|---|---|---|
| `TireSkidmark` | 128 | 1,536 | 110 | 2.6× | 9,500 | Normal |
| `BrakingRubber` | 96 | 1,536 | 135 | 1.9× | 9,500 | Normal |
| `MudTrack` | 80 | 1,792 | 75 | 4.2× | 6,500 | Low |
| `FootstepDust` | 64 | 1,024 | 12 | 5.5× | 3,200 | Low |
| `BootPrint` | 96 | 1,024 | 42 | 4.8× | 3,600 | Low |
| `RainPuddle` | 48 | 4,096 | 180 | 0.0× (refreshes) | 11,000 | Normal |
| `OilLeak` | 40 | 2,560 | 240 | 1.2× | 6,200 | High |
| `ScorchMark` | 32 | 3,072 | 300 | 0.85× | 12,000 | High |
| `BulletImpact` | 80 | 1,280 | 160 | 0.25× | 5,500 | High |
| `GlassShard` | 48 | 2,048 | 140 | 0.15× | 4,800 | Normal |
| `PaintTransfer` | 36 | 1,536 | 200 | 0.55× | 6,500 | High |
| `LeafPile` | 48 | 3,072 | 260 | 1.6× | 8,500 | Low |

Global defaults: `512` max active decals, `2 MB` estimated GPU/CPU memory cap. Eviction ranks low priority → normalized age → distance.

### Pooled VFX Queue
Effects: `Sparks`, `ExhaustPuff`, `Steam`, `TireSmoke`, `WaterSpray`, `SplashRing`, `DustPlume`, `LightningArc`, `BonfireEmbers`, `CookingSizzleSteam`. Default capacity `192`, max dispatches per frame `24`, distance-culled except `Critical` priority.

## 5. Audio, Foley, Acoustics & Adaptive Music

- **11-Surface Foley Matrix:** `Asphalt`, `Concrete`, `Gravel`, `Dirt`, `Grass`, `Mud`, `Wood`, `Tile`, `Metal`, `Snow`, `Water` across `Dry`, `Wet`, `Snowy`, `Icy` conditions for footsteps (`Walk`, `Run`, `Landing`) and tires (`Roll`, `Skid`, `Splash`).
- **3D Acoustics:** Physical Doppler shift clamped `[0.5, 2.0]`, Inverse/Linear/Logarithmic distance rolloff, occlusion/obstruction logarithmic LPF (`20 kHz → 420 Hz`) and attenuation (up to `-18 dB` solid wall), humidity-sensitive air-absorption HF rolloff.
- **12 Reverb Zone Presets:** `OutdoorOpen`, `StreetCanyon`, `TownHallMarble`, `DinerWarm`, `GarageConcrete`, `WarehouseCavern`, `MotelCarpet`, `ForestCanopy`, `UnderwaterMuffled`, `TunnelEcho`, `PrisonCell`, `RainCarInterior`.
- **11 Adaptive Music Layers:** `Calm`, `DayTown`, `GoldenHour`, `NightChill`, `BusinessRush`, `Rainy`, `Pursuit`, `Tension`, `Combat`, `Funeral`, `Victory` mixing 6 stems (`Pad`, `Bass`, `Percussion`, `Melody`, `AmbienceBed`, `TensionPulse`).
- **Ducking & 8-Bus Mixer:** `Dialogue`, `PhoneCall`, `Siren`, `Radio`, `Alert` duck `Master`, `Music`, `SFX`, `Voice`, `Radio`, `Ambience`, `Vehicles`, `UI` with non-stacking max attenuation and linear↔dB conversion.

## 6. Per-Domain Frame Profiling Targets

| Domain | 30 FPS (33.33 ms) | 60 FPS (16.67 ms) | 90 FPS (11.11 ms) | 120 FPS (8.33 ms) |
|---|---|---|---|---|
| `GameThread` | 22.67 ms | 11.33 ms | 7.56 ms | 5.67 ms |
| `RenderThread` | 21.67 ms | 10.83 ms | 7.22 ms | 5.42 ms |
| `RHI/GPU` | 30.67 ms | 15.33 ms | 10.22 ms | 7.67 ms |
| `Shadows` | 4.80 ms | 2.40 ms | 1.60 ms | 1.20 ms |
| `LumenGI` | 6.40 ms | 3.20 ms | 2.13 ms | 1.60 ms |
| `Reflections` | 3.60 ms | 1.80 ms | 1.20 ms | 0.90 ms |
| `PostProcess` | 2.20 ms | 1.10 ms | 0.73 ms | 0.55 ms |
| `Audio` | 1.70 ms | 0.85 ms | 0.57 ms | 0.43 ms |
| `AI` | 3.20 ms | 1.60 ms | 1.07 ms | 0.80 ms |
| `Physics` | 4.40 ms | 2.20 ms | 1.47 ms | 1.10 ms |

### Automation Test Coverage
- `EnterpriseCounty.Wave6.Graphics.SolarAndTwilight`
- `EnterpriseCounty.Wave6.Graphics.GerstnerWaterAndBuoyancy`
- `EnterpriseCounty.Wave6.Graphics.DecalPoolAndVFXQueue`
- `EnterpriseCounty.Wave6.Graphics.ProfilerAndDynResHysteresis`
- `EnterpriseCounty.Wave6.Audio.FoleyAcousticsReverbAndMusic`
