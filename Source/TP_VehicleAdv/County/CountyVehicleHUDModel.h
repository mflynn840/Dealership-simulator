// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "County/CountyVehicleRealismComponent.h"
#include "County/CountyCargoAndTowingComponent.h"
#include "CountyVehicleHUDModel.generated.h"

/** Preferred distance/speed display unit system. */
UENUM(BlueprintType)
enum class ECountyVehHUDUnitSystem : uint8
{
	ImperialMPH UMETA(DisplayName = "Imperial (MPH / mi / F)"),
	MetricKPH UMETA(DisplayName = "Metric (KPH / km / C)")
};

/** Warning severity level for dashboard ordering and color coding. */
UENUM(BlueprintType)
enum class ECountyVehHUDSeverity : uint8
{
	Info UMETA(DisplayName = "Info"),
	Caution UMETA(DisplayName = "Caution"),
	Critical UMETA(DisplayName = "Critical")
};

/** Tachometer shift-light visual cue. */
UENUM(BlueprintType)
enum class ECountyVehHUDShiftLight : uint8
{
	Off UMETA(DisplayName = "Off"),
	Optimal UMETA(DisplayName = "Optimal Shift"),
	NearRedline UMETA(DisplayName = "Near Redline"),
	OverRev UMETA(DisplayName = "Over-Rev Flash")
};

/** Status color tier for tire pressure/tread overlay and damage silhouette. */
UENUM(BlueprintType)
enum class ECountyVehHUDZoneStatus : uint8
{
	Pristine UMETA(DisplayName = "Pristine / Nominal"),
	Minor UMETA(DisplayName = "Minor Wear / Scratched"),
	Moderate UMETA(DisplayName = "Moderate / Dented"),
	Severe UMETA(DisplayName = "Severe / Damaged"),
	Critical UMETA(DisplayName = "Critical / Blown")
};

/** Single active warning badge formatted for UI display. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehHUDWarningEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Warning")
	ECountyVehRealismWarning Warning = ECountyVehRealismWarning::CheckEngine;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Warning")
	FString ShortCode;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Warning")
	FString Label;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Warning")
	ECountyVehHUDSeverity Severity = ECountyVehHUDSeverity::Caution;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Warning")
	bool bShouldBlink = false;
};

/** Per-wheel tire overlay entry for HUD graphic display. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehHUDTireEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Tires")
	ECountyVehRealismWheelIndex Corner = ECountyVehRealismWheelIndex::FrontLeft;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Tires")
	FString CornerCode;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Tires")
	FString PressureText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Tires")
	FString TempText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Tires")
	float TreadPercent = 100.0f;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Tires")
	float BrakePadPercent = 100.0f;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Tires")
	ECountyVehHUDZoneStatus Status = ECountyVehHUDZoneStatus::Pristine;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Tires")
	bool bLeakWarning = false;
};

/** Per-zone damage silhouette entry for top-down vehicle wireframe UI. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehHUDDamageZoneEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Damage")
	ECountyVehRealismDamageZone Zone = ECountyVehRealismDamageZone::FrontBumper;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Damage")
	FString Label;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Damage")
	float IntegrityPercent = 100.0f;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Damage")
	ECountyVehHUDZoneStatus Status = ECountyVehHUDZoneStatus::Pristine;
};

/** Audio synthesis control parameters derived alongside the HUD snapshot. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehHUDAudioParams
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Audio")
	float EnginePitchMultiplier = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Audio")
	float EngineLoadFactor = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Audio")
	float ExhaustGainMultiplier = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Audio")
	float TurboWhineGain = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Audio")
	bool bWastegateBlowoffTrigger = false;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Audio")
	bool bShiftPopTrigger = false;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Audio")
	float ShiftPopIntensity = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Audio")
	float TireScreechGain = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Audio")
	float BrakeSquealGain = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Audio")
	float RadiatorFanGain = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Audio")
	bool bTurnSignalRelayClick = false;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Audio")
	bool bSeatbeltChimeActive = false;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Audio")
	float WiperSwooshGain = 0.0f;
};

/** Dynamic inputs passed into BuildHUDSnapshot from the Chaos vehicle and environment. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehHUDBuildInput
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Input")
	ECountyVehHUDUnitSystem UnitSystem = ECountyVehHUDUnitSystem::ImperialMPH;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Input")
	float SpeedKmh = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Input")
	float EngineRpm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Input")
	float ThrottleInput = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Input")
	float BrakeInput = 0.0f;

	/** Signed gear: -1 = Reverse, 0 = Neutral, 1..10 = Forward gears. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Input")
	int32 CurrentGear = 0;

	/** True if shifter is in Park (overrides Neutral display with "P"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Input")
	bool bIsInPark = false;

	/** Previous frame gear used to detect upshift/downshift pop triggers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Input")
	int32 PreviousGear = 0;

	/** Previous frame throttle used to detect liftoff wastegate blowoff. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Input")
	float PreviousThrottle = 0.0f;

	/** Peak boost configured by engine tune (0 for naturally aspirated / EV). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Input")
	float MaxBoostPsi = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Input")
	float ExhaustGainDbOffset = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Input")
	float ExhaustPitchOffset = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Input")
	float MaxWheelSlip = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Input")
	ECountyVehRealismSurfaceType RoadSurface = ECountyVehRealismSurfaceType::Dry;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Input")
	bool bIncludeCargoAndTow = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Input")
	FCountyCargoTelemetry CargoTelemetry;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Input")
	FCountyTrailerState TrailerState;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Input")
	FCountyTrailerHookupStatus HookupStatus;
};

/** Complete formatted telemetry snapshot consumable by UMG widgets and diagnostics. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehHUDSnapshot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Speed")
	int32 DisplayedSpeedInt = 0;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Speed")
	FString SpeedText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Speed")
	FString SpeedUnitLabel;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Speed")
	float SpeedMph = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Speed")
	float SpeedKph = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Tach")
	int32 RpmInt = 0;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Tach")
	int32 RedlineRpmInt = 6500;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Tach")
	float RpmNormalized = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Tach")
	FString RpmText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Tach")
	ECountyVehHUDShiftLight ShiftLight = ECountyVehHUDShiftLight::Off;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Tach")
	FString GearText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Fuel")
	bool bIsElectric = false;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Fuel")
	float FuelNormalized = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Fuel")
	FString FuelQuantityText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Fuel")
	FString RangeText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Fuel")
	FString EconomyText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Engine")
	float TempNormalized = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Engine")
	FString EngineTempText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Engine")
	bool bOverheatFlash = false;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Engine")
	FString OilPressureText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Engine")
	FString VoltageText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Boost")
	bool bShowBoostGauge = false;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Boost")
	float BoostPsi = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Boost")
	float BoostNormalized = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Boost")
	FString BoostText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Indicators")
	bool bLeftTurnLit = false;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Indicators")
	bool bRightTurnLit = false;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Indicators")
	bool bHazardActive = false;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Indicators")
	FString HeadlightBadge;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Indicators")
	FString WiperBadge;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Indicators")
	bool bParkingBrakeLit = false;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Indicators")
	bool bAbsLit = false;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Meters")
	FString OdometerText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Meters")
	FString TripAText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Meters")
	FString TripBText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Cruise")
	bool bCruiseVisible = false;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Cruise")
	bool bCruiseActive = false;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Cruise")
	FString CruiseBadgeText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Warnings")
	TArray<FCountyVehHUDWarningEntry> Warnings;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Tires")
	TArray<FCountyVehHUDTireEntry> TireOverlay;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Damage")
	TArray<FCountyVehHUDDamageZoneEntry> DamageSilhouette;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Damage")
	float OverallConditionPercent = 100.0f;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|CargoTow")
	bool bShowCargoStrip = false;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|CargoTow")
	FString CargoPayloadText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|CargoTow")
	bool bCargoAlertActive = false;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|CargoTow")
	bool bShowTrailerStrip = false;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|CargoTow")
	FString TrailerStatusText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|CargoTow")
	float TrailerSwayNormalized = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|CargoTow")
	bool bTrailerWarningActive = false;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|CargoTow")
	FString TowHookupLabel;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|Audio")
	FCountyVehHUDAudioParams AudioParams;
};

/**
 * Pure telemetry snapshot builder formatting realism, customization, cargo/towing, and motion
 * data into display-ready strings, gauge fills, warnings, tire/damage overlays, and audio params.
 */
UCLASS()
class TP_VEHICLEADV_API UCountyVehicleHUDLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Builds a complete formatted HUD & audio snapshot from live vehicle simulation state. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|HUD")
	static FCountyVehHUDSnapshot BuildHUDSnapshot(
		const FCountyVehRealismConfig& Config,
		const FCountyVehRealismState& State,
		const FCountyVehHUDBuildInput& Input);

	/** Convenience builder pulling config/state straight from runtime components. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|HUD")
	static FCountyVehHUDSnapshot BuildHUDSnapshotFromComponents(
		const UCountyVehicleRealismComponent* RealismComponent,
		const UCountyCargoAndTowingComponent* CargoComponent,
		const FCountyVehHUDBuildInput& BaseInput);

	/** Formats gear integer (-1/0/1..10) with optional Park and EV overrides. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|HUD")
	static FString FormatGearText(int32 CurrentGear, bool bIsInPark, bool bIsElectric);

	/** Formats odometer/trip distance in miles or kilometers with thousands separators. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|HUD")
	static FString FormatDistanceText(double DistanceKm, ECountyVehHUDUnitSystem UnitSystem, int32 DecimalPlaces = 1);

	/** Maps body integrity percentage (0..100) to visual silhouette status color tier. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|HUD")
	static ECountyVehHUDZoneStatus ClassifyDamageStatus(float IntegrityPercent);

	/** Builds audio synthesis parameters directly from motion and realism state. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|HUD")
	static FCountyVehHUDAudioParams ComputeAudioParams(
		const FCountyVehRealismConfig& Config,
		const FCountyVehRealismState& State,
		const FCountyVehHUDBuildInput& Input);
};
