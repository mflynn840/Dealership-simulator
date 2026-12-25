// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Lifecycle/CountyGraphicsDirectorSubsystem.h"
#include "CountyAtmosphereAndWaterDirector.generated.h"

class UMaterialParameterCollection;

/** Astronomical twilight classification derived from geometric solar elevation angle. */
UENUM(BlueprintType)
enum class ECountyCelestialTwilightPhase : uint8
{
	Day,
	GoldenHour,
	CivilTwilight,
	NauticalTwilight,
	AstronomicalTwilight,
	Night
};

/** Beaufort wind scale (0..10) driving lakefront Gerstner wave energy and whitecap foam. */
UENUM(BlueprintType)
enum class ECountyWaterBeaufortScale : uint8
{
	Calm0 UMETA(DisplayName="0 - Calm (Glass)"),
	LightAir1 UMETA(DisplayName="1 - Light Air"),
	LightBreeze2 UMETA(DisplayName="2 - Light Breeze"),
	GentleBreeze3 UMETA(DisplayName="3 - Gentle Breeze"),
	ModerateBreeze4 UMETA(DisplayName="4 - Moderate Breeze"),
	FreshBreeze5 UMETA(DisplayName="5 - Fresh Breeze"),
	StrongBreeze6 UMETA(DisplayName="6 - Strong Breeze"),
	NearGale7 UMETA(DisplayName="7 - Near Gale"),
	Gale8 UMETA(DisplayName="8 - Gale"),
	StrongGale9 UMETA(DisplayName="9 - Strong Gale"),
	Storm10 UMETA(DisplayName="10 - Whole Gale / Storm")
};

/** Preset lakefront/water body bathymetry and fetch character profiles. */
UENUM(BlueprintType)
enum class ECountyWaterBodyType : uint8
{
	CalmPond,
	Lakefront,
	RiverChannel,
	HarborBasin,
	OpenCoast
};

/** Water shader/physics simulation fidelity tier. */
UENUM(BlueprintType)
enum class ECountyWaterQualityTier : uint8
{
	Low,
	Medium,
	High,
	Epic,
	Cinematic
};

/** Physical inputs governing the celestial solar/lunar and atmospheric scattering solver. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyCelestialInput
{
	GENERATED_BODY()

	/** Calendar day of year (1 = Jan 1, 172 = Summer Solstice approx, 365 = Dec 31). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Atmosphere|Celestial", meta=(ClampMin="1", ClampMax="365"))
	int32 DayOfYear = 172;

	/** Observer latitude in decimal degrees (positive North, default mid-US County ~41.5 N). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Atmosphere|Celestial", meta=(ClampMin="-89.9", ClampMax="89.9"))
	float LatitudeDeg = 41.5f;

	/** Observer longitude in decimal degrees (positive East). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Atmosphere|Celestial", meta=(ClampMin="-180.0", ClampMax="180.0"))
	float LongitudeDeg = -87.6f;

	/** Local solar clock time in hours [0, 24). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Atmosphere|Celestial", meta=(ClampMin="0.0", ClampMax="24.0"))
	float LocalHour0To24 = 10.5f;

	/** Standard meridian offset from UTC in hours (used for equation-of-time solar offset). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Atmosphere|Celestial")
	float TimeZoneOffsetHours = -6.0f;

	/** Synodic lunar age in days [0, 29.530588]. 0 = New Moon, 14.765 = Full Moon. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Atmosphere|Celestial", meta=(ClampMin="0.0", ClampMax="29.5306"))
	float LunarAgeDays = 14.76f;

	/** Normalized cloud coverage [0 = clear, 1 = overcast]. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Atmosphere|Celestial", meta=(ClampMin="0.0", ClampMax="1.0"))
	float CloudCoverage01 = 0.15f;

	/** Linke/Preetham atmospheric turbidity (2.0 = crisp mountain, 3.5 = average, 6+ = hazy). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Atmosphere|Celestial", meta=(ClampMin="1.5", ClampMax="10.0"))
	float Turbidity = 2.8f;

	/** Relative humidity [0..1] scaling Mie aerosol haze and crepuscular rays. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Atmosphere|Celestial", meta=(ClampMin="0.0", ClampMax="1.0"))
	float Humidity01 = 0.45f;

	/** Near-ground ambient air temperature in Celsius (drives shimmer, frost, and snow). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Atmosphere|Celestial")
	float AirTemperatureC = 21.0f;

	/** Site elevation above mean sea level in meters (affects Rayleigh/Mie optical mass). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Atmosphere|Celestial", meta=(ClampMin="0.0", ClampMax="8000.0"))
	float AltitudeMeters = 190.0f;

	/** Suspended dust optical depth scalar [0..1]. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Atmosphere|Celestial", meta=(ClampMin="0.0", ClampMax="1.0"))
	float DustOpticalDepth = 0.08f;

	/** Stratospheric ozone Chappuis-band absorption multiplier (enhances twilight blue tint). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Atmosphere|Celestial", meta=(ClampMin="0.0", ClampMax="3.0"))
	float OzoneScale = 1.0f;

	/** Whether observer is inside an enclosed building (used for target EV100 curve). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Atmosphere|Celestial")
	bool bIndoors = false;
};

/** Fully evaluated physical sky, celestial, optical scattering, and exposure snapshot. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyCelestialState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Celestial")
	float SolarElevationDeg = 48.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Celestial")
	float SolarAzimuthDeg = 148.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Celestial")
	float SolarZenithDeg = 42.0f;

	/** Unit vector pointing FROM the ground toward the solar disc. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Celestial")
	FVector SolarDirection = FVector(0.5, 0.3, 0.8);

	/** Estimated direct solar irradiance reaching the ground in W/m^2. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Celestial")
	float SolarIrradianceWm2 = 750.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Celestial")
	float ColorTempKelvin = 5900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Celestial")
	FLinearColor SunLinearColor = FLinearColor::White;

	/** Normalized lunar phase [0 = New, 0.5 = Full, 1 = Next New]. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Celestial")
	float MoonPhase01 = 0.5f;

	/** Illuminated fraction of lunar disc [0..1] (0.5 * (1 - cos(2*pi*phase))). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Celestial")
	float MoonIlluminationFraction01 = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Celestial")
	float MoonElevationDeg = -45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Celestial")
	float MoonAzimuthDeg = 328.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Celestial")
	FVector MoonDirection = FVector(-0.5, -0.3, -0.8);

	/** Lunar direct irradiance in mW/m^2 (full moon at zenith ~ 3.2 mW/m^2 / ~0.27 lux). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Celestial")
	float MoonIrradianceMWm2 = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Celestial")
	FLinearColor MoonColor = FLinearColor(0.58f, 0.69f, 0.96f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Celestial")
	ECountyCelestialTwilightPhase TwilightPhase = ECountyCelestialTwilightPhase::Day;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Celestial")
	bool bIsDaytime = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Celestial")
	bool bIsGoldenHour = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Celestial")
	bool bIsBlueHour = false;

	/** Smooth [0..1] ramp spanning deep astronomical twilight (-18 deg) to full day (+15 deg). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Celestial")
	float DaylightFactor01 = 1.0f;

	/** Rayleigh scattering vector (meters^-1 scaled for UE SkyAtmosphere visualization). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Scattering")
	FLinearColor RayleighScatteringCoeff = FLinearColor(0.0058f, 0.0135f, 0.0331f, 1.0f);

	/** Mie scattering scalar coefficient. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Scattering")
	float MieScatteringCoeff = 0.0039f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Scattering")
	float RayleighOpticalDepth = 1.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Scattering")
	float MieOpticalDepth = 0.14f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Scattering")
	float OzoneOpticalDepth = 0.05f;

	/** Henyey-Greenstein Mie forward-scattering anisotropy g in [0.65..0.92]. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Scattering")
	float MieAnisotropyG = 0.80f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Scattering")
	float AtmosphericTurbidity = 2.8f;

	/** Chappuis-band ozone absorption tint applied strongly during civil/nautical twilight. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Scattering")
	FLinearColor OzoneAbsorptionTint = FLinearColor(0.65f, 0.78f, 1.0f, 1.0f);

	/** Scale multiplier applied to Aerial Perspective View Distance (1.0 = physical 1:1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Scattering")
	float AerialPerspectiveDistanceScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Sky")
	FLinearColor SkyZenithColor = FLinearColor(0.09f, 0.25f, 0.65f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Sky")
	FLinearColor SkyHorizonColor = FLinearColor(0.55f, 0.70f, 0.90f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Sky")
	float HorizonHazeFactor = 0.22f;

	/** Starfield visibility [0..1] taking solar elevation, moonlight washout, and clouds into account. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Night")
	float StarfieldVisibility01 = 0.0f;

	/** Milky Way band visibility [0..1] (stronger suppression from moonlight and haze). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Night")
	float MilkyWayFade01 = 0.0f;

	/** Crepuscular god-ray intensity [0..1] peaking at low sun elevation with partial moisture/clouds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Effects")
	float CrepuscularGodRayIntensity = 0.0f;

	/** Continuous UV scroll offset for projected volumetric cloud shadows. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Effects")
	FVector2D CloudShadowUVOffset = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Effects")
	FVector2D CloudShadowScrollVelocity = FVector2D(0.004f, 0.0015f);

	/** Screen-space heat-haze mirage distortion scalar [0..1] driven by temp, sun, and wind lull. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Effects")
	float HeatShimmerScalar = 0.0f;

	/** Target physical EV100 auto-exposure value derived from ambient scene luminance. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Exposure")
	float TargetAutoExposureEV100 = 13.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|Exposure")
	float RecommendedFogStartDistanceCm = 3500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|SolarDay")
	float SunriseHour = 5.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|SolarDay")
	float SunsetHour = 20.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|SolarDay")
	float DayLengthHours = 15.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atmosphere|SolarDay")
	float SolarNoonHour = 13.0f;
};

/** Single directional Gerstner wave octave in centimeters / radians. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyGerstnerWaveOctave
{
	GENERATED_BODY()

	/** Normalized horizontal travel direction in world XY. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Gerstner")
	FVector2D DirectionXY = FVector2D(1.0, 0.0);

	/** Wavelength lambda in centimeters. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Gerstner", meta=(ClampMin="20.0"))
	float WavelengthCm = 900.0f;

	/** Wave half-height amplitude A in centimeters. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Gerstner", meta=(ClampMin="0.0"))
	float AmplitudeCm = 22.0f;

	/** Crest sharpness steepness Q in [0..1] (scaled internally by 1/(k*A*N) to prevent loops). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Gerstner", meta=(ClampMin="0.0", ClampMax="1.0"))
	float SteepnessQ = 0.45f;

	/** Artist speed multiplier relative to physical dispersion phase speed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Gerstner", meta=(ClampMin="0.1", ClampMax="4.0"))
	float SpeedScale = 1.0f;

	/** Constant phase offset in radians to break periodicity across octaves. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Gerstner")
	float PhaseOffsetRad = 0.0f;

	/** Precomputed wavenumber k = 2*pi / lambda (rad/cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Gerstner")
	float WaveNumber = 0.00698f;

	/** Precomputed dispersion angular frequency omega = sqrt(g*k*tanh(k*d)) (rad/s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Gerstner")
	float AngularFrequency = 2.61f;

	/** Precomputed horizontal phase speed c = omega / k (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Gerstner")
	float DerivedPhaseSpeedCmS = 374.0f;
};

/** Wind, fetch, bathymetry, and artistic configuration for the Gerstner lakefront spectrum. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyWaterSpectrumParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Spectrum")
	ECountyWaterBeaufortScale BeaufortLevel = ECountyWaterBeaufortScale::GentleBreeze3;

	/** Effective 10-meter wind speed in meters per second. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Spectrum", meta=(ClampMin="0.0", ClampMax="40.0"))
	float WindSpeedMS = 4.5f;

	/** Wind propagation compass azimuth in degrees (0 = +X East, 90 = +Y North). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Spectrum")
	float WindDirectionDeg = 35.0f;

	/** Over-water fetch length in kilometers (Enterprise County lake ~ 2.5 - 8 km). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Spectrum", meta=(ClampMin="0.1", ClampMax="200.0"))
	float FetchKm = 4.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Spectrum")
	ECountyWaterBodyType WaterBodyType = ECountyWaterBodyType::Lakefront;

	/** Nominal resting lake surface Z elevation in Unreal world centimeters. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Spectrum")
	float BaseWaterLevelZ = 0.0f;

	/** Characteristic basin depth in centimeters (controls shallow-water dispersion slowdown). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Spectrum", meta=(ClampMin="50.0"))
	float CharacteristicDepthCm = 650.0f;

	/** Number of directional Gerstner octaves to synthesize [2..8]. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Spectrum", meta=(ClampMin="2", ClampMax="8"))
	int32 OctaveCount = 6;

	/** Computed dominant wavelength in centimeters after spectrum build. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Spectrum")
	float DominantWavelengthCm = 1100.0f;

	/** Computed significant wave height Hs (approx 4 * RMS) in centimeters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Spectrum")
	float SignificantWaveHeightCm = 48.0f;

	/** Global multiplier scaling steepness Q across all octaves. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Spectrum", meta=(ClampMin="0.0", ClampMax="1.5"))
	float ChoppinessScale = 1.0f;

	/** Micro-ripple normal perturbation intensity from capillary wind waves. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Spectrum", meta=(ClampMin="0.0", ClampMax="2.0"))
	float MicroRippleIntensity = 0.35f;

	/** Dynamic raindrop concentric ring ripple intensity [0..1]. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Spectrum", meta=(ClampMin="0.0", ClampMax="1.0"))
	float RainRippleIntensity = 0.0f;

	/** Jacobian threshold below which wave crests generate breaking whitecap foam. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Spectrum", meta=(ClampMin="0.1", ClampMax="1.0"))
	float FoamCrestThreshold = 0.62f;

	/** Horizontal shoreline foam band width in centimeters. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Spectrum", meta=(ClampMin="20.0"))
	float ShorelineFoamWidthCm = 240.0f;

	/** Optional deterministic seed offset for wave direction jitter and phase offsets. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Spectrum")
	int32 SpectrumSeed = 4219;
};

/** Physical Beer-Lambert optical absorption, caustic, and underwater fog palette. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyWaterBeerLambertConfig
{
	GENERATED_BODY()

	/** Shallow sandy turquoise tint near shoreline (0..1m). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Optics")
	FLinearColor ShallowColor = FLinearColor(0.11f, 0.56f, 0.58f, 1.0f);

	/** Mid-depth emerald/slate lake transition color (2..5m). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Optics")
	FLinearColor MidColor = FLinearColor(0.03f, 0.24f, 0.34f, 1.0f);

	/** Deep lake indigo water color (> 10m). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Optics")
	FLinearColor DeepColor = FLinearColor(0.01f, 0.05f, 0.14f, 1.0f);

	/** Per-channel absorption coefficients sigma (m^-1): red absorbs fastest, blue slowest. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Optics")
	FVector AbsorptionCoeffsPerMeter = FVector(0.45, 0.09, 0.042);

	/** Turbidity multiplier increasing scattering and shortening clarity depth. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Optics", meta=(ClampMin="0.2", ClampMax="6.0"))
	float TurbidityScalar = 1.15f;

	/** Suspended silt/algae scatter color blended into shallow water after storms. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Optics")
	FLinearColor SedimentTint = FLinearColor(0.18f, 0.22f, 0.11f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Optics", meta=(ClampMin="0.0", ClampMax="1.0"))
	float SedimentFactor01 = 0.08f;

	/** Sharpness exponent controlling Voronoi-like refracted caustic ridge contrast. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Optics", meta=(ClampMin="1.0", ClampMax="12.0"))
	float CausticFocusExponent = 4.2f;

	/** Depth in centimeters at which solar caustics fade to zero. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Optics", meta=(ClampMin="50.0"))
	float CausticDepthFadeCm = 520.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Optics", meta=(ClampMin="0.0", ClampMax="3.0"))
	float CausticMaxIntensity = 1.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Optics", meta=(ClampMin="0.0001"))
	float UnderwaterFogBaseDensity = 0.018f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Optics", meta=(ClampMin="0.0"))
	float UnderwaterFogDepthScale = 0.0016f;

	/** Water index of refraction (pure freshwater ~ 1.333 -> F0 ~ 0.020). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Optics", meta=(ClampMin="1.05", ClampMax="2.0"))
	float IndexOfRefraction = 1.333f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Optics", meta=(ClampMin="0.0", ClampMax="1.0"))
	float WaterRoughnessBase = 0.06f;
};

/** Full evaluated optical, geometric, and kinematic water sample at a world XY location. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyWaterSample
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Sample")
	FVector2D WorldXY = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Sample")
	float BaseWaterLevelZ = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Sample")
	FVector DisplacedPosition = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Sample")
	FVector DisplacementOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Sample")
	float HeightAboveBaseCm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Sample")
	FVector SurfaceNormal = FVector::UpVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Sample")
	FVector TangentX = FVector::ForwardVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Sample")
	FVector TangentY = FVector::RightVector;

	/** Jacobian determinant of horizontal mapping (values < 1 indicate wave crest folding/compression). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Sample")
	float JacobianDeterminant = 1.0f;

	/** Combined shoreline + whitecap foam mask [0..1]. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Sample")
	float CrestFoamFactor = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Sample")
	float DepthCm = 650.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Sample")
	FLinearColor DepthAbsorptionColor = FLinearColor(0.03f, 0.24f, 0.34f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Sample")
	FLinearColor TransmittanceRGB = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Sample")
	float CausticIntensity = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Sample")
	float FresnelReflectionWeight = 0.02f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Sample")
	float UnderwaterFogDensity = 0.02f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Sample")
	FLinearColor UnderwaterFogColor = FLinearColor(0.02f, 0.14f, 0.24f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Sample")
	float RainRippleOffsetCm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Sample")
	float SteepnessMetric = 0.0f;
};

/** Single pontoon/hull probe point for the 4-point buoyancy force & torque solver. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyWaterBuoyancyPoint
{
	GENERATED_BODY()

	/** Probe location in actor local space (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Buoyancy")
	FVector LocalOffsetCm = FVector::ZeroVector;

	/** Vertical hull capsule/sphere radius in cm determining gradual submersion transition. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Buoyancy", meta=(ClampMin="5.0"))
	float RadiusCm = 45.0f;

	/** Per-corner buoyancy trim multiplier (1.0 = uniform). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Buoyancy", meta=(ClampMin="0.0"))
	float BuoyancyMultiplier = 1.0f;

	/** Evaluated world-space probe center. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Buoyancy")
	FVector SampledWorldPos = FVector::ZeroVector;

	/** Evaluated water surface Z directly beneath/above the probe. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Buoyancy")
	float WaterSurfaceZ = 0.0f;

	/** Fraction of probe volume submerged [0 = airborne, 1 = fully underwater]. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Buoyancy")
	float SubmersionRatio01 = 0.0f;

	/** Force vector contributed by this corner in Newtons. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Buoyancy")
	FVector AppliedForceN = FVector::ZeroVector;

	/** Torque vector (r x F) contributed about body center in Newton-meters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Buoyancy")
	FVector AppliedTorqueNm = FVector::ZeroVector;
};

/** Input snapshot for the deterministic 4-point buoyancy & drag solver. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyWaterBuoyancyInput
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Buoyancy")
	FTransform BodyTransform = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Buoyancy")
	FVector LinearVelocityCmS = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Buoyancy")
	FVector AngularVelocityRadS = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Buoyancy", meta=(ClampMin="1.0"))
	float BodyMassKg = 1450.0f;

	/** Total displaced water volume when 100% submerged, in cubic meters (m^3). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Buoyancy", meta=(ClampMin="0.05"))
	float TotalDisplacementVolumeM3 = 3.2f;

	/** Water mass density in kg/m^3 (freshwater ~ 998, brackish/sea ~ 1025). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Buoyancy", meta=(ClampMin="500.0"))
	float WaterDensityKgM3 = 998.0f;

	/** Linear hydrodynamic drag coefficient scaled by submerged fraction. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Buoyancy", meta=(ClampMin="0.0"))
	float LinearWaterDrag = 1.65f;

	/** Angular rotational drag coefficient in water. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Buoyancy", meta=(ClampMin="0.0"))
	float AngularWaterDrag = 2.4f;

	/** Extra vertical heave damping preventing oscillatory bobbing instability. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Buoyancy", meta=(ClampMin="0.0"))
	float VerticalDamping = 2.8f;

	/** Half-extents used to auto-populate 4 corner probes if LocalProbePoints is empty. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Buoyancy")
	FVector AutoHullHalfExtentsCm = FVector(180.0, 85.0, 45.0);

	/** Optional explicit probe points (expects 4 corners; auto-built from half-extents when empty). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water|Buoyancy")
	TArray<FCountyWaterBuoyancyPoint> LocalProbePoints;
};

/** Output force, torque, and submersion telemetry from SolveBuoyancy4Point. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyWaterBuoyancyResult
{
	GENERATED_BODY()

	/** Total force vector (buoyancy + linear drag + vertical damping) in Newtons. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Buoyancy")
	FVector NetForceWorldN = FVector::ZeroVector;

	/** Total torque vector (buoyancy moment + angular drag) in Newton-meters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Buoyancy")
	FVector NetTorqueWorldNm = FVector::ZeroVector;

	/** Pure upward Archimedes buoyancy force magnitude in Newtons. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Buoyancy")
	float BuoyancyUpForceN = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Buoyancy")
	FVector DragForceN = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Buoyancy")
	float AverageSubmersion01 = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Buoyancy")
	int32 SubmergedProbeCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Buoyancy")
	bool bIsFloating = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Buoyancy")
	bool bIsFullySubmerged = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Buoyancy")
	FVector CenterOfBuoyancyWorld = FVector::ZeroVector;

	/** Evaluated per-corner probe states (typically 4). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Buoyancy")
	TArray<FCountyWaterBuoyancyPoint> ProbeResults;
};

/** Compact summary returned when inspecting a Beaufort sea-state preset. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyWaterBeaufortSummary
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Spectrum")
	ECountyWaterBeaufortScale Scale = ECountyWaterBeaufortScale::Calm0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Spectrum")
	FString Label;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Spectrum")
	float WindSpeedMS = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Spectrum")
	float SignificantWaveHeightCm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Spectrum")
	float DominantWavelengthCm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Spectrum")
	float FoamCoverageEstimate01 = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Spectrum")
	bool bSmallCraftAdvisory = false;
};

/**
 * Snapshot struct matching Enterprise County's MPC_CountyWeather Material Parameter Collection.
 * Scalar and vector fields map 1:1 to shader parameter names documented in WAVE6_GRAPHICS_AND_AUDIO.md.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyWeatherMPCSnapshot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather|MPC")
	float Wetness = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather|MPC")
	float PuddleLevel = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather|MPC")
	float SnowCover = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather|MPC")
	float FrostAmount = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather|MPC")
	float DustHaze = 0.08f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather|MPC")
	float RainStreakIntensity = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather|MPC")
	float RainRippleStrength = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather|MPC")
	FVector2D WindDirectionXY = FVector2D(0.82, 0.57);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather|MPC")
	float WindSpeedMS = 2.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather|MPC")
	float WindGustStrength = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather|MPC")
	float CloudCoverage = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather|MPC")
	float CloudShadowUVOffsetX = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather|MPC")
	float CloudShadowUVOffsetY = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather|MPC")
	float LightningFlash = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather|MPC")
	float FogDensityScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather|MPC")
	float HeatShimmer = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather|MPC")
	float TemperatureCelsius = 21.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather|MPC")
	float SunColorTempKelvin = 5900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather|MPC")
	float SunElevationDeg = 48.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather|MPC")
	float AerialPerspectiveScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather|MPC")
	float StarfieldVisibility = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather|MPC")
	float WetRoughnessOverride = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather|MPC")
	float DryDarkeningFactor = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather|MPC")
	float WaterBaseLevelZ = 0.0f;
};

/**
 * Physical Celestial Sky, Multi-Octave Gerstner Lakefront Water, 4-Point Buoyancy,
 * and MPC_CountyWeather Parameter Director for Enterprise County (UE 5.9).
 *
 * Pure static evaluation APIs allow deterministic headless unit tests without GPU or RHI,
 * while stateful subsystem methods drive continuous cloud shadows, surface wetness/puddles/snow,
 * lakefront wave time, and material parameter collection pushes at runtime.
 */
UCLASS()
class TP_THIRDPERSON_API UCountyAtmosphereAndWaterDirector : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	// --- Runtime Configuration & Simulation ---

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Atmosphere")
	void SetCelestialInput(const FCountyCelestialInput& NewInput);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Atmosphere")
	const FCountyCelestialInput& GetCelestialInput() const { return CelestialInput; }

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Atmosphere")
	const FCountyCelestialState& GetCurrentCelestialState() const { return CurrentCelestialState; }

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Water")
	void SetWaterSpectrumParams(const FCountyWaterSpectrumParams& NewParams);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Water")
	const FCountyWaterSpectrumParams& GetWaterSpectrumParams() const { return WaterSpectrumParams; }

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Water")
	const TArray<FCountyGerstnerWaveOctave>& GetActiveWaveOctaves() const { return ActiveWaveOctaves; }

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Water")
	void SetBeerLambertConfig(const FCountyWaterBeerLambertConfig& NewConfig);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Water")
	const FCountyWaterBeerLambertConfig& GetBeerLambertConfig() const { return BeerLambertConfig; }

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Water")
	void SetWaterQualityTier(ECountyWaterQualityTier NewTier);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Water")
	ECountyWaterQualityTier GetWaterQualityTier() const { return WaterQualityTier; }

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Water")
	void SetBeaufortScale(ECountyWaterBeaufortScale NewScale, float WindDirectionDeg = 35.0f);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Atmosphere")
	void SyncFromWeatherState(ECountyWeatherState Weather, float AmbientTempC, float LightningFlash01 = 0.0f);

	/** Advances cloud shadow UVs, water simulation clock, and wetness/puddle/snow/frost hysteresis. */
	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Atmosphere")
	void AdvanceSimulation(float DeltaSeconds, float RainIntensityOverride01 = -1.0f);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Atmosphere")
	const FCountyWeatherMPCSnapshot& GetWeatherMPCSnapshot() const { return WeatherSnapshot; }

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Water")
	float GetWaterSimulationTime() const { return WaterSimTimeSeconds; }

	/** Pushes WeatherSnapshot into an MPC_CountyWeather asset instance if world and asset are valid. */
	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Atmosphere")
	bool PushSnapshotToMPC(UMaterialParameterCollection* WeatherMPC) const;

	/** Evaluates a live sample using the subsystem's current spectrum, octaves, and simulation time. */
	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Water")
	FCountyWaterSample SampleWaterAtLocation(const FVector2D& WorldXY, float WaterDepthCm, const FVector& CameraWorldPos) const;

	/** Evaluates 4-point buoyancy using the subsystem's active wave spectrum and simulation time. */
	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Water")
	FCountyWaterBuoyancyResult EvaluateBuoyancyForBody(const FCountyWaterBuoyancyInput& Input) const;

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Atmosphere")
	FString BuildAtmosphereDebugSummary() const;

	// --- Pure Static Celestial & Atmospheric Physics ---

	static FCountyCelestialState EvaluateCelestialState(const FCountyCelestialInput& Input);

	static void ComputeSolarPosition(
		int32 DayOfYear,
		float LatitudeDeg,
		float LocalHour0To24,
		float& OutElevationDeg,
		float& OutAzimuthDeg,
		float& OutDeclinationDeg,
		float& OutHourAngleDeg);

	static float ComputeEquationOfTimeMinutes(int32 DayOfYear);

	static void ComputeSunriseSunsetHours(
		int32 DayOfYear,
		float LatitudeDeg,
		float& OutSunriseHour,
		float& OutSunsetHour,
		float& OutDayLengthHours);

	static void ComputeMoonPhaseAndPosition(
		float LunarAgeDays,
		int32 DayOfYear,
		float LatitudeDeg,
		float LocalHour0To24,
		float& OutPhase01,
		float& OutIllumination01,
		float& OutElevationDeg,
		float& OutAzimuthDeg);

	static ECountyCelestialTwilightPhase ClassifyTwilightPhase(float SolarElevationDeg);

	static FString GetTwilightPhaseDisplayName(ECountyCelestialTwilightPhase Phase);

	static void ComputeOpticalDepthKasten(
		float ZenithAngleDeg,
		float AltitudeMeters,
		float& OutRayleighOpticalDepth,
		float& OutMieOpticalDepth,
		float& OutOzoneOpticalDepth);

	static float ComputeSolarIrradianceWm2(
		float SolarElevationDeg,
		float Turbidity,
		float AltitudeMeters,
		float CloudCoverage01);

	static float ComputeAutoExposureEV100Curve(
		float SolarElevationDeg,
		float MoonIllumination01,
		float CloudCoverage01,
		bool bIndoors);

	static FLinearColor ComputeAtmosphericKelvinColor(float SolarElevationDeg, float Turbidity, float& OutKelvin);

	static TArray<FCountyCelestialState> EvaluateCelestialArcDay(
		int32 DayOfYear,
		float LatitudeDeg,
		int32 SampleCount,
		float CloudCoverage01);

	// --- Pure Static Gerstner Water Spectrum, Optics & Buoyancy ---

	static float BeaufortToWindSpeedMS(ECountyWaterBeaufortScale Scale);
	static ECountyWaterBeaufortScale WindSpeedMSToBeaufort(float WindSpeedMS);
	static FString GetBeaufortLabel(ECountyWaterBeaufortScale Scale);

	static TArray<FCountyGerstnerWaveOctave> BuildWaveSpectrum(FCountyWaterSpectrumParams& InOutParams);

	static FVector EvaluateWaterDisplacement(
		const FVector2D& WorldXY,
		float TimeSeconds,
		const FCountyWaterSpectrumParams& Params,
		const TArray<FCountyGerstnerWaveOctave>& Octaves);

	static float EvaluateWaveHeight(
		const FVector2D& WorldXY,
		float TimeSeconds,
		const FCountyWaterSpectrumParams& Params,
		const TArray<FCountyGerstnerWaveOctave>& Octaves);

	static FVector EvaluateWaveNormal(
		const FVector2D& WorldXY,
		float TimeSeconds,
		const FCountyWaterSpectrumParams& Params,
		const TArray<FCountyGerstnerWaveOctave>& Octaves);

	static FCountyWaterSample EvaluateWaterSample(
		const FVector2D& WorldXY,
		float TimeSeconds,
		float WaterDepthCm,
		const FCountyWaterSpectrumParams& Params,
		const TArray<FCountyGerstnerWaveOctave>& Octaves,
		const FCountyWaterBeerLambertConfig& ColorConfig,
		const FVector& CameraWorldPos);

	static FLinearColor EvaluateBeerLambertColor(float DepthCm, const FCountyWaterBeerLambertConfig& Config);

	static float EvaluateShorelineFoamFactor(
		float DepthCm,
		float JacobianDeterminant,
		float ShorelineWidthCm,
		float CrestThreshold,
		float TimeSeconds,
		const FVector2D& WorldXY);

	static float EvaluateCausticIntensity(
		float DepthCm,
		float SunElevationDeg,
		float CloudCoverage01,
		const FVector2D& WorldXY,
		float TimeSeconds,
		const FCountyWaterBeerLambertConfig& Config);

	static float EvaluateFresnelSchlick(float CosTheta, float IndexOfRefraction = 1.333f);

	static float EvaluateRainRipple(const FVector2D& WorldXY, float TimeSeconds, float RainIntensity01);

	static FCountyWaterBuoyancyResult SolveBuoyancy4Point(
		const FCountyWaterBuoyancyInput& Input,
		float TimeSeconds,
		const FCountyWaterSpectrumParams& Params,
		const TArray<FCountyGerstnerWaveOctave>& Octaves);

	static FCountyWaterBeaufortSummary ComputeBeaufortSpectrumSummary(
		ECountyWaterBeaufortScale Scale,
		float FetchKm = 4.2f);

private:
	void RebuildSpectrumAndRefreshSnapshot();
	static FVector SphericalAltAzToUnitVector(float ElevationDeg, float AzimuthDeg);
	static float DeterministicHash2D(float X, float Y);

	FCountyCelestialInput CelestialInput;
	FCountyCelestialState CurrentCelestialState;

	FCountyWaterSpectrumParams WaterSpectrumParams;
	FCountyWaterBeerLambertConfig BeerLambertConfig;
	TArray<FCountyGerstnerWaveOctave> ActiveWaveOctaves;
	ECountyWaterQualityTier WaterQualityTier = ECountyWaterQualityTier::High;

	FCountyWeatherMPCSnapshot WeatherSnapshot;
	FVector2D AccumulatedCloudUV = FVector2D::ZeroVector;
	float WaterSimTimeSeconds = 0.0f;
	float TargetRainIntensity = 0.0f;
	float TargetDustHaze = 0.08f;
	float TargetLightningFlash = 0.0f;
	float FogDensityMultiplier = 1.0f;
};
