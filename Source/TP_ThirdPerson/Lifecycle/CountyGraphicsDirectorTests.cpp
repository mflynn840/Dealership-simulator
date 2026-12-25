// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Lifecycle/CountyGraphicsDirectorSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/World.h"
#include "Engine/WorldInitializationValues.h"
#include "EngineUtils.h"
#include "Misc/AutomationTest.h"

namespace
{
	FString FindCVarValue(const TArray<FCountyGraphicsCVarSetting>& Settings, const FString& Key)
	{
		for (const FCountyGraphicsCVarSetting& Entry : Settings)
		{
			if (Entry.Name.Equals(Key, ESearchCase::CaseSensitive))
			{
				return Entry.Value;
			}
		}
		return FString();
	}

	UWorld* CreateGraphicsDirectorTestWorld(const FName WorldName)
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
			TestWorld->InitializeActorsForPlay(FURL());
			TestWorld->BeginPlay();
		}
		return TestWorld;
	}

	void DestroyGraphicsDirectorTestWorld(UWorld* TestWorld)
	{
		if (!TestWorld)
		{
			return;
		}
		TestWorld->EndPlay(EEndPlayReason::Quit);
		TestWorld->DestroyWorld(false);
		if (GEngine)
		{
			GEngine->DestroyWorldContext(TestWorld);
		}
		TestWorld->RemoveFromRoot();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyGraphicsDirectorPresetsTest,
	"EnterpriseCounty.Graphics.DirectorPresets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyGraphicsDirectorPresetsTest::RunTest(const FString& Parameters)
{
	const TArray<FCountyGraphicsCVarSetting> LowCVars =
		UCountyGraphicsDirectorSubsystem::BuildPresetCVars(ECountyGraphicsTier::Low, false);
	const TArray<FCountyGraphicsCVarSetting> MedCVars =
		UCountyGraphicsDirectorSubsystem::BuildPresetCVars(ECountyGraphicsTier::Medium, false);
	const TArray<FCountyGraphicsCVarSetting> HighCVars =
		UCountyGraphicsDirectorSubsystem::BuildPresetCVars(ECountyGraphicsTier::High, false);
	const TArray<FCountyGraphicsCVarSetting> EpicCVars =
		UCountyGraphicsDirectorSubsystem::BuildPresetCVars(ECountyGraphicsTier::Epic, false);
	const TArray<FCountyGraphicsCVarSetting> CinCVars =
		UCountyGraphicsDirectorSubsystem::BuildPresetCVars(ECountyGraphicsTier::Cinematic, true);

	// Low tier disables Lumen/VSM/Volumetrics and falls back to SSR.
	TestEqual(TEXT("Low disables Lumen GI"), FindCVarValue(LowCVars, TEXT("r.DynamicGlobalIlluminationMethod")), FString(TEXT("0")));
	TestEqual(TEXT("Low uses SSR reflection fallback"), FindCVarValue(LowCVars, TEXT("r.ReflectionMethod")), FString(TEXT("2")));
	TestEqual(TEXT("Low disables VSM"), FindCVarValue(LowCVars, TEXT("r.Shadow.Virtual.Enable")), FString(TEXT("0")));
	TestEqual(TEXT("Low disables Volumetric Fog"), FindCVarValue(LowCVars, TEXT("r.VolumetricFog")), FString(TEXT("0")));

	// Medium/High/Epic/Cinematic enable Lumen GI, Lumen Reflections, VSM, and TSR.
	TestEqual(TEXT("Medium enables Lumen GI"), FindCVarValue(MedCVars, TEXT("r.DynamicGlobalIlluminationMethod")), FString(TEXT("1")));
	TestEqual(TEXT("High enables VSM"), FindCVarValue(HighCVars, TEXT("r.Shadow.Virtual.Enable")), FString(TEXT("1")));
	TestEqual(TEXT("High enables GTAO"), FindCVarValue(HighCVars, TEXT("r.AmbientOcclusion.Method")), FString(TEXT("1")));
	TestEqual(TEXT("High keeps TSR active"), FindCVarValue(HighCVars, TEXT("r.AntiAliasingMethod")), FString(TEXT("4")));
	TestEqual(TEXT("High enables PSO precaching"), FindCVarValue(HighCVars, TEXT("r.PSOPrecaching")), FString(TEXT("1")));
	TestEqual(TEXT("High enables texture streaming"), FindCVarValue(HighCVars, TEXT("r.TextureStreaming")), FString(TEXT("1")));

	// Screen percentage and texture pool scale monotonically with tier.
	const int32 LowSP = FCString::Atoi(*FindCVarValue(LowCVars, TEXT("r.ScreenPercentage")));
	const int32 HighSP = FCString::Atoi(*FindCVarValue(HighCVars, TEXT("r.ScreenPercentage")));
	const int32 EpicSP = FCString::Atoi(*FindCVarValue(EpicCVars, TEXT("r.ScreenPercentage")));
	const int32 CinSP = FCString::Atoi(*FindCVarValue(CinCVars, TEXT("r.ScreenPercentage")));
	TestTrue(TEXT("Screen percentage ascends Low < High < Epic < Cinematic"),
		LowSP < HighSP && HighSP < EpicSP && EpicSP < CinSP);

	const int32 LowPool = FCString::Atoi(*FindCVarValue(LowCVars, TEXT("r.Streaming.PoolSize")));
	const int32 CinPool = FCString::Atoi(*FindCVarValue(CinCVars, TEXT("r.Streaming.PoolSize")));
	TestTrue(TEXT("Texture streaming pool scales upward with tier"), CinPool > LowPool);

	// Hardware Ray Tracing toggle gates cleanly by tier and flag.
	const TArray<FCountyGraphicsCVarSetting> LowWithRTFlag =
		UCountyGraphicsDirectorSubsystem::BuildPresetCVars(ECountyGraphicsTier::Low, true);
	TestEqual(TEXT("Low tier keeps HWRT off even if requested"),
		FindCVarValue(LowWithRTFlag, TEXT("r.Lumen.HardwareRayTracing")), FString(TEXT("0")));
	TestEqual(TEXT("High tier defaults HWRT off"),
		FindCVarValue(HighCVars, TEXT("r.Lumen.HardwareRayTracing")), FString(TEXT("0")));
	TestEqual(TEXT("Cinematic enables HWRT when requested"),
		FindCVarValue(CinCVars, TEXT("r.Lumen.HardwareRayTracing")), FString(TEXT("1")));
	TestEqual(TEXT("Cinematic enables RT Shadows when requested"),
		FindCVarValue(CinCVars, TEXT("r.RayTracing.Shadows")), FString(TEXT("1")));

	// Frame budget classification and dynamic resolution suggestion.
	TestEqual(TEXT("15.0ms within 16.67ms target is Healthy"),
		UCountyGraphicsDirectorSubsystem::ClassifyFrameBudget(15.0f, 16.6667f),
		ECountyFrameBudgetStatus::Healthy);
	TestEqual(TEXT("18.5ms within 1.2x budget is Watch"),
		UCountyGraphicsDirectorSubsystem::ClassifyFrameBudget(18.5f, 16.6667f),
		ECountyFrameBudgetStatus::Watch);
	TestEqual(TEXT("24.0ms exceeds budget and is OverBudget"),
		UCountyGraphicsDirectorSubsystem::ClassifyFrameBudget(24.0f, 16.6667f),
		ECountyFrameBudgetStatus::OverBudget);

	const float HealthyPct = UCountyGraphicsDirectorSubsystem::ComputeSuggestedScreenPercentage(14.0f, 16.6667f, ECountyGraphicsTier::High);
	const float OverPct = UCountyGraphicsDirectorSubsystem::ComputeSuggestedScreenPercentage(28.0f, 16.6667f, ECountyGraphicsTier::High);
	TestTrue(TEXT("Over-budget frames suggest lower screen percentage than healthy frames"), OverPct < HealthyPct);
	TestTrue(TEXT("Suggested screen percentage stays within [67, 100] for High"),
		OverPct >= 67.0f && HealthyPct <= 100.0f);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyGraphicsTimeOfDayKelvinTest,
	"EnterpriseCounty.Graphics.TimeOfDayKelvin",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyGraphicsTimeOfDayKelvinTest::RunTest(const FString& Parameters)
{
	const FCountyTimeOfDaySample Sunrise = UCountyGraphicsDirectorSubsystem::EvaluateTimeOfDay(6.5f);
	const FCountyTimeOfDaySample Noon = UCountyGraphicsDirectorSubsystem::EvaluateTimeOfDay(12.5f);
	const FCountyTimeOfDaySample GoldenHour = UCountyGraphicsDirectorSubsystem::EvaluateTimeOfDay(18.25f);
	const FCountyTimeOfDaySample Twilight = UCountyGraphicsDirectorSubsystem::EvaluateTimeOfDay(19.75f);
	const FCountyTimeOfDaySample Midnight = UCountyGraphicsDirectorSubsystem::EvaluateTimeOfDay(0.0f);
	const FCountyTimeOfDaySample WrappedMidnight = UCountyGraphicsDirectorSubsystem::EvaluateTimeOfDay(24.0f);
	const FCountyTimeOfDaySample NegativeWrap = UCountyGraphicsDirectorSubsystem::EvaluateTimeOfDay(-2.5f);

	// Kelvin curve anchors match physical lighting target.
	TestTrue(TEXT("Sunrise is near 2900K"), FMath::IsNearlyEqual(Sunrise.ColorTemperatureKelvin, 2900.0f, 50.0f));
	TestTrue(TEXT("Noon is near 6200K"), FMath::IsNearlyEqual(Noon.ColorTemperatureKelvin, 6200.0f, 50.0f));
	TestTrue(TEXT("Golden hour is near 3200K"), FMath::IsNearlyEqual(GoldenHour.ColorTemperatureKelvin, 3200.0f, 50.0f));
	TestTrue(TEXT("Twilight is near 7500K"), FMath::IsNearlyEqual(Twilight.ColorTemperatureKelvin, 7500.0f, 50.0f));
	TestTrue(TEXT("Midnight moonlight is near 9000K"), FMath::IsNearlyEqual(Midnight.ColorTemperatureKelvin, 9000.0f, 50.0f));

	// Wrap-around invariance.
	TestTrue(TEXT("24.0h wraps cleanly to 0.0h"),
		FMath::IsNearlyEqual(WrappedMidnight.ColorTemperatureKelvin, Midnight.ColorTemperatureKelvin, 1.0f));
	TestTrue(TEXT("Negative hours normalize into [0, 24)"),
		NegativeWrap.TimeHours >= 0.0f && NegativeWrap.TimeHours < 24.0f);

	// Warm sunrise/golden-hour colors have stronger red than blue; cool moonlight favors blue.
	TestTrue(TEXT("Sunrise light is warmer (R > B)"), Sunrise.LightColor.R > Sunrise.LightColor.B);
	TestTrue(TEXT("Golden hour light is warmer (R > B)"), GoldenHour.LightColor.R > GoldenHour.LightColor.B);
	TestTrue(TEXT("Moonlight is cooler (B > R)"), Midnight.LightColor.B > Midnight.LightColor.R);

	// Sun elevation arc and day/night classification.
	TestTrue(TEXT("Noon sun peaks well above horizon (>55 deg)"), Noon.SunElevationDeg > 55.0f);
	TestTrue(TEXT("Sunrise sits near horizon"), FMath::Abs(Sunrise.SunElevationDeg) < 2.0f);
	TestTrue(TEXT("Midnight is flagged as night"), Midnight.bIsNight);
	TestFalse(TEXT("Noon is flagged as day"), Noon.bIsNight);
	TestTrue(TEXT("Noon light intensity exceeds midnight moonlight"), Noon.LightIntensityLux > Midnight.LightIntensityLux * 5.0f);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyGraphicsWeatherMixTest,
	"EnterpriseCounty.Graphics.WeatherMix",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyGraphicsWeatherMixTest::RunTest(const FString& Parameters)
{
	const FCountyWeatherParams Clear = UCountyGraphicsDirectorSubsystem::EvaluateWeatherParams(ECountyWeatherState::Clear);
	const FCountyWeatherParams Rain = UCountyGraphicsDirectorSubsystem::EvaluateWeatherParams(ECountyWeatherState::Rain);
	const FCountyWeatherParams HeavyFog = UCountyGraphicsDirectorSubsystem::EvaluateWeatherParams(ECountyWeatherState::HeavyFog);
	const FCountyWeatherParams Storm = UCountyGraphicsDirectorSubsystem::EvaluateWeatherParams(ECountyWeatherState::Storm);

	TestTrue(TEXT("HeavyFog has highest fog density"), HeavyFog.FogDensity > Storm.FogDensity && Storm.FogDensity > Clear.FogDensity);
	TestTrue(TEXT("Rain wets surfaces significantly compared to Clear"), Rain.WetnessTarget > 0.75f && Clear.WetnessTarget == 0.0f);
	TestTrue(TEXT("Storm drives maximum wind, rain, wetness, and lightning chance"),
		Storm.WindIntensity > Rain.WindIntensity
		&& Storm.RainIntensity > Rain.RainIntensity
		&& Storm.WetnessTarget >= 0.99f
		&& Storm.LightningChancePerSecond > 0.0f);

	UWorld* TestWorld = CreateGraphicsDirectorTestWorld(TEXT("CountyGraphicsDirectorWeatherTestWorld"));
	TestNotNull(TEXT("Isolated test world created"), TestWorld);
	if (TestWorld)
	{
		UCountyGraphicsDirectorSubsystem* Director = TestWorld->GetSubsystem<UCountyGraphicsDirectorSubsystem>();
		TestNotNull(TEXT("Graphics director subsystem exists in Game world"), Director);
		if (Director)
		{
			// Auto-spawned unbound APostProcessVolume is created on BeginPlay.
			int32 UnboundPPVCount = 0;
			for (TActorIterator<APostProcessVolume> It(TestWorld); It; ++It)
			{
				if (It->bUnbound)
				{
					++UnboundPPVCount;
				}
			}
			TestTrue(TEXT("Runtime unbound APostProcessVolume auto-created"), UnboundPPVCount >= 1);

			// Instant Storm transition updates wetness, lightning flash, and outdoor/indoor audio mix.
			Director->SetWeatherState(ECountyWeatherState::Storm, true);
			TestTrue(TEXT("Instant storm sets wetness to 1.0"), FMath::IsNearlyEqual(Director->GetWetnessFactor(), 1.0f, 0.01f));

			float OutWind = 0.0f, OutRain = 0.0f, OutReverb = 0.0f;
			bool bIndoors = true;
			Director->SetIndoorsOverride(true, false);
			Director->GetAmbientAudioMix(OutWind, OutRain, OutReverb, bIndoors);
			TestFalse(TEXT("Outdoor audio mix reports outdoors"), bIndoors);
			TestTrue(TEXT("Outdoor storm wind and rain are high"), OutWind > 0.8f && OutRain > 0.9f);
			TestTrue(TEXT("Outdoor low-pass cutoff is wide open"), Director->GetAudioLowPassCutoffHz() >= 19000.0f);

			float InWind = 0.0f, InRain = 0.0f, InReverb = 0.0f;
			Director->SetIndoorsOverride(true, true);
			Director->GetAmbientAudioMix(InWind, InRain, InReverb, bIndoors);
			TestTrue(TEXT("Indoor audio mix reports indoors"), bIndoors);
			TestTrue(TEXT("Indoors muffles wind and rain"), InWind < OutWind * 0.5f && InRain < OutRain * 0.5f);
			TestTrue(TEXT("Indoors raises reverb wetness"), InReverb >= OutReverb);
			TestTrue(TEXT("Indoors drops low-pass cutoff for occlusion"), Director->GetAudioLowPassCutoffHz() < 3000.0f);

			// Lightning flash & camera shake decay smoothly.
			Director->TriggerLightningFlash();
			TestTrue(TEXT("Lightning flash spikes near 1.0"), Director->GetLightningFlashIntensity() > 0.9f);
			Director->TriggerImpactShake(1.0f, 0.25f);
			Director->Tick(0.05f);
			FVector ShakeLoc;
			FRotator ShakeRot;
			Director->GetCameraShakeOffset(ShakeLoc, ShakeRot);
			TestTrue(TEXT("Active camera shake produces non-zero offset"), !ShakeLoc.IsNearlyZero() || !ShakeRot.IsNearlyZero());
			TestTrue(TEXT("Lightning flash decays over time"), Director->GetLightningFlashIntensity() < 0.9f);

			// Gradual weather transition blends wetness from Storm toward Clear.
			Director->SetWeatherState(ECountyWeatherState::Clear, false);
			const float BeforeDry = Director->GetWetnessFactor();
			Director->Tick(0.5f);
			const float AfterDry = Director->GetWetnessFactor();
			TestTrue(TEXT("Wetness decreases gradually when clearing"), AfterDry < BeforeDry && AfterDry > 0.0f);

			// Post-process profile setters update values cleanly.
			Director->SetBloomIntensity(0.8f);
			Director->SetVignetteIntensity(0.4f);
			Director->SetChromaticAberrationIntensity(0.5f);
			Director->SetFilmGrainIntensity(0.15f);
			Director->SetDepthOfFieldEnabled(true, 900.0f, 2.8f);
			Director->SetColorGrading(1.1f, 1.08f, 6000.0f, 0.02f);
			const FCountyPostProcessProfile& Profile = Director->GetPostProcessProfile();
			TestTrue(TEXT("Post-process profile stores Bloom & DoF"),
				FMath::IsNearlyEqual(Profile.BloomIntensity, 0.8f, 0.01f) && Profile.bDepthOfFieldEnabled);
		}
		DestroyGraphicsDirectorTestWorld(TestWorld);
	}

	return true;
}

#endif
