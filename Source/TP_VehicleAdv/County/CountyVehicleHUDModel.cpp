// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "County/CountyVehicleHUDModel.h"
#include "Math/UnrealMathUtility.h"

namespace CountyVehHUDInternal
{
	static constexpr float KmToMiles = 0.62137119f;
	static constexpr float LitersToUsGallons = 0.26417205f;
	static constexpr float MpgFactorLPer100Km = 235.214583f;

	static FString FormatWithCommas(double Value, int32 DecimalPlaces)
	{
		const int32 ClampedDec = FMath::Clamp(DecimalPlaces, 0, 3);
		const FString Raw = (ClampedDec == 0)
			? FString::Printf(TEXT("%.0f"), Value)
			: FString::Printf(TEXT("%.*f"), ClampedDec, Value);

		FString IntPart;
		FString FracPart;
		if (!Raw.Split(TEXT("."), &IntPart, &FracPart))
		{
			IntPart = Raw;
		}

		const bool bNegative = IntPart.StartsWith(TEXT("-"));
		if (bNegative)
		{
			IntPart.RightChopInline(1, EAllowShrinking::No);
		}

		FString WithCommas;
		const int32 Len = IntPart.Len();
		for (int32 Idx = 0; Idx < Len; ++Idx)
		{
			if (Idx > 0 && ((Len - Idx) % 3 == 0))
			{
				WithCommas.AppendChar(TEXT(','));
			}
			WithCommas.AppendChar(IntPart[Idx]);
		}

		if (bNegative)
		{
			WithCommas = TEXT("-") + WithCommas;
		}

		return (ClampedDec > 0 && !FracPart.IsEmpty())
			? FString::Printf(TEXT("%s.%s"), *WithCommas, *FracPart)
			: WithCommas;
	}

	static FCountyVehHUDWarningEntry MakeWarningEntry(ECountyVehRealismWarning Warning)
	{
		FCountyVehHUDWarningEntry Entry;
		Entry.Warning = Warning;
		switch (Warning)
		{
		case ECountyVehRealismWarning::HighTemp:
			Entry.ShortCode = TEXT("TEMP");
			Entry.Label = TEXT("High Engine Temperature");
			Entry.Severity = ECountyVehHUDSeverity::Critical;
			Entry.bShouldBlink = true;
			break;
		case ECountyVehRealismWarning::LowOil:
			Entry.ShortCode = TEXT("OIL");
			Entry.Label = TEXT("Low Oil Pressure");
			Entry.Severity = ECountyVehHUDSeverity::Critical;
			Entry.bShouldBlink = true;
			break;
		case ECountyVehRealismWarning::Battery:
			Entry.ShortCode = TEXT("BATT");
			Entry.Label = TEXT("Battery / Charging Fault");
			Entry.Severity = ECountyVehHUDSeverity::Critical;
			Entry.bShouldBlink = false;
			break;
		case ECountyVehRealismWarning::CheckEngine:
			Entry.ShortCode = TEXT("CEL");
			Entry.Label = TEXT("Check Engine");
			Entry.Severity = ECountyVehHUDSeverity::Caution;
			Entry.bShouldBlink = false;
			break;
		case ECountyVehRealismWarning::LowFuel:
			Entry.ShortCode = TEXT("FUEL");
			Entry.Label = TEXT("Low Fuel");
			Entry.Severity = ECountyVehHUDSeverity::Caution;
			Entry.bShouldBlink = false;
			break;
		case ECountyVehRealismWarning::TPMS:
			Entry.ShortCode = TEXT("TPMS");
			Entry.Label = TEXT("Tire Pressure Low");
			Entry.Severity = ECountyVehHUDSeverity::Caution;
			Entry.bShouldBlink = false;
			break;
		case ECountyVehRealismWarning::ABS:
			Entry.ShortCode = TEXT("ABS");
			Entry.Label = TEXT("ABS Active / Fault");
			Entry.Severity = ECountyVehHUDSeverity::Caution;
			Entry.bShouldBlink = false;
			break;
		case ECountyVehRealismWarning::BrakeWear:
			Entry.ShortCode = TEXT("BRK");
			Entry.Label = TEXT("Brake Pads Worn");
			Entry.Severity = ECountyVehHUDSeverity::Caution;
			Entry.bShouldBlink = false;
			break;
		case ECountyVehRealismWarning::DoorAjar:
			Entry.ShortCode = TEXT("DOOR");
			Entry.Label = TEXT("Door Ajar");
			Entry.Severity = ECountyVehHUDSeverity::Info;
			Entry.bShouldBlink = false;
			break;
		case ECountyVehRealismWarning::Seatbelt:
			Entry.ShortCode = TEXT("BELT");
			Entry.Label = TEXT("Fasten Seatbelt");
			Entry.Severity = ECountyVehHUDSeverity::Info;
			Entry.bShouldBlink = true;
			break;
		default:
			Entry.ShortCode = TEXT("WARN");
			Entry.Label = TEXT("System Alert");
			Entry.Severity = ECountyVehHUDSeverity::Info;
			break;
		}
		return Entry;
	}

	static int32 SeveritySortKey(ECountyVehHUDSeverity Severity)
	{
		switch (Severity)
		{
		case ECountyVehHUDSeverity::Critical: return 0;
		case ECountyVehHUDSeverity::Caution:  return 1;
		default:                              return 2;
		}
	}

	static FString GetWheelCode(ECountyVehRealismWheelIndex Corner)
	{
		switch (Corner)
		{
		case ECountyVehRealismWheelIndex::FrontLeft:  return TEXT("FL");
		case ECountyVehRealismWheelIndex::FrontRight: return TEXT("FR");
		case ECountyVehRealismWheelIndex::RearLeft:   return TEXT("RL");
		case ECountyVehRealismWheelIndex::RearRight:  return TEXT("RR");
		default:                                      return TEXT("WH");
		}
	}

	static FString GetDamageZoneName(ECountyVehRealismDamageZone Zone)
	{
		switch (Zone)
		{
		case ECountyVehRealismDamageZone::FrontBumper:   return TEXT("Front Bumper");
		case ECountyVehRealismDamageZone::Hood:          return TEXT("Hood");
		case ECountyVehRealismDamageZone::Windshield:    return TEXT("Windshield");
		case ECountyVehRealismDamageZone::Doors:         return TEXT("Doors");
		case ECountyVehRealismDamageZone::QuarterPanels: return TEXT("Quarter Panels");
		case ECountyVehRealismDamageZone::RearBumper:    return TEXT("Rear Bumper");
		case ECountyVehRealismDamageZone::Roof:          return TEXT("Roof");
		case ECountyVehRealismDamageZone::Undercarriage: return TEXT("Undercarriage");
		case ECountyVehRealismDamageZone::EngineBay:     return TEXT("Engine Bay");
		default:                                         return TEXT("Body");
		}
	}

	static FString GetHeadlightBadgeText(const FCountyVehRealismControlsState& Ctrl)
	{
		if (Ctrl.bHighBeamOn) return TEXT("HI");
		if (Ctrl.bLowBeamOn)  return (Ctrl.HeadlightMode == ECountyVehRealismHeadlightMode::Auto) ? TEXT("AUTO-LO") : TEXT("LO");
		if (Ctrl.bParkingLightsOn) return TEXT("PARK");
		return (Ctrl.HeadlightMode == ECountyVehRealismHeadlightMode::Auto) ? TEXT("AUTO") : TEXT("OFF");
	}

	static FString GetWiperBadgeText(const FCountyVehRealismControlsState& Ctrl)
	{
		switch (Ctrl.WiperMode)
		{
		case ECountyVehRealismWiperMode::Off:          return TEXT("OFF");
		case ECountyVehRealismWiperMode::Intermittent: return TEXT("INT");
		case ECountyVehRealismWiperMode::Low:          return TEXT("LO");
		case ECountyVehRealismWiperMode::High:         return TEXT("HI");
		case ECountyVehRealismWiperMode::Auto:
			if (Ctrl.WiperEffectiveSpeed >= 3) return TEXT("AUTO-HI");
			if (Ctrl.WiperEffectiveSpeed == 2) return TEXT("AUTO-LO");
			if (Ctrl.WiperEffectiveSpeed == 1) return TEXT("AUTO-INT");
			return TEXT("AUTO");
		default: return TEXT("OFF");
		}
	}

	static FString GetHookupStateLabel(ECountyTrailerHookupState TowState)
	{
		switch (TowState)
		{
		case ECountyTrailerHookupState::Idle:            return TEXT("STOWED");
		case ECountyTrailerHookupState::Approaching:     return TEXT("APPROACHING");
		case ECountyTrailerHookupState::PositioningBoom: return TEXT("ALIGN BOOM");
		case ECountyTrailerHookupState::Winching:        return TEXT("WINCHING");
		case ECountyTrailerHookupState::SecuringChains:  return TEXT("CHAINS");
		case ECountyTrailerHookupState::Towing:          return TEXT("TOWING");
		case ECountyTrailerHookupState::Releasing:       return TEXT("RELEASING");
		case ECountyTrailerHookupState::Faulted:         return TEXT("FAULT");
		default:                                         return TEXT("STOWED");
		}
	}
} // namespace CountyVehHUDInternal

FString UCountyVehicleHUDLibrary::FormatGearText(int32 CurrentGear, bool bIsInPark, bool bIsElectric)
{
	if (bIsInPark)
	{
		return TEXT("P");
	}
	if (CurrentGear < 0)
	{
		return TEXT("R");
	}
	if (CurrentGear == 0)
	{
		return TEXT("N");
	}
	if (bIsElectric)
	{
		return TEXT("D");
	}
	return FString::FromInt(FMath::Clamp(CurrentGear, 1, 10));
}

FString UCountyVehicleHUDLibrary::FormatDistanceText(double DistanceKm, ECountyVehHUDUnitSystem UnitSystem, int32 DecimalPlaces)
{
	const double SafeKm = FMath::Max(0.0, DistanceKm);
	if (UnitSystem == ECountyVehHUDUnitSystem::ImperialMPH)
	{
		const double Miles = SafeKm * CountyVehHUDInternal::KmToMiles;
		return FString::Printf(TEXT("%s mi"), *CountyVehHUDInternal::FormatWithCommas(Miles, DecimalPlaces));
	}
	return FString::Printf(TEXT("%s km"), *CountyVehHUDInternal::FormatWithCommas(SafeKm, DecimalPlaces));
}

ECountyVehHUDZoneStatus UCountyVehicleHUDLibrary::ClassifyDamageStatus(float IntegrityPercent)
{
	if (IntegrityPercent >= 95.0f) return ECountyVehHUDZoneStatus::Pristine;
	if (IntegrityPercent >= 78.0f) return ECountyVehHUDZoneStatus::Minor;
	if (IntegrityPercent >= 55.0f) return ECountyVehHUDZoneStatus::Moderate;
	if (IntegrityPercent >= 30.0f) return ECountyVehHUDZoneStatus::Severe;
	return ECountyVehHUDZoneStatus::Critical;
}

FCountyVehHUDAudioParams UCountyVehicleHUDLibrary::ComputeAudioParams(
	const FCountyVehRealismConfig& Config,
	const FCountyVehRealismState& State,
	const FCountyVehHUDBuildInput& Input)
{
	FCountyVehHUDAudioParams Audio;
	const bool bRunning = (State.EngineState == ECountyVehRealismEngineState::Running);
	const bool bIsEV = (Config.RequiredFuelGrade == ECountyVehRealismFuelGrade::ElectricKWh);
	const float Redline = FMath::Max(Config.RedlineRpm, 1000.0f);
	const float RpmNorm = FMath::Clamp(Input.EngineRpm / Redline, 0.0f, 1.1f);
	const float Throttle = FMath::Clamp(Input.ThrottleInput, 0.0f, 1.0f);

	if (bRunning)
	{
		const float BasePitch = bIsEV
			? FMath::Lerp(0.55f, 2.35f, FMath::Clamp(Input.SpeedKmh / 180.0f, 0.0f, 1.0f))
			: FMath::Lerp(0.62f, 2.15f, RpmNorm);
		Audio.EnginePitchMultiplier = BasePitch * FMath::Max(Input.ExhaustPitchOffset, 0.5f);
		Audio.EngineLoadFactor = FMath::Clamp(Throttle * 0.78f + (RpmNorm * 0.22f), 0.0f, 1.0f);
		Audio.ExhaustGainMultiplier = FMath::Pow(10.0f, FMath::Clamp(Input.ExhaustGainDbOffset, -12.0f, 18.0f) / 20.0f);
	}
	else if (State.EngineState == ECountyVehRealismEngineState::Cranking)
	{
		Audio.EnginePitchMultiplier = 0.42f;
		Audio.EngineLoadFactor = 0.35f;
		Audio.ExhaustGainMultiplier = 0.35f;
	}
	else
	{
		Audio.EnginePitchMultiplier = 0.0f;
		Audio.EngineLoadFactor = 0.0f;
		Audio.ExhaustGainMultiplier = 0.0f;
	}

	// Turbo/supercharger spool whine & blow-off valve pop on sudden throttle lift
	if (bRunning && Input.MaxBoostPsi > 0.5f && !bIsEV)
	{
		const float Spool = FMath::Clamp(Throttle * FMath::Clamp((RpmNorm - 0.25f) / 0.65f, 0.0f, 1.0f), 0.0f, 1.0f);
		Audio.TurboWhineGain = Spool * 0.90f;
		if (Input.PreviousThrottle > 0.65f && Throttle < 0.18f && RpmNorm > 0.42f)
		{
			Audio.bWastegateBlowoffTrigger = true;
		}
	}

	// Exhaust crackle/shift-pop on hard upshift or spirited downshift
	if (bRunning && !bIsEV && Input.PreviousGear != Input.CurrentGear && Input.PreviousGear > 0 && Input.CurrentGear > 0)
	{
		if (RpmNorm > 0.58f)
		{
			Audio.bShiftPopTrigger = true;
			Audio.ShiftPopIntensity = FMath::Clamp((RpmNorm - 0.45f) * 1.65f, 0.25f, 1.0f);
		}
	}

	// Tire screech modulated by surface (silent on snow/mud compared to dry asphalt)
	const float SurfaceScreech = (Input.RoadSurface == ECountyVehRealismSurfaceType::Dry) ? 1.0f
		: ((Input.RoadSurface == ECountyVehRealismSurfaceType::Wet) ? 0.55f : 0.22f);
	Audio.TireScreechGain = FMath::Clamp((Input.MaxWheelSlip - 0.18f) / 0.65f, 0.0f, 1.0f) * SurfaceScreech;

	// Brake squeal when pads are low or heavily heated
	float MinPadMm = 12.0f;
	float MaxBrakeTempC = 25.0f;
	for (const FCountyVehRealismWheelState& Wheel : State.Wheels)
	{
		MinPadMm = FMath::Min(MinPadMm, Wheel.BrakePadThicknessMm);
		MaxBrakeTempC = FMath::Max(MaxBrakeTempC, Wheel.BrakeTempC);
	}
	if (Input.BrakeInput > 0.15f && Input.SpeedKmh > 6.0f)
	{
		const float WearSqueal = (MinPadMm <= 2.5f) ? FMath::Lerp(0.95f, 0.25f, MinPadMm / 2.5f) : 0.0f;
		const float HeatSqueal = (MaxBrakeTempC > 380.0f) ? FMath::Clamp((MaxBrakeTempC - 380.0f) / 300.0f, 0.0f, 0.7f) : 0.0f;
		Audio.BrakeSquealGain = FMath::Max(WearSqueal, HeatSqueal);
	}

	Audio.RadiatorFanGain = State.bRadiatorFanActive ? 0.65f : 0.0f;
	Audio.bTurnSignalRelayClick = (State.Controls.bHazardsOn || State.Controls.TurnSignal != ECountyVehRealismTurnSignal::Off)
		&& State.Controls.bSignalLampLit;
	Audio.bSeatbeltChimeActive = State.Controls.bSeatbeltChimeActive;
	Audio.WiperSwooshGain = (State.Controls.WiperEffectiveSpeed > 0)
		? FMath::Clamp(0.28f * State.Controls.WiperEffectiveSpeed, 0.0f, 1.0f)
		: 0.0f;

	return Audio;
}

FCountyVehHUDSnapshot UCountyVehicleHUDLibrary::BuildHUDSnapshot(
	const FCountyVehRealismConfig& Config,
	const FCountyVehRealismState& State,
	const FCountyVehHUDBuildInput& Input)
{
	FCountyVehHUDSnapshot Snap;
	const bool bImperial = (Input.UnitSystem == ECountyVehHUDUnitSystem::ImperialMPH);
	const bool bIsEV = (Config.RequiredFuelGrade == ECountyVehRealismFuelGrade::ElectricKWh);

	// Speed
	Snap.SpeedKph = FMath::Max(0.0f, Input.SpeedKmh);
	Snap.SpeedMph = Snap.SpeedKph * CountyVehHUDInternal::KmToMiles;
	Snap.DisplayedSpeedInt = FMath::RoundToInt(bImperial ? Snap.SpeedMph : Snap.SpeedKph);
	Snap.SpeedText = FString::FromInt(Snap.DisplayedSpeedInt);
	Snap.SpeedUnitLabel = bImperial ? TEXT("MPH") : TEXT("KPH");

	// Tachometer & Gear
	const float Redline = FMath::Max(Config.RedlineRpm, 1000.0f);
	Snap.RpmInt = FMath::RoundToInt(FMath::Max(0.0f, Input.EngineRpm));
	Snap.RedlineRpmInt = FMath::RoundToInt(Redline);
	Snap.RpmNormalized = FMath::Clamp(Input.EngineRpm / Redline, 0.0f, 1.0f);
	Snap.RpmText = FString::Printf(TEXT("%s RPM"), *CountyVehHUDInternal::FormatWithCommas(Snap.RpmInt, 0));

	if (Input.EngineRpm >= Redline * 0.99f)      Snap.ShiftLight = ECountyVehHUDShiftLight::OverRev;
	else if (Input.EngineRpm >= Redline * 0.90f) Snap.ShiftLight = ECountyVehHUDShiftLight::NearRedline;
	else if (Input.EngineRpm >= Redline * 0.78f) Snap.ShiftLight = ECountyVehHUDShiftLight::Optimal;
	else                                         Snap.ShiftLight = ECountyVehHUDShiftLight::Off;

	Snap.GearText = FormatGearText(Input.CurrentGear, Input.bIsInPark, bIsEV);

	// Fuel / EV Range
	Snap.bIsElectric = bIsEV;
	Snap.FuelNormalized = FMath::Clamp(State.FuelLiters / FMath::Max(Config.FuelCapacityLiters, 1.0f), 0.0f, 1.0f);
	const float RangeKm = (State.FuelLiters / FMath::Max(State.AverageConsumptionLPer100Km, 1.5f)) * 100.0f;
	Snap.RangeText = FormatDistanceText(RangeKm, Input.UnitSystem, 0);

	if (bIsEV)
	{
		Snap.FuelQuantityText = FString::Printf(TEXT("%.1f kWh (%.0f%%)"), State.FuelLiters, Snap.FuelNormalized * 100.0f);
		if (bImperial)
		{
			const float MiPerKwh = (100.0f / FMath::Max(State.AverageConsumptionLPer100Km, 1.0f)) * CountyVehHUDInternal::KmToMiles;
			Snap.EconomyText = FString::Printf(TEXT("%.1f mi/kWh"), MiPerKwh);
		}
		else
		{
			Snap.EconomyText = FString::Printf(TEXT("%.1f kWh/100km"), State.AverageConsumptionLPer100Km);
		}
	}
	else
	{
		if (bImperial)
		{
			const float Gal = State.FuelLiters * CountyVehHUDInternal::LitersToUsGallons;
			const float Mpg = CountyVehHUDInternal::MpgFactorLPer100Km / FMath::Max(State.AverageConsumptionLPer100Km, 1.0f);
			Snap.FuelQuantityText = FString::Printf(TEXT("%.1f gal"), Gal);
			Snap.EconomyText = FString::Printf(TEXT("%.1f MPG"), Mpg);
		}
		else
		{
			Snap.FuelQuantityText = FString::Printf(TEXT("%.1f L"), State.FuelLiters);
			Snap.EconomyText = FString::Printf(TEXT("%.1f L/100km"), State.AverageConsumptionLPer100Km);
		}
	}

	// Engine Temperature, Oil, Voltage
	Snap.TempNormalized = FMath::Clamp((State.EngineTempC - 40.0f) / 90.0f, 0.0f, 1.0f);
	Snap.EngineTempText = bImperial
		? FString::Printf(TEXT("%.0f F"), State.EngineTempC * 1.8f + 32.0f)
		: FString::Printf(TEXT("%.0f C"), State.EngineTempC);
	Snap.bOverheatFlash = State.bEngineOverheating;
	Snap.OilPressureText = FString::Printf(TEXT("%.0f PSI"), State.OilPressurePsi);
	Snap.VoltageText = FString::Printf(TEXT("%.1f V"), State.BatteryVoltage);

	// Boost Gauge
	if (Input.MaxBoostPsi > 0.5f && !bIsEV)
	{
		Snap.bShowBoostGauge = true;
		const float LoadBoost = FMath::Clamp(Input.ThrottleInput * FMath::Clamp((Snap.RpmNormalized - 0.22f) / 0.65f, 0.0f, 1.0f), 0.0f, 1.0f);
		Snap.BoostPsi = LoadBoost * Input.MaxBoostPsi;
		Snap.BoostNormalized = FMath::Clamp(Snap.BoostPsi / Input.MaxBoostPsi, 0.0f, 1.0f);
		Snap.BoostText = FString::Printf(TEXT("%.1f PSI"), Snap.BoostPsi);
	}

	// Lights, Signals, Wipers
	Snap.bHazardActive = State.Controls.bHazardsOn;
	Snap.bLeftTurnLit = State.Controls.bSignalLampLit && (State.Controls.bHazardsOn || State.Controls.TurnSignal == ECountyVehRealismTurnSignal::Left);
	Snap.bRightTurnLit = State.Controls.bSignalLampLit && (State.Controls.bHazardsOn || State.Controls.TurnSignal == ECountyVehRealismTurnSignal::Right);
	Snap.HeadlightBadge = CountyVehHUDInternal::GetHeadlightBadgeText(State.Controls);
	Snap.WiperBadge = CountyVehHUDInternal::GetWiperBadgeText(State.Controls);
	Snap.bParkingBrakeLit = State.Controls.bParkingBrakeEngaged;
	Snap.bAbsLit = State.Controls.bAbsIntervening;

	// Odometer / Trips
	Snap.OdometerText = FormatDistanceText(State.OdometerKm, Input.UnitSystem, 1);
	Snap.TripAText = FormatDistanceText(State.TripAKm, Input.UnitSystem, 1);
	Snap.TripBText = FormatDistanceText(State.TripBKm, Input.UnitSystem, 1);

	// Cruise Control badge
	const float CruiseDisplaySpeed = bImperial
		? (State.Controls.CruiseTargetSpeedKmh * CountyVehHUDInternal::KmToMiles)
		: State.Controls.CruiseTargetSpeedKmh;
	switch (State.Controls.CruiseState)
	{
	case ECountyVehRealismCruiseState::Off:
		Snap.bCruiseVisible = false;
		Snap.bCruiseActive = false;
		Snap.CruiseBadgeText = TEXT("OFF");
		break;
	case ECountyVehRealismCruiseState::Standby:
		Snap.bCruiseVisible = true;
		Snap.bCruiseActive = false;
		Snap.CruiseBadgeText = FString::Printf(TEXT("STBY %.0f"), CruiseDisplaySpeed);
		break;
	case ECountyVehRealismCruiseState::Active:
		Snap.bCruiseVisible = true;
		Snap.bCruiseActive = true;
		Snap.CruiseBadgeText = FString::Printf(TEXT("SET %.0f"), CruiseDisplaySpeed);
		break;
	case ECountyVehRealismCruiseState::Coast:
		Snap.bCruiseVisible = true;
		Snap.bCruiseActive = false;
		Snap.CruiseBadgeText = FString::Printf(TEXT("COAST %.0f"), CruiseDisplaySpeed);
		break;
	}

	// Active Warnings sorted by severity (Critical first)
	for (const ECountyVehRealismWarning Warning : State.ActiveWarnings)
	{
		Snap.Warnings.Add(CountyVehHUDInternal::MakeWarningEntry(Warning));
	}
	Snap.Warnings.Sort([](const FCountyVehHUDWarningEntry& A, const FCountyVehHUDWarningEntry& B)
	{
		return CountyVehHUDInternal::SeveritySortKey(A.Severity) < CountyVehHUDInternal::SeveritySortKey(B.Severity);
	});

	// Tire Overlay (4 corners)
	for (const FCountyVehRealismWheelState& Wheel : State.Wheels)
	{
		FCountyVehHUDTireEntry Entry;
		Entry.Corner = Wheel.Corner;
		Entry.CornerCode = CountyVehHUDInternal::GetWheelCode(Wheel.Corner);
		Entry.PressureText = (Wheel.Condition == ECountyVehRealismTireCondition::Blowout)
			? TEXT("FLAT")
			: FString::Printf(TEXT("%.0f PSI"), Wheel.TirePressurePsi);
		Entry.TempText = bImperial
			? FString::Printf(TEXT("%.0fF"), Wheel.TireTempC * 1.8f + 32.0f)
			: FString::Printf(TEXT("%.0fC"), Wheel.TireTempC);
		Entry.TreadPercent = FMath::Clamp((Wheel.TreadDepthMm / FMath::Max(Config.NewTreadDepthMm, 1.0f)) * 100.0f, 0.0f, 100.0f);
		Entry.BrakePadPercent = FMath::Clamp((Wheel.BrakePadThicknessMm / FMath::Max(Config.NewBrakePadMm, 1.0f)) * 100.0f, 0.0f, 100.0f);
		Entry.bLeakWarning = (Wheel.Condition != ECountyVehRealismTireCondition::Healthy);

		if (Wheel.Condition == ECountyVehRealismTireCondition::Blowout || Wheel.TirePressurePsi < 16.0f)
		{
			Entry.Status = ECountyVehHUDZoneStatus::Critical;
		}
		else if (Wheel.Condition == ECountyVehRealismTireCondition::Puncture || Entry.TreadPercent < 22.0f)
		{
			Entry.Status = ECountyVehHUDZoneStatus::Severe;
		}
		else if (Wheel.Condition == ECountyVehRealismTireCondition::SlowLeak || Entry.TreadPercent < 45.0f || Wheel.TirePressurePsi < 27.0f)
		{
			Entry.Status = ECountyVehHUDZoneStatus::Moderate;
		}
		else if (Entry.TreadPercent < 70.0f)
		{
			Entry.Status = ECountyVehHUDZoneStatus::Minor;
		}
		else
		{
			Entry.Status = ECountyVehHUDZoneStatus::Pristine;
		}
		Snap.TireOverlay.Add(Entry);
	}

	// Body Damage Silhouette (9 zones)
	float BodySum = 0.0f;
	for (const FCountyVehRealismZoneState& ZoneState : State.DamageZones)
	{
		FCountyVehHUDDamageZoneEntry Entry;
		Entry.Zone = ZoneState.Zone;
		Entry.Label = CountyVehHUDInternal::GetDamageZoneName(ZoneState.Zone);
		Entry.IntegrityPercent = ZoneState.IntegrityPercent;
		Entry.Status = ClassifyDamageStatus(ZoneState.IntegrityPercent);
		Snap.DamageSilhouette.Add(Entry);
		BodySum += ZoneState.IntegrityPercent;
	}
	const float BodyAvg = (State.DamageZones.Num() > 0) ? (BodySum / static_cast<float>(State.DamageZones.Num())) : 100.0f;
	Snap.OverallConditionPercent = FMath::Clamp(BodyAvg * 0.65f + State.EngineHealthPercent * 0.35f, 0.0f, 100.0f);

	// Cargo & Towing strip
	if (Input.bIncludeCargoAndTow)
	{
		Snap.bShowCargoStrip = (Input.CargoTelemetry.TotalCargoMassKg > 0.1f || Input.CargoTelemetry.bColdChainAlert);
		Snap.CargoPayloadText = FString::Printf(
			TEXT("%.0f kg (%.0f%%)"),
			Input.CargoTelemetry.TotalCargoMassKg,
			Input.CargoTelemetry.MassUtilizationFraction * 100.0f);
		Snap.bCargoAlertActive = Input.CargoTelemetry.bOverweightWarning
			|| Input.CargoTelemetry.bColdChainAlert
			|| (Input.CargoTelemetry.LooseItemCount > 0);

		Snap.bShowTrailerStrip = Input.TrailerState.bIsAttached;
		if (Input.TrailerState.bIsAttached)
		{
			Snap.TrailerSwayNormalized = FMath::Clamp(FMath::Abs(Input.TrailerState.SwayAngleDeg) / 20.0f, 0.0f, 1.0f);
			Snap.bTrailerWarningActive = Input.TrailerState.bSwayWarning
				|| Input.TrailerState.bHitchOverloaded
				|| Input.TrailerState.bTongueWeightUnsafe
				|| Input.TrailerState.bJackknifeRisk;

			if (Input.TrailerState.bJackknifeRisk)        Snap.TrailerStatusText = TEXT("JACKKNIFE RISK");
			else if (Input.TrailerState.bSwayWarning)     Snap.TrailerStatusText = TEXT("SWAY WARNING");
			else if (Input.TrailerState.bHitchOverloaded) Snap.TrailerStatusText = TEXT("HITCH OVERLOAD");
			else                                          Snap.TrailerStatusText = FString::Printf(TEXT("TOW %.0f kg"), Input.TrailerState.TotalTrailerMassKg);
		}
		Snap.TowHookupLabel = CountyVehHUDInternal::GetHookupStateLabel(Input.HookupStatus.State);
	}

	// Audio Params
	Snap.AudioParams = ComputeAudioParams(Config, State, Input);
	return Snap;
}

FCountyVehHUDSnapshot UCountyVehicleHUDLibrary::BuildHUDSnapshotFromComponents(
	const UCountyVehicleRealismComponent* RealismComponent,
	const UCountyCargoAndTowingComponent* CargoComponent,
	const FCountyVehHUDBuildInput& BaseInput)
{
	FCountyVehHUDBuildInput EffectiveInput = BaseInput;
	if (CargoComponent)
	{
		EffectiveInput.bIncludeCargoAndTow = true;
		EffectiveInput.CargoTelemetry = CargoComponent->GetCargoTelemetry();
		EffectiveInput.TrailerState = CargoComponent->GetTrailerState();
		EffectiveInput.HookupStatus = CargoComponent->GetHookupStatus();
	}

	if (!RealismComponent)
	{
		return BuildHUDSnapshot(FCountyVehRealismConfig(), FCountyVehRealismState(), EffectiveInput);
	}
	return BuildHUDSnapshot(RealismComponent->GetConfig(), RealismComponent->GetState(), EffectiveInput);
}
