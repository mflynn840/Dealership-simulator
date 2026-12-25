// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CountyAudioAndMixDirector.generated.h"

/** Physical surface types driving the footstep & tire foley matrix (11 surfaces). */
UENUM(BlueprintType)
enum class ECountyAudioSurfaceType : uint8
{
	Asphalt,
	Concrete,
	Gravel,
	Dirt,
	Grass,
	Mud,
	Wood,
	Tile,
	Metal,
	Snow,
	Water
};

/** Weather-induced surface acoustic state modifying pitch, brightness, and splash layers. */
UENUM(BlueprintType)
enum class ECountyAudioSurfaceCondition : uint8
{
	Dry,
	Wet,
	Snowy,
	Icy
};

/** Foley interaction trigger types mapped onto surface entries. */
UENUM(BlueprintType)
enum class ECountyAudioFoleyAction : uint8
{
	FootstepWalk,
	FootstepRun,
	FootstepLanding,
	TireRoll,
	TireSkid,
	TireSplash
};

/** 3D distance attenuation curves supported by the acoustic helper suite. */
UENUM(BlueprintType)
enum class ECountyAudioRolloffModel : uint8
{
	Inverse,
	Linear,
	Logarithmic
};

/** Environmental reverb zone presets tuned for Enterprise County interiors and exteriors. */
UENUM(BlueprintType)
enum class ECountyReverbZonePreset : uint8
{
	OutdoorOpen,
	StreetCanyon,
	TownHallMarble,
	DinerWarm,
	GarageConcrete,
	WarehouseCavern,
	MotelCarpet,
	ForestCanopy,
	UnderwaterMuffled,
	TunnelEcho,
	PrisonCell,
	RainCarInterior
};

/** Adaptive music & ambience director states driving stem crossfade weights. */
UENUM(BlueprintType)
enum class ECountyAudioMusicLayer : uint8
{
	Calm,
	DayTown,
	GoldenHour,
	NightChill,
	BusinessRush,
	Rainy,
	Pursuit,
	Tension,
	Combat,
	Funeral,
	Victory
};

/** Priority ducking triggers temporarily lowering competing audio buses. */
UENUM(BlueprintType)
enum class ECountyAudioDuckingSource : uint8
{
	Dialogue,
	PhoneCall,
	Siren,
	Radio,
	Alert
};

/** User-facing and runtime mix buses supporting linear and decibel gain control. */
UENUM(BlueprintType)
enum class ECountyAudioBus : uint8
{
	Master,
	Music,
	SFX,
	Voice,
	Radio,
	Ambience,
	Vehicles,
	UI
};

/** Evaluated footstep or tire foley response parameters ready for MetaSound/SoundCue playback. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyAudioFoleyResponse
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Foley")
	ECountyAudioSurfaceType Surface = ECountyAudioSurfaceType::Asphalt;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Foley")
	ECountyAudioSurfaceCondition Condition = ECountyAudioSurfaceCondition::Dry;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Foley")
	ECountyAudioFoleyAction Action = ECountyAudioFoleyAction::FootstepWalk;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Foley")
	float PitchMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Foley")
	float GainLinear = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Foley")
	float LowPassCutoffHz = 18000.0f;

	/** Secondary wet/slush/splash accent layer gain [0..1]. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Foley")
	float SplashLayerGain = 0.0f;

	/** Secondary crunch/gravel/snow granule layer gain [0..1]. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Foley")
	float GranuleLayerGain = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Foley")
	float EstimatedNoiseRadiusCm = 900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Foley")
	FString CueTag;
};

/** Baseline foley table entry for one physical surface type. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyAudioSurfaceProfile
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Foley")
	ECountyAudioSurfaceType Surface = ECountyAudioSurfaceType::Asphalt;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Foley")
	float FootstepBaseGain = 0.72f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Foley")
	float FootstepBasePitch = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Foley")
	float TireRollBaseGain = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Foley")
	float TireSkidBaseGain = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Foley")
	float TireBasePitch = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Foley")
	float BaseBrightnessHz = 14000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Foley")
	float PitchRandomRange = 0.06f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Foley")
	float GainRandomRange = 0.08f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Foley")
	float NoiseRadiusScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Foley")
	float GranuleFactor = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Foley")
	bool bPorousForWetness = true;
};

/** Acoustic occlusion, air-absorption, Doppler, and distance attenuation result. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyAudio3DSpatialResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Spatial")
	float DistanceCm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Spatial")
	float DistanceGainLinear = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Spatial")
	float OcclusionGainLinear = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Spatial")
	float CombinedGainLinear = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Spatial")
	float CombinedGainDb = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Spatial")
	float OcclusionLowPassHz = 20000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Spatial")
	float AirAbsorptionLowPassHz = 20000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Spatial")
	float FinalLowPassHz = 20000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Spatial")
	float DopplerPitchRatio = 1.0f;
};

/** Physical reverberation parameters for an acoustic zone preset. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyReverbPresetParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Reverb")
	ECountyReverbZonePreset Preset = ECountyReverbZonePreset::OutdoorOpen;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Reverb")
	FString DisplayName;

	/** Reverberation decay time RT60 in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Reverb", meta=(ClampMin="0.05", ClampMax="12.0"))
	float RT60Seconds = 0.35f;

	/** Wet send level [0..1]. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Reverb", meta=(ClampMin="0.0", ClampMax="1.0"))
	float WetMix = 0.10f;

	/** Initial reflection gap in milliseconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Reverb", meta=(ClampMin="0.0", ClampMax="250.0"))
	float PreDelayMs = 18.0f;

	/** High-frequency decay damping factor [0 = bright, 1 = heavily damped]. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Reverb", meta=(ClampMin="0.0", ClampMax="1.0"))
	float HFDamping = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Reverb", meta=(ClampMin="0.0", ClampMax="1.0"))
	float Diffusion = 0.72f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Reverb", meta=(ClampMin="0.0", ClampMax="1.0"))
	float Density = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Reverb", meta=(ClampMin="0.0", ClampMax="1.0"))
	float EarlyReflectionsGain = 0.30f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Reverb", meta=(ClampMin="0.0", ClampMax="1.0"))
	float LateReverbGain = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Reverb", meta=(ClampMin="150.0", ClampMax="20000.0"))
	float LowPassCutoffHz = 12000.0f;

	/** Normalized conceptual room size [0 = tiny booth, 1 = cavern/open canyon]. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Reverb", meta=(ClampMin="0.0", ClampMax="1.0"))
	float RoomSizeNormalized = 0.65f;
};

/** Six-stem adaptive music mix weights corresponding to an intensity layer. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyAudioMusicStemWeights
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Music", meta=(ClampMin="0.0", ClampMax="1.0"))
	float Pad = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Music", meta=(ClampMin="0.0", ClampMax="1.0"))
	float Bass = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Music", meta=(ClampMin="0.0", ClampMax="1.0"))
	float Percussion = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Music", meta=(ClampMin="0.0", ClampMax="1.0"))
	float Melody = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Music", meta=(ClampMin="0.0", ClampMax="1.0"))
	float AmbienceBed = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Music", meta=(ClampMin="0.0", ClampMax="1.0"))
	float TensionPulse = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Music")
	float SuggestedBPM = 78.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Music")
	float CrossfadeSpeed = 0.85f;
};

/** Priority ducking rule specifying target attenuation dB and attack/release envelopes. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyAudioDuckingRule
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Mix")
	ECountyAudioDuckingSource Source = ECountyAudioDuckingSource::Dialogue;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Mix")
	int32 Priority = 10;

	/** Target attenuation in negative dB applied to Music bus. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Mix")
	float MusicDuckDb = -10.0f;

	/** Target attenuation in negative dB applied to Radio bus. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Mix")
	float RadioDuckDb = -12.0f;

	/** Target attenuation in negative dB applied to SFX/Vehicles/Ambience buses. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Mix")
	float WorldDuckDb = -4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Mix", meta=(ClampMin="0.02"))
	float AttackSeconds = 0.14f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Mix", meta=(ClampMin="0.05"))
	float ReleaseSeconds = 0.55f;
};

/** Single mixer bus volume/mute state with cached effective linear and dB gain. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyAudioBusState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Mix")
	ECountyAudioBus Bus = ECountyAudioBus::Master;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Mix", meta=(ClampMin="0.0", ClampMax="1.5"))
	float UserVolumeLinear = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio|Mix")
	bool bMuted = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Mix")
	float DuckingOffsetDb = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Mix")
	float EffectiveLinearGain = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio|Mix")
	float EffectiveDb = 0.0f;
};

/**
 * Adaptive Audio, Surface Foley Matrix, 3D Acoustic Physics, Reverb Zone,
 * Ducking & Multi-Bus Volume Mixer Subsystem (UE 5.9).
 *
 * Persists across map transitions as a UGameInstanceSubsystem so user volume curves,
 * ducking envelopes, and music crossfades stay completely seamless.
 */
UCLASS()
class TP_THIRDPERSON_API UCountyAudioAndMixDirector : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// --- Surface Foley Matrix ---

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Audio")
	FCountyAudioFoleyResponse EvaluateFoley(
		ECountyAudioSurfaceType Surface,
		ECountyAudioSurfaceCondition Condition,
		ECountyAudioFoleyAction Action,
		float NormalizedSpeed01 = 0.5f,
		int32 RandomSeed = 1337) const;

	static FCountyAudioSurfaceProfile GetSurfaceFoleyProfile(ECountyAudioSurfaceType Surface);
	static FString GetSurfaceDisplayName(ECountyAudioSurfaceType Surface);

	// --- 3D Acoustic Physics Helpers ---

	/** Physical Doppler pitch ratio f_obs / f_src (clamped safely to avoid divide-by-zero / Mach singularities). */
	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Audio")
	static float ComputeDopplerShiftRatio(
		const FVector& SourcePos,
		const FVector& SourceVelocityCmS,
		const FVector& ObserverPos,
		const FVector& ObserverVelocityCmS,
		float SpeedOfSoundMS = 343.0f,
		float DopplerStrength = 1.0f);

	/** Evaluates distance attenuation across Inverse, Linear, and Logarithmic rolloff curves. */
	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Audio")
	static float EvaluateDistanceRolloff(
		float DistanceCm,
		float InnerRadiusCm,
		float MaxDistanceCm,
		ECountyAudioRolloffModel Model = ECountyAudioRolloffModel::Inverse);

	/** Computes LPF cutoff Hz and linear gain attenuation from normalized occlusion & obstruction [0..1]. */
	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Audio")
	static void EvaluateAcousticOcclusion(
		float Occlusion01,
		float Obstruction01,
		float& OutLowPassHz,
		float& OutGainLinear);

	/** Approximates atmospheric high-frequency air absorption cutoff Hz given distance and humidity. */
	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Audio")
	static float EvaluateAirAbsorptionCutoffHz(float DistanceCm, float RelativeHumidity01 = 0.5f);

	/** Composite 3D acoustic helper combining distance, occlusion, air absorption, and Doppler. */
	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Audio")
	static FCountyAudio3DSpatialResult Evaluate3DAcousticPoint(
		const FVector& SourcePos,
		const FVector& SourceVelocityCmS,
		const FVector& ObserverPos,
		const FVector& ObserverVelocityCmS,
		float InnerRadiusCm,
		float MaxDistanceCm,
		ECountyAudioRolloffModel RolloffModel,
		float Occlusion01,
		float Obstruction01,
		float Humidity01 = 0.5f,
		float DopplerStrength = 1.0f);

	// --- Reverb Zone Presets ---

	static FCountyReverbPresetParams GetReverbPreset(ECountyReverbZonePreset Preset);
	static FCountyReverbPresetParams BlendReverbPresets(
		const FCountyReverbPresetParams& A,
		const FCountyReverbPresetParams& B,
		float Alpha01);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Audio")
	void SetTargetReverbZone(ECountyReverbZonePreset Preset, float CrossfadeSpeed = 1.5f);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Audio")
	ECountyReverbZonePreset GetTargetReverbZone() const { return TargetReverbPreset; }

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Audio")
	const FCountyReverbPresetParams& GetActiveReverbParams() const { return ActiveReverbParams; }

	// --- Adaptive Music & Ambience Director ---

	static FCountyAudioMusicStemWeights GetMusicLayerStemWeights(ECountyAudioMusicLayer Layer);
	static FString GetMusicLayerDisplayName(ECountyAudioMusicLayer Layer);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Audio")
	void SetMusicLayer(ECountyAudioMusicLayer NewLayer, bool bInstant = false);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Audio")
	ECountyAudioMusicLayer GetActiveMusicLayer() const { return ActiveMusicLayer; }

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Audio")
	const FCountyAudioMusicStemWeights& GetCurrentMusicStemWeights() const { return CurrentStemWeights; }

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Audio")
	const FCountyAudioMusicStemWeights& GetTargetMusicStemWeights() const { return TargetStemWeights; }

	// --- Ducking Rules & User Bus Mixer ---

	static FCountyAudioDuckingRule GetDefaultDuckingRule(ECountyAudioDuckingSource Source);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Audio")
	void SetDuckingActive(ECountyAudioDuckingSource Source, bool bActive);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Audio")
	bool IsDuckingActive(ECountyAudioDuckingSource Source) const;

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Audio")
	void SetBusVolumeLinear(ECountyAudioBus Bus, float VolumeLinear);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Audio")
	void SetBusVolumeDb(ECountyAudioBus Bus, float VolumeDb);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Audio")
	void SetBusMuted(ECountyAudioBus Bus, bool bMuted);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Audio")
	FCountyAudioBusState GetBusState(ECountyAudioBus Bus) const;

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Audio")
	float GetEffectiveBusGainLinear(ECountyAudioBus Bus) const;

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Audio")
	static float LinearToDecibels(float LinearGain);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Audio")
	static float DecibelsToLinear(float Decibels);

	/** Advances reverb crossfades, adaptive music stem interpolation, and ducking envelopes. */
	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Audio")
	void AdvanceMix(float DeltaSeconds);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Audio")
	FString BuildMixDebugSummary() const;

private:
	void InitDefaults();
	void RecomputeEffectiveBusGains();
	static float DeterministicSignedUnit(int32 Seed, int32 Salt);

	TMap<ECountyAudioBus, FCountyAudioBusState> BusStates;
	TMap<ECountyAudioDuckingSource, FCountyAudioDuckingRule> DuckingRules;
	TMap<ECountyAudioDuckingSource, bool> ActiveDuckingFlags;

	ECountyAudioMusicLayer ActiveMusicLayer = ECountyAudioMusicLayer::Calm;
	FCountyAudioMusicStemWeights CurrentStemWeights;
	FCountyAudioMusicStemWeights TargetStemWeights;

	ECountyReverbZonePreset TargetReverbPreset = ECountyReverbZonePreset::OutdoorOpen;
	FCountyReverbPresetParams ActiveReverbParams;
	FCountyReverbPresetParams TargetReverbParams;
	float ReverbCrossfadeSpeed = 1.5f;

	float CurrentMusicDuckDb = 0.0f;
	float CurrentRadioDuckDb = 0.0f;
	float CurrentWorldDuckDb = 0.0f;
};
