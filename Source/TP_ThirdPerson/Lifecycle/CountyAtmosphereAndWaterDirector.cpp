// Copyright Epic Games, Inc. All Rights Reserved.

#include "Lifecycle/CountyAtmosphereAndWaterDirector.h"

#include "Engine/World.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Math/UnrealMathUtility.h"

namespace CountyAtmosphereConstants
{
	constexpr double Pi = 3.14159265358979323846;
	constexpr double TwoPi = 6.28318530717958647692;
	constexpr double DegToRad = Pi / 180.0;
	constexpr double RadToDeg = 180.0 / Pi;
	constexpr float GravityCmS2 = 980.665f;
	constexpr float GravityMS2 = 9.80665f;
	constexpr float SynodicMonthDays = 29.530588f;
	constexpr float SolarConstantWm2 = 1361.0f;
	constexpr float FullMoonZenithMWm2 = 3.2f;
}

void UCountyAtmosphereAndWaterDirector::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	CelestialInput = FCountyCelestialInput();
	WaterSpectrumParams = FCountyWaterSpectrumParams();
	BeerLambertConfig = FCountyWaterBeerLambertConfig();
	WaterQualityTier = ECountyWaterQualityTier::High;
	WaterSimTimeSeconds = 0.0f;
	AccumulatedCloudUV = FVector2D::ZeroVector;
	TargetRainIntensity = 0.0f;
	TargetDustHaze = CelestialInput.DustOpticalDepth;
	TargetLightningFlash = 0.0f;
	FogDensityMultiplier = 1.0f;

	RebuildSpectrumAndRefreshSnapshot();
}

void UCountyAtmosphereAndWaterDirector::Deinitialize()
{
	ActiveWaveOctaves.Empty();
	Super::Deinitialize();
}

bool UCountyAtmosphereAndWaterDirector::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game ||
		WorldType == EWorldType::PIE ||
		WorldType == EWorldType::Editor ||
		WorldType == EWorldType::GamePreview;
}

void UCountyAtmosphereAndWaterDirector::SetCelestialInput(const FCountyCelestialInput& NewInput)
{
	CelestialInput = NewInput;
	CelestialInput.DayOfYear = FMath::Clamp(CelestialInput.DayOfYear, 1, 365);
	CelestialInput.LatitudeDeg = FMath::Clamp(CelestialInput.LatitudeDeg, -89.9f, 89.9f);
	CelestialInput.LongitudeDeg = FMath::Clamp(CelestialInput.LongitudeDeg, -180.0f, 180.0f);
	CelestialInput.LocalHour0To24 = FMath::Fmod(CelestialInput.LocalHour0To24, 24.0f);
	if (CelestialInput.LocalHour0To24 < 0.0f)
	{
		CelestialInput.LocalHour0To24 += 24.0f;
	}
	CelestialInput.LunarAgeDays = FMath::Fmod(CelestialInput.LunarAgeDays, CountyAtmosphereConstants::SynodicMonthDays);
	if (CelestialInput.LunarAgeDays < 0.0f)
	{
		CelestialInput.LunarAgeDays += CountyAtmosphereConstants::SynodicMonthDays;
	}
	CelestialInput.CloudCoverage01 = FMath::Clamp(CelestialInput.CloudCoverage01, 0.0f, 1.0f);
	CelestialInput.Turbidity = FMath::Clamp(CelestialInput.Turbidity, 1.5f, 10.0f);
	CelestialInput.Humidity01 = FMath::Clamp(CelestialInput.Humidity01, 0.0f, 1.0f);
	CelestialInput.AltitudeMeters = FMath::Clamp(CelestialInput.AltitudeMeters, 0.0f, 8000.0f);
	CelestialInput.DustOpticalDepth = FMath::Clamp(CelestialInput.DustOpticalDepth, 0.0f, 1.0f);
	CelestialInput.OzoneScale = FMath::Clamp(CelestialInput.OzoneScale, 0.0f, 3.0f);

	CurrentCelestialState = EvaluateCelestialState(CelestialInput);
	CurrentCelestialState.CloudShadowUVOffset = AccumulatedCloudUV;
	WeatherSnapshot.SunColorTempKelvin = CurrentCelestialState.ColorTempKelvin;
	WeatherSnapshot.SunElevationDeg = CurrentCelestialState.SolarElevationDeg;
	WeatherSnapshot.CloudCoverage = CelestialInput.CloudCoverage01;
	WeatherSnapshot.TemperatureCelsius = CelestialInput.AirTemperatureC;
	WeatherSnapshot.HeatShimmer = CurrentCelestialState.HeatShimmerScalar;
	WeatherSnapshot.AerialPerspectiveScale = CurrentCelestialState.AerialPerspectiveDistanceScale;
	WeatherSnapshot.StarfieldVisibility = CurrentCelestialState.StarfieldVisibility01;
}

void UCountyAtmosphereAndWaterDirector::SetWaterSpectrumParams(const FCountyWaterSpectrumParams& NewParams)
{
	WaterSpectrumParams = NewParams;
	WaterSpectrumParams.OctaveCount = FMath::Clamp(WaterSpectrumParams.OctaveCount, 2, 8);
	WaterSpectrumParams.WindSpeedMS = FMath::Clamp(WaterSpectrumParams.WindSpeedMS, 0.0f, 40.0f);
	WaterSpectrumParams.FetchKm = FMath::Clamp(WaterSpectrumParams.FetchKm, 0.1f, 200.0f);
	WaterSpectrumParams.CharacteristicDepthCm = FMath::Max(50.0f, WaterSpectrumParams.CharacteristicDepthCm);
	WaterSpectrumParams.ChoppinessScale = FMath::Clamp(WaterSpectrumParams.ChoppinessScale, 0.0f, 1.5f);
	WaterSpectrumParams.RainRippleIntensity = FMath::Clamp(WaterSpectrumParams.RainRippleIntensity, 0.0f, 1.0f);
	WaterSpectrumParams.BeaufortLevel = WindSpeedMSToBeaufort(WaterSpectrumParams.WindSpeedMS);

	ActiveWaveOctaves = BuildWaveSpectrum(WaterSpectrumParams);
	WeatherSnapshot.WaterBaseLevelZ = WaterSpectrumParams.BaseWaterLevelZ;
}

void UCountyAtmosphereAndWaterDirector::SetBeerLambertConfig(const FCountyWaterBeerLambertConfig& NewConfig)
{
	BeerLambertConfig = NewConfig;
	BeerLambertConfig.TurbidityScalar = FMath::Clamp(BeerLambertConfig.TurbidityScalar, 0.2f, 6.0f);
	BeerLambertConfig.SedimentFactor01 = FMath::Clamp(BeerLambertConfig.SedimentFactor01, 0.0f, 1.0f);
	BeerLambertConfig.CausticFocusExponent = FMath::Clamp(BeerLambertConfig.CausticFocusExponent, 1.0f, 12.0f);
	BeerLambertConfig.CausticDepthFadeCm = FMath::Max(50.0f, BeerLambertConfig.CausticDepthFadeCm);
	BeerLambertConfig.IndexOfRefraction = FMath::Clamp(BeerLambertConfig.IndexOfRefraction, 1.05f, 2.0f);
}

void UCountyAtmosphereAndWaterDirector::SetWaterQualityTier(ECountyWaterQualityTier NewTier)
{
	WaterQualityTier = NewTier;
	switch (NewTier)
	{
	case ECountyWaterQualityTier::Low:
		WaterSpectrumParams.OctaveCount = 3;
		WaterSpectrumParams.MicroRippleIntensity = 0.10f;
		break;
	case ECountyWaterQualityTier::Medium:
		WaterSpectrumParams.OctaveCount = 4;
		WaterSpectrumParams.MicroRippleIntensity = 0.22f;
		break;
	case ECountyWaterQualityTier::High:
		WaterSpectrumParams.OctaveCount = 6;
		WaterSpectrumParams.MicroRippleIntensity = 0.35f;
		break;
	case ECountyWaterQualityTier::Epic:
		WaterSpectrumParams.OctaveCount = 7;
		WaterSpectrumParams.MicroRippleIntensity = 0.50f;
		break;
	case ECountyWaterQualityTier::Cinematic:
		WaterSpectrumParams.OctaveCount = 8;
		WaterSpectrumParams.MicroRippleIntensity = 0.65f;
		break;
	default:
		break;
	}
	ActiveWaveOctaves = BuildWaveSpectrum(WaterSpectrumParams);
}

void UCountyAtmosphereAndWaterDirector::SetBeaufortScale(ECountyWaterBeaufortScale NewScale, float WindDirectionDeg)
{
	WaterSpectrumParams.BeaufortLevel = NewScale;
	WaterSpectrumParams.WindSpeedMS = BeaufortToWindSpeedMS(NewScale);
	WaterSpectrumParams.WindDirectionDeg = WindDirectionDeg;
	ActiveWaveOctaves = BuildWaveSpectrum(WaterSpectrumParams);

	const double Rad = static_cast<double>(WindDirectionDeg) * CountyAtmosphereConstants::DegToRad;
	WeatherSnapshot.WindDirectionXY = FVector2D(FMath::Cos(Rad), FMath::Sin(Rad));
	WeatherSnapshot.WindSpeedMS = WaterSpectrumParams.WindSpeedMS;
	WeatherSnapshot.WindGustStrength = FMath::Clamp(WaterSpectrumParams.WindSpeedMS / 24.0f, 0.05f, 1.0f);
}

void UCountyAtmosphereAndWaterDirector::SyncFromWeatherState(
	ECountyWeatherState Weather,
	float AmbientTempC,
	float LightningFlash01)
{
	const FCountyWeatherParams Params = UCountyGraphicsDirectorSubsystem::EvaluateWeatherParams(Weather);
	CelestialInput.CloudCoverage01 = Params.CloudCoverage;
	CelestialInput.AirTemperatureC = AmbientTempC;
	TargetRainIntensity = Params.RainIntensity;
	TargetLightningFlash = FMath::Clamp(LightningFlash01, 0.0f, 1.0f);
	FogDensityMultiplier = FMath::Clamp(Params.FogDensity / 0.004f, 0.5f, 10.0f);

	// Higher wind/storm states escalate sea state and sediment turbidity naturally.
	const float TargetWindMS = FMath::Lerp(1.6f, 21.5f, Params.WindIntensity);
	WaterSpectrumParams.WindSpeedMS = TargetWindMS;
	WaterSpectrumParams.BeaufortLevel = WindSpeedMSToBeaufort(TargetWindMS);
	WaterSpectrumParams.RainRippleIntensity = Params.RainIntensity;
	BeerLambertConfig.SedimentFactor01 = FMath::Clamp(0.06f + Params.RainIntensity * 0.42f, 0.0f, 1.0f);

	switch (Weather)
	{
	case ECountyWeatherState::Clear:
		TargetDustHaze = 0.08f;
		CelestialInput.Humidity01 = 0.35f;
		CelestialInput.Turbidity = 2.4f;
		break;
	case ECountyWeatherState::PartlyCloudy:
		TargetDustHaze = 0.10f;
		CelestialInput.Humidity01 = 0.45f;
		CelestialInput.Turbidity = 2.8f;
		break;
	case ECountyWeatherState::Overcast:
		TargetDustHaze = 0.06f;
		CelestialInput.Humidity01 = 0.70f;
		CelestialInput.Turbidity = 3.5f;
		break;
	case ECountyWeatherState::Rain:
		TargetDustHaze = 0.02f;
		CelestialInput.Humidity01 = 0.90f;
		CelestialInput.Turbidity = 3.8f;
		break;
	case ECountyWeatherState::HeavyFog:
		TargetDustHaze = 0.14f;
		CelestialInput.Humidity01 = 0.97f;
		CelestialInput.Turbidity = 5.4f;
		break;
	case ECountyWeatherState::Storm:
		TargetDustHaze = 0.01f;
		CelestialInput.Humidity01 = 0.96f;
		CelestialInput.Turbidity = 4.6f;
		break;
	default:
		break;
	}

	CelestialInput.DustOpticalDepth = TargetDustHaze;
	RebuildSpectrumAndRefreshSnapshot();
}

void UCountyAtmosphereAndWaterDirector::AdvanceSimulation(float DeltaSeconds, float RainIntensityOverride01)
{
	if (DeltaSeconds <= 0.0f || FMath::IsNaN(DeltaSeconds))
	{
		return;
	}

	const float ClampedDt = FMath::Min(DeltaSeconds, 5.0f);
	WaterSimTimeSeconds += ClampedDt;

	const float EffectiveRain = (RainIntensityOverride01 >= 0.0f)
		? FMath::Clamp(RainIntensityOverride01, 0.0f, 1.0f)
		: TargetRainIntensity;

	// Advance cloud shadow UV offset along current wind vector.
	const FVector2D WindDir = WeatherSnapshot.WindDirectionXY.GetSafeNormal();
	const float CloudSpeed = 0.002f + (WaterSpectrumParams.WindSpeedMS * 0.0008f);
	const FVector2D ScrollVel = WindDir * CloudSpeed;
	AccumulatedCloudUV += ScrollVel * ClampedDt;
	AccumulatedCloudUV.X = FMath::Fmod(AccumulatedCloudUV.X, 1024.0);
	AccumulatedCloudUV.Y = FMath::Fmod(AccumulatedCloudUV.Y, 1024.0);

	// Surface wetness builds rapidly during precipitation and evaporates slowly when dry/warm.
	const float WetnessTarget = (EffectiveRain > 0.02f) ? FMath::Clamp(0.25f + EffectiveRain * 0.75f, 0.0f, 1.0f) : 0.0f;
	const float WetRate = (WetnessTarget > WeatherSnapshot.Wetness)
		? (0.28f + 0.55f * EffectiveRain)
		: (0.045f + FMath::Clamp(CelestialInput.AirTemperatureC * 0.002f, 0.0f, 0.06f));
	WeatherSnapshot.Wetness = FMath::FInterpTo(WeatherSnapshot.Wetness, WetnessTarget, ClampedDt, WetRate);

	// Puddle depth lags behind surface wetness and persists slightly longer after rain stops.
	const float PuddleTarget = (EffectiveRain > 0.12f)
		? FMath::Clamp((WeatherSnapshot.Wetness - 0.18f) * 1.15f * EffectiveRain, 0.0f, 1.0f)
		: 0.0f;
	const float PuddleRate = (PuddleTarget > WeatherSnapshot.PuddleLevel) ? 0.18f : 0.028f;
	WeatherSnapshot.PuddleLevel = FMath::FInterpTo(WeatherSnapshot.PuddleLevel, PuddleTarget, ClampedDt, PuddleRate);

	// Snow cover accumulates below +1C during precipitation and melts progressively above +2C.
	const float TempC = CelestialInput.AirTemperatureC;
	if (TempC <= 1.0f && EffectiveRain > 0.05f)
	{
		const float ColdFactor = FMath::Clamp((1.5f - TempC) / 6.0f, 0.1f, 1.0f);
		WeatherSnapshot.SnowCover = FMath::Clamp(WeatherSnapshot.SnowCover + (0.035f * EffectiveRain * ColdFactor * ClampedDt), 0.0f, 1.0f);
	}
	else if (TempC > 2.0f && WeatherSnapshot.SnowCover > 0.0f)
	{
		const float MeltRate = 0.015f + FMath::Clamp((TempC - 2.0f) * 0.004f, 0.0f, 0.08f);
		WeatherSnapshot.SnowCover = FMath::Max(0.0f, WeatherSnapshot.SnowCover - MeltRate * ClampedDt);
	}

	// Frost forms near or below freezing when humidity is present.
	const float FrostTarget = (TempC <= 0.5f)
		? FMath::Clamp(((0.5f - TempC) / 5.0f) * FMath::Lerp(0.4f, 1.0f, CelestialInput.Humidity01), 0.0f, 1.0f)
		: 0.0f;
	WeatherSnapshot.FrostAmount = FMath::FInterpTo(WeatherSnapshot.FrostAmount, FrostTarget, ClampedDt, 0.06f);

	// Suspended dust haze clears rapidly under rainfall and settles gently otherwise.
	const float DustTarget = (EffectiveRain > 0.15f) ? 0.0f : TargetDustHaze;
	WeatherSnapshot.DustHaze = FMath::FInterpTo(WeatherSnapshot.DustHaze, DustTarget, ClampedDt, 0.25f);

	// Smooth rain streaks, ripple normal strength, and lightning decay.
	WeatherSnapshot.RainStreakIntensity = FMath::FInterpTo(WeatherSnapshot.RainStreakIntensity, EffectiveRain, ClampedDt, 4.0f);
	WaterSpectrumParams.RainRippleIntensity = WeatherSnapshot.RainStreakIntensity;
	WeatherSnapshot.RainRippleStrength = WeatherSnapshot.RainStreakIntensity;
	WeatherSnapshot.LightningFlash = FMath::FInterpTo(WeatherSnapshot.LightningFlash, TargetLightningFlash, ClampedDt, 14.0f);
	TargetLightningFlash = FMath::Max(0.0f, TargetLightningFlash - ClampedDt * 3.8f);

	// Wet asphalt/concrete lowers roughness and darkens albedo via internal water trapping.
	WeatherSnapshot.WetRoughnessOverride = FMath::Lerp(0.85f, 0.14f, WeatherSnapshot.Wetness);
	WeatherSnapshot.DryDarkeningFactor = FMath::Lerp(1.0f, 0.62f, WeatherSnapshot.Wetness);

	// Refresh celestial state snapshot fields synced to MPC.
	CurrentCelestialState = EvaluateCelestialState(CelestialInput);
	CurrentCelestialState.CloudShadowUVOffset = AccumulatedCloudUV;
	CurrentCelestialState.CloudShadowScrollVelocity = ScrollVel;

	WeatherSnapshot.CloudCoverage = CelestialInput.CloudCoverage01;
	WeatherSnapshot.CloudShadowUVOffsetX = static_cast<float>(AccumulatedCloudUV.X);
	WeatherSnapshot.CloudShadowUVOffsetY = static_cast<float>(AccumulatedCloudUV.Y);
	WeatherSnapshot.FogDensityScale = FogDensityMultiplier * (1.0f + WeatherSnapshot.DustHaze * 0.45f);
	WeatherSnapshot.HeatShimmer = CurrentCelestialState.HeatShimmerScalar;
	WeatherSnapshot.TemperatureCelsius = TempC;
	WeatherSnapshot.SunColorTempKelvin = CurrentCelestialState.ColorTempKelvin;
	WeatherSnapshot.SunElevationDeg = CurrentCelestialState.SolarElevationDeg;
	WeatherSnapshot.AerialPerspectiveScale = CurrentCelestialState.AerialPerspectiveDistanceScale;
	WeatherSnapshot.StarfieldVisibility = CurrentCelestialState.StarfieldVisibility01;
	WeatherSnapshot.WaterBaseLevelZ = WaterSpectrumParams.BaseWaterLevelZ;
}

bool UCountyAtmosphereAndWaterDirector::PushSnapshotToMPC(UMaterialParameterCollection* WeatherMPC) const
{
	UWorld* World = GetWorld();
	if (!World || !WeatherMPC)
	{
		return false;
	}

	UMaterialParameterCollectionInstance* Instance = World->GetParameterCollectionInstance(WeatherMPC);
	if (!Instance)
	{
		return false;
	}

	Instance->SetScalarParameterValue(TEXT("Wetness"), WeatherSnapshot.Wetness);
	Instance->SetScalarParameterValue(TEXT("PuddleLevel"), WeatherSnapshot.PuddleLevel);
	Instance->SetScalarParameterValue(TEXT("SnowCover"), WeatherSnapshot.SnowCover);
	Instance->SetScalarParameterValue(TEXT("FrostAmount"), WeatherSnapshot.FrostAmount);
	Instance->SetScalarParameterValue(TEXT("DustHaze"), WeatherSnapshot.DustHaze);
	Instance->SetScalarParameterValue(TEXT("RainStreakIntensity"), WeatherSnapshot.RainStreakIntensity);
	Instance->SetScalarParameterValue(TEXT("RainRippleStrength"), WeatherSnapshot.RainRippleStrength);
	Instance->SetScalarParameterValue(TEXT("WindSpeedMS"), WeatherSnapshot.WindSpeedMS);
	Instance->SetScalarParameterValue(TEXT("WindGustStrength"), WeatherSnapshot.WindGustStrength);
	Instance->SetScalarParameterValue(TEXT("CloudCoverage"), WeatherSnapshot.CloudCoverage);
	Instance->SetScalarParameterValue(TEXT("LightningFlash"), WeatherSnapshot.LightningFlash);
	Instance->SetScalarParameterValue(TEXT("FogDensityScale"), WeatherSnapshot.FogDensityScale);
	Instance->SetScalarParameterValue(TEXT("HeatShimmer"), WeatherSnapshot.HeatShimmer);
	Instance->SetScalarParameterValue(TEXT("TemperatureCelsius"), WeatherSnapshot.TemperatureCelsius);
	Instance->SetScalarParameterValue(TEXT("SunColorTempKelvin"), WeatherSnapshot.SunColorTempKelvin);
	Instance->SetScalarParameterValue(TEXT("SunElevationDeg"), WeatherSnapshot.SunElevationDeg);
	Instance->SetScalarParameterValue(TEXT("AerialPerspectiveScale"), WeatherSnapshot.AerialPerspectiveScale);
	Instance->SetScalarParameterValue(TEXT("StarfieldVisibility"), WeatherSnapshot.StarfieldVisibility);
	Instance->SetScalarParameterValue(TEXT("WetRoughnessOverride"), WeatherSnapshot.WetRoughnessOverride);
	Instance->SetScalarParameterValue(TEXT("DryDarkeningFactor"), WeatherSnapshot.DryDarkeningFactor);
	Instance->SetScalarParameterValue(TEXT("WaterBaseLevelZ"), WeatherSnapshot.WaterBaseLevelZ);

	Instance->SetVectorParameterValue(
		TEXT("WindVector"),
		FLinearColor(
			static_cast<float>(WeatherSnapshot.WindDirectionXY.X),
			static_cast<float>(WeatherSnapshot.WindDirectionXY.Y),
			WeatherSnapshot.WindSpeedMS,
			WeatherSnapshot.WindGustStrength));

	Instance->SetVectorParameterValue(
		TEXT("CloudShadowOffset"),
		FLinearColor(
			WeatherSnapshot.CloudShadowUVOffsetX,
			WeatherSnapshot.CloudShadowUVOffsetY,
			static_cast<float>(CurrentCelestialState.CloudShadowScrollVelocity.X),
			static_cast<float>(CurrentCelestialState.CloudShadowScrollVelocity.Y)));

	Instance->SetVectorParameterValue(TEXT("SunColor"), CurrentCelestialState.SunLinearColor);
	Instance->SetVectorParameterValue(TEXT("OzoneTint"), CurrentCelestialState.OzoneAbsorptionTint);
	return true;
}

FCountyWaterSample UCountyAtmosphereAndWaterDirector::SampleWaterAtLocation(
	const FVector2D& WorldXY,
	float WaterDepthCm,
	const FVector& CameraWorldPos) const
{
	return EvaluateWaterSample(
		WorldXY,
		WaterSimTimeSeconds,
		WaterDepthCm,
		WaterSpectrumParams,
		ActiveWaveOctaves,
		BeerLambertConfig,
		CameraWorldPos);
}

FCountyWaterBuoyancyResult UCountyAtmosphereAndWaterDirector::EvaluateBuoyancyForBody(
	const FCountyWaterBuoyancyInput& Input) const
{
	return SolveBuoyancy4Point(Input, WaterSimTimeSeconds, WaterSpectrumParams, ActiveWaveOctaves);
}

FString UCountyAtmosphereAndWaterDirector::BuildAtmosphereDebugSummary() const
{
	return FString::Printf(
		TEXT("Sky[%s Elev=%.1f Az=%.1f %.0fK EV100=%.2f Stars=%.2f Moon=%.0f%%] Water[%s Hs=%.1fcm Ldom=%.0fcm Octaves=%d t=%.1fs] MPC[Wet=%.2f Pud=%.2f Snow=%.2f Frost=%.2f Wind=%.1fm/s]"),
		*GetTwilightPhaseDisplayName(CurrentCelestialState.TwilightPhase),
		CurrentCelestialState.SolarElevationDeg,
		CurrentCelestialState.SolarAzimuthDeg,
		CurrentCelestialState.ColorTempKelvin,
		CurrentCelestialState.TargetAutoExposureEV100,
		CurrentCelestialState.StarfieldVisibility01,
		CurrentCelestialState.MoonIlluminationFraction01 * 100.0f,
		*GetBeaufortLabel(WaterSpectrumParams.BeaufortLevel),
		WaterSpectrumParams.SignificantWaveHeightCm,
		WaterSpectrumParams.DominantWavelengthCm,
		ActiveWaveOctaves.Num(),
		WaterSimTimeSeconds,
		WeatherSnapshot.Wetness,
		WeatherSnapshot.PuddleLevel,
		WeatherSnapshot.SnowCover,
		WeatherSnapshot.FrostAmount,
		WeatherSnapshot.WindSpeedMS);
}

// --- Pure Static Celestial & Atmospheric Solvers ---

float UCountyAtmosphereAndWaterDirector::ComputeEquationOfTimeMinutes(int32 DayOfYear)
{
	const int32 D = FMath::Clamp(DayOfYear, 1, 365);
	const double B = CountyAtmosphereConstants::TwoPi * static_cast<double>(D - 81) / 365.0;
	return static_cast<float>(9.87 * FMath::Sin(2.0 * B) - 7.53 * FMath::Cos(B) - 1.5 * FMath::Sin(B));
}

void UCountyAtmosphereAndWaterDirector::ComputeSolarPosition(
	int32 DayOfYear,
	float LatitudeDeg,
	float LocalHour0To24,
	float& OutElevationDeg,
	float& OutAzimuthDeg,
	float& OutDeclinationDeg,
	float& OutHourAngleDeg)
{
	const int32 ClampedDay = FMath::Clamp(DayOfYear, 1, 365);
	const float ClampedLat = FMath::Clamp(LatitudeDeg, -89.9f, 89.9f);
	float NormHour = FMath::Fmod(LocalHour0To24, 24.0f);
	if (NormHour < 0.0f)
	{
		NormHour += 24.0f;
	}

	// Cooper (1969) solar declination formula (max +-23.45 deg at solstices).
	const double DeclRad = 23.45 * CountyAtmosphereConstants::DegToRad *
		FMath::Sin(CountyAtmosphereConstants::TwoPi * (284.0 + static_cast<double>(ClampedDay)) / 365.0);
	const double LatRad = static_cast<double>(ClampedLat) * CountyAtmosphereConstants::DegToRad;

	// Hour angle: 0 at local solar noon (12:00), negative morning, positive afternoon.
	const double HourAngleDeg = (static_cast<double>(NormHour) - 12.0) * 15.0;
	const double HourAngleRad = HourAngleDeg * CountyAtmosphereConstants::DegToRad;

	const double SinElev = FMath::Clamp(
		FMath::Sin(LatRad) * FMath::Sin(DeclRad) +
		FMath::Cos(LatRad) * FMath::Cos(DeclRad) * FMath::Cos(HourAngleRad),
		-1.0,
		1.0);
	const double ElevRad = FMath::Asin(SinElev);

	// Azimuth measured clockwise from North (0=N, 90=E, 180=S, 270=W).
	const double CosElevSafe = FMath::Max(1e-5, FMath::Cos(ElevRad));
	const double CosAz = FMath::Clamp(
		(FMath::Sin(DeclRad) - FMath::Sin(LatRad) * SinElev) / (FMath::Cos(LatRad) * CosElevSafe),
		-1.0,
		1.0);
	double AzDeg = FMath::Acos(CosAz) * CountyAtmosphereConstants::RadToDeg;
	if (HourAngleDeg > 0.0)
	{
		AzDeg = 360.0 - AzDeg;
	}

	OutElevationDeg = static_cast<float>(ElevRad * CountyAtmosphereConstants::RadToDeg);
	OutAzimuthDeg = static_cast<float>(AzDeg);
	OutDeclinationDeg = static_cast<float>(DeclRad * CountyAtmosphereConstants::RadToDeg);
	OutHourAngleDeg = static_cast<float>(HourAngleDeg);
}

void UCountyAtmosphereAndWaterDirector::ComputeSunriseSunsetHours(
	int32 DayOfYear,
	float LatitudeDeg,
	float& OutSunriseHour,
	float& OutSunsetHour,
	float& OutDayLengthHours)
{
	const int32 ClampedDay = FMath::Clamp(DayOfYear, 1, 365);
	const float ClampedLat = FMath::Clamp(LatitudeDeg, -89.9f, 89.9f);
	const double DeclRad = 23.45 * CountyAtmosphereConstants::DegToRad *
		FMath::Sin(CountyAtmosphereConstants::TwoPi * (284.0 + static_cast<double>(ClampedDay)) / 365.0);
	const double LatRad = static_cast<double>(ClampedLat) * CountyAtmosphereConstants::DegToRad;

	// Standard atmospheric refraction offset (-0.833 deg) for geometric sunrise/sunset.
	const double ZenithRad = 90.833 * CountyAtmosphereConstants::DegToRad;
	const double CosH0 = (FMath::Cos(ZenithRad) - FMath::Sin(LatRad) * FMath::Sin(DeclRad)) /
		FMath::Max(1e-5, FMath::Cos(LatRad) * FMath::Cos(DeclRad));

	if (CosH0 >= 1.0)
	{
		// Polar night: sun never rises.
		OutSunriseHour = 12.0f;
		OutSunsetHour = 12.0f;
		OutDayLengthHours = 0.0f;
		return;
	}
	if (CosH0 <= -1.0)
	{
		// Midnight sun: sun never sets.
		OutSunriseHour = 0.0f;
		OutSunsetHour = 24.0f;
		OutDayLengthHours = 24.0f;
		return;
	}

	const double H0Hours = (FMath::Acos(CosH0) * CountyAtmosphereConstants::RadToDeg) / 15.0;
	OutSunriseHour = static_cast<float>(12.0 - H0Hours);
	OutSunsetHour = static_cast<float>(12.0 + H0Hours);
	OutDayLengthHours = static_cast<float>(2.0 * H0Hours);
}

void UCountyAtmosphereAndWaterDirector::ComputeMoonPhaseAndPosition(
	float LunarAgeDays,
	int32 DayOfYear,
	float LatitudeDeg,
	float LocalHour0To24,
	float& OutPhase01,
	float& OutIllumination01,
	float& OutElevationDeg,
	float& OutAzimuthDeg)
{
	float WrappedAge = FMath::Fmod(LunarAgeDays, CountyAtmosphereConstants::SynodicMonthDays);
	if (WrappedAge < 0.0f)
	{
		WrappedAge += CountyAtmosphereConstants::SynodicMonthDays;
	}
	OutPhase01 = WrappedAge / CountyAtmosphereConstants::SynodicMonthDays;
	OutIllumination01 = static_cast<float>(0.5 * (1.0 - FMath::Cos(CountyAtmosphereConstants::TwoPi * static_cast<double>(OutPhase01))));

	// Approximate lunar right-ascension lag behind the sun (~24h * phase01).
	const float MoonSolarHourOffset = OutPhase01 * 24.0f;
	float MoonLocalHour = FMath::Fmod(LocalHour0To24 - MoonSolarHourOffset, 24.0f);
	if (MoonLocalHour < 0.0f)
	{
		MoonLocalHour += 24.0f;
	}

	float DummyDecl = 0.0f;
	float DummyHA = 0.0f;
	ComputeSolarPosition(DayOfYear, LatitudeDeg, MoonLocalHour, OutElevationDeg, OutAzimuthDeg, DummyDecl, DummyHA);

	// Account for lunar orbital inclination (~5.14 deg).
	const float InclinationMod = 5.14f * FMath::Sin(static_cast<float>(CountyAtmosphereConstants::TwoPi) * OutPhase01);
	OutElevationDeg = FMath::Clamp(OutElevationDeg + InclinationMod, -89.9f, 89.9f);
}

ECountyCelestialTwilightPhase UCountyAtmosphereAndWaterDirector::ClassifyTwilightPhase(float SolarElevationDeg)
{
	if (SolarElevationDeg > 6.0f)
	{
		return ECountyCelestialTwilightPhase::Day;
	}
	if (SolarElevationDeg > 0.0f)
	{
		return ECountyCelestialTwilightPhase::GoldenHour;
	}
	if (SolarElevationDeg > -6.0f)
	{
		return ECountyCelestialTwilightPhase::CivilTwilight;
	}
	if (SolarElevationDeg > -12.0f)
	{
		return ECountyCelestialTwilightPhase::NauticalTwilight;
	}
	if (SolarElevationDeg > -18.0f)
	{
		return ECountyCelestialTwilightPhase::AstronomicalTwilight;
	}
	return ECountyCelestialTwilightPhase::Night;
}

FString UCountyAtmosphereAndWaterDirector::GetTwilightPhaseDisplayName(ECountyCelestialTwilightPhase Phase)
{
	switch (Phase)
	{
	case ECountyCelestialTwilightPhase::Day: return TEXT("Day");
	case ECountyCelestialTwilightPhase::GoldenHour: return TEXT("Golden Hour");
	case ECountyCelestialTwilightPhase::CivilTwilight: return TEXT("Civil Twilight");
	case ECountyCelestialTwilightPhase::NauticalTwilight: return TEXT("Nautical Twilight");
	case ECountyCelestialTwilightPhase::AstronomicalTwilight: return TEXT("Astronomical Twilight");
	case ECountyCelestialTwilightPhase::Night: return TEXT("Night");
	default: return TEXT("Unknown");
	}
}

void UCountyAtmosphereAndWaterDirector::ComputeOpticalDepthKasten(
	float ZenithAngleDeg,
	float AltitudeMeters,
	float& OutRayleighOpticalDepth,
	float& OutMieOpticalDepth,
	float& OutOzoneOpticalDepth)
{
	const float ClampedZenith = FMath::Clamp(ZenithAngleDeg, 0.0f, 89.8f);
	const double CosZ = FMath::Cos(static_cast<double>(ClampedZenith) * CountyAtmosphereConstants::DegToRad);
	// Kasten & Young (1989) air mass approximation with safe horizon cap.
	const double Denominator = FMath::Max(0.025, CosZ + 0.50572 * FMath::Pow(96.07995 - static_cast<double>(ClampedZenith), -1.6364));
	const double AirMass = FMath::Min(38.0, 1.0 / Denominator);

	const double AltKm = FMath::Max(0.0, static_cast<double>(AltitudeMeters) * 0.001);
	const double RayleighDensity = FMath::Exp(-AltKm / 8.0);
	const double MieDensity = FMath::Exp(-AltKm / 1.2);

	OutRayleighOpticalDepth = static_cast<float>(AirMass * 0.095 * RayleighDensity);
	OutMieOpticalDepth = static_cast<float>(AirMass * 0.055 * MieDensity);
	OutOzoneOpticalDepth = static_cast<float>(AirMass * 0.018 * FMath::Clamp(1.0 - AltKm / 45.0, 0.25, 1.0));
}

float UCountyAtmosphereAndWaterDirector::ComputeSolarIrradianceWm2(
	float SolarElevationDeg,
	float Turbidity,
	float AltitudeMeters,
	float CloudCoverage01)
{
	if (SolarElevationDeg <= -0.8f)
	{
		return 0.0f;
	}

	const float ZenithDeg = FMath::Clamp(90.0f - SolarElevationDeg, 0.0f, 89.8f);
	float RayTau = 0.0f;
	float MieTau = 0.0f;
	float OzoneTau = 0.0f;
	ComputeOpticalDepthKasten(ZenithDeg, AltitudeMeters, RayTau, MieTau, OzoneTau);

	const float TurbidityScale = FMath::Lerp(0.7f, 2.6f, FMath::Clamp((Turbidity - 1.5f) / 8.5f, 0.0f, 1.0f));
	const float Transmittance = FMath::Exp(-(RayTau + MieTau * TurbidityScale + OzoneTau));
	const float SinElev = FMath::Max(0.0f, FMath::Sin(static_cast<float>(CountyAtmosphereConstants::DegToRad) * SolarElevationDeg));
	const float CloudAttenuation = FMath::Lerp(1.0f, 0.14f, FMath::Pow(FMath::Clamp(CloudCoverage01, 0.0f, 1.0f), 1.4f));

	return CountyAtmosphereConstants::SolarConstantWm2 * Transmittance * SinElev * CloudAttenuation;
}

float UCountyAtmosphereAndWaterDirector::ComputeAutoExposureEV100Curve(
	float SolarElevationDeg,
	float MoonIllumination01,
	float CloudCoverage01,
	bool bIndoors)
{
	// Smooth target EV100 following sunny-16 outdoors down to starlight (-2.5 EV100).
	float BaseEV = 14.5f;
	if (SolarElevationDeg >= 20.0f)
	{
		BaseEV = 14.6f;
	}
	else if (SolarElevationDeg >= 0.0f)
	{
		const float Alpha = SolarElevationDeg / 20.0f;
		BaseEV = FMath::Lerp(10.2f, 14.6f, FMath::Pow(Alpha, 0.65f));
	}
	else if (SolarElevationDeg >= -6.0f)
	{
		const float Alpha = (SolarElevationDeg + 6.0f) / 6.0f;
		BaseEV = FMath::Lerp(4.2f, 10.2f, Alpha);
	}
	else if (SolarElevationDeg >= -18.0f)
	{
		const float Alpha = (SolarElevationDeg + 18.0f) / 12.0f;
		const float NightFloor = FMath::Lerp(-2.5f, 0.4f, FMath::Clamp(MoonIllumination01, 0.0f, 1.0f));
		BaseEV = FMath::Lerp(NightFloor, 4.2f, Alpha);
	}
	else
	{
		BaseEV = FMath::Lerp(-2.5f, 0.4f, FMath::Clamp(MoonIllumination01, 0.0f, 1.0f));
	}

	// Heavy overcast pulls daytime exposure down by ~2.3 stops; night is barely darkened by clouds.
	const float DayWeight = FMath::Clamp((SolarElevationDeg + 6.0f) / 18.0f, 0.0f, 1.0f);
	const float CloudShiftEV = FMath::Lerp(0.0f, -2.3f, FMath::Clamp(CloudCoverage01, 0.0f, 1.0f)) * DayWeight;
	float FinalEV = BaseEV + CloudShiftEV;

	if (bIndoors)
	{
		// Practical interiors remain comfortable around EV 6..8.
		FinalEV = FMath::Clamp(FMath::Min(FinalEV, 7.6f), 4.5f, 8.2f);
	}

	return FMath::Clamp(FinalEV, -3.0f, 16.0f);
}

FLinearColor UCountyAtmosphereAndWaterDirector::ComputeAtmosphericKelvinColor(
	float SolarElevationDeg,
	float Turbidity,
	float& OutKelvin)
{
	// Hazy air shifts sunrise/sunset warmer (lower Kelvin).
	const float HazeWarmShift = FMath::Clamp((Turbidity - 2.0f) * 140.0f, 0.0f, 950.0f);

	if (SolarElevationDeg >= 25.0f)
	{
		OutKelvin = FMath::Clamp(6100.0f - HazeWarmShift * 0.25f, 5200.0f, 6500.0f);
	}
	else if (SolarElevationDeg >= 6.0f)
	{
		const float Alpha = (SolarElevationDeg - 6.0f) / 19.0f;
		OutKelvin = FMath::Lerp(3900.0f, 6100.0f, Alpha) - HazeWarmShift * (1.0f - Alpha * 0.7f);
	}
	else if (SolarElevationDeg >= 0.0f)
	{
		const float Alpha = SolarElevationDeg / 6.0f;
		OutKelvin = FMath::Lerp(2450.0f, 3900.0f, Alpha) - HazeWarmShift * 0.35f;
	}
	else if (SolarElevationDeg >= -8.0f)
	{
		const float Alpha = (SolarElevationDeg + 8.0f) / 8.0f;
		OutKelvin = FMath::Lerp(7800.0f, 2450.0f, Alpha);
	}
	else
	{
		OutKelvin = 8900.0f;
	}

	OutKelvin = FMath::Clamp(OutKelvin, 1800.0f, 12000.0f);
	return UCountyGraphicsDirectorSubsystem::KelvinToLinearColor(OutKelvin);
}

FCountyCelestialState UCountyAtmosphereAndWaterDirector::EvaluateCelestialState(const FCountyCelestialInput& Input)
{
	FCountyCelestialState State;

	float DeclDeg = 0.0f;
	float HourAngleDeg = 0.0f;
	ComputeSolarPosition(
		Input.DayOfYear,
		Input.LatitudeDeg,
		Input.LocalHour0To24,
		State.SolarElevationDeg,
		State.SolarAzimuthDeg,
		DeclDeg,
		HourAngleDeg);

	State.SolarZenithDeg = FMath::Clamp(90.0f - State.SolarElevationDeg, 0.0f, 180.0f);
	State.SolarDirection = SphericalAltAzToUnitVector(State.SolarElevationDeg, State.SolarAzimuthDeg);

	ComputeSunriseSunsetHours(
		Input.DayOfYear,
		Input.LatitudeDeg,
		State.SunriseHour,
		State.SunsetHour,
		State.DayLengthHours);

	const float EoTMinutes = ComputeEquationOfTimeMinutes(Input.DayOfYear);
	const float StandardMeridianDeg = Input.TimeZoneOffsetHours * 15.0f;
	const float LonCorrectionMinutes = (StandardMeridianDeg - Input.LongitudeDeg) * 4.0f;
	State.SolarNoonHour = FMath::Fmod(12.0f + (LonCorrectionMinutes - EoTMinutes) / 60.0f + 24.0f, 24.0f);

	// Moon phase & position.
	ComputeMoonPhaseAndPosition(
		Input.LunarAgeDays,
		Input.DayOfYear,
		Input.LatitudeDeg,
		Input.LocalHour0To24,
		State.MoonPhase01,
		State.MoonIlluminationFraction01,
		State.MoonElevationDeg,
		State.MoonAzimuthDeg);
	State.MoonDirection = SphericalAltAzToUnitVector(State.MoonElevationDeg, State.MoonAzimuthDeg);

	if (State.MoonElevationDeg > 0.0f)
	{
		const float MoonSinElev = FMath::Sin(static_cast<float>(CountyAtmosphereConstants::DegToRad) * State.MoonElevationDeg);
		const float CloudAtt = FMath::Lerp(1.0f, 0.12f, FMath::Clamp(Input.CloudCoverage01, 0.0f, 1.0f));
		// Opposition surge: full moon reflects disproportionately brighter than half moon.
		const float PhaseFactor = FMath::Pow(State.MoonIlluminationFraction01, 1.35f);
		State.MoonIrradianceMWm2 = CountyAtmosphereConstants::FullMoonZenithMWm2 * PhaseFactor * MoonSinElev * CloudAtt;
	}
	else
	{
		State.MoonIrradianceMWm2 = 0.0f;
	}
	State.MoonColor = FLinearColor(0.58f, 0.70f, 0.98f, 1.0f);

	// Twilight classification.
	State.TwilightPhase = ClassifyTwilightPhase(State.SolarElevationDeg);
	State.bIsDaytime = State.SolarElevationDeg > 0.0f;
	State.bIsGoldenHour = State.SolarElevationDeg > -0.5f && State.SolarElevationDeg <= 8.5f;
	State.bIsBlueHour = State.SolarElevationDeg <= -1.0f && State.SolarElevationDeg >= -7.5f;
	State.DaylightFactor01 = FMath::Clamp((State.SolarElevationDeg + 18.0f) / 33.0f, 0.0f, 1.0f);

	// Scattering optical depth & coefficients.
	State.AtmosphericTurbidity = Input.Turbidity;
	ComputeOpticalDepthKasten(
		State.SolarZenithDeg,
		Input.AltitudeMeters,
		State.RayleighOpticalDepth,
		State.MieOpticalDepth,
		State.OzoneOpticalDepth);

	const float AltDensity = FMath::Exp(-Input.AltitudeMeters / 8000.0f);
	State.RayleighScatteringCoeff = FLinearColor(0.0058f * AltDensity, 0.0135f * AltDensity, 0.0331f * AltDensity, 1.0f);
	State.MieScatteringCoeff = 0.0039f * FMath::Lerp(0.6f, 3.2f, FMath::Clamp((Input.Turbidity - 1.5f) / 8.5f, 0.0f, 1.0f)) *
		FMath::Lerp(0.7f, 1.5f, Input.Humidity01) * (1.0f + Input.DustOpticalDepth * 2.0f);
	State.MieAnisotropyG = FMath::Clamp(0.76f + Input.Humidity01 * 0.11f + Input.DustOpticalDepth * 0.05f, 0.65f, 0.92f);

	const float TwilightOzoneStrength = FMath::Clamp(1.0f - FMath::Abs(State.SolarElevationDeg + 3.5f) / 9.5f, 0.0f, 1.0f) * Input.OzoneScale;
	State.OzoneAbsorptionTint = FLinearColor(
		FMath::Lerp(0.88f, 0.42f, FMath::Clamp(TwilightOzoneStrength, 0.0f, 1.0f)),
		FMath::Lerp(0.92f, 0.64f, FMath::Clamp(TwilightOzoneStrength, 0.0f, 1.0f)),
		1.0f,
		1.0f);

	State.AerialPerspectiveDistanceScale = FMath::Clamp(
		FMath::Lerp(0.75f, 1.65f, FMath::Clamp((Input.Turbidity - 1.5f) / 8.5f, 0.0f, 1.0f)) + Input.Humidity01 * 0.35f + Input.DustOpticalDepth * 0.5f,
		0.5f,
		3.0f);

	// Direct solar irradiance & Kelvin color.
	State.SolarIrradianceWm2 = ComputeSolarIrradianceWm2(
		State.SolarElevationDeg,
		Input.Turbidity,
		Input.AltitudeMeters,
		Input.CloudCoverage01);
	State.SunLinearColor = ComputeAtmosphericKelvinColor(State.SolarElevationDeg, Input.Turbidity, State.ColorTempKelvin);

	// Synthesize zenith/horizon sky colors for shader fallback and preview widgets.
	const float DayMix = FMath::Clamp((State.SolarElevationDeg + 6.0f) / 28.0f, 0.0f, 1.0f);
	const float SunsetBand = FMath::Clamp(1.0f - FMath::Abs(State.SolarElevationDeg - 1.5f) / 10.0f, 0.0f, 1.0f);
	const FLinearColor NightZenith(0.008f, 0.015f, 0.042f, 1.0f);
	const FLinearColor DayZenith(0.085f, 0.245f, 0.64f, 1.0f);
	const FLinearColor NightHorizon(0.020f, 0.032f, 0.075f, 1.0f);
	const FLinearColor DayHorizon(0.56f, 0.72f, 0.92f, 1.0f);
	const FLinearColor SunsetHorizon(0.95f, 0.42f, 0.16f, 1.0f);

	State.SkyZenithColor = FMath::Lerp(NightZenith, DayZenith, DayMix) *
		FMath::Lerp(FLinearColor::White, State.OzoneAbsorptionTint, TwilightOzoneStrength * 0.65f);
	State.SkyHorizonColor = FMath::Lerp(
		FMath::Lerp(NightHorizon, DayHorizon, DayMix),
		SunsetHorizon,
		SunsetBand * (1.0f - Input.CloudCoverage01 * 0.55f));

	State.HorizonHazeFactor = FMath::Clamp(
		0.14f + Input.Humidity01 * 0.34f + Input.DustOpticalDepth * 0.42f + (Input.Turbidity - 2.0f) * 0.055f,
		0.05f,
		1.0f);

	// Starfield & Milky Way visibility (suppressed by sun, full moon washout, humidity haze, clouds).
	const float DarkSkyFactor = FMath::Clamp((-State.SolarElevationDeg - 4.0f) / 14.0f, 0.0f, 1.0f);
	const float CloudClearFactor = FMath::Clamp(1.0f - FMath::Pow(Input.CloudCoverage01, 0.9f), 0.0f, 1.0f);
	const float MoonWashout = (State.MoonElevationDeg > 0.0f)
		? FMath::Clamp(State.MoonIlluminationFraction01 * FMath::Sin(static_cast<float>(CountyAtmosphereConstants::DegToRad) * State.MoonElevationDeg) * 0.55f, 0.0f, 0.55f)
		: 0.0f;
	State.StarfieldVisibility01 = FMath::Clamp(DarkSkyFactor * CloudClearFactor * (1.0f - MoonWashout * 0.65f), 0.0f, 1.0f);
	State.MilkyWayFade01 = FMath::Clamp(
		DarkSkyFactor * CloudClearFactor * (1.0f - MoonWashout * 1.45f) * (1.0f - Input.DustOpticalDepth * 0.55f) * (1.0f - FMath::Clamp((Input.Turbidity - 2.5f) * 0.14f, 0.0f, 0.65f)),
		0.0f,
		1.0f);

	// Crepuscular god rays peak around 2..18 deg sun elevation with humidity & partial clouds.
	if (State.SolarElevationDeg > -1.0f && State.SolarElevationDeg < 38.0f)
	{
		const float ElevBell = FMath::Clamp(1.0f - FMath::Abs(State.SolarElevationDeg - 11.0f) / 19.0f, 0.0f, 1.0f);
		const float CloudBreak = FMath::Clamp(1.0f - FMath::Abs(Input.CloudCoverage01 - 0.45f) / 0.55f, 0.2f, 1.0f);
		State.CrepuscularGodRayIntensity = FMath::Clamp(ElevBell * CloudBreak * FMath::Lerp(0.35f, 1.0f, Input.Humidity01), 0.0f, 1.0f);
	}
	else
	{
		State.CrepuscularGodRayIntensity = 0.0f;
	}

	// Heat shimmer requires warm ground, strong daytime sun, and low clouds.
	const float HeatFactor = FMath::Clamp((Input.AirTemperatureC - 26.0f) / 18.0f, 0.0f, 1.0f);
	const float SunWarmFactor = FMath::Clamp(State.SolarElevationDeg / 45.0f, 0.0f, 1.0f);
	State.HeatShimmerScalar = FMath::Clamp(HeatFactor * SunWarmFactor * (1.0f - Input.CloudCoverage01 * 0.7f), 0.0f, 1.0f);

	State.TargetAutoExposureEV100 = ComputeAutoExposureEV100Curve(
		State.SolarElevationDeg,
		State.MoonIlluminationFraction01,
		Input.CloudCoverage01,
		Input.bIndoors);

	State.RecommendedFogStartDistanceCm = FMath::Lerp(4800.0f, 950.0f, FMath::Clamp(State.HorizonHazeFactor, 0.0f, 1.0f));
	return State;
}

TArray<FCountyCelestialState> UCountyAtmosphereAndWaterDirector::EvaluateCelestialArcDay(
	int32 DayOfYear,
	float LatitudeDeg,
	int32 SampleCount,
	float CloudCoverage01)
{
	TArray<FCountyCelestialState> Samples;
	const int32 ClampedCount = FMath::Clamp(SampleCount, 2, 288);
	Samples.Reserve(ClampedCount);

	FCountyCelestialInput Input;
	Input.DayOfYear = DayOfYear;
	Input.LatitudeDeg = LatitudeDeg;
	Input.CloudCoverage01 = CloudCoverage01;

	for (int32 i = 0; i < ClampedCount; ++i)
	{
		Input.LocalHour0To24 = (24.0f * static_cast<float>(i)) / static_cast<float>(ClampedCount);
		Samples.Add(EvaluateCelestialState(Input));
	}
	return Samples;
}

// --- Pure Static Gerstner Lakefront Water System ---

float UCountyAtmosphereAndWaterDirector::BeaufortToWindSpeedMS(ECountyWaterBeaufortScale Scale)
{
	switch (Scale)
	{
	case ECountyWaterBeaufortScale::Calm0: return 0.2f;
	case ECountyWaterBeaufortScale::LightAir1: return 1.0f;
	case ECountyWaterBeaufortScale::LightBreeze2: return 2.5f;
	case ECountyWaterBeaufortScale::GentleBreeze3: return 4.5f;
	case ECountyWaterBeaufortScale::ModerateBreeze4: return 6.8f;
	case ECountyWaterBeaufortScale::FreshBreeze5: return 9.4f;
	case ECountyWaterBeaufortScale::StrongBreeze6: return 12.3f;
	case ECountyWaterBeaufortScale::NearGale7: return 15.5f;
	case ECountyWaterBeaufortScale::Gale8: return 19.0f;
	case ECountyWaterBeaufortScale::StrongGale9: return 22.8f;
	case ECountyWaterBeaufortScale::Storm10: return 26.8f;
	default: return 4.5f;
	}
}

ECountyWaterBeaufortScale UCountyAtmosphereAndWaterDirector::WindSpeedMSToBeaufort(float WindSpeedMS)
{
	if (WindSpeedMS < 0.5f) return ECountyWaterBeaufortScale::Calm0;
	if (WindSpeedMS < 1.6f) return ECountyWaterBeaufortScale::LightAir1;
	if (WindSpeedMS < 3.4f) return ECountyWaterBeaufortScale::LightBreeze2;
	if (WindSpeedMS < 5.5f) return ECountyWaterBeaufortScale::GentleBreeze3;
	if (WindSpeedMS < 8.0f) return ECountyWaterBeaufortScale::ModerateBreeze4;
	if (WindSpeedMS < 10.8f) return ECountyWaterBeaufortScale::FreshBreeze5;
	if (WindSpeedMS < 13.9f) return ECountyWaterBeaufortScale::StrongBreeze6;
	if (WindSpeedMS < 17.2f) return ECountyWaterBeaufortScale::NearGale7;
	if (WindSpeedMS < 20.8f) return ECountyWaterBeaufortScale::Gale8;
	if (WindSpeedMS < 24.5f) return ECountyWaterBeaufortScale::StrongGale9;
	return ECountyWaterBeaufortScale::Storm10;
}

FString UCountyAtmosphereAndWaterDirector::GetBeaufortLabel(ECountyWaterBeaufortScale Scale)
{
	switch (Scale)
	{
	case ECountyWaterBeaufortScale::Calm0: return TEXT("B0 Calm");
	case ECountyWaterBeaufortScale::LightAir1: return TEXT("B1 Light Air");
	case ECountyWaterBeaufortScale::LightBreeze2: return TEXT("B2 Light Breeze");
	case ECountyWaterBeaufortScale::GentleBreeze3: return TEXT("B3 Gentle Breeze");
	case ECountyWaterBeaufortScale::ModerateBreeze4: return TEXT("B4 Moderate Breeze");
	case ECountyWaterBeaufortScale::FreshBreeze5: return TEXT("B5 Fresh Breeze");
	case ECountyWaterBeaufortScale::StrongBreeze6: return TEXT("B6 Strong Breeze");
	case ECountyWaterBeaufortScale::NearGale7: return TEXT("B7 Near Gale");
	case ECountyWaterBeaufortScale::Gale8: return TEXT("B8 Gale");
	case ECountyWaterBeaufortScale::StrongGale9: return TEXT("B9 Strong Gale");
	case ECountyWaterBeaufortScale::Storm10: return TEXT("B10 Storm");
	default: return TEXT("Unknown");
	}
}

TArray<FCountyGerstnerWaveOctave> UCountyAtmosphereAndWaterDirector::BuildWaveSpectrum(FCountyWaterSpectrumParams& InOutParams)
{
	TArray<FCountyGerstnerWaveOctave> Octaves;
	const int32 NumOctaves = FMath::Clamp(InOutParams.OctaveCount, 2, 8);
	Octaves.Reserve(NumOctaves);

	const float Wind = FMath::Clamp(InOutParams.WindSpeedMS, 0.05f, 40.0f);
	const float FetchMeters = FMath::Max(100.0f, InOutParams.FetchKm * 1000.0f);

	// Body-type damping scales wave energy cleanly between pond, harbor, lake, and open coast.
	float BodyEnergyScale = 1.0f;
	float SpreadDeg = 38.0f;
	switch (InOutParams.WaterBodyType)
	{
	case ECountyWaterBodyType::CalmPond: BodyEnergyScale = 0.28f; SpreadDeg = 65.0f; break;
	case ECountyWaterBodyType::HarborBasin: BodyEnergyScale = 0.45f; SpreadDeg = 52.0f; break;
	case ECountyWaterBodyType::RiverChannel: BodyEnergyScale = 0.62f; SpreadDeg = 22.0f; break;
	case ECountyWaterBodyType::Lakefront: BodyEnergyScale = 0.90f; SpreadDeg = 40.0f; break;
	case ECountyWaterBodyType::OpenCoast: BodyEnergyScale = 1.35f; SpreadDeg = 32.0f; break;
	default: break;
	}

	// JONSWAP-inspired fetch-limited significant wave height Hs (m) and dominant wavelength (cm).
	const float FetchDim = (CountyAtmosphereConstants::GravityMS2 * FetchMeters) / FMath::Max(0.25f, Wind * Wind);
	const float HsMeters = FMath::Min(0.22f * Wind * Wind / CountyAtmosphereConstants::GravityMS2,
		0.0016f * Wind * Wind * FMath::Sqrt(FMath::Min(FetchDim, 20000.0f)) / CountyAtmosphereConstants::GravityMS2) * BodyEnergyScale;
	const float DominantWaveMeters = FMath::Clamp(
		(0.32f * Wind * Wind / CountyAtmosphereConstants::GravityMS2) * FMath::Pow(FMath::Min(FetchMeters / 4000.0f, 12.0f), 0.3f) * FMath::Lerp(0.65f, 1.35f, FMath::Clamp(BodyEnergyScale, 0.2f, 1.35f)),
		1.4f,
		68.0f);

	InOutParams.SignificantWaveHeightCm = FMath::Max(0.6f, HsMeters * 100.0f);
	InOutParams.DominantWavelengthCm = DominantWaveMeters * 100.0f;

	// Distribute amplitude across octaves with geometric wavelength falloff and directional spread.
	float AmpSumSq = 0.0f;
	float SteepBudgetSum = 0.0f;
	const float BaseAngleRad = static_cast<float>(static_cast<double>(InOutParams.WindDirectionDeg) * CountyAtmosphereConstants::DegToRad);

	for (int32 i = 0; i < NumOctaves; ++i)
	{
		FCountyGerstnerWaveOctave Oct;
		const float OctaveRatio = static_cast<float>(i) / static_cast<float>(FMath::Max(1, NumOctaves - 1));
		const float WavelengthScale = FMath::Pow(0.62f, static_cast<float>(i));
		Oct.WavelengthCm = FMath::Max(55.0f, InOutParams.DominantWavelengthCm * WavelengthScale);

		// Deterministic hash jitter per octave prevents aligned periodic standing peaks.
		const float H1 = DeterministicHash2D(static_cast<float>(i * 17 + InOutParams.SpectrumSeed), 3.17f);
		const float H2 = DeterministicHash2D(static_cast<float>(i * 31 + InOutParams.SpectrumSeed), 9.41f);
		const float JitterDeg = (H1 * 2.0f - 1.0f) * SpreadDeg * FMath::Lerp(0.55f, 1.25f, OctaveRatio);
		const float DirRad = BaseAngleRad + static_cast<float>(static_cast<double>(JitterDeg) * CountyAtmosphereConstants::DegToRad);
		Oct.DirectionXY = FVector2D(FMath::Cos(DirRad), FMath::Sin(DirRad)).GetSafeNormal();

		// Lower-frequency octaves carry more elevation; higher octaves carry sharper capillary chop.
		const float Weight = FMath::Pow(0.76f, static_cast<float>(i));
		Oct.AmplitudeCm = (InOutParams.SignificantWaveHeightCm * 0.24f) * Weight * FMath::Lerp(0.85f, 1.15f, H2);
		Oct.SteepnessQ = FMath::Clamp(FMath::Lerp(0.32f, 0.72f, OctaveRatio) * InOutParams.ChoppinessScale, 0.0f, 0.95f);
		Oct.SpeedScale = 1.0f;
		Oct.PhaseOffsetRad = H2 * static_cast<float>(CountyAtmosphereConstants::TwoPi);

		Oct.WaveNumber = static_cast<float>(CountyAtmosphereConstants::TwoPi) / FMath::Max(20.0f, Oct.WavelengthCm);
		const float KD = FMath::Clamp(Oct.WaveNumber * InOutParams.CharacteristicDepthCm, 0.05f, 18.0f);
		const double ExpNeg2KD = FMath::Exp(-2.0 * static_cast<double>(KD));
		const float TanhKD = static_cast<float>((1.0 - ExpNeg2KD) / (1.0 + ExpNeg2KD));
		Oct.AngularFrequency = FMath::Sqrt(CountyAtmosphereConstants::GravityCmS2 * Oct.WaveNumber * FMath::Max(0.05f, TanhKD));
		Oct.DerivedPhaseSpeedCmS = Oct.AngularFrequency / FMath::Max(1e-5f, Oct.WaveNumber);

		AmpSumSq += Oct.AmplitudeCm * Oct.AmplitudeCm;
		SteepBudgetSum += Oct.SteepnessQ * Oct.WaveNumber * Oct.AmplitudeCm;
		Octaves.Add(Oct);
	}

	// Enforce global non-looping criterion sum(Qi * ki * Ai) <= 0.88 so crests never invert inside-out.
	if (SteepBudgetSum > 0.88f)
	{
		const float Scale = 0.88f / SteepBudgetSum;
		for (FCountyGerstnerWaveOctave& Oct : Octaves)
		{
			Oct.SteepnessQ *= Scale;
		}
	}

	// Refine reported Hs from actual summed octave variance (Hs ~ 4 * sqrt(sum(0.5 * A^2))).
	InOutParams.SignificantWaveHeightCm = 4.0f * FMath::Sqrt(0.5f * AmpSumSq);
	return Octaves;
}

FVector UCountyAtmosphereAndWaterDirector::EvaluateWaterDisplacement(
	const FVector2D& WorldXY,
	float TimeSeconds,
	const FCountyWaterSpectrumParams& Params,
	const TArray<FCountyGerstnerWaveOctave>& Octaves)
{
	double DispX = 0.0;
	double DispY = 0.0;
	double DispZ = 0.0;

	for (const FCountyGerstnerWaveOctave& Oct : Octaves)
	{
		const double Dot = Oct.DirectionXY.X * WorldXY.X + Oct.DirectionXY.Y * WorldXY.Y;
		const double Phase = static_cast<double>(Oct.WaveNumber) * Dot -
			static_cast<double>(Oct.AngularFrequency * Oct.SpeedScale) * static_cast<double>(TimeSeconds) +
			static_cast<double>(Oct.PhaseOffsetRad);
		const double CosP = FMath::Cos(Phase);
		const double SinP = FMath::Sin(Phase);

		const double QTimesA = static_cast<double>(Oct.SteepnessQ * Oct.AmplitudeCm);
		DispX += QTimesA * Oct.DirectionXY.X * CosP;
		DispY += QTimesA * Oct.DirectionXY.Y * CosP;
		DispZ += static_cast<double>(Oct.AmplitudeCm) * SinP;
	}

	if (Params.RainRippleIntensity > 0.001f)
	{
		DispZ += static_cast<double>(EvaluateRainRipple(WorldXY, TimeSeconds, Params.RainRippleIntensity));
	}

	return FVector(DispX, DispY, DispZ);
}

float UCountyAtmosphereAndWaterDirector::EvaluateWaveHeight(
	const FVector2D& WorldXY,
	float TimeSeconds,
	const FCountyWaterSpectrumParams& Params,
	const TArray<FCountyGerstnerWaveOctave>& Octaves)
{
	// Two-iteration fixed-point inversion compensates horizontal Gerstner pinch so height(X,Y) is accurate at crests.
	FVector2D QueryXY = WorldXY;
	FVector Disp = FVector::ZeroVector;
	for (int32 Iter = 0; Iter < 2; ++Iter)
	{
		Disp = EvaluateWaterDisplacement(QueryXY, TimeSeconds, Params, Octaves);
		QueryXY = WorldXY - FVector2D(Disp.X, Disp.Y);
	}
	return Params.BaseWaterLevelZ + static_cast<float>(Disp.Z);
}

FVector UCountyAtmosphereAndWaterDirector::EvaluateWaveNormal(
	const FVector2D& WorldXY,
	float TimeSeconds,
	const FCountyWaterSpectrumParams& Params,
	const TArray<FCountyGerstnerWaveOctave>& Octaves)
{
	// Exact analytical partial derivatives of the Gerstner displacement field.
	double dXdx = 1.0, dYdx = 0.0, dZdx = 0.0;
	double dXdy = 0.0, dYdy = 1.0, dZdy = 0.0;

	for (const FCountyGerstnerWaveOctave& Oct : Octaves)
	{
		const double Dot = Oct.DirectionXY.X * WorldXY.X + Oct.DirectionXY.Y * WorldXY.Y;
		const double Phase = static_cast<double>(Oct.WaveNumber) * Dot -
			static_cast<double>(Oct.AngularFrequency * Oct.SpeedScale) * static_cast<double>(TimeSeconds) +
			static_cast<double>(Oct.PhaseOffsetRad);
		const double SinP = FMath::Sin(Phase);
		const double CosP = FMath::Cos(Phase);

		const double WA = static_cast<double>(Oct.WaveNumber * Oct.AmplitudeCm);
		const double QWA = static_cast<double>(Oct.SteepnessQ) * WA;
		const double Dx = Oct.DirectionXY.X;
		const double Dy = Oct.DirectionXY.Y;

		dXdx -= QWA * Dx * Dx * SinP;
		dYdx -= QWA * Dx * Dy * SinP;
		dZdx += WA * Dx * CosP;

		dXdy -= QWA * Dy * Dx * SinP;
		dYdy -= QWA * Dy * Dy * SinP;
		dZdy += WA * Dy * CosP;
	}

	const FVector TangentX(dXdx, dYdx, dZdx);
	const FVector TangentY(dXdy, dYdy, dZdy);
	FVector Normal = FVector::CrossProduct(TangentX, TangentY);
	if (!Normal.Normalize())
	{
		return FVector::UpVector;
	}
	if (Normal.Z < 0.0)
	{
		Normal = -Normal;
	}
	return Normal;
}

FLinearColor UCountyAtmosphereAndWaterDirector::EvaluateBeerLambertColor(
	float DepthCm,
	const FCountyWaterBeerLambertConfig& Config)
{
	const float DepthMeters = FMath::Max(0.0f, DepthCm * 0.01f);
	const float Turb = FMath::Max(0.2f, Config.TurbidityScalar);

	// Transmittance T_c = exp(-sigma_c * depth * turbidity).
	const float TR = FMath::Exp(-static_cast<float>(Config.AbsorptionCoeffsPerMeter.X) * DepthMeters * Turb);
	const float TG = FMath::Exp(-static_cast<float>(Config.AbsorptionCoeffsPerMeter.Y) * DepthMeters * Turb);
	const float TB = FMath::Exp(-static_cast<float>(Config.AbsorptionCoeffsPerMeter.Z) * DepthMeters * Turb);

	const float MidBlend = FMath::Clamp(1.0f - TR, 0.0f, 1.0f);
	const float DeepBlend = FMath::Clamp(1.0f - TG, 0.0f, 1.0f);

	FLinearColor WaterCol = FMath::Lerp(Config.ShallowColor, Config.MidColor, MidBlend);
	WaterCol = FMath::Lerp(WaterCol, Config.DeepColor, DeepBlend * 0.92f);

	if (Config.SedimentFactor01 > 0.001f)
	{
		const float ShallowSedimentMask = FMath::Exp(-DepthMeters * 0.25f) * Config.SedimentFactor01;
		WaterCol = FMath::Lerp(WaterCol, Config.SedimentTint, FMath::Clamp(ShallowSedimentMask, 0.0f, 0.85f));
	}

	WaterCol.A = FMath::Clamp(1.0f - (TR * 0.35f + TG * 0.40f + TB * 0.25f), 0.12f, 0.98f);
	return WaterCol;
}

float UCountyAtmosphereAndWaterDirector::EvaluateShorelineFoamFactor(
	float DepthCm,
	float JacobianDeterminant,
	float ShorelineWidthCm,
	float CrestThreshold,
	float TimeSeconds,
	const FVector2D& WorldXY)
{
	const float SafeWidth = FMath::Max(20.0f, ShorelineWidthCm);
	const float SafeDepth = FMath::Max(0.0f, DepthCm);

	// Shoreline lap foam pulsing gently with wave phase.
	float ShoreFoam = 0.0f;
	if (SafeDepth < SafeWidth)
	{
		const float Prox = 1.0f - (SafeDepth / SafeWidth);
		const float Ripple = 0.65f + 0.35f * FMath::Sin(static_cast<float>(WorldXY.X * 0.018 + WorldXY.Y * 0.014) - TimeSeconds * 2.4f);
		ShoreFoam = FMath::Clamp(FMath::Pow(Prox, 1.6f) * Ripple * 1.15f, 0.0f, 1.0f);
	}

	// Whitecap breaking foam wherever wave crest compression pushes Jacobian below threshold.
	float CrestFoam = 0.0f;
	if (JacobianDeterminant < CrestThreshold)
	{
		CrestFoam = FMath::Clamp((CrestThreshold - JacobianDeterminant) / FMath::Max(0.05f, CrestThreshold * 0.85f), 0.0f, 1.0f);
	}

	return FMath::Clamp(FMath::Max(ShoreFoam, CrestFoam), 0.0f, 1.0f);
}

float UCountyAtmosphereAndWaterDirector::EvaluateCausticIntensity(
	float DepthCm,
	float SunElevationDeg,
	float CloudCoverage01,
	const FVector2D& WorldXY,
	float TimeSeconds,
	const FCountyWaterBeerLambertConfig& Config)
{
	if (DepthCm <= 2.0f || DepthCm >= Config.CausticDepthFadeCm || SunElevationDeg <= 2.0f)
	{
		return 0.0f;
	}

	// Dual interfering refracted sine lattices approximate shimmering lake-bed caustic filaments.
	const double U = WorldXY.X * 0.022 + static_cast<double>(TimeSeconds) * 0.72;
	const double V = WorldXY.Y * 0.022 - static_cast<double>(TimeSeconds) * 0.54;
	const float WaveA = FMath::Abs(static_cast<float>(FMath::Sin(U + 0.6 * FMath::Cos(V * 1.3))));
	const float WaveB = FMath::Abs(static_cast<float>(FMath::Sin(V * 1.18 - 0.6 * FMath::Sin(U * 1.12))));
	const float Filament = FMath::Pow(1.0f - FMath::Clamp(FMath::Min(WaveA, WaveB), 0.0f, 1.0f), Config.CausticFocusExponent);

	const float DepthNorm = FMath::Clamp(DepthCm / FMath::Max(50.0f, Config.CausticDepthFadeCm), 0.0f, 1.0f);
	const float DepthFade = FMath::Clamp(DepthNorm * 6.0f, 0.0f, 1.0f) * FMath::Pow(1.0f - DepthNorm, 1.45f);
	const float SunFactor = FMath::Clamp(FMath::Sin(static_cast<float>(CountyAtmosphereConstants::DegToRad) * SunElevationDeg), 0.0f, 1.0f);
	const float CloudFactor = FMath::Lerp(1.0f, 0.15f, FMath::Clamp(CloudCoverage01, 0.0f, 1.0f));
	const float ClarityFactor = FMath::Clamp(1.0f / FMath::Max(0.6f, Config.TurbidityScalar), 0.15f, 1.0f);

	return FMath::Clamp(Filament * DepthFade * SunFactor * CloudFactor * ClarityFactor * Config.CausticMaxIntensity, 0.0f, Config.CausticMaxIntensity);
}

float UCountyAtmosphereAndWaterDirector::EvaluateFresnelSchlick(float CosTheta, float IndexOfRefraction)
{
	const float SafeIOR = FMath::Max(1.01f, IndexOfRefraction);
	const float R = (1.0f - SafeIOR) / (1.0f + SafeIOR);
	const float F0 = R * R;
	const float ClampedCos = FMath::Clamp(CosTheta, 0.0f, 1.0f);
	return F0 + (1.0f - F0) * FMath::Pow(1.0f - ClampedCos, 5.0f);
}

float UCountyAtmosphereAndWaterDirector::EvaluateRainRipple(const FVector2D& WorldXY, float TimeSeconds, float RainIntensity01)
{
	if (RainIntensity01 <= 0.001f)
	{
		return 0.0f;
	}

	// Overlapping deterministic cell drops emitting decaying concentric ring ripples.
	constexpr float CellSizeCm = 110.0f;
	const float CellX = FMath::FloorToFloat(static_cast<float>(WorldXY.X) / CellSizeCm);
	const float CellY = FMath::FloorToFloat(static_cast<float>(WorldXY.Y) / CellSizeCm);

	float RippleSum = 0.0f;
	for (int32 Dy = -1; Dy <= 1; ++Dy)
	{
		for (int32 Dx = -1; Dx <= 1; ++Dx)
		{
			const float Cx = CellX + static_cast<float>(Dx);
			const float Cy = CellY + static_cast<float>(Dy);
			const float Seed = DeterministicHash2D(Cx, Cy);
			const float CycleTime = FMath::Fmod(TimeSeconds * 1.4f + Seed * 5.0f, 1.0f);
			const float DropX = (Cx + DeterministicHash2D(Cx + 11.3f, Cy - 4.7f)) * CellSizeCm;
			const float DropY = (Cy + DeterministicHash2D(Cx - 7.1f, Cy + 13.9f)) * CellSizeCm;

			const float Dist = FMath::Sqrt(
				FMath::Square(static_cast<float>(WorldXY.X) - DropX) +
				FMath::Square(static_cast<float>(WorldXY.Y) - DropY));
			const float Radius = CycleTime * 72.0f;
			const float Band = FMath::Abs(Dist - Radius);
			if (Band < 14.0f)
			{
				const float Envelope = (1.0f - CycleTime) * (1.0f - Band / 14.0f);
				RippleSum += FMath::Sin((Dist - Radius) * 0.75f) * Envelope * 0.85f;
			}
		}
	}

	return RippleSum * FMath::Clamp(RainIntensity01, 0.0f, 1.0f);
}

FCountyWaterSample UCountyAtmosphereAndWaterDirector::EvaluateWaterSample(
	const FVector2D& WorldXY,
	float TimeSeconds,
	float WaterDepthCm,
	const FCountyWaterSpectrumParams& Params,
	const TArray<FCountyGerstnerWaveOctave>& Octaves,
	const FCountyWaterBeerLambertConfig& ColorConfig,
	const FVector& CameraWorldPos)
{
	FCountyWaterSample Sample;
	Sample.WorldXY = WorldXY;
	Sample.BaseWaterLevelZ = Params.BaseWaterLevelZ;
	Sample.DepthCm = FMath::Max(0.0f, WaterDepthCm);

	// Analytical displacement + Jacobian determinant.
	double DispX = 0.0, DispY = 0.0, DispZ = 0.0;
	double dXdx = 1.0, dYdx = 0.0, dZdx = 0.0;
	double dXdy = 0.0, dYdy = 1.0, dZdy = 0.0;

	for (const FCountyGerstnerWaveOctave& Oct : Octaves)
	{
		const double Dot = Oct.DirectionXY.X * WorldXY.X + Oct.DirectionXY.Y * WorldXY.Y;
		const double Phase = static_cast<double>(Oct.WaveNumber) * Dot -
			static_cast<double>(Oct.AngularFrequency * Oct.SpeedScale) * static_cast<double>(TimeSeconds) +
			static_cast<double>(Oct.PhaseOffsetRad);
		const double CosP = FMath::Cos(Phase);
		const double SinP = FMath::Sin(Phase);

		const double QTimesA = static_cast<double>(Oct.SteepnessQ * Oct.AmplitudeCm);
		const double WA = static_cast<double>(Oct.WaveNumber * Oct.AmplitudeCm);
		const double QWA = static_cast<double>(Oct.SteepnessQ) * WA;
		const double Dx = Oct.DirectionXY.X;
		const double Dy = Oct.DirectionXY.Y;

		DispX += QTimesA * Dx * CosP;
		DispY += QTimesA * Dy * CosP;
		DispZ += static_cast<double>(Oct.AmplitudeCm) * SinP;

		dXdx -= QWA * Dx * Dx * SinP;
		dYdx -= QWA * Dx * Dy * SinP;
		dZdx += WA * Dx * CosP;

		dXdy -= QWA * Dy * Dx * SinP;
		dYdy -= QWA * Dy * Dy * SinP;
		dZdy += WA * Dy * CosP;
	}

	Sample.RainRippleOffsetCm = EvaluateRainRipple(WorldXY, TimeSeconds, Params.RainRippleIntensity);
	DispZ += static_cast<double>(Sample.RainRippleOffsetCm);

	Sample.DisplacementOffset = FVector(DispX, DispY, DispZ);
	Sample.DisplacedPosition = FVector(WorldXY.X + DispX, WorldXY.Y + DispY, static_cast<double>(Params.BaseWaterLevelZ) + DispZ);
	Sample.HeightAboveBaseCm = static_cast<float>(DispZ);

	Sample.TangentX = FVector(dXdx, dYdx, dZdx).GetSafeNormal();
	Sample.TangentY = FVector(dXdy, dYdy, dZdy).GetSafeNormal();
	Sample.SurfaceNormal = FVector::CrossProduct(FVector(dXdx, dYdx, dZdx), FVector(dXdy, dYdy, dZdy)).GetSafeNormal();
	if (Sample.SurfaceNormal.Z < 0.0)
	{
		Sample.SurfaceNormal = -Sample.SurfaceNormal;
	}
	Sample.JacobianDeterminant = static_cast<float>(dXdx * dYdy - dXdy * dYdx);
	Sample.SteepnessMetric = FMath::Clamp(1.0f - static_cast<float>(Sample.SurfaceNormal.Z), 0.0f, 1.0f);

	Sample.CrestFoamFactor = EvaluateShorelineFoamFactor(
		Sample.DepthCm,
		Sample.JacobianDeterminant,
		Params.ShorelineFoamWidthCm,
		Params.FoamCrestThreshold,
		TimeSeconds,
		WorldXY);

	Sample.DepthAbsorptionColor = EvaluateBeerLambertColor(Sample.DepthCm, ColorConfig);
	const float DepthMeters = Sample.DepthCm * 0.01f;
	Sample.TransmittanceRGB = FLinearColor(
		FMath::Exp(-static_cast<float>(ColorConfig.AbsorptionCoeffsPerMeter.X) * DepthMeters * ColorConfig.TurbidityScalar),
		FMath::Exp(-static_cast<float>(ColorConfig.AbsorptionCoeffsPerMeter.Y) * DepthMeters * ColorConfig.TurbidityScalar),
		FMath::Exp(-static_cast<float>(ColorConfig.AbsorptionCoeffsPerMeter.Z) * DepthMeters * ColorConfig.TurbidityScalar),
		1.0f);

	Sample.CausticIntensity = EvaluateCausticIntensity(Sample.DepthCm, 45.0f, 0.15f, WorldXY, TimeSeconds, ColorConfig);

	const FVector ViewDir = (CameraWorldPos - Sample.DisplacedPosition).GetSafeNormal();
	const float CosTheta = FMath::Max(0.0f, static_cast<float>(FVector::DotProduct(ViewDir, Sample.SurfaceNormal)));
	Sample.FresnelReflectionWeight = EvaluateFresnelSchlick(CosTheta, ColorConfig.IndexOfRefraction);

	Sample.UnderwaterFogDensity = ColorConfig.UnderwaterFogBaseDensity + DepthMeters * ColorConfig.UnderwaterFogDepthScale;
	Sample.UnderwaterFogColor = FMath::Lerp(ColorConfig.MidColor, ColorConfig.DeepColor, FMath::Clamp(DepthMeters / 12.0f, 0.0f, 1.0f)) * 0.72f;
	Sample.UnderwaterFogColor.A = 1.0f;

	return Sample;
}

FCountyWaterBuoyancyResult UCountyAtmosphereAndWaterDirector::SolveBuoyancy4Point(
	const FCountyWaterBuoyancyInput& Input,
	float TimeSeconds,
	const FCountyWaterSpectrumParams& Params,
	const TArray<FCountyGerstnerWaveOctave>& Octaves)
{
	FCountyWaterBuoyancyResult Result;

	// Build 4 symmetric hull corner probes if caller didn't supply explicit offsets.
	TArray<FCountyWaterBuoyancyPoint> Probes = Input.LocalProbePoints;
	if (Probes.Num() == 0)
	{
		const double HX = FMath::Max(15.0, Input.AutoHullHalfExtentsCm.X);
		const double HY = FMath::Max(15.0, Input.AutoHullHalfExtentsCm.Y);
		const double HZ = FMath::Max(10.0, Input.AutoHullHalfExtentsCm.Z);
		const float CornerRadius = static_cast<float>(FMath::Max(12.0, HZ));
		const FVector Corners[4] = {
			FVector(+HX, -HY, -HZ * 0.25),
			FVector(+HX, +HY, -HZ * 0.25),
			FVector(-HX, -HY, -HZ * 0.25),
			FVector(-HX, +HY, -HZ * 0.25)
		};
		for (int32 i = 0; i < 4; ++i)
		{
			FCountyWaterBuoyancyPoint P;
			P.LocalOffsetCm = Corners[i];
			P.RadiusCm = CornerRadius;
			P.BuoyancyMultiplier = 1.0f;
			Probes.Add(P);
		}
	}

	const float TotalBuoyancyForceMaxN =
		Input.WaterDensityKgM3 * Input.TotalDisplacementVolumeM3 * CountyAtmosphereConstants::GravityMS2;
	float MultiplierSum = 0.0f;
	for (const FCountyWaterBuoyancyPoint& P : Probes)
	{
		MultiplierSum += FMath::Max(0.01f, P.BuoyancyMultiplier);
	}
	const float PerUnitForceN = TotalBuoyancyForceMaxN / FMath::Max(0.01f, MultiplierSum);

	const FVector BodyOrigin = Input.BodyTransform.GetLocation();
	FVector WeightedBuoyancyPos = FVector::ZeroVector;
	float SubmersionWeightSum = 0.0f;

	for (FCountyWaterBuoyancyPoint& Probe : Probes)
	{
		Probe.SampledWorldPos = Input.BodyTransform.TransformPosition(Probe.LocalOffsetCm);
		Probe.WaterSurfaceZ = EvaluateWaveHeight(
			FVector2D(Probe.SampledWorldPos.X, Probe.SampledWorldPos.Y),
			TimeSeconds,
			Params,
			Octaves);

		const float BottomZ = static_cast<float>(Probe.SampledWorldPos.Z) - Probe.RadiusCm;
		const float DiameterCm = FMath::Max(1.0f, Probe.RadiusCm * 2.0f);
		Probe.SubmersionRatio01 = FMath::Clamp((Probe.WaterSurfaceZ - BottomZ) / DiameterCm, 0.0f, 1.0f);

		if (Probe.SubmersionRatio01 > 0.001f)
		{
			++Result.SubmergedProbeCount;
			const float CornerUpForceN = PerUnitForceN * Probe.BuoyancyMultiplier * Probe.SubmersionRatio01;
			Probe.AppliedForceN = FVector(0.0, 0.0, CornerUpForceN);

			// Lever arm converted from centimeters to meters for Newton-meter torque.
			const FVector LeverArmMeters = (Probe.SampledWorldPos - BodyOrigin) * 0.01;
			Probe.AppliedTorqueNm = FVector::CrossProduct(LeverArmMeters, Probe.AppliedForceN);

			Result.NetForceWorldN += Probe.AppliedForceN;
			Result.NetTorqueWorldNm += Probe.AppliedTorqueNm;
			Result.BuoyancyUpForceN += CornerUpForceN;
			WeightedBuoyancyPos += Probe.SampledWorldPos * Probe.SubmersionRatio01;
			SubmersionWeightSum += Probe.SubmersionRatio01;
		}
		else
		{
			Probe.AppliedForceN = FVector::ZeroVector;
			Probe.AppliedTorqueNm = FVector::ZeroVector;
		}
	}

	Result.AverageSubmersion01 = SubmersionWeightSum / static_cast<float>(FMath::Max(1, Probes.Num()));
	Result.bIsFloating = Result.SubmergedProbeCount > 0 && Result.AverageSubmersion01 < 0.995f;
	Result.bIsFullySubmerged = Result.AverageSubmersion01 >= 0.995f;
	Result.CenterOfBuoyancyWorld = (SubmersionWeightSum > 1e-4f)
		? (WeightedBuoyancyPos / SubmersionWeightSum)
		: BodyOrigin;

	// Hydrodynamic drag & vertical heave damping scale smoothly with submerged fraction.
	if (Result.AverageSubmersion01 > 0.001f)
	{
		const FVector VelMS = Input.LinearVelocityCmS * 0.01;
		const float MassScale = FMath::Max(1.0f, Input.BodyMassKg);
		const FVector DragHorizN(
			-VelMS.X * Input.LinearWaterDrag * MassScale * 0.25f * Result.AverageSubmersion01,
			-VelMS.Y * Input.LinearWaterDrag * MassScale * 0.25f * Result.AverageSubmersion01,
			-VelMS.Z * Input.VerticalDamping * MassScale * 0.35f * Result.AverageSubmersion01);
		Result.DragForceN = DragHorizN;
		Result.NetForceWorldN += DragHorizN;

		const FVector AngDragNm = -Input.AngularVelocityRadS * Input.AngularWaterDrag * MassScale * 0.45f * Result.AverageSubmersion01;
		Result.NetTorqueWorldNm += AngDragNm;
	}

	Result.ProbeResults = MoveTemp(Probes);
	return Result;
}

FCountyWaterBeaufortSummary UCountyAtmosphereAndWaterDirector::ComputeBeaufortSpectrumSummary(
	ECountyWaterBeaufortScale Scale,
	float FetchKm)
{
	FCountyWaterSpectrumParams Params;
	Params.BeaufortLevel = Scale;
	Params.WindSpeedMS = BeaufortToWindSpeedMS(Scale);
	Params.FetchKm = FetchKm;
	Params.WaterBodyType = ECountyWaterBodyType::Lakefront;
	BuildWaveSpectrum(Params);

	FCountyWaterBeaufortSummary Summary;
	Summary.Scale = Scale;
	Summary.Label = GetBeaufortLabel(Scale);
	Summary.WindSpeedMS = Params.WindSpeedMS;
	Summary.SignificantWaveHeightCm = Params.SignificantWaveHeightCm;
	Summary.DominantWavelengthCm = Params.DominantWavelengthCm;
	Summary.FoamCoverageEstimate01 = FMath::Clamp((Params.WindSpeedMS - 4.0f) / 20.0f, 0.0f, 1.0f);
	Summary.bSmallCraftAdvisory = static_cast<uint8>(Scale) >= static_cast<uint8>(ECountyWaterBeaufortScale::StrongBreeze6);
	return Summary;
}

void UCountyAtmosphereAndWaterDirector::RebuildSpectrumAndRefreshSnapshot()
{
	ActiveWaveOctaves = BuildWaveSpectrum(WaterSpectrumParams);
	CurrentCelestialState = EvaluateCelestialState(CelestialInput);

	const double Rad = static_cast<double>(WaterSpectrumParams.WindDirectionDeg) * CountyAtmosphereConstants::DegToRad;
	WeatherSnapshot.WindDirectionXY = FVector2D(FMath::Cos(Rad), FMath::Sin(Rad));
	WeatherSnapshot.WindSpeedMS = WaterSpectrumParams.WindSpeedMS;
	WeatherSnapshot.WindGustStrength = FMath::Clamp(WaterSpectrumParams.WindSpeedMS / 24.0f, 0.05f, 1.0f);
	WeatherSnapshot.CloudCoverage = CelestialInput.CloudCoverage01;
	WeatherSnapshot.FogDensityScale = FogDensityMultiplier;
	WeatherSnapshot.HeatShimmer = CurrentCelestialState.HeatShimmerScalar;
	WeatherSnapshot.TemperatureCelsius = CelestialInput.AirTemperatureC;
	WeatherSnapshot.SunColorTempKelvin = CurrentCelestialState.ColorTempKelvin;
	WeatherSnapshot.SunElevationDeg = CurrentCelestialState.SolarElevationDeg;
	WeatherSnapshot.AerialPerspectiveScale = CurrentCelestialState.AerialPerspectiveDistanceScale;
	WeatherSnapshot.StarfieldVisibility = CurrentCelestialState.StarfieldVisibility01;
	WeatherSnapshot.WaterBaseLevelZ = WaterSpectrumParams.BaseWaterLevelZ;
}

FVector UCountyAtmosphereAndWaterDirector::SphericalAltAzToUnitVector(float ElevationDeg, float AzimuthDeg)
{
	const double ElevRad = static_cast<double>(ElevationDeg) * CountyAtmosphereConstants::DegToRad;
	const double AzRad = static_cast<double>(AzimuthDeg) * CountyAtmosphereConstants::DegToRad;
	const double CosElev = FMath::Cos(ElevRad);
	// UE convention: +X North/Forward, +Y East/Right, +Z Up.
	return FVector(CosElev * FMath::Cos(AzRad), CosElev * FMath::Sin(AzRad), FMath::Sin(ElevRad)).GetSafeNormal();
}

float UCountyAtmosphereAndWaterDirector::DeterministicHash2D(float X, float Y)
{
	const double Dot = static_cast<double>(X) * 12.9898 + static_cast<double>(Y) * 78.233;
	const double SinVal = FMath::Sin(Dot) * 43758.5453123;
	return static_cast<float>(SinVal - FMath::FloorToDouble(SinVal));
}
