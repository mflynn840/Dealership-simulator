// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CountyGraphicsDirectorSubsystem.generated.h"

class ADirectionalLight;
class AExponentialHeightFog;
class APostProcessVolume;
class ASkyLight;
class UCameraShakeBase;
class UVolumetricCloudComponent;

/** Runtime graphics scalability preset driving UE 5.9 rendering CVars and post-processing. */
UENUM(BlueprintType)
enum class ECountyGraphicsTier : uint8
{
	Low,
	Medium,
	High,
	Epic,
	Cinematic
};

/** Dynamic weather state driving fog, clouds, wind, rain wetness, storm flashes, and audio mix. */
UENUM(BlueprintType)
enum class ECountyWeatherState : uint8
{
	Clear,
	PartlyCloudy,
	Overcast,
	Rain,
	HeavyFog,
	Storm
};

/** Frame budget classification relative to the active target frame time (default 16.67 ms / 60 FPS). */
UENUM(BlueprintType)
enum class ECountyFrameBudgetStatus : uint8
{
	Healthy,
	Watch,
	OverBudget
};

/** Key-value console variable entry produced by a graphics tier preset. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyGraphicsCVarSetting
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics")
	FString Name;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics")
	FString Value;

	FCountyGraphicsCVarSetting() = default;
	FCountyGraphicsCVarSetting(const FString& InName, const FString& InValue)
		: Name(InName), Value(InValue)
	{
	}
};

/** Evaluated physical Time-of-Day lighting parameters for a given 24-hour clock value. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyTimeOfDaySample
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|TimeOfDay")
	float TimeHours = 10.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|TimeOfDay")
	float SunElevationDeg = 48.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|TimeOfDay")
	float SunAzimuthDeg = 148.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|TimeOfDay")
	float ColorTemperatureKelvin = 5700.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|TimeOfDay")
	FLinearColor LightColor = FLinearColor::White;

	/** Calibrated to Lvl_CountyDrivingSandbox directional light intensity scale (day ~9.5, night ~0.75). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|TimeOfDay")
	float LightIntensityLux = 9.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|TimeOfDay")
	float SkyLightIntensity = 1.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|TimeOfDay")
	float FogDensityScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|TimeOfDay")
	bool bIsNight = false;
};

/** Target atmosphere, surface wetness, storm, and acoustic parameters for a weather state. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyWeatherParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|Weather")
	float FogDensity = 0.004f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|Weather")
	float FogHeightFalloff = 0.22f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|Weather")
	float FogScatteringDistribution = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|Weather")
	float VolumetricFogDistance = 12000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|Weather")
	float CloudCoverage = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|Weather")
	float WindIntensity = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|Weather")
	float RainIntensity = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|Weather")
	float WetnessTarget = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|Weather")
	float LightningChancePerSecond = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|Weather")
	float ReverbWetness = 0.08f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|Weather")
	float SkyLightTintMultiplier = 1.0f;
};

/** Post-processing and camera grading profile pushed onto the runtime unbound APostProcessVolume. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPostProcessProfile
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Graphics|PostProcess")
	bool bUseFilmicACES = true;

	/** EV100 exposure bounds (valid with r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange=true). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Graphics|PostProcess")
	float AutoExposureMinEV100 = -2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Graphics|PostProcess")
	float AutoExposureMaxEV100 = 14.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Graphics|PostProcess")
	float AutoExposureBias = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Graphics|PostProcess")
	float LocalExposureShadowContrast = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Graphics|PostProcess")
	float LocalExposureHighlightContrast = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Graphics|PostProcess")
	float BloomIntensity = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Graphics|PostProcess")
	float VignetteIntensity = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Graphics|PostProcess")
	float ChromaticAberrationIntensity = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Graphics|PostProcess")
	float FilmGrainIntensity = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Graphics|PostProcess")
	bool bDepthOfFieldEnabled = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Graphics|PostProcess")
	float DepthOfFieldFocalDistance = 1200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Graphics|PostProcess")
	float DepthOfFieldFstop = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Graphics|PostProcess")
	float ColorSaturation = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Graphics|PostProcess")
	float ColorContrast = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Graphics|PostProcess")
	float WhiteBalanceTemp = 6500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Graphics|PostProcess")
	float WhiteBalanceTint = 0.0f;

	/** Applied via r.Tonemapper.Sharpen CVar (0.0 .. 2.0). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Graphics|PostProcess")
	float SharpenAmount = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Graphics|PostProcess")
	float MotionBlurAmount = 0.0f;
};

/** Rolling frame-time and budget telemetry snapshot. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyFrameTelemetry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|Performance")
	float SmoothedFPS = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|Performance")
	float FrameTimeMs = 16.6667f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|Performance")
	float TargetBudgetMs = 16.6667f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|Performance")
	ECountyFrameBudgetStatus BudgetStatus = ECountyFrameBudgetStatus::Healthy;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|Performance")
	ECountyGraphicsTier ActiveTier = ECountyGraphicsTier::High;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|Performance")
	float SuggestedScreenPercentage = 85.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Graphics|Performance")
	bool bHardwareRayTracingEnabled = false;
};

/**
 * Runtime Graphics Director for Enterprise County (UE 5.9).
 *
 * Drives scalability CVars, Lumen GI/Reflections, Virtual Shadow Maps, TSR/DynRes,
 * optional Hardware Ray Tracing, physical Time-of-Day Kelvin curve, dynamic weather
 * (fog, clouds, wind, rain wetness, storm lightning), unbound post-processing,
 * ambient audio/reverb occlusion mix state, procedural camera shake, and frame telemetry.
 *
 * Default clock starts at 10.5h (10:30 AM daylight) with TimeScale=0.0f so automated tests
 * and authored cinematics remain deterministic until SetTimeScale(>0) is enabled.
 */
UCLASS()
class TP_THIRDPERSON_API UCountyGraphicsDirectorSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	// --- Graphics Quality Presets & Ray Tracing ---

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Graphics")
	void SetGraphicsTier(ECountyGraphicsTier NewTier, bool bApplyCVars = true);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Graphics")
	ECountyGraphicsTier GetGraphicsTier() const { return ActiveTier; }

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Graphics")
	void SetHardwareRayTracingEnabled(bool bEnabled, bool bApplyCVars = true);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Graphics")
	bool IsHardwareRayTracingEnabled() const { return bHardwareRayTracingEnabled; }

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Graphics")
	int32 GetLastAppliedCVarCount() const { return LastAppliedCVarCount; }

	/** Pure CVar table generator for the requested preset and optional HWRT flag. */
	static TArray<FCountyGraphicsCVarSetting> BuildPresetCVars(ECountyGraphicsTier Tier, bool bHardwareRayTracing);

	/** Pure human-readable tier label. */
	static FString GetTierDisplayName(ECountyGraphicsTier Tier);

	// --- Time-of-Day Engine ---

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|TimeOfDay")
	void SetTimeOfDayHours(float Hours0To24);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|TimeOfDay")
	float GetTimeOfDayHours() const { return TimeOfDayHours; }

	/** Sets clock rate in in-game minutes per real second (0 pauses progression). */
	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|TimeOfDay")
	void SetTimeScale(float GameMinutesPerRealSecond);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|TimeOfDay")
	float GetTimeScale() const { return TimeScaleMinutesPerSecond; }

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|TimeOfDay")
	FCountyTimeOfDaySample GetCurrentTimeOfDaySample() const { return CurrentTimeSample; }

	/** Converts blackbody temperature in Kelvin (1000..40000) to linear RGB using Tanner Helland curve. */
	static FLinearColor KelvinToLinearColor(float Kelvin);

	/** Pure evaluation of sun elevation, azimuth, Kelvin curve, intensity, skylight, and fog scale. */
	static FCountyTimeOfDaySample EvaluateTimeOfDay(float Hours0To24);

	// --- Weather System ---

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Weather")
	void SetWeatherState(ECountyWeatherState NewState, bool bInstant = false);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Weather")
	ECountyWeatherState GetWeatherState() const { return ActiveWeather; }

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Weather")
	float GetWetnessFactor() const { return WetnessFactor; }

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Weather")
	float GetCurrentWindIntensity() const { return CurrentWindIntensity; }

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Weather")
	float GetCurrentRainIntensity() const { return CurrentRainIntensity; }

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Weather")
	float GetCurrentCloudCoverage() const { return CurrentCloudCoverage; }

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Weather")
	float GetLightningFlashIntensity() const { return LightningFlashIntensity; }

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Weather")
	void TriggerLightningFlash();

	/** Pure lookup of atmosphere, wetness, wind, rain, lightning, and reverb parameters. */
	static FCountyWeatherParams EvaluateWeatherParams(ECountyWeatherState State);

	/** Pure human-readable weather label. */
	static FString GetWeatherDisplayName(ECountyWeatherState State);

	// --- Post-Processing & Camera Suite ---

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|PostProcess")
	void SetPostProcessProfile(const FCountyPostProcessProfile& NewProfile);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|PostProcess")
	const FCountyPostProcessProfile& GetPostProcessProfile() const { return PostProcessProfile; }

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|PostProcess")
	void SetTonemapperFilmicACES(bool bEnabled);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|PostProcess")
	void SetAutoExposureEV100(float MinEV100, float MaxEV100, float Bias);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|PostProcess")
	void SetLocalExposureContrast(float ShadowContrast, float HighlightContrast);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|PostProcess")
	void SetBloomIntensity(float Intensity);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|PostProcess")
	void SetVignetteIntensity(float Intensity);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|PostProcess")
	void SetChromaticAberrationIntensity(float Intensity);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|PostProcess")
	void SetFilmGrainIntensity(float Intensity);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|PostProcess")
	void SetDepthOfFieldEnabled(bool bEnabled, float FocalDistance = 1200.0f, float Fstop = 4.0f);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|PostProcess")
	void SetColorGrading(float Saturation, float Contrast, float TemperatureKelvin, float Tint);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|PostProcess")
	void SetSharpening(float SharpenAmount);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|PostProcess")
	void SetMotionBlurAmount(float Amount);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Camera")
	void SetCameraShakeClass(TSubclassOf<UCameraShakeBase> InShakeClass);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Camera")
	void TriggerImpactShake(float Intensity, float DurationSeconds = 0.25f);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Camera")
	void GetCameraShakeOffset(FVector& OutLocationOffset, FRotator& OutRotationOffset) const;

	// --- Audio / Atmosphere Mix State ---

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Audio")
	void SetIndoorsOverride(bool bUseOverride, bool bIndoorsValue = false);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Audio")
	void GetAmbientAudioMix(float& OutWind, float& OutRain, float& OutReverbWet, bool& bOutIndoors) const;

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Audio")
	float GetAudioLowPassCutoffHz() const;

	// --- Performance & Frame Budget Telemetry ---

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Performance")
	void SetTargetFrameBudgetMs(float InTargetBudgetMs);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Performance")
	void RecordFrameSample(float DeltaTimeSeconds);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Performance")
	FCountyFrameTelemetry GetFrameTelemetry() const { return Telemetry; }

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Performance")
	void ApplyDynamicResolutionSuggestion();

	static ECountyFrameBudgetStatus ClassifyFrameBudget(float FrameTimeMs, float TargetBudgetMs = 16.6667f);
	static float ComputeSuggestedScreenPercentage(float FrameTimeMs, float TargetBudgetMs, ECountyGraphicsTier Tier);

	/** Forces re-discovery of scene lighting/fog/cloud/post-process actors and applies current state. */
	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Graphics")
	void RefreshSceneActorsAndApply();

private:
	void CacheSceneActors(bool bAllowSpawnPostProcessVolume);
	void ApplyCVarList(const TArray<FCountyGraphicsCVarSetting>& Settings);
	void SetFloatCVar(const FString& Name, float Value);
	void ApplyLightingAndAtmosphere(bool bAllowSkyRecapture);
	void ApplyPostProcessSettings();
	void UpdateIndoorOcclusionState();
	void UpdateCameraShake(float DeltaTime);
	void UpdateStormLightning(float DeltaTime);
	static float NormalizeHours(float RawHours);

	// Scene actor bindings (re-discovered lazily if stale).
	TWeakObjectPtr<ADirectionalLight> SunLightActor;
	TWeakObjectPtr<ASkyLight> SkyLightActor;
	TWeakObjectPtr<AExponentialHeightFog> HeightFogActor;
	TWeakObjectPtr<APostProcessVolume> PostProcessVolumeActor;
	TWeakObjectPtr<UVolumetricCloudComponent> VolumetricCloudComp;

	// Quality & RT state
	ECountyGraphicsTier ActiveTier = ECountyGraphicsTier::High;
	bool bHardwareRayTracingEnabled = false;
	int32 LastAppliedCVarCount = 0;

	// Time-of-day state
	float TimeOfDayHours = 10.5f;
	float TimeScaleMinutesPerSecond = 0.0f;
	FCountyTimeOfDaySample CurrentTimeSample;
	float LastSkyRecaptureElevationDeg = -999.0f;
	float TimeSinceSkyRecapture = 10.0f;

	// Weather state
	ECountyWeatherState ActiveWeather = ECountyWeatherState::Clear;
	FCountyWeatherParams CurrentWeatherParams;
	FCountyWeatherParams TargetWeatherParams;
	float WetnessFactor = 0.0f;
	float CurrentWindIntensity = 0.15f;
	float CurrentRainIntensity = 0.0f;
	float CurrentCloudCoverage = 0.15f;
	float LightningFlashIntensity = 0.0f;
	float TimeSinceLastLightning = 10.0f;

	// Post-process & camera shake state
	FCountyPostProcessProfile PostProcessProfile;
	UPROPERTY(Transient)
	TSubclassOf<UCameraShakeBase> ImpactShakeClass;
	float ShakeIntensity = 0.0f;
	float ShakeRemaining = 0.0f;
	float ShakeDuration = 0.25f;
	float ShakeElapsed = 0.0f;
	FVector CurrentShakeLocationOffset = FVector::ZeroVector;
	FRotator CurrentShakeRotationOffset = FRotator::ZeroRotator;

	// Audio / occlusion state
	bool bUseIndoorsOverride = false;
	bool bIndoorsOverrideValue = false;
	bool bDetectedIndoors = false;
	float IndoorCheckCooldown = 0.0f;

	// Frame telemetry state
	FCountyFrameTelemetry Telemetry;
	bool bHasFrameSample = false;
};