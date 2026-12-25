// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "County/CountyCargoAndTowingComponent.h"
#include "Math/UnrealMathUtility.h"

namespace CountyCargoInternal
{
	static void GetSafeTongueRatioBand(
		ECountyTrailerHitchType HitchType,
		float& OutMinSafe,
		float& OutMaxSafe)
	{
		if (HitchType == ECountyTrailerHitchType::Gooseneck || HitchType == ECountyTrailerHitchType::FifthWheel)
		{
			OutMinSafe = 0.15f;
			OutMaxSafe = 0.25f;
		}
		else
		{
			OutMinSafe = 0.10f;
			OutMaxSafe = 0.15f;
		}
	}

	static FCountyCargoTelemetry ComputeCargoTelemetryInternal(
		const FCountyCargoBayConfig& BayConfig,
		const TArray<FCountyCargoItem>& Items)
	{
		FCountyCargoTelemetry Tel;
		FVector WeightedPos = FVector::ZeroVector;
		float TotalMass = 0.0f;
		float TotalVolume = 0.0f;
		int64 TotalValue = 0;

		for (const FCountyCargoItem& Item : Items)
		{
			const float SafeMass = FMath::Max(0.0f, Item.MassKg);
			TotalMass += SafeMass;
			TotalVolume += FMath::Max(0.0f, Item.VolumeLiters);
			WeightedPos += Item.LocalOffsetCm * SafeMass;
			TotalValue += FMath::Max<int64>(0, Item.DeclaredValueCents);

			if (!Item.bIsStrapped || Item.StrapIntegrityPercent < 25.0f)
			{
				++Tel.LooseItemCount;
			}
			if (Item.IntegrityPercent < 99.0f)
			{
				++Tel.DamagedItemCount;
			}
			if (Item.Category == ECountyCargoCategory::ColdChain)
			{
				if (Item.CurrentTempC > Item.MaxSafeTempC || Item.CurrentTempC < Item.MinSafeTempC)
				{
					Tel.bColdChainAlert = true;
				}
				if (Item.SpoilagePercent >= 25.0f)
				{
					++Tel.SpoiledItemCount;
				}
			}
		}

		Tel.TotalCargoMassKg = TotalMass;
		Tel.TotalCargoVolumeLiters = TotalVolume;
		Tel.TotalCargoValueCents = TotalValue;
		Tel.MassUtilizationFraction = TotalMass / FMath::Max(BayConfig.MaxPayloadKg, 1.0f);
		Tel.VolumeUtilizationFraction = TotalVolume / FMath::Max(BayConfig.MaxVolumeLiters, 1.0f);
		Tel.bOverweightWarning = (TotalMass > BayConfig.MaxPayloadKg * 1.001f);

		const float EmptyMass = FMath::Max(BayConfig.EmptyVehicleMassKg, 400.0f);
		const float CombinedMass = EmptyMass + TotalMass;
		if (TotalMass > 0.0f)
		{
			const FVector CargoAvgPos = WeightedPos / TotalMass;
			Tel.CoGShiftCm = CargoAvgPos * (TotalMass / CombinedMass);
		}
		else
		{
			Tel.CoGShiftCm = FVector::ZeroVector;
		}

		// Shift axle distribution along +X forward / -X rear relative to wheelbase
		const float Wheelbase = FMath::Max(BayConfig.WheelbaseCm, 150.0f);
		const float FrontDelta = Tel.CoGShiftCm.X / Wheelbase;
		Tel.EffectiveFrontWeightFraction = FMath::Clamp(BayConfig.EmptyFrontWeightFraction + FrontDelta, 0.25f, 0.78f);

		// Vertical + lateral CoG shift raises rollover risk
		const float HeightRisk = FMath::Clamp(Tel.CoGShiftCm.Z / 60.0f, 0.0f, 1.0f);
		const float LateralRisk = FMath::Clamp(FMath::Abs(Tel.CoGShiftCm.Y) / 35.0f, 0.0f, 1.0f);
		Tel.RollInstabilityFactor = FMath::Clamp(HeightRisk * 0.65f + LateralRisk * 0.55f, 0.0f, 1.0f);
		return Tel;
	}

	static void RecomputeTrailerMetricsInternal(
		ECountyTrailerHitchClass VehicleHitchRating,
		FCountyTrailerState& Trailer,
		float TowVehicleMassKg)
	{
		if (!Trailer.bIsAttached)
		{
			Trailer.TotalTrailerMassKg = 0.0f;
			Trailer.TongueWeightKg = 0.0f;
			Trailer.SwayAngleDeg = 0.0f;
			Trailer.SwayAngularVelDegPerSec = 0.0f;
			Trailer.BrakingDistanceMultiplier = 1.0f;
			Trailer.bHitchOverloaded = false;
			Trailer.bTongueWeightUnsafe = false;
			Trailer.bSwayWarning = false;
			Trailer.bJackknifeRisk = false;
			return;
		}

		float HauledMass = 0.0f;
		for (const FCountyTrailerHauledVehicle& Veh : Trailer.HauledVehicles)
		{
			HauledMass += FMath::Max(0.0f, Veh.MassKg);
		}

		const float TotalCargoOnTrailer = FMath::Max(0.0f, Trailer.TrailerCargoMassKg) + HauledMass;
		Trailer.TotalTrailerMassKg = FMath::Max(0.0f, Trailer.EmptyTrailerMassKg) + TotalCargoOnTrailer;
		Trailer.TongueWeightKg = Trailer.TotalTrailerMassKg * FMath::Clamp(Trailer.TongueWeightRatio, 0.0f, 0.35f);

		const float MaxHitchKg = UCountyCargoAndTowingComponent::GetHitchClassRatingKg(VehicleHitchRating);
		Trailer.bHitchOverloaded = (Trailer.TotalTrailerMassKg > MaxHitchKg) || (TotalCargoOnTrailer > Trailer.MaxTrailerPayloadKg);

		float MinSafeRatio = 0.10f;
		float MaxSafeRatio = 0.15f;
		GetSafeTongueRatioBand(Trailer.HitchType, MinSafeRatio, MaxSafeRatio);
		Trailer.bTongueWeightUnsafe = (Trailer.TongueWeightRatio < MinSafeRatio * 0.85f) || (Trailer.TongueWeightRatio > MaxSafeRatio * 1.15f);

		// Critical sway speed drops steeply when tongue weight is too light; rises with anti-sway bar or fifth-wheel geometry
		const float TongueMargin = (Trailer.TongueWeightRatio - 0.075f) * 850.0f;
		const float HitchBonus = (Trailer.HitchType == ECountyTrailerHitchType::Gooseneck || Trailer.HitchType == ECountyTrailerHitchType::FifthWheel) ? 28.0f : 0.0f;
		const float AntiSwayBonus = Trailer.bHasAntiSwayBar ? 22.0f : 0.0f;
		const float LengthPenalty = FMath::Max(0.0f, Trailer.TrailerLengthM - 5.0f) * 2.5f;
		Trailer.CriticalSwaySpeedKmh = FMath::Clamp(72.0f + TongueMargin + HitchBonus + AntiSwayBonus - LengthPenalty, 48.0f, 165.0f);

		// Braking distance multiplier accounts for trailer electric brake gain
		const float SafeTowMass = FMath::Max(TowVehicleMassKg, 800.0f);
		const float EffectiveTrailerFraction = Trailer.TotalTrailerMassKg / SafeTowMass;
		const float BrakeAssist = FMath::Clamp(Trailer.TrailerBrakeControllerGain * 0.58f, 0.0f, 0.78f);
		Trailer.BrakingDistanceMultiplier = FMath::Clamp(1.0f + EffectiveTrailerFraction * (1.0f - BrakeAssist), 1.0f, 3.2f);
	}
} // namespace CountyCargoInternal

UCountyCargoAndTowingComponent::UCountyCargoAndTowingComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UCountyCargoAndTowingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (bAutoTickSimulation && DeltaTime > 0.0f)
	{
		TickCargoAndTowing(DeltaTime, PendingSimInput);
	}
}

float UCountyCargoAndTowingComponent::GetHitchClassRatingKg(ECountyTrailerHitchClass HitchClass)
{
	switch (HitchClass)
	{
	case ECountyTrailerHitchClass::Class1: return 907.0f;   // 2,000 lb
	case ECountyTrailerHitchClass::Class2: return 1588.0f;  // 3,500 lb
	case ECountyTrailerHitchClass::Class3: return 3629.0f;  // 8,000 lb
	case ECountyTrailerHitchClass::Class4: return 5443.0f;  // 12,000 lb
	case ECountyTrailerHitchClass::Class5: return 9072.0f;  // 20,000 lb
	case ECountyTrailerHitchClass::None:
	default:                               return 0.0f;
	}
}

bool UCountyCargoAndTowingComponent::LoadCargoItem(const FCountyCargoItem& Item, FString& OutError)
{
	if (Item.ItemId.IsEmpty())
	{
		OutError = TEXT("Cargo item ID cannot be empty.");
		return false;
	}
	if (CargoManifest.Num() >= BayConfig.MaxItemSlots)
	{
		OutError = TEXT("Cargo bay slot limit reached.");
		return false;
	}
	for (const FCountyCargoItem& Existing : CargoManifest)
	{
		if (Existing.ItemId == Item.ItemId)
		{
			OutError = FString::Printf(TEXT("Duplicate cargo item ID: %s"), *Item.ItemId);
			return false;
		}
	}

	const FCountyCargoTelemetry Current = CountyCargoInternal::ComputeCargoTelemetryInternal(BayConfig, CargoManifest);
	if (Current.TotalCargoMassKg + Item.MassKg > BayConfig.MaxPayloadKg)
	{
		OutError = FString::Printf(
			TEXT("Cargo exceeds max payload (%.1f / %.1f kg)."),
			Current.TotalCargoMassKg + Item.MassKg, BayConfig.MaxPayloadKg);
		return false;
	}
	if (Current.TotalCargoVolumeLiters + Item.VolumeLiters > BayConfig.MaxVolumeLiters)
	{
		OutError = FString::Printf(
			TEXT("Cargo exceeds max bay volume (%.0f / %.0f L)."),
			Current.TotalCargoVolumeLiters + Item.VolumeLiters, BayConfig.MaxVolumeLiters);
		return false;
	}

	FCountyCargoItem Clamped = Item;
	Clamped.LocalOffsetCm = FVector(
		FMath::Clamp(Item.LocalOffsetCm.X, BayConfig.BayMinLocalCm.X, BayConfig.BayMaxLocalCm.X),
		FMath::Clamp(Item.LocalOffsetCm.Y, BayConfig.BayMinLocalCm.Y, BayConfig.BayMaxLocalCm.Y),
		FMath::Clamp(Item.LocalOffsetCm.Z, BayConfig.BayMinLocalCm.Z, BayConfig.BayMaxLocalCm.Z));
	CargoManifest.Add(Clamped);
	Telemetry = CountyCargoInternal::ComputeCargoTelemetryInternal(BayConfig, CargoManifest);
	return true;
}

bool UCountyCargoAndTowingComponent::UnloadCargoItem(const FString& ItemId, FCountyCargoItem& OutRemoved)
{
	for (int32 Idx = 0; Idx < CargoManifest.Num(); ++Idx)
	{
		if (CargoManifest[Idx].ItemId == ItemId)
		{
			OutRemoved = CargoManifest[Idx];
			CargoManifest.RemoveAt(Idx);
			Telemetry = CountyCargoInternal::ComputeCargoTelemetryInternal(BayConfig, CargoManifest);
			return true;
		}
	}
	return false;
}

void UCountyCargoAndTowingComponent::UnloadAllCargo()
{
	CargoManifest.Reset();
	Telemetry = CountyCargoInternal::ComputeCargoTelemetryInternal(BayConfig, CargoManifest);
}

bool UCountyCargoAndTowingComponent::RepositionCargoItem(const FString& ItemId, const FVector& NewLocalOffsetCm)
{
	for (FCountyCargoItem& Item : CargoManifest)
	{
		if (Item.ItemId == ItemId)
		{
			Item.LocalOffsetCm = FVector(
				FMath::Clamp(NewLocalOffsetCm.X, BayConfig.BayMinLocalCm.X, BayConfig.BayMaxLocalCm.X),
				FMath::Clamp(NewLocalOffsetCm.Y, BayConfig.BayMinLocalCm.Y, BayConfig.BayMaxLocalCm.Y),
				FMath::Clamp(NewLocalOffsetCm.Z, BayConfig.BayMinLocalCm.Z, BayConfig.BayMaxLocalCm.Z));
			Telemetry = CountyCargoInternal::ComputeCargoTelemetryInternal(BayConfig, CargoManifest);
			return true;
		}
	}
	return false;
}

bool UCountyCargoAndTowingComponent::TransferCargoTo(const FString& ItemId, UCountyCargoAndTowingComponent* Destination, FString& OutError)
{
	if (!Destination)
	{
		OutError = TEXT("Destination cargo component is null.");
		return false;
	}
	if (Destination == this)
	{
		OutError = TEXT("Cannot transfer cargo to the same vehicle.");
		return false;
	}

	int32 FoundIdx = INDEX_NONE;
	for (int32 Idx = 0; Idx < CargoManifest.Num(); ++Idx)
	{
		if (CargoManifest[Idx].ItemId == ItemId)
		{
			FoundIdx = Idx;
			break;
		}
	}
	if (FoundIdx == INDEX_NONE)
	{
		OutError = TEXT("Cargo item not found in source manifest.");
		return false;
	}

	const FCountyCargoItem Copy = CargoManifest[FoundIdx];
	if (!Destination->LoadCargoItem(Copy, OutError))
	{
		return false;
	}
	CargoManifest.RemoveAt(FoundIdx);
	Telemetry = CountyCargoInternal::ComputeCargoTelemetryInternal(BayConfig, CargoManifest);
	return true;
}

void UCountyCargoAndTowingComponent::SecureAllStraps(bool bReplaceDamaged)
{
	for (FCountyCargoItem& Item : CargoManifest)
	{
		Item.bIsStrapped = true;
		if (bReplaceDamaged)
		{
			Item.StrapIntegrityPercent = 100.0f;
		}
	}
	Telemetry = CountyCargoInternal::ComputeCargoTelemetryInternal(BayConfig, CargoManifest);
}

FCountyCargoTelemetry UCountyCargoAndTowingComponent::RecomputeCargoTelemetry()
{
	Telemetry = CountyCargoInternal::ComputeCargoTelemetryInternal(BayConfig, CargoManifest);
	return Telemetry;
}

void UCountyCargoAndTowingComponent::SimulateCargoAndTrailerStep(
	const FCountyCargoBayConfig& InBayConfig,
	TArray<FCountyCargoItem>& InOutItems,
	FCountyCargoTelemetry& OutTelemetry,
	ECountyTrailerHitchClass VehicleHitchRating,
	FCountyTrailerState& InOutTrailer,
	FCountyTrailerHookupStatus& InOutHookup,
	float DeltaSeconds,
	const FCountyCargoSimInput& Input)
{
	if (!FMath::IsFinite(DeltaSeconds) || DeltaSeconds <= 0.0f)
	{
		return;
	}
	const float Dt = FMath::Clamp(DeltaSeconds, 0.0001f, 5.0f);
	const float CombinedG = FMath::Sqrt(
		Input.LongitudinalAccelG * Input.LongitudinalAccelG
		+ Input.LateralAccelG * Input.LateralAccelG
		+ Input.VerticalBumpG * Input.VerticalBumpG);

	// ---- 1. Cargo Items: Strap Decay, Shift, Shock Damage & Cold-Chain Drift ----
	const float Roughness = FMath::Clamp(Input.RoadRoughness, 0.0f, 1.0f);
	const float SpeedFactor = FMath::Clamp(Input.SpeedKmh / 80.0f, 0.0f, 1.8f);

	for (FCountyCargoItem& Item : InOutItems)
	{
		// Tie-down strap integrity decays over rough roads, hard braking, and cornering
		if (Item.bIsStrapped)
		{
			const float HardBrakeLoad = (Input.bVehicleBraking && Input.LongitudinalAccelG < -0.35f) ? FMath::Abs(Input.LongitudinalAccelG) * 1.8f : 0.0f;
			const float StrapWear = (Roughness * 0.9f * SpeedFactor + HardBrakeLoad + FMath::Abs(Input.LateralAccelG) * 0.7f) * Dt;
			Item.StrapIntegrityPercent = FMath::Max(0.0f, Item.StrapIntegrityPercent - StrapWear);
			if (Item.StrapIntegrityPercent <= 0.5f)
			{
				Item.bIsStrapped = false;
			}
		}

		// Loose cargo shifts under acceleration / cornering, distorting CoG!
		if (!Item.bIsStrapped && (FMath::Abs(Input.LateralAccelG) > 0.12f || FMath::Abs(Input.LongitudinalAccelG) > 0.18f))
		{
			Item.LocalOffsetCm.X = FMath::Clamp(
				Item.LocalOffsetCm.X - Input.LongitudinalAccelG * 18.0f * Dt,
				InBayConfig.BayMinLocalCm.X, InBayConfig.BayMaxLocalCm.X);
			Item.LocalOffsetCm.Y = FMath::Clamp(
				Item.LocalOffsetCm.Y + Input.LateralAccelG * 22.0f * Dt,
				InBayConfig.BayMinLocalCm.Y, InBayConfig.BayMaxLocalCm.Y);
		}

		// Fragile / unsecured G-force shock damage check
		const float EffectiveShockG = CombinedG * (Item.bIsStrapped ? 1.0f : 1.75f);
		const float FragileMult = (Item.Category == ECountyCargoCategory::Fragile) ? 1.0f
			: ((Item.Category == ECountyCargoCategory::Hazmat) ? 0.65f : 0.25f);
		if (EffectiveShockG > Item.MaxSafeShockG)
		{
			const float ExcessG = EffectiveShockG - Item.MaxSafeShockG;
			const float DamageDelta = ExcessG * 18.0f * FragileMult * Dt;
			Item.IntegrityPercent = FMath::Max(0.0f, Item.IntegrityPercent - DamageDelta);
		}

		// Cold-chain temperature drift & spoilage
		if (Item.Category == ECountyCargoCategory::ColdChain)
		{
			const float DoorFactor = Input.bCargoDoorOpen ? 4.5f : 1.0f;
			const float InsulationRate = (0.045f / FMath::Max(InBayConfig.InsulationRValue, 1.0f)) * DoorFactor;
			const float TargetTempC = (InBayConfig.bHasReeferUnit && Input.bReeferCompressorRunning && !Input.bCargoDoorOpen)
				? InBayConfig.ReeferTargetTempC
				: Input.AmbientTempC;

			const float Rate = (InBayConfig.bHasReeferUnit && Input.bReeferCompressorRunning && !Input.bCargoDoorOpen)
				? 0.032f
				: InsulationRate;
			Item.CurrentTempC = FMath::FInterpTo(Item.CurrentTempC, TargetTempC, Dt, Rate);

			if (Item.CurrentTempC > Item.MaxSafeTempC)
			{
				const float OverC = Item.CurrentTempC - Item.MaxSafeTempC;
				Item.SpoilagePercent = FMath::Clamp(Item.SpoilagePercent + (0.25f + OverC * 0.14f) * Dt, 0.0f, 100.0f);
			}
			else if (Item.CurrentTempC < Item.MinSafeTempC)
			{
				const float UnderC = Item.MinSafeTempC - Item.CurrentTempC;
				Item.SpoilagePercent = FMath::Clamp(Item.SpoilagePercent + (0.18f + UnderC * 0.10f) * Dt, 0.0f, 100.0f);
			}
		}
	}

	OutTelemetry = CountyCargoInternal::ComputeCargoTelemetryInternal(InBayConfig, InOutItems);

	// ---- 2. Trailer Physics, Sway Damping & Hauled Vehicle Tie-Downs ----
	const float TowVehicleMass = InBayConfig.EmptyVehicleMassKg + OutTelemetry.TotalCargoMassKg;
	CountyCargoInternal::RecomputeTrailerMetricsInternal(VehicleHitchRating, InOutTrailer, TowVehicleMass);

	if (InOutTrailer.bIsAttached)
	{
		// Natural damped spring oscillator for trailer sway angle
		const float SpeedKmh = FMath::Max(0.0f, Input.SpeedKmh);
		const float ExcessSpeedRatio = (SpeedKmh > InOutTrailer.CriticalSwaySpeedKmh)
			? ((SpeedKmh - InOutTrailer.CriticalSwaySpeedKmh) / 30.0f)
			: 0.0f;

		// Above critical speed, damping flips negative -> growing unstable fishtail sway!
		const float BaseDamping = InOutTrailer.bHasAntiSwayBar ? 3.8f : 1.75f;
		const float NetDamping = BaseDamping - ExcessSpeedRatio * 2.95f;
		const float SpringStiffness = (InOutTrailer.HitchType == ECountyTrailerHitchType::Gooseneck
			|| InOutTrailer.HitchType == ECountyTrailerHitchType::FifthWheel) ? 9.5f : 5.2f;

		const float CrosswindTorque = Input.CrosswindKph * (SpeedKmh / 90.0f) * 0.16f;
		const float SteerExcitation = Input.SteeringImpulseDeg * (SpeedKmh / 85.0f) * 0.42f;
		const float BrakeStabilizer = (Input.bVehicleBraking && InOutTrailer.TrailerBrakeControllerGain > 0.4f) ? 1.8f : 0.0f;

		const float AngularAccel = -SpringStiffness * InOutTrailer.SwayAngleDeg
			- (NetDamping + BrakeStabilizer) * InOutTrailer.SwayAngularVelDegPerSec
			+ CrosswindTorque + SteerExcitation;

		InOutTrailer.SwayAngularVelDegPerSec = FMath::Clamp(InOutTrailer.SwayAngularVelDegPerSec + AngularAccel * Dt, -85.0f, 85.0f);
		InOutTrailer.SwayAngleDeg = FMath::Clamp(InOutTrailer.SwayAngleDeg + InOutTrailer.SwayAngularVelDegPerSec * Dt, -42.0f, 42.0f);

		InOutTrailer.bSwayWarning = (FMath::Abs(InOutTrailer.SwayAngleDeg) >= 6.5f) || (ExcessSpeedRatio > 0.15f);
		InOutTrailer.bJackknifeRisk = (FMath::Abs(InOutTrailer.SwayAngleDeg) >= 22.0f);

		// Tie-down decay on hauled vehicles
		for (FCountyTrailerHauledVehicle& Hauled : InOutTrailer.HauledVehicles)
		{
			const float VehWear = (Roughness * 0.65f + FMath::Abs(Input.LateralAccelG) * 0.55f) * Dt;
			Hauled.StrapIntegrityPercent = FMath::Max(0.0f, Hauled.StrapIntegrityPercent - VehWear);
		}
	}

	// ---- 3. Tow-Truck Hookup State Machine Progression ----
	switch (InOutHookup.State)
	{
	case ECountyTrailerHookupState::Approaching:
		InOutHookup.StageProgress += Dt * 0.35f;
		if (InOutHookup.StageProgress >= 1.0f)
		{
			InOutHookup.State = ECountyTrailerHookupState::PositioningBoom;
			InOutHookup.StageProgress = 0.0f;
		}
		break;
	case ECountyTrailerHookupState::PositioningBoom:
		InOutHookup.StageProgress += Dt * 0.40f;
		if (InOutHookup.StageProgress >= 1.0f)
		{
			InOutHookup.State = ECountyTrailerHookupState::Winching;
			InOutHookup.StageProgress = 0.0f;
		}
		break;
	case ECountyTrailerHookupState::Winching:
		InOutHookup.StageProgress += Dt * 0.25f;
		InOutHookup.CableTensionKg = InOutHookup.TargetVehicleMassKg * FMath::Lerp(0.45f, 0.72f, FMath::Clamp(InOutHookup.StageProgress, 0.0f, 1.0f));
		if (InOutHookup.CableTensionKg > GetHitchClassRatingKg(VehicleHitchRating) * 1.1f)
		{
			InOutHookup.State = ECountyTrailerHookupState::Faulted;
			InOutHookup.FaultReason = TEXT("Winch cable tension exceeded safe hitch limit.");
		}
		else if (InOutHookup.StageProgress >= 1.0f)
		{
			InOutHookup.State = ECountyTrailerHookupState::SecuringChains;
			InOutHookup.StageProgress = 0.0f;
		}
		break;
	case ECountyTrailerHookupState::SecuringChains:
		InOutHookup.StageProgress += Dt * 0.50f;
		if (InOutHookup.StageProgress >= 1.0f)
		{
			InOutHookup.bSafetyChainsSecured = true;
			InOutHookup.State = ECountyTrailerHookupState::Towing;
			InOutHookup.StageProgress = 1.0f;
		}
		break;
	case ECountyTrailerHookupState::Releasing:
		InOutHookup.StageProgress += Dt * 0.45f;
		InOutHookup.bSafetyChainsSecured = false;
		InOutHookup.CableTensionKg = FMath::Max(0.0f, InOutHookup.CableTensionKg * (1.0f - Dt * 2.0f));
		if (InOutHookup.StageProgress >= 1.0f)
		{
			InOutHookup = FCountyTrailerHookupStatus();
		}
		break;
	default:
		break;
	}
}

void UCountyCargoAndTowingComponent::TickCargoAndTowing(float DeltaSeconds, const FCountyCargoSimInput& Input)
{
	SimulateCargoAndTrailerStep(
		BayConfig,
		CargoManifest,
		Telemetry,
		VehicleHitchRating,
		TrailerState,
		HookupStatus,
		DeltaSeconds,
		Input);
}

bool UCountyCargoAndTowingComponent::AttachTrailer(const FCountyTrailerState& NewTrailer, FString& OutWarning)
{
	if (VehicleHitchRating == ECountyTrailerHitchClass::None)
	{
		OutWarning = TEXT("This vehicle has no tow hitch installed.");
		return false;
	}

	TrailerState = NewTrailer;
	TrailerState.bIsAttached = true;
	TrailerState.SwayAngleDeg = 0.0f;
	TrailerState.SwayAngularVelDegPerSec = 0.0f;
	RecomputeTrailerMetrics();

	if (TrailerState.bHitchOverloaded)
	{
		OutWarning = TEXT("Warning: Trailer weight exceeds hitch rating or trailer payload capacity.");
	}
	else if (TrailerState.bTongueWeightUnsafe)
	{
		OutWarning = TEXT("Warning: Tongue weight ratio is outside safe stability range.");
	}
	return true;
}

void UCountyCargoAndTowingComponent::DetachTrailer()
{
	TrailerState.bIsAttached = false;
	RecomputeTrailerMetrics();
}

bool UCountyCargoAndTowingComponent::LoadVehicleOntoTrailer(const FCountyTrailerHauledVehicle& Vehicle, FString& OutError)
{
	if (!TrailerState.bIsAttached)
	{
		OutError = TEXT("No trailer is attached.");
		return false;
	}
	if (TrailerState.HitchType != ECountyTrailerHitchType::Gooseneck
		&& TrailerState.HitchType != ECountyTrailerHitchType::FifthWheel
		&& TrailerState.HitchType != ECountyTrailerHitchType::ReceiverFrame)
	{
		OutError = TEXT("Attached trailer type does not support hauling vehicles.");
		return false;
	}
	if (TrailerState.HauledVehicles.Num() >= TrailerState.MaxHauledVehicleCount)
	{
		OutError = TEXT("Trailer vehicle deck is full.");
		return false;
	}
	for (const FCountyTrailerHauledVehicle& Existing : TrailerState.HauledVehicles)
	{
		if (Existing.VehicleId == Vehicle.VehicleId)
		{
			OutError = TEXT("Vehicle ID is already on the trailer.");
			return false;
		}
	}

	TrailerState.HauledVehicles.Add(Vehicle);
	RecomputeTrailerMetrics();
	return true;
}

bool UCountyCargoAndTowingComponent::UnloadVehicleFromTrailer(const FString& VehicleId, FCountyTrailerHauledVehicle& OutVehicle)
{
	for (int32 Idx = 0; Idx < TrailerState.HauledVehicles.Num(); ++Idx)
	{
		if (TrailerState.HauledVehicles[Idx].VehicleId == VehicleId)
		{
			OutVehicle = TrailerState.HauledVehicles[Idx];
			TrailerState.HauledVehicles.RemoveAt(Idx);
			RecomputeTrailerMetrics();
			return true;
		}
	}
	return false;
}

void UCountyCargoAndTowingComponent::RecomputeTrailerMetrics()
{
	const float TowVehicleMass = BayConfig.EmptyVehicleMassKg + Telemetry.TotalCargoMassKg;
	CountyCargoInternal::RecomputeTrailerMetricsInternal(VehicleHitchRating, TrailerState, TowVehicleMass);
}

bool UCountyCargoAndTowingComponent::BeginTowHookup(const FString& TargetVehicleId, float TargetMassKg, FString& OutError)
{
	if (HookupStatus.State != ECountyTrailerHookupState::Idle)
	{
		OutError = TEXT("Tow boom is currently busy.");
		return false;
	}
	if (VehicleHitchRating == ECountyTrailerHitchClass::None)
	{
		OutError = TEXT("Vehicle is not equipped with a tow hitch/boom.");
		return false;
	}
	if (TargetVehicleId.IsEmpty() || TargetMassKg <= 0.0f)
	{
		OutError = TEXT("Target vehicle ID and mass must be valid.");
		return false;
	}

	HookupStatus = FCountyTrailerHookupStatus();
	HookupStatus.State = ECountyTrailerHookupState::Approaching;
	HookupStatus.TargetVehicleId = TargetVehicleId;
	HookupStatus.TargetVehicleMassKg = TargetMassKg;
	HookupStatus.StageProgress = 0.0f;
	return true;
}

void UCountyCargoAndTowingComponent::BeginTowRelease()
{
	if (HookupStatus.State == ECountyTrailerHookupState::Towing
		|| HookupStatus.State == ECountyTrailerHookupState::Faulted)
	{
		HookupStatus.State = ECountyTrailerHookupState::Releasing;
		HookupStatus.StageProgress = 0.0f;
	}
}

bool UCountyCargoAndTowingComponent::AbortTowHookup(bool bForceEmergencyRelease)
{
	if (HookupStatus.State == ECountyTrailerHookupState::Towing && !bForceEmergencyRelease)
	{
		return false;
	}
	HookupStatus = FCountyTrailerHookupStatus();
	return true;
}

int64 UCountyCargoAndTowingComponent::EstimateTowFeeCents(float DistanceKm, float TargetVehicleMassKg, bool bAfterHours)
{
	const int64 BaseHookupCents = 9500;
	const int64 PerKmCents = 425;
	const int64 HeavySurcharge = (TargetVehicleMassKg > 2800.0f) ? 6500 : 0;
	const int64 RawTotal = BaseHookupCents + HeavySurcharge + FMath::RoundToInt64(FMath::Max(0.0f, DistanceKm) * static_cast<float>(PerKmCents));
	return bAfterHours ? FMath::RoundToInt64(static_cast<double>(RawTotal) * 1.35) : RawTotal;
}
