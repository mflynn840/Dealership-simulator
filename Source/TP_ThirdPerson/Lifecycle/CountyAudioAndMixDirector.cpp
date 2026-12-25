// Copyright Epic Games, Inc. All Rights Reserved.

#include "Lifecycle/CountyAudioAndMixDirector.h"

#include "Math/UnrealMathUtility.h"

namespace CountyAudioConstants
{
	constexpr float MinDbFloor = -80.0f;
	constexpr float MinLinearEpsilon = 1e-4f;
	constexpr float MaxDopplerRatio = 2.0f;
	constexpr float MinDopplerRatio = 0.5f;
}

void UCountyAudioAndMixDirector::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	InitDefaults();
}

void UCountyAudioAndMixDirector::Deinitialize()
{
	BusStates.Empty();
	DuckingRules.Empty();
	ActiveDuckingFlags.Empty();
	Super::Deinitialize();
}

void UCountyAudioAndMixDirector::InitDefaults()
{
	BusStates.Empty();
	const ECountyAudioBus AllBuses[] = {
		ECountyAudioBus::Master,
		ECountyAudioBus::Music,
		ECountyAudioBus::SFX,
		ECountyAudioBus::Voice,
		ECountyAudioBus::Radio,
		ECountyAudioBus::Ambience,
		ECountyAudioBus::Vehicles,
		ECountyAudioBus::UI
	};
	for (ECountyAudioBus Bus : AllBuses)
	{
		FCountyAudioBusState State;
		State.Bus = Bus;
		State.UserVolumeLinear = (Bus == ECountyAudioBus::Music) ? 0.78f : 1.0f;
		State.bMuted = false;
		BusStates.Add(Bus, State);
	}

	DuckingRules.Empty();
	ActiveDuckingFlags.Empty();
	const ECountyAudioDuckingSource AllDuckSources[] = {
		ECountyAudioDuckingSource::Dialogue,
		ECountyAudioDuckingSource::PhoneCall,
		ECountyAudioDuckingSource::Siren,
		ECountyAudioDuckingSource::Radio,
		ECountyAudioDuckingSource::Alert
	};
	for (ECountyAudioDuckingSource Src : AllDuckSources)
	{
		DuckingRules.Add(Src, GetDefaultDuckingRule(Src));
		ActiveDuckingFlags.Add(Src, false);
	}

	ActiveMusicLayer = ECountyAudioMusicLayer::Calm;
	TargetStemWeights = GetMusicLayerStemWeights(ActiveMusicLayer);
	CurrentStemWeights = TargetStemWeights;

	TargetReverbPreset = ECountyReverbZonePreset::OutdoorOpen;
	TargetReverbParams = GetReverbPreset(TargetReverbPreset);
	ActiveReverbParams = TargetReverbParams;
	ReverbCrossfadeSpeed = 1.5f;

	CurrentMusicDuckDb = 0.0f;
	CurrentRadioDuckDb = 0.0f;
	CurrentWorldDuckDb = 0.0f;
	RecomputeEffectiveBusGains();
}

// --- Surface Foley Matrix ---

FCountyAudioSurfaceProfile UCountyAudioAndMixDirector::GetSurfaceFoleyProfile(ECountyAudioSurfaceType Surface)
{
	FCountyAudioSurfaceProfile P;
	P.Surface = Surface;

	switch (Surface)
	{
	case ECountyAudioSurfaceType::Asphalt:
		P.FootstepBaseGain = 0.68f; P.FootstepBasePitch = 1.00f;
		P.TireRollBaseGain = 0.78f; P.TireSkidBaseGain = 0.96f; P.TireBasePitch = 1.02f;
		P.BaseBrightnessHz = 13500.0f; P.PitchRandomRange = 0.05f; P.GainRandomRange = 0.06f;
		P.NoiseRadiusScale = 1.0f; P.GranuleFactor = 0.08f; P.bPorousForWetness = true;
		break;
	case ECountyAudioSurfaceType::Concrete:
		P.FootstepBaseGain = 0.76f; P.FootstepBasePitch = 1.06f;
		P.TireRollBaseGain = 0.72f; P.TireSkidBaseGain = 0.92f; P.TireBasePitch = 1.08f;
		P.BaseBrightnessHz = 16500.0f; P.PitchRandomRange = 0.05f; P.GainRandomRange = 0.06f;
		P.NoiseRadiusScale = 1.12f; P.GranuleFactor = 0.05f; P.bPorousForWetness = true;
		break;
	case ECountyAudioSurfaceType::Gravel:
		P.FootstepBaseGain = 0.88f; P.FootstepBasePitch = 0.96f;
		P.TireRollBaseGain = 0.92f; P.TireSkidBaseGain = 0.74f; P.TireBasePitch = 0.92f;
		P.BaseBrightnessHz = 12800.0f; P.PitchRandomRange = 0.11f; P.GainRandomRange = 0.12f;
		P.NoiseRadiusScale = 1.38f; P.GranuleFactor = 0.85f; P.bPorousForWetness = false;
		break;
	case ECountyAudioSurfaceType::Dirt:
		P.FootstepBaseGain = 0.62f; P.FootstepBasePitch = 0.92f;
		P.TireRollBaseGain = 0.66f; P.TireSkidBaseGain = 0.56f; P.TireBasePitch = 0.88f;
		P.BaseBrightnessHz = 8200.0f; P.PitchRandomRange = 0.09f; P.GainRandomRange = 0.10f;
		P.NoiseRadiusScale = 0.85f; P.GranuleFactor = 0.52f; P.bPorousForWetness = true;
		break;
	case ECountyAudioSurfaceType::Grass:
		P.FootstepBaseGain = 0.44f; P.FootstepBasePitch = 0.90f;
		P.TireRollBaseGain = 0.42f; P.TireSkidBaseGain = 0.38f; P.TireBasePitch = 0.82f;
		P.BaseBrightnessHz = 7400.0f; P.PitchRandomRange = 0.10f; P.GainRandomRange = 0.12f;
		P.NoiseRadiusScale = 0.62f; P.GranuleFactor = 0.35f; P.bPorousForWetness = true;
		break;
	case ECountyAudioSurfaceType::Mud:
		P.FootstepBaseGain = 0.78f; P.FootstepBasePitch = 0.78f;
		P.TireRollBaseGain = 0.82f; P.TireSkidBaseGain = 0.46f; P.TireBasePitch = 0.74f;
		P.BaseBrightnessHz = 5200.0f; P.PitchRandomRange = 0.12f; P.GainRandomRange = 0.14f;
		P.NoiseRadiusScale = 0.88f; P.GranuleFactor = 0.45f; P.bPorousForWetness = true;
		break;
	case ECountyAudioSurfaceType::Wood:
		P.FootstepBaseGain = 0.80f; P.FootstepBasePitch = 0.95f;
		P.TireRollBaseGain = 0.76f; P.TireSkidBaseGain = 0.62f; P.TireBasePitch = 0.94f;
		P.BaseBrightnessHz = 10500.0f; P.PitchRandomRange = 0.07f; P.GainRandomRange = 0.08f;
		P.NoiseRadiusScale = 1.18f; P.GranuleFactor = 0.06f; P.bPorousForWetness = true;
		break;
	case ECountyAudioSurfaceType::Tile:
		P.FootstepBaseGain = 0.82f; P.FootstepBasePitch = 1.14f;
		P.TireRollBaseGain = 0.70f; P.TireSkidBaseGain = 0.98f; P.TireBasePitch = 1.18f;
		P.BaseBrightnessHz = 18200.0f; P.PitchRandomRange = 0.04f; P.GainRandomRange = 0.05f;
		P.NoiseRadiusScale = 1.24f; P.GranuleFactor = 0.02f; P.bPorousForWetness = false;
		break;
	case ECountyAudioSurfaceType::Metal:
		P.FootstepBaseGain = 0.94f; P.FootstepBasePitch = 1.18f;
		P.TireRollBaseGain = 0.84f; P.TireSkidBaseGain = 0.88f; P.TireBasePitch = 1.22f;
		P.BaseBrightnessHz = 19500.0f; P.PitchRandomRange = 0.06f; P.GainRandomRange = 0.07f;
		P.NoiseRadiusScale = 1.55f; P.GranuleFactor = 0.04f; P.bPorousForWetness = false;
		break;
	case ECountyAudioSurfaceType::Snow:
		P.FootstepBaseGain = 0.64f; P.FootstepBasePitch = 0.88f;
		P.TireRollBaseGain = 0.54f; P.TireSkidBaseGain = 0.42f; P.TireBasePitch = 0.82f;
		P.BaseBrightnessHz = 9600.0f; P.PitchRandomRange = 0.10f; P.GainRandomRange = 0.10f;
		P.NoiseRadiusScale = 0.72f; P.GranuleFactor = 0.92f; P.bPorousForWetness = true;
		break;
	case ECountyAudioSurfaceType::Water:
		P.FootstepBaseGain = 0.86f; P.FootstepBasePitch = 0.84f;
		P.TireRollBaseGain = 0.94f; P.TireSkidBaseGain = 0.36f; P.TireBasePitch = 0.78f;
		P.BaseBrightnessHz = 11200.0f; P.PitchRandomRange = 0.13f; P.GainRandomRange = 0.12f;
		P.NoiseRadiusScale = 1.30f; P.GranuleFactor = 0.05f; P.bPorousForWetness = false;
		break;
	default:
		break;
	}
	return P;
}

FString UCountyAudioAndMixDirector::GetSurfaceDisplayName(ECountyAudioSurfaceType Surface)
{
	switch (Surface)
	{
	case ECountyAudioSurfaceType::Asphalt: return TEXT("Asphalt");
	case ECountyAudioSurfaceType::Concrete: return TEXT("Concrete");
	case ECountyAudioSurfaceType::Gravel: return TEXT("Gravel");
	case ECountyAudioSurfaceType::Dirt: return TEXT("Dirt");
	case ECountyAudioSurfaceType::Grass: return TEXT("Grass");
	case ECountyAudioSurfaceType::Mud: return TEXT("Mud");
	case ECountyAudioSurfaceType::Wood: return TEXT("Wood");
	case ECountyAudioSurfaceType::Tile: return TEXT("Tile");
	case ECountyAudioSurfaceType::Metal: return TEXT("Metal");
	case ECountyAudioSurfaceType::Snow: return TEXT("Snow");
	case ECountyAudioSurfaceType::Water: return TEXT("Water");
	default: return TEXT("Unknown");
	}
}

FCountyAudioFoleyResponse UCountyAudioAndMixDirector::EvaluateFoley(
	ECountyAudioSurfaceType Surface,
	ECountyAudioSurfaceCondition Condition,
	ECountyAudioFoleyAction Action,
	float NormalizedSpeed01,
	int32 RandomSeed) const
{
	const FCountyAudioSurfaceProfile Prof = GetSurfaceFoleyProfile(Surface);
	const float Speed = FMath::Clamp(NormalizedSpeed01, 0.0f, 1.0f);

	FCountyAudioFoleyResponse Resp;
	Resp.Surface = Surface;
	Resp.Condition = Condition;
	Resp.Action = Action;

	const float PitchJitter = DeterministicSignedUnit(RandomSeed, 17) * Prof.PitchRandomRange;
	const float GainJitter = DeterministicSignedUnit(RandomSeed, 53) * Prof.GainRandomRange;

	float BaseGain = Prof.FootstepBaseGain;
	float BasePitch = Prof.FootstepBasePitch;
	float ActionRadiusCm = 750.0f;

	switch (Action)
	{
	case ECountyAudioFoleyAction::FootstepWalk:
		BaseGain = Prof.FootstepBaseGain * FMath::Lerp(0.65f, 1.0f, Speed);
		BasePitch = Prof.FootstepBasePitch;
		ActionRadiusCm = 650.0f;
		Resp.CueTag = FString::Printf(TEXT("Foley.Step.Walk.%s"), *GetSurfaceDisplayName(Surface));
		break;
	case ECountyAudioFoleyAction::FootstepRun:
		BaseGain = Prof.FootstepBaseGain * FMath::Lerp(1.05f, 1.32f, Speed);
		BasePitch = Prof.FootstepBasePitch * 1.06f;
		ActionRadiusCm = 1350.0f;
		Resp.CueTag = FString::Printf(TEXT("Foley.Step.Run.%s"), *GetSurfaceDisplayName(Surface));
		break;
	case ECountyAudioFoleyAction::FootstepLanding:
		BaseGain = Prof.FootstepBaseGain * 1.48f;
		BasePitch = Prof.FootstepBasePitch * 0.90f;
		ActionRadiusCm = 1600.0f;
		Resp.CueTag = FString::Printf(TEXT("Foley.Step.Land.%s"), *GetSurfaceDisplayName(Surface));
		break;
	case ECountyAudioFoleyAction::TireRoll:
		BaseGain = Prof.TireRollBaseGain * FMath::Lerp(0.25f, 1.05f, Speed);
		BasePitch = Prof.TireBasePitch * FMath::Lerp(0.75f, 1.38f, Speed);
		ActionRadiusCm = 2400.0f;
		Resp.CueTag = FString::Printf(TEXT("Foley.Tire.Roll.%s"), *GetSurfaceDisplayName(Surface));
		break;
	case ECountyAudioFoleyAction::TireSkid:
		BaseGain = Prof.TireSkidBaseGain * FMath::Lerp(0.55f, 1.15f, Speed);
		BasePitch = Prof.TireBasePitch * FMath::Lerp(0.95f, 1.24f, Speed);
		ActionRadiusCm = 4200.0f;
		Resp.CueTag = FString::Printf(TEXT("Foley.Tire.Skid.%s"), *GetSurfaceDisplayName(Surface));
		break;
	case ECountyAudioFoleyAction::TireSplash:
		BaseGain = Prof.TireRollBaseGain * FMath::Lerp(0.75f, 1.25f, Speed);
		BasePitch = Prof.TireBasePitch * 0.85f;
		ActionRadiusCm = 2800.0f;
		Resp.SplashLayerGain = 0.95f;
		Resp.CueTag = FString::Printf(TEXT("Foley.Tire.Splash.%s"), *GetSurfaceDisplayName(Surface));
		break;
	default:
		break;
	}

	Resp.LowPassCutoffHz = Prof.BaseBrightnessHz;
	Resp.GranuleLayerGain = Prof.GranuleFactor;

	// Weather condition acoustic modifiers.
	switch (Condition)
	{
	case ECountyAudioSurfaceCondition::Wet:
		Resp.SplashLayerGain = FMath::Max(Resp.SplashLayerGain, (Surface == ECountyAudioSurfaceType::Water) ? 1.0f : 0.58f * FMath::Lerp(0.5f, 1.0f, Speed));
		BasePitch *= 0.95f;
		Resp.LowPassCutoffHz = FMath::Min(20000.0f, Resp.LowPassCutoffHz * 1.14f);
		if (Action == ECountyAudioFoleyAction::TireSkid)
		{
			// Wet tires squeal much less loudly and hiss instead.
			BaseGain *= 0.62f;
		}
		else
		{
			BaseGain *= 1.08f;
		}
		break;

	case ECountyAudioSurfaceCondition::Snowy:
		Resp.GranuleLayerGain = FMath::Max(Resp.GranuleLayerGain, 0.88f);
		BasePitch *= 0.89f;
		Resp.LowPassCutoffHz *= 0.68f;
		BaseGain *= 0.86f;
		ActionRadiusCm *= 0.78f;
		break;

	case ECountyAudioSurfaceCondition::Icy:
		BasePitch *= 1.12f;
		Resp.LowPassCutoffHz = FMath::Min(20000.0f, Resp.LowPassCutoffHz * 1.22f);
		Resp.GranuleLayerGain *= 0.35f;
		break;

	case ECountyAudioSurfaceCondition::Dry:
	default:
		if (Surface == ECountyAudioSurfaceType::Water)
		{
			Resp.SplashLayerGain = 1.0f;
		}
		break;
	}

	Resp.PitchMultiplier = FMath::Clamp(BasePitch + PitchJitter, 0.5f, 2.0f);
	Resp.GainLinear = FMath::Clamp(BaseGain + GainJitter, 0.0f, 1.6f);
	Resp.EstimatedNoiseRadiusCm = ActionRadiusCm * Prof.NoiseRadiusScale;
	Resp.LowPassCutoffHz = FMath::Clamp(Resp.LowPassCutoffHz, 800.0f, 20000.0f);
	return Resp;
}

// --- 3D Acoustic Physics Helpers ---

float UCountyAudioAndMixDirector::ComputeDopplerShiftRatio(
	const FVector& SourcePos,
	const FVector& SourceVelocityCmS,
	const FVector& ObserverPos,
	const FVector& ObserverVelocityCmS,
	float SpeedOfSoundMS,
	float DopplerStrength)
{
	const float C = FMath::Max(100.0f, SpeedOfSoundMS);
	const FVector Delta = SourcePos - ObserverPos;
	const double Dist = Delta.Size();
	if (Dist <= 1.0)
	{
		return 1.0f;
	}

	// Unit vector pointing FROM observer TOWARD source.
	const FVector DirToSource = Delta / Dist;
	const float VSourceTowardObserver = static_cast<float>(-FVector::DotProduct(SourceVelocityCmS * 0.01, DirToSource));
	const float VObserverTowardSource = static_cast<float>(FVector::DotProduct(ObserverVelocityCmS * 0.01, DirToSource));

	const float ScaledStrength = FMath::Clamp(DopplerStrength, 0.0f, 2.0f);
	const float Numerator = C + VObserverTowardSource * ScaledStrength;
	const float Denominator = FMath::Max(10.0f, C - VSourceTowardObserver * ScaledStrength);
	return FMath::Clamp(Numerator / Denominator, CountyAudioConstants::MinDopplerRatio, CountyAudioConstants::MaxDopplerRatio);
}

float UCountyAudioAndMixDirector::EvaluateDistanceRolloff(
	float DistanceCm,
	float InnerRadiusCm,
	float MaxDistanceCm,
	ECountyAudioRolloffModel Model)
{
	const float SafeInner = FMath::Max(10.0f, InnerRadiusCm);
	const float SafeMax = FMath::Max(SafeInner + 10.0f, MaxDistanceCm);

	if (DistanceCm <= SafeInner)
	{
		return 1.0f;
	}
	if (DistanceCm >= SafeMax)
	{
		return 0.0f;
	}

	const float Span = SafeMax - SafeInner;
	const float Norm = FMath::Clamp((DistanceCm - SafeInner) / Span, 0.0f, 1.0f);

	switch (Model)
	{
	case ECountyAudioRolloffModel::Linear:
		return 1.0f - Norm;

	case ECountyAudioRolloffModel::Inverse:
	{
		// Smoothly normalized inverse-distance curve hitting 0 cleanly at MaxDistanceCm.
		const float RawInv = SafeInner / FMath::Max(SafeInner, DistanceCm);
		const float FloorInv = SafeInner / SafeMax;
		return FMath::Clamp((RawInv - FloorInv) / FMath::Max(1e-4f, 1.0f - FloorInv), 0.0f, 1.0f);
	}

	case ECountyAudioRolloffModel::Logarithmic:
	default:
	{
		const float LogDist = FMath::Loge(1.0f + Norm * 9.0f) / FMath::Loge(10.0f);
		return FMath::Clamp(1.0f - LogDist, 0.0f, 1.0f);
	}
	}
}

void UCountyAudioAndMixDirector::EvaluateAcousticOcclusion(
	float Occlusion01,
	float Obstruction01,
	float& OutLowPassHz,
	float& OutGainLinear)
{
	const float Occ = FMath::Clamp(Occlusion01, 0.0f, 1.0f);
	const float Obs = FMath::Clamp(Obstruction01, 0.0f, 1.0f);

	// Occlusion (solid wall/roof between listener and source) attenuates more strongly than partial obstruction.
	const float Combined = FMath::Clamp(Occ * 0.78f + Obs * 0.42f, 0.0f, 1.0f);

	// Logarithmic frequency mapping feels natural to human hearing (20kHz open -> ~420Hz muffled).
	const float LogHigh = FMath::Loge(20000.0f);
	const float LogLow = FMath::Loge(420.0f);
	OutLowPassHz = FMath::Exp(FMath::Lerp(LogHigh, LogLow, Combined));

	// Up to ~18 dB loss under full solid occlusion.
	const float LossDb = -18.0f * Occ - 7.5f * Obs * (1.0f - Occ * 0.5f);
	OutGainLinear = DecibelsToLinear(LossDb);
}

float UCountyAudioAndMixDirector::EvaluateAirAbsorptionCutoffHz(float DistanceCm, float RelativeHumidity01)
{
	const float DistMeters = FMath::Max(0.0f, DistanceCm * 0.01f);
	const float Humidity = FMath::Clamp(RelativeHumidity01, 0.05f, 1.0f);

	// Dry cold air absorbs HF noticeably faster than moderate humid air.
	const float DryPenalty = FMath::Lerp(1.55f, 0.85f, Humidity);
	const float DecayPerMeter = 0.0145f * DryPenalty;
	const float Cutoff = 20000.0f * FMath::Exp(-DistMeters * DecayPerMeter);
	return FMath::Clamp(Cutoff, 900.0f, 20000.0f);
}

FCountyAudio3DSpatialResult UCountyAudioAndMixDirector::Evaluate3DAcousticPoint(
	const FVector& SourcePos,
	const FVector& SourceVelocityCmS,
	const FVector& ObserverPos,
	const FVector& ObserverVelocityCmS,
	float InnerRadiusCm,
	float MaxDistanceCm,
	ECountyAudioRolloffModel RolloffModel,
	float Occlusion01,
	float Obstruction01,
	float Humidity01,
	float DopplerStrength)
{
	FCountyAudio3DSpatialResult R;
	R.DistanceCm = static_cast<float>(FVector::Dist(SourcePos, ObserverPos));
	R.DistanceGainLinear = EvaluateDistanceRolloff(R.DistanceCm, InnerRadiusCm, MaxDistanceCm, RolloffModel);
	EvaluateAcousticOcclusion(Occlusion01, Obstruction01, R.OcclusionLowPassHz, R.OcclusionGainLinear);
	R.AirAbsorptionLowPassHz = EvaluateAirAbsorptionCutoffHz(R.DistanceCm, Humidity01);
	R.FinalLowPassHz = FMath::Min(R.OcclusionLowPassHz, R.AirAbsorptionLowPassHz);
	R.CombinedGainLinear = R.DistanceGainLinear * R.OcclusionGainLinear;
	R.CombinedGainDb = LinearToDecibels(R.CombinedGainLinear);
	R.DopplerPitchRatio = ComputeDopplerShiftRatio(SourcePos, SourceVelocityCmS, ObserverPos, ObserverVelocityCmS, 343.0f, DopplerStrength);
	return R;
}

// --- Reverb Zone Presets ---

FCountyReverbPresetParams UCountyAudioAndMixDirector::GetReverbPreset(ECountyReverbZonePreset Preset)
{
	FCountyReverbPresetParams P;
	P.Preset = Preset;

	switch (Preset)
	{
	case ECountyReverbZonePreset::OutdoorOpen:
		P.DisplayName = TEXT("Outdoor Open");
		P.RT60Seconds = 0.28f; P.WetMix = 0.08f; P.PreDelayMs = 24.0f; P.HFDamping = 0.65f;
		P.Diffusion = 0.48f; P.Density = 0.42f; P.EarlyReflectionsGain = 0.14f; P.LateReverbGain = 0.12f;
		P.LowPassCutoffHz = 14000.0f; P.RoomSizeNormalized = 0.90f;
		break;
	case ECountyReverbZonePreset::StreetCanyon:
		P.DisplayName = TEXT("Street Canyon");
		P.RT60Seconds = 1.15f; P.WetMix = 0.24f; P.PreDelayMs = 42.0f; P.HFDamping = 0.45f;
		P.Diffusion = 0.66f; P.Density = 0.68f; P.EarlyReflectionsGain = 0.42f; P.LateReverbGain = 0.34f;
		P.LowPassCutoffHz = 11500.0f; P.RoomSizeNormalized = 0.78f;
		break;
	case ECountyReverbZonePreset::TownHallMarble:
		P.DisplayName = TEXT("Town Hall Marble");
		P.RT60Seconds = 2.65f; P.WetMix = 0.42f; P.PreDelayMs = 36.0f; P.HFDamping = 0.24f;
		P.Diffusion = 0.88f; P.Density = 0.90f; P.EarlyReflectionsGain = 0.56f; P.LateReverbGain = 0.62f;
		P.LowPassCutoffHz = 16500.0f; P.RoomSizeNormalized = 0.82f;
		break;
	case ECountyReverbZonePreset::DinerWarm:
		P.DisplayName = TEXT("Diner Warm");
		P.RT60Seconds = 0.68f; P.WetMix = 0.22f; P.PreDelayMs = 14.0f; P.HFDamping = 0.58f;
		P.Diffusion = 0.76f; P.Density = 0.74f; P.EarlyReflectionsGain = 0.36f; P.LateReverbGain = 0.28f;
		P.LowPassCutoffHz = 8800.0f; P.RoomSizeNormalized = 0.38f;
		break;
	case ECountyReverbZonePreset::GarageConcrete:
		P.DisplayName = TEXT("Garage Concrete");
		P.RT60Seconds = 1.45f; P.WetMix = 0.36f; P.PreDelayMs = 19.0f; P.HFDamping = 0.28f;
		P.Diffusion = 0.70f; P.Density = 0.76f; P.EarlyReflectionsGain = 0.52f; P.LateReverbGain = 0.46f;
		P.LowPassCutoffHz = 14800.0f; P.RoomSizeNormalized = 0.54f;
		break;
	case ECountyReverbZonePreset::WarehouseCavern:
		P.DisplayName = TEXT("Warehouse Cavern");
		P.RT60Seconds = 3.85f; P.WetMix = 0.48f; P.PreDelayMs = 58.0f; P.HFDamping = 0.32f;
		P.Diffusion = 0.82f; P.Density = 0.86f; P.EarlyReflectionsGain = 0.50f; P.LateReverbGain = 0.68f;
		P.LowPassCutoffHz = 12800.0f; P.RoomSizeNormalized = 0.94f;
		break;
	case ECountyReverbZonePreset::MotelCarpet:
		P.DisplayName = TEXT("Motel Carpet");
		P.RT60Seconds = 0.34f; P.WetMix = 0.14f; P.PreDelayMs = 9.0f; P.HFDamping = 0.78f;
		P.Diffusion = 0.64f; P.Density = 0.62f; P.EarlyReflectionsGain = 0.22f; P.LateReverbGain = 0.16f;
		P.LowPassCutoffHz = 6200.0f; P.RoomSizeNormalized = 0.24f;
		break;
	case ECountyReverbZonePreset::ForestCanopy:
		P.DisplayName = TEXT("Forest Canopy");
		P.RT60Seconds = 0.62f; P.WetMix = 0.18f; P.PreDelayMs = 28.0f; P.HFDamping = 0.72f;
		P.Diffusion = 0.84f; P.Density = 0.58f; P.EarlyReflectionsGain = 0.26f; P.LateReverbGain = 0.22f;
		P.LowPassCutoffHz = 7600.0f; P.RoomSizeNormalized = 0.76f;
		break;
	case ECountyReverbZonePreset::UnderwaterMuffled:
		P.DisplayName = TEXT("Underwater Muffled");
		P.RT60Seconds = 1.95f; P.WetMix = 0.72f; P.PreDelayMs = 8.0f; P.HFDamping = 0.96f;
		P.Diffusion = 0.94f; P.Density = 0.96f; P.EarlyReflectionsGain = 0.38f; P.LateReverbGain = 0.78f;
		P.LowPassCutoffHz = 520.0f; P.RoomSizeNormalized = 0.62f;
		break;
	case ECountyReverbZonePreset::TunnelEcho:
		P.DisplayName = TEXT("Tunnel Echo");
		P.RT60Seconds = 3.20f; P.WetMix = 0.52f; P.PreDelayMs = 84.0f; P.HFDamping = 0.34f;
		P.Diffusion = 0.56f; P.Density = 0.70f; P.EarlyReflectionsGain = 0.64f; P.LateReverbGain = 0.58f;
		P.LowPassCutoffHz = 11200.0f; P.RoomSizeNormalized = 0.86f;
		break;
	case ECountyReverbZonePreset::PrisonCell:
		P.DisplayName = TEXT("Prison Cell");
		P.RT60Seconds = 0.92f; P.WetMix = 0.40f; P.PreDelayMs = 11.0f; P.HFDamping = 0.22f;
		P.Diffusion = 0.42f; P.Density = 0.66f; P.EarlyReflectionsGain = 0.68f; P.LateReverbGain = 0.36f;
		P.LowPassCutoffHz = 13800.0f; P.RoomSizeNormalized = 0.18f;
		break;
	case ECountyReverbZonePreset::RainCarInterior:
		P.DisplayName = TEXT("Rain Car Interior");
		P.RT60Seconds = 0.22f; P.WetMix = 0.16f; P.PreDelayMs = 6.0f; P.HFDamping = 0.84f;
		P.Diffusion = 0.52f; P.Density = 0.54f; P.EarlyReflectionsGain = 0.32f; P.LateReverbGain = 0.14f;
		P.LowPassCutoffHz = 3400.0f; P.RoomSizeNormalized = 0.12f;
		break;
	default:
		break;
	}
	return P;
}

FCountyReverbPresetParams UCountyAudioAndMixDirector::BlendReverbPresets(
	const FCountyReverbPresetParams& A,
	const FCountyReverbPresetParams& B,
	float Alpha01)
{
	const float T = FMath::Clamp(Alpha01, 0.0f, 1.0f);
	FCountyReverbPresetParams Out;
	Out.Preset = (T >= 0.5f) ? B.Preset : A.Preset;
	Out.DisplayName = (T >= 0.5f) ? B.DisplayName : A.DisplayName;
	Out.RT60Seconds = FMath::Lerp(A.RT60Seconds, B.RT60Seconds, T);
	Out.WetMix = FMath::Lerp(A.WetMix, B.WetMix, T);
	Out.PreDelayMs = FMath::Lerp(A.PreDelayMs, B.PreDelayMs, T);
	Out.HFDamping = FMath::Lerp(A.HFDamping, B.HFDamping, T);
	Out.Diffusion = FMath::Lerp(A.Diffusion, B.Diffusion, T);
	Out.Density = FMath::Lerp(A.Density, B.Density, T);
	Out.EarlyReflectionsGain = FMath::Lerp(A.EarlyReflectionsGain, B.EarlyReflectionsGain, T);
	Out.LateReverbGain = FMath::Lerp(A.LateReverbGain, B.LateReverbGain, T);
	Out.LowPassCutoffHz = FMath::Lerp(A.LowPassCutoffHz, B.LowPassCutoffHz, T);
	Out.RoomSizeNormalized = FMath::Lerp(A.RoomSizeNormalized, B.RoomSizeNormalized, T);
	return Out;
}

void UCountyAudioAndMixDirector::SetTargetReverbZone(ECountyReverbZonePreset Preset, float CrossfadeSpeed)
{
	TargetReverbPreset = Preset;
	TargetReverbParams = GetReverbPreset(Preset);
	ReverbCrossfadeSpeed = FMath::Max(0.1f, CrossfadeSpeed);
}

// --- Adaptive Music & Ambience Director ---

FCountyAudioMusicStemWeights UCountyAudioAndMixDirector::GetMusicLayerStemWeights(ECountyAudioMusicLayer Layer)
{
	FCountyAudioMusicStemWeights W;
	switch (Layer)
	{
	case ECountyAudioMusicLayer::Calm:
		W.Pad = 0.55f; W.Bass = 0.15f; W.Percussion = 0.00f; W.Melody = 0.25f; W.AmbienceBed = 0.65f; W.TensionPulse = 0.00f;
		W.SuggestedBPM = 72.0f; W.CrossfadeSpeed = 0.55f;
		break;
	case ECountyAudioMusicLayer::DayTown:
		W.Pad = 0.45f; W.Bass = 0.48f; W.Percussion = 0.35f; W.Melody = 0.62f; W.AmbienceBed = 0.55f; W.TensionPulse = 0.00f;
		W.SuggestedBPM = 94.0f; W.CrossfadeSpeed = 0.65f;
		break;
	case ECountyAudioMusicLayer::GoldenHour:
		W.Pad = 0.72f; W.Bass = 0.36f; W.Percussion = 0.18f; W.Melody = 0.78f; W.AmbienceBed = 0.58f; W.TensionPulse = 0.00f;
		W.SuggestedBPM = 82.0f; W.CrossfadeSpeed = 0.48f;
		break;
	case ECountyAudioMusicLayer::NightChill:
		W.Pad = 0.68f; W.Bass = 0.42f; W.Percussion = 0.22f; W.Melody = 0.34f; W.AmbienceBed = 0.74f; W.TensionPulse = 0.05f;
		W.SuggestedBPM = 76.0f; W.CrossfadeSpeed = 0.52f;
		break;
	case ECountyAudioMusicLayer::BusinessRush:
		W.Pad = 0.34f; W.Bass = 0.72f; W.Percussion = 0.68f; W.Melody = 0.58f; W.AmbienceBed = 0.42f; W.TensionPulse = 0.14f;
		W.SuggestedBPM = 116.0f; W.CrossfadeSpeed = 1.15f;
		break;
	case ECountyAudioMusicLayer::Rainy:
		W.Pad = 0.78f; W.Bass = 0.24f; W.Percussion = 0.06f; W.Melody = 0.42f; W.AmbienceBed = 0.92f; W.TensionPulse = 0.08f;
		W.SuggestedBPM = 68.0f; W.CrossfadeSpeed = 0.45f;
		break;
	case ECountyAudioMusicLayer::Pursuit:
		W.Pad = 0.22f; W.Bass = 0.92f; W.Percussion = 1.00f; W.Melody = 0.48f; W.AmbienceBed = 0.20f; W.TensionPulse = 0.88f;
		W.SuggestedBPM = 138.0f; W.CrossfadeSpeed = 2.60f;
		break;
	case ECountyAudioMusicLayer::Tension:
		W.Pad = 0.52f; W.Bass = 0.62f; W.Percussion = 0.28f; W.Melody = 0.14f; W.AmbienceBed = 0.35f; W.TensionPulse = 0.82f;
		W.SuggestedBPM = 98.0f; W.CrossfadeSpeed = 1.40f;
		break;
	case ECountyAudioMusicLayer::Combat:
		W.Pad = 0.28f; W.Bass = 0.96f; W.Percussion = 0.98f; W.Melody = 0.38f; W.AmbienceBed = 0.16f; W.TensionPulse = 0.95f;
		W.SuggestedBPM = 144.0f; W.CrossfadeSpeed = 3.00f;
		break;
	case ECountyAudioMusicLayer::Funeral:
		W.Pad = 0.88f; W.Bass = 0.28f; W.Percussion = 0.00f; W.Melody = 0.56f; W.AmbienceBed = 0.46f; W.TensionPulse = 0.00f;
		W.SuggestedBPM = 58.0f; W.CrossfadeSpeed = 0.35f;
		break;
	case ECountyAudioMusicLayer::Victory:
		W.Pad = 0.66f; W.Bass = 0.64f; W.Percussion = 0.62f; W.Melody = 1.00f; W.AmbienceBed = 0.32f; W.TensionPulse = 0.00f;
		W.SuggestedBPM = 112.0f; W.CrossfadeSpeed = 1.85f;
		break;
	default:
		break;
	}
	return W;
}

FString UCountyAudioAndMixDirector::GetMusicLayerDisplayName(ECountyAudioMusicLayer Layer)
{
	switch (Layer)
	{
	case ECountyAudioMusicLayer::Calm: return TEXT("Calm");
	case ECountyAudioMusicLayer::DayTown: return TEXT("Day Town");
	case ECountyAudioMusicLayer::GoldenHour: return TEXT("Golden Hour");
	case ECountyAudioMusicLayer::NightChill: return TEXT("Night Chill");
	case ECountyAudioMusicLayer::BusinessRush: return TEXT("Business Rush");
	case ECountyAudioMusicLayer::Rainy: return TEXT("Rainy");
	case ECountyAudioMusicLayer::Pursuit: return TEXT("Pursuit");
	case ECountyAudioMusicLayer::Tension: return TEXT("Tension");
	case ECountyAudioMusicLayer::Combat: return TEXT("Combat");
	case ECountyAudioMusicLayer::Funeral: return TEXT("Funeral");
	case ECountyAudioMusicLayer::Victory: return TEXT("Victory");
	default: return TEXT("Unknown");
	}
}

void UCountyAudioAndMixDirector::SetMusicLayer(ECountyAudioMusicLayer NewLayer, bool bInstant)
{
	ActiveMusicLayer = NewLayer;
	TargetStemWeights = GetMusicLayerStemWeights(NewLayer);
	if (bInstant)
	{
		CurrentStemWeights = TargetStemWeights;
	}
}

// --- Ducking Rules & User Bus Mixer ---

FCountyAudioDuckingRule UCountyAudioAndMixDirector::GetDefaultDuckingRule(ECountyAudioDuckingSource Source)
{
	FCountyAudioDuckingRule R;
	R.Source = Source;
	switch (Source)
	{
	case ECountyAudioDuckingSource::Dialogue:
		R.Priority = 100; R.MusicDuckDb = -12.0f; R.RadioDuckDb = -15.0f; R.WorldDuckDb = -4.5f;
		R.AttackSeconds = 0.14f; R.ReleaseSeconds = 0.65f;
		break;
	case ECountyAudioDuckingSource::PhoneCall:
		R.Priority = 95; R.MusicDuckDb = -14.0f; R.RadioDuckDb = -18.0f; R.WorldDuckDb = -5.5f;
		R.AttackSeconds = 0.12f; R.ReleaseSeconds = 0.55f;
		break;
	case ECountyAudioDuckingSource::Siren:
		R.Priority = 80; R.MusicDuckDb = -6.0f; R.RadioDuckDb = -8.0f; R.WorldDuckDb = -2.0f;
		R.AttackSeconds = 0.25f; R.ReleaseSeconds = 0.90f;
		break;
	case ECountyAudioDuckingSource::Radio:
		R.Priority = 40; R.MusicDuckDb = -10.0f; R.RadioDuckDb = 0.0f; R.WorldDuckDb = 0.0f;
		R.AttackSeconds = 0.35f; R.ReleaseSeconds = 0.75f;
		break;
	case ECountyAudioDuckingSource::Alert:
		R.Priority = 90; R.MusicDuckDb = -9.0f; R.RadioDuckDb = -11.0f; R.WorldDuckDb = -3.0f;
		R.AttackSeconds = 0.08f; R.ReleaseSeconds = 0.45f;
		break;
	default:
		break;
	}
	return R;
}

void UCountyAudioAndMixDirector::SetDuckingActive(ECountyAudioDuckingSource Source, bool bActive)
{
	ActiveDuckingFlags.Add(Source, bActive);
}

bool UCountyAudioAndMixDirector::IsDuckingActive(ECountyAudioDuckingSource Source) const
{
	const bool* Found = ActiveDuckingFlags.Find(Source);
	return Found && *Found;
}

void UCountyAudioAndMixDirector::SetBusVolumeLinear(ECountyAudioBus Bus, float VolumeLinear)
{
	FCountyAudioBusState& State = BusStates.FindOrAdd(Bus);
	State.Bus = Bus;
	State.UserVolumeLinear = FMath::Clamp(VolumeLinear, 0.0f, 1.5f);
	RecomputeEffectiveBusGains();
}

void UCountyAudioAndMixDirector::SetBusVolumeDb(ECountyAudioBus Bus, float VolumeDb)
{
	SetBusVolumeLinear(Bus, DecibelsToLinear(VolumeDb));
}

void UCountyAudioAndMixDirector::SetBusMuted(ECountyAudioBus Bus, bool bMuted)
{
	FCountyAudioBusState& State = BusStates.FindOrAdd(Bus);
	State.Bus = Bus;
	State.bMuted = bMuted;
	RecomputeEffectiveBusGains();
}

FCountyAudioBusState UCountyAudioAndMixDirector::GetBusState(ECountyAudioBus Bus) const
{
	if (const FCountyAudioBusState* Found = BusStates.Find(Bus))
	{
		return *Found;
	}
	return FCountyAudioBusState();
}

float UCountyAudioAndMixDirector::GetEffectiveBusGainLinear(ECountyAudioBus Bus) const
{
	return GetBusState(Bus).EffectiveLinearGain;
}

float UCountyAudioAndMixDirector::LinearToDecibels(float LinearGain)
{
	if (LinearGain <= CountyAudioConstants::MinLinearEpsilon)
	{
		return CountyAudioConstants::MinDbFloor;
	}
	return FMath::Max(CountyAudioConstants::MinDbFloor, 20.0f * (FMath::Loge(LinearGain) / 2.30258509299f));
}

float UCountyAudioAndMixDirector::DecibelsToLinear(float Decibels)
{
	if (Decibels <= CountyAudioConstants::MinDbFloor)
	{
		return 0.0f;
	}
	return FMath::Pow(10.0f, Decibels / 20.0f);
}

void UCountyAudioAndMixDirector::AdvanceMix(float DeltaSeconds)
{
	if (DeltaSeconds <= 0.0f || FMath::IsNaN(DeltaSeconds))
	{
		return;
	}
	const float Dt = FMath::Min(DeltaSeconds, 2.0f);

	// Smooth adaptive music stem crossfade.
	const float Speed = FMath::Max(0.1f, TargetStemWeights.CrossfadeSpeed);
	CurrentStemWeights.Pad = FMath::FInterpTo(CurrentStemWeights.Pad, TargetStemWeights.Pad, Dt, Speed);
	CurrentStemWeights.Bass = FMath::FInterpTo(CurrentStemWeights.Bass, TargetStemWeights.Bass, Dt, Speed);
	CurrentStemWeights.Percussion = FMath::FInterpTo(CurrentStemWeights.Percussion, TargetStemWeights.Percussion, Dt, Speed);
	CurrentStemWeights.Melody = FMath::FInterpTo(CurrentStemWeights.Melody, TargetStemWeights.Melody, Dt, Speed);
	CurrentStemWeights.AmbienceBed = FMath::FInterpTo(CurrentStemWeights.AmbienceBed, TargetStemWeights.AmbienceBed, Dt, Speed);
	CurrentStemWeights.TensionPulse = FMath::FInterpTo(CurrentStemWeights.TensionPulse, TargetStemWeights.TensionPulse, Dt, Speed);
	CurrentStemWeights.SuggestedBPM = FMath::FInterpTo(CurrentStemWeights.SuggestedBPM, TargetStemWeights.SuggestedBPM, Dt, Speed);

	// Smooth reverb zone crossfade.
	const float ReverbAlpha = FMath::Clamp(1.0f - FMath::Exp(-ReverbCrossfadeSpeed * Dt), 0.0f, 1.0f);
	ActiveReverbParams = BlendReverbPresets(ActiveReverbParams, TargetReverbParams, ReverbAlpha);

	// Evaluate deepest active ducking request (non-stacking max attenuation avoids crushing mix).
	float TargetMusicDuck = 0.0f;
	float TargetRadioDuck = 0.0f;
	float TargetWorldDuck = 0.0f;
	float FastestAttack = 0.25f;
	float SlowestRelease = 0.55f;

	for (const auto& Pair : ActiveDuckingFlags)
	{
		if (!Pair.Value)
		{
			continue;
		}
		if (const FCountyAudioDuckingRule* Rule = DuckingRules.Find(Pair.Key))
		{
			TargetMusicDuck = FMath::Min(TargetMusicDuck, Rule->MusicDuckDb);
			TargetRadioDuck = FMath::Min(TargetRadioDuck, Rule->RadioDuckDb);
			TargetWorldDuck = FMath::Min(TargetWorldDuck, Rule->WorldDuckDb);
			FastestAttack = FMath::Min(FastestAttack, Rule->AttackSeconds);
			SlowestRelease = FMath::Max(SlowestRelease, Rule->ReleaseSeconds);
		}
	}

	const float MusicRate = (TargetMusicDuck < CurrentMusicDuckDb) ? (4.0f / FMath::Max(0.02f, FastestAttack)) : (3.0f / FMath::Max(0.05f, SlowestRelease));
	const float RadioRate = (TargetRadioDuck < CurrentRadioDuckDb) ? (4.0f / FMath::Max(0.02f, FastestAttack)) : (3.0f / FMath::Max(0.05f, SlowestRelease));
	const float WorldRate = (TargetWorldDuck < CurrentWorldDuckDb) ? (4.0f / FMath::Max(0.02f, FastestAttack)) : (3.0f / FMath::Max(0.05f, SlowestRelease));

	CurrentMusicDuckDb = FMath::FInterpTo(CurrentMusicDuckDb, TargetMusicDuck, Dt, MusicRate);
	CurrentRadioDuckDb = FMath::FInterpTo(CurrentRadioDuckDb, TargetRadioDuck, Dt, RadioRate);
	CurrentWorldDuckDb = FMath::FInterpTo(CurrentWorldDuckDb, TargetWorldDuck, Dt, WorldRate);

	RecomputeEffectiveBusGains();
}

void UCountyAudioAndMixDirector::RecomputeEffectiveBusGains()
{
	const FCountyAudioBusState* MasterState = BusStates.Find(ECountyAudioBus::Master);
	const float MasterLinear = (MasterState && !MasterState->bMuted) ? MasterState->UserVolumeLinear : 0.0f;

	for (auto& Pair : BusStates)
	{
		FCountyAudioBusState& S = Pair.Value;
		if (S.Bus == ECountyAudioBus::Master)
		{
			S.DuckingOffsetDb = 0.0f;
			S.EffectiveLinearGain = S.bMuted ? 0.0f : S.UserVolumeLinear;
			S.EffectiveDb = LinearToDecibels(S.EffectiveLinearGain);
			continue;
		}

		float DuckDb = 0.0f;
		if (S.Bus == ECountyAudioBus::Music)
		{
			DuckDb = CurrentMusicDuckDb;
		}
		else if (S.Bus == ECountyAudioBus::Radio)
		{
			DuckDb = CurrentRadioDuckDb;
		}
		else if (S.Bus == ECountyAudioBus::SFX || S.Bus == ECountyAudioBus::Ambience || S.Bus == ECountyAudioBus::Vehicles)
		{
			DuckDb = CurrentWorldDuckDb;
		}

		S.DuckingOffsetDb = DuckDb;
		const float RawGain = S.bMuted ? 0.0f : (MasterLinear * S.UserVolumeLinear * DecibelsToLinear(DuckDb));
		S.EffectiveLinearGain = FMath::Clamp(RawGain, 0.0f, 2.0f);
		S.EffectiveDb = LinearToDecibels(S.EffectiveLinearGain);
	}
}

FString UCountyAudioAndMixDirector::BuildMixDebugSummary() const
{
	return FString::Printf(
		TEXT("Music[%s BPM=%.0f Pad=%.2f Perc=%.2f Mel=%.2f Tens=%.2f] Reverb[%s RT60=%.2fs Wet=%.2f LPF=%.0fHz] Duck[Mus=%.1fdB Rad=%.1fdB Wld=%.1fdB]"),
		*GetMusicLayerDisplayName(ActiveMusicLayer),
		CurrentStemWeights.SuggestedBPM,
		CurrentStemWeights.Pad,
		CurrentStemWeights.Percussion,
		CurrentStemWeights.Melody,
		CurrentStemWeights.TensionPulse,
		*ActiveReverbParams.DisplayName,
		ActiveReverbParams.RT60Seconds,
		ActiveReverbParams.WetMix,
		ActiveReverbParams.LowPassCutoffHz,
		CurrentMusicDuckDb,
		CurrentRadioDuckDb,
		CurrentWorldDuckDb);
}

float UCountyAudioAndMixDirector::DeterministicSignedUnit(int32 Seed, int32 Salt)
{
	uint32 Hash = static_cast<uint32>(Seed * 747796405u + Salt * 2891336453u);
	Hash = ((Hash >> ((Hash >> 28u) + 4u)) ^ Hash) * 277803737u;
	Hash = (Hash >> 22u) ^ Hash;
	const float Norm01 = static_cast<float>(Hash & 0xFFFFu) / 65535.0f;
	return Norm01 * 2.0f - 1.0f;
}
