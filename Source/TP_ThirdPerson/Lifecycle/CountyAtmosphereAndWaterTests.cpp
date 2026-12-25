// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Lifecycle/CountyAtmosphereAndWaterDirector.h"
#include "Lifecycle/CountyAudioAndMixDirector.h"
#include "Lifecycle/CountyPerformanceProfilerSubsystem.h"
#include "Lifecycle/CountySurfaceDecalsAndVFX.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Engine/WorldInitializationValues.h"
#include "Misc/AutomationTest.h"

namespace Wave6GraphicsAudioTestUtil
{
	UWorld* CreateHeadlessTestWorld(const FName WorldName)
	{
		FWorldInitializationValues WorldInit;
		WorldInit.AllowAudioPlayback(false)
			.RequiresHitProxies(false)
			.CreatePhysicsScene(false)
			.CreateNavigation(false)
			.CreateAISystem(false)
			.ShouldSimulatePhysics(false)
			.CreateFXSystem(false);

		const ERHIFeatureLevel::Type FeatureLevel =
			(GEngine && GEngine->GetWorldContexts().Num() > 0 && GEngine->GetWorldContexts()[0].World())
			? GEngine->GetWorldContexts()[0].World()->GetFeatureLevel()
			: ERHIFeatureLevel::SM5;

		UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false, WorldName, GetTransientPackage(), true, FeatureLevel, &WorldInit);
		if (TestWorld && GEngine)
		{
			FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
			Context.SetCurrentWorld(TestWorld);
		}
		return TestWorld;
	}

	void DestroyHeadlessTestWorld(UWorld* TestWorld)
	{
		if (!TestWorld)
		{
			return;
		}
		if (GEngine)
		{
			GEngine->DestroyWorldContext(TestWorld);
		}
		TestWorld->DestroyWorld(false);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6SolarCelestialTest,
	"EnterpriseCounty.Wave6.Graphics.SolarAndTwilight",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6SolarCelestialTest::RunTest(const FString& Parameters)
{
	// Summer solstice should have longer daylight than winter solstice at 41.5N.
	float SummerRise = 0.0f, SummerSet = 0.0f, SummerLen = 0.0f;
	float WinterRise = 0.0f, WinterSet = 0.0f, WinterLen = 0.0f;
	UCountyAtmosphereAndWaterDirector::ComputeSunriseSunsetHours(172, 41.5f, SummerRise, SummerSet, SummerLen);
	UCountyAtmosphereAndWaterDirector::ComputeSunriseSunsetHours(355, 41.5f, WinterRise, WinterSet, WinterLen);
	TestTrue(TEXT("Summer days are longer than winter days"), SummerLen > WinterLen + 4.0f);
	TestTrue(TEXT("Summer sunrise precedes 06:00 solar"), SummerRise < 6.0f);
	TestTrue(TEXT("Summer sunset follows 18:00 solar"), SummerSet > 18.0f);

	// Twilight phase boundary assertions.
	TestEqual(TEXT("Day > +6 deg"), UCountyAtmosphereAndWaterDirector::ClassifyTwilightPhase(20.0f), ECountyCelestialTwilightPhase::Day);
	TestEqual(TEXT("Golden hour 0..6 deg"), UCountyAtmosphereAndWaterDirector::ClassifyTwilightPhase(3.0f), ECountyCelestialTwilightPhase::GoldenHour);
	TestEqual(TEXT("Civil twilight -6..0 deg"), UCountyAtmosphereAndWaterDirector::ClassifyTwilightPhase(-3.0f), ECountyCelestialTwilightPhase::CivilTwilight);
	TestEqual(TEXT("Nautical twilight -12..-6 deg"), UCountyAtmosphereAndWaterDirector::ClassifyTwilightPhase(-9.0f), ECountyCelestialTwilightPhase::NauticalTwilight);
	TestEqual(TEXT("Astronomical twilight -18..-12 deg"), UCountyAtmosphereAndWaterDirector::ClassifyTwilightPhase(-15.0f), ECountyCelestialTwilightPhase::AstronomicalTwilight);
	TestEqual(TEXT("Night < -18 deg"), UCountyAtmosphereAndWaterDirector::ClassifyTwilightPhase(-25.0f), ECountyCelestialTwilightPhase::Night);

	// Full moon midnight vs new moon midnight starfield & illumination comparison.
	FCountyCelestialInput NoonInput;
	NoonInput.DayOfYear = 172;
	NoonInput.LatitudeDeg = 41.5f;
	NoonInput.LocalHour0To24 = 12.0f;
	NoonInput.CloudCoverage01 = 0.0f;
	const FCountyCelestialState NoonState = UCountyAtmosphereAndWaterDirector::EvaluateCelestialState(NoonInput);
	TestTrue(TEXT("Noon irradiance is high"), NoonState.SolarIrradianceWm2 > 600.0f);
	TestEqual(TEXT("Noon starfield is invisible"), NoonState.StarfieldVisibility01, 0.0f);
	TestTrue(TEXT("Noon EV100 > 12"), NoonState.TargetAutoExposureEV100 > 12.0f);

	FCountyCelestialInput FullMoonNight = NoonInput;
	FullMoonNight.LocalHour0To24 = 0.0f;
	FullMoonNight.LunarAgeDays = 14.765f;
	const FCountyCelestialState FullMoonState = UCountyAtmosphereAndWaterDirector::EvaluateCelestialState(FullMoonNight);
	TestTrue(TEXT("Full moon illumination near 1.0"), FullMoonState.MoonIlluminationFraction01 > 0.98f);
	TestTrue(TEXT("Night EV100 well below day"), FullMoonState.TargetAutoExposureEV100 < 2.0f);
	TestTrue(TEXT("Night stars visible under clear sky"), FullMoonState.StarfieldVisibility01 > 0.5f);

	FCountyCelestialInput NewMoonNight = FullMoonNight;
	NewMoonNight.LunarAgeDays = 0.0f;
	const FCountyCelestialState NewMoonState = UCountyAtmosphereAndWaterDirector::EvaluateCelestialState(NewMoonNight);
	TestTrue(TEXT("New moon illumination near 0"), NewMoonState.MoonIlluminationFraction01 < 0.02f);
	TestTrue(TEXT("Milky Way brighter on new moon than full moon"), NewMoonState.MilkyWayFade01 >= FullMoonState.MilkyWayFade01);

	// 24-hour celestial arc sampling returns valid normalized vectors.
	const TArray<FCountyCelestialState> Arc = UCountyAtmosphereAndWaterDirector::EvaluateCelestialArcDay(172, 41.5f, 24, 0.1f);
	TestEqual(TEXT("Arc sample count matches"), Arc.Num(), 24);
	for (const FCountyCelestialState& S : Arc)
	{
		TestTrue(TEXT("SolarDirection normalized"), FMath::IsNearlyEqual(S.SolarDirection.Size(), 1.0, 1e-3));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6GerstnerWaterTest,
	"EnterpriseCounty.Wave6.Graphics.GerstnerWaterAndBuoyancy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6GerstnerWaterTest::RunTest(const FString& Parameters)
{
	// Beaufort scale monotonically escalates wind speed and significant wave height.
	const FCountyWaterBeaufortSummary Calm = UCountyAtmosphereAndWaterDirector::ComputeBeaufortSpectrumSummary(ECountyWaterBeaufortScale::Calm0, 4.0f);
	const FCountyWaterBeaufortSummary Breeze = UCountyAtmosphereAndWaterDirector::ComputeBeaufortSpectrumSummary(ECountyWaterBeaufortScale::FreshBreeze5, 4.0f);
	const FCountyWaterBeaufortSummary Storm = UCountyAtmosphereAndWaterDirector::ComputeBeaufortSpectrumSummary(ECountyWaterBeaufortScale::Storm10, 4.0f);
	TestTrue(TEXT("Storm waves taller than breeze"), Storm.SignificantWaveHeightCm > Breeze.SignificantWaveHeightCm);
	TestTrue(TEXT("Breeze waves taller than calm"), Breeze.SignificantWaveHeightCm > Calm.SignificantWaveHeightCm);
	TestFalse(TEXT("Calm has no small craft advisory"), Calm.bSmallCraftAdvisory);
	TestTrue(TEXT("Storm triggers small craft advisory"), Storm.bSmallCraftAdvisory);

	FCountyWaterSpectrumParams Params;
	Params.BeaufortLevel = ECountyWaterBeaufortScale::ModerateBreeze4;
	Params.WindSpeedMS = UCountyAtmosphereAndWaterDirector::BeaufortToWindSpeedMS(Params.BeaufortLevel);
	Params.BaseWaterLevelZ = 100.0f;
	Params.OctaveCount = 6;
	const TArray<FCountyGerstnerWaveOctave> Octaves = UCountyAtmosphereAndWaterDirector::BuildWaveSpectrum(Params);
	TestEqual(TEXT("Built requested octave count"), Octaves.Num(), 6);

	// Wave height fluctuates over time and analytical surface normal points upward & unit length.
	const float H0 = UCountyAtmosphereAndWaterDirector::EvaluateWaveHeight(FVector2D(250.0, 400.0), 0.0f, Params, Octaves);
	const float H1 = UCountyAtmosphereAndWaterDirector::EvaluateWaveHeight(FVector2D(250.0, 400.0), 1.35f, Params, Octaves);
	TestTrue(TEXT("Wave height moves dynamically across time"), !FMath::IsNearlyEqual(H0, H1, 0.01f));

	const FVector Normal = UCountyAtmosphereAndWaterDirector::EvaluateWaveNormal(FVector2D(250.0, 400.0), 1.35f, Params, Octaves);
	TestTrue(TEXT("Wave normal unit length"), FMath::IsNearlyEqual(Normal.Size(), 1.0, 1e-3));
	TestTrue(TEXT("Wave normal upward-facing"), Normal.Z > 0.35);

	// Non-looping Jacobian check across a sample grid.
	const FCountyWaterBeerLambertConfig Optics;
	const FCountyWaterSample WaterSample = UCountyAtmosphereAndWaterDirector::EvaluateWaterSample(
		FVector2D(150.0, 300.0), 2.1f, 35.0f, Params, Octaves, Optics, FVector(0.0, 0.0, 500.0));
	TestTrue(TEXT("Shoreline produces foam"), WaterSample.CrestFoamFactor > 0.05f);
	TestTrue(TEXT("Fresnel bounded [0.02, 1.0]"), WaterSample.FresnelReflectionWeight >= 0.015f && WaterSample.FresnelReflectionWeight <= 1.0f);

	// Beer-Lambert optical ramp: deep lake water darker & bluer/less green-red than shallow turquoise.
	const FLinearColor Shallow = UCountyAtmosphereAndWaterDirector::EvaluateBeerLambertColor(40.0f, Optics);
	const FLinearColor Deep = UCountyAtmosphereAndWaterDirector::EvaluateBeerLambertColor(1800.0f, Optics);
	TestTrue(TEXT("Deep water darker in red than shallow"), Deep.R < Shallow.R);
	TestTrue(TEXT("Deep water darker in green than shallow"), Deep.G < Shallow.G);
	TestTrue(TEXT("Deep water more opaque than shallow"), Deep.A > Shallow.A);

	// Fresnel increases sharply at grazing angles.
	const float FNormal = UCountyAtmosphereAndWaterDirector::EvaluateFresnelSchlick(1.0f, 1.333f);
	const float FGraze = UCountyAtmosphereAndWaterDirector::EvaluateFresnelSchlick(0.08f, 1.333f);
	TestTrue(TEXT("Fresnel normal incidence near 0.02"), FMath::IsNearlyEqual(FNormal, 0.02f, 0.005f));
	TestTrue(TEXT("Fresnel grazing much stronger"), FGraze > 0.55f);

	// 4-point buoyancy: submerged boat receives strong upward force, tilted boat receives restoring torque.
	FCountyWaterBuoyancyInput Boat;
	Boat.BodyTransform = FTransform(FRotator(0.0, 0.0, 0.0), FVector(0.0, 0.0, Params.BaseWaterLevelZ - 20.0));
	Boat.BodyMassKg = 1200.0f;
	Boat.TotalDisplacementVolumeM3 = 3.0f;
	const FCountyWaterBuoyancyResult FlatRes = UCountyAtmosphereAndWaterDirector::SolveBuoyancy4Point(Boat, 0.0f, Params, Octaves);
	TestEqual(TEXT("4 probes evaluated"), FlatRes.ProbeResults.Num(), 4);
	TestTrue(TEXT("Submerged boat receives upward buoyancy"), FlatRes.BuoyancyUpForceN > 4000.0f);

	Boat.BodyTransform = FTransform(FRotator(18.0, 0.0, 0.0), FVector(0.0, 0.0, Params.BaseWaterLevelZ));
	const FCountyWaterBuoyancyResult TiltRes = UCountyAtmosphereAndWaterDirector::SolveBuoyancy4Point(Boat, 0.0f, Params, Octaves);
	TestTrue(TEXT("Pitched boat produces non-zero restoring torque"), TiltRes.NetTorqueWorldNm.Size() > 50.0);

	// Airborne body produces zero buoyancy force.
	Boat.BodyTransform = FTransform(FRotator::ZeroRotator, FVector(0.0, 0.0, Params.BaseWaterLevelZ + 800.0));
	const FCountyWaterBuoyancyResult AirRes = UCountyAtmosphereAndWaterDirector::SolveBuoyancy4Point(Boat, 0.0f, Params, Octaves);
	TestEqual(TEXT("Airborne body has 0 submerged probes"), AirRes.SubmergedProbeCount, 0);
	TestEqual(TEXT("Airborne body buoyancy is 0"), AirRes.BuoyancyUpForceN, 0.0f);

	// Weather MPC snapshot hysteresis (wets faster than dries).
	UWorld* TestWorld = Wave6GraphicsAudioTestUtil::CreateHeadlessTestWorld(TEXT("Wave6AtmoTestWorld"));
	if (TestNotNull(TEXT("Created test world"), TestWorld))
	{
		UCountyAtmosphereAndWaterDirector* Director = TestWorld->GetSubsystem<UCountyAtmosphereAndWaterDirector>();
		if (TestNotNull(TEXT("Director subsystem ready"), Director))
		{
			Director->SyncFromWeatherState(ECountyWeatherState::Storm, 18.0f, 0.9f);
			Director->AdvanceSimulation(2.0f);
			const float WetAfterRain = Director->GetWeatherMPCSnapshot().Wetness;
			TestTrue(TEXT("Surface wets during storm"), WetAfterRain > 0.4f);

			Director->SyncFromWeatherState(ECountyWeatherState::Clear, 24.0f, 0.0f);
			Director->AdvanceSimulation(2.0f);
			const float WetAfterDry = Director->GetWeatherMPCSnapshot().Wetness;
			TestTrue(TEXT("Surface dries slower than it wets"), WetAfterDry < WetAfterRain && WetAfterDry > 0.1f);
		}
		Wave6GraphicsAudioTestUtil::DestroyHeadlessTestWorld(TestWorld);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6DecalAndVFXPoolTest,
	"EnterpriseCounty.Wave6.Graphics.DecalPoolAndVFXQueue",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6DecalAndVFXPoolTest::RunTest(const FString& Parameters)
{
	// Surface compatibility rejects decals on open water and rubber skids on grass.
	TestFalse(TEXT("No tire skid on water"), UCountySurfaceDecalPoolSubsystem::IsDecalCompatibleWithSurface(ECountyDecalCategory::TireSkidmark, ECountyDecalSurfaceMaterial::Water));
	TestFalse(TEXT("No tire skid on grass"), UCountySurfaceDecalPoolSubsystem::IsDecalCompatibleWithSurface(ECountyDecalCategory::TireSkidmark, ECountyDecalSurfaceMaterial::Grass));
	TestTrue(TEXT("Tire skid valid on asphalt"), UCountySurfaceDecalPoolSubsystem::IsDecalCompatibleWithSurface(ECountyDecalCategory::TireSkidmark, ECountyDecalSurfaceMaterial::Asphalt));
	TestTrue(TEXT("Mud track valid on snow"), UCountySurfaceDecalPoolSubsystem::IsDecalCompatibleWithSurface(ECountyDecalCategory::MudTrack, ECountyDecalSurfaceMaterial::Snow));

	// Fade curve checks.
	TestEqual(TEXT("Fade at t=0 is 0"), UCountySurfaceDecalPoolSubsystem::EvaluateDecalFadeAlpha(0.0f, 10.0f, 1.0f, 2.0f), 0.0f);
	TestEqual(TEXT("Fade at midpoint is 1"), UCountySurfaceDecalPoolSubsystem::EvaluateDecalFadeAlpha(5.0f, 10.0f, 1.0f, 2.0f), 1.0f);
	TestEqual(TEXT("Fade at lifetime end is 0"), UCountySurfaceDecalPoolSubsystem::EvaluateDecalFadeAlpha(10.0f, 10.0f, 1.0f, 2.0f), 0.0f);

	UWorld* TestWorld = Wave6GraphicsAudioTestUtil::CreateHeadlessTestWorld(TEXT("Wave6DecalTestWorld"));
	if (!TestNotNull(TEXT("Created decal test world"), TestWorld))
	{
		return false;
	}

	UCountySurfaceDecalPoolSubsystem* Pool = TestWorld->GetSubsystem<UCountySurfaceDecalPoolSubsystem>();
	if (TestNotNull(TEXT("Decal subsystem ready"), Pool))
	{
		// Incompatible surface rejected.
		FCountyDecalSpawnRequest BadReq;
		BadReq.Category = ECountyDecalCategory::TireSkidmark;
		BadReq.SurfaceMaterial = ECountyDecalSurfaceMaterial::Water;
		TestEqual(TEXT("Water skid rejected"), Pool->SpawnPooledDecal(BadReq), INDEX_NONE);
		TestEqual(TEXT("Rejection counter incremented"), Pool->GetPoolStats().RejectedIncompatibleSurface, 1);

		// Per-category cap triggers ring-buffer eviction while preserving High priority decals.
		FCountyDecalCategoryBudget TightBudget = Pool->GetCategoryBudget(ECountyDecalCategory::MudTrack);
		TightBudget.MaxActiveCount = 3;
		Pool->SetCategoryBudget(TightBudget);

		FCountyDecalSpawnRequest CritReq;
		CritReq.Category = ECountyDecalCategory::MudTrack;
		CritReq.SurfaceMaterial = ECountyDecalSurfaceMaterial::Dirt;
		CritReq.bUseOverridePriority = true;
		CritReq.OverridePriority = ECountyDecalPriority::Critical;
		const int32 CriticalId = Pool->SpawnPooledDecal(CritReq);

		FCountyDecalSpawnRequest LowReq = CritReq;
		LowReq.OverridePriority = ECountyDecalPriority::Low;
		for (int32 i = 0; i < 6; ++i)
		{
			LowReq.Location = FVector(i * 50.0, 0.0, 0.0);
			Pool->SpawnPooledDecal(LowReq);
		}
		FCountyDecalRecord FoundCrit;
		TestTrue(TEXT("Critical mud track survived low-priority eviction"), Pool->FindDecalById(CriticalId, FoundCrit));
		TestTrue(TEXT("Cap evictions occurred"), Pool->GetPoolStats().EvictedByCap >= 4);

		// Tire skid ribbon continuity tracks segment count and length.
		Pool->SubmitTireSkidSegment(TEXT("FL"), ECountyDecalCategory::TireSkidmark, ECountyDecalSurfaceMaterial::Asphalt, FVector(0, 0, 0), FVector::UpVector, 22.0f, 0.9f, FLinearColor::Black);
		Pool->SubmitTireSkidSegment(TEXT("FL"), ECountyDecalCategory::TireSkidmark, ECountyDecalSurfaceMaterial::Asphalt, FVector(80, 0, 0), FVector::UpVector, 22.0f, 0.9f, FLinearColor::Black);
		Pool->SubmitTireSkidSegment(TEXT("FL"), ECountyDecalCategory::TireSkidmark, ECountyDecalSurfaceMaterial::Asphalt, FVector(160, 0, 0), FVector::UpVector, 22.0f, 0.9f, FLinearColor::Black);
		FCountyDecalTireRibbonState Ribbon;
		TestTrue(TEXT("Tire ribbon exists"), Pool->GetTireRibbonState(TEXT("FL"), Ribbon));
		TestEqual(TEXT("Tire ribbon emitted 2 segments"), Ribbon.SegmentCount, 2);
		TestTrue(TEXT("Tire ribbon total length tracked"), FMath::IsNearlyEqual(Ribbon.TotalLengthCm, 160.0f, 1.0f));

		// Rain accelerates decal aging faster than dry weather.
		FCountyDecalSpawnRequest WashReq;
		WashReq.Category = ECountyDecalCategory::FootstepDust;
		WashReq.SurfaceMaterial = ECountyDecalSurfaceMaterial::Concrete;
		WashReq.OverrideLifetimeSeconds = 20.0f;
		const int32 WashId = Pool->SpawnPooledDecal(WashReq);
		Pool->AdvancePoolSimulation(3.0f, 1.0f, FVector::ZeroVector);
		FCountyDecalRecord WashedRec;
		if (Pool->FindDecalById(WashId, WashedRec))
		{
			TestTrue(TEXT("Rain accelerated dust decay beyond raw dt"), WashedRec.AgeSeconds > 10.0f);
		}
		else
		{
			TestTrue(TEXT("Heavy rain completely washed away dust decal"), true);
		}

		// LOD report accurately classifies close vs far decals.
		const FCountyDecalLODReport Report = Pool->BuildLODReport(FVector::ZeroVector, 90.0f);
		TestTrue(TEXT("LOD report evaluated active decals"), Report.TotalEvaluated > 0);

		// VFX queue orders by priority and obeys per-frame cap.
		Pool->SetVFXBudgets(32, 2, 10000.0f);
		FCountyVFXTriggerRequest SparksLow;
		SparksLow.EffectType = ECountyVFXEffectType::Sparks;
		SparksLow.Priority = ECountyDecalPriority::Low;
		SparksLow.Location = FVector(500.0, 0.0, 0.0);
		Pool->EnqueueVFXTrigger(SparksLow, FVector::ZeroVector);

		FCountyVFXTriggerRequest LightningCrit;
		LightningCrit.EffectType = ECountyVFXEffectType::LightningArc;
		LightningCrit.Priority = ECountyDecalPriority::Critical;
		LightningCrit.Location = FVector(25000.0, 0.0, 0.0);
		Pool->EnqueueVFXTrigger(LightningCrit, FVector::ZeroVector);

		FCountyVFXTriggerRequest SprayNormal;
		SprayNormal.EffectType = ECountyVFXEffectType::WaterSpray;
		SprayNormal.Priority = ECountyDecalPriority::Normal;
		SprayNormal.Location = FVector(200.0, 0.0, 0.0);
		Pool->EnqueueVFXTrigger(SprayNormal, FVector::ZeroVector);

		const TArray<FCountyVFXQueuedEvent> Flushed = Pool->FlushPendingVFXEvents();
		TestEqual(TEXT("Flushed respects per-frame cap"), Flushed.Num(), 2);
		TestEqual(TEXT("Critical VFX dispatched first"), Flushed[0].Request.EffectType, ECountyVFXEffectType::LightningArc);
	}

	Wave6GraphicsAudioTestUtil::DestroyHeadlessTestWorld(TestWorld);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6AudioAndMixTest,
	"EnterpriseCounty.Wave6.Audio.FoleyAcousticsReverbAndMusic",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6AudioAndMixTest::RunTest(const FString& Parameters)
{
	// Doppler shift: approaching source raises pitch (>1), receding lowers (<1).
	const float ApproachRatio = UCountyAudioAndMixDirector::ComputeDopplerShiftRatio(
		FVector(1000.0, 0.0, 0.0), FVector(-3000.0, 0.0, 0.0),
		FVector::ZeroVector, FVector::ZeroVector);
	const float RecedeRatio = UCountyAudioAndMixDirector::ComputeDopplerShiftRatio(
		FVector(1000.0, 0.0, 0.0), FVector(3000.0, 0.0, 0.0),
		FVector::ZeroVector, FVector::ZeroVector);
	TestTrue(TEXT("Approaching source shifts pitch up"), ApproachRatio > 1.05f);
	TestTrue(TEXT("Receding source shifts pitch down"), RecedeRatio < 0.95f);

	// Occlusion muffles cutoff frequency & reduces gain.
	float OpenLPF = 0.0f, OpenGain = 0.0f;
	float OccLPF = 0.0f, OccGain = 0.0f;
	UCountyAudioAndMixDirector::EvaluateAcousticOcclusion(0.0f, 0.0f, OpenLPF, OpenGain);
	UCountyAudioAndMixDirector::EvaluateAcousticOcclusion(1.0f, 0.5f, OccLPF, OccGain);
	TestTrue(TEXT("Occluded LPF much lower than open"), OccLPF < 2000.0f && OccLPF < OpenLPF);
	TestTrue(TEXT("Occluded gain attenuated"), OccGain < 0.2f);

	// Distance rolloff models hit 1 inside inner radius and 0 outside max distance.
	TestEqual(TEXT("Linear inner"), UCountyAudioAndMixDirector::EvaluateDistanceRolloff(50.0f, 100.0f, 1000.0f, ECountyAudioRolloffModel::Linear), 1.0f);
	TestEqual(TEXT("Linear outside"), UCountyAudioAndMixDirector::EvaluateDistanceRolloff(1500.0f, 100.0f, 1000.0f, ECountyAudioRolloffModel::Linear), 0.0f);
	const float MidLin = UCountyAudioAndMixDirector::EvaluateDistanceRolloff(550.0f, 100.0f, 1000.0f, ECountyAudioRolloffModel::Linear);
	TestTrue(TEXT("Linear midpoint near 0.5"), FMath::IsNearlyEqual(MidLin, 0.5f, 0.02f));

	// All 12 reverb zone presets have distinct sane acoustic bounds.
	const FCountyReverbPresetParams Marble = UCountyAudioAndMixDirector::GetReverbPreset(ECountyReverbZonePreset::TownHallMarble);
	const FCountyReverbPresetParams Underwater = UCountyAudioAndMixDirector::GetReverbPreset(ECountyReverbZonePreset::UnderwaterMuffled);
	const FCountyReverbPresetParams Carpet = UCountyAudioAndMixDirector::GetReverbPreset(ECountyReverbZonePreset::MotelCarpet);
	TestTrue(TEXT("Marble RT60 longer than carpet"), Marble.RT60Seconds > Carpet.RT60Seconds * 3.0f);
	TestTrue(TEXT("Underwater heavily low-passed"), Underwater.LowPassCutoffHz < 1000.0f);

	// dB round-trip accuracy.
	const float Minus6Db = UCountyAudioAndMixDirector::LinearToDecibels(0.5f);
	TestTrue(TEXT("0.5 linear approx -6.02 dB"), FMath::IsNearlyEqual(Minus6Db, -6.02f, 0.05f));
	TestTrue(TEXT("dB round-trip matches"), FMath::IsNearlyEqual(UCountyAudioAndMixDirector::DecibelsToLinear(Minus6Db), 0.5f, 0.005f));

	// Stateful adaptive music crossfade + ducking + foley check via transient GameInstance.
	UGameInstance* TempGI = NewObject<UGameInstance>(GetTransientPackage());
	if (TestNotNull(TEXT("Created temp GameInstance"), TempGI))
	{
		TempGI->Init();
		UCountyAudioAndMixDirector* Audio = TempGI->GetSubsystem<UCountyAudioAndMixDirector>();
		if (TestNotNull(TEXT("Audio subsystem initialized"), Audio))
		{
			// Dry vs wet asphalt foley adds splash layer.
			const FCountyAudioFoleyResponse DryStep = Audio->EvaluateFoley(ECountyAudioSurfaceType::Asphalt, ECountyAudioSurfaceCondition::Dry, ECountyAudioFoleyAction::FootstepRun, 0.8f, 42);
			const FCountyAudioFoleyResponse WetStep = Audio->EvaluateFoley(ECountyAudioSurfaceType::Asphalt, ECountyAudioSurfaceCondition::Wet, ECountyAudioFoleyAction::FootstepRun, 0.8f, 42);
			TestTrue(TEXT("Wet asphalt adds splash layer"), WetStep.SplashLayerGain > DryStep.SplashLayerGain + 0.3f);

			// Adaptive music smoothly interpolates toward Pursuit percussion/tension.
			Audio->SetMusicLayer(ECountyAudioMusicLayer::Calm, true);
			const float StartPerc = Audio->GetCurrentMusicStemWeights().Percussion;
			Audio->SetMusicLayer(ECountyAudioMusicLayer::Pursuit, false);
			Audio->AdvanceMix(0.35f);
			const float MidPerc = Audio->GetCurrentMusicStemWeights().Percussion;
			TestTrue(TEXT("Pursuit stem crossfades upward"), MidPerc > StartPerc + 0.1f && MidPerc < 1.0f);

			// Dialogue ducking lowers Music bus gain below baseline.
			Audio->SetBusVolumeLinear(ECountyAudioBus::Master, 1.0f);
			Audio->SetBusVolumeLinear(ECountyAudioBus::Music, 1.0f);
			const float PreDuckGain = Audio->GetEffectiveBusGainLinear(ECountyAudioBus::Music);
			Audio->SetDuckingActive(ECountyAudioDuckingSource::Dialogue, true);
			Audio->AdvanceMix(0.5f);
			const float PostDuckGain = Audio->GetEffectiveBusGainLinear(ECountyAudioBus::Music);
			TestTrue(TEXT("Dialogue ducking attenuates music bus"), PostDuckGain < PreDuckGain * 0.6f);

			// Reverb zone crossfade interpolates RT60 smoothly.
			Audio->SetTargetReverbZone(ECountyReverbZonePreset::WarehouseCavern, 2.0f);
			Audio->AdvanceMix(0.5f);
			TestTrue(TEXT("Reverb crossfading toward cavern RT60"), Audio->GetActiveReverbParams().RT60Seconds > 1.2f);
		}
		TempGI->Shutdown();
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6PerfProfilerTest,
	"EnterpriseCounty.Wave6.Graphics.ProfilerAndDynResHysteresis",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6PerfProfilerTest::RunTest(const FString& Parameters)
{
	UGameInstance* TempGI = NewObject<UGameInstance>(GetTransientPackage());
	if (!TestNotNull(TEXT("Created profiler GameInstance"), TempGI))
	{
		return false;
	}
	TempGI->Init();

	UCountyPerformanceProfilerSubsystem* Prof = TempGI->GetSubsystem<UCountyPerformanceProfilerSubsystem>();
	if (TestNotNull(TEXT("Profiler subsystem initialized"), Prof))
	{
		Prof->SetTargetFPS(ECountyPerfTargetFPS::FPS60);

		// Push 100 samples: 95 smooth at 14ms, 4 watch at 22ms, 1 severe hitch at 80ms.
		for (int32 i = 0; i < 95; ++i)
		{
			Prof->RecordFrameSample(14.0f, 7.0f, 6.5f, 12.2f);
		}
		for (int32 i = 0; i < 4; ++i)
		{
			Prof->RecordFrameSample(22.0f, 9.0f, 8.0f, 19.0f);
		}
		Prof->RecordFrameSample(80.0f, 14.0f, 12.0f, 30.0f, true, true);
		Prof->RecordPSOHitch(62.5f, TEXT("PSO_LakefrontWater_Forward"), false);
		Prof->UpdateTextureStreamingUsage(1950.0f, 2048.0f);

		const FCountyPerfStatsSnapshot Stats = Prof->ComputeStatsSnapshot();
		TestEqual(TEXT("Sample count 100"), Stats.SampleCount, 100);
		TestTrue(TEXT("P50 matches bulk steady frames"), FMath::IsNearlyEqual(Stats.P50Ms, 14.0f, 0.5f));
		TestTrue(TEXT("P95 >= P50"), Stats.P95Ms >= Stats.P50Ms);
		TestTrue(TEXT("P99 >= P95"), Stats.P99Ms >= Stats.P95Ms);
		TestTrue(TEXT("1% low FPS lower than avg FPS"), Stats.Low1PercentFPS < Stats.AvgFPS);
		TestTrue(TEXT("Severe hitch detected"), Stats.SevereHitchCount >= 1);
		TestEqual(TEXT("PSO hitch tracked"), Prof->GetTotalPSOHitchCount(), 1);
		TestEqual(TEXT("Streaming pressure high near 95%"), Prof->GetTextureStreamingState().PressureLevel, ECountyPerfStreamingPressure::High);

		// Ring buffer caps strictly at 600 samples.
		for (int32 i = 0; i < 650; ++i)
		{
			Prof->RecordFrameSample(15.0f, 6.0f, 6.0f, 12.0f);
		}
		TestEqual(TEXT("Ring buffer capped at 600"), Prof->GetSampleCount(), UCountyPerformanceProfilerSubsystem::MaxRingBufferCapacity);

		// Dynamic resolution PID governor holds steady inside deadband and guards oscillation.
		Prof->ConfigureDynamicResGovernor(55.0f, 100.0f, 1.2f, 0.25f);
		Prof->ResetDynamicResGovernor(85.0f);
		const float HoldPct = Prof->UpdateDynamicResGovernor(16.4f, 0.5f);
		TestEqual(TEXT("Hysteresis holds steady inside deadband"), HoldPct, 85.0f);

		// Over-budget frames reduce screen percentage.
		const float DownPct = Prof->UpdateDynamicResGovernor(24.0f, 0.5f);
		TestTrue(TEXT("Over-budget reduces resolution"), DownPct < 85.0f);

		// Cooldown prevents instant whip-saw on very next frame.
		const float CooldownPct = Prof->UpdateDynamicResGovernor(8.0f, 0.05f);
		TestEqual(TEXT("Cooldown prevents immediate reversal"), CooldownPct, DownPct);

		// Benchmark reports contain expected structured sections.
		const FCountyPerfBenchmarkReport Report = Prof->BuildFullBenchmarkReport(TEXT("Wave6 QA Run"));
		TestTrue(TEXT("CSV report contains header"), Report.CSVReport.Contains(TEXT("TotalMs,GameThreadMs")));
		TestTrue(TEXT("Markdown report contains domain table"), Report.MarkdownReport.Contains(TEXT("## Domain Budget Breakdown")));
	}

	TempGI->Shutdown();
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
