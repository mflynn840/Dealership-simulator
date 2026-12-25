// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CountyVehicleRealismComponent.generated.h"

/** Fuel or energy source consumed by the vehicle powertrain. */
UENUM(BlueprintType)
enum class ECountyVehRealismFuelGrade : uint8
{
	Octane87 UMETA(DisplayName = "Regular 87"),
	Octane89 UMETA(DisplayName = "Mid-Grade 89"),
	Octane93 UMETA(DisplayName = "Premium 93"),
	Diesel UMETA(DisplayName = "Diesel"),
	ElectricKWh UMETA(DisplayName = "Electric (kWh)")
};

/** Starter/engine lifecycle state. */
UENUM(BlueprintType)
enum class ECountyVehRealismEngineState : uint8
{
	Stopped UMETA(DisplayName = "Stopped"),
	Cranking UMETA(DisplayName = "Cranking"),
	Running UMETA(DisplayName = "Running"),
	Stalled UMETA(DisplayName = "Stalled"),
	Seized UMETA(DisplayName = "Seized")
};

/** Wheel corner index in standard FL/FR/RL/RR layout. */
UENUM(BlueprintType)
enum class ECountyVehRealismWheelIndex : uint8
{
	FrontLeft = 0 UMETA(DisplayName = "Front Left"),
	FrontRight = 1 UMETA(DisplayName = "Front Right"),
	RearLeft = 2 UMETA(DisplayName = "Rear Left"),
	RearRight = 3 UMETA(DisplayName = "Rear Right")
};

/** Road surface condition driving tire grip multipliers. */
UENUM(BlueprintType)
enum class ECountyVehRealismSurfaceType : uint8
{
	Dry UMETA(DisplayName = "Dry Asphalt"),
	Wet UMETA(DisplayName = "Wet Asphalt"),
	Snow UMETA(DisplayName = "Snow / Ice"),
	Gravel UMETA(DisplayName = "Gravel"),
	Mud UMETA(DisplayName = "Mud")
};

/** Tire structural integrity state. */
UENUM(BlueprintType)
enum class ECountyVehRealismTireCondition : uint8
{
	Healthy UMETA(DisplayName = "Healthy"),
	SlowLeak UMETA(DisplayName = "Slow Leak"),
	Puncture UMETA(DisplayName = "Puncture"),
	Blowout UMETA(DisplayName = "Blowout")
};

/** Body and mechanical collision zones tracked for damage and repair quotes. */
UENUM(BlueprintType)
enum class ECountyVehRealismDamageZone : uint8
{
	FrontBumper = 0 UMETA(DisplayName = "Front Bumper"),
	Hood = 1 UMETA(DisplayName = "Hood"),
	Windshield = 2 UMETA(DisplayName = "Windshield"),
	Doors = 3 UMETA(DisplayName = "Doors"),
	QuarterPanels = 4 UMETA(DisplayName = "Quarter Panels"),
	RearBumper = 5 UMETA(DisplayName = "Rear Bumper"),
	Roof = 6 UMETA(DisplayName = "Roof"),
	Undercarriage = 7 UMETA(DisplayName = "Undercarriage"),
	EngineBay = 8 UMETA(DisplayName = "Engine Bay")
};

/** Headlight control selector state. */
UENUM(BlueprintType)
enum class ECountyVehRealismHeadlightMode : uint8
{
	Off UMETA(DisplayName = "Off"),
	Parking UMETA(DisplayName = "Parking"),
	LowBeam UMETA(DisplayName = "Low Beam"),
	HighBeam UMETA(DisplayName = "High Beam"),
	Auto UMETA(DisplayName = "Auto")
};

/** Turn signal stalk position. */
UENUM(BlueprintType)
enum class ECountyVehRealismTurnSignal : uint8
{
	Off UMETA(DisplayName = "Off"),
	Left UMETA(DisplayName = "Left"),
	Right UMETA(DisplayName = "Right")
};

/** Windshield wiper switch setting. */
UENUM(BlueprintType)
enum class ECountyVehRealismWiperMode : uint8
{
	Off UMETA(DisplayName = "Off"),
	Intermittent UMETA(DisplayName = "Intermittent"),
	Low UMETA(DisplayName = "Low"),
	High UMETA(DisplayName = "High"),
	Auto UMETA(DisplayName = "Auto")
};

/** Cruise control state machine. */
UENUM(BlueprintType)
enum class ECountyVehRealismCruiseState : uint8
{
	Off UMETA(DisplayName = "Off"),
	Standby UMETA(DisplayName = "Standby"),
	Active UMETA(DisplayName = "Active"),
	Coast UMETA(DisplayName = "Coast")
};

/** Dashboard warning lamp identifiers. */
UENUM(BlueprintType)
enum class ECountyVehRealismWarning : uint8
{
	CheckEngine UMETA(DisplayName = "Check Engine"),
	LowFuel UMETA(DisplayName = "Low Fuel"),
	LowOil UMETA(DisplayName = "Low Oil"),
	HighTemp UMETA(DisplayName = "High Engine Temp"),
	Battery UMETA(DisplayName = "Battery / Alternator"),
	TPMS UMETA(DisplayName = "TPMS / Low Tire Pressure"),
	ABS UMETA(DisplayName = "ABS Fault"),
	BrakeWear UMETA(DisplayName = "Brake Pad Wear"),
	DoorAjar UMETA(DisplayName = "Door Ajar"),
	Seatbelt UMETA(DisplayName = "Seatbelt Reminder")
};

/** Powertrain and fluid configuration defaults for a specific vehicle model. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehRealismConfig
{
	GENERATED_BODY()

	/** Primary fuel grade expected by the powertrain. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Powertrain")
	ECountyVehRealismFuelGrade RequiredFuelGrade = ECountyVehRealismFuelGrade::Octane87;

	/** Maximum fuel tank capacity in liters, or battery capacity in kWh for EVs. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Powertrain", meta = (ClampMin = "5.0"))
	float FuelCapacityLiters = 58.0f;

	/** Baseline base curb weight used for load consumption scaling (kg). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Powertrain", meta = (ClampMin = "500.0"))
	float BaseCurbWeightKg = 1550.0f;

	/** Engine displacement in liters (ignored for EVs). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Powertrain", meta = (ClampMin = "0.6", ClampMax = "8.4"))
	float EngineDisplacementLiters = 2.4f;

	/** Nominal idle fuel consumption in L/h (or kWh/h for EVs). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Powertrain", meta = (ClampMin = "0.05"))
	float BaseIdleConsumptionPerHour = 0.85f;

	/** Nominal combined consumption at cruise in L/100km (or kWh/100km for EVs). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Powertrain", meta = (ClampMin = "1.0"))
	float BaseCombinedLitersPer100Km = 8.4f;

	/** Peak RPM redline used for fuel/heat/wear curves. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Powertrain", meta = (ClampMin = "3000.0", ClampMax = "12000.0"))
	float RedlineRpm = 6500.0f;

	/** Idle RPM target once warm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Powertrain", meta = (ClampMin = "450.0", ClampMax = "1500.0"))
	float IdleRpm = 780.0f;

	/** Engine oil sump capacity in liters. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Fluids", meta = (ClampMin = "2.0"))
	float OilCapacityLiters = 4.8f;

	/** Recommended oil change interval in km. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Fluids", meta = (ClampMin = "1000.0"))
	float OilChangeIntervalKm = 12000.0f;

	/** Cooling system capacity in liters. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Fluids", meta = (ClampMin = "2.0"))
	float CoolantCapacityLiters = 7.2f;

	/** Thermostat opening temperature in Celsius. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Cooling", meta = (ClampMin = "65.0", ClampMax = "105.0"))
	float ThermostatOpenTempC = 88.0f;

	/** Electric radiator fan activation temperature in Celsius. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Cooling", meta = (ClampMin = "80.0", ClampMax = "112.0"))
	float FanOnTempC = 98.0f;

	/** Electric radiator fan deactivation temperature in Celsius. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Cooling", meta = (ClampMin = "75.0", ClampMax = "108.0"))
	float FanOffTempC = 92.0f;

	/** Overheat warning threshold in Celsius. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Cooling", meta = (ClampMin = "95.0", ClampMax = "125.0"))
	float OverheatWarningTempC = 108.0f;

	/** Engine head-gasket / thermal damage threshold in Celsius. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Cooling", meta = (ClampMin = "105.0", ClampMax = "140.0"))
	float OverheatDamageTempC = 115.0f;

	/** Target cold inflation pressure in PSI for front tires. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Tires", meta = (ClampMin = "20.0", ClampMax = "80.0"))
	float TargetFrontTirePsi = 33.0f;

	/** Target cold inflation pressure in PSI for rear tires. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Tires", meta = (ClampMin = "20.0", ClampMax = "80.0"))
	float TargetRearTirePsi = 35.0f;

	/** New tire tread depth in millimeters. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Tires", meta = (ClampMin = "4.0", ClampMax = "18.0"))
	float NewTreadDepthMm = 8.0f;

	/** New brake pad thickness in millimeters. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Brakes", meta = (ClampMin = "6.0", ClampMax = "24.0"))
	float NewBrakePadMm = 12.0f;

	/** Brake fade onset temperature in Celsius. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Brakes", meta = (ClampMin = "200.0", ClampMax = "800.0"))
	float BrakeFadeStartTempC = 420.0f;

	/** Alternator rated charging current in Amps. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Electrical", meta = (ClampMin = "40.0", ClampMax = "300.0"))
	float AlternatorRatedAmps = 120.0f;

	/** 12V battery capacity in Amp-hours. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Electrical", meta = (ClampMin = "25.0", ClampMax = "140.0"))
	float BatteryCapacityAh = 65.0f;

	/** Baseline dealership repair labor rate in integer cents per hour. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Economy", meta = (ClampMin = "2500"))
	int64 LaborRateCentsPerHour = 13500;

	/** Sales tax rate applied to repair quotes in basis points (825 = 8.25%). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Economy", meta = (ClampMin = "0", ClampMax = "2500"))
	int32 RepairTaxRateBps = 825;
};

/** Live telemetry state for a single wheel corner. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehRealismWheelState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Wheel")
	ECountyVehRealismWheelIndex Corner = ECountyVehRealismWheelIndex::FrontLeft;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Wheel")
	float TreadDepthMm = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Wheel")
	float TirePressurePsi = 33.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Wheel")
	float LeakRatePsiPerMin = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Wheel")
	ECountyVehRealismTireCondition Condition = ECountyVehRealismTireCondition::Healthy;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Wheel")
	float TireTempC = 22.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Wheel")
	float GripMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Wheel")
	float BrakePadThicknessMm = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Wheel")
	float BrakeTempC = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Wheel")
	float BrakeFadeFactor = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Wheel")
	float AlignmentDriftDeg = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Wheel")
	float WheelSlipRatio = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Wheel")
	bool bAbsSensorHealthy = true;
};

/** Live structural damage state for a single body/mechanical zone. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehRealismZoneState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Damage")
	ECountyVehRealismDamageZone Zone = ECountyVehRealismDamageZone::FrontBumper;

	/** Integrity percentage where 100 is factory pristine and 0 is destroyed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Damage", meta = (ClampMin = "0.0", ClampMax = "100.0"))
	float IntegrityPercent = 100.0f;

	/** Number of distinct impacts recorded in this zone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Damage")
	int32 ImpactCount = 0;

	/** Base replacement parts value in cents when fully destroyed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Damage")
	int64 FullPartsCostCents = 85000;

	/** Base labor hours required when fully destroyed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Damage")
	float FullLaborHours = 3.0f;
};

/** Per-zone repair line item in integer cents. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehRealismRepairLineItem
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Repair")
	ECountyVehRealismDamageZone Zone = ECountyVehRealismDamageZone::FrontBumper;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Repair")
	FString Label;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Repair")
	float DamagePercent = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Repair")
	int64 PartsCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Repair")
	int64 LaborCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Repair")
	int64 PaintCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Repair")
	float EstimatedHours = 0.0f;
};

/** Complete itemized dealership repair estimate in integer cents. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehRealismRepairQuote
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Repair")
	TArray<FCountyVehRealismRepairLineItem> LineItems;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Repair")
	int64 PartsTotalCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Repair")
	int64 LaborTotalCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Repair")
	int64 PaintTotalCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Repair")
	int64 MechanicalFluidServiceCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Repair")
	int64 TireAndBrakeCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Repair")
	int64 SubtotalCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Repair")
	int64 TaxCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Repair")
	int64 TotalCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Repair")
	float TotalLaborHours = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Repair")
	bool bVehicleIsTotaled = false;
};

/** Lights, safety switches, and driver convenience state. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehRealismControlsState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Controls")
	ECountyVehRealismHeadlightMode HeadlightMode = ECountyVehRealismHeadlightMode::Auto;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Controls")
	bool bParkingLightsOn = false;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Controls")
	bool bLowBeamOn = false;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Controls")
	bool bHighBeamOn = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Controls")
	ECountyVehRealismTurnSignal TurnSignal = ECountyVehRealismTurnSignal::Off;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Controls")
	bool bHazardsOn = false;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Controls")
	float SignalBlinkPhase = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Controls")
	bool bSignalLampLit = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Controls")
	ECountyVehRealismWiperMode WiperMode = ECountyVehRealismWiperMode::Auto;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Controls")
	float WiperSweepPhase = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Controls")
	int32 WiperEffectiveSpeed = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Controls")
	bool bHornActive = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Controls")
	bool bAcEnabled = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Controls")
	bool bCabinHeatEnabled = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Controls")
	ECountyVehRealismCruiseState CruiseState = ECountyVehRealismCruiseState::Off;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Controls")
	float CruiseTargetSpeedKmh = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Controls")
	bool bParkingBrakeEngaged = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Controls")
	bool bSeatbeltFastened = true;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Controls")
	bool bSeatbeltChimeActive = false;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Controls")
	float SeatbeltChimeTimer = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Controls")
	bool bAnyDoorAjar = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Controls")
	bool bAbsIntervening = false;
};

/** Headless deterministic simulation input fed to TickSimulation. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehicleSimInput
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Sim")
	float SpeedKmh = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Sim")
	float EngineRpm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Sim")
	float ThrottleInput = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Sim")
	float BrakeInput = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Sim")
	float SteeringNormalized = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Sim")
	int32 CurrentGear = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Sim")
	float RoadGradePercent = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Sim")
	float AdditionalLoadMassKg = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Sim")
	float AmbientTempC = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Sim")
	float RainIntensity = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Sim")
	float AmbientLightNormalized = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Sim")
	ECountyVehRealismSurfaceType RoadSurface = ECountyVehRealismSurfaceType::Dry;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Sim")
	float RoadRoughness = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Sim")
	bool bIgnitionOn = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Sim")
	bool bStarterPressed = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Sim")
	bool bIsCoastingRegen = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Sim")
	float TireCompoundGripBonus = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Sim")
	float TireWearRateMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Sim")
	float BrakeFadeThresholdBonusC = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Sim")
	float FuelConsumptionMultiplier = 1.0f;
};

/** Snapshot of dashboard and runtime mechanical telemetry updated each tick. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehRealismState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Powertrain")
	ECountyVehRealismEngineState EngineState = ECountyVehRealismEngineState::Stopped;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Powertrain")
	float FuelLiters = 58.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Powertrain")
	ECountyVehRealismFuelGrade LoadedFuelGrade = ECountyVehRealismFuelGrade::Octane87;

	/** Contamination fraction (0..1) from diesel-in-gas or gas-in-diesel misfuel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Powertrain")
	float FuelContamination = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Powertrain")
	float InstantConsumptionLPer100Km = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Powertrain")
	float AverageConsumptionLPer100Km = 8.4f;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Powertrain")
	float CurrentTorqueEfficiency = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Powertrain")
	float ThrottleCapMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Fluids")
	float OilLevelLiters = 4.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Fluids")
	float OilViscosityScore = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Fluids")
	float OilTempC = 22.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Fluids")
	float OilPressurePsi = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Fluids")
	float OilLeakLitersPerMin = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Fluids")
	float CoolantLevelLiters = 7.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Fluids")
	float RadiatorLeakLitersPerMin = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Cooling")
	float EngineTempC = 22.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Cooling")
	float ThermostatOpenFraction = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Cooling")
	bool bRadiatorFanActive = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Cooling")
	float EngineHealthPercent = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Electrical")
	float BatteryChargeFraction = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Electrical")
	float BatteryVoltage = 12.65f;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Electrical")
	float AlternatorOutputAmps = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Electrical")
	float AlternatorHealth = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Electrical")
	float StarterCrankTimer = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Electrical")
	float StarterAttemptSuccessChance = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Meters")
	double OdometerKm = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Meters")
	double TripAKm = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Meters")
	double TripBKm = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Meters")
	double LastOilChangeOdometerKm = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Meters")
	double TotalFuelUsedLiters = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Meters")
	double TotalDistanceForAvgKm = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Wheels")
	TArray<FCountyVehRealismWheelState> Wheels;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Damage")
	TArray<FCountyVehRealismZoneState> DamageZones;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Realism|Controls")
	FCountyVehRealismControlsState Controls;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Warnings")
	TArray<ECountyVehRealismWarning> ActiveWarnings;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Telemetry")
	float AlignmentSteeringPull = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Telemetry")
	float AverageGripMultiplier = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Telemetry")
	float EffectiveBrakeMultiplier = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Telemetry")
	bool bEngineOverheating = false;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Telemetry")
	bool bCoolantBoiling = false;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Telemetry")
	float LastSimulatedDeltaSeconds = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Realism|Telemetry")
	bool bSignalPrevSteerTurned = false;
};

/**
 * Actor component modeling realistic powertrain fluids, thermal thermostat/radiator behavior,
 * electrical charging and starter cranking, per-wheel tire/brake wear and grip, multi-zone body
 * damage with integer-cents repair quotes, odometer/trips, dashboard warnings, and vehicle controls.
 *
 * Simulation math is factored into pure deterministic TickSimulation() so headless automation tests
 * can run thousands of ticks without requiring a live UWorld or Chaos vehicle instance.
 */
UCLASS(ClassGroup = (CountyVehicle), meta = (BlueprintSpawnableComponent))
class TP_VEHICLEADV_API UCountyVehicleRealismComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCountyVehicleRealismComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Initializes all wheels, body zones, and fluid levels from Config. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism")
	void InitializeDefaults();

	/** Headless deterministic simulation step updating fluids, thermals, electricals, wear, controls, and warnings. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism")
	void TickSimulation(float DeltaSeconds, const FCountyVehicleSimInput& Input);

	/** Static pure version of TickSimulation suitable for unit tests without a UActorComponent instance. */
	static void SimulateStep(
		const FCountyVehRealismConfig& InConfig,
		FCountyVehRealismState& InOutState,
		float DeltaSeconds,
		const FCountyVehicleSimInput& Input);

	/** Applies a physical collision impulse in Newton-seconds at a local-space impact direction. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism|Damage")
	ECountyVehRealismDamageZone ApplyCollisionImpulse(float ImpulseNs, const FVector& LocalImpactDir, float VehicleSpeedKmh);

	/** Static pure collision impulse intake helper. */
	static ECountyVehRealismDamageZone ApplyCollisionImpulseToState(
		const FCountyVehRealismConfig& InConfig,
		FCountyVehRealismState& InOutState,
		float ImpulseNs,
		const FVector& LocalImpactDir,
		float VehicleSpeedKmh);

	/** Builds an itemized integer-cents dealership repair quote covering body, fluids, tires, and brakes. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|Realism|Damage")
	FCountyVehRealismRepairQuote CalculateRepairQuote() const;

	/** Static pure repair quote calculation. */
	static FCountyVehRealismRepairQuote ComputeRepairQuote(
		const FCountyVehRealismConfig& InConfig,
		const FCountyVehRealismState& InState);

	/** Refuels tank (or charges EV battery) up to capacity; returns actual liters/kWh added and cost in cents. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism|Service")
	float Refuel(float RequestedLiters, ECountyVehRealismFuelGrade Grade, int64 PriceCentsPerLiter, int64& OutCostCents);

	/** Static pure fuel compatibility/knock factor (1.0 optimal, lower for octane mismatch, <0.4 for misfuel). */
	static float ComputeFuelGradeCompatibility(
		ECountyVehRealismFuelGrade Required,
		ECountyVehRealismFuelGrade Loaded,
		float& OutKnockPenalty);

	/** Computes single-wheel surface grip multiplier accounting for tread depth, pressure, temp, and road surface. */
	static float ComputeTireGripMultiplier(
		const FCountyVehRealismConfig& InConfig,
		const FCountyVehRealismWheelState& Wheel,
		ECountyVehRealismSurfaceType Surface,
		float CompoundBonus);

	/** Triggers a slow leak, puncture, or blowout on a specific wheel corner. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism|Wheels")
	void DamageTire(ECountyVehRealismWheelIndex Corner, ECountyVehRealismTireCondition NewCondition, float LeakPsiPerMin);

	/** Replaces one tire to full tread depth and nominal pressure. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism|Service")
	void ReplaceTire(ECountyVehRealismWheelIndex Corner);

	/** Inflates a tire to target pressure (or specified PSI). */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism|Service")
	void InflateTire(ECountyVehRealismWheelIndex Corner, float TargetPsi);

	/** Repairs brake pads on one wheel corner to full thickness. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism|Service")
	void ReplaceBrakePads(ECountyVehRealismWheelIndex Corner);

	/** Performs a full 4-wheel alignment resetting drift to 0. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism|Service")
	void PerformWheelAlignment();

	/** Tops up engine oil to sump capacity. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism|Service")
	void TopUpOil();

	/** Performs a full oil & filter change restoring viscosity and resetting oil interval. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism|Service")
	void ChangeOil();

	/** Tops up engine coolant and optionally patches radiator leaks. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism|Service")
	void ServiceCoolant(bool bPatchRadiatorLeak);

	/** Jump-starts or trickle-charges the 12V battery to the specified charge fraction (0..1). */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism|Service")
	void ChargeBattery(float TargetChargeFraction);

	/** Repairs a specific damage zone back to 100% integrity. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism|Service")
	void RepairZone(ECountyVehRealismDamageZone Zone);

	/** Restores all body zones, engine health, leaks, fluids, and worn brakes/tires. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism|Service")
	void RepairAll();

	/** Resets Trip A or Trip B meter. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism|Meters")
	void ResetTripMeter(bool bTripA);

	/** Controls: headlights selector. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism|Controls")
	void SetHeadlightMode(ECountyVehRealismHeadlightMode NewMode);

	/** Controls: turn signal stalk. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism|Controls")
	void SetTurnSignal(ECountyVehRealismTurnSignal NewSignal);

	/** Controls: toggle hazard flashers. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism|Controls")
	void SetHazardsEnabled(bool bEnabled);

	/** Controls: wiper selector. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism|Controls")
	void SetWiperMode(ECountyVehRealismWiperMode NewMode);

	/** Controls: horn pressed state. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism|Controls")
	void SetHornActive(bool bActive);

	/** Controls: engage cruise control at current speed. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism|Controls")
	bool SetCruiseControl(float CurrentSpeedKmh, float MinCruiseSpeedKmh = 35.0f);

	/** Controls: resume previously stored cruise target speed. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism|Controls")
	bool ResumeCruiseControl(float CurrentSpeedKmh);

	/** Controls: cancel cruise control to standby. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism|Controls")
	void CancelCruiseControl();

	/** Controls: enter coast mode on cruise control (decreases target speed). */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism|Controls")
	void CoastCruiseControl(float SpeedDeltaKmh);

	/** Controls: turn cruise control completely off. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism|Controls")
	void DisableCruiseControl();

	/** Returns true if the specified dashboard warning lamp is currently active. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|Realism|Warnings")
	bool HasWarning(ECountyVehRealismWarning Warning) const;

	/** Returns estimated remaining driving range in kilometers using recent fuel economy. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|Realism|Telemetry")
	float GetEstimatedRangeKm() const;

	/** Returns overall vehicle health percentage averaged across body zones and engine health. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|Realism|Telemetry")
	float GetOverallConditionPercent() const;

	/** Returns live read-only copy of config. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|Realism")
	const FCountyVehRealismConfig& GetConfig() const { return Config; }

	/** Replaces component config. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism")
	void SetConfig(const FCountyVehRealismConfig& InConfig) { Config = InConfig; }

	/** Returns live read-only state reference. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|Realism")
	const FCountyVehRealismState& GetState() const { return State; }

	/** Mutable C++ access for subsystems and tests. */
	FCountyVehRealismState& GetMutableState() { return State; }

	/** Replaces live state (e.g., after loading persistence snapshot). */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Realism")
	void SetState(const FCountyVehRealismState& InState) { State = InState; }

	/** Latest simulation input pushed by Chaos vehicle owner each frame. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Realism")
	FCountyVehicleSimInput PendingSimInput;

	/** If true, TickComponent advances TickSimulation using PendingSimInput. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Realism")
	bool bAutoTickSimulation = true;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Realism")
	FCountyVehRealismConfig Config;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Vehicle|Realism")
	FCountyVehRealismState State;
};
