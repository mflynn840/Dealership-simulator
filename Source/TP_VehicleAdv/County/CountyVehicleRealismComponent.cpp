// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "County/CountyVehicleRealismComponent.h"
#include "Math/UnrealMathUtility.h"

namespace CountyVehRealismConstants
{
	static constexpr int32 NumWheels = 4;
	static constexpr int32 NumDamageZones = 9;
	static constexpr float MinLegalTreadMm = 1.6f;
	static constexpr float LowFuelFraction = 0.14f;
	static constexpr float LowOilFraction = 0.55f;
	static constexpr float LowOilPressurePsi = 14.0f;
	static constexpr float MinCrankVoltage = 10.6f;
	static constexpr float MinBatteryChargeToCrank = 0.18f;
	static constexpr float SignalBlinkFrequencyHz = 1.45f;
	static constexpr float BrakeHeatScale = 3.2f;
	static constexpr float BrakeCoolAmbientRate = 0.045f;
	static constexpr float MaxBrakeTempC = 820.0f;
	static constexpr float MaxTireTempC = 128.0f;
	static constexpr float SeatbeltAlertSpeedKmh = 12.0f;
	static constexpr float TotalLossCostRatio = 1.0f;
	static constexpr float ReferenceVehicleValueCents = 2400000.0f;

	static const TCHAR* GetZoneDisplayName(ECountyVehRealismDamageZone Zone)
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
		default:                                         return TEXT("Body Panel");
		}
	}

	static bool ZoneRequiresPaint(ECountyVehRealismDamageZone Zone)
	{
		return Zone != ECountyVehRealismDamageZone::Windshield
			&& Zone != ECountyVehRealismDamageZone::Undercarriage
			&& Zone != ECountyVehRealismDamageZone::EngineBay;
	}

	static void GetZoneDefaultRepairSpec(
		ECountyVehRealismDamageZone Zone,
		int64& OutPartsCents,
		float& OutLaborHours)
	{
		switch (Zone)
		{
		case ECountyVehRealismDamageZone::FrontBumper:   OutPartsCents = 85000;  OutLaborHours = 3.2f; break;
		case ECountyVehRealismDamageZone::Hood:          OutPartsCents = 110000; OutLaborHours = 3.8f; break;
		case ECountyVehRealismDamageZone::Windshield:    OutPartsCents = 58000;  OutLaborHours = 2.0f; break;
		case ECountyVehRealismDamageZone::Doors:         OutPartsCents = 165000; OutLaborHours = 5.5f; break;
		case ECountyVehRealismDamageZone::QuarterPanels: OutPartsCents = 185000; OutLaborHours = 6.5f; break;
		case ECountyVehRealismDamageZone::RearBumper:    OutPartsCents = 78000;  OutLaborHours = 2.8f; break;
		case ECountyVehRealismDamageZone::Roof:          OutPartsCents = 220000; OutLaborHours = 7.5f; break;
		case ECountyVehRealismDamageZone::Undercarriage: OutPartsCents = 240000; OutLaborHours = 6.0f; break;
		case ECountyVehRealismDamageZone::EngineBay:     OutPartsCents = 380000; OutLaborHours = 11.0f; break;
		default:                                         OutPartsCents = 90000;  OutLaborHours = 3.0f; break;
		}
	}

	static float GetSurfaceBaseGrip(ECountyVehRealismSurfaceType Surface)
	{
		switch (Surface)
		{
		case ECountyVehRealismSurfaceType::Dry:    return 1.00f;
		case ECountyVehRealismSurfaceType::Wet:    return 0.78f;
		case ECountyVehRealismSurfaceType::Snow:   return 0.42f;
		case ECountyVehRealismSurfaceType::Gravel: return 0.68f;
		case ECountyVehRealismSurfaceType::Mud:    return 0.50f;
		default:                                   return 1.00f;
		}
	}

	static float GetTargetPsiForWheel(const FCountyVehRealismConfig& Config, ECountyVehRealismWheelIndex Corner)
	{
		return (Corner == ECountyVehRealismWheelIndex::FrontLeft || Corner == ECountyVehRealismWheelIndex::FrontRight)
			? Config.TargetFrontTirePsi
			: Config.TargetRearTirePsi;
	}

	static void EnsureArraysInitialized(const FCountyVehRealismConfig& Config, FCountyVehRealismState& State)
	{
		if (State.Wheels.Num() != NumWheels)
		{
			State.Wheels.SetNum(NumWheels);
			for (int32 Idx = 0; Idx < NumWheels; ++Idx)
			{
				const ECountyVehRealismWheelIndex Corner = static_cast<ECountyVehRealismWheelIndex>(Idx);
				FCountyVehRealismWheelState& Wheel = State.Wheels[Idx];
				Wheel.Corner = Corner;
				Wheel.TreadDepthMm = Config.NewTreadDepthMm;
				Wheel.TirePressurePsi = GetTargetPsiForWheel(Config, Corner);
				Wheel.LeakRatePsiPerMin = 0.0f;
				Wheel.Condition = ECountyVehRealismTireCondition::Healthy;
				Wheel.TireTempC = 22.0f;
				Wheel.GripMultiplier = 1.0f;
				Wheel.BrakePadThicknessMm = Config.NewBrakePadMm;
				Wheel.BrakeTempC = 25.0f;
				Wheel.BrakeFadeFactor = 1.0f;
				Wheel.AlignmentDriftDeg = 0.0f;
				Wheel.WheelSlipRatio = 0.0f;
				Wheel.bAbsSensorHealthy = true;
			}
		}

		if (State.DamageZones.Num() != NumDamageZones)
		{
			State.DamageZones.SetNum(NumDamageZones);
			for (int32 Idx = 0; Idx < NumDamageZones; ++Idx)
			{
				const ECountyVehRealismDamageZone Zone = static_cast<ECountyVehRealismDamageZone>(Idx);
				FCountyVehRealismZoneState& ZoneState = State.DamageZones[Idx];
				ZoneState.Zone = Zone;
				ZoneState.IntegrityPercent = 100.0f;
				ZoneState.ImpactCount = 0;
				GetZoneDefaultRepairSpec(Zone, ZoneState.FullPartsCostCents, ZoneState.FullLaborHours);
			}
		}
	}

	static bool IsDiesel(ECountyVehRealismFuelGrade Grade)
	{
		return Grade == ECountyVehRealismFuelGrade::Diesel;
	}

	static bool IsElectric(ECountyVehRealismFuelGrade Grade)
	{
		return Grade == ECountyVehRealismFuelGrade::ElectricKWh;
	}

	static float GetFuelOctaneNumber(ECountyVehRealismFuelGrade Grade)
	{
		switch (Grade)
		{
		case ECountyVehRealismFuelGrade::Octane87: return 87.0f;
		case ECountyVehRealismFuelGrade::Octane89: return 89.0f;
		case ECountyVehRealismFuelGrade::Octane93: return 93.0f;
		default:                                   return 0.0f;
		}
	}

	static float ComputeBatteryRestingVoltage(float ChargeFraction)
	{
		// Realistic lead-acid 12V open-circuit voltage curve (11.5V flat .. 12.68V full)
		const float Clamped = FMath::Clamp(ChargeFraction, 0.0f, 1.0f);
		return 11.45f + 1.23f * FMath::Pow(Clamped, 0.85f);
	}
} // namespace CountyVehRealismConstants

UCountyVehicleRealismComponent::UCountyVehicleRealismComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
	InitializeDefaults();
}

void UCountyVehicleRealismComponent::BeginPlay()
{
	Super::BeginPlay();
	CountyVehRealismConstants::EnsureArraysInitialized(Config, State);
}

void UCountyVehicleRealismComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (bAutoTickSimulation && DeltaTime > 0.0f)
	{
		TickSimulation(DeltaTime, PendingSimInput);
	}
}

void UCountyVehicleRealismComponent::InitializeDefaults()
{
	State = FCountyVehRealismState();
	State.FuelLiters = Config.FuelCapacityLiters;
	State.LoadedFuelGrade = Config.RequiredFuelGrade;
	State.AverageConsumptionLPer100Km = Config.BaseCombinedLitersPer100Km;
	State.OilLevelLiters = Config.OilCapacityLiters;
	State.OilViscosityScore = 1.0f;
	State.CoolantLevelLiters = Config.CoolantCapacityLiters;
	State.EngineTempC = 22.0f;
	State.OilTempC = 22.0f;
	State.EngineHealthPercent = 100.0f;
	State.BatteryChargeFraction = 1.0f;
	State.BatteryVoltage = CountyVehRealismConstants::ComputeBatteryRestingVoltage(1.0f);
	State.AlternatorHealth = 1.0f;
	CountyVehRealismConstants::EnsureArraysInitialized(Config, State);
}

float UCountyVehicleRealismComponent::ComputeFuelGradeCompatibility(
	ECountyVehRealismFuelGrade Required,
	ECountyVehRealismFuelGrade Loaded,
	float& OutKnockPenalty)
{
	OutKnockPenalty = 0.0f;

	if (Required == Loaded)
	{
		return 1.0f;
	}

	const bool bReqEV = CountyVehRealismConstants::IsElectric(Required);
	const bool bLoadEV = CountyVehRealismConstants::IsElectric(Loaded);
	if (bReqEV != bLoadEV)
	{
		OutKnockPenalty = 1.0f;
		return 0.0f;
	}

	const bool bReqDiesel = CountyVehRealismConstants::IsDiesel(Required);
	const bool bLoadDiesel = CountyVehRealismConstants::IsDiesel(Loaded);
	if (bReqDiesel != bLoadDiesel)
	{
		// Catastrophic misfuel (gas in diesel or diesel in gas)
		OutKnockPenalty = 0.72f;
		return 0.28f;
	}

	const float ReqOct = CountyVehRealismConstants::GetFuelOctaneNumber(Required);
	const float LoadOct = CountyVehRealismConstants::GetFuelOctaneNumber(Loaded);
	if (LoadOct >= ReqOct)
	{
		// Higher octane than required runs cleanly with negligible gain
		return 1.0f;
	}

	const float Deficit = ReqOct - LoadOct;
	OutKnockPenalty = FMath::Clamp(Deficit * 0.025f, 0.0f, 0.22f);
	return FMath::Clamp(1.0f - OutKnockPenalty * 0.75f, 0.78f, 1.0f);
}

float UCountyVehicleRealismComponent::ComputeTireGripMultiplier(
	const FCountyVehRealismConfig& InConfig,
	const FCountyVehRealismWheelState& Wheel,
	ECountyVehRealismSurfaceType Surface,
	float CompoundBonus)
{
	if (Wheel.Condition == ECountyVehRealismTireCondition::Blowout || Wheel.TirePressurePsi <= 3.0f)
	{
		return 0.16f;
	}

	const float BaseGrip = CountyVehRealismConstants::GetSurfaceBaseGrip(Surface);
	const float TargetPsi = CountyVehRealismConstants::GetTargetPsiForWheel(InConfig, Wheel.Corner);
	const float PsiDelta = Wheel.TirePressurePsi - TargetPsi;

	// Under-inflation loses lateral stability; severe over-inflation shrinks contact patch.
	float PressureFactor = 1.0f;
	if (PsiDelta < 0.0f)
	{
		const float UnderRatio = FMath::Clamp(-PsiDelta / FMath::Max(TargetPsi, 1.0f), 0.0f, 0.9f);
		PressureFactor = 1.0f - UnderRatio * 0.48f;
	}
	else
	{
		const float OverRatio = FMath::Clamp(PsiDelta / FMath::Max(TargetPsi, 1.0f), 0.0f, 0.8f);
		PressureFactor = 1.0f - OverRatio * 0.24f;
	}

	// Tread depth drives wet/snow/mud hydroplaning & evacuation dramatically.
	const float TreadRatio = FMath::Clamp(Wheel.TreadDepthMm / FMath::Max(InConfig.NewTreadDepthMm, 1.0f), 0.0f, 1.0f);
	float TreadFactor = 1.0f;
	switch (Surface)
	{
	case ECountyVehRealismSurfaceType::Dry:
		// Semi-bald tires slightly maintain dry contact until cord exposure
		TreadFactor = (Wheel.TreadDepthMm < 0.8f) ? 0.78f : (0.94f + 0.06f * TreadRatio);
		break;
	case ECountyVehRealismSurfaceType::Wet:
		// Steep hydroplaning drop below 3.0mm tread depth
		TreadFactor = (Wheel.TreadDepthMm <= 1.6f)
			? FMath::Lerp(0.32f, 0.56f, Wheel.TreadDepthMm / 1.6f)
			: FMath::Lerp(0.56f, 1.00f, FMath::Clamp((Wheel.TreadDepthMm - 1.6f) / (InConfig.NewTreadDepthMm - 1.6f), 0.0f, 1.0f));
		break;
	case ECountyVehRealismSurfaceType::Snow:
		TreadFactor = FMath::Lerp(0.28f, 1.00f, FMath::Pow(TreadRatio, 0.75f));
		break;
	case ECountyVehRealismSurfaceType::Mud:
		TreadFactor = FMath::Lerp(0.35f, 1.00f, FMath::Pow(TreadRatio, 0.8f));
		break;
	case ECountyVehRealismSurfaceType::Gravel:
		TreadFactor = FMath::Lerp(0.68f, 1.00f, TreadRatio);
		break;
	}

	// Tire temperature curve: cold rubber is stiff, 65-95C optimal, >110C greasy.
	float TempFactor = 1.0f;
	if (Wheel.TireTempC < 45.0f)
	{
		TempFactor = FMath::Lerp(0.88f, 1.0f, FMath::Clamp((Wheel.TireTempC - 0.0f) / 45.0f, 0.0f, 1.0f));
	}
	else if (Wheel.TireTempC > 100.0f)
	{
		TempFactor = FMath::Lerp(1.0f, 0.76f, FMath::Clamp((Wheel.TireTempC - 100.0f) / 35.0f, 0.0f, 1.0f));
	}

	const float PuncturePenalty = (Wheel.Condition == ECountyVehRealismTireCondition::Puncture) ? 0.62f : 1.0f;
	return FMath::Clamp(BaseGrip * PressureFactor * TreadFactor * TempFactor * PuncturePenalty * FMath::Max(CompoundBonus, 0.5f), 0.12f, 1.65f);
}

void UCountyVehicleRealismComponent::SimulateStep(
	const FCountyVehRealismConfig& InConfig,
	FCountyVehRealismState& InOutState,
	float DeltaSeconds,
	const FCountyVehicleSimInput& Input)
{
	if (!FMath::IsFinite(DeltaSeconds) || DeltaSeconds <= 0.0f)
	{
		return;
	}

	// Guard huge frames to keep numerical integration stable.
	const float Dt = FMath::Clamp(DeltaSeconds, 0.0001f, 5.0f);
	InOutState.LastSimulatedDeltaSeconds = Dt;
	CountyVehRealismConstants::EnsureArraysInitialized(InConfig, InOutState);

	const bool bIsEV = CountyVehRealismConstants::IsElectric(InConfig.RequiredFuelGrade);
	const float SpeedKmh = FMath::Max(0.0f, Input.SpeedKmh);
	const float SpeedMps = SpeedKmh / 3.6f;
	const float Throttle = FMath::Clamp(Input.ThrottleInput, 0.0f, 1.0f);
	const float Brake = FMath::Clamp(Input.BrakeInput, 0.0f, 1.0f);
	const float AmbientC = FMath::Clamp(Input.AmbientTempC, -40.0f, 55.0f);

	// ---- 1. Odometer & Trip Meters ----
	const double DistanceKm = static_cast<double>(SpeedMps * Dt) / 1000.0;
	InOutState.OdometerKm += DistanceKm;
	InOutState.TripAKm += DistanceKm;
	InOutState.TripBKm += DistanceKm;

	// ---- 2. Lights, Wipers, Signals, Cruise, Safety Controls ----
	FCountyVehRealismControlsState& Ctrl = InOutState.Controls;
	switch (Ctrl.HeadlightMode)
	{
	case ECountyVehRealismHeadlightMode::Off:
		Ctrl.bParkingLightsOn = false; Ctrl.bLowBeamOn = false; Ctrl.bHighBeamOn = false;
		break;
	case ECountyVehRealismHeadlightMode::Parking:
		Ctrl.bParkingLightsOn = true; Ctrl.bLowBeamOn = false; Ctrl.bHighBeamOn = false;
		break;
	case ECountyVehRealismHeadlightMode::LowBeam:
		Ctrl.bParkingLightsOn = true; Ctrl.bLowBeamOn = true; Ctrl.bHighBeamOn = false;
		break;
	case ECountyVehRealismHeadlightMode::HighBeam:
		Ctrl.bParkingLightsOn = true; Ctrl.bLowBeamOn = true; Ctrl.bHighBeamOn = true;
		break;
	case ECountyVehRealismHeadlightMode::Auto:
	{
		const bool bLowVisibility = (Input.AmbientLightNormalized < 0.45f) || (Input.RainIntensity > 0.35f);
		Ctrl.bParkingLightsOn = (Input.AmbientLightNormalized < 0.72f) || bLowVisibility;
		Ctrl.bLowBeamOn = bLowVisibility;
		Ctrl.bHighBeamOn = false;
		break;
	}
	}

	// Auto-cancel turn signals once wheel returns to center after a real turn
	const float AbsSteer = FMath::Abs(Input.SteeringNormalized);
	if (!Ctrl.bHazardsOn && Ctrl.TurnSignal != ECountyVehRealismTurnSignal::Off)
	{
		if (AbsSteer > 0.38f)
		{
			InOutState.bSignalPrevSteerTurned = true;
		}
		else if (InOutState.bSignalPrevSteerTurned && AbsSteer < 0.08f)
		{
			Ctrl.TurnSignal = ECountyVehRealismTurnSignal::Off;
			InOutState.bSignalPrevSteerTurned = false;
		}
	}
	else
	{
		InOutState.bSignalPrevSteerTurned = false;
	}

	const bool bAnyBlink = Ctrl.bHazardsOn || Ctrl.TurnSignal != ECountyVehRealismTurnSignal::Off;
	if (bAnyBlink)
	{
		Ctrl.SignalBlinkPhase = FMath::Fmod(Ctrl.SignalBlinkPhase + Dt * CountyVehRealismConstants::SignalBlinkFrequencyHz, 1.0f);
		Ctrl.bSignalLampLit = (Ctrl.SignalBlinkPhase < 0.5f);
	}
	else
	{
		Ctrl.SignalBlinkPhase = 0.0f;
		Ctrl.bSignalLampLit = false;
	}

	// Windshield wipers driven by selector & rain intensity
	int32 EffWiper = 0;
	switch (Ctrl.WiperMode)
	{
	case ECountyVehRealismWiperMode::Off:          EffWiper = 0; break;
	case ECountyVehRealismWiperMode::Intermittent: EffWiper = 1; break;
	case ECountyVehRealismWiperMode::Low:          EffWiper = 2; break;
	case ECountyVehRealismWiperMode::High:         EffWiper = 3; break;
	case ECountyVehRealismWiperMode::Auto:
		if (Input.RainIntensity > 0.72f)      EffWiper = 3;
		else if (Input.RainIntensity > 0.32f) EffWiper = 2;
		else if (Input.RainIntensity > 0.06f) EffWiper = 1;
		else                                  EffWiper = 0;
		break;
	}
	Ctrl.WiperEffectiveSpeed = EffWiper;
	if (EffWiper > 0)
	{
		const float CyclesPerSec = (EffWiper == 1) ? 0.35f : ((EffWiper == 2) ? 0.95f : 1.55f);
		Ctrl.WiperSweepPhase = FMath::Fmod(Ctrl.WiperSweepPhase + Dt * CyclesPerSec, 1.0f);
	}
	else
	{
		Ctrl.WiperSweepPhase = 0.0f;
	}

	// Cruise control automatic disengagement rules
	if (Ctrl.CruiseState == ECountyVehRealismCruiseState::Active || Ctrl.CruiseState == ECountyVehRealismCruiseState::Coast)
	{
		if (Brake > 0.08f || Ctrl.bParkingBrakeEngaged || Ctrl.bAbsIntervening || Input.CurrentGear <= 0 || SpeedKmh < 25.0f || !Input.bIgnitionOn)
		{
			Ctrl.CruiseState = ECountyVehRealismCruiseState::Standby;
		}
	}

	// Seatbelt chime escalation
	if (Input.bIgnitionOn && !Ctrl.bSeatbeltFastened && SpeedKmh > CountyVehRealismConstants::SeatbeltAlertSpeedKmh)
	{
		Ctrl.bSeatbeltChimeActive = true;
		Ctrl.SeatbeltChimeTimer += Dt;
	}
	else
	{
		Ctrl.bSeatbeltChimeActive = false;
		Ctrl.SeatbeltChimeTimer = 0.0f;
	}

	// ---- 3. Electrical Load, Battery, Alternator & Starter Cranking ----
	float AccessoryLoadAmps = 0.0f;
	if (Input.bIgnitionOn)          AccessoryLoadAmps += 10.5f;
	if (Ctrl.bParkingLightsOn)      AccessoryLoadAmps += 3.0f;
	if (Ctrl.bLowBeamOn)            AccessoryLoadAmps += 9.5f;
	if (Ctrl.bHighBeamOn)           AccessoryLoadAmps += 8.0f;
	if (Ctrl.bHazardsOn)            AccessoryLoadAmps += 2.5f;
	if (Ctrl.WiperEffectiveSpeed > 0) AccessoryLoadAmps += 3.5f + Ctrl.WiperEffectiveSpeed * 1.2f;
	if (Ctrl.bHornActive)           AccessoryLoadAmps += 14.0f;
	if (Ctrl.bAcEnabled)            AccessoryLoadAmps += 11.0f;
	if (Ctrl.bCabinHeatEnabled)     AccessoryLoadAmps += 7.5f;
	if (InOutState.bRadiatorFanActive) AccessoryLoadAmps += 16.0f;

	// Starter & engine lifecycle
	if (InOutState.EngineHealthPercent <= 0.5f)
	{
		InOutState.EngineState = ECountyVehRealismEngineState::Seized;
	}
	else if (!Input.bIgnitionOn)
	{
		InOutState.EngineState = ECountyVehRealismEngineState::Stopped;
		InOutState.StarterCrankTimer = 0.0f;
	}
	else if (bIsEV)
	{
		InOutState.EngineState = (InOutState.FuelLiters > 0.05f && InOutState.BatteryChargeFraction > 0.05f)
			? ECountyVehRealismEngineState::Running
			: ECountyVehRealismEngineState::Stopped;
		InOutState.StarterCrankTimer = 0.0f;
	}
	else
	{
		const float ColdStartFactor = FMath::Clamp((20.0f - AmbientC) / 40.0f, 0.0f, 1.0f);
		const float OilThickPenalty = (1.0f - InOutState.OilViscosityScore) * 0.25f;
		const float BattFactor = FMath::Clamp((InOutState.BatteryChargeFraction - 0.12f) / 0.55f, 0.0f, 1.0f);
		InOutState.StarterAttemptSuccessChance = FMath::Clamp(BattFactor * (1.0f - ColdStartFactor * 0.25f - OilThickPenalty), 0.0f, 1.0f);

		if (InOutState.EngineState == ECountyVehRealismEngineState::Stopped || InOutState.EngineState == ECountyVehRealismEngineState::Stalled)
		{
			if (Input.bStarterPressed)
			{
				if (InOutState.BatteryChargeFraction >= CountyVehRealismConstants::MinBatteryChargeToCrank)
				{
					InOutState.EngineState = ECountyVehRealismEngineState::Cranking;
					InOutState.StarterCrankTimer = 0.0f;
				}
			}
		}
		if (InOutState.EngineState == ECountyVehRealismEngineState::Cranking)
		{
			if (!Input.bStarterPressed || InOutState.BatteryChargeFraction < 0.06f)
			{
				InOutState.EngineState = ECountyVehRealismEngineState::Stopped;
				InOutState.StarterCrankTimer = 0.0f;
			}
			else
			{
				AccessoryLoadAmps += 185.0f;
				InOutState.StarterCrankTimer += Dt;
				const float RequiredCrankTime = 0.55f + ColdStartFactor * 1.15f + (1.0f - InOutState.BatteryChargeFraction) * 0.65f;
				if (InOutState.StarterCrankTimer >= RequiredCrankTime)
				{
					if (InOutState.FuelLiters > 0.05f && InOutState.FuelContamination < 0.85f)
					{
						InOutState.EngineState = ECountyVehRealismEngineState::Running;
						InOutState.StarterCrankTimer = 0.0f;
					}
					else
					{
						InOutState.EngineState = ECountyVehRealismEngineState::Stalled;
						InOutState.StarterCrankTimer = 0.0f;
					}
				}
			}
		}
		else if (InOutState.EngineState == ECountyVehRealismEngineState::Running)
		{
			if (InOutState.FuelLiters <= 0.001f || InOutState.FuelContamination >= 0.90f)
			{
				InOutState.EngineState = ECountyVehRealismEngineState::Stalled;
			}
		}
	}

	const bool bEngineRunning = (InOutState.EngineState == ECountyVehRealismEngineState::Running);

	// Alternator output (DC-DC converter for EVs)
	float RpmFactor = 0.0f;
	if (bEngineRunning)
	{
		if (bIsEV)
		{
			InOutState.AlternatorOutputAmps = InConfig.AlternatorRatedAmps * InOutState.AlternatorHealth * 0.9f;
		}
		else
		{
			RpmFactor = FMath::Clamp(Input.EngineRpm / FMath::Max(InConfig.IdleRpm * 2.2f, 1.0f), 0.35f, 1.0f);
			InOutState.AlternatorOutputAmps = InConfig.AlternatorRatedAmps * RpmFactor * InOutState.AlternatorHealth;
		}
	}
	else
	{
		InOutState.AlternatorOutputAmps = 0.0f;
	}

	const float NetAmps = InOutState.AlternatorOutputAmps - AccessoryLoadAmps;
	const float ChargeDelta = (NetAmps * (Dt / 3600.0f)) / FMath::Max(InConfig.BatteryCapacityAh, 10.0f);
	InOutState.BatteryChargeFraction = FMath::Clamp(InOutState.BatteryChargeFraction + ChargeDelta, 0.0f, 1.0f);

	const float RestingV = CountyVehRealismConstants::ComputeBatteryRestingVoltage(InOutState.BatteryChargeFraction);
	if (InOutState.EngineState == ECountyVehRealismEngineState::Cranking)
	{
		InOutState.BatteryVoltage = FMath::Max(7.2f, RestingV - 2.65f);
	}
	else if (bEngineRunning && InOutState.AlternatorOutputAmps > AccessoryLoadAmps + 2.0f)
	{
		InOutState.BatteryVoltage = FMath::Lerp(RestingV, 14.35f, InOutState.AlternatorHealth);
	}
	else
	{
		// Slight sag under load
		const float LoadSag = FMath::Clamp(AccessoryLoadAmps * 0.012f, 0.0f, 0.95f);
		InOutState.BatteryVoltage = FMath::Max(8.5f, RestingV - LoadSag);
	}

	// ---- 4. Dynamic Fuel / Energy Consumption Curve ----
	float FuelKnockPenalty = 0.0f;
	const float GradeCompat = ComputeFuelGradeCompatibility(InConfig.RequiredFuelGrade, InOutState.LoadedFuelGrade, FuelKnockPenalty);
	InOutState.CurrentTorqueEfficiency = FMath::Clamp(GradeCompat * (1.0f - InOutState.FuelContamination * 0.65f), 0.15f, 1.0f);

	// Low-fuel throttle taper to prevent hard bricking abruptly
	const float FuelFraction = FMath::Clamp(InOutState.FuelLiters / FMath::Max(InConfig.FuelCapacityLiters, 1.0f), 0.0f, 1.0f);
	InOutState.ThrottleCapMultiplier = (FuelFraction <= 0.015f) ? FMath::Lerp(0.0f, 1.0f, FuelFraction / 0.015f) : 1.0f;

	// Compute rolling resistance penalty from underinflated tires
	float AvgUnderPsiPenalty = 0.0f;
	for (const FCountyVehRealismWheelState& Wheel : InOutState.Wheels)
	{
		const float TargetPsi = CountyVehRealismConstants::GetTargetPsiForWheel(InConfig, Wheel.Corner);
		const float Under = FMath::Max(0.0f, TargetPsi - Wheel.TirePressurePsi);
		AvgUnderPsiPenalty += (Under / FMath::Max(TargetPsi, 1.0f)) * 0.18f;
	}
	AvgUnderPsiPenalty /= static_cast<float>(CountyVehRealismConstants::NumWheels);

	float FuelConsumedLiters = 0.0f;
	if (bEngineRunning)
	{
		const float LoadMassKg = FMath::Max(0.0f, Input.AdditionalLoadMassKg);
		const float MassRatio = 1.0f + (LoadMassKg / FMath::Max(InConfig.BaseCurbWeightKg, 500.0f)) * 0.62f;

		// Road grade penalty: climbing steep hills drastically raises load; downhill lowers fuel
		const float GradePct = FMath::Clamp(Input.RoadGradePercent, -20.0f, 25.0f);
		const float GradeFactor = (GradePct >= 0.0f)
			? (1.0f + GradePct * 0.085f)
			: FMath::Max(0.22f, 1.0f + GradePct * 0.045f);

		// RPM efficiency curve (sweet spot around 32-45% redline)
		const float RpmNorm = FMath::Clamp(Input.EngineRpm / FMath::Max(InConfig.RedlineRpm, 1000.0f), 0.08f, 1.05f);
		const float RpmCurve = bIsEV
			? (0.85f + 0.35f * RpmFactor)
			: (0.68f + 0.92f * FMath::Pow(RpmNorm, 1.35f));

		const float ThrottleLoad = 0.35f + 1.45f * Throttle;
		const float AccessoryFuelFactor = 1.0f
			+ (Ctrl.bAcEnabled ? (bIsEV ? 0.10f : 0.09f) : 0.0f)
			+ (Ctrl.bCabinHeatEnabled ? (bIsEV ? 0.16f : 0.02f) : 0.0f);

		const float ColdEnrich = (!bIsEV && InOutState.EngineTempC < 65.0f)
			? FMath::Lerp(1.22f, 1.0f, FMath::Clamp((InOutState.EngineTempC - AmbientC) / FMath::Max(65.0f - AmbientC, 10.0f), 0.0f, 1.0f))
			: 1.0f;

		const float OilDragFactor = bIsEV ? 1.0f : (1.0f + (1.0f - InOutState.OilViscosityScore) * 0.10f);
		const float TuneFuelMult = FMath::Clamp(Input.FuelConsumptionMultiplier, 0.5f, 2.5f);

		const float IdleRatePerSec = InConfig.BaseIdleConsumptionPerHour / 3600.0f;
		const float DistanceFuelPerKm = (InConfig.BaseCombinedLitersPer100Km / 100.0f)
			* MassRatio
			* GradeFactor
			* RpmCurve
			* ThrottleLoad
			* (1.0f + AvgUnderPsiPenalty)
			* AccessoryFuelFactor
			* ColdEnrich
			* OilDragFactor
			* TuneFuelMult;

		const bool bEVRegenActive = bIsEV && SpeedKmh > 6.0f && (Brake > 0.05f || Input.bIsCoastingRegen || GradePct < -2.0f);
		const float DriveFuelUsed = (bEVRegenActive && Input.ThrottleInput <= 0.05f) ? 0.0f : (DistanceFuelPerKm * static_cast<float>(DistanceKm));
		FuelConsumedLiters = IdleRatePerSec * AccessoryFuelFactor * Dt + DriveFuelUsed;

		// EV regenerative braking recovers energy
		if (bEVRegenActive)
		{
			const float RegenIntensity = FMath::Clamp(Brake * 0.85f + (Input.bIsCoastingRegen ? 0.25f : 0.0f) + (GradePct < -2.0f ? 0.20f : 0.0f), 0.0f, 1.0f);
			const float RegenKwh = (0.042f * MassRatio * SpeedMps / 25.0f) * RegenIntensity * Dt;
			FuelConsumedLiters -= FMath::Min(RegenKwh, InConfig.FuelCapacityLiters - InOutState.FuelLiters);
		}

		InOutState.FuelLiters = FMath::Clamp(InOutState.FuelLiters - FuelConsumedLiters, 0.0f, InConfig.FuelCapacityLiters);
		if (FuelConsumedLiters > 0.0f)
		{
			InOutState.TotalFuelUsedLiters += static_cast<double>(FuelConsumedLiters);
			InOutState.TotalDistanceForAvgKm += DistanceKm;
		}

		if (DistanceKm > 0.00001)
		{
			InOutState.InstantConsumptionLPer100Km = FMath::Clamp(static_cast<float>((FuelConsumedLiters / DistanceKm) * 100.0), -30.0f, 95.0f);
		}
		else
		{
			InOutState.InstantConsumptionLPer100Km = 0.0f;
		}

		if (InOutState.TotalDistanceForAvgKm > 0.25)
		{
			const double RawAvg = (InOutState.TotalFuelUsedLiters / InOutState.TotalDistanceForAvgKm) * 100.0;
			InOutState.AverageConsumptionLPer100Km = FMath::Clamp(static_cast<float>(RawAvg), 1.5f, 65.0f);
		}

		// Misfuel / knock wear penalty on engine health
		if (FuelKnockPenalty > 0.08f)
		{
			InOutState.EngineHealthPercent = FMath::Max(0.0f, InOutState.EngineHealthPercent - FuelKnockPenalty * 0.45f * Dt);
		}
	}
	else
	{
		InOutState.InstantConsumptionLPer100Km = 0.0f;
	}

	// ---- 5. Oil Level, Viscosity & Pressure ----
	if (InOutState.OilLeakLitersPerMin > 0.0f)
	{
		const float LeakLiters = (InOutState.OilLeakLitersPerMin / 60.0f) * Dt;
		InOutState.OilLevelLiters = FMath::Max(0.0f, InOutState.OilLevelLiters - LeakLiters);
	}

	if (bEngineRunning && !bIsEV)
	{
		// Microscopic normal burn-off + faster burn when oil is degraded/hot
		const float OilBurnPerKm = 0.00004f * (1.0f + (1.0f - InOutState.OilViscosityScore) * 3.0f);
		InOutState.OilLevelLiters = FMath::Max(0.0f, InOutState.OilLevelLiters - OilBurnPerKm * static_cast<float>(DistanceKm));

		const float TargetOilTemp = InOutState.EngineTempC + 6.0f + Throttle * 11.0f;
		InOutState.OilTempC = FMath::FInterpTo(InOutState.OilTempC, TargetOilTemp, Dt, 0.015f);

		const float KmSinceOilChange = FMath::Max(0.0f, static_cast<float>(InOutState.OdometerKm - InOutState.LastOilChangeOdometerKm));
		const float MileageWear = (KmSinceOilChange / FMath::Max(InConfig.OilChangeIntervalKm, 1000.0f)) * 0.55f;
		const float HeatWear = (InOutState.OilTempC > 115.0f) ? ((InOutState.OilTempC - 115.0f) * 0.00045f * Dt) : 0.0f;
		const float HardRpmWear = (Input.EngineRpm > InConfig.RedlineRpm * 0.88f) ? (0.00018f * Dt) : 0.0f;
		InOutState.OilViscosityScore = FMath::Clamp(FMath::Min(InOutState.OilViscosityScore - HeatWear - HardRpmWear, 1.0f - MileageWear * 0.6f), 0.12f, 1.0f);

		const float LevelRatio = FMath::Clamp(InOutState.OilLevelLiters / FMath::Max(InConfig.OilCapacityLiters, 1.0f), 0.0f, 1.0f);
		const float OilRpmPsi = FMath::Lerp(18.0f, 68.0f, FMath::Clamp(Input.EngineRpm / FMath::Max(InConfig.RedlineRpm * 0.75f, 1000.0f), 0.0f, 1.0f));
		const float ViscosityPsiFactor = FMath::Lerp(0.60f, 1.05f, InOutState.OilViscosityScore);
		const float LevelPsiFactor = (LevelRatio < 0.35f) ? (LevelRatio / 0.35f) * 0.55f : FMath::Lerp(0.55f, 1.0f, (LevelRatio - 0.35f) / 0.65f);
		InOutState.OilPressurePsi = OilRpmPsi * ViscosityPsiFactor * LevelPsiFactor;

		// Low oil starvation rapidly damages engine internals
		if (InOutState.OilPressurePsi < CountyVehRealismConstants::LowOilPressurePsi)
		{
			const float StarveSeverity = 1.0f - (InOutState.OilPressurePsi / CountyVehRealismConstants::LowOilPressurePsi);
			InOutState.EngineHealthPercent = FMath::Max(0.0f, InOutState.EngineHealthPercent - (0.35f + StarveSeverity * 1.4f) * Dt);
		}
	}
	else
	{
		InOutState.OilTempC = FMath::FInterpTo(InOutState.OilTempC, AmbientC, Dt, 0.004f);
		InOutState.OilPressurePsi = 0.0f;
	}

	// ---- 6. Coolant Level, Thermostat, Radiator Fan & Overheating ----
	if (InOutState.RadiatorLeakLitersPerMin > 0.0f)
	{
		// Leaks accelerate when system is pressurized (warm engine)
		const float PressureMult = (InOutState.EngineTempC > 70.0f) ? 1.55f : 0.75f;
		const float Loss = (InOutState.RadiatorLeakLitersPerMin / 60.0f) * PressureMult * Dt;
		InOutState.CoolantLevelLiters = FMath::Max(0.0f, InOutState.CoolantLevelLiters - Loss);
	}

	const float CoolantFraction = FMath::Clamp(InOutState.CoolantLevelLiters / FMath::Max(InConfig.CoolantCapacityLiters, 1.0f), 0.0f, 1.0f);
	if (bEngineRunning)
	{
		if (bIsEV)
		{
			// EVs stay thermally mild (battery/inverter cooling loop)
			const float EvTarget = AmbientC + 14.0f + Throttle * 22.0f + (1.0f - CoolantFraction) * 35.0f;
			InOutState.EngineTempC = FMath::FInterpTo(InOutState.EngineTempC, EvTarget, Dt, 0.05f);
			InOutState.ThermostatOpenFraction = FMath::Clamp((InOutState.EngineTempC - 35.0f) / 20.0f, 0.0f, 1.0f);
			InOutState.bRadiatorFanActive = (InOutState.EngineTempC > 48.0f);
		}
		else
		{
			// Thermostat smoothly opens across [ThermostatOpenTempC .. +9C]
			InOutState.ThermostatOpenFraction = FMath::Clamp((InOutState.EngineTempC - InConfig.ThermostatOpenTempC) / 9.0f, 0.0f, 1.0f);

			// Hysteresis electric fan control
			if (!InOutState.bRadiatorFanActive && InOutState.EngineTempC >= InConfig.FanOnTempC)
			{
				InOutState.bRadiatorFanActive = true;
			}
			else if (InOutState.bRadiatorFanActive && InOutState.EngineTempC <= InConfig.FanOffTempC)
			{
				InOutState.bRadiatorFanActive = false;
			}

			// Heat generation from combustion scaled by RPM, throttle, grade, load, and poor oil
			const float LoadFactor = 1.0f + FMath::Max(0.0f, Input.RoadGradePercent) * 0.05f + (FMath::Max(0.0f, Input.AdditionalLoadMassKg) / 2500.0f) * 0.25f;
			const float EngineRpmNorm = FMath::Clamp(Input.EngineRpm / FMath::Max(InConfig.RedlineRpm, 1000.0f), 0.1f, 1.05f);
			const float HeatInputCPerSec = (0.48f + Throttle * 1.15f + EngineRpmNorm * 0.58f) * LoadFactor * (1.0f + (1.0f - InOutState.OilViscosityScore) * 0.22f);

			// Heat rejection via radiator (requires coolant + open thermostat + airflow/fan)
			const float AirflowFactor = 0.22f + FMath::Clamp(SpeedKmh / 95.0f, 0.0f, 1.65f) + (InOutState.bRadiatorFanActive ? 0.65f : 0.0f);
			const float EffectiveCoolant = FMath::Pow(CoolantFraction, 1.15f);
			const float TempDeltaAboveAmbient = FMath::Max(0.0f, InOutState.EngineTempC - AmbientC);
			const float CoolingCPerSec = TempDeltaAboveAmbient * (0.0022f + 0.0175f * InOutState.ThermostatOpenFraction * AirflowFactor * EffectiveCoolant);

			InOutState.EngineTempC = FMath::Clamp(InOutState.EngineTempC + (HeatInputCPerSec - CoolingCPerSec) * Dt, AmbientC, 155.0f);

			// Boiling coolant vents steam and accelerates coolant loss
			InOutState.bCoolantBoiling = (InOutState.EngineTempC >= 112.0f && InOutState.CoolantLevelLiters > 0.05f);
			if (InOutState.bCoolantBoiling)
			{
				InOutState.CoolantLevelLiters = FMath::Max(0.0f, InOutState.CoolantLevelLiters - 0.012f * Dt);
			}

			InOutState.bEngineOverheating = (InOutState.EngineTempC >= InConfig.OverheatWarningTempC);
			if (InOutState.EngineTempC >= InConfig.OverheatDamageTempC)
			{
				const float ExcessC = InOutState.EngineTempC - InConfig.OverheatDamageTempC;
				const float DamagePerSec = 0.18f + ExcessC * 0.065f;
				InOutState.EngineHealthPercent = FMath::Max(0.0f, InOutState.EngineHealthPercent - DamagePerSec * Dt);
			}
		}
	}
	else
	{
		InOutState.EngineTempC = FMath::FInterpTo(InOutState.EngineTempC, AmbientC, Dt, 0.0045f);
		InOutState.ThermostatOpenFraction = 0.0f;
		InOutState.bRadiatorFanActive = false;
		InOutState.bEngineOverheating = (InOutState.EngineTempC >= InConfig.OverheatWarningTempC);
		InOutState.bCoolantBoiling = false;
	}

	// ---- 7. Per-Wheel Tires, Leaks, Temperatures, Grip, Brakes & Alignment ----
	float GripSum = 0.0f;
	float BrakeSum = 0.0f;
	float DriftSum = 0.0f;
	const float AmbientPsiOffset = (AmbientC - 20.0f) * (0.1f / 0.56f); // ~1 PSI per 5.6C
	const float WearMult = FMath::Clamp(Input.TireWearRateMultiplier, 0.25f, 3.0f);

	for (int32 Idx = 0; Idx < CountyVehRealismConstants::NumWheels; ++Idx)
	{
		FCountyVehRealismWheelState& Wheel = InOutState.Wheels[Idx];

		// Pressure leak handling
		if (Wheel.Condition == ECountyVehRealismTireCondition::Blowout)
		{
			Wheel.TirePressurePsi = 0.0f;
		}
		else if (Wheel.LeakRatePsiPerMin > 0.0f)
		{
			Wheel.TirePressurePsi = FMath::Max(0.0f, Wheel.TirePressurePsi - (Wheel.LeakRatePsiPerMin / 60.0f) * Dt);
			if (Wheel.TirePressurePsi <= 1.5f)
			{
				Wheel.Condition = ECountyVehRealismTireCondition::Blowout;
			}
		}
		else if (SpeedKmh > 2.0f)
		{
			// Subtle temperature-driven pressure stabilization on sealed tires
			const float TargetHotPsi = CountyVehRealismConstants::GetTargetPsiForWheel(InConfig, Wheel.Corner) + AmbientPsiOffset * 0.25f + (Wheel.TireTempC - 22.0f) * 0.045f;
			Wheel.TirePressurePsi = FMath::FInterpTo(Wheel.TirePressurePsi, FMath::Max(8.0f, TargetHotPsi), Dt, 0.002f);
		}

		// Tire thermal model
		const float SlipHeat = FMath::Abs(Input.SteeringNormalized) * SpeedKmh * 0.012f + Wheel.WheelSlipRatio * 18.0f;
		const float TargetTireTemp = AmbientC + FMath::Clamp(SpeedKmh * 0.22f, 0.0f, 38.0f) + SlipHeat + (Wheel.TirePressurePsi < 20.0f ? 24.0f : 0.0f);
		Wheel.TireTempC = FMath::Clamp(FMath::FInterpTo(Wheel.TireTempC, TargetTireTemp, Dt, 0.035f), AmbientC, CountyVehRealismConstants::MaxTireTempC);

		// Tread wear accelerates with speed, cornering load, roughness, bad alignment, and underinflation
		if (DistanceKm > 0.0)
		{
			const float AlignPenalty = 1.0f + FMath::Abs(Wheel.AlignmentDriftDeg) * 0.45f;
			const float CornerWear = 1.0f + FMath::Abs(Input.SteeringNormalized) * 1.4f;
			const float RoughWear = 1.0f + FMath::Clamp(Input.RoadRoughness, 0.0f, 1.0f) * 0.65f;
			const float UnderInflationWear = (Wheel.TirePressurePsi < 24.0f) ? 1.85f : 1.0f;
			// ~60,000 km tire life baseline for 6.4 mm usable tread
			const float MmPerKm = (6.4f / 60000.0f) * AlignPenalty * CornerWear * RoughWear * UnderInflationWear * WearMult;
			Wheel.TreadDepthMm = FMath::Max(0.0f, Wheel.TreadDepthMm - MmPerKm * static_cast<float>(DistanceKm));
		}

		Wheel.GripMultiplier = ComputeTireGripMultiplier(InConfig, Wheel, Input.RoadSurface, Input.TireCompoundGripBonus);
		GripSum += Wheel.GripMultiplier;

		// Brake heating, cooling, pad wear, and fade curve
		const float BrakeHeatInput = (Brake > 0.02f && SpeedKmh > 1.0f)
			? (Brake * SpeedMps * CountyVehRealismConstants::BrakeHeatScale)
			: 0.0f;
		const float BrakeCoolingRate = CountyVehRealismConstants::BrakeCoolAmbientRate * (0.45f + FMath::Clamp(SpeedKmh / 80.0f, 0.0f, 2.2f));
		const float CoolingC = (Wheel.BrakeTempC - AmbientC) * BrakeCoolingRate;
		Wheel.BrakeTempC = FMath::Clamp(Wheel.BrakeTempC + (BrakeHeatInput - CoolingC) * Dt, AmbientC, CountyVehRealismConstants::MaxBrakeTempC);

		if (Brake > 0.05f && DistanceKm > 0.0)
		{
			const float PadWearMmPerKm = (10.0f / 50000.0f) * (0.4f + Brake * 2.4f) * (Wheel.BrakeTempC > 400.0f ? 1.75f : 1.0f);
			Wheel.BrakePadThicknessMm = FMath::Max(0.0f, Wheel.BrakePadThicknessMm - PadWearMmPerKm * static_cast<float>(DistanceKm));
		}

		const float FadeOnset = InConfig.BrakeFadeStartTempC + Input.BrakeFadeThresholdBonusC;
		if (Wheel.BrakeTempC <= FadeOnset)
		{
			Wheel.BrakeFadeFactor = 1.0f;
		}
		else
		{
			const float OverFade = FMath::Clamp((Wheel.BrakeTempC - FadeOnset) / 260.0f, 0.0f, 1.0f);
			Wheel.BrakeFadeFactor = FMath::Lerp(1.0f, 0.34f, OverFade);
		}
		const float PadHealthMult = (Wheel.BrakePadThicknessMm <= 0.2f) ? 0.55f : 1.0f;
		BrakeSum += Wheel.BrakeFadeFactor * PadHealthMult;

		if (Idx < 2)
		{
			DriftSum += Wheel.AlignmentDriftDeg;
		}
	}

	InOutState.AverageGripMultiplier = GripSum / static_cast<float>(CountyVehRealismConstants::NumWheels);
	InOutState.EffectiveBrakeMultiplier = BrakeSum / static_cast<float>(CountyVehRealismConstants::NumWheels);
	InOutState.AlignmentSteeringPull = FMath::Clamp(DriftSum * 0.035f, -0.35f, 0.35f);

	// ---- 8. Dashboard Warning Lamps ----
	InOutState.ActiveWarnings.Reset();
	const bool bLowFuel = (FuelFraction <= CountyVehRealismConstants::LowFuelFraction);
	const bool bLowOil = (InOutState.OilLevelLiters / FMath::Max(InConfig.OilCapacityLiters, 1.0f) <= CountyVehRealismConstants::LowOilFraction)
		|| (bEngineRunning && !bIsEV && InOutState.OilPressurePsi < CountyVehRealismConstants::LowOilPressurePsi);
	const bool bHighTemp = InOutState.bEngineOverheating;
	const bool bBattWarn = (InOutState.BatteryVoltage < 11.85f)
		|| (bEngineRunning && InOutState.AlternatorHealth < 0.45f);

	bool bTpmsWarn = false;
	bool bAbsWarn = Ctrl.bAbsIntervening;
	bool bBrakeWearWarn = false;
	for (const FCountyVehRealismWheelState& Wheel : InOutState.Wheels)
	{
		const float TargetPsi = CountyVehRealismConstants::GetTargetPsiForWheel(InConfig, Wheel.Corner);
		if (Wheel.Condition != ECountyVehRealismTireCondition::Healthy || Wheel.TirePressurePsi < TargetPsi * 0.78f)
		{
			bTpmsWarn = true;
		}
		if (!Wheel.bAbsSensorHealthy)
		{
			bAbsWarn = true;
		}
		if (Wheel.BrakePadThicknessMm <= 2.5f)
		{
			bBrakeWearWarn = true;
		}
	}

	const bool bCheckEngine = (InOutState.EngineHealthPercent < 80.0f)
		|| (InOutState.FuelContamination > 0.15f)
		|| (InOutState.RadiatorLeakLitersPerMin > 0.05f)
		|| (InOutState.OilViscosityScore < 0.35f)
		|| (InOutState.DamageZones[static_cast<int32>(ECountyVehRealismDamageZone::EngineBay)].IntegrityPercent < 70.0f);

	if (bCheckEngine)               InOutState.ActiveWarnings.Add(ECountyVehRealismWarning::CheckEngine);
	if (bLowFuel)                   InOutState.ActiveWarnings.Add(ECountyVehRealismWarning::LowFuel);
	if (bLowOil)                    InOutState.ActiveWarnings.Add(ECountyVehRealismWarning::LowOil);
	if (bHighTemp)                  InOutState.ActiveWarnings.Add(ECountyVehRealismWarning::HighTemp);
	if (bBattWarn)                  InOutState.ActiveWarnings.Add(ECountyVehRealismWarning::Battery);
	if (bTpmsWarn)                  InOutState.ActiveWarnings.Add(ECountyVehRealismWarning::TPMS);
	if (bAbsWarn)                   InOutState.ActiveWarnings.Add(ECountyVehRealismWarning::ABS);
	if (bBrakeWearWarn)             InOutState.ActiveWarnings.Add(ECountyVehRealismWarning::BrakeWear);
	if (Ctrl.bAnyDoorAjar)          InOutState.ActiveWarnings.Add(ECountyVehRealismWarning::DoorAjar);
	if (Ctrl.bSeatbeltChimeActive || (!Ctrl.bSeatbeltFastened && Input.bIgnitionOn))
	{
		InOutState.ActiveWarnings.Add(ECountyVehRealismWarning::Seatbelt);
	}
}

void UCountyVehicleRealismComponent::TickSimulation(float DeltaSeconds, const FCountyVehicleSimInput& Input)
{
	SimulateStep(Config, State, DeltaSeconds, Input);
}

ECountyVehRealismDamageZone UCountyVehicleRealismComponent::ApplyCollisionImpulseToState(
	const FCountyVehRealismConfig& InConfig,
	FCountyVehRealismState& InOutState,
	float ImpulseNs,
	const FVector& LocalImpactDir,
	float VehicleSpeedKmh)
{
	CountyVehRealismConstants::EnsureArraysInitialized(InConfig, InOutState);

	const FVector Dir = LocalImpactDir.GetSafeNormal();
	ECountyVehRealismDamageZone Zone = ECountyVehRealismDamageZone::FrontBumper;

	if (Dir.Z > 0.65f)
	{
		Zone = ECountyVehRealismDamageZone::Roof;
	}
	else if (Dir.Z < -0.60f)
	{
		Zone = ECountyVehRealismDamageZone::Undercarriage;
	}
	else if (Dir.X >= 0.45f)
	{
		Zone = (Dir.Z > 0.25f) ? ECountyVehRealismDamageZone::Windshield
			: ((ImpulseNs > 14000.0f) ? ECountyVehRealismDamageZone::Hood : ECountyVehRealismDamageZone::FrontBumper);
	}
	else if (Dir.X <= -0.45f)
	{
		Zone = ECountyVehRealismDamageZone::RearBumper;
	}
	else
	{
		Zone = (Dir.X < -0.10f) ? ECountyVehRealismDamageZone::QuarterPanels : ECountyVehRealismDamageZone::Doors;
	}

	const float EffectiveImpulse = FMath::Max(0.0f, ImpulseNs) + FMath::Max(0.0f, VehicleSpeedKmh) * 65.0f;
	if (EffectiveImpulse < 1200.0f)
	{
		return Zone;
	}

	const float DamageDelta = FMath::Clamp((EffectiveImpulse - 1200.0f) / 380.0f, 1.0f, 75.0f);
	FCountyVehRealismZoneState& PrimaryZone = InOutState.DamageZones[static_cast<int32>(Zone)];
	PrimaryZone.IntegrityPercent = FMath::Max(0.0f, PrimaryZone.IntegrityPercent - DamageDelta);
	PrimaryZone.ImpactCount += 1;

	// Realistic secondary knock-on mechanical effects
	if (Zone == ECountyVehRealismDamageZone::FrontBumper || Zone == ECountyVehRealismDamageZone::Hood)
	{
		if (DamageDelta > 18.0f)
		{
			FCountyVehRealismZoneState& EngineZone = InOutState.DamageZones[static_cast<int32>(ECountyVehRealismDamageZone::EngineBay)];
			EngineZone.IntegrityPercent = FMath::Max(0.0f, EngineZone.IntegrityPercent - DamageDelta * 0.45f);
			EngineZone.ImpactCount += 1;
			InOutState.RadiatorLeakLitersPerMin = FMath::Min(1.5f, InOutState.RadiatorLeakLitersPerMin + (DamageDelta - 14.0f) * 0.012f);
		}
		if (DamageDelta > 28.0f)
		{
			InOutState.EngineHealthPercent = FMath::Max(0.0f, InOutState.EngineHealthPercent - DamageDelta * 0.35f);
		}
	}
	else if (Zone == ECountyVehRealismDamageZone::Undercarriage)
	{
		if (DamageDelta > 12.0f)
		{
			InOutState.OilLeakLitersPerMin = FMath::Min(0.8f, InOutState.OilLeakLitersPerMin + (DamageDelta - 10.0f) * 0.008f);
			InOutState.Wheels[0].AlignmentDriftDeg += (Dir.Y >= 0.0f ? 1.0f : -1.0f) * FMath::Clamp(DamageDelta * 0.06f, 0.3f, 3.5f);
			InOutState.Wheels[1].AlignmentDriftDeg += (Dir.Y >= 0.0f ? 1.0f : -1.0f) * FMath::Clamp(DamageDelta * 0.05f, 0.25f, 3.0f);
		}
	}
	else if (Zone == ECountyVehRealismDamageZone::Doors && DamageDelta > 16.0f)
	{
		InOutState.Controls.bAnyDoorAjar = true;
	}
	else if (Zone == ECountyVehRealismDamageZone::Roof && DamageDelta > 15.0f)
	{
		FCountyVehRealismZoneState& Windshield = InOutState.DamageZones[static_cast<int32>(ECountyVehRealismDamageZone::Windshield)];
		Windshield.IntegrityPercent = FMath::Max(0.0f, Windshield.IntegrityPercent - DamageDelta * 0.55f);
	}

	return Zone;
}

ECountyVehRealismDamageZone UCountyVehicleRealismComponent::ApplyCollisionImpulse(float ImpulseNs, const FVector& LocalImpactDir, float VehicleSpeedKmh)
{
	return ApplyCollisionImpulseToState(Config, State, ImpulseNs, LocalImpactDir, VehicleSpeedKmh);
}

FCountyVehRealismRepairQuote UCountyVehicleRealismComponent::ComputeRepairQuote(
	const FCountyVehRealismConfig& InConfig,
	const FCountyVehRealismState& InState)
{
	FCountyVehRealismRepairQuote Quote;

	for (const FCountyVehRealismZoneState& ZoneState : InState.DamageZones)
	{
		const float DamagePct = FMath::Clamp(100.0f - ZoneState.IntegrityPercent, 0.0f, 100.0f);
		if (DamagePct < 0.5f)
		{
			continue;
		}

		const float Severity = DamagePct / 100.0f;
		FCountyVehRealismRepairLineItem Item;
		Item.Zone = ZoneState.Zone;
		Item.Label = CountyVehRealismConstants::GetZoneDisplayName(ZoneState.Zone);
		Item.DamagePercent = DamagePct;
		Item.PartsCents = FMath::RoundToInt64(static_cast<double>(ZoneState.FullPartsCostCents) * Severity);
		Item.EstimatedHours = ZoneState.FullLaborHours * (0.25f + 0.75f * Severity);
		Item.LaborCents = FMath::RoundToInt64(static_cast<double>(InConfig.LaborRateCentsPerHour) * Item.EstimatedHours);
		Item.PaintCents = CountyVehRealismConstants::ZoneRequiresPaint(ZoneState.Zone)
			? FMath::RoundToInt64(42000.0 * (0.35 + 0.65 * Severity))
			: 0;

		Quote.PartsTotalCents += Item.PartsCents;
		Quote.LaborTotalCents += Item.LaborCents;
		Quote.PaintTotalCents += Item.PaintCents;
		Quote.TotalLaborHours += Item.EstimatedHours;
		Quote.LineItems.Add(Item);
	}

	// Mechanical fluid & leak line items
	if (InState.RadiatorLeakLitersPerMin > 0.005f)
	{
		Quote.MechanicalFluidServiceCents += 68000;
		Quote.TotalLaborHours += 2.5f;
	}
	if (InState.OilLeakLitersPerMin > 0.005f)
	{
		Quote.MechanicalFluidServiceCents += 54000;
		Quote.TotalLaborHours += 2.0f;
	}
	if (InState.OilViscosityScore < 0.45f)
	{
		Quote.MechanicalFluidServiceCents += 9500;
		Quote.TotalLaborHours += 0.5f;
	}
	if (InState.EngineHealthPercent < 95.0f)
	{
		const float EngineWear = (100.0f - InState.EngineHealthPercent) / 100.0f;
		Quote.MechanicalFluidServiceCents += FMath::RoundToInt64(450000.0 * EngineWear);
		Quote.TotalLaborHours += 10.0f * EngineWear;
	}

	// Tires & brakes
	bool bNeedsAlignment = false;
	for (const FCountyVehRealismWheelState& Wheel : InState.Wheels)
	{
		if (Wheel.Condition != ECountyVehRealismTireCondition::Healthy || Wheel.TreadDepthMm <= 2.2f)
		{
			Quote.TireAndBrakeCents += 19500;
			Quote.TotalLaborHours += 0.4f;
		}
		if (Wheel.BrakePadThicknessMm <= 2.8f)
		{
			Quote.TireAndBrakeCents += 12500;
			Quote.TotalLaborHours += 0.5f;
		}
		if (FMath::Abs(Wheel.AlignmentDriftDeg) > 0.4f)
		{
			bNeedsAlignment = true;
		}
	}
	if (bNeedsAlignment)
	{
		Quote.TireAndBrakeCents += 13500;
		Quote.TotalLaborHours += 1.0f;
	}

	Quote.SubtotalCents = Quote.PartsTotalCents
		+ Quote.LaborTotalCents
		+ Quote.PaintTotalCents
		+ Quote.MechanicalFluidServiceCents
		+ Quote.TireAndBrakeCents;
	Quote.TaxCents = (Quote.SubtotalCents * static_cast<int64>(InConfig.RepairTaxRateBps) + 5000) / 10000;
	Quote.TotalCents = Quote.SubtotalCents + Quote.TaxCents;
	Quote.bVehicleIsTotaled = (static_cast<float>(Quote.TotalCents) >= CountyVehRealismConstants::ReferenceVehicleValueCents * CountyVehRealismConstants::TotalLossCostRatio);
	return Quote;
}

FCountyVehRealismRepairQuote UCountyVehicleRealismComponent::CalculateRepairQuote() const
{
	return ComputeRepairQuote(Config, State);
}

float UCountyVehicleRealismComponent::Refuel(float RequestedLiters, ECountyVehRealismFuelGrade Grade, int64 PriceCentsPerLiter, int64& OutCostCents)
{
	OutCostCents = 0;
	if (RequestedLiters <= 0.0f)
	{
		return 0.0f;
	}

	const float SpaceAvailable = FMath::Max(0.0f, Config.FuelCapacityLiters - State.FuelLiters);
	const float ActualAdded = FMath::Min(RequestedLiters, SpaceAvailable);
	if (ActualAdded <= 0.0f)
	{
		return 0.0f;
	}

	const bool bReqEV = CountyVehRealismConstants::IsElectric(Config.RequiredFuelGrade);
	const bool bAddEV = CountyVehRealismConstants::IsElectric(Grade);
	if (bReqEV != bAddEV)
	{
		// Physically incompatible nozzle/charger plug
		return 0.0f;
	}

	const bool bReqDiesel = CountyVehRealismConstants::IsDiesel(Config.RequiredFuelGrade);
	const bool bAddDiesel = CountyVehRealismConstants::IsDiesel(Grade);
	if (bReqDiesel != bAddDiesel)
	{
		// Misfuel contamination blended by fraction of tank
		const float MixFraction = ActualAdded / FMath::Max(State.FuelLiters + ActualAdded, 0.1f);
		State.FuelContamination = FMath::Clamp(State.FuelContamination + MixFraction, 0.0f, 1.0f);
	}

	State.FuelLiters += ActualAdded;
	State.LoadedFuelGrade = Grade;
	OutCostCents = FMath::RoundToInt64(static_cast<double>(ActualAdded) * static_cast<double>(FMath::Max<int64>(0, PriceCentsPerLiter)));
	return ActualAdded;
}

void UCountyVehicleRealismComponent::DamageTire(ECountyVehRealismWheelIndex Corner, ECountyVehRealismTireCondition NewCondition, float LeakPsiPerMin)
{
	CountyVehRealismConstants::EnsureArraysInitialized(Config, State);
	const int32 Idx = static_cast<int32>(Corner);
	if (!State.Wheels.IsValidIndex(Idx))
	{
		return;
	}
	FCountyVehRealismWheelState& Wheel = State.Wheels[Idx];
	Wheel.Condition = NewCondition;
	if (NewCondition == ECountyVehRealismTireCondition::Blowout)
	{
		Wheel.TirePressurePsi = 0.0f;
		Wheel.LeakRatePsiPerMin = 0.0f;
	}
	else if (NewCondition == ECountyVehRealismTireCondition::Healthy)
	{
		Wheel.LeakRatePsiPerMin = 0.0f;
	}
	else
	{
		Wheel.LeakRatePsiPerMin = FMath::Max(0.1f, LeakPsiPerMin);
	}
}

void UCountyVehicleRealismComponent::ReplaceTire(ECountyVehRealismWheelIndex Corner)
{
	CountyVehRealismConstants::EnsureArraysInitialized(Config, State);
	const int32 Idx = static_cast<int32>(Corner);
	if (!State.Wheels.IsValidIndex(Idx))
	{
		return;
	}
	FCountyVehRealismWheelState& Wheel = State.Wheels[Idx];
	Wheel.TreadDepthMm = Config.NewTreadDepthMm;
	Wheel.TirePressurePsi = CountyVehRealismConstants::GetTargetPsiForWheel(Config, Corner);
	Wheel.LeakRatePsiPerMin = 0.0f;
	Wheel.Condition = ECountyVehRealismTireCondition::Healthy;
}

void UCountyVehicleRealismComponent::InflateTire(ECountyVehRealismWheelIndex Corner, float TargetPsi)
{
	CountyVehRealismConstants::EnsureArraysInitialized(Config, State);
	const int32 Idx = static_cast<int32>(Corner);
	if (!State.Wheels.IsValidIndex(Idx))
	{
		return;
	}
	FCountyVehRealismWheelState& Wheel = State.Wheels[Idx];
	if (Wheel.Condition == ECountyVehRealismTireCondition::Blowout)
	{
		return;
	}
	Wheel.TirePressurePsi = (TargetPsi > 0.0f)
		? FMath::Clamp(TargetPsi, 10.0f, 80.0f)
		: CountyVehRealismConstants::GetTargetPsiForWheel(Config, Corner);
}

void UCountyVehicleRealismComponent::ReplaceBrakePads(ECountyVehRealismWheelIndex Corner)
{
	CountyVehRealismConstants::EnsureArraysInitialized(Config, State);
	const int32 Idx = static_cast<int32>(Corner);
	if (!State.Wheels.IsValidIndex(Idx))
	{
		return;
	}
	State.Wheels[Idx].BrakePadThicknessMm = Config.NewBrakePadMm;
	State.Wheels[Idx].BrakeTempC = 25.0f;
	State.Wheels[Idx].BrakeFadeFactor = 1.0f;
}

void UCountyVehicleRealismComponent::PerformWheelAlignment()
{
	CountyVehRealismConstants::EnsureArraysInitialized(Config, State);
	for (FCountyVehRealismWheelState& Wheel : State.Wheels)
	{
		Wheel.AlignmentDriftDeg = 0.0f;
	}
	State.AlignmentSteeringPull = 0.0f;
}

void UCountyVehicleRealismComponent::TopUpOil()
{
	State.OilLevelLiters = Config.OilCapacityLiters;
}

void UCountyVehicleRealismComponent::ChangeOil()
{
	State.OilLevelLiters = Config.OilCapacityLiters;
	State.OilViscosityScore = 1.0f;
	State.OilLeakLitersPerMin = 0.0f;
	State.LastOilChangeOdometerKm = State.OdometerKm;
}

void UCountyVehicleRealismComponent::ServiceCoolant(bool bPatchRadiatorLeak)
{
	State.CoolantLevelLiters = Config.CoolantCapacityLiters;
	if (bPatchRadiatorLeak)
	{
		State.RadiatorLeakLitersPerMin = 0.0f;
	}
	State.bCoolantBoiling = false;
}

void UCountyVehicleRealismComponent::ChargeBattery(float TargetChargeFraction)
{
	State.BatteryChargeFraction = FMath::Clamp(TargetChargeFraction, 0.0f, 1.0f);
	State.BatteryVoltage = CountyVehRealismConstants::ComputeBatteryRestingVoltage(State.BatteryChargeFraction);
}

void UCountyVehicleRealismComponent::RepairZone(ECountyVehRealismDamageZone Zone)
{
	CountyVehRealismConstants::EnsureArraysInitialized(Config, State);
	const int32 Idx = static_cast<int32>(Zone);
	if (State.DamageZones.IsValidIndex(Idx))
	{
		State.DamageZones[Idx].IntegrityPercent = 100.0f;
		State.DamageZones[Idx].ImpactCount = 0;
	}
	if (Zone == ECountyVehRealismDamageZone::Doors)
	{
		State.Controls.bAnyDoorAjar = false;
	}
}

void UCountyVehicleRealismComponent::RepairAll()
{
	CountyVehRealismConstants::EnsureArraysInitialized(Config, State);
	for (FCountyVehRealismZoneState& ZoneState : State.DamageZones)
	{
		ZoneState.IntegrityPercent = 100.0f;
		ZoneState.ImpactCount = 0;
	}
	State.EngineHealthPercent = 100.0f;
	State.FuelContamination = 0.0f;
	State.AlternatorHealth = 1.0f;
	State.Controls.bAnyDoorAjar = false;
	if (State.EngineState == ECountyVehRealismEngineState::Seized)
	{
		State.EngineState = ECountyVehRealismEngineState::Stopped;
	}
	ChangeOil();
	ServiceCoolant(true);
	ChargeBattery(1.0f);
	PerformWheelAlignment();
	for (int32 Idx = 0; Idx < CountyVehRealismConstants::NumWheels; ++Idx)
	{
		const ECountyVehRealismWheelIndex Corner = static_cast<ECountyVehRealismWheelIndex>(Idx);
		ReplaceTire(Corner);
		ReplaceBrakePads(Corner);
		State.Wheels[Idx].bAbsSensorHealthy = true;
	}
}

void UCountyVehicleRealismComponent::ResetTripMeter(bool bTripA)
{
	if (bTripA)
	{
		State.TripAKm = 0.0;
	}
	else
	{
		State.TripBKm = 0.0;
	}
}

void UCountyVehicleRealismComponent::SetHeadlightMode(ECountyVehRealismHeadlightMode NewMode)
{
	State.Controls.HeadlightMode = NewMode;
}

void UCountyVehicleRealismComponent::SetTurnSignal(ECountyVehRealismTurnSignal NewSignal)
{
	State.Controls.TurnSignal = NewSignal;
	State.bSignalPrevSteerTurned = false;
}

void UCountyVehicleRealismComponent::SetHazardsEnabled(bool bEnabled)
{
	State.Controls.bHazardsOn = bEnabled;
}

void UCountyVehicleRealismComponent::SetWiperMode(ECountyVehRealismWiperMode NewMode)
{
	State.Controls.WiperMode = NewMode;
}

void UCountyVehicleRealismComponent::SetHornActive(bool bActive)
{
	State.Controls.bHornActive = bActive;
}

bool UCountyVehicleRealismComponent::SetCruiseControl(float CurrentSpeedKmh, float MinCruiseSpeedKmh)
{
	if (CurrentSpeedKmh < MinCruiseSpeedKmh || State.Controls.bParkingBrakeEngaged)
	{
		return false;
	}
	State.Controls.CruiseTargetSpeedKmh = CurrentSpeedKmh;
	State.Controls.CruiseState = ECountyVehRealismCruiseState::Active;
	return true;
}

bool UCountyVehicleRealismComponent::ResumeCruiseControl(float CurrentSpeedKmh)
{
	if (State.Controls.CruiseTargetSpeedKmh < 30.0f || CurrentSpeedKmh < 20.0f || State.Controls.bParkingBrakeEngaged)
	{
		return false;
	}
	State.Controls.CruiseState = ECountyVehRealismCruiseState::Active;
	return true;
}

void UCountyVehicleRealismComponent::CancelCruiseControl()
{
	if (State.Controls.CruiseState == ECountyVehRealismCruiseState::Active
		|| State.Controls.CruiseState == ECountyVehRealismCruiseState::Coast)
	{
		State.Controls.CruiseState = ECountyVehRealismCruiseState::Standby;
	}
}

void UCountyVehicleRealismComponent::CoastCruiseControl(float SpeedDeltaKmh)
{
	if (State.Controls.CruiseState == ECountyVehRealismCruiseState::Active
		|| State.Controls.CruiseState == ECountyVehRealismCruiseState::Coast)
	{
		State.Controls.CruiseTargetSpeedKmh = FMath::Max(30.0f, State.Controls.CruiseTargetSpeedKmh - FMath::Abs(SpeedDeltaKmh));
		State.Controls.CruiseState = ECountyVehRealismCruiseState::Coast;
	}
}

void UCountyVehicleRealismComponent::DisableCruiseControl()
{
	State.Controls.CruiseState = ECountyVehRealismCruiseState::Off;
	State.Controls.CruiseTargetSpeedKmh = 0.0f;
}

bool UCountyVehicleRealismComponent::HasWarning(ECountyVehRealismWarning Warning) const
{
	return State.ActiveWarnings.Contains(Warning);
}

float UCountyVehicleRealismComponent::GetEstimatedRangeKm() const
{
	const float EffConsumption = FMath::Max(State.AverageConsumptionLPer100Km, 1.5f);
	return FMath::Max(0.0f, (State.FuelLiters / EffConsumption) * 100.0f);
}

float UCountyVehicleRealismComponent::GetOverallConditionPercent() const
{
	if (State.DamageZones.Num() == 0)
	{
		return State.EngineHealthPercent;
	}
	float BodySum = 0.0f;
	for (const FCountyVehRealismZoneState& ZoneState : State.DamageZones)
	{
		BodySum += ZoneState.IntegrityPercent;
	}
	const float BodyAvg = BodySum / static_cast<float>(State.DamageZones.Num());
	return FMath::Clamp(BodyAvg * 0.65f + State.EngineHealthPercent * 0.35f, 0.0f, 100.0f);
}
