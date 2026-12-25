// Copyright Epic Games, Inc. All Rights Reserved.

#include "Lifecycle/CountyGraphicsDirectorSubsystem.h"

#include "Camera/CameraShakeBase.h"
#include "CollisionQueryParams.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"

DEFINE_LOG_CATEGORY_STATIC(LogCountyGraphicsDirector, Log, All);

namespace
{
	struct FKelvinKeyframe
	{
		float Hour;
		float Kelvin;
	};

	// Physically motivated daylight/moonlight color temperature curve (wraps at 0 / 24).
	constexpr FKelvinKeyframe GKelvinCurve[] =
	{
		{  0.00f, 9000.0f }, // Midnight moonlight
		{  5.00f, 7500.0f }, // Pre-dawn twilight
		{  6.50f, 2900.0f }, // Sunrise
		{  9.00f, 5200.0f }, // Mid-morning
		{ 12.50f, 6200.0f }, // Solar noon
		{ 16.50f, 5400.0f }, // Afternoon
		{ 18.25f, 3200.0f }, // Golden hour
		{ 19.75f, 7500.0f }, // Dusk twilight
		{ 21.50f, 9000.0f }, // Night moonlight
		{ 24.00f, 9000.0f }  // Midnight wrap
	};

	constexpr float GMinScreenPctLow = 50.0f;
	constexpr float GMinScreenPctMedium = 60.0f;
	constexpr float GMinScreenPctHigh = 67.0f;
	constexpr float GMinScreenPctEpic = 75.0f;
	constexpr float GMinScreenPctCinematic = 85.0f;

	float GetMinScreenPercentageForTier(const ECountyGraphicsTier Tier)
	{
		switch (Tier)
		{
		case ECountyGraphicsTier::Low:       return GMinScreenPctLow;
		case ECountyGraphicsTier::Medium:    return GMinScreenPctMedium;
		case ECountyGraphicsTier::High:      return GMinScreenPctHigh;
		case ECountyGraphicsTier::Epic:      return GMinScreenPctEpic;
		case ECountyGraphicsTier::Cinematic: return GMinScreenPctCinematic;
		default:                             return GMinScreenPctHigh;
		}
	}

	float GetBaseScreenPercentageForTier(const ECountyGraphicsTier Tier)
	{
		switch (Tier)
		{
		case ECountyGraphicsTier::Low:       return 65.0f;
		case ECountyGraphicsTier::Medium:    return 75.0f;
		case ECountyGraphicsTier::High:      return 85.0f;
		case ECountyGraphicsTier::Epic:      return 95.0f;
		case ECountyGraphicsTier::Cinematic: return 100.0f;
		default:                             return 85.0f;
		}
	}
}

bool UCountyGraphicsDirectorSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UCountyGraphicsDirectorSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UCountyGraphicsDirectorSubsystem, STATGROUP_Tickables);
}

void UCountyGraphicsDirectorSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	CurrentTimeSample = EvaluateTimeOfDay(TimeOfDayHours);
	CurrentWeatherParams = EvaluateWeatherParams(ActiveWeather);
	TargetWeatherParams = CurrentWeatherParams;
	WetnessFactor = CurrentWeatherParams.WetnessTarget;
	CurrentWindIntensity = CurrentWeatherParams.WindIntensity;
	CurrentRainIntensity = CurrentWeatherParams.RainIntensity;
	CurrentCloudCoverage = CurrentWeatherParams.CloudCoverage;
	Telemetry.ActiveTier = ActiveTier;
	Telemetry.SuggestedScreenPercentage = GetBaseScreenPercentageForTier(ActiveTier);
	Telemetry.bHardwareRayTracingEnabled = bHardwareRayTracingEnabled;
}

void UCountyGraphicsDirectorSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	RefreshSceneActorsAndApply();
}

void UCountyGraphicsDirectorSubsystem::Deinitialize()
{
	SunLightActor.Reset();
	SkyLightActor.Reset();
	HeightFogActor.Reset();
	PostProcessVolumeActor.Reset();
	VolumetricCloudComp.Reset();
	Super::Deinitialize();
}

void UCountyGraphicsDirectorSubsystem::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (DeltaTime <= 0.0f)
	{
		return;
	}

	RecordFrameSample(DeltaTime);

	bool bNeedsAtmospherePush = false;
	TimeSinceSkyRecapture += DeltaTime;

	if (TimeScaleMinutesPerSecond > 0.0f)
	{
		const float DeltaHours = (DeltaTime * TimeScaleMinutesPerSecond) / 60.0f;
		TimeOfDayHours = NormalizeHours(TimeOfDayHours + DeltaHours);
		CurrentTimeSample = EvaluateTimeOfDay(TimeOfDayHours);
		bNeedsAtmospherePush = true;
	}

	// Smooth weather transitions (asphalt wets quickly and dries gradually).
	const float BlendRate = FMath::Clamp(DeltaTime * 0.45f, 0.0f, 1.0f);
	const float WetnessRate = (TargetWeatherParams.WetnessTarget > WetnessFactor)
		? FMath::Clamp(DeltaTime * 0.35f, 0.0f, 1.0f)
		: FMath::Clamp(DeltaTime * 0.12f, 0.0f, 1.0f);

	const float PrevFog = CurrentWeatherParams.FogDensity;
	CurrentWeatherParams.FogDensity = FMath::Lerp(CurrentWeatherParams.FogDensity, TargetWeatherParams.FogDensity, BlendRate);
	CurrentWeatherParams.FogHeightFalloff = FMath::Lerp(CurrentWeatherParams.FogHeightFalloff, TargetWeatherParams.FogHeightFalloff, BlendRate);
	CurrentWeatherParams.FogScatteringDistribution = FMath::Lerp(CurrentWeatherParams.FogScatteringDistribution, TargetWeatherParams.FogScatteringDistribution, BlendRate);
	CurrentWeatherParams.VolumetricFogDistance = FMath::Lerp(CurrentWeatherParams.VolumetricFogDistance, TargetWeatherParams.VolumetricFogDistance, BlendRate);
	CurrentWeatherParams.SkyLightTintMultiplier = FMath::Lerp(CurrentWeatherParams.SkyLightTintMultiplier, TargetWeatherParams.SkyLightTintMultiplier, BlendRate);
	CurrentWeatherParams.ReverbWetness = FMath::Lerp(CurrentWeatherParams.ReverbWetness, TargetWeatherParams.ReverbWetness, BlendRate);

	WetnessFactor = FMath::Lerp(WetnessFactor, TargetWeatherParams.WetnessTarget, WetnessRate);
	CurrentWindIntensity = FMath::Lerp(CurrentWindIntensity, TargetWeatherParams.WindIntensity, BlendRate);
	CurrentRainIntensity = FMath::Lerp(CurrentRainIntensity, TargetWeatherParams.RainIntensity, BlendRate);
	CurrentCloudCoverage = FMath::Lerp(CurrentCloudCoverage, TargetWeatherParams.CloudCoverage, BlendRate);

	if (!FMath::IsNearlyEqual(PrevFog, CurrentWeatherParams.FogDensity, 0.0001f))
	{
		bNeedsAtmospherePush = true;
	}

	const float PrevFlash = LightningFlashIntensity;
	UpdateStormLightning(DeltaTime);
	if (LightningFlashIntensity > 0.001f || PrevFlash > 0.001f)
	{
		bNeedsAtmospherePush = true;
	}

	UpdateCameraShake(DeltaTime);

	IndoorCheckCooldown -= DeltaTime;
	if (IndoorCheckCooldown <= 0.0f)
	{
		IndoorCheckCooldown = 0.25f;
		UpdateIndoorOcclusionState();
	}

	if (bNeedsAtmospherePush)
	{
		const bool bCanRecapture = (TimeSinceSkyRecapture >= 2.0f)
			&& (FMath::Abs(CurrentTimeSample.SunElevationDeg - LastSkyRecaptureElevationDeg) >= 5.0f);
		ApplyLightingAndAtmosphere(bCanRecapture);
	}
}

void UCountyGraphicsDirectorSubsystem::RefreshSceneActorsAndApply()
{
	CacheSceneActors(true);
	ApplyLightingAndAtmosphere(true);
	ApplyPostProcessSettings();
}

void UCountyGraphicsDirectorSubsystem::CacheSceneActors(const bool bAllowSpawnPostProcessVolume)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (!SunLightActor.IsValid())
	{
		for (TActorIterator<ADirectionalLight> It(World); It; ++It)
		{
			SunLightActor = *It;
			break;
		}
	}

	if (!SkyLightActor.IsValid())
	{
		for (TActorIterator<ASkyLight> It(World); It; ++It)
		{
			SkyLightActor = *It;
			break;
		}
	}

	if (!HeightFogActor.IsValid())
	{
		for (TActorIterator<AExponentialHeightFog> It(World); It; ++It)
		{
			HeightFogActor = *It;
			break;
		}
	}

	if (!VolumetricCloudComp.IsValid())
	{
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			if (UVolumetricCloudComponent* CloudComp = It->FindComponentByClass<UVolumetricCloudComponent>())
			{
				VolumetricCloudComp = CloudComp;
				break;
			}
		}
	}

	if (!PostProcessVolumeActor.IsValid())
	{
		for (TActorIterator<APostProcessVolume> It(World); It; ++It)
		{
			if (It->bUnbound)
			{
				PostProcessVolumeActor = *It;
				break;
			}
		}
	}

	if (!PostProcessVolumeActor.IsValid() && bAllowSpawnPostProcessVolume)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.ObjectFlags |= RF_Transient;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (APostProcessVolume* RuntimePPV = World->SpawnActor<APostProcessVolume>(
			APostProcessVolume::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams))
		{
			RuntimePPV->bUnbound = true;
			RuntimePPV->bEnabled = true;
			RuntimePPV->Priority = 10.0f;
			RuntimePPV->BlendWeight = 1.0f;
			PostProcessVolumeActor = RuntimePPV;
		}
	}
}

FString UCountyGraphicsDirectorSubsystem::GetTierDisplayName(const ECountyGraphicsTier Tier)
{
	switch (Tier)
	{
	case ECountyGraphicsTier::Low:       return TEXT("Low");
	case ECountyGraphicsTier::Medium:    return TEXT("Medium");
	case ECountyGraphicsTier::High:      return TEXT("High");
	case ECountyGraphicsTier::Epic:      return TEXT("Epic");
	case ECountyGraphicsTier::Cinematic: return TEXT("Cinematic");
	default:                             return TEXT("High");
	}
}

TArray<FCountyGraphicsCVarSetting> UCountyGraphicsDirectorSubsystem::BuildPresetCVars(
	const ECountyGraphicsTier Tier, const bool bHardwareRayTracing)
{
	TArray<FCountyGraphicsCVarSetting> CVars;
	CVars.Reserve(32);

	// Shared baseline for UE 5.9 deferred + TSR + PSO precaching + texture streaming.
	CVars.Emplace(TEXT("r.AntiAliasingMethod"), TEXT("4")); // TSR
	CVars.Emplace(TEXT("r.TemporalAA.Upsampling"), TEXT("1"));
	CVars.Emplace(TEXT("r.PSOPrecaching"), TEXT("1"));
	CVars.Emplace(TEXT("r.TextureStreaming"), TEXT("1"));
	CVars.Emplace(TEXT("r.DynamicRes.OperationMode"), TEXT("2"));
	CVars.Emplace(TEXT("r.DynamicRes.MaxScreenPercentage"), TEXT("100"));

	switch (Tier)
	{
	case ECountyGraphicsTier::Low:
		CVars.Emplace(TEXT("r.DynamicGlobalIlluminationMethod"), TEXT("0"));
		CVars.Emplace(TEXT("r.Lumen.DiffuseIndirect.Allow"), TEXT("0"));
		CVars.Emplace(TEXT("r.Lumen.Reflections.Allow"), TEXT("0"));
		CVars.Emplace(TEXT("r.ReflectionMethod"), TEXT("2")); // SSR fallback
		CVars.Emplace(TEXT("r.Shadow.Virtual.Enable"), TEXT("0"));
		CVars.Emplace(TEXT("r.ShadowQuality"), TEXT("1"));
		CVars.Emplace(TEXT("r.ScreenPercentage"), TEXT("65"));
		CVars.Emplace(TEXT("r.DynamicRes.MinScreenPercentage"), TEXT("50"));
		CVars.Emplace(TEXT("r.TSR.History.ScreenPercentage"), TEXT("100"));
		CVars.Emplace(TEXT("r.VolumetricFog"), TEXT("0"));
		CVars.Emplace(TEXT("r.VolumetricCloud"), TEXT("0"));
		CVars.Emplace(TEXT("r.AmbientOcclusionLevels"), TEXT("1"));
		CVars.Emplace(TEXT("r.AmbientOcclusion.Method"), TEXT("0")); // SSAO
		CVars.Emplace(TEXT("r.GTAO.Combined"), TEXT("0"));
		CVars.Emplace(TEXT("r.ContactShadows"), TEXT("0"));
		CVars.Emplace(TEXT("r.MotionBlurQuality"), TEXT("0"));
		CVars.Emplace(TEXT("r.Streaming.PoolSize"), TEXT("1500"));
		break;

	case ECountyGraphicsTier::Medium:
		CVars.Emplace(TEXT("r.DynamicGlobalIlluminationMethod"), TEXT("1")); // Lumen
		CVars.Emplace(TEXT("r.Lumen.DiffuseIndirect.Allow"), TEXT("1"));
		CVars.Emplace(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"), TEXT("32"));
		CVars.Emplace(TEXT("r.Lumen.TraceMeshSDFs"), TEXT("0"));
		CVars.Emplace(TEXT("r.ReflectionMethod"), TEXT("1")); // Lumen
		CVars.Emplace(TEXT("r.Lumen.Reflections.Allow"), TEXT("1"));
		CVars.Emplace(TEXT("r.Lumen.Reflections.MaxRoughnessToTrace"), TEXT("0.25"));
		CVars.Emplace(TEXT("r.Shadow.Virtual.Enable"), TEXT("1"));
		CVars.Emplace(TEXT("r.Shadow.Virtual.MaxPhysicalPages"), TEXT("2048"));
		CVars.Emplace(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"), TEXT("1.0"));
		CVars.Emplace(TEXT("r.ShadowQuality"), TEXT("2"));
		CVars.Emplace(TEXT("r.ScreenPercentage"), TEXT("75"));
		CVars.Emplace(TEXT("r.DynamicRes.MinScreenPercentage"), TEXT("60"));
		CVars.Emplace(TEXT("r.TSR.History.ScreenPercentage"), TEXT("100"));
		CVars.Emplace(TEXT("r.VolumetricFog"), TEXT("1"));
		CVars.Emplace(TEXT("r.VolumetricFog.GridPixelSize"), TEXT("16"));
		CVars.Emplace(TEXT("r.VolumetricFog.GridSizeZ"), TEXT("64"));
		CVars.Emplace(TEXT("r.VolumetricCloud"), TEXT("1"));
		CVars.Emplace(TEXT("r.VolumetricCloud.ViewRaySampleMaxCount"), TEXT("64"));
		CVars.Emplace(TEXT("r.AmbientOcclusionLevels"), TEXT("2"));
		CVars.Emplace(TEXT("r.AmbientOcclusion.Method"), TEXT("0"));
		CVars.Emplace(TEXT("r.GTAO.Combined"), TEXT("0"));
		CVars.Emplace(TEXT("r.ContactShadows"), TEXT("0"));
		CVars.Emplace(TEXT("r.MotionBlurQuality"), TEXT("0"));
		CVars.Emplace(TEXT("r.Streaming.PoolSize"), TEXT("2500"));
		break;

	case ECountyGraphicsTier::High:
		CVars.Emplace(TEXT("r.DynamicGlobalIlluminationMethod"), TEXT("1")); // Lumen
		CVars.Emplace(TEXT("r.Lumen.DiffuseIndirect.Allow"), TEXT("1"));
		CVars.Emplace(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"), TEXT("16"));
		CVars.Emplace(TEXT("r.Lumen.TraceMeshSDFs"), TEXT("0"));
		CVars.Emplace(TEXT("r.ReflectionMethod"), TEXT("1")); // Lumen
		CVars.Emplace(TEXT("r.Lumen.Reflections.Allow"), TEXT("1"));
		CVars.Emplace(TEXT("r.Lumen.Reflections.MaxRoughnessToTrace"), TEXT("0.4"));
		CVars.Emplace(TEXT("r.Shadow.Virtual.Enable"), TEXT("1"));
		CVars.Emplace(TEXT("r.Shadow.Virtual.MaxPhysicalPages"), TEXT("4096"));
		CVars.Emplace(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"), TEXT("0.0"));
		CVars.Emplace(TEXT("r.ShadowQuality"), TEXT("3"));
		CVars.Emplace(TEXT("r.ScreenPercentage"), TEXT("85"));
		CVars.Emplace(TEXT("r.DynamicRes.MinScreenPercentage"), TEXT("67"));
		CVars.Emplace(TEXT("r.TSR.History.ScreenPercentage"), TEXT("150"));
		CVars.Emplace(TEXT("r.VolumetricFog"), TEXT("1"));
		CVars.Emplace(TEXT("r.VolumetricFog.GridPixelSize"), TEXT("8"));
		CVars.Emplace(TEXT("r.VolumetricFog.GridSizeZ"), TEXT("128"));
		CVars.Emplace(TEXT("r.VolumetricCloud"), TEXT("1"));
		CVars.Emplace(TEXT("r.VolumetricCloud.ViewRaySampleMaxCount"), TEXT("96"));
		CVars.Emplace(TEXT("r.AmbientOcclusionLevels"), TEXT("3"));
		CVars.Emplace(TEXT("r.AmbientOcclusion.Method"), TEXT("1")); // GTAO
		CVars.Emplace(TEXT("r.GTAO.Combined"), TEXT("1"));
		CVars.Emplace(TEXT("r.ContactShadows"), TEXT("1"));
		CVars.Emplace(TEXT("r.MotionBlurQuality"), TEXT("1"));
		CVars.Emplace(TEXT("r.Streaming.PoolSize"), TEXT("4000"));
		break;

	case ECountyGraphicsTier::Epic:
		CVars.Emplace(TEXT("r.DynamicGlobalIlluminationMethod"), TEXT("1")); // Lumen
		CVars.Emplace(TEXT("r.Lumen.DiffuseIndirect.Allow"), TEXT("1"));
		CVars.Emplace(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"), TEXT("16"));
		CVars.Emplace(TEXT("r.Lumen.TraceMeshSDFs"), TEXT("1"));
		CVars.Emplace(TEXT("r.ReflectionMethod"), TEXT("1")); // Lumen
		CVars.Emplace(TEXT("r.Lumen.Reflections.Allow"), TEXT("1"));
		CVars.Emplace(TEXT("r.Lumen.Reflections.MaxRoughnessToTrace"), TEXT("0.55"));
		CVars.Emplace(TEXT("r.Shadow.Virtual.Enable"), TEXT("1"));
		CVars.Emplace(TEXT("r.Shadow.Virtual.MaxPhysicalPages"), TEXT("6144"));
		CVars.Emplace(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"), TEXT("-0.5"));
		CVars.Emplace(TEXT("r.ShadowQuality"), TEXT("4"));
		CVars.Emplace(TEXT("r.ScreenPercentage"), TEXT("95"));
		CVars.Emplace(TEXT("r.DynamicRes.MinScreenPercentage"), TEXT("75"));
		CVars.Emplace(TEXT("r.TSR.History.ScreenPercentage"), TEXT("200"));
		CVars.Emplace(TEXT("r.VolumetricFog"), TEXT("1"));
		CVars.Emplace(TEXT("r.VolumetricFog.GridPixelSize"), TEXT("4"));
		CVars.Emplace(TEXT("r.VolumetricFog.GridSizeZ"), TEXT("128"));
		CVars.Emplace(TEXT("r.VolumetricCloud"), TEXT("1"));
		CVars.Emplace(TEXT("r.VolumetricCloud.ViewRaySampleMaxCount"), TEXT("128"));
		CVars.Emplace(TEXT("r.AmbientOcclusionLevels"), TEXT("3"));
		CVars.Emplace(TEXT("r.AmbientOcclusion.Method"), TEXT("1")); // GTAO
		CVars.Emplace(TEXT("r.GTAO.Combined"), TEXT("1"));
		CVars.Emplace(TEXT("r.ContactShadows"), TEXT("1"));
		CVars.Emplace(TEXT("r.MotionBlurQuality"), TEXT("3"));
		CVars.Emplace(TEXT("r.Streaming.PoolSize"), TEXT("6000"));
		break;

	case ECountyGraphicsTier::Cinematic:
		CVars.Emplace(TEXT("r.DynamicGlobalIlluminationMethod"), TEXT("1")); // Lumen
		CVars.Emplace(TEXT("r.Lumen.DiffuseIndirect.Allow"), TEXT("1"));
		CVars.Emplace(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"), TEXT("8"));
		CVars.Emplace(TEXT("r.Lumen.TraceMeshSDFs"), TEXT("1"));
		CVars.Emplace(TEXT("r.ReflectionMethod"), TEXT("1")); // Lumen
		CVars.Emplace(TEXT("r.Lumen.Reflections.Allow"), TEXT("1"));
		CVars.Emplace(TEXT("r.Lumen.Reflections.MaxRoughnessToTrace"), TEXT("0.75"));
		CVars.Emplace(TEXT("r.Shadow.Virtual.Enable"), TEXT("1"));
		CVars.Emplace(TEXT("r.Shadow.Virtual.MaxPhysicalPages"), TEXT("8192"));
		CVars.Emplace(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"), TEXT("-1.0"));
		CVars.Emplace(TEXT("r.ShadowQuality"), TEXT("5"));
		CVars.Emplace(TEXT("r.ScreenPercentage"), TEXT("100"));
		CVars.Emplace(TEXT("r.DynamicRes.MinScreenPercentage"), TEXT("85"));
		CVars.Emplace(TEXT("r.TSR.History.ScreenPercentage"), TEXT("200"));
		CVars.Emplace(TEXT("r.VolumetricFog"), TEXT("1"));
		CVars.Emplace(TEXT("r.VolumetricFog.GridPixelSize"), TEXT("4"));
		CVars.Emplace(TEXT("r.VolumetricFog.GridSizeZ"), TEXT("192"));
		CVars.Emplace(TEXT("r.VolumetricCloud"), TEXT("1"));
		CVars.Emplace(TEXT("r.VolumetricCloud.ViewRaySampleMaxCount"), TEXT("192"));
		CVars.Emplace(TEXT("r.AmbientOcclusionLevels"), TEXT("4"));
		CVars.Emplace(TEXT("r.AmbientOcclusion.Method"), TEXT("1")); // GTAO
		CVars.Emplace(TEXT("r.GTAO.Combined"), TEXT("1"));
		CVars.Emplace(TEXT("r.ContactShadows"), TEXT("1"));
		CVars.Emplace(TEXT("r.MotionBlurQuality"), TEXT("4"));
		CVars.Emplace(TEXT("r.Streaming.PoolSize"), TEXT("8000"));
		break;
	}

	// Optional Hardware Ray Tracing layer (only meaningful on DX12/SM6 capable hardware).
	const bool bEnableHWRT = bHardwareRayTracing && (Tier >= ECountyGraphicsTier::High);
	CVars.Emplace(TEXT("r.Lumen.HardwareRayTracing"), bEnableHWRT ? TEXT("1") : TEXT("0"));
	CVars.Emplace(TEXT("r.Lumen.HardwareRayTracing.HitLighting"), bEnableHWRT ? TEXT("1") : TEXT("0"));
	CVars.Emplace(TEXT("r.RayTracing.Shadows"), bEnableHWRT ? TEXT("1") : TEXT("0"));
	CVars.Emplace(TEXT("r.RayTracing.Reflections"), bEnableHWRT ? TEXT("1") : TEXT("0"));

	return CVars;
}

void UCountyGraphicsDirectorSubsystem::ApplyCVarList(const TArray<FCountyGraphicsCVarSetting>& Settings)
{
	int32 AppliedCount = 0;
	IConsoleManager& ConsoleManager = IConsoleManager::Get();
	for (const FCountyGraphicsCVarSetting& Entry : Settings)
	{
		if (IConsoleVariable* CVar = ConsoleManager.FindConsoleVariable(*Entry.Name))
		{
			CVar->Set(*Entry.Value, ECVF_SetByGameSetting);
			++AppliedCount;
		}
	}
	LastAppliedCVarCount = AppliedCount;
}

void UCountyGraphicsDirectorSubsystem::SetFloatCVar(const FString& Name, const float Value)
{
	if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(*Name))
	{
		CVar->Set(Value, ECVF_SetByGameSetting);
	}
}

void UCountyGraphicsDirectorSubsystem::SetGraphicsTier(const ECountyGraphicsTier NewTier, const bool bApplyCVars)
{
	ActiveTier = NewTier;
	Telemetry.ActiveTier = ActiveTier;
	Telemetry.SuggestedScreenPercentage = ComputeSuggestedScreenPercentage(
		Telemetry.FrameTimeMs, Telemetry.TargetBudgetMs, ActiveTier);

	if (bApplyCVars)
	{
		ApplyCVarList(BuildPresetCVars(ActiveTier, bHardwareRayTracingEnabled));
	}

	UE_LOG(LogCountyGraphicsDirector, Log, TEXT("Graphics tier set to %s (HWRT=%d, AppliedCVars=%d)"),
		*GetTierDisplayName(ActiveTier), bHardwareRayTracingEnabled ? 1 : 0, LastAppliedCVarCount);
}

void UCountyGraphicsDirectorSubsystem::SetHardwareRayTracingEnabled(const bool bEnabled, const bool bApplyCVars)
{
	bHardwareRayTracingEnabled = bEnabled;
	Telemetry.bHardwareRayTracingEnabled = bEnabled;

	if (bApplyCVars)
	{
		ApplyCVarList(BuildPresetCVars(ActiveTier, bHardwareRayTracingEnabled));
	}
}

float UCountyGraphicsDirectorSubsystem::NormalizeHours(const float RawHours)
{
	float Wrapped = FMath::Fmod(RawHours, 24.0f);
	if (Wrapped < 0.0f)
	{
		Wrapped += 24.0f;
	}
	return Wrapped;
}

FLinearColor UCountyGraphicsDirectorSubsystem::KelvinToLinearColor(const float Kelvin)
{
	// Tanner Helland blackbody approximation clamped to physically useful lighting bounds.
	const float Temp = FMath::Clamp(Kelvin, 1000.0f, 40000.0f) / 100.0f;
	float R = 255.0f;
	float G = 255.0f;
	float B = 255.0f;

	if (Temp <= 66.0f)
	{
		R = 255.0f;
		G = 99.4708025861f * FMath::Loge(Temp) - 161.1195681661f;
		B = (Temp <= 19.0f) ? 0.0f : (138.5177312231f * FMath::Loge(Temp - 10.0f) - 305.0447927307f);
	}
	else
	{
		R = 329.698727446f * FMath::Pow(Temp - 60.0f, -0.1332047592f);
		G = 288.1221695283f * FMath::Pow(Temp - 60.0f, -0.0755148492f);
		B = 255.0f;
	}

	const FColor SRGB(
		static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(R), 0, 255)),
		static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(G), 0, 255)),
		static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(B), 0, 255)),
		255);

	return FLinearColor::FromSRGBColor(SRGB);
}

FCountyTimeOfDaySample UCountyGraphicsDirectorSubsystem::EvaluateTimeOfDay(const float Hours0To24)
{
	FCountyTimeOfDaySample Sample;
	Sample.TimeHours = NormalizeHours(Hours0To24);

	// Piece-wise smooth cosine interpolation through Kelvin keyframes.
	constexpr int32 NumKeys = UE_ARRAY_COUNT(GKelvinCurve);
	float Kelvin = GKelvinCurve[0].Kelvin;
	for (int32 i = 0; i < NumKeys - 1; ++i)
	{
		const FKelvinKeyframe& A = GKelvinCurve[i];
		const FKelvinKeyframe& B = GKelvinCurve[i + 1];
		if (Sample.TimeHours >= A.Hour && Sample.TimeHours <= B.Hour)
		{
			const float Span = FMath::Max(0.0001f, B.Hour - A.Hour);
			const float Alpha = (Sample.TimeHours - A.Hour) / Span;
			const float SmoothAlpha = 0.5f - 0.5f * FMath::Cos(Alpha * PI);
			Kelvin = FMath::Lerp(A.Kelvin, B.Kelvin, SmoothAlpha);
			break;
		}
	}

	Sample.ColorTemperatureKelvin = Kelvin;
	Sample.LightColor = KelvinToLinearColor(Kelvin);

	// Solar arc: peak elevation (+62 deg) at 12.5h, horizon crossing near 6.5h and 18.5h.
	const float SolarPhaseRad = ((Sample.TimeHours - 6.5f) / 12.0f) * PI;
	Sample.SunElevationDeg = FMath::Sin(SolarPhaseRad) * 62.0f;
	Sample.SunAzimuthDeg = FMath::Fmod(90.0f + (Sample.TimeHours - 6.5f) * 15.0f + 360.0f, 360.0f);
	Sample.bIsNight = (Sample.SunElevationDeg < -1.5f);

	const float DayFactor = FMath::Clamp((Sample.SunElevationDeg + 6.0f) / 38.0f, 0.0f, 1.0f);
	const float SmoothDay = DayFactor * DayFactor * (3.0f - 2.0f * DayFactor);

	// Intensity calibrated to project baseline (CountyOpeningSequence.cpp: day ~9.5, night ~0.75).
	Sample.LightIntensityLux = FMath::Lerp(0.75f, 10.5f, SmoothDay);
	Sample.SkyLightIntensity = FMath::Lerp(0.42f, 1.48f, SmoothDay);
	Sample.FogDensityScale = FMath::Lerp(1.65f, 0.90f, SmoothDay);

	return Sample;
}

void UCountyGraphicsDirectorSubsystem::SetTimeOfDayHours(const float Hours0To24)
{
	TimeOfDayHours = NormalizeHours(Hours0To24);
	CurrentTimeSample = EvaluateTimeOfDay(TimeOfDayHours);
	CacheSceneActors(false);
	ApplyLightingAndAtmosphere(TimeSinceSkyRecapture >= 1.5f);
}

void UCountyGraphicsDirectorSubsystem::SetTimeScale(const float GameMinutesPerRealSecond)
{
	TimeScaleMinutesPerSecond = FMath::Max(0.0f, GameMinutesPerRealSecond);
}

FString UCountyGraphicsDirectorSubsystem::GetWeatherDisplayName(const ECountyWeatherState State)
{
	switch (State)
	{
	case ECountyWeatherState::Clear:        return TEXT("Clear");
	case ECountyWeatherState::PartlyCloudy: return TEXT("Partly Cloudy");
	case ECountyWeatherState::Overcast:     return TEXT("Overcast");
	case ECountyWeatherState::Rain:         return TEXT("Rain");
	case ECountyWeatherState::HeavyFog:     return TEXT("Heavy Fog");
	case ECountyWeatherState::Storm:        return TEXT("Storm");
	default:                                return TEXT("Clear");
	}
}

FCountyWeatherParams UCountyGraphicsDirectorSubsystem::EvaluateWeatherParams(const ECountyWeatherState State)
{
	FCountyWeatherParams P;
	switch (State)
	{
	case ECountyWeatherState::Clear:
		P.FogDensity = 0.004f;
		P.FogHeightFalloff = 0.22f;
		P.FogScatteringDistribution = 0.20f;
		P.VolumetricFogDistance = 12000.0f;
		P.CloudCoverage = 0.15f;
		P.WindIntensity = 0.15f;
		P.RainIntensity = 0.0f;
		P.WetnessTarget = 0.0f;
		P.LightningChancePerSecond = 0.0f;
		P.ReverbWetness = 0.08f;
		P.SkyLightTintMultiplier = 1.0f;
		break;

	case ECountyWeatherState::PartlyCloudy:
		P.FogDensity = 0.006f;
		P.FogHeightFalloff = 0.20f;
		P.FogScatteringDistribution = 0.28f;
		P.VolumetricFogDistance = 11000.0f;
		P.CloudCoverage = 0.42f;
		P.WindIntensity = 0.28f;
		P.RainIntensity = 0.0f;
		P.WetnessTarget = 0.0f;
		P.LightningChancePerSecond = 0.0f;
		P.ReverbWetness = 0.12f;
		P.SkyLightTintMultiplier = 0.90f;
		break;

	case ECountyWeatherState::Overcast:
		P.FogDensity = 0.011f;
		P.FogHeightFalloff = 0.18f;
		P.FogScatteringDistribution = 0.40f;
		P.VolumetricFogDistance = 9000.0f;
		P.CloudCoverage = 0.78f;
		P.WindIntensity = 0.40f;
		P.RainIntensity = 0.0f;
		P.WetnessTarget = 0.10f;
		P.LightningChancePerSecond = 0.0f;
		P.ReverbWetness = 0.18f;
		P.SkyLightTintMultiplier = 0.68f;
		break;

	case ECountyWeatherState::Rain:
		P.FogDensity = 0.016f;
		P.FogHeightFalloff = 0.16f;
		P.FogScatteringDistribution = 0.52f;
		P.VolumetricFogDistance = 7500.0f;
		P.CloudCoverage = 0.88f;
		P.WindIntensity = 0.62f;
		P.RainIntensity = 0.72f;
		P.WetnessTarget = 0.85f;
		P.LightningChancePerSecond = 0.0f;
		P.ReverbWetness = 0.45f;
		P.SkyLightTintMultiplier = 0.56f;
		break;

	case ECountyWeatherState::HeavyFog:
		P.FogDensity = 0.042f;
		P.FogHeightFalloff = 0.12f;
		P.FogScatteringDistribution = 0.68f;
		P.VolumetricFogDistance = 5500.0f;
		P.CloudCoverage = 0.65f;
		P.WindIntensity = 0.18f;
		P.RainIntensity = 0.0f;
		P.WetnessTarget = 0.35f;
		P.LightningChancePerSecond = 0.0f;
		P.ReverbWetness = 0.38f;
		P.SkyLightTintMultiplier = 0.62f;
		break;

	case ECountyWeatherState::Storm:
		P.FogDensity = 0.024f;
		P.FogHeightFalloff = 0.14f;
		P.FogScatteringDistribution = 0.62f;
		P.VolumetricFogDistance = 6500.0f;
		P.CloudCoverage = 0.98f;
		P.WindIntensity = 0.95f;
		P.RainIntensity = 1.0f;
		P.WetnessTarget = 1.0f;
		P.LightningChancePerSecond = 0.14f;
		P.ReverbWetness = 0.72f;
		P.SkyLightTintMultiplier = 0.42f;
		break;
	}
	return P;
}

void UCountyGraphicsDirectorSubsystem::SetWeatherState(const ECountyWeatherState NewState, const bool bInstant)
{
	ActiveWeather = NewState;
	TargetWeatherParams = EvaluateWeatherParams(NewState);

	if (bInstant)
	{
		CurrentWeatherParams = TargetWeatherParams;
		WetnessFactor = TargetWeatherParams.WetnessTarget;
		CurrentWindIntensity = TargetWeatherParams.WindIntensity;
		CurrentRainIntensity = TargetWeatherParams.RainIntensity;
		CurrentCloudCoverage = TargetWeatherParams.CloudCoverage;
		CacheSceneActors(false);
		ApplyLightingAndAtmosphere(true);
	}
}

void UCountyGraphicsDirectorSubsystem::TriggerLightningFlash()
{
	LightningFlashIntensity = 1.0f;
	TimeSinceLastLightning = 0.0f;
}

void UCountyGraphicsDirectorSubsystem::UpdateStormLightning(const float DeltaTime)
{
	TimeSinceLastLightning += DeltaTime;

	if (LightningFlashIntensity > 0.0f)
	{
		LightningFlashIntensity *= FMath::Exp(-DeltaTime * 9.0f);
		if (LightningFlashIntensity < 0.002f)
		{
			LightningFlashIntensity = 0.0f;
		}
	}

	if (ActiveWeather == ECountyWeatherState::Storm && TimeSinceLastLightning >= 2.5f)
	{
		if (FMath::FRand() < TargetWeatherParams.LightningChancePerSecond * DeltaTime)
		{
			TriggerLightningFlash();
		}
	}
}

void UCountyGraphicsDirectorSubsystem::ApplyLightingAndAtmosphere(const bool bAllowSkyRecapture)
{
	if (ADirectionalLight* SunActor = SunLightActor.Get())
	{
		const float EffectivePitch = CurrentTimeSample.bIsNight
			? -FMath::Clamp(22.0f + 16.0f * FMath::Abs(FMath::Sin(CurrentTimeSample.TimeHours * PI / 12.0f)), 18.0f, 40.0f)
			: -FMath::Max(2.0f, CurrentTimeSample.SunElevationDeg);

		SunActor->SetActorRotation(FRotator(EffectivePitch, CurrentTimeSample.SunAzimuthDeg, 0.0f));

		if (UDirectionalLightComponent* SunComp = SunActor->FindComponentByClass<UDirectionalLightComponent>())
		{
			const float CloudDim = FMath::Lerp(1.0f, 0.35f, CurrentCloudCoverage);
			const float FlashBoost = LightningFlashIntensity * 8.0f;
			SunComp->SetIntensity(CurrentTimeSample.LightIntensityLux * CloudDim + FlashBoost);

			const FLinearColor FlashColor(0.82f, 0.90f, 1.0f);
			const FLinearColor FinalColor = FMath::Lerp(
				CurrentTimeSample.LightColor, FlashColor, FMath::Clamp(LightningFlashIntensity, 0.0f, 1.0f));
			SunComp->SetLightColor(FinalColor);
		}
	}

	if (ASkyLight* SkyActor = SkyLightActor.Get())
	{
		if (USkyLightComponent* SkyComp = SkyActor->FindComponentByClass<USkyLightComponent>())
		{
			const float FlashSkyBoost = LightningFlashIntensity * 1.4f;
			SkyComp->SetIntensity(
				CurrentTimeSample.SkyLightIntensity * CurrentWeatherParams.SkyLightTintMultiplier + FlashSkyBoost);
			SkyComp->SetLightColor(FMath::Lerp(FLinearColor::White, CurrentTimeSample.LightColor, 0.35f));

			if (bAllowSkyRecapture)
			{
				SkyComp->RecaptureSky();
				LastSkyRecaptureElevationDeg = CurrentTimeSample.SunElevationDeg;
				TimeSinceSkyRecapture = 0.0f;
			}
		}
	}

	if (AExponentialHeightFog* FogActor = HeightFogActor.Get())
	{
		if (UExponentialHeightFogComponent* FogComp = FogActor->FindComponentByClass<UExponentialHeightFogComponent>())
		{
			const float EffectiveDensity = FMath::Clamp(
				CurrentWeatherParams.FogDensity * CurrentTimeSample.FogDensityScale, 0.001f, 0.25f);
			FogComp->SetFogDensity(EffectiveDensity);
			FogComp->SetFogHeightFalloff(CurrentWeatherParams.FogHeightFalloff);
			FogComp->SetVolumetricFog(ActiveTier >= ECountyGraphicsTier::Medium);
			FogComp->SetVolumetricFogDistance(CurrentWeatherParams.VolumetricFogDistance);
			FogComp->SetVolumetricFogScatteringDistribution(CurrentWeatherParams.FogScatteringDistribution);

			const FLinearColor DayFog(0.55f, 0.72f, 0.95f);
			const FLinearColor NightFog(0.05f, 0.08f, 0.16f);
			const FLinearColor BaseFog = CurrentTimeSample.bIsNight ? NightFog : DayFog;
			const FLinearColor TintedFog = FMath::Lerp(BaseFog, CurrentTimeSample.LightColor * 0.7f, 0.25f);
			FogComp->SetFogInscatteringColor(TintedFog);
		}
	}

	if (UVolumetricCloudComponent* CloudComp = VolumetricCloudComp.Get())
	{
		const bool bShowClouds = (ActiveTier >= ECountyGraphicsTier::Medium) && (CurrentCloudCoverage > 0.01f);
		CloudComp->SetVisibility(bShowClouds);
	}
}

void UCountyGraphicsDirectorSubsystem::ApplyPostProcessSettings()
{
	SetFloatCVar(TEXT("r.Tonemapper.Sharpen"), FMath::Clamp(PostProcessProfile.SharpenAmount, 0.0f, 2.0f));

	APostProcessVolume* PPV = PostProcessVolumeActor.Get();
	if (!PPV)
	{
		return;
	}

	FPostProcessSettings& S = PPV->Settings;

	// Filmic ACES curve parameters (matches UE 5.9 default filmic tonemapper).
	S.bOverride_FilmSlope = true;
	S.bOverride_FilmToe = true;
	S.bOverride_FilmShoulder = true;
	S.bOverride_FilmBlackClip = true;
	S.bOverride_FilmWhiteClip = true;
	if (PostProcessProfile.bUseFilmicACES)
	{
		S.FilmSlope = 0.88f;
		S.FilmToe = 0.55f;
		S.FilmShoulder = 0.26f;
		S.FilmBlackClip = 0.0f;
		S.FilmWhiteClip = 0.04f;
	}
	else
	{
		S.FilmSlope = 1.0f;
		S.FilmToe = 0.45f;
		S.FilmShoulder = 0.30f;
		S.FilmBlackClip = 0.0f;
		S.FilmWhiteClip = 0.02f;
	}

	// EV100 Auto-Exposure (extended luminance range is active in DefaultEngine.ini).
	S.bOverride_AutoExposureMethod = true;
	S.AutoExposureMethod = EAutoExposureMethod::AEM_Histogram;
	S.bOverride_AutoExposureMinBrightness = true;
	S.AutoExposureMinBrightness = PostProcessProfile.AutoExposureMinEV100;
	S.bOverride_AutoExposureMaxBrightness = true;
	S.AutoExposureMaxBrightness = PostProcessProfile.AutoExposureMaxEV100;
	S.bOverride_AutoExposureBias = true;
	S.AutoExposureBias = PostProcessProfile.AutoExposureBias;

	// Local Exposure contrast scaling.
	S.bOverride_LocalExposureShadowContrastScale = true;
	S.LocalExposureShadowContrastScale = PostProcessProfile.LocalExposureShadowContrast;
	S.bOverride_LocalExposureHighlightContrastScale = true;
	S.LocalExposureHighlightContrastScale = PostProcessProfile.LocalExposureHighlightContrast;

	// Optical & lens stack.
	S.bOverride_BloomIntensity = true;
	S.BloomIntensity = FMath::Max(0.0f, PostProcessProfile.BloomIntensity);
	S.bOverride_VignetteIntensity = true;
	S.VignetteIntensity = FMath::Clamp(PostProcessProfile.VignetteIntensity, 0.0f, 1.0f);
	S.bOverride_SceneFringeIntensity = true;
	S.SceneFringeIntensity = FMath::Clamp(PostProcessProfile.ChromaticAberrationIntensity, 0.0f, 5.0f);
	S.bOverride_FilmGrainIntensity = true;
	S.FilmGrainIntensity = FMath::Clamp(PostProcessProfile.FilmGrainIntensity, 0.0f, 1.0f);

	// Depth of Field.
	S.bOverride_DepthOfFieldFocalDistance = PostProcessProfile.bDepthOfFieldEnabled;
	S.DepthOfFieldFocalDistance = FMath::Max(10.0f, PostProcessProfile.DepthOfFieldFocalDistance);
	S.bOverride_DepthOfFieldFstop = PostProcessProfile.bDepthOfFieldEnabled;
	S.DepthOfFieldFstop = FMath::Clamp(PostProcessProfile.DepthOfFieldFstop, 1.0f, 32.0f);
	S.bOverride_DepthOfFieldSensorWidth = PostProcessProfile.bDepthOfFieldEnabled;
	S.DepthOfFieldSensorWidth = 36.0f; // Full-frame 35mm reference

	// Color Grading & White Balance.
	S.bOverride_ColorSaturation = true;
	S.ColorSaturation = FVector4(
		PostProcessProfile.ColorSaturation,
		PostProcessProfile.ColorSaturation,
		PostProcessProfile.ColorSaturation,
		1.0f);
	S.bOverride_ColorContrast = true;
	S.ColorContrast = FVector4(
		PostProcessProfile.ColorContrast,
		PostProcessProfile.ColorContrast,
		PostProcessProfile.ColorContrast,
		1.0f);
	S.bOverride_WhiteTemp = true;
	S.WhiteTemp = FMath::Clamp(PostProcessProfile.WhiteBalanceTemp, 1500.0f, 15000.0f);
	S.bOverride_WhiteTint = true;
	S.WhiteTint = FMath::Clamp(PostProcessProfile.WhiteBalanceTint, -1.0f, 1.0f);

	// Motion Blur.
	S.bOverride_MotionBlurAmount = true;
	S.MotionBlurAmount = FMath::Clamp(PostProcessProfile.MotionBlurAmount, 0.0f, 1.0f);
}

void UCountyGraphicsDirectorSubsystem::SetPostProcessProfile(const FCountyPostProcessProfile& NewProfile)
{
	PostProcessProfile = NewProfile;
	CacheSceneActors(false);
	ApplyPostProcessSettings();
}

void UCountyGraphicsDirectorSubsystem::SetTonemapperFilmicACES(const bool bEnabled)
{
	PostProcessProfile.bUseFilmicACES = bEnabled;
	ApplyPostProcessSettings();
}

void UCountyGraphicsDirectorSubsystem::SetAutoExposureEV100(
	const float MinEV100, const float MaxEV100, const float Bias)
{
	PostProcessProfile.AutoExposureMinEV100 = FMath::Min(MinEV100, MaxEV100);
	PostProcessProfile.AutoExposureMaxEV100 = FMath::Max(MinEV100, MaxEV100);
	PostProcessProfile.AutoExposureBias = Bias;
	ApplyPostProcessSettings();
}

void UCountyGraphicsDirectorSubsystem::SetLocalExposureContrast(
	const float ShadowContrast, const float HighlightContrast)
{
	PostProcessProfile.LocalExposureShadowContrast = FMath::Clamp(ShadowContrast, 0.1f, 2.0f);
	PostProcessProfile.LocalExposureHighlightContrast = FMath::Clamp(HighlightContrast, 0.1f, 2.0f);
	ApplyPostProcessSettings();
}

void UCountyGraphicsDirectorSubsystem::SetBloomIntensity(const float Intensity)
{
	PostProcessProfile.BloomIntensity = FMath::Max(0.0f, Intensity);
	ApplyPostProcessSettings();
}

void UCountyGraphicsDirectorSubsystem::SetVignetteIntensity(const float Intensity)
{
	PostProcessProfile.VignetteIntensity = FMath::Clamp(Intensity, 0.0f, 1.0f);
	ApplyPostProcessSettings();
}

void UCountyGraphicsDirectorSubsystem::SetChromaticAberrationIntensity(const float Intensity)
{
	PostProcessProfile.ChromaticAberrationIntensity = FMath::Clamp(Intensity, 0.0f, 5.0f);
	ApplyPostProcessSettings();
}

void UCountyGraphicsDirectorSubsystem::SetFilmGrainIntensity(const float Intensity)
{
	PostProcessProfile.FilmGrainIntensity = FMath::Clamp(Intensity, 0.0f, 1.0f);
	ApplyPostProcessSettings();
}

void UCountyGraphicsDirectorSubsystem::SetDepthOfFieldEnabled(
	const bool bEnabled, const float FocalDistance, const float Fstop)
{
	PostProcessProfile.bDepthOfFieldEnabled = bEnabled;
	PostProcessProfile.DepthOfFieldFocalDistance = FMath::Max(10.0f, FocalDistance);
	PostProcessProfile.DepthOfFieldFstop = FMath::Clamp(Fstop, 1.0f, 32.0f);
	ApplyPostProcessSettings();
}

void UCountyGraphicsDirectorSubsystem::SetColorGrading(
	const float Saturation, const float Contrast, const float TemperatureKelvin, const float Tint)
{
	PostProcessProfile.ColorSaturation = FMath::Clamp(Saturation, 0.0f, 2.0f);
	PostProcessProfile.ColorContrast = FMath::Clamp(Contrast, 0.5f, 2.0f);
	PostProcessProfile.WhiteBalanceTemp = FMath::Clamp(TemperatureKelvin, 1500.0f, 15000.0f);
	PostProcessProfile.WhiteBalanceTint = FMath::Clamp(Tint, -1.0f, 1.0f);
	ApplyPostProcessSettings();
}

void UCountyGraphicsDirectorSubsystem::SetSharpening(const float SharpenAmount)
{
	PostProcessProfile.SharpenAmount = FMath::Clamp(SharpenAmount, 0.0f, 2.0f);
	ApplyPostProcessSettings();
}

void UCountyGraphicsDirectorSubsystem::SetMotionBlurAmount(const float Amount)
{
	PostProcessProfile.MotionBlurAmount = FMath::Clamp(Amount, 0.0f, 1.0f);
	ApplyPostProcessSettings();
}

void UCountyGraphicsDirectorSubsystem::SetCameraShakeClass(TSubclassOf<UCameraShakeBase> InShakeClass)
{
	ImpactShakeClass = InShakeClass;
}

void UCountyGraphicsDirectorSubsystem::TriggerImpactShake(const float Intensity, const float DurationSeconds)
{
	const float ClampedIntensity = FMath::Clamp(Intensity, 0.0f, 5.0f);
	const float ClampedDuration = FMath::Clamp(DurationSeconds, 0.05f, 3.0f);
	if (ClampedIntensity <= 0.0f)
	{
		return;
	}

	ShakeIntensity = FMath::Max(ShakeIntensity, ClampedIntensity);
	ShakeDuration = ClampedDuration;
	ShakeRemaining = FMath::Max(ShakeRemaining, ClampedDuration);
	ShakeElapsed = 0.0f;

	if (UWorld* World = GetWorld())
	{
		if (ImpactShakeClass)
		{
			if (APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0))
			{
				PC->ClientStartCameraShake(ImpactShakeClass, ClampedIntensity);
			}
		}
	}
}

void UCountyGraphicsDirectorSubsystem::UpdateCameraShake(const float DeltaTime)
{
	if (ShakeRemaining <= 0.0f)
	{
		CurrentShakeLocationOffset = FVector::ZeroVector;
		CurrentShakeRotationOffset = FRotator::ZeroRotator;
		ShakeIntensity = 0.0f;
		return;
	}

	ShakeRemaining = FMath::Max(0.0f, ShakeRemaining - DeltaTime);
	ShakeElapsed += DeltaTime;

	const float NormRemaining = (ShakeDuration > 0.001f) ? (ShakeRemaining / ShakeDuration) : 0.0f;
	const float Envelope = NormRemaining * NormRemaining * ShakeIntensity;

	CurrentShakeLocationOffset = FVector(
		FMath::Sin(ShakeElapsed * 53.0f) * 1.5f * Envelope,
		FMath::Cos(ShakeElapsed * 47.0f) * 2.2f * Envelope,
		FMath::Sin(ShakeElapsed * 61.0f) * 1.8f * Envelope);
	CurrentShakeRotationOffset = FRotator(
		FMath::Sin(ShakeElapsed * 43.0f) * 1.4f * Envelope,
		FMath::Cos(ShakeElapsed * 39.0f) * 1.0f * Envelope,
		FMath::Sin(ShakeElapsed * 57.0f) * 0.9f * Envelope);
}

void UCountyGraphicsDirectorSubsystem::GetCameraShakeOffset(
	FVector& OutLocationOffset, FRotator& OutRotationOffset) const
{
	OutLocationOffset = CurrentShakeLocationOffset;
	OutRotationOffset = CurrentShakeRotationOffset;
}

void UCountyGraphicsDirectorSubsystem::SetIndoorsOverride(const bool bUseOverride, const bool bIndoorsValue)
{
	bUseIndoorsOverride = bUseOverride;
	bIndoorsOverrideValue = bIndoorsValue;
}

void UCountyGraphicsDirectorSubsystem::UpdateIndoorOcclusionState()
{
	if (bUseIndoorsOverride)
	{
		bDetectedIndoors = bIndoorsOverrideValue;
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		bDetectedIndoors = false;
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!Pawn)
	{
		bDetectedIndoors = false;
		return;
	}

	const FVector Start = Pawn->GetActorLocation() + FVector(0.0f, 0.0f, 60.0f);
	const FVector End = Start + FVector(0.0f, 0.0f, 600.0f);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CountyGraphicsIndoorTrace), false, Pawn);
	FHitResult Hit;
	bDetectedIndoors = World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);
}

void UCountyGraphicsDirectorSubsystem::GetAmbientAudioMix(
	float& OutWind, float& OutRain, float& OutReverbWet, bool& bOutIndoors) const
{
	bOutIndoors = bUseIndoorsOverride ? bIndoorsOverrideValue : bDetectedIndoors;
	if (bOutIndoors)
	{
		OutWind = FMath::Clamp(CurrentWindIntensity * 0.18f, 0.0f, 1.0f);
		OutRain = FMath::Clamp(CurrentRainIntensity * 0.25f, 0.0f, 1.0f);
		OutReverbWet = FMath::Clamp(CurrentWeatherParams.ReverbWetness * 0.50f + 0.45f, 0.35f, 0.85f);
	}
	else
	{
		OutWind = FMath::Clamp(CurrentWindIntensity, 0.0f, 1.0f);
		OutRain = FMath::Clamp(CurrentRainIntensity, 0.0f, 1.0f);
		OutReverbWet = FMath::Clamp(CurrentWeatherParams.ReverbWetness, 0.0f, 1.0f);
	}
}

float UCountyGraphicsDirectorSubsystem::GetAudioLowPassCutoffHz() const
{
	const bool bIndoors = bUseIndoorsOverride ? bIndoorsOverrideValue : bDetectedIndoors;
	return bIndoors ? 1650.0f : 20000.0f;
}

void UCountyGraphicsDirectorSubsystem::SetTargetFrameBudgetMs(const float InTargetBudgetMs)
{
	Telemetry.TargetBudgetMs = FMath::Clamp(InTargetBudgetMs, 4.16f, 50.0f);
	Telemetry.BudgetStatus = ClassifyFrameBudget(Telemetry.FrameTimeMs, Telemetry.TargetBudgetMs);
	Telemetry.SuggestedScreenPercentage = ComputeSuggestedScreenPercentage(
		Telemetry.FrameTimeMs, Telemetry.TargetBudgetMs, ActiveTier);
}

ECountyFrameBudgetStatus UCountyGraphicsDirectorSubsystem::ClassifyFrameBudget(
	const float FrameTimeMs, const float TargetBudgetMs)
{
	const float SafeTarget = FMath::Max(1.0f, TargetBudgetMs);
	if (FrameTimeMs <= SafeTarget * 1.02f)
	{
		return ECountyFrameBudgetStatus::Healthy;
	}
	if (FrameTimeMs <= SafeTarget * 1.20f)
	{
		return ECountyFrameBudgetStatus::Watch;
	}
	return ECountyFrameBudgetStatus::OverBudget;
}

float UCountyGraphicsDirectorSubsystem::ComputeSuggestedScreenPercentage(
	const float FrameTimeMs, const float TargetBudgetMs, const ECountyGraphicsTier Tier)
{
	const float MinPct = GetMinScreenPercentageForTier(Tier);
	const float BasePct = GetBaseScreenPercentageForTier(Tier);
	const float SafeTarget = FMath::Max(1.0f, TargetBudgetMs);
	const float SafeFrame = FMath::Max(1.0f, FrameTimeMs);

	// Approximate pixel-cost scaling: ScreenPercentage scales with sqrt(Target / Frame).
	const float Ratio = FMath::Sqrt(SafeTarget / SafeFrame);
	const float Scaled = BasePct * FMath::Clamp(Ratio, 0.65f, 1.15f);
	return FMath::Clamp(FMath::RoundToFloat(Scaled), MinPct, 100.0f);
}

void UCountyGraphicsDirectorSubsystem::RecordFrameSample(const float DeltaTimeSeconds)
{
	if (DeltaTimeSeconds <= 0.0001f || DeltaTimeSeconds > 2.0f)
	{
		return;
	}

	const float SampleMs = DeltaTimeSeconds * 1000.0f;
	if (!bHasFrameSample)
	{
		Telemetry.FrameTimeMs = SampleMs;
		bHasFrameSample = true;
	}
	else
	{
		// Exponential moving average (smooths single-frame GC/IO spikes).
		Telemetry.FrameTimeMs = FMath::Lerp(Telemetry.FrameTimeMs, SampleMs, 0.12f);
	}

	Telemetry.SmoothedFPS = 1000.0f / FMath::Max(0.1f, Telemetry.FrameTimeMs);
	Telemetry.BudgetStatus = ClassifyFrameBudget(Telemetry.FrameTimeMs, Telemetry.TargetBudgetMs);
	Telemetry.ActiveTier = ActiveTier;
	Telemetry.bHardwareRayTracingEnabled = bHardwareRayTracingEnabled;
	Telemetry.SuggestedScreenPercentage = ComputeSuggestedScreenPercentage(
		Telemetry.FrameTimeMs, Telemetry.TargetBudgetMs, ActiveTier);
}

void UCountyGraphicsDirectorSubsystem::ApplyDynamicResolutionSuggestion()
{
	SetFloatCVar(TEXT("r.ScreenPercentage"), Telemetry.SuggestedScreenPercentage);
}
