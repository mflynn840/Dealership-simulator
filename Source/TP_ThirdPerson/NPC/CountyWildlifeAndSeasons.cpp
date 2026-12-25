// Copyright Epic Games, Inc. All Rights Reserved.

#include "NPC/CountyWildlifeAndSeasons.h"

#include "Engine/World.h"
#include "Math/UnrealMathUtility.h"

namespace CountySeasonsInternal
{
	constexpr float MetersToCm = 100.0f;
	constexpr float CmToMeters = 0.01f;
	constexpr float SynodicMonthDays = 29.53058867f;

	int32 WrapDayOfYear(int32 DayOfYear)
	{
		int32 Wrapped = ((DayOfYear - 1) % 365);
		if (Wrapped < 0)
		{
			Wrapped += 365;
		}
		return Wrapped + 1;
	}

	float NormalizeHour(float Hour)
	{
		float Wrapped = FMath::Fmod(Hour, 24.0f);
		if (Wrapped < 0.0f)
		{
			Wrapped += 24.0f;
		}
		return Wrapped;
	}

	float ComputeAngularWindowWeight(float Hour, float CenterHour, float HalfWidthHours)
	{
		const float Wrapped = NormalizeHour(Hour);
		float Diff = FMath::Abs(Wrapped - NormalizeHour(CenterHour));
		if (Diff > 12.0f)
		{
			Diff = 24.0f - Diff;
		}
		if (Diff >= HalfWidthHours)
		{
			return 0.0f;
		}
		const float Ratio = Diff / FMath::Max(0.25f, HalfWidthHours);
		return 0.5f * (1.0f + FMath::Cos(PI * Ratio));
	}

	const TCHAR* GetSeasonName(ECountySeason Season)
	{
		switch (Season)
		{
		case ECountySeason::Spring: return TEXT("Spring");
		case ECountySeason::Summer: return TEXT("Summer");
		case ECountySeason::Autumn: return TEXT("Autumn");
		case ECountySeason::Winter: return TEXT("Winter");
		default: return TEXT("Spring");
		}
	}

	const TCHAR* GetMoonPhaseName(ECountyMoonPhase Phase)
	{
		switch (Phase)
		{
		case ECountyMoonPhase::NewMoon: return TEXT("New Moon");
		case ECountyMoonPhase::WaxingCrescent: return TEXT("Waxing Crescent");
		case ECountyMoonPhase::FirstQuarter: return TEXT("First Quarter");
		case ECountyMoonPhase::WaxingGibbous: return TEXT("Waxing Gibbous");
		case ECountyMoonPhase::FullMoon: return TEXT("Full Moon");
		case ECountyMoonPhase::WaningGibbous: return TEXT("Waning Gibbous");
		case ECountyMoonPhase::LastQuarter: return TEXT("Last Quarter");
		case ECountyMoonPhase::WaningCrescent: return TEXT("Waning Crescent");
		default: return TEXT("First Quarter");
		}
	}

	float ComputeWindChillC(float TempC, float WindSpeedMps)
	{
		const float WindKmh = FMath::Max(0.0f, WindSpeedMps * 3.6f);
		if (TempC > 10.0f || WindKmh < 4.8f)
		{
			return TempC;
		}
		const float PowV = FMath::Pow(WindKmh, 0.16f);
		return 13.12f + 0.6215f * TempC - 11.37f * PowV + 0.3965f * TempC * PowV;
	}

	float ComputeHeatIndexC(float TempC, float Humidity01)
	{
		if (TempC < 26.5f)
		{
			return TempC;
		}
		const float TempF = TempC * 1.8f + 32.0f;
		const float RH = FMath::Clamp(Humidity01 * 100.0f, 10.0f, 100.0f);
		const float HeatF =
			-42.379f + 2.04901523f * TempF + 10.14333127f * RH
			- 0.22475541f * TempF * RH - 0.00683783f * TempF * TempF
			- 0.05481717f * RH * RH + 0.00122874f * TempF * TempF * RH
			+ 0.00085282f * TempF * RH * RH - 0.00000199f * TempF * TempF * RH * RH;
		return (HeatF - 32.0f) / 1.8f;
	}

	float ComputeDewPointC(float TempC, float Humidity01)
	{
		// Magnus-Tetens approximation.
		const float RH = FMath::Clamp(Humidity01, 0.05f, 1.0f);
		const float A = 17.27f;
		const float B = 237.7f;
		const float Gamma = (A * TempC) / (B + TempC) + FMath::Loge(RH);
		return (B * Gamma) / FMath::Max(0.1f, A - Gamma);
	}

	FCountyWildlifeSpeciesDef MakeSpecies(
		ECountyWildlifeSpecies Species,
		const TCHAR* Name,
		const TCHAR* Scientific,
		ECountyWildlifeClass Class,
		ECountyWildlifeDiet Diet,
		ECountyWildlifeHabitat Primary,
		ECountyWildlifeHabitat Secondary,
		int32 MinGroup,
		int32 MaxGroup,
		float MassKg,
		float WalkMps,
		float FleeMps,
		float AlertM,
		float SpookM,
		float DawnW,
		float DayW,
		float DuskW,
		float NightW,
		float RoadRisk,
		bool bProtected,
		int32 BagLimit,
		float Rarity)
	{
		FCountyWildlifeSpeciesDef Def;
		Def.Species = Species;
		Def.DisplayName = Name;
		Def.ScientificName = Scientific;
		Def.WildlifeClass = Class;
		Def.Diet = Diet;
		Def.PrimaryHabitat = Primary;
		Def.SecondaryHabitat = Secondary;
		Def.MinGroupSize = MinGroup;
		Def.MaxGroupSize = MaxGroup;
		Def.AdultMassKg = MassKg;
		Def.WalkSpeedMps = WalkMps;
		Def.FleeSpeedMps = FleeMps;
		Def.AlertRadiusMeters = AlertM;
		Def.SpookRadiusMeters = SpookM;
		Def.DawnActivityWeight = DawnW;
		Def.DayActivityWeight = DayW;
		Def.DuskActivityWeight = DuskW;
		Def.NightActivityWeight = NightW;
		Def.BaseRoadCrossingRisk01 = RoadRisk;
		Def.bIsProtectedSpecies = bProtected;
		Def.DailyBagLimit = BagLimit;
		Def.RarityScore = Rarity;
		return Def;
	}
}

void UCountyWildlifeAndSeasonsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	InitializeWorldEcosystem(WorldSeed, 41.5f, 105);
}

void UCountyWildlifeAndSeasonsSubsystem::Deinitialize()
{
	Herds.Reset();
	ZoneRules.Reset();
	SightingJournal.Reset();
	DiscoveredSpecies.Reset();
	HarvestedTodayBySpecies.Reset();
	ActiveAlerts.Reset();
	bInitialized = false;
	Super::Deinitialize();
}

bool UCountyWildlifeAndSeasonsSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

// ============================================================================
// Pure Deterministic Almanac & Season Helpers
// ============================================================================

bool UCountyWildlifeAndSeasonsSubsystem::IsDayInRange(int32 DayOfYear, int32 StartDay, int32 EndDay)
{
	const int32 D = CountySeasonsInternal::WrapDayOfYear(DayOfYear);
	const int32 S = CountySeasonsInternal::WrapDayOfYear(StartDay);
	const int32 E = CountySeasonsInternal::WrapDayOfYear(EndDay);
	if (S <= E)
	{
		return D >= S && D <= E;
	}
	return D >= S || D <= E;
}

FCountySeasonCalendarState UCountyWildlifeAndSeasonsSubsystem::ComputeSeasonCalendar(int32 DayOfYear, int32 YearIndex, float LatitudeDegrees)
{
	FCountySeasonCalendarState Cal;
	Cal.DayOfYear = CountySeasonsInternal::WrapDayOfYear(DayOfYear);
	Cal.YearIndex = FMath::Max(1, YearIndex);
	Cal.LatitudeDegrees = FMath::Clamp(LatitudeDegrees, -66.0f, 66.0f);
	Cal.YearProgress01 = static_cast<float>(Cal.DayOfYear - 1) / 364.0f;

	// Meteorological/astronomical northern hemisphere defaults (Spring=80..171, Summer=172..263, Autumn=264..354, Winter=355..79).
	int32 SeasonLength = 92;
	if (Cal.DayOfYear >= 80 && Cal.DayOfYear <= 171)
	{
		Cal.Season = ECountySeason::Spring;
		Cal.DayInSeason = Cal.DayOfYear - 79;
		SeasonLength = 92;
	}
	else if (Cal.DayOfYear >= 172 && Cal.DayOfYear <= 263)
	{
		Cal.Season = ECountySeason::Summer;
		Cal.DayInSeason = Cal.DayOfYear - 171;
		SeasonLength = 92;
	}
	else if (Cal.DayOfYear >= 264 && Cal.DayOfYear <= 354)
	{
		Cal.Season = ECountySeason::Autumn;
		Cal.DayInSeason = Cal.DayOfYear - 263;
		SeasonLength = 91;
	}
	else
	{
		Cal.Season = ECountySeason::Winter;
		Cal.DayInSeason = (Cal.DayOfYear >= 355) ? (Cal.DayOfYear - 354) : (Cal.DayOfYear + 11);
		SeasonLength = 90;
	}

	// Flip seasons cleanly for southern latitudes.
	if (Cal.LatitudeDegrees < 0.0f)
	{
		switch (Cal.Season)
		{
		case ECountySeason::Spring: Cal.Season = ECountySeason::Autumn; break;
		case ECountySeason::Summer: Cal.Season = ECountySeason::Winter; break;
		case ECountySeason::Autumn: Cal.Season = ECountySeason::Spring; break;
		case ECountySeason::Winter: Cal.Season = ECountySeason::Summer; break;
		}
	}

	Cal.SeasonProgress01 = FMath::Clamp(static_cast<float>(Cal.DayInSeason - 1) / FMath::Max(1.0f, static_cast<float>(SeasonLength - 1)), 0.0f, 1.0f);
	Cal.SeasonDisplayName = CountySeasonsInternal::GetSeasonName(Cal.Season);
	return Cal;
}

FCountySolarAlmanac UCountyWildlifeAndSeasonsSubsystem::EvaluateSolarAlmanac(int32 DayOfYear, float LatitudeDegrees, int32 YearIndex)
{
	FCountySolarAlmanac Almanac;
	Almanac.DayOfYear = CountySeasonsInternal::WrapDayOfYear(DayOfYear);
	Almanac.LatitudeDegrees = FMath::Clamp(LatitudeDegrees, -65.0f, 65.0f);

	// Spencer/Cooper solar declination approximation (degrees).
	const float DeclAngle = FMath::DegreesToRadians((360.0f / 365.0f) * static_cast<float>(Almanac.DayOfYear - 81));
	Almanac.SolarDeclinationDeg = 23.44f * FMath::Sin(DeclAngle);

	const float LatRad = FMath::DegreesToRadians(Almanac.LatitudeDegrees);
	const float DecRad = FMath::DegreesToRadians(Almanac.SolarDeclinationDeg);

	// Hour angle cosine for sunrise/sunset (refraction adjusted ~ -0.833 deg).
	const float CosH = FMath::Clamp(
		(FMath::Sin(FMath::DegreesToRadians(-0.833f)) - FMath::Sin(LatRad) * FMath::Sin(DecRad)) /
		FMath::Max(0.001f, FMath::Cos(LatRad) * FMath::Cos(DecRad)),
		-0.995f,
		0.995f);

	const float HalfDayHours = FMath::RadiansToDegrees(FMath::Acos(CosH)) / 15.0f;
	Almanac.DayLengthHours = FMath::Clamp(HalfDayHours * 2.0f, 1.0f, 23.0f);
	// Mild equation-of-time solar noon shift for authentic seasonal drift.
	const float B = (2.0f * PI / 364.0f) * static_cast<float>(Almanac.DayOfYear - 81);
	const float EoTMinutes = 9.87f * FMath::Sin(2.0f * B) - 7.53f * FMath::Cos(B) - 1.5f * FMath::Sin(B);
	Almanac.SolarNoonHour = 12.0f - (EoTMinutes / 60.0f);
	Almanac.SunriseHour = CountySeasonsInternal::NormalizeHour(Almanac.SolarNoonHour - HalfDayHours);
	Almanac.SunsetHour = CountySeasonsInternal::NormalizeHour(Almanac.SolarNoonHour + HalfDayHours);

	// Sunrise/sunset azimuth bearings clockwise from North.
	const float CosAzimuth = FMath::Clamp(FMath::Sin(DecRad) / FMath::Max(0.05f, FMath::Cos(LatRad)), -0.98f, 0.98f);
	Almanac.SunriseAzimuthDeg = FMath::RadiansToDegrees(FMath::Acos(CosAzimuth));
	Almanac.SunsetAzimuthDeg = 360.0f - Almanac.SunriseAzimuthDeg;

	// Synodic lunar phase advancing continuously across years.
	const float AbsoluteDay = static_cast<float>((FMath::Max(1, YearIndex) - 1) * 365 + Almanac.DayOfYear);
	const float LunarAgeDays = FMath::Fmod(AbsoluteDay + 6.5f, CountySeasonsInternal::SynodicMonthDays);
	const float Phase01 = LunarAgeDays / CountySeasonsInternal::SynodicMonthDays;
	Almanac.MoonIllumination01 = 0.5f * (1.0f - FMath::Cos(2.0f * PI * Phase01));
	Almanac.MoonriseHour = CountySeasonsInternal::NormalizeHour(Almanac.SunriseHour + Phase01 * 24.0f);
	Almanac.MoonriseAzimuthDeg = FMath::Clamp(Almanac.SunriseAzimuthDeg + FMath::Sin(2.0f * PI * Phase01) * 18.0f, 35.0f, 145.0f);

	const int32 PhaseBucket = FMath::Clamp(FMath::FloorToInt(Phase01 * 8.0f + 0.5f) % 8, 0, 7);
	Almanac.MoonPhase = static_cast<ECountyMoonPhase>(PhaseBucket);
	Almanac.MoonPhaseName = CountySeasonsInternal::GetMoonPhaseName(Almanac.MoonPhase);

	return Almanac;
}

FCountyTemperatureSample UCountyWildlifeAndSeasonsSubsystem::EvaluateTemperature(
	int32 DayOfYear,
	float HourOfDay,
	float LatitudeDegrees,
	float WeatherTempOffsetC,
	float WindSpeedMps,
	float Humidity01)
{
	FCountyTemperatureSample Sample;
	Sample.DayOfYear = CountySeasonsInternal::WrapDayOfYear(DayOfYear);
	Sample.HourOfDay = CountySeasonsInternal::NormalizeHour(HourOfDay);

	// Latitude modulates annual mean and seasonal swing amplitude (southern hemisphere inverted).
	const float AbsLat = FMath::Abs(FMath::Clamp(LatitudeDegrees, -65.0f, 65.0f));
	const float AnnualMeanC = 28.0f - (AbsLat * 0.40f);
	const float SeasonalAmplitudeC = FMath::Clamp(2.5f + AbsLat * 0.28f, 3.0f, 22.0f);

	// Thermal lag places coldest day near Jan 22 (day 22) and warmest day near Jul 24 (day 205).
	const float AnnualPhase = (2.0f * PI / 365.0f) * static_cast<float>(Sample.DayOfYear - 205);
	const float HemisphereSign = (LatitudeDegrees >= 0.0f) ? 1.0f : -1.0f;
	const float DailyMeanC = AnnualMeanC + (SeasonalAmplitudeC * HemisphereSign * FMath::Cos(AnnualPhase)) + WeatherTempOffsetC;

	// Diurnal swing is wider in summer/autumn than overcast winter.
	const float DiurnalHalfSwingC = 5.2f + 2.1f * FMath::Max(0.0f, HemisphereSign * FMath::Cos(AnnualPhase));
	Sample.DailyLowC = DailyMeanC - DiurnalHalfSwingC;
	Sample.DailyHighC = DailyMeanC + DiurnalHalfSwingC;

	// Asymmetric diurnal curve: coldest ~05:15, warmest ~15:00.
	const float DiurnalAngle = (2.0f * PI / 24.0f) * (Sample.HourOfDay - 15.0f);
	const float DiurnalWave = 0.5f * FMath::Cos(DiurnalAngle) + 0.5f * FMath::Cos(DiurnalAngle - 0.12f);
	Sample.AmbientTempC = DailyMeanC + DiurnalHalfSwingC * DiurnalWave;
	Sample.AmbientTempF = Sample.AmbientTempC * 1.8f + 32.0f;

	Sample.WindChillC = CountySeasonsInternal::ComputeWindChillC(Sample.AmbientTempC, WindSpeedMps);
	Sample.HeatIndexC = CountySeasonsInternal::ComputeHeatIndexC(Sample.AmbientTempC, Humidity01);
	Sample.DewPointC = CountySeasonsInternal::ComputeDewPointC(Sample.AmbientTempC, Humidity01);
	Sample.FeelsLikeC = (Sample.AmbientTempC <= 10.0f) ? Sample.WindChillC : ((Sample.AmbientTempC >= 26.5f) ? Sample.HeatIndexC : Sample.AmbientTempC);

	Sample.FrostRisk01 = FMath::GetMappedRangeValueClamped(FVector2D(4.0f, -2.0f), FVector2D(0.0f, 1.0f), Sample.AmbientTempC);
	Sample.HeatStress01 = FMath::GetMappedRangeValueClamped(FVector2D(28.0f, 40.0f), FVector2D(0.0f, 1.0f), Sample.HeatIndexC);

	return Sample;
}

TArray<ECountyWeatherAlert> UCountyWildlifeAndSeasonsSubsystem::EvaluateWeatherAlerts(
	const FCountyTemperatureSample& TempSample,
	float SnowfallRateCmPerHour,
	float SnowDepthCm,
	float PollenIndex,
	float DaysSinceRain)
{
	TArray<ECountyWeatherAlert> Alerts;

	if (TempSample.AmbientTempC <= -4.0f || TempSample.DailyLowC <= -5.0f)
	{
		Alerts.Add(ECountyWeatherAlert::HardFreeze);
	}
	else if (TempSample.AmbientTempC <= 2.0f || TempSample.DailyLowC <= 0.5f)
	{
		Alerts.Add(ECountyWeatherAlert::FrostAdvisory);
	}

	if (TempSample.HeatIndexC >= 39.0f)
	{
		Alerts.Add(ECountyWeatherAlert::ExtremeHeatwave);
	}
	else if (TempSample.HeatIndexC >= 32.0f)
	{
		Alerts.Add(ECountyWeatherAlert::HeatAdvisory);
	}

	if (SnowfallRateCmPerHour >= 3.5f || SnowDepthCm >= 30.0f)
	{
		Alerts.Add(ECountyWeatherAlert::HeavySnowAdvisory);
	}

	if (TempSample.AmbientTempC <= 0.8f && (SnowDepthCm > 0.5f || TempSample.DewPointC >= TempSample.AmbientTempC - 1.5f))
	{
		Alerts.Add(ECountyWeatherAlert::IceWarning);
	}

	if (PollenIndex >= 70.0f)
	{
		Alerts.Add(ECountyWeatherAlert::HighPollenAlert);
	}

	if (DaysSinceRain >= 12.0f && TempSample.DailyHighC >= 24.0f)
	{
		Alerts.Add(ECountyWeatherAlert::DroughtWatch);
	}

	if (Alerts.Num() == 0)
	{
		Alerts.Add(ECountyWeatherAlert::None);
	}
	return Alerts;
}

float UCountyWildlifeAndSeasonsSubsystem::StepSnowDepth(
	float CurrentDepthCm,
	float AmbientTempC,
	float PrecipitationMmPerHour,
	float SolarIntensity01,
	float WindSpeedMps,
	float DeltaHours,
	float& OutSnowfallRateCmH,
	float& OutMeltRateCmH)
{
	OutSnowfallRateCmH = 0.0f;
	OutMeltRateCmH = 0.0f;

	const float SafeDepth = FMath::Max(0.0f, CurrentDepthCm);
	const float DtH = FMath::Max(0.0f, DeltaHours);
	const float Precip = FMath::Max(0.0f, PrecipitationMmPerHour);
	const float Solar = FMath::Clamp(SolarIntensity01, 0.0f, 1.0f);
	const float Wind = FMath::Max(0.0f, WindSpeedMps);

	// 1mm liquid equiv ~ 1.0cm fluffy snow below 0.5C; tapers linearly to 0 at 2.2C.
	if (Precip > 0.0f && AmbientTempC < 2.2f)
	{
		const float SnowFraction = FMath::GetMappedRangeValueClamped(FVector2D(2.2f, 0.2f), FVector2D(0.0f, 1.0f), AmbientTempC);
		// Colder powder fluffs slightly higher snow-to-liquid ratio.
		const float SnowLiquidRatio = FMath::GetMappedRangeValueClamped(FVector2D(0.0f, -12.0f), FVector2D(0.95f, 1.5f), AmbientTempC);
		OutSnowfallRateCmH = Precip * SnowFraction * SnowLiquidRatio;
	}

	// Degree-day + solar + rain-on-snow melt model.
	if (SafeDepth > 0.0f || OutSnowfallRateCmH > 0.0f)
	{
		const float DegreeDayMelt = (AmbientTempC > 0.0f) ? (AmbientTempC * 0.42f) : 0.0f;
		const float SolarMelt = (AmbientTempC > -2.0f) ? (Solar * 0.35f) : (Solar * 0.06f);
		const float RainMelt = (AmbientTempC > 2.0f && Precip > 0.0f) ? (Precip * 0.22f * AmbientTempC * 0.2f) : 0.0f;
		const float WindSublimation = (AmbientTempC < 0.0f) ? (Wind * 0.015f) : (Wind * 0.04f);
		OutMeltRateCmH = DegreeDayMelt + SolarMelt + RainMelt + WindSublimation;
	}

	const float UpdatedDepth = SafeDepth + (OutSnowfallRateCmH - OutMeltRateCmH) * DtH;
	return FMath::Clamp(UpdatedDepth, 0.0f, 180.0f);
}

FCountySnowAndFoliageState UCountyWildlifeAndSeasonsSubsystem::EvaluateFoliageAndPollen(
	int32 DayOfYear,
	float AmbientTempC,
	float RainIntensity01,
	float SnowDepthCm,
	float SnowfallRateCmH,
	float MeltRateCmH)
{
	FCountySnowAndFoliageState State;
	const int32 Day = CountySeasonsInternal::WrapDayOfYear(DayOfYear);
	State.SnowDepthCm = FMath::Max(0.0f, SnowDepthCm);
	State.SnowfallRateCmPerHour = FMath::Max(0.0f, SnowfallRateCmH);
	State.MeltRateCmPerHour = FMath::Max(0.0f, MeltRateCmH);
	State.GroundAlbedoBoost01 = FMath::Clamp(State.SnowDepthCm / 25.0f, 0.0f, 1.0f);
	State.WetnessFromMelt01 = FMath::Clamp(MeltRateCmH / 2.2f, 0.0f, 1.0f);

	// Smooth leaf color weights across the 365-day temperate cycle.
	const float SpringLeaf = FMath::GetMappedRangeValueClamped(FVector2D(70.0f, 125.0f), FVector2D(0.0f, 1.0f), static_cast<float>(Day));
	const float AutumnStart = FMath::GetMappedRangeValueClamped(FVector2D(250.0f, 295.0f), FVector2D(0.0f, 1.0f), static_cast<float>(Day));
	const float AutumnCrimson = FMath::GetMappedRangeValueClamped(FVector2D(272.0f, 315.0f), FVector2D(0.0f, 1.0f), static_cast<float>(Day));
	const float LeafDrop = FMath::GetMappedRangeValueClamped(FVector2D(300.0f, 342.0f), FVector2D(0.0f, 1.0f), static_cast<float>(Day));

	float Green = 0.0f;
	float Gold = 0.0f;
	float Crimson = 0.0f;
	float Bare = 0.0f;

	if (Day < 70 || Day >= 342)
	{
		Bare = 1.0f;
	}
	else if (Day < 250)
	{
		Green = SpringLeaf;
		Bare = 1.0f - SpringLeaf;
	}
	else
	{
		Green = FMath::Max(0.0f, 1.0f - AutumnStart);
		Gold = FMath::Clamp(AutumnStart - AutumnCrimson * 0.55f, 0.0f, 1.0f) * (1.0f - LeafDrop);
		Crimson = FMath::Clamp(AutumnCrimson, 0.0f, 1.0f) * (1.0f - LeafDrop);
		Bare = FMath::Clamp(1.0f - (Green + Gold + Crimson), 0.0f, 1.0f);
	}

	const float WeightSum = FMath::Max(0.001f, Green + Gold + Crimson + Bare);
	State.FoliageGreenWeight = Green / WeightSum;
	State.FoliageGoldWeight = Gold / WeightSum;
	State.FoliageCrimsonWeight = Crimson / WeightSum;
	State.FoliageBareWeight = Bare / WeightSum;

	const FLinearColor GreenCol(0.24f, 0.54f, 0.19f, 1.0f);
	const FLinearColor GoldCol(0.84f, 0.62f, 0.14f, 1.0f);
	const FLinearColor CrimsonCol(0.68f, 0.19f, 0.12f, 1.0f);
	const FLinearColor BareCol(0.42f, 0.36f, 0.30f, 1.0f);
	State.FoliageTintColor =
		GreenCol * State.FoliageGreenWeight +
		GoldCol * State.FoliageGoldWeight +
		CrimsonCol * State.FoliageCrimsonWeight +
		BareCol * State.FoliageBareWeight;

	// Pollen peaks sharply in mid-to-late spring and dips during rainfall/frost.
	const float SpringPollenPeak = FMath::Exp(-0.5f * FMath::Square((static_cast<float>(Day) - 132.0f) / 28.0f));
	const float RagweedPeak = 0.55f * FMath::Exp(-0.5f * FMath::Square((static_cast<float>(Day) - 245.0f) / 20.0f));
	const float RainWash = FMath::Lerp(1.0f, 0.32f, FMath::Clamp(RainIntensity01, 0.0f, 1.0f));
	const float TempGate = FMath::GetMappedRangeValueClamped(FVector2D(4.0f, 16.0f), FVector2D(0.05f, 1.0f), AmbientTempC);
	State.PollenIndex = FMath::Clamp((SpringPollenPeak * 92.0f + RagweedPeak * 65.0f) * RainWash * TempGate, 0.0f, 100.0f);

	// Road ice risk spikes when meltwater or precipitation encounters freezing asphalt.
	const float FreezeFactor = FMath::GetMappedRangeValueClamped(FVector2D(2.0f, -2.5f), FVector2D(0.0f, 1.0f), AmbientTempC);
	const float MoistureFactor = FMath::Clamp(FMath::Max(RainIntensity01, FMath::Max(State.SnowDepthCm / 12.0f, State.WetnessFromMelt01)), 0.0f, 1.0f);
	State.RoadIceRisk01 = FMath::Clamp(FreezeFactor * MoistureFactor, 0.0f, 1.0f);

	return State;
}

float UCountyWildlifeAndSeasonsSubsystem::ComputeDailyGDD(float DailyLowC, float DailyHighC, float BaseTempC, float CapTempC)
{
	const float ClampedLow = FMath::Clamp(DailyLowC, BaseTempC, CapTempC);
	const float ClampedHigh = FMath::Clamp(FMath::Max(DailyLowC, DailyHighC), BaseTempC, CapTempC);
	return FMath::Max(0.0f, 0.5f * (ClampedLow + ClampedHigh) - BaseTempC);
}

// ============================================================================
// Pure Deterministic Wildlife Helpers
// ============================================================================

FCountyWildlifeSpeciesDef UCountyWildlifeAndSeasonsSubsystem::GetSpeciesDefinition(ECountyWildlifeSpecies Species)
{
	using namespace CountySeasonsInternal;
	switch (Species)
	{
	case ECountyWildlifeSpecies::Deer:
	{
		FCountyWildlifeSpeciesDef D = MakeSpecies(
			Species, TEXT("White-Tailed Deer"), TEXT("Odocoileus virginianus"),
			ECountyWildlifeClass::Mammal, ECountyWildlifeDiet::Herbivore,
			ECountyWildlifeHabitat::Forest, ECountyWildlifeHabitat::FarmlandEdge,
			2, 7, 72.0f, 1.8f, 15.5f, 55.0f, 28.0f,
			1.0f, 0.28f, 1.0f, 0.42f, 0.85f, false, 2, 0.22f);
		D.bHasRutSeason = true;
		D.RutStartDayOfYear = 290;
		D.RutEndDayOfYear = 335;
		return D;
	}
	case ECountyWildlifeSpecies::Elk:
	{
		FCountyWildlifeSpeciesDef D = MakeSpecies(
			Species, TEXT("Rocky Mountain Elk"), TEXT("Cervus canadensis"),
			ECountyWildlifeClass::Mammal, ECountyWildlifeDiet::Herbivore,
			ECountyWildlifeHabitat::RidgeLine, ECountyWildlifeHabitat::Meadow,
			4, 12, 240.0f, 1.9f, 16.0f, 70.0f, 36.0f,
			0.95f, 0.35f, 0.95f, 0.35f, 0.68f, false, 1, 0.52f);
		D.bHasRutSeason = true;
		D.RutStartDayOfYear = 250;
		D.RutEndDayOfYear = 295;
		D.bMigratesSeasonally = true;
		D.MigrationStartDayOfYear = 285;
		D.MigrationEndDayOfYear = 330;
		return D;
	}
	case ECountyWildlifeSpecies::RedFox:
		return MakeSpecies(
			Species, TEXT("Red Fox"), TEXT("Vulpes vulpes"),
			ECountyWildlifeClass::Mammal, ECountyWildlifeDiet::Carnivore,
			ECountyWildlifeHabitat::Meadow, ECountyWildlifeHabitat::SuburbanFringe,
			1, 2, 6.2f, 1.7f, 12.5f, 40.0f, 20.0f,
			0.82f, 0.25f, 0.9f, 0.72f, 0.32f, false, 1, 0.44f);
	case ECountyWildlifeSpecies::Rabbit:
		return MakeSpecies(
			Species, TEXT("Eastern Cottontail"), TEXT("Sylvilagus floridanus"),
			ECountyWildlifeClass::Mammal, ECountyWildlifeDiet::Herbivore,
			ECountyWildlifeHabitat::Meadow, ECountyWildlifeHabitat::SuburbanFringe,
			2, 6, 1.3f, 0.9f, 9.2f, 26.0f, 14.0f,
			0.9f, 0.4f, 0.92f, 0.5f, 0.28f, false, 4, 0.14f);
	case ECountyWildlifeSpecies::WildTurkey:
		return MakeSpecies(
			Species, TEXT("Wild Turkey"), TEXT("Meleagris gallopavo"),
			ECountyWildlifeClass::Bird, ECountyWildlifeDiet::Omnivore,
			ECountyWildlifeHabitat::Forest, ECountyWildlifeHabitat::FarmlandEdge,
			4, 11, 7.8f, 1.1f, 8.8f, 38.0f, 20.0f,
			0.88f, 0.78f, 0.65f, 0.08f, 0.35f, false, 1, 0.30f);
	case ECountyWildlifeSpecies::BaldEagle:
		return MakeSpecies(
			Species, TEXT("Bald Eagle"), TEXT("Haliaeetus leucocephalus"),
			ECountyWildlifeClass::Bird, ECountyWildlifeDiet::Piscivore,
			ECountyWildlifeHabitat::Lakefront, ECountyWildlifeHabitat::RiverStream,
			1, 2, 4.8f, 9.5f, 24.0f, 85.0f, 42.0f,
			0.75f, 0.95f, 0.72f, 0.05f, 0.02f, true, 0, 0.88f);
	case ECountyWildlifeSpecies::Hawk:
		return MakeSpecies(
			Species, TEXT("Red-Tailed Hawk"), TEXT("Buteo jamaicensis"),
			ECountyWildlifeClass::Bird, ECountyWildlifeDiet::Carnivore,
			ECountyWildlifeHabitat::RidgeLine, ECountyWildlifeHabitat::FarmlandEdge,
			1, 2, 1.2f, 8.0f, 21.0f, 70.0f, 30.0f,
			0.62f, 0.96f, 0.55f, 0.04f, 0.03f, true, 0, 0.56f);
	case ECountyWildlifeSpecies::MallardDuck:
	{
		FCountyWildlifeSpeciesDef D = MakeSpecies(
			Species, TEXT("Mallard Duck"), TEXT("Anas platyrhynchos"),
			ECountyWildlifeClass::Bird, ECountyWildlifeDiet::Omnivore,
			ECountyWildlifeHabitat::Wetland, ECountyWildlifeHabitat::Lakefront,
			4, 14, 1.1f, 1.4f, 18.0f, 36.0f, 18.0f,
			0.92f, 0.72f, 0.85f, 0.25f, 0.06f, false, 4, 0.20f);
		D.bMigratesSeasonally = true;
		D.MigrationStartDayOfYear = 260;
		D.MigrationEndDayOfYear = 320;
		return D;
	}
	case ECountyWildlifeSpecies::Coyote:
		return MakeSpecies(
			Species, TEXT("Coyote"), TEXT("Canis latrans"),
			ECountyWildlifeClass::Mammal, ECountyWildlifeDiet::Carnivore,
			ECountyWildlifeHabitat::RidgeLine, ECountyWildlifeHabitat::FarmlandEdge,
			2, 5, 16.5f, 2.2f, 14.5f, 52.0f, 26.0f,
			0.86f, 0.24f, 0.92f, 0.85f, 0.42f, false, 2, 0.46f);
	case ECountyWildlifeSpecies::BlackBear:
	{
		FCountyWildlifeSpeciesDef D = MakeSpecies(
			Species, TEXT("Black Bear"), TEXT("Ursus americanus"),
			ECountyWildlifeClass::Mammal, ECountyWildlifeDiet::Omnivore,
			ECountyWildlifeHabitat::Forest, ECountyWildlifeHabitat::RidgeLine,
			1, 3, 145.0f, 1.5f, 13.0f, 62.0f, 26.0f,
			0.88f, 0.48f, 0.92f, 0.52f, 0.38f, false, 1, 0.82f);
		D.bHibernatesInWinter = true;
		D.HibernationStartDayOfYear = 325;
		D.HibernationEndDayOfYear = 85;
		return D;
	}
	case ECountyWildlifeSpecies::Bass:
	{
		FCountyWildlifeSpeciesDef D = MakeSpecies(
			Species, TEXT("Largemouth Bass"), TEXT("Micropterus salmoides"),
			ECountyWildlifeClass::Fish, ECountyWildlifeDiet::Piscivore,
			ECountyWildlifeHabitat::Lakefront, ECountyWildlifeHabitat::Wetland,
			3, 10, 2.4f, 0.8f, 4.5f, 10.0f, 5.0f,
			0.95f, 0.55f, 0.92f, 0.32f, 0.0f, false, 5, 0.28f);
		D.MinLegalFishLengthCm = 30.5f;
		return D;
	}
	case ECountyWildlifeSpecies::Trout:
	default:
	{
		FCountyWildlifeSpeciesDef D = MakeSpecies(
			ECountyWildlifeSpecies::Trout, TEXT("Rainbow Trout"), TEXT("Oncorhynchus mykiss"),
			ECountyWildlifeClass::Fish, ECountyWildlifeDiet::Piscivore,
			ECountyWildlifeHabitat::RiverStream, ECountyWildlifeHabitat::Lakefront,
			4, 12, 1.9f, 0.95f, 5.2f, 12.0f, 6.0f,
			0.92f, 0.62f, 0.90f, 0.25f, 0.0f, false, 5, 0.36f);
		D.MinLegalFishLengthCm = 25.4f;
		return D;
	}
	}
}

FString UCountyWildlifeAndSeasonsSubsystem::GetSpeciesDisplayName(ECountyWildlifeSpecies Species)
{
	return GetSpeciesDefinition(Species).DisplayName;
}

FString UCountyWildlifeAndSeasonsSubsystem::GetRegionDisplayName(ECountySeasonRegion Region)
{
	switch (Region)
	{
	case ECountySeasonRegion::Civic: return TEXT("Civic Center");
	case ECountySeasonRegion::MainStreet: return TEXT("Main Street");
	case ECountySeasonRegion::Residential: return TEXT("Residential");
	case ECountySeasonRegion::Industrial: return TEXT("Industrial Park");
	case ECountySeasonRegion::Roadside: return TEXT("Roadside");
	case ECountySeasonRegion::RuralGateway: return TEXT("Rural Gateway");
	case ECountySeasonRegion::Lakefront: return TEXT("Lakefront");
	case ECountySeasonRegion::ForestRidge: return TEXT("Forest Ridge");
	default: return TEXT("County");
	}
}

FCountyWildlifeRoadCrossingRisk UCountyWildlifeAndSeasonsSubsystem::EvaluateRoadCrossingRisk(
	ECountyWildlifeSpecies Species,
	ECountySeasonRegion Region,
	float HourOfDay,
	int32 DayOfYear,
	float LatitudeDegrees,
	float NearestRoadDistanceMeters)
{
	FCountyWildlifeRoadCrossingRisk Risk;
	Risk.Species = Species;
	Risk.Region = Region;
	Risk.HourOfDay = CountySeasonsInternal::NormalizeHour(HourOfDay);
	Risk.DayOfYear = CountySeasonsInternal::WrapDayOfYear(DayOfYear);

	const FCountyWildlifeSpeciesDef Def = GetSpeciesDefinition(Species);
	if (Def.WildlifeClass == ECountyWildlifeClass::Fish || Def.BaseRoadCrossingRisk01 <= 0.04f)
	{
		Risk.RiskScore01 = 0.0f;
		Risk.RecommendedCautionKmh = 90.0f;
		Risk.AdvisoryText = TEXT("Minimal roadway crossing hazard.");
		return Risk;
	}

	const FCountySolarAlmanac Solar = EvaluateSolarAlmanac(Risk.DayOfYear, LatitudeDegrees);
	const float DawnWeight = CountySeasonsInternal::ComputeAngularWindowWeight(Risk.HourOfDay, Solar.SunriseHour, 1.85f);
	const float DuskWeight = CountySeasonsInternal::ComputeAngularWindowWeight(Risk.HourOfDay, Solar.SunsetHour, 1.85f);
	Risk.bInDawnWindow = DawnWeight > 0.25f;
	Risk.bInDuskWindow = DuskWeight > 0.25f;

	Risk.bInRutSeason = Def.bHasRutSeason && IsDayInRange(Risk.DayOfYear, Def.RutStartDayOfYear, Def.RutEndDayOfYear);

	const bool bIsNight = (Risk.HourOfDay < Solar.SunriseHour - 0.8f || Risk.HourOfDay > Solar.SunsetHour + 0.8f);
	const float TimeActivity = FMath::Max3(
		DawnWeight * Def.DawnActivityWeight,
		DuskWeight * Def.DuskActivityWeight,
		bIsNight ? (Def.NightActivityWeight * 0.72f) : (Def.DayActivityWeight * 0.45f));

	const float ProximityFactor = FMath::GetMappedRangeValueClamped(FVector2D(260.0f, 18.0f), FVector2D(0.18f, 1.0f), NearestRoadDistanceMeters);
	const float RutBoost = Risk.bInRutSeason ? 1.48f : 1.0f;
	const float RegionFactor =
		(Region == ECountySeasonRegion::RuralGateway || Region == ECountySeasonRegion::ForestRidge) ? 1.15f :
		((Region == ECountySeasonRegion::Lakefront) ? 0.92f :
		((Region == ECountySeasonRegion::Civic || Region == ECountySeasonRegion::MainStreet) ? 0.35f : 0.75f));

	Risk.RiskScore01 = FMath::Clamp(Def.BaseRoadCrossingRisk01 * TimeActivity * ProximityFactor * RutBoost * RegionFactor, 0.0f, 1.0f);
	Risk.RecommendedCautionKmh = FMath::Lerp(88.0f, 36.0f, Risk.RiskScore01);

	if (Risk.RiskScore01 >= 0.70f)
	{
		Risk.AdvisoryText = Risk.bInRutSeason
			? TEXT("HIGH RISK: Peak rut & crepuscular wildlife crossing window. Reduce speed immediately.")
			: TEXT("HIGH RISK: Active dawn/dusk wildlife crossing near roadway.");
	}
	else if (Risk.RiskScore01 >= 0.38f)
	{
		Risk.AdvisoryText = TEXT("MODERATE RISK: Watch shoulders and tree lines for wildlife.");
	}
	else
	{
		Risk.AdvisoryText = TEXT("LOW RISK: Routine wildlife presence.");
	}
	return Risk;
}

bool UCountyWildlifeAndSeasonsSubsystem::TriggerHerdSpook(
	FCountyHerdGroup& Herd,
	const FVector& ThreatLocation,
	float ThreatLoudness01,
	float DistanceMeters)
{
	if (Herd.bIsHibernating)
	{
		return false;
	}
	const FCountyWildlifeSpeciesDef Def = GetSpeciesDefinition(Herd.Species);
	const float LoudScale = FMath::Lerp(0.7f, 1.55f, FMath::Clamp(ThreatLoudness01, 0.0f, 1.0f));
	const float EffectiveSpookRadius = Def.SpookRadiusMeters * LoudScale;
	const float EffectiveAlertRadius = Def.AlertRadiusMeters * LoudScale;

	if (DistanceMeters > EffectiveAlertRadius)
	{
		return false;
	}

	Herd.LastThreatLocation = ThreatLocation;
	if (DistanceMeters <= EffectiveSpookRadius)
	{
		Herd.BehaviorState = ECountyHerdBehaviorState::SpookedFleeing;
		Herd.StateElapsedSeconds = 0.0f;
		Herd.SpookCooldownSeconds = FMath::Lerp(14.0f, 32.0f, FMath::Clamp(ThreatLoudness01, 0.0f, 1.0f));
		Herd.SpeedMps = Def.FleeSpeedMps;
		Herd.Stress01 = FMath::Clamp(Herd.Stress01 + 0.58f * LoudScale, 0.0f, 1.0f);

		// Compute flee direction directly away from threat.
		FVector Away = (Herd.CenterLocation - ThreatLocation).GetSafeNormal2D();
		if (Away.IsNearlyZero())
		{
			Away = FVector(1.0f, 0.0f, 0.0f);
		}
		Herd.HeadingDeg = FMath::RadiansToDegrees(FMath::Atan2(Away.Y, Away.X));
		Herd.TargetLocation = Herd.CenterLocation + Away * (Def.FleeSpeedMps * 12.0f * CountySeasonsInternal::MetersToCm);

		for (FCountyHerdMember& Member : Herd.Members)
		{
			Member.Alertness01 = 1.0f;
		}
		return true;
	}

	// Between alert and spook radius: freeze and orient alertly toward threat.
	if (Herd.BehaviorState != ECountyHerdBehaviorState::SpookedFleeing)
	{
		Herd.BehaviorState = ECountyHerdBehaviorState::Alert;
		Herd.StateElapsedSeconds = 0.0f;
		Herd.SpeedMps = 0.0f;
		Herd.Stress01 = FMath::Clamp(Herd.Stress01 + 0.2f * LoudScale, 0.0f, 1.0f);
		const FVector ToThreat = (ThreatLocation - Herd.CenterLocation).GetSafeNormal2D();
		if (!ToThreat.IsNearlyZero())
		{
			Herd.HeadingDeg = FMath::RadiansToDegrees(FMath::Atan2(ToThreat.Y, ToThreat.X));
		}
		for (FCountyHerdMember& Member : Herd.Members)
		{
			Member.Alertness01 = FMath::Max(Member.Alertness01, 0.72f);
		}
	}
	return false;
}

void UCountyWildlifeAndSeasonsSubsystem::StepHerdBehavior(
	FCountyHerdGroup& Herd,
	float HourOfDay,
	int32 DayOfYear,
	float LatitudeDegrees,
	float AmbientTempC,
	float DeltaSeconds,
	const FVector& WaterLocation,
	const FVector& ShelterLocation,
	const FVector& ForageLocation,
	FRandomStream& Rng)
{
	const float Dt = FMath::Max(0.0f, DeltaSeconds);
	if (Dt <= 0.0f)
	{
		return;
	}

	const FCountyWildlifeSpeciesDef Def = GetSpeciesDefinition(Herd.Species);
	const int32 Day = CountySeasonsInternal::WrapDayOfYear(DayOfYear);
	const float Hour = CountySeasonsInternal::NormalizeHour(HourOfDay);

	// Winter hibernation check (e.g. Black Bear).
	Herd.bIsHibernating = Def.bHibernatesInWinter && IsDayInRange(Day, Def.HibernationStartDayOfYear, Def.HibernationEndDayOfYear) && AmbientTempC < 4.0f;
	if (Herd.bIsHibernating)
	{
		Herd.BehaviorState = ECountyHerdBehaviorState::Bedding;
		Herd.SpeedMps = 0.0f;
		Herd.Stress01 = FMath::Max(0.0f, Herd.Stress01 - 0.1f * Dt);
		return;
	}

	// Update seasonal rut and migration indices.
	Herd.RutIntensity01 = (Def.bHasRutSeason && IsDayInRange(Day, Def.RutStartDayOfYear, Def.RutEndDayOfYear))
		? 0.85f
		: 0.0f;
	if (Def.bMigratesSeasonally && IsDayInRange(Day, Def.MigrationStartDayOfYear, Def.MigrationEndDayOfYear))
	{
		Herd.MigrationProgress01 = FMath::Clamp(Herd.MigrationProgress01 + Dt * 0.0005f, 0.0f, 1.0f);
	}
	else if (!Def.bMigratesSeasonally)
	{
		Herd.MigrationProgress01 = 0.0f;
	}

	Herd.StateElapsedSeconds += Dt;

	// Spook flee cooldown and stamina consumption.
	if (Herd.BehaviorState == ECountyHerdBehaviorState::SpookedFleeing)
	{
		Herd.SpookCooldownSeconds -= Dt;
		const FVector ToTarget = (Herd.TargetLocation - Herd.CenterLocation).GetSafeNormal2D();
		Herd.CenterLocation += ToTarget * (Herd.SpeedMps * Dt * CountySeasonsInternal::MetersToCm);
		for (FCountyHerdMember& Member : Herd.Members)
		{
			Member.Stamina = FMath::Clamp(Member.Stamina - 2.6f * Dt, 10.0f, 100.0f);
		}
		if (Herd.SpookCooldownSeconds <= 0.0f)
		{
			Herd.BehaviorState = ECountyHerdBehaviorState::Alert;
			Herd.StateElapsedSeconds = 0.0f;
			Herd.SpeedMps = 0.0f;
		}
		return;
	}

	// Passive recovery and physiological drives.
	Herd.Stress01 = FMath::Max(0.0f, Herd.Stress01 - 0.025f * Dt);
	Herd.Hunger = FMath::Clamp(Herd.Hunger + ((Herd.BehaviorState == ECountyHerdBehaviorState::Grazing || Herd.BehaviorState == ECountyHerdBehaviorState::Foraging) ? -0.35f : 0.14f) * Dt, 0.0f, 100.0f);
	Herd.Thirst = FMath::Clamp(Herd.Thirst + ((Herd.BehaviorState == ECountyHerdBehaviorState::Drinking) ? -0.65f : 0.16f) * Dt, 0.0f, 100.0f);
	for (FCountyHerdMember& Member : Herd.Members)
	{
		Member.Stamina = FMath::Clamp(Member.Stamina + 1.4f * Dt, 0.0f, 100.0f);
		Member.Alertness01 = FMath::Max(0.0f, Member.Alertness01 - 0.04f * Dt);
	}

	// Fish remain swimming continuously inside aquatic habitat bounds.
	if (Def.WildlifeClass == ECountyWildlifeClass::Fish)
	{
		Herd.BehaviorState = ECountyHerdBehaviorState::Swimming;
		Herd.SpeedMps = Def.WalkSpeedMps;
		Herd.HeadingDeg = FMath::Fmod(Herd.HeadingDeg + Rng.FRandRange(-12.0f, 12.0f) * Dt, 360.0f);
		const float Rad = FMath::DegreesToRadians(Herd.HeadingDeg);
		Herd.CenterLocation += FVector(FMath::Cos(Rad), FMath::Sin(Rad), 0.0f) * (Herd.SpeedMps * Dt * CountySeasonsInternal::MetersToCm);
		return;
	}

	// Choose next behavioral phase from needs, time of day, and seasonal cycles.
	const FCountySolarAlmanac Solar = EvaluateSolarAlmanac(Day, LatitudeDegrees);
	const bool bCrepuscular =
		CountySeasonsInternal::ComputeAngularWindowWeight(Hour, Solar.SunriseHour, 1.8f) > 0.25f ||
		CountySeasonsInternal::ComputeAngularWindowWeight(Hour, Solar.SunsetHour, 1.8f) > 0.25f;

	if (Herd.StateElapsedSeconds >= 24.0f || Herd.BehaviorState == ECountyHerdBehaviorState::Alert)
	{
		if (Herd.BehaviorState == ECountyHerdBehaviorState::Alert && Herd.StateElapsedSeconds < 8.0f)
		{
			return;
		}

		Herd.StateElapsedSeconds = 0.0f;
		if (Herd.Thirst >= 62.0f)
		{
			Herd.BehaviorState = ECountyHerdBehaviorState::Drinking;
			Herd.TargetLocation = WaterLocation;
			Herd.SpeedMps = Def.WalkSpeedMps;
		}
		else if (Def.bMigratesSeasonally && IsDayInRange(Day, Def.MigrationStartDayOfYear, Def.MigrationEndDayOfYear) && Rng.FRand() < 0.45f)
		{
			Herd.BehaviorState = ECountyHerdBehaviorState::Migrating;
			Herd.TargetLocation = ForageLocation + FVector(0.0f, -18000.0f, 0.0f);
			Herd.SpeedMps = Def.WalkSpeedMps * 1.45f;
		}
		else if (Herd.RutIntensity01 > 0.5f && Rng.FRand() < 0.35f)
		{
			Herd.BehaviorState = ECountyHerdBehaviorState::Rutting;
			Herd.TargetLocation = ForageLocation + FVector(Rng.FRandRange(-4000.0f, 4000.0f), Rng.FRandRange(-4000.0f, 4000.0f), 0.0f);
			Herd.SpeedMps = Def.WalkSpeedMps * 1.65f;
		}
		else if (Herd.Hunger >= 52.0f || bCrepuscular)
		{
			Herd.BehaviorState = (Def.Diet == ECountyWildlifeDiet::Carnivore || Def.Diet == ECountyWildlifeDiet::Piscivore)
				? ECountyHerdBehaviorState::Hunting
				: ((Def.Diet == ECountyWildlifeDiet::Omnivore) ? ECountyHerdBehaviorState::Foraging : ECountyHerdBehaviorState::Grazing);
			Herd.TargetLocation = ForageLocation;
			Herd.SpeedMps = Def.WalkSpeedMps * (Herd.BehaviorState == ECountyHerdBehaviorState::Hunting ? 1.4f : 0.7f);
		}
		else
		{
			Herd.BehaviorState = ECountyHerdBehaviorState::Bedding;
			Herd.TargetLocation = ShelterLocation;
			Herd.SpeedMps = (FVector::Dist2D(Herd.CenterLocation, ShelterLocation) > 1500.0f) ? Def.WalkSpeedMps : 0.0f;
		}
	}

	// Move group gently toward target anchor.
	if (Herd.SpeedMps > 0.05f)
	{
		const FVector Delta = Herd.TargetLocation - Herd.CenterLocation;
		const float DistCm = Delta.Size2D();
		if (DistCm > 250.0f)
		{
			const FVector Dir = Delta.GetSafeNormal2D();
			Herd.HeadingDeg = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X));
			const float StepCm = FMath::Min(DistCm, Herd.SpeedMps * Dt * CountySeasonsInternal::MetersToCm);
			Herd.CenterLocation += Dir * StepCm;
		}
	}

	const FCountyWildlifeRoadCrossingRisk Risk = EvaluateRoadCrossingRisk(Herd.Species, Herd.Region, Hour, Day, LatitudeDegrees, Herd.NearestRoadDistanceMeters);
	Herd.ActiveRoadCrossingRisk01 = Risk.RiskScore01;
}

FCountyPredatorPreyBalance UCountyWildlifeAndSeasonsSubsystem::EvaluatePredatorPreyBalance(const TArray<FCountyHerdGroup>& Herds)
{
	FCountyPredatorPreyBalance Balance;
	for (const FCountyHerdGroup& Herd : Herds)
	{
		const FCountyWildlifeSpeciesDef Def = GetSpeciesDefinition(Herd.Species);
		const int32 Count = Herd.Members.Num();
		if (Def.WildlifeClass == ECountyWildlifeClass::Fish)
		{
			Balance.TotalFish += Count;
		}
		else if (Def.WildlifeClass == ECountyWildlifeClass::Bird)
		{
			Balance.TotalBirds += Count;
		}

		switch (Def.Diet)
		{
		case ECountyWildlifeDiet::Herbivore:
			Balance.TotalHerbivores += Count;
			break;
		case ECountyWildlifeDiet::Carnivore:
			Balance.TotalCarnivores += Count;
			break;
		case ECountyWildlifeDiet::Omnivore:
			Balance.TotalOmnivores += Count;
			break;
		case ECountyWildlifeDiet::Piscivore:
		default:
			break;
		}
	}

	const float EffectivePrey = FMath::Max(1.0f, static_cast<float>(Balance.TotalHerbivores + Balance.TotalBirds));
	Balance.PredatorToPreyRatio = static_cast<float>(Balance.TotalCarnivores) / EffectivePrey;

	// Ideal county balance sits around 0.10 .. 0.25 carnivores per terrestrial prey unit.
	if (Balance.TotalHerbivores > 0 && Balance.PredatorToPreyRatio < 0.08f)
	{
		Balance.OvergrazingRisk01 = FMath::GetMappedRangeValueClamped(FVector2D(0.08f, 0.0f), FVector2D(0.15f, 0.90f), Balance.PredatorToPreyRatio);
	}
	if (Balance.PredatorToPreyRatio > 0.28f)
	{
		Balance.PredatorStarvationRisk01 = FMath::GetMappedRangeValueClamped(FVector2D(0.28f, 0.70f), FVector2D(0.15f, 0.95f), Balance.PredatorToPreyRatio);
	}

	const float Penalty = (Balance.OvergrazingRisk01 + Balance.PredatorStarvationRisk01) * 55.0f;
	Balance.EcosystemHealth01To100 = FMath::Clamp(100.0f - Penalty, 10.0f, 100.0f);

	if (Balance.EcosystemHealth01To100 >= 80.0f)
	{
		Balance.StatusLabel = TEXT("Balanced");
	}
	else if (Balance.OvergrazingRisk01 > Balance.PredatorStarvationRisk01)
	{
		Balance.StatusLabel = TEXT("Prey Surplus / Overgrazing Risk");
	}
	else
	{
		Balance.StatusLabel = TEXT("Predator Pressure / Prey Scarcity");
	}
	return Balance;
}

FCountyHuntingPermissionResult UCountyWildlifeAndSeasonsSubsystem::CheckHuntingOrFishingPermission(
	const FCountyWildlifeZoneRule& Rule,
	ECountyWildlifeSpecies Species,
	int32 DayOfYear,
	int32 AlreadyHarvestedToday,
	bool bHasValidLicense,
	float FishLengthCm)
{
	FCountyHuntingPermissionResult Result;
	Result.ZoneId = Rule.ZoneId;
	Result.bLicenseValid = (!Rule.bRequiresLicense || bHasValidLicense);

	const FCountyWildlifeSpeciesDef Def = GetSpeciesDefinition(Species);
	if (Def.bIsProtectedSpecies)
	{
		Result.Reason = TEXT("Species is federally protected; harvest prohibited.");
		return Result;
	}

	if (Rule.ZoneType == ECountyHuntingZoneType::ProhibitedUrban ||
		Rule.ZoneType == ECountyHuntingZoneType::WildlifeSanctuary ||
		Rule.ZoneType == ECountyHuntingZoneType::ClosedSeason)
	{
		Result.Reason = TEXT("Harvest is prohibited in this zone.");
		return Result;
	}

	if (Rule.PermittedSpecies.Num() > 0 && !Rule.PermittedSpecies.Contains(Species))
	{
		Result.Reason = TEXT("Species is not permitted in this regulation zone.");
		return Result;
	}

	Result.bSeasonOpen = IsDayInRange(DayOfYear, Rule.OpenSeasonStartDay, Rule.OpenSeasonEndDay);
	if (!Result.bSeasonOpen)
	{
		Result.Reason = TEXT("Season is currently closed for this zone.");
		return Result;
	}

	if (!Result.bLicenseValid)
	{
		Result.Reason = TEXT("Valid county hunting or fishing license required.");
		return Result;
	}

	if (Rule.bCatchAndReleaseOnly && Def.WildlifeClass == ECountyWildlifeClass::Fish)
	{
		Result.bPermitted = true;
		Result.RemainingDailyBag = 0;
		Result.Reason = TEXT("Catch-and-release permitted (no retention).");
		return Result;
	}

	if (Def.WildlifeClass == ECountyWildlifeClass::Fish && Rule.MinimumFishLengthCm > 0.0f && FishLengthCm < Rule.MinimumFishLengthCm)
	{
		Result.Reason = FString::Printf(TEXT("Fish below minimum keep length (%.1f cm)."), Rule.MinimumFishLengthCm);
		return Result;
	}

	const int32 EffectiveLimit = FMath::Min(Rule.DailyBagLimit, Def.DailyBagLimit);
	Result.RemainingDailyBag = FMath::Max(0, EffectiveLimit - AlreadyHarvestedToday);
	if (Result.RemainingDailyBag <= 0)
	{
		Result.Reason = TEXT("Daily bag limit reached for this species.");
		return Result;
	}

	Result.bPermitted = true;
	Result.Reason = (Rule.ZoneType == ECountyHuntingZoneType::BowOnlyHunting)
		? TEXT("Permitted (Bow-Only equipment required).")
		: TEXT("Permitted under active county regulations.");
	return Result;
}

// ============================================================================
// World Subsystem Runtime Control & Queries
// ============================================================================

void UCountyWildlifeAndSeasonsSubsystem::InitializeWorldEcosystem(int32 Seed, float LatitudeDegrees, int32 StartDayOfYear)
{
	WorldSeed = Seed;
	Rng.Initialize(Seed);

	LastSimHour = 7.5f;
	WeatherTempOffsetC = 0.0f;
	DaysSinceRain = 1.5f;
	CurrentSnowDepthCm = 0.0f;
	CumulativeAnnualGDD = 0.0f;
	CumulativeChillHours = 0.0f;
	NextHerdId = 1;
	NextMemberId = 1;
	NextSightingId = 1;

	Herds.Reset();
	ZoneRules.Reset();
	SightingJournal.Reset();
	DiscoveredSpecies.Reset();
	HarvestedTodayBySpecies.Reset();

	CalendarState = ComputeSeasonCalendar(StartDayOfYear, 1, LatitudeDegrees);
	RefreshAlmanacOutputs(LastSimHour, 0.0f, 2.5f, 0.55f);
	SeedWildlifeHerds();
	SeedZoneRules();

	bInitialized = true;
}

void UCountyWildlifeAndSeasonsSubsystem::RefreshAlmanacOutputs(float HourOfDay, float PrecipitationMmPerHour, float WindSpeedMps, float Humidity01)
{
	SolarAlmanac = EvaluateSolarAlmanac(CalendarState.DayOfYear, CalendarState.LatitudeDegrees, CalendarState.YearIndex);
	CurrentTemperature = EvaluateTemperature(CalendarState.DayOfYear, HourOfDay, CalendarState.LatitudeDegrees, WeatherTempOffsetC, WindSpeedMps, Humidity01);

	const float Rain01 = FMath::Clamp(PrecipitationMmPerHour / 8.0f, 0.0f, 1.0f);
	float SnowRate = 0.0f;
	float MeltRate = 0.0f;
	const float SolarIntensity = (HourOfDay >= SolarAlmanac.SunriseHour && HourOfDay <= SolarAlmanac.SunsetHour)
		? FMath::Sin(PI * (HourOfDay - SolarAlmanac.SunriseHour) / FMath::Max(1.0f, SolarAlmanac.DayLengthHours))
		: 0.0f;
	StepSnowDepth(CurrentSnowDepthCm, CurrentTemperature.AmbientTempC, PrecipitationMmPerHour, SolarIntensity, WindSpeedMps, 0.0f, SnowRate, MeltRate);
	CurrentSurfaceState = EvaluateFoliageAndPollen(CalendarState.DayOfYear, CurrentTemperature.AmbientTempC, Rain01, CurrentSnowDepthCm, SnowRate, MeltRate);

	CurrentGDD.DailyGDD = ComputeDailyGDD(CurrentTemperature.DailyLowC, CurrentTemperature.DailyHighC, 10.0f, 30.0f);
	CurrentGDD.CumulativeAnnualGDD = CumulativeAnnualGDD;
	CurrentGDD.CumulativeChillHours = CumulativeChillHours;
	CurrentGDD.bSafePlantingWindow = (CurrentTemperature.DailyLowC >= 3.5f && CurrentSnowDepthCm <= 0.2f);
	CurrentGDD.FrostCropDamageRisk01 = CurrentTemperature.FrostRisk01;
	CurrentGDD.IrrigationDemand01 = FMath::Clamp((DaysSinceRain / 8.0f) * FMath::GetMappedRangeValueClamped(FVector2D(10.0f, 34.0f), FVector2D(0.2f, 1.0f), CurrentTemperature.DailyHighC), 0.0f, 1.0f);
	CurrentGDD.HarvestBonusMultiplier = FMath::GetMappedRangeValueClamped(FVector2D(400.0f, 1600.0f), FVector2D(0.95f, 1.25f), CumulativeAnnualGDD);

	ActiveAlerts = EvaluateWeatherAlerts(CurrentTemperature, SnowRate, CurrentSnowDepthCm, CurrentSurfaceState.PollenIndex, DaysSinceRain);
}

void UCountyWildlifeAndSeasonsSubsystem::AdvanceDayRollover(float WindSpeedMps, float Humidity01)
{
	int32 NextDay = CalendarState.DayOfYear + 1;
	int32 NextYear = CalendarState.YearIndex;
	if (NextDay > 365)
	{
		NextDay = 1;
		NextYear++;
		CumulativeAnnualGDD = 0.0f;
		CumulativeChillHours = 0.0f;
	}
	CalendarState = ComputeSeasonCalendar(NextDay, NextYear, CalendarState.LatitudeDegrees);
	const FCountyTemperatureSample DayTemp = EvaluateTemperature(NextDay, 14.0f, CalendarState.LatitudeDegrees, WeatherTempOffsetC, WindSpeedMps, Humidity01);
	CumulativeAnnualGDD += ComputeDailyGDD(DayTemp.DailyLowC, DayTemp.DailyHighC, 10.0f, 30.0f);
	HarvestedTodayBySpecies.Reset();
}

void UCountyWildlifeAndSeasonsSubsystem::AdvanceSeasonsAndWildlife(
	float DeltaSeconds,
	float SimHour,
	float PrecipitationMmPerHour,
	float WindSpeedMps,
	float Humidity01,
	const FVector& ObserverLocation,
	bool bObserverLoudVehicle)
{
	if (!bInitialized)
	{
		InitializeWorldEcosystem(WorldSeed, CalendarState.LatitudeDegrees, CalendarState.DayOfYear);
	}

	const float Dt = FMath::Clamp(DeltaSeconds, 0.0f, 60.0f);
	if (Dt <= 0.0f)
	{
		return;
	}

	const float NewHour = CountySeasonsInternal::NormalizeHour(SimHour);
	if (NewHour < LastSimHour && (LastSimHour - NewHour) > 12.0f)
	{
		AdvanceDayRollover(WindSpeedMps, Humidity01);
	}
	LastSimHour = NewHour;

	const float DeltaHours = Dt / 3600.0f;
	if (PrecipitationMmPerHour >= 0.5f)
	{
		DaysSinceRain = 0.0f;
	}
	else
	{
		DaysSinceRain += DeltaHours / 24.0f;
	}

	// Accumulate orchard chill hours when temperature sits inside 0..7.2C.
	CurrentTemperature = EvaluateTemperature(CalendarState.DayOfYear, LastSimHour, CalendarState.LatitudeDegrees, WeatherTempOffsetC, WindSpeedMps, Humidity01);
	if (CurrentTemperature.AmbientTempC >= 0.0f && CurrentTemperature.AmbientTempC <= 7.2f)
	{
		CumulativeChillHours += DeltaHours;
	}

	SolarAlmanac = EvaluateSolarAlmanac(CalendarState.DayOfYear, CalendarState.LatitudeDegrees, CalendarState.YearIndex);
	const float SolarIntensity = (LastSimHour >= SolarAlmanac.SunriseHour && LastSimHour <= SolarAlmanac.SunsetHour)
		? FMath::Sin(PI * (LastSimHour - SolarAlmanac.SunriseHour) / FMath::Max(1.0f, SolarAlmanac.DayLengthHours))
		: 0.0f;

	float SnowRate = 0.0f;
	float MeltRate = 0.0f;
	CurrentSnowDepthCm = StepSnowDepth(CurrentSnowDepthCm, CurrentTemperature.AmbientTempC, PrecipitationMmPerHour, SolarIntensity, WindSpeedMps, DeltaHours, SnowRate, MeltRate);
	CurrentSurfaceState = EvaluateFoliageAndPollen(CalendarState.DayOfYear, CurrentTemperature.AmbientTempC, FMath::Clamp(PrecipitationMmPerHour / 8.0f, 0.0f, 1.0f), CurrentSnowDepthCm, SnowRate, MeltRate);

	CurrentGDD.DailyGDD = ComputeDailyGDD(CurrentTemperature.DailyLowC, CurrentTemperature.DailyHighC, 10.0f, 30.0f);
	CurrentGDD.CumulativeAnnualGDD = CumulativeAnnualGDD;
	CurrentGDD.CumulativeChillHours = CumulativeChillHours;
	CurrentGDD.bSafePlantingWindow = (CurrentTemperature.DailyLowC >= 3.5f && CurrentSnowDepthCm <= 0.2f);
	CurrentGDD.FrostCropDamageRisk01 = CurrentTemperature.FrostRisk01;
	CurrentGDD.IrrigationDemand01 = FMath::Clamp((DaysSinceRain / 8.0f) * FMath::GetMappedRangeValueClamped(FVector2D(10.0f, 34.0f), FVector2D(0.2f, 1.0f), CurrentTemperature.DailyHighC), 0.0f, 1.0f);
	CurrentGDD.HarvestBonusMultiplier = FMath::GetMappedRangeValueClamped(FVector2D(400.0f, 1600.0f), FVector2D(0.95f, 1.25f), CumulativeAnnualGDD);

	ActiveAlerts = EvaluateWeatherAlerts(CurrentTemperature, SnowRate, CurrentSnowDepthCm, CurrentSurfaceState.PollenIndex, DaysSinceRain);

	const FVector LakeWater = GetRegionAnchorLocation(ECountySeasonRegion::Lakefront);
	const float ObserverLoudness = bObserverLoudVehicle ? 0.92f : 0.42f;

	for (FCountyHerdGroup& Herd : Herds)
	{
		const float DistMeters = FVector::Dist2D(Herd.CenterLocation, ObserverLocation) * CountySeasonsInternal::CmToMeters;
		if (!ObserverLocation.IsZero())
		{
			TriggerHerdSpook(Herd, ObserverLocation, ObserverLoudness, DistMeters);
		}
		const FVector Anchor = GetRegionAnchorLocation(Herd.Region);
		StepHerdBehavior(
			Herd,
			LastSimHour,
			CalendarState.DayOfYear,
			CalendarState.LatitudeDegrees,
			CurrentTemperature.AmbientTempC,
			Dt,
			LakeWater,
			Anchor + FVector(3200.0f, 2400.0f, 0.0f),
			Anchor + FVector(-2600.0f, -1800.0f, 0.0f),
			Rng);
	}
}

void UCountyWildlifeAndSeasonsSubsystem::SetDayOfYear(int32 NewDayOfYear, int32 NewYearIndex)
{
	CalendarState = ComputeSeasonCalendar(NewDayOfYear, NewYearIndex, CalendarState.LatitudeDegrees);
	RefreshAlmanacOutputs(LastSimHour, 0.0f, 2.5f, 0.55f);
}

void UCountyWildlifeAndSeasonsSubsystem::SetLatitudeDegrees(float NewLatitudeDegrees)
{
	CalendarState = ComputeSeasonCalendar(CalendarState.DayOfYear, CalendarState.YearIndex, NewLatitudeDegrees);
	RefreshAlmanacOutputs(LastSimHour, 0.0f, 2.5f, 0.55f);
}

void UCountyWildlifeAndSeasonsSubsystem::SetSnowDepthCm(float NewSnowDepthCm)
{
	CurrentSnowDepthCm = FMath::Clamp(NewSnowDepthCm, 0.0f, 180.0f);
	RefreshAlmanacOutputs(LastSimHour, 0.0f, 2.5f, 0.55f);
}

void UCountyWildlifeAndSeasonsSubsystem::SetWeatherTemperatureOffsetC(float NewOffsetC)
{
	WeatherTempOffsetC = FMath::Clamp(NewOffsetC, -25.0f, 25.0f);
	RefreshAlmanacOutputs(LastSimHour, 0.0f, 2.5f, 0.55f);
}

FCountyAlmanacReport UCountyWildlifeAndSeasonsSubsystem::GetAlmanacReport(float HourOfDay) const
{
	FCountyAlmanacReport Report;
	Report.Calendar = CalendarState;
	Report.Solar = EvaluateSolarAlmanac(CalendarState.DayOfYear, CalendarState.LatitudeDegrees, CalendarState.YearIndex);
	Report.Temperature = EvaluateTemperature(CalendarState.DayOfYear, HourOfDay, CalendarState.LatitudeDegrees, WeatherTempOffsetC, 2.5f, 0.55f);
	Report.Surface = CurrentSurfaceState;
	Report.Farming = CurrentGDD;
	Report.ActiveAlerts = ActiveAlerts;

	const float H = CountySeasonsInternal::NormalizeHour(HourOfDay);
	if (FMath::Abs(H - Report.Solar.SunriseHour) <= 0.8f)
	{
		Report.DaylightPhaseLabel = TEXT("Dawn / Sunrise");
	}
	else if (FMath::Abs(H - Report.Solar.SunsetHour) <= 0.8f)
	{
		Report.DaylightPhaseLabel = TEXT("Dusk / Sunset");
	}
	else if (H > Report.Solar.SunriseHour && H < Report.Solar.SunsetHour)
	{
		Report.DaylightPhaseLabel = TEXT("Daylight");
	}
	else
	{
		Report.DaylightPhaseLabel = TEXT("Night");
	}

	if (CurrentGDD.FrostCropDamageRisk01 >= 0.5f)
	{
		Report.FarmingAdvisory = TEXT("Protect tender seedlings from frost damage tonight.");
	}
	else if (CurrentGDD.bSafePlantingWindow)
	{
		Report.FarmingAdvisory = TEXT("Soil window favorable for planting and GDD accumulation.");
	}
	else
	{
		Report.FarmingAdvisory = TEXT("Dormant season; accumulate orchard chill hours.");
	}

	const FCountyWildlifeRoadCrossingRisk TopRisk = GetHighestRoadCrossingRisk(HourOfDay);
	Report.WildlifeAdvisory = TopRisk.AdvisoryText;
	return Report;
}

int32 UCountyWildlifeAndSeasonsSubsystem::SpookHerdsNearLocation(const FVector& ThreatLocation, float ThreatLoudness01)
{
	int32 SpookedCount = 0;
	for (FCountyHerdGroup& Herd : Herds)
	{
		const float DistMeters = FVector::Dist2D(Herd.CenterLocation, ThreatLocation) * CountySeasonsInternal::CmToMeters;
		if (TriggerHerdSpook(Herd, ThreatLocation, ThreatLoudness01, DistMeters))
		{
			SpookedCount++;
		}
	}
	return SpookedCount;
}

int32 UCountyWildlifeAndSeasonsSubsystem::RecordWildlifeSighting(int32 HerdId, float PhotoQuality01, const FString& Notes)
{
	const int32 Idx = FindHerdIndex(HerdId);
	if (Idx == INDEX_NONE)
	{
		return INDEX_NONE;
	}
	const FCountyHerdGroup& Herd = Herds[Idx];
	const FCountyWildlifeSpeciesDef Def = GetSpeciesDefinition(Herd.Species);
	const bool bFirst = !DiscoveredSpecies.Contains(Herd.Species);
	DiscoveredSpecies.Add(Herd.Species);

	FCountyWildlifeSightingEntry Entry;
	Entry.SightingId = NextSightingId++;
	Entry.Species = Herd.Species;
	Entry.HerdId = HerdId;
	Entry.Region = Herd.Region;
	Entry.DayOfYear = CalendarState.DayOfYear;
	Entry.HourOfDay = LastSimHour;
	Entry.Season = CalendarState.Season;
	Entry.CountObserved = FMath::Max(1, Herd.Members.Num());
	Entry.ObservedBehavior = Herd.BehaviorState;
	Entry.WorldLocation = Herd.CenterLocation;
	Entry.PhotoQuality01 = FMath::Clamp(PhotoQuality01, 0.0f, 1.0f);
	Entry.RarityScore = Def.RarityScore;
	Entry.bFirstDiscovery = bFirst;
	Entry.Notes = Notes;

	SightingJournal.Add(Entry);
	return Entry.SightingId;
}

FCountyWildlifeRoadCrossingRisk UCountyWildlifeAndSeasonsSubsystem::GetHighestRoadCrossingRisk(float HourOfDay) const
{
	FCountyWildlifeRoadCrossingRisk Best;
	Best.RiskScore01 = 0.0f;
	Best.AdvisoryText = TEXT("No active wildlife crossing hazards.");
	for (const FCountyHerdGroup& Herd : Herds)
	{
		const FCountyWildlifeRoadCrossingRisk Risk = EvaluateRoadCrossingRisk(
			Herd.Species,
			Herd.Region,
			HourOfDay,
			CalendarState.DayOfYear,
			CalendarState.LatitudeDegrees,
			Herd.NearestRoadDistanceMeters);
		if (Risk.RiskScore01 > Best.RiskScore01)
		{
			Best = Risk;
		}
	}
	return Best;
}

TArray<FCountyWildlifeRoadCrossingRisk> UCountyWildlifeAndSeasonsSubsystem::GetAllRoadCrossingRisks(float HourOfDay) const
{
	TArray<FCountyWildlifeRoadCrossingRisk> Results;
	for (const FCountyHerdGroup& Herd : Herds)
	{
		const FCountyWildlifeSpeciesDef Def = GetSpeciesDefinition(Herd.Species);
		if (Def.WildlifeClass == ECountyWildlifeClass::Mammal)
		{
			Results.Add(EvaluateRoadCrossingRisk(Herd.Species, Herd.Region, HourOfDay, CalendarState.DayOfYear, CalendarState.LatitudeDegrees, Herd.NearestRoadDistanceMeters));
		}
	}
	return Results;
}

FCountyHuntingPermissionResult UCountyWildlifeAndSeasonsSubsystem::EvaluateZonePermissionAtLocation(
	const FVector& WorldLocation,
	ECountyWildlifeSpecies Species,
	bool bHasValidLicense,
	float FishLengthCm) const
{
	for (const FCountyWildlifeZoneRule& Rule : ZoneRules)
	{
		if (FVector::Dist2D(WorldLocation, Rule.CenterLocation) <= Rule.RadiusCm)
		{
			return CheckHuntingOrFishingPermission(Rule, Species, CalendarState.DayOfYear, GetHarvestedCountToday(Species), bHasValidLicense, FishLengthCm);
		}
	}

	FCountyHuntingPermissionResult Outside;
	Outside.Reason = TEXT("Outside designated hunting or fishing zone.");
	return Outside;
}

bool UCountyWildlifeAndSeasonsSubsystem::RegisterHarvest(
	ECountyWildlifeSpecies Species,
	int32 HerdId,
	bool bHasValidLicense,
	const FVector& WorldLocation,
	float FishLengthCm)
{
	const FCountyHuntingPermissionResult Check = EvaluateZonePermissionAtLocation(WorldLocation, Species, bHasValidLicense, FishLengthCm);
	if (!Check.bPermitted)
	{
		return false;
	}

	// Catch-and-release records success without removing a fish from the school.
	for (const FCountyWildlifeZoneRule& Rule : ZoneRules)
	{
		if (Rule.ZoneId == Check.ZoneId && Rule.bCatchAndReleaseOnly)
		{
			return true;
		}
	}

	int32& Count = HarvestedTodayBySpecies.FindOrAdd(Species);
	Count++;

	const int32 HerdIdx = FindHerdIndex(HerdId);
	if (HerdIdx != INDEX_NONE && Herds[HerdIdx].Species == Species && Herds[HerdIdx].Members.Num() > 0)
	{
		Herds[HerdIdx].Members.Pop();
	}
	return true;
}

FCountyPredatorPreyBalance UCountyWildlifeAndSeasonsSubsystem::GetPredatorPreyBalance() const
{
	return EvaluatePredatorPreyBalance(Herds);
}

bool UCountyWildlifeAndSeasonsSubsystem::GetHerdById(int32 HerdId, FCountyHerdGroup& OutHerd) const
{
	const int32 Idx = FindHerdIndex(HerdId);
	if (Idx == INDEX_NONE)
	{
		return false;
	}
	OutHerd = Herds[Idx];
	return true;
}

void UCountyWildlifeAndSeasonsSubsystem::SpawnHerdGroup(
	ECountyWildlifeSpecies Species,
	ECountyWildlifeHabitat Habitat,
	ECountySeasonRegion Region,
	const FVector& AnchorPos,
	int32 MemberCount,
	float RoadDistanceMeters)
{
	const FCountyWildlifeSpeciesDef Def = GetSpeciesDefinition(Species);
	FCountyHerdGroup Herd;
	Herd.HerdId = NextHerdId++;
	Herd.Species = Species;
	Herd.Habitat = Habitat;
	Herd.Region = Region;
	Herd.CenterLocation = AnchorPos;
	Herd.TargetLocation = AnchorPos;
	Herd.HeadingDeg = Rng.FRandRange(0.0f, 360.0f);
	Herd.NearestRoadDistanceMeters = RoadDistanceMeters;
	Herd.CarryingCapacity = FMath::Max(MemberCount + 4, Def.MaxGroupSize);
	Herd.BehaviorState = (Def.WildlifeClass == ECountyWildlifeClass::Fish) ? ECountyHerdBehaviorState::Swimming : ECountyHerdBehaviorState::Grazing;

	for (int32 i = 0; i < MemberCount; ++i)
	{
		FCountyHerdMember Member;
		Member.MemberId = NextMemberId++;
		Member.bIsMale = (i % 2 == 0);
		Member.bIsJuvenile = (i >= MemberCount - 1 && MemberCount >= 4);
		Member.AgeYears = Member.bIsJuvenile ? Rng.FRandRange(0.5f, 1.3f) : Rng.FRandRange(2.0f, 7.5f);
		Member.MassKg = Def.AdultMassKg * (Member.bIsJuvenile ? 0.52f : (Member.bIsMale ? 1.12f : 0.92f));
		Member.LocalOffsetCm = FVector(Rng.FRandRange(-450.0f, 450.0f), Rng.FRandRange(-450.0f, 450.0f), 0.0f);
		Herd.Members.Add(Member);
	}

	const FCountyWildlifeRoadCrossingRisk Risk = EvaluateRoadCrossingRisk(Species, Region, LastSimHour, CalendarState.DayOfYear, CalendarState.LatitudeDegrees, RoadDistanceMeters);
	Herd.ActiveRoadCrossingRisk01 = Risk.RiskScore01;
	Herds.Add(Herd);
}

void UCountyWildlifeAndSeasonsSubsystem::SeedWildlifeHerds()
{
	// Balanced 12-species ecosystem across land, sky, and water habitats.
	const FVector Rural = GetRegionAnchorLocation(ECountySeasonRegion::RuralGateway);
	const FVector Ridge = GetRegionAnchorLocation(ECountySeasonRegion::ForestRidge);
	const FVector Lake = GetRegionAnchorLocation(ECountySeasonRegion::Lakefront);
	const FVector Res = GetRegionAnchorLocation(ECountySeasonRegion::Residential);

	SpawnHerdGroup(ECountyWildlifeSpecies::Deer, ECountyWildlifeHabitat::FarmlandEdge, ECountySeasonRegion::RuralGateway, Rural + FVector(3200.0f, 1800.0f, 0.0f), 6, 38.0f);
	SpawnHerdGroup(ECountyWildlifeSpecies::Deer, ECountyWildlifeHabitat::Forest, ECountySeasonRegion::ForestRidge, Ridge + FVector(-4500.0f, 2200.0f, 0.0f), 5, 45.0f);
	SpawnHerdGroup(ECountyWildlifeSpecies::Elk, ECountyWildlifeHabitat::RidgeLine, ECountySeasonRegion::ForestRidge, Ridge + FVector(6200.0f, 5400.0f, 0.0f), 8, 95.0f);
	SpawnHerdGroup(ECountyWildlifeSpecies::RedFox, ECountyWildlifeHabitat::SuburbanFringe, ECountySeasonRegion::Residential, Res + FVector(-5800.0f, -2400.0f, 0.0f), 2, 65.0f);
	SpawnHerdGroup(ECountyWildlifeSpecies::Rabbit, ECountyWildlifeHabitat::Meadow, ECountySeasonRegion::RuralGateway, Rural + FVector(-2800.0f, 3600.0f, 0.0f), 6, 48.0f);
	SpawnHerdGroup(ECountyWildlifeSpecies::Rabbit, ECountyWildlifeHabitat::SuburbanFringe, ECountySeasonRegion::Residential, Res + FVector(-4200.0f, 4100.0f, 0.0f), 5, 55.0f);
	SpawnHerdGroup(ECountyWildlifeSpecies::WildTurkey, ECountyWildlifeHabitat::FarmlandEdge, ECountySeasonRegion::RuralGateway, Rural + FVector(5200.0f, -3100.0f, 0.0f), 8, 72.0f);
	SpawnHerdGroup(ECountyWildlifeSpecies::BaldEagle, ECountyWildlifeHabitat::Lakefront, ECountySeasonRegion::Lakefront, Lake + FVector(-3400.0f, 4200.0f, 1800.0f), 2, 320.0f);
	SpawnHerdGroup(ECountyWildlifeSpecies::Hawk, ECountyWildlifeHabitat::FarmlandEdge, ECountySeasonRegion::RuralGateway, Rural + FVector(-1400.0f, -5200.0f, 1500.0f), 2, 240.0f);
	SpawnHerdGroup(ECountyWildlifeSpecies::MallardDuck, ECountyWildlifeHabitat::Wetland, ECountySeasonRegion::Lakefront, Lake + FVector(2800.0f, -1600.0f, 0.0f), 10, 140.0f);
	SpawnHerdGroup(ECountyWildlifeSpecies::Coyote, ECountyWildlifeHabitat::RidgeLine, ECountySeasonRegion::ForestRidge, Ridge + FVector(-2200.0f, -3400.0f, 0.0f), 4, 88.0f);
	SpawnHerdGroup(ECountyWildlifeSpecies::BlackBear, ECountyWildlifeHabitat::Forest, ECountySeasonRegion::ForestRidge, Ridge + FVector(9000.0f, 8400.0f, 0.0f), 2, 160.0f);
	SpawnHerdGroup(ECountyWildlifeSpecies::Bass, ECountyWildlifeHabitat::Lakefront, ECountySeasonRegion::Lakefront, Lake + FVector(-1200.0f, -800.0f, -180.0f), 8, 400.0f);
	SpawnHerdGroup(ECountyWildlifeSpecies::Trout, ECountyWildlifeHabitat::RiverStream, ECountySeasonRegion::ForestRidge, Ridge + FVector(-8500.0f, 1400.0f, -120.0f), 10, 400.0f);
}

void UCountyWildlifeAndSeasonsSubsystem::SeedZoneRules()
{
	auto AddZone = [this](int32 Id, FName Name, ECountySeasonRegion Region, ECountyHuntingZoneType Type, const FVector& Center, float RadiusCm, int32 StartDay, int32 EndDay, int32 BagLimit, bool bLicense, bool bCatchRelease, float MinFishCm, TArray<ECountyWildlifeSpecies> Species)
	{
		FCountyWildlifeZoneRule Rule;
		Rule.ZoneId = Id;
		Rule.ZoneName = Name;
		Rule.Region = Region;
		Rule.ZoneType = Type;
		Rule.CenterLocation = Center;
		Rule.RadiusCm = RadiusCm;
		Rule.OpenSeasonStartDay = StartDay;
		Rule.OpenSeasonEndDay = EndDay;
		Rule.DailyBagLimit = BagLimit;
		Rule.bRequiresLicense = bLicense;
		Rule.bCatchAndReleaseOnly = bCatchRelease;
		Rule.MinimumFishLengthCm = MinFishCm;
		Rule.PermittedSpecies = MoveTemp(Species);
		ZoneRules.Add(Rule);
	};

	AddZone(1, FName("Town_Core_NoHunt"), ECountySeasonRegion::MainStreet, ECountyHuntingZoneType::ProhibitedUrban, GetRegionAnchorLocation(ECountySeasonRegion::MainStreet), 22000.0f, 1, 365, 0, false, false, 0.0f, {});
	AddZone(2, FName("Civic_Sanctuary"), ECountySeasonRegion::Civic, ECountyHuntingZoneType::WildlifeSanctuary, GetRegionAnchorLocation(ECountySeasonRegion::Civic), 18000.0f, 1, 365, 0, false, false, 0.0f, {});
	AddZone(3, FName("PineRidge_GeneralHunt"), ECountySeasonRegion::ForestRidge, ECountyHuntingZoneType::GeneralHunting, GetRegionAnchorLocation(ECountySeasonRegion::ForestRidge), 35000.0f, 285, 365, 2, true, false, 0.0f, { ECountyWildlifeSpecies::Deer, ECountyWildlifeSpecies::Elk, ECountyWildlifeSpecies::Coyote, ECountyWildlifeSpecies::BlackBear, ECountyWildlifeSpecies::WildTurkey });
	AddZone(4, FName("ValleyEdge_BowOnly"), ECountySeasonRegion::RuralGateway, ECountyHuntingZoneType::BowOnlyHunting, GetRegionAnchorLocation(ECountySeasonRegion::RuralGateway), 28000.0f, 260, 350, 2, true, false, 0.0f, { ECountyWildlifeSpecies::Deer, ECountyWildlifeSpecies::Rabbit, ECountyWildlifeSpecies::WildTurkey });
	AddZone(5, FName("MirrorLake_Fishing"), ECountySeasonRegion::Lakefront, ECountyHuntingZoneType::GeneralFishing, GetRegionAnchorLocation(ECountySeasonRegion::Lakefront), 26000.0f, 90, 320, 5, true, false, 30.5f, { ECountyWildlifeSpecies::Bass, ECountyWildlifeSpecies::Trout, ECountyWildlifeSpecies::MallardDuck });
	AddZone(6, FName("Headwaters_CatchRelease"), ECountySeasonRegion::ForestRidge, ECountyHuntingZoneType::CatchAndReleaseFishing, GetRegionAnchorLocation(ECountySeasonRegion::ForestRidge) + FVector(-8500.0f, 1400.0f, 0.0f), 14000.0f, 1, 365, 0, true, true, 25.4f, { ECountyWildlifeSpecies::Trout });
}

FVector UCountyWildlifeAndSeasonsSubsystem::GetRegionAnchorLocation(ECountySeasonRegion Region) const
{
	switch (Region)
	{
	case ECountySeasonRegion::Civic: return FVector(0.0f, 52000.0f, 0.0f);
	case ECountySeasonRegion::MainStreet: return FVector(0.0f, 12000.0f, 0.0f);
	case ECountySeasonRegion::Residential: return FVector(-18000.0f, 10000.0f, 0.0f);
	case ECountySeasonRegion::Industrial: return FVector(18000.0f, -12000.0f, 0.0f);
	case ECountySeasonRegion::Roadside: return FVector(18000.0f, 12000.0f, 0.0f);
	case ECountySeasonRegion::RuralGateway: return FVector(-30000.0f, -20000.0f, 0.0f);
	case ECountySeasonRegion::Lakefront: return FVector(-22000.0f, 36000.0f, 0.0f);
	case ECountySeasonRegion::ForestRidge: return FVector(-48000.0f, 44000.0f, 0.0f);
	default: return FVector::ZeroVector;
	}
}

int32 UCountyWildlifeAndSeasonsSubsystem::FindHerdIndex(int32 HerdId) const
{
	for (int32 i = 0; i < Herds.Num(); ++i)
	{
		if (Herds[i].HerdId == HerdId)
		{
			return i;
		}
	}
	return INDEX_NONE;
}

int32 UCountyWildlifeAndSeasonsSubsystem::GetHarvestedCountToday(ECountyWildlifeSpecies Species) const
{
	if (const int32* Found = HarvestedTodayBySpecies.Find(Species))
	{
		return *Found;
	}
	return 0;
}
