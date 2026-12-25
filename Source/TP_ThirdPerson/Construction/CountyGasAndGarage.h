// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Combat/CountyInteractable.h"
#include "GameFramework/Actor.h"
#include "CountyGasAndGarage.generated.h"

class UBoxComponent;
class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

// ============================================================================
// Gas Station & Fuel Domain Enums
// ============================================================================

UENUM(BlueprintType)
enum class ECountyFuelGrade : uint8
{
	Regular87,
	Mid89,
	Premium93,
	Diesel
};

UENUM(BlueprintType)
enum class ECountyGasStaffRole : uint8
{
	Owner,
	Manager,
	Attendant,
	Cashier,
	CarWashTech
};

UENUM(BlueprintType)
enum class ECountyFuelDeliveryType : uint8
{
	Scheduled,
	Rush,
	SplitLoad
};

UENUM(BlueprintType)
enum class ECountyFuelDeliveryStatus : uint8
{
	Pending,
	EnRoute,
	VaporCheck,
	Unloading,
	Completed,
	SpillHalted,
	Cancelled
};

UENUM(BlueprintType)
enum class ECountyGasPumpState : uint8
{
	Idle,
	Preauthorized,
	Dispensing,
	Settling,
	DriveOffAlert,
	Maintenance,
	OutOfService
};

UENUM(BlueprintType)
enum class ECountyEVChargerState : uint8
{
	Idle,
	Handshake,
	Charging,
	Complete,
	Faulted,
	Offline
};

UENUM(BlueprintType)
enum class ECountyConvenienceItem : uint8
{
	Snacks,
	ColdDrinks,
	Coffee,
	IceBag,
	PropaneTank,
	WasherFluid,
	MotorOilBottle,
	AirVacToken
};

UENUM(BlueprintType)
enum class ECountyCarWashTier : uint8
{
	Basic,
	Deluxe,
	Ceramic
};

UENUM(BlueprintType)
enum class ECountyCarWashState : uint8
{
	Idle,
	PreSoak,
	Soap,
	Scrub,
	Rinse,
	CeramicCoat,
	Dry,
	OutOfWater,
	OutOfChemicals,
	Maintenance
};

UENUM(BlueprintType)
enum class ECountyGasCustomerNeed : uint8
{
	Fuel,
	EVCharge,
	ConvenienceStore,
	CarWash,
	AirVac,
	PropaneExchange
};

UENUM(BlueprintType)
enum class ECountyGasSafetyIncidentType : uint8
{
	FuelSpill,
	OverfillWarning,
	VaporRecoveryFault,
	FireExtinguisherDue,
	ForecourtSlipHazard,
	ElectricalLoadTrip,
	DriveOffTheft,
	TankWaterAlert,
	TankLeakDetected
};

// ============================================================================
// Auto Service Garage Domain Enums
// ============================================================================

UENUM(BlueprintType)
enum class ECountyGarageRole : uint8
{
	Owner,
	ServiceAdvisor,
	Mechanic,
	MasterTech,
	Painter,
	Detailer
};

UENUM(BlueprintType)
enum class ECountyGarageBayType : uint8
{
	StandardLift,
	HeavyDutyLift,
	DiagnosticBay,
	PaintBooth,
	AlignmentRack,
	TireBalancer,
	DetailingBay
};

UENUM(BlueprintType)
enum class ECountyGarageBayStatus : uint8
{
	Empty,
	Occupied,
	RepairInProgress,
	WaitingParts,
	QualityCheck,
	Maintenance,
	OutOfService
};

UENUM(BlueprintType)
enum class ECountyRepairJobType : uint8
{
	OilChange,
	AirFilter,
	BrakePads,
	Rotors,
	TireSet,
	Alignment,
	Battery,
	Alternator,
	Radiator,
	CoolantFlush,
	SparkPlugs,
	TimingBelt,
	TransmissionService,
	SuspensionStruts,
	Exhaust,
	Windshield,
	BodyPanel,
	PaintRespray,
	EngineRebuild,
	Detailing
};

UENUM(BlueprintType)
enum class ECountyRepairOrderStage : uint8
{
	CheckedIn,
	DiagnosticScan,
	EstimateReady,
	CustomerApproved,
	WaitingParts,
	Wrenching,
	QualityRoadTest,
	WarrantyFiling,
	Invoiced,
	PickedUp,
	Declined,
	Cancelled
};

UENUM(BlueprintType)
enum class ECountyRepairPartStatus : uint8
{
	InStock,
	Reserved,
	Ordered,
	Backordered,
	Delivered,
	Installed,
	Cancelled
};

UENUM(BlueprintType)
enum class ECountyWarrantyStatus : uint8
{
	None,
	Eligible,
	Submitted,
	Approved,
	PartialApproval,
	Denied,
	Paid
};

UENUM(BlueprintType)
enum class ECountyTowPriority : uint8
{
	Standard,
	Urgent,
	FleetContract,
	RoadsideStranded
};

// ============================================================================
// Gas Station Persistent & Telemetry Structs
// ============================================================================

/** Underground fuel storage tank state with leak-detection and dipstick telemetry. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyFuelTankRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Tank")
	ECountyFuelGrade Grade = ECountyFuelGrade::Regular87;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Tank")
	float CapacityLiters = 20000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Tank")
	float CurrentLiters = 10000.0f;

	/** Bounded reserve held strictly for essential county/emergency routes (never mints fuel). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Tank")
	float EssentialReserveLiters = 600.0f;

	/** Unaccounted physical loss from leak/evaporation used to distinguish book vs. stick. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Tank")
	float PhysicalVarianceLiters = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Tank")
	float WaterContaminationPpm = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Tank")
	float LeakSensorHealth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Tank")
	bool bLeakAlarmActive = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Tank")
	bool bVaporRecoveryHealthy = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Tank")
	float LastDipstickLiters = 10000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Tank")
	float LastDipstickVarianceLiters = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Tank")
	int32 LastDipstickDay = 1;

	/** Dynamic wholesale rack price in integer cents per liter. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Tank")
	int32 WholesaleRackCentsPerLiter = 78;

	/** Posted retail price at the canopy sign in integer cents per liter. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Tank")
	int32 RetailPriceCentsPerLiter = 108;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Tank")
	float LifetimeDispensedLiters = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Tank")
	float LifetimeDeliveredLiters = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Tank")
	float LifetimeSpilledLiters = 0.0f;

	float GetAvailablePublicLiters(const bool bReservePolicyEnabled) const
	{
		const float Floor = bReservePolicyEnabled ? EssentialReserveLiters : 0.0f;
		return FMath::Max(0.0f, CurrentLiters - Floor);
	}

	float GetFillRatio() const
	{
		return CapacityLiters > KINDA_SMALL_NUMBER ? FMath::Clamp(CurrentLiters / CapacityLiters, 0.0f, 1.0f) : 0.0f;
	}
};

/** Wholesale tanker delivery order supporting Scheduled, Rush, and SplitLoad manifests. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyFuelDeliveryOrder
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	FString OrderId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	ECountyFuelGrade PrimaryGrade = ECountyFuelGrade::Regular87;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	float PrimaryRequestedLiters = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	float PrimaryDeliveredLiters = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	bool bHasSplitSecondary = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	ECountyFuelGrade SecondaryGrade = ECountyFuelGrade::Diesel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	float SecondaryRequestedLiters = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	float SecondaryDeliveredLiters = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	ECountyFuelDeliveryType DeliveryType = ECountyFuelDeliveryType::Scheduled;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	ECountyFuelDeliveryStatus Status = ECountyFuelDeliveryStatus::Pending;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	int32 PrimaryUnitWholesaleCents = 78;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	int32 SecondaryUnitWholesaleCents = 88;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	int64 FreightFeeCents = 18000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	int64 RushSurchargeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	int64 TotalPaidCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	int64 RefundedCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	float EtaMinutes = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	float RemainingMinutes = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	FString DriverName = TEXT("Sal Morales");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	bool bVaporRecoveryPassed = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	bool bManifestSealVerified = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	bool bSpillOccurred = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	float SpillLiters = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	int64 SpillCleanupCostCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	int32 CreatedDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Delivery")
	FString Notes;
};

/** Individual modular fuel pump with preauthorization escrow, wear, and drive-off safety state. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyFuelPumpRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	int32 PumpIndex = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	int32 IslandNumber = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	FString Label = TEXT("Pump 1");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	ECountyGasPumpState State = ECountyGasPumpState::Idle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	ECountyFuelGrade ActiveGrade = ECountyFuelGrade::Regular87;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	FString ConnectedVehicleId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	bool bVehicleStationary = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	bool bVehicleAccessible = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	bool bIsEssentialRoute = false;

	/** Escrow reserved from customer funds prior to dispensing (integer cents). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	int64 PreauthEscrowCents = 0;

	/** Locked retail unit price captured when preauth began. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	int32 LockedPriceCentsPerLiter = 108;

	/** Finite fuel volume reserved from the underground tank for this session. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	float ReservedLiters = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	float RequestedLiters = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	float DispensedLiters = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	int64 SettledAmountCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	int64 RefundedEscrowCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	float FlowRateLitersPerSec = 0.75f;

	/** Cumulative nozzle mechanical wear 0..100 (100 requires servicing). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	float NozzleWear = 0.0f;

	/** Calibration meter drift percentage (-2.5% .. +2.5%). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	float CalibrationDriftPercent = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	int32 LastCalibrationDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	bool bDriveOffAlert = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	int64 DriveOffUnpaidCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	FString PoliceReportId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	int32 LifetimeTransactions = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pump")
	float LifetimeLiters = 0.0f;
};

/** DC Fast-Charge EV stall tracking grid kW allocation, escrow settlement, and thermal load. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyEVChargerRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|EV")
	int32 StallIndex = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|EV")
	FString Label = TEXT("EV Stall 1");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|EV")
	ECountyEVChargerState State = ECountyEVChargerState::Idle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|EV")
	float MaxPowerKW = 150.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|EV")
	float ActivePowerKW = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|EV")
	float TargetKWh = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|EV")
	float DeliveredKWh = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|EV")
	int32 PriceCentsPerKWh = 42;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|EV")
	int32 WholesaleUtilityCentsPerKWh = 19;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|EV")
	int64 PreauthEscrowCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|EV")
	int64 SettledAmountCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|EV")
	int64 RefundedEscrowCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|EV")
	FString ConnectedVehicleId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|EV")
	float CableTempCelsius = 24.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|EV")
	float ConnectorWear = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|EV")
	float LifetimeKWh = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|EV")
	int32 LifetimeSessions = 0;
};

/** Convenience store retail/impulse item inventory record. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyConvenienceStockRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Store")
	ECountyConvenienceItem ItemType = ECountyConvenienceItem::Snacks;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Store")
	FString DisplayName = TEXT("Snacks");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Store")
	int32 StockCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Store")
	int32 MaxCapacity = 60;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Store")
	int32 WholesaleCostCents = 140;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Store")
	int32 RetailPriceCents = 349;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Store")
	int32 UnitsSoldLifetime = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Store")
	float ShrinkRiskPercent = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Store")
	bool bRequiresPower = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Store")
	bool bIsSafetyRestricted = false;
};

/** Automated car wash tunnel state with water recycling loop and chemical reservoirs. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyCarWashBayRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|CarWash")
	bool bInstalled = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|CarWash")
	ECountyCarWashState State = ECountyCarWashState::Idle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|CarWash")
	ECountyCarWashTier ActiveTier = ECountyCarWashTier::Basic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|CarWash")
	ECountyCarWashTier MaxUnlockedTier = ECountyCarWashTier::Basic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|CarWash")
	FString ActiveVehicleId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|CarWash")
	float CycleProgress = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|CarWash")
	float CycleDurationSeconds = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|CarWash")
	float ElapsedSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|CarWash")
	int64 ActivePriceCents = 1200;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|CarWash")
	float WaterTankLiters = 2000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|CarWash")
	float MaxWaterTankLiters = 2500.0f;

	/** Fraction of wash water recovered and filtered back into the holding tank (0.0..0.85). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|CarWash")
	float WaterRecyclingRate = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|CarWash")
	float SoapLiters = 80.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|CarWash")
	float MaxSoapLiters = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|CarWash")
	float WaxLiters = 40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|CarWash")
	float MaxWaxLiters = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|CarWash")
	float CeramicSealantLiters = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|CarWash")
	float MaxCeramicLiters = 40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|CarWash")
	float BrushWear = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|CarWash")
	int32 LifetimeWashes = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|CarWash")
	int64 LifetimeRevenueCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|CarWash")
	float LifetimeWaterRecycledLiters = 0.0f;
};

/** Gas station employee record with shift assignment, wage ledger, and hazmat cert. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyGasStaffMember
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Staff")
	FString StaffId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Staff")
	FString Name;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Staff")
	ECountyGasStaffRole Role = ECountyGasStaffRole::Attendant;

	/** 0 = Morning (06-14), 1 = Swing (14-22), 2 = Night (22-06). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Staff")
	int32 ShiftIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Staff")
	int64 HourlyWageCents = 1750;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Staff")
	int32 ShiftsWorked = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Staff")
	float HoursLogged = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Staff")
	int64 UnpaidWageCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Staff")
	int64 LifetimePaidWageCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Staff")
	float Morale = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Staff")
	float Skill = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Staff")
	bool bOnDuty = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Staff")
	bool bCertifiedHazmat = false;
};

/** Customer waiting in forecourt, store, EV, or car wash queue. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyGasCustomerQueueEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Queue")
	FString CustomerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Queue")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Queue")
	ECountyGasCustomerNeed Need = ECountyGasCustomerNeed::Fuel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Queue")
	ECountyFuelGrade DesiredGrade = ECountyFuelGrade::Regular87;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Queue")
	float RequestedLiters = 40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Queue")
	float RequestedKWh = 35.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Queue")
	ECountyConvenienceItem DesiredStoreItem = ECountyConvenienceItem::Snacks;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Queue")
	ECountyCarWashTier DesiredWashTier = ECountyCarWashTier::Basic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Queue")
	float Patience = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Queue")
	float MaxPatienceSeconds = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Queue")
	float WaitedSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Queue")
	float Satisfaction = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Queue")
	int64 BudgetCents = 12000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Queue")
	bool bEssentialRoute = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Queue")
	bool bPotentialDriveOff = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Queue")
	bool bWalkedOut = false;
};

/** Safety, environmental, or theft incident logged on the station ledger. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyGasSafetyIncident
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Safety")
	FString IncidentId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Safety")
	ECountyGasSafetyIncidentType Type = ECountyGasSafetyIncidentType::FuelSpill;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Safety")
	int32 Severity = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Safety")
	FString Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Safety")
	int64 CleanupCostCents = 15000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Safety")
	int64 ComplianceFineCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Safety")
	bool bResolved = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Safety")
	int32 ReportedDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Safety")
	int32 ResolvedDay = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Safety")
	FString ResponderName;
};

/** Full pricing/margin preview struct for gas station wholesale & retail checks. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyGasStationPriceQuote
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pricing")
	ECountyFuelGrade Grade = ECountyFuelGrade::Regular87;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pricing")
	float Liters = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pricing")
	int32 UnitPriceCentsPerLiter = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pricing")
	int64 FuelSubtotalCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pricing")
	int64 FreightFeeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pricing")
	int64 RushSurchargeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pricing")
	int64 TotalCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Pricing")
	int32 MarginCentsPerLiter = 0;
};

/** Persistent snapshot of the entire gas station (decoupled from CountyDurableStore). */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyGasStationSnapshot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	int32 SchemaVersion = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	FString StationId = TEXT("STATION-01");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	FString StationName = TEXT("Mile Marker Fuel & Wash");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	int32 CurrentDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	int32 ActiveShiftIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	ECountyGasStaffRole ActiveRole = ECountyGasStaffRole::Owner;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	bool bEssentialReservePolicyEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	bool bFuelPermitActive = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	float MaxSiteGridLoadKW = 450.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	float BaseSiteLoadKW = 42.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	int32 LastFireExtinguisherCheckDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	bool bFireExtinguisherCompliant = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	float StationRating = 0.86f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	float AverageCustomerSatisfaction = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	int32 TotalCustomersServed = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	int32 TotalWalkOuts = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	int32 NextSequenceNumber = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	int64 TotalFuelRevenueCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	int64 TotalEVRevenueCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	int64 TotalStoreRevenueCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	int64 TotalCarWashRevenueCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	int64 TotalWholesaleCostCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	int64 TotalUtilityCostCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	int64 TotalWageExpenseCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	int64 TotalMaintenanceExpenseCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	int64 TotalSpillAndFineCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	TArray<FCountyFuelTankRecord> Tanks;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	TArray<FCountyFuelDeliveryOrder> Deliveries;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	TArray<FCountyFuelPumpRecord> Pumps;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	TArray<FCountyEVChargerRecord> EVChargers;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	TArray<FCountyConvenienceStockRecord> StoreInventory;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	FCountyCarWashBayRecord CarWash;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	TArray<FCountyGasStaffMember> Staff;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	TArray<FCountyGasCustomerQueueEntry> CustomerQueue;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gas|Snapshot")
	TArray<FCountyGasSafetyIncident> SafetyIncidents;
};

// ============================================================================
// Auto Service Garage Persistent & Telemetry Structs
// ============================================================================

/** Catalog specification for each repair job type. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyRepairJobSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Catalog")
	ECountyRepairJobType JobType = ECountyRepairJobType::OilChange;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Catalog")
	FString DisplayName = TEXT("Oil Change");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Catalog")
	float BaseLaborHours = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Catalog")
	int64 BasePartsCostCents = 4200;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Catalog")
	ECountyGarageBayType RequiredBayType = ECountyGarageBayType::StandardLift;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Catalog")
	int32 DiagnosticDifficulty = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Catalog")
	bool bWarrantyEligible = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Catalog")
	bool bSafetyCritical = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Catalog")
	ECountyRepairJobType TypicalHiddenFault = ECountyRepairJobType::AirFilter;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Catalog")
	FString Description;
};

/** Modular service bay / specialty station record inside the auto garage. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyGarageBayRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Bay")
	int32 BayIndex = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Bay")
	FString Label = TEXT("Lift Bay 1");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Bay")
	ECountyGarageBayType BayType = ECountyGarageBayType::StandardLift;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Bay")
	ECountyGarageBayStatus Status = ECountyGarageBayStatus::Empty;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Bay")
	FString ActiveOrderId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Bay")
	float LiftLoadRatingKg = 4000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Bay")
	float EquipmentHealth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Bay")
	float ToolCalibration = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Bay")
	float BoothFilterHealth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Bay")
	bool bInstalled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Bay")
	int32 LifetimeJobs = 0;
};

/** Parts reservation or supplier purchase order tied to a repair order. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyRepairPartOrder
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Parts")
	FString PartOrderId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Parts")
	FString RepairOrderId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Parts")
	ECountyRepairJobType JobType = ECountyRepairJobType::OilChange;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Parts")
	FString PartName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Parts")
	int32 Quantity = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Parts")
	int64 UnitCostCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Parts")
	int64 TotalCostCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Parts")
	ECountyRepairPartStatus Status = ECountyRepairPartStatus::InStock;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Parts")
	float EtaHours = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Parts")
	float RemainingHours = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Parts")
	FString SupplierName = TEXT("Heartland Auto Supply");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Parts")
	bool bOemPart = true;
};

/** Itemized estimate breakdown computed before customer approval. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyGarageEstimateBreakdown
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Estimate")
	FString RepairOrderId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Estimate")
	float LaborHours = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Estimate")
	int64 LaborRateCentsPerHour = 12500;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Estimate")
	int64 LaborCostCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Estimate")
	int64 PartsCostCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Estimate")
	int64 ShopSuppliesFeeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Estimate")
	int64 TowFeeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Estimate")
	int64 SubtotalCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Estimate")
	int64 NegotiationDiscountCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Estimate")
	int64 TaxCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Estimate")
	int64 GrandTotalCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Estimate")
	float ApprovalProbability = 0.75f;
};

/** End-to-end repair order traversing CheckIn -> OBD -> Estimate -> Parts -> Wrench -> RoadTest -> Warranty -> Invoice -> Pickup. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyRepairOrderRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	FString OrderId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	ECountyRepairOrderStage Stage = ECountyRepairOrderStage::CheckedIn;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	FString VehicleId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	FString VehicleLabel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	FString CustomerName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	ECountyRepairJobType PrimaryJob = ECountyRepairJobType::OilChange;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	TArray<ECountyRepairJobType> AdditionalJobs;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	bool bDiagnosticScanned = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	bool bHiddenFaultPresent = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	bool bHiddenFaultDiscovered = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	ECountyRepairJobType HiddenFaultJob = ECountyRepairJobType::AirFilter;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	FString ObdTroubleCode;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	FString HiddenFaultDescription;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	float RequiredLaborHours = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	float CompletedLaborHours = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	int64 LaborCostCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	int64 PartsCostCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	int64 ShopSuppliesFeeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	int64 TowFeeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	int64 DiscountCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	int64 TaxCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	int64 EstimateTotalCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	int64 CustomerMaxBudgetCents = 150000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	int64 FinalInvoiceCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	int64 PaidCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	int32 AssignedBayIndex = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	FString AssignedTechId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	bool bPartsReady = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	bool bRoadTestPassed = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	FString RoadTestNotes;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	ECountyWarrantyStatus WarrantyStatus = ECountyWarrantyStatus::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	FString WarrantyClaimId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	FString DealershipTicketId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	int64 WarrantyPayoutCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	bool bTowIn = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	ECountyTowPriority TowPriority = ECountyTowPriority::Standard;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	float TowDistanceKm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	float CustomerPatience = 0.90f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	float CustomerSatisfaction = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	bool bCharmModifierApplied = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	int32 CreatedDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	int32 CompletedDay = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Order")
	FString Notes;
};

/** Garage employee record spanning Mechanic, MasterTech, ServiceAdvisor, Painter, Detailer, and Owner. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyGarageStaffMember
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Staff")
	FString StaffId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Staff")
	FString Name;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Staff")
	ECountyGarageRole Role = ECountyGarageRole::Mechanic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Staff")
	int32 ShiftIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Staff")
	int64 HourlyWageCents = 2400;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Staff")
	float EfficiencyMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Staff")
	float Skill = 0.72f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Staff")
	int32 CertificationLevel = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Staff")
	float Morale = 0.86f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Staff")
	int32 JobsCompleted = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Staff")
	float HoursLogged = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Staff")
	int64 UnpaidWageCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Staff")
	int64 LifetimePaidWageCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Staff")
	bool bOnDuty = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Staff")
	bool bEvCertified = false;
};

/** Roadside tow-in intake queue record waiting for bay acceptance. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyTowIntakeEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Tow")
	FString TowId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Tow")
	FString VehicleId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Tow")
	FString VehicleLabel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Tow")
	FString CustomerName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Tow")
	ECountyTowPriority Priority = ECountyTowPriority::Standard;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Tow")
	ECountyRepairJobType SuspectedJob = ECountyRepairJobType::Alternator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Tow")
	FString ReportedSymptom;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Tow")
	float DistanceKm = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Tow")
	int64 EstimatedTowFeeCents = 11500;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Tow")
	int64 CustomerMaxBudgetCents = 180000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Tow")
	bool bAccepted = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Tow")
	bool bDeclined = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Tow")
	FString AssignedOrderId;
};

/** Bridge record tying a garage repair order to a Heartland Auto Mall dealership warranty ticket. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyWarrantyTicketBridge
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Warranty")
	FString ClaimId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Warranty")
	FString DealershipTicketId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Warranty")
	FString RepairOrderId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Warranty")
	FString VehicleId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Warranty")
	ECountyRepairJobType JobType = ECountyRepairJobType::TimingBelt;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Warranty")
	int64 ClaimedCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Warranty")
	int64 ApprovedCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Warranty")
	ECountyWarrantyStatus Status = ECountyWarrantyStatus::Submitted;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Warranty")
	FString ReviewerNote;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Warranty")
	int32 SubmittedDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Warranty")
	int32 ResolvedDay = 0;
};

/** Waiting lounge comfort & seating module record. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyGarageLoungeRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Lounge")
	int32 TierLevel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Lounge")
	int32 SeatCapacity = 6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Lounge")
	bool bHasCoffeeBar = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Lounge")
	bool bHasWifiAndTv = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Lounge")
	bool bHasQuietWorkPods = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Lounge")
	float ComfortScore = 0.65f;
};

/** Full decoupled save/restore snapshot for ACountyAutoGarageBuilding. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyAutoGarageSnapshot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	int32 SchemaVersion = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	FString GarageId = TEXT("GARAGE-01");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	FString GarageName = TEXT("Mile Marker Auto Service");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	int32 CurrentDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	ECountyGarageRole ActiveRole = ECountyGarageRole::Owner;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	int64 ShopLaborRateCentsPerHour = 12500;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	float TaxRate = 0.07f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	float ShopSuppliesRate = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	float ShopRating = 0.87f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	int32 TotalJobsCompleted = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	int32 TotalHiddenFaultsCaught = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	int32 TotalComebacks = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	int32 NextSequenceNumber = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	int64 TotalRepairRevenueCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	int64 TotalWarrantyRevenueCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	int64 TotalTowRevenueCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	int64 TotalPartsExpenseCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	int64 TotalWageExpenseCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	int64 TotalMaintenanceExpenseCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	FCountyGarageLoungeRecord Lounge;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	TArray<FCountyGarageBayRecord> Bays;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	TArray<FCountyRepairOrderRecord> RepairOrders;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	TArray<FCountyRepairPartOrder> PartOrders;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	TArray<FCountyGarageStaffMember> Staff;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	TArray<FCountyTowIntakeEntry> TowQueue;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Garage|Snapshot")
	TArray<FCountyWarrantyTicketBridge> WarrantyClaims;
};

// ============================================================================
// ACountyGasStationBuilding
// ============================================================================

/**
 * Full-featured BUS-04 Roadside Fuel Station, EV DC Fast-Charge Hub, Convenience Store,
 * and Automated Car Wash building actor.
 *
 * Key invariants enforced strictly in C++:
 *  - Integer-cent accounting across wholesale, escrow, refunds, store retail, wages, fines.
 *  - Fuel conservation: pump reservation decrements tank stock atomically; zero-supply
 *    fallback honors bounded essential reserve and never mints fuel out of thin air.
 *  - Preauthorization escrow settles exact delivered fuel/kWh and refunds unused remainder.
 *  - Modular expansion caps: 2..8 fuel pumps, 0..4 EV chargers, 1 automated car wash bay.
 *  - Full decoupled snapshot round-trip via FCountyGasStationSnapshot for SQLite persistence.
 */
UCLASS()
class TP_THIRDPERSON_API ACountyGasStationBuilding : public AActor, public ICountyInteractable
{
	GENERATED_BODY()

public:
	ACountyGasStationBuilding();
	virtual void BeginPlay() override;

	// ---- Initialization & Save/Restore ----
	UFUNCTION(BlueprintCallable, Category="Gas|State")
	void EnsureInitialized();

	UFUNCTION(BlueprintCallable, Category="Gas|State")
	FCountyGasStationSnapshot GetStationSnapshot() const;

	UFUNCTION(BlueprintCallable, Category="Gas|State")
	bool ApplyStationSnapshot(const FCountyGasStationSnapshot& Snapshot);

	// ---- Modular Expansion ----
	UFUNCTION(BlueprintCallable, Category="Gas|Expansion")
	bool ExpandAddFuelPump();

	UFUNCTION(BlueprintCallable, Category="Gas|Expansion")
	bool ExpandAddEVCharger(float MaxPowerKW = 150.0f);

	UFUNCTION(BlueprintCallable, Category="Gas|Expansion")
	bool InstallOrUpgradeCarWash(ECountyCarWashTier TargetTier);

	// ---- Underground Tanks, Pricing & Tanker Deliveries ----
	UFUNCTION(BlueprintCallable, Category="Gas|Tanks")
	bool SetFuelRetailPrice(ECountyFuelGrade Grade, int32 CentsPerLiter);

	UFUNCTION(BlueprintCallable, Category="Gas|Tanks")
	bool SetWholesaleRackPrice(ECountyFuelGrade Grade, int32 CentsPerLiter);

	UFUNCTION(BlueprintCallable, Category="Gas|Tanks")
	void UpdateDynamicRackPrices(float RegionalDemandMultiplier, float CrudeVolatilityDelta);

	UFUNCTION(BlueprintCallable, Category="Gas|Tanks")
	void SetEssentialReservePolicy(bool bEnabled, float ReserveLitersPerTank = 600.0f);

	UFUNCTION(BlueprintPure, Category="Gas|Tanks")
	FCountyGasStationPriceQuote QuoteFuelDelivery(
		ECountyFuelGrade PrimaryGrade,
		float PrimaryLiters,
		ECountyFuelDeliveryType DeliveryType,
		bool bHasSplitSecondary = false,
		ECountyFuelGrade SecondaryGrade = ECountyFuelGrade::Diesel,
		float SecondaryLiters = 0.0f) const;

	UFUNCTION(BlueprintCallable, Category="Gas|Tanks")
	FString OrderFuelDelivery(
		ECountyFuelGrade PrimaryGrade,
		float PrimaryLiters,
		ECountyFuelDeliveryType DeliveryType,
		bool bHasSplitSecondary = false,
		ECountyFuelGrade SecondaryGrade = ECountyFuelGrade::Diesel,
		float SecondaryLiters = 0.0f);

	UFUNCTION(BlueprintCallable, Category="Gas|Tanks")
	bool CompleteVaporRecoveryCheck(const FString& OrderId, bool bPassed);

	UFUNCTION(BlueprintCallable, Category="Gas|Tanks")
	int32 AdvanceFuelDeliveries(float ElapsedMinutes, bool bForceSpillForCheck = false);

	UFUNCTION(BlueprintCallable, Category="Gas|Tanks")
	float PerformDipstickReconciliation(ECountyFuelGrade Grade);

	UFUNCTION(BlueprintCallable, Category="Gas|Tanks")
	bool InspectTankLeakSensors(bool bRepairIfFaulted = true);

	UFUNCTION(BlueprintCallable, Category="Gas|Tanks")
	bool InjectTankVarianceForSimulation(ECountyFuelGrade Grade, float VarianceLiters, float WaterPpm = 0.0f);

	// ---- Fuel Pumps & Preauth Escrow ----
	UFUNCTION(BlueprintCallable, Category="Gas|Pumps")
	bool StartPumpPreauth(
		int32 PumpIndex,
		ECountyFuelGrade Grade,
		float RequestedLiters,
		int64 PreauthEscrowCents,
		const FString& VehicleId,
		bool bVehicleStationary = true,
		bool bVehicleAccessible = true,
		bool bIsEssentialRoute = false);

	UFUNCTION(BlueprintCallable, Category="Gas|Pumps")
	float TickPumpDispense(int32 PumpIndex, float DeltaSeconds);

	UFUNCTION(BlueprintCallable, Category="Gas|Pumps")
	bool StopAndSettlePump(int32 PumpIndex, int64& OutSettledCents, int64& OutRefundedCents);

	UFUNCTION(BlueprintCallable, Category="Gas|Pumps")
	bool TriggerDriveOffAlert(int32 PumpIndex);

	UFUNCTION(BlueprintCallable, Category="Gas|Pumps")
	FString FileDriveOffPoliceReport(int32 PumpIndex, const FString& ReporterName = TEXT("Earl"));

	UFUNCTION(BlueprintCallable, Category="Gas|Pumps")
	bool CalibratePumpNozzle(int32 PumpIndex);

	UFUNCTION(BlueprintCallable, Category="Gas|Pumps")
	bool ServicePumpNozzle(int32 PumpIndex);

	// ---- EV DC Fast Charging ----
	UFUNCTION(BlueprintCallable, Category="Gas|EV")
	bool StartEVChargeSession(
		int32 StallIndex,
		float TargetKWh,
		int64 PreauthEscrowCents,
		const FString& VehicleId);

	UFUNCTION(BlueprintCallable, Category="Gas|EV")
	float TickEVChargeSession(int32 StallIndex, float DeltaSeconds);

	UFUNCTION(BlueprintCallable, Category="Gas|EV")
	bool StopAndSettleEVCharge(int32 StallIndex, int64& OutSettledCents, int64& OutRefundedCents);

	UFUNCTION(BlueprintPure, Category="Gas|EV")
	float GetTotalActiveEVLoadKW() const;

	UFUNCTION(BlueprintPure, Category="Gas|EV")
	float GetTotalSiteLoadKW() const;

	// ---- Convenience Store & Impulse Counter ----
	UFUNCTION(BlueprintCallable, Category="Gas|Store")
	bool RestockConvenienceItem(ECountyConvenienceItem Item, int32 Quantity);

	UFUNCTION(BlueprintCallable, Category="Gas|Store")
	bool SetConvenienceItemPrice(ECountyConvenienceItem Item, int32 RetailPriceCents);

	UFUNCTION(BlueprintCallable, Category="Gas|Store")
	bool PurchaseConvenienceItems(ECountyConvenienceItem Item, int32 Quantity, int64& OutRevenueCents);

	UFUNCTION(BlueprintCallable, Category="Gas|Store")
	int32 ApplyStoreShrinkCheck();

	UFUNCTION(BlueprintCallable, Category="Gas|Store")
	bool UseAirVacStation(int64& OutRevenueCents);

	UFUNCTION(BlueprintCallable, Category="Gas|Store")
	bool ExchangePropaneTank(int64& OutRevenueCents);

	// ---- Automated Car Wash Tunnel ----
	UFUNCTION(BlueprintCallable, Category="Gas|CarWash")
	bool StartCarWashCycle(ECountyCarWashTier Tier, const FString& VehicleId);

	UFUNCTION(BlueprintCallable, Category="Gas|CarWash")
	bool TickCarWash(float DeltaSeconds);

	UFUNCTION(BlueprintCallable, Category="Gas|CarWash")
	bool RefillCarWashWaterAndChemicals();

	UFUNCTION(BlueprintCallable, Category="Gas|CarWash")
	bool ServiceCarWashBrushes();

	// ---- Staffing, Shifts, Queue & Safety ----
	UFUNCTION(BlueprintCallable, Category="Gas|Staff")
	FString HireStaff(const FString& Name, ECountyGasStaffRole InRole, int32 ShiftIndex = 0, int64 HourlyWageCents = 0);

	UFUNCTION(BlueprintCallable, Category="Gas|Staff")
	bool FireStaff(const FString& StaffId);

	UFUNCTION(BlueprintCallable, Category="Gas|Staff")
	bool AssignStaffShift(const FString& StaffId, int32 NewShiftIndex);

	UFUNCTION(BlueprintCallable, Category="Gas|Staff")
	bool SetStaffOnDuty(const FString& StaffId, bool bOnDuty);

	UFUNCTION(BlueprintCallable, Category="Gas|Staff")
	int64 ProcessPayrollShift(float ShiftHours = 8.0f);

	UFUNCTION(BlueprintCallable, Category="Gas|Staff")
	void SetActiveRole(ECountyGasStaffRole NewRole);

	UFUNCTION(BlueprintCallable, Category="Gas|Queue")
	FString EnqueueCustomer(
		const FString& DisplayName,
		ECountyGasCustomerNeed Need,
		ECountyFuelGrade DesiredGrade = ECountyFuelGrade::Regular87,
		float RequestedLiters = 40.0f,
		bool bEssentialRoute = false,
		bool bPotentialDriveOff = false);

	UFUNCTION(BlueprintCallable, Category="Gas|Queue")
	int32 AdvanceCustomerQueue(float DeltaSeconds);

	UFUNCTION(BlueprintCallable, Category="Gas|Queue")
	bool ServeNextQueuedCustomer();

	UFUNCTION(BlueprintCallable, Category="Gas|Safety")
	FString ReportSafetyIncident(
		ECountyGasSafetyIncidentType Type,
		int32 Severity,
		const FString& Description,
		int64 CleanupCostCents,
		int64 ComplianceFineCents = 0);

	UFUNCTION(BlueprintCallable, Category="Gas|Safety")
	bool CleanFuelSpill(const FString& IncidentId, const FString& ResponderName = TEXT("Earl"));

	UFUNCTION(BlueprintCallable, Category="Gas|Safety")
	bool RunFireExtinguisherInspection(const FString& InspectorName = TEXT("Earl"));

	UFUNCTION(BlueprintCallable, Category="Gas|Safety")
	bool ResolveSafetyIncident(const FString& IncidentId, const FString& ResponderName);

	UFUNCTION(BlueprintCallable, Category="Gas|Sim")
	void SimulateStationTick(float DeltaMinutes);

	UFUNCTION(BlueprintCallable, Category="Gas|Sim")
	void AdvanceDay();

	// ---- Pure Getters ----
	UFUNCTION(BlueprintPure, Category="Gas|State")
	int32 GetPumpCount() const { return Pumps.Num(); }

	UFUNCTION(BlueprintPure, Category="Gas|State")
	int32 GetEVChargerCount() const { return EVChargers.Num(); }

	UFUNCTION(BlueprintPure, Category="Gas|State")
	float GetTankCurrentLiters(ECountyFuelGrade Grade) const;

	UFUNCTION(BlueprintPure, Category="Gas|State")
	float GetTankAvailablePublicLiters(ECountyFuelGrade Grade) const;

	UFUNCTION(BlueprintPure, Category="Gas|State")
	int32 GetTankRetailPrice(ECountyFuelGrade Grade) const;

	UFUNCTION(BlueprintPure, Category="Gas|State")
	int32 GetTankWholesalePrice(ECountyFuelGrade Grade) const;

	UFUNCTION(BlueprintPure, Category="Gas|State")
	int32 GetStoreItemStock(ECountyConvenienceItem Item) const;

	UFUNCTION(BlueprintPure, Category="Gas|State")
	int32 GetOpenSafetyIncidentCount() const;

	UFUNCTION(BlueprintPure, Category="Gas|State")
	int64 GetTotalGrossRevenueCents() const
	{
		return TotalFuelRevenueCents + TotalEVRevenueCents + TotalStoreRevenueCents + TotalCarWashRevenueCents;
	}

	UFUNCTION(BlueprintPure, Category="Gas|State")
	int64 GetTotalExpensesCents() const
	{
		return TotalWholesaleCostCents + TotalUtilityCostCents + TotalWageExpenseCents + TotalMaintenanceExpenseCents + TotalSpillAndFineCents;
	}

	UFUNCTION(BlueprintPure, Category="Gas|State")
	int64 GetNetOperatingIncomeCents() const { return GetTotalGrossRevenueCents() - GetTotalExpensesCents(); }

	UFUNCTION(BlueprintPure, Category="Gas|State")
	float GetStationRating() const { return StationRating; }

	UFUNCTION(BlueprintPure, Category="Gas|State")
	int32 GetCurrentDay() const { return CurrentDay; }

	UFUNCTION(BlueprintPure, Category="Gas|State")
	bool IsCarWashInstalled() const { return CarWash.bInstalled; }

	UFUNCTION(BlueprintPure, Category="Gas|State")
	const FCountyCarWashBayRecord& GetCarWashRecord() const { return CarWash; }

	// ---- Static Label & Helper Functions ----
	UFUNCTION(BlueprintPure, Category="Gas|Util")
	static FString FuelGradeToString(ECountyFuelGrade Grade);

	UFUNCTION(BlueprintPure, Category="Gas|Util")
	static FString ConvenienceItemToString(ECountyConvenienceItem Item);

	UFUNCTION(BlueprintPure, Category="Gas|Util")
	static FString GasRoleToString(ECountyGasStaffRole InRole);

	UFUNCTION(BlueprintPure, Category="Gas|Util")
	static FString CarWashTierToString(ECountyCarWashTier Tier);

	UFUNCTION(BlueprintPure, Category="Gas|Util")
	static int64 GetCarWashTierPriceCents(ECountyCarWashTier Tier);

	// ---- ICountyInteractable ----
	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool Interact_Implementation(AActor* Interactor) override;

	// ---- Balancing Constants ----
	static constexpr int32 MinFuelPumps = 2;
	static constexpr int32 MaxFuelPumps = 8;
	static constexpr int32 MinEVChargers = 0;
	static constexpr int32 MaxEVChargers = 4;
	static constexpr int32 MaxQueueLength = 24;
	static constexpr float DefaultTankCapacityLiters = 20000.0f;
	static constexpr float DefaultEssentialReserveLiters = 600.0f;
	static constexpr float DipstickAlertThresholdLiters = 50.0f;
	static constexpr float SpillRiskBaseProbability = 0.04f;
	static constexpr float MaxGridPowerWarningRatio = 0.96f;
	static constexpr int64 FuelPumpExpandCostCents = 850000;
	static constexpr int64 EVChargerExpandCostCents = 1450000;
	static constexpr int64 CarWashInstallBasicCostCents = 2200000;
	static constexpr int64 CarWashUpgradeDeluxeCostCents = 950000;
	static constexpr int64 CarWashUpgradeCeramicCostCents = 1400000;
	static constexpr int64 StandardFreightFeeCents = 18000;
	static constexpr int64 SplitLoadFreightFeeCents = 24500;
	static constexpr int64 RushDeliverySurchargeCents = 32000;
	static constexpr int64 PumpCalibrationCostCents = 6500;
	static constexpr int64 PumpNozzleServiceCostCents = 14500;
	static constexpr int64 LeakSensorRepairCostCents = 38000;
	static constexpr int64 FireExtinguisherServiceCostCents = 8500;
	static constexpr int64 CarWashRefillCostCents = 12000;
	static constexpr int64 CarWashBrushServiceCostCents = 22500;
	static constexpr int64 AirVacPriceCents = 250;
	static constexpr int64 PropaneExchangePriceCents = 2499;
	static constexpr int64 PropaneWholesaleCostCents = 1150;

private:
	FCountyFuelTankRecord* FindTankMutable(ECountyFuelGrade Grade);
	const FCountyFuelTankRecord* FindTank(ECountyFuelGrade Grade) const;
	FCountyFuelPumpRecord* FindPumpMutable(int32 PumpIndex);
	const FCountyFuelPumpRecord* FindPump(int32 PumpIndex) const;
	FCountyEVChargerRecord* FindEVChargerMutable(int32 StallIndex);
	const FCountyEVChargerRecord* FindEVCharger(int32 StallIndex) const;
	FCountyConvenienceStockRecord* FindStoreItemMutable(ECountyConvenienceItem Item);
	const FCountyConvenienceStockRecord* FindStoreItem(ECountyConvenienceItem Item) const;
	FCountyFuelDeliveryOrder* FindDeliveryMutable(const FString& OrderId);
	FCountyGasSafetyIncident* FindIncidentMutable(const FString& IncidentId);
	FCountyGasStaffMember* FindStaffMutable(const FString& StaffId);

	FString NextId(const FString& Prefix);
	void EnsureDefaultTanks();
	void EnsureDefaultPumps();
	void EnsureDefaultStoreInventory();
	void EnsureDefaultStaff();
	void RecalculateStationRating();
	void GetPlayerStatMultipliers(float& OutCharmMult, float& OutIntelMult, float& OutDexMult) const;
	void RebuildVisualModules();
	void RefreshSignText();
	FLinearColor PumpStateToColor(ECountyGasPumpState State) const;
	FLinearColor EVStateToColor(ECountyEVChargerState State) const;
	bool TryDebit(int64 AmountCents, const FString& Reason) const;
	void CreditRevenue(int64 AmountCents, const FString& Reason) const;
	static int64 DefaultWageForRole(ECountyGasStaffRole Role);
	static float ComputeSpillChanceForOrder(const FCountyFuelDeliveryOrder& Order, bool bTankHealthy);
	float ResolveOnDutySkillBonus(ECountyGasStaffRole PreferredRole) const;
	bool HasActiveStaffForRole(ECountyGasStaffRole Role) const;

	UPROPERTY(VisibleAnywhere, Category="Gas|Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category="Gas|Components")
	TObjectPtr<UBoxComponent> InteractVolume;

	UPROPERTY(VisibleAnywhere, Category="Gas|Components")
	TObjectPtr<UTextRenderComponent> SignText;

	UPROPERTY(VisibleAnywhere, Category="Gas|Components")
	TObjectPtr<UTextRenderComponent> PriceBoardText;

	UPROPERTY(VisibleAnywhere, Category="Gas|Components")
	TObjectPtr<UTextRenderComponent> StatusSignText;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> DynamicParts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextRenderComponent>> ModuleLabels;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> DynamicLights;

	UPROPERTY(EditAnywhere, Category="Gas|State")
	FString StationId = TEXT("STATION-01");

	UPROPERTY(EditAnywhere, Category="Gas|State")
	FString StationName = TEXT("Mile Marker Fuel & Wash");

	UPROPERTY(EditAnywhere, Category="Gas|State")
	int32 CurrentDay = 1;

	UPROPERTY(EditAnywhere, Category="Gas|State")
	int32 ActiveShiftIndex = 0;

	UPROPERTY(EditAnywhere, Category="Gas|State")
	ECountyGasStaffRole ActiveRole = ECountyGasStaffRole::Owner;

	UPROPERTY(EditAnywhere, Category="Gas|State")
	bool bEssentialReservePolicyEnabled = true;

	UPROPERTY(EditAnywhere, Category="Gas|State")
	bool bFuelPermitActive = true;

	UPROPERTY(EditAnywhere, Category="Gas|State")
	float MaxSiteGridLoadKW = 450.0f;

	UPROPERTY(EditAnywhere, Category="Gas|State")
	float BaseSiteLoadKW = 42.0f;

	UPROPERTY(EditAnywhere, Category="Gas|State")
	int32 LastFireExtinguisherCheckDay = 1;

	UPROPERTY(EditAnywhere, Category="Gas|State")
	bool bFireExtinguisherCompliant = true;

	UPROPERTY(VisibleAnywhere, Category="Gas|State")
	float StationRating = 0.86f;

	UPROPERTY(VisibleAnywhere, Category="Gas|State")
	float AverageCustomerSatisfaction = 0.85f;

	UPROPERTY(VisibleAnywhere, Category="Gas|State")
	int32 TotalCustomersServed = 0;

	UPROPERTY(VisibleAnywhere, Category="Gas|State")
	int32 TotalWalkOuts = 0;

	UPROPERTY(VisibleAnywhere, Category="Gas|State")
	int32 NextSequenceNumber = 1;

	UPROPERTY(VisibleAnywhere, Category="Gas|Ledger")
	int64 TotalFuelRevenueCents = 0;

	UPROPERTY(VisibleAnywhere, Category="Gas|Ledger")
	int64 TotalEVRevenueCents = 0;

	UPROPERTY(VisibleAnywhere, Category="Gas|Ledger")
	int64 TotalStoreRevenueCents = 0;

	UPROPERTY(VisibleAnywhere, Category="Gas|Ledger")
	int64 TotalCarWashRevenueCents = 0;

	UPROPERTY(VisibleAnywhere, Category="Gas|Ledger")
	int64 TotalWholesaleCostCents = 0;

	UPROPERTY(VisibleAnywhere, Category="Gas|Ledger")
	int64 TotalUtilityCostCents = 0;

	UPROPERTY(VisibleAnywhere, Category="Gas|Ledger")
	int64 TotalWageExpenseCents = 0;

	UPROPERTY(VisibleAnywhere, Category="Gas|Ledger")
	int64 TotalMaintenanceExpenseCents = 0;

	UPROPERTY(VisibleAnywhere, Category="Gas|Ledger")
	int64 TotalSpillAndFineCents = 0;

	UPROPERTY(EditAnywhere, Category="Gas|State")
	TArray<FCountyFuelTankRecord> Tanks;

	UPROPERTY(EditAnywhere, Category="Gas|State")
	TArray<FCountyFuelDeliveryOrder> Deliveries;

	UPROPERTY(EditAnywhere, Category="Gas|State")
	TArray<FCountyFuelPumpRecord> Pumps;

	UPROPERTY(EditAnywhere, Category="Gas|State")
	TArray<FCountyEVChargerRecord> EVChargers;

	UPROPERTY(EditAnywhere, Category="Gas|State")
	TArray<FCountyConvenienceStockRecord> StoreInventory;

	UPROPERTY(EditAnywhere, Category="Gas|State")
	FCountyCarWashBayRecord CarWash;

	UPROPERTY(EditAnywhere, Category="Gas|State")
	TArray<FCountyGasStaffMember> Staff;

	UPROPERTY(EditAnywhere, Category="Gas|State")
	TArray<FCountyGasCustomerQueueEntry> CustomerQueue;

	UPROPERTY(EditAnywhere, Category="Gas|State")
	TArray<FCountyGasSafetyIncident> SafetyIncidents;
};

// ============================================================================
// ACountyAutoGarageBuilding
// ============================================================================

/**
 * Full-featured Auto Service Garage actor pairing directly with Mile Marker Fuel Station.
 *
 * Features:
 *  - Modular bays: 2..6 lift service bays plus Diagnostic Bay, Paint Booth, Alignment Rack,
 *    Tire Balancer, and upgradeable Waiting Lounge.
 *  - 20 complete repair job types with bay routing, labor hours, parts costs, warranty flags.
 *  - End-to-end Repair Order Pipeline:
 *      CheckIn -> OBD Diagnostic Scan (reveals hidden faults) -> Estimate & Charm/Rhetoric
 *      Negotiation -> Parts Reservation/Backorder ETA -> Bay Wrenching -> Quality Road-Test
 *      -> Dealership Warranty Filing -> Final Invoice Settlement -> Pickup.
 *  - Roadside Tow-In intake queue + Employee roster (Mechanic, MasterTech, ServiceAdvisor,
 *    Painter, Detailer, Owner) with wage ledger and decoupled snapshot persistence.
 */
UCLASS()
class TP_THIRDPERSON_API ACountyAutoGarageBuilding : public AActor, public ICountyInteractable
{
	GENERATED_BODY()

public:
	ACountyAutoGarageBuilding();
	virtual void BeginPlay() override;

	// ---- Initialization & Save/Restore ----
	UFUNCTION(BlueprintCallable, Category="Garage|State")
	void EnsureInitialized();

	UFUNCTION(BlueprintCallable, Category="Garage|State")
	FCountyAutoGarageSnapshot GetGarageSnapshot() const;

	UFUNCTION(BlueprintCallable, Category="Garage|State")
	bool ApplyGarageSnapshot(const FCountyAutoGarageSnapshot& Snapshot);

	// ---- Modular Expansion ----
	UFUNCTION(BlueprintCallable, Category="Garage|Expansion")
	bool ExpandAddServiceBay(bool bHeavyDuty = false);

	UFUNCTION(BlueprintCallable, Category="Garage|Expansion")
	bool InstallDiagnosticBay();

	UFUNCTION(BlueprintCallable, Category="Garage|Expansion")
	bool InstallPaintBooth();

	UFUNCTION(BlueprintCallable, Category="Garage|Expansion")
	bool InstallAlignmentRack();

	UFUNCTION(BlueprintCallable, Category="Garage|Expansion")
	bool InstallTireBalancer();

	UFUNCTION(BlueprintCallable, Category="Garage|Expansion")
	bool UpgradeWaitingLounge();

	// ---- Repair Job Catalog ----
	UFUNCTION(BlueprintPure, Category="Garage|Catalog")
	static FCountyRepairJobSpec GetRepairJobSpec(ECountyRepairJobType JobType);

	UFUNCTION(BlueprintPure, Category="Garage|Catalog")
	static TArray<FCountyRepairJobSpec> GetAllRepairJobSpecs();

	UFUNCTION(BlueprintPure, Category="Garage|Catalog")
	static bool ParseRepairJobType(const FString& JobName, ECountyRepairJobType& OutJobType);

	UFUNCTION(BlueprintPure, Category="Garage|Catalog")
	static FString GarageRoleToString(ECountyGarageRole InRole);

	UFUNCTION(BlueprintPure, Category="Garage|Catalog")
	static FString OrderStageToString(ECountyRepairOrderStage Stage);

	UFUNCTION(BlueprintPure, Category="Garage|Catalog")
	static FString BayTypeToString(ECountyGarageBayType BayType);

	// ---- Full Repair Order Pipeline ----
	UFUNCTION(BlueprintCallable, Category="Garage|Pipeline")
	FString CreateRepairOrder(
		const FString& VehicleId,
		const FString& VehicleLabel,
		const FString& CustomerName,
		ECountyRepairJobType PrimaryJob,
		int64 CustomerMaxBudgetCents = 250000,
		bool bHasHiddenFault = false,
		ECountyRepairJobType HiddenFaultJob = ECountyRepairJobType::AirFilter,
		const FString& DealershipTicketId = TEXT(""),
		bool bTowIn = false,
		ECountyTowPriority TowPriority = ECountyTowPriority::Standard,
		float TowDistanceKm = 0.0f);

	UFUNCTION(BlueprintCallable, Category="Garage|Pipeline")
	bool RunObdDiagnosticScan(const FString& OrderId, bool bForceDiscoverHidden = false);

	UFUNCTION(BlueprintPure, Category="Garage|Pipeline")
	FCountyGarageEstimateBreakdown BuildRepairEstimate(
		const FString& OrderId,
		float CharmRhetoricBonus = 0.0f,
		int64 OptionalManualDiscountCents = 0) const;

	UFUNCTION(BlueprintCallable, Category="Garage|Pipeline")
	bool PresentEstimateForApproval(
		const FString& OrderId,
		float CharmRhetoricBonus = 0.0f,
		int64 OptionalManualDiscountCents = 0,
		bool bForceApprove = false);

	UFUNCTION(BlueprintCallable, Category="Garage|Pipeline")
	bool ReserveOrOrderParts(
		const FString& OrderId,
		bool bForceBackorder = false,
		float BackorderEtaHours = 12.0f,
		bool bOemParts = true);

	UFUNCTION(BlueprintCallable, Category="Garage|Pipeline")
	int32 AdvancePartDeliveries(float ElapsedHours);

	UFUNCTION(BlueprintCallable, Category="Garage|Pipeline")
	bool AssignOrderToBay(const FString& OrderId, int32 PreferredBayIndex = -1, const FString& PreferredTechId = TEXT(""));

	UFUNCTION(BlueprintCallable, Category="Garage|Pipeline")
	float PerformWrenchingStep(const FString& OrderId, float LaborHoursWorked = 1.0f);

	UFUNCTION(BlueprintCallable, Category="Garage|Pipeline")
	bool RunQualityRoadTest(const FString& OrderId, bool bForcePass = false);

	UFUNCTION(BlueprintCallable, Category="Garage|Warranty")
	FString FileDealershipWarrantyClaim(const FString& OrderId, const FString& DealershipTicketId = TEXT(""));

	UFUNCTION(BlueprintCallable, Category="Garage|Warranty")
	bool ResolveWarrantyClaim(const FString& ClaimId, bool bApproved, float PayoutFraction = 1.0f, const FString& ReviewerNote = TEXT(""));

	UFUNCTION(BlueprintCallable, Category="Garage|Pipeline")
	bool SettleFinalInvoice(const FString& OrderId, int64& OutInvoiceCents);

	UFUNCTION(BlueprintCallable, Category="Garage|Pipeline")
	bool ReleaseVehiclePickup(const FString& OrderId);

	UFUNCTION(BlueprintCallable, Category="Garage|Pipeline")
	bool CancelRepairOrder(const FString& OrderId, const FString& Reason = TEXT("Customer cancelled"));

	// ---- Roadside Tow-In Queue ----
	UFUNCTION(BlueprintCallable, Category="Garage|Tow")
	FString EnqueueTowInRequest(
		const FString& VehicleId,
		const FString& VehicleLabel,
		const FString& CustomerName,
		ECountyTowPriority Priority,
		ECountyRepairJobType SuspectedJob,
		const FString& ReportedSymptom,
		float DistanceKm,
		int64 CustomerMaxBudgetCents = 220000);

	UFUNCTION(BlueprintCallable, Category="Garage|Tow")
	FString AcceptTowInToOrder(const FString& TowId);

	UFUNCTION(BlueprintCallable, Category="Garage|Tow")
	bool DeclineTowIn(const FString& TowId);

	// ---- Staffing, Bay Maintenance & Simulation ----
	UFUNCTION(BlueprintCallable, Category="Garage|Staff")
	FString HireGarageStaff(const FString& Name, ECountyGarageRole InRole, int32 ShiftIndex = 0, int64 HourlyWageCents = 0);

	UFUNCTION(BlueprintCallable, Category="Garage|Staff")
	bool FireGarageStaff(const FString& StaffId);

	UFUNCTION(BlueprintCallable, Category="Garage|Staff")
	bool AssignGarageStaffShift(const FString& StaffId, int32 ShiftIndex);

	UFUNCTION(BlueprintCallable, Category="Garage|Staff")
	int64 ProcessGaragePayroll(float ShiftHours = 8.0f);

	UFUNCTION(BlueprintCallable, Category="Garage|Maintenance")
	bool ServiceGarageBay(int32 BayIndex);

	UFUNCTION(BlueprintCallable, Category="Garage|Pricing")
	bool SetShopLaborRate(int64 CentsPerHour);

	UFUNCTION(BlueprintCallable, Category="Garage|Staff")
	void SetActiveRole(ECountyGarageRole NewRole);

	UFUNCTION(BlueprintCallable, Category="Garage|Sim")
	void AdvanceGarageTick(float ElapsedHours);

	UFUNCTION(BlueprintCallable, Category="Garage|Sim")
	void AdvanceDay();

	// ---- Pure Getters ----
	UFUNCTION(BlueprintPure, Category="Garage|State")
	int32 GetServiceLiftCount() const;

	UFUNCTION(BlueprintPure, Category="Garage|State")
	int32 GetTotalInstalledBayCount() const;

	UFUNCTION(BlueprintPure, Category="Garage|State")
	bool HasSpecialtyBay(ECountyGarageBayType BayType) const;

	UFUNCTION(BlueprintPure, Category="Garage|State")
	bool GetRepairOrder(const FString& OrderId, FCountyRepairOrderRecord& OutOrder) const;

	UFUNCTION(BlueprintPure, Category="Garage|State")
	bool GetWarrantyClaim(const FString& ClaimId, FCountyWarrantyTicketBridge& OutClaim) const;

	UFUNCTION(BlueprintPure, Category="Garage|State")
	int32 GetOpenRepairOrderCount() const;

	UFUNCTION(BlueprintPure, Category="Garage|State")
	int32 GetPendingTowCount() const;

	UFUNCTION(BlueprintPure, Category="Garage|State")
	int64 GetTotalGrossRevenueCents() const
	{
		return TotalRepairRevenueCents + TotalWarrantyRevenueCents + TotalTowRevenueCents;
	}

	UFUNCTION(BlueprintPure, Category="Garage|State")
	int64 GetTotalExpensesCents() const
	{
		return TotalPartsExpenseCents + TotalWageExpenseCents + TotalMaintenanceExpenseCents;
	}

	UFUNCTION(BlueprintPure, Category="Garage|State")
	int64 GetNetOperatingIncomeCents() const { return GetTotalGrossRevenueCents() - GetTotalExpensesCents(); }

	UFUNCTION(BlueprintPure, Category="Garage|State")
	float GetShopRating() const { return ShopRating; }

	UFUNCTION(BlueprintPure, Category="Garage|State")
	int32 GetTotalJobsCompleted() const { return TotalJobsCompleted; }

	UFUNCTION(BlueprintPure, Category="Garage|State")
	int32 GetTotalHiddenFaultsCaught() const { return TotalHiddenFaultsCaught; }

	UFUNCTION(BlueprintPure, Category="Garage|State")
	const FCountyGarageLoungeRecord& GetLoungeRecord() const { return Lounge; }

	// ---- ICountyInteractable ----
	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool Interact_Implementation(AActor* Interactor) override;

	// ---- Balancing Constants ----
	static constexpr int32 MinServiceLifts = 2;
	static constexpr int32 MaxServiceLifts = 6;
	static constexpr int32 MaxLoungeTier = 3;
	static constexpr int64 ServiceBayExpandCostCents = 1250000;
	static constexpr int64 HeavyDutyBayExpandCostCents = 1850000;
	static constexpr int64 DiagnosticBayInstallCostCents = 1100000;
	static constexpr int64 PaintBoothInstallCostCents = 2400000;
	static constexpr int64 AlignmentRackInstallCostCents = 1350000;
	static constexpr int64 TireBalancerInstallCostCents = 580000;
	static constexpr int64 LoungeUpgradeTier2CostCents = 420000;
	static constexpr int64 LoungeUpgradeTier3CostCents = 780000;
	static constexpr int64 BayMaintenanceCostCents = 16500;
	static constexpr int64 TowBaseFeeCents = 6500;
	static constexpr int64 TowPerKmCents = 850;
	static constexpr int64 MinLaborRateCents = 7500;
	static constexpr int64 MaxLaborRateCents = 28500;

private:
	FCountyRepairOrderRecord* FindOrderMutable(const FString& OrderId);
	const FCountyRepairOrderRecord* FindOrder(const FString& OrderId) const;
	FCountyGarageBayRecord* FindBayMutable(int32 BayIndex);
	const FCountyGarageBayRecord* FindBay(int32 BayIndex) const;
	FCountyGarageStaffMember* FindStaffMutable(const FString& StaffId);
	const FCountyGarageStaffMember* FindStaff(const FString& StaffId) const;
	FCountyTowIntakeEntry* FindTowMutable(const FString& TowId);
	FCountyWarrantyTicketBridge* FindClaimMutable(const FString& ClaimId);
	const FCountyWarrantyTicketBridge* FindClaim(const FString& ClaimId) const;

	FString NextId(const FString& Prefix);
	void EnsureDefaultBays();
	void EnsureDefaultStaff();
	void EnsureStarterOrders();
	bool TryInstallSpecialtyBay(ECountyGarageBayType BayType, const FString& Label, int64 CostCents, float LoadKg);
	int32 FindBestOpenBayIndex(ECountyGarageBayType RequiredType) const;
	FString FindBestAvailableTechId(ECountyRepairJobType JobType) const;
	bool AreAllPartsReadyForOrder(const FString& OrderId) const;
	void UpdateOrderTotalsFromBreakdown(FCountyRepairOrderRecord& Order, const FCountyGarageEstimateBreakdown& Breakdown) const;
	void ReleaseBayForOrder(const FString& OrderId);
	void RecalculateShopRating();
	void GetPlayerStatMultipliers(float& OutCharmMult, float& OutIntelMult, float& OutDexMult) const;
	float GetEffectiveCharmBonus(float ExplicitBonus) const;
	void RebuildVisualModules();
	void RefreshSignText();
	FLinearColor BayStatusToColor(ECountyGarageBayStatus Status) const;
	static int64 DefaultWageForGarageRole(ECountyGarageRole Role);
	static float DefaultEfficiencyForGarageRole(ECountyGarageRole Role);
	static FString TroubleCodeForJob(ECountyRepairJobType JobType);
	static int64 CalculateTowFeeCents(ECountyTowPriority Priority, float DistanceKm);
	bool TryDebit(int64 AmountCents, const FString& Reason) const;
	void CreditRevenue(int64 AmountCents, const FString& Reason) const;

	UPROPERTY(VisibleAnywhere, Category="Garage|Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category="Garage|Components")
	TObjectPtr<UBoxComponent> InteractVolume;

	UPROPERTY(VisibleAnywhere, Category="Garage|Components")
	TObjectPtr<UTextRenderComponent> SignText;

	UPROPERTY(VisibleAnywhere, Category="Garage|Components")
	TObjectPtr<UTextRenderComponent> StatusSignText;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> DynamicParts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextRenderComponent>> BayLabels;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> DynamicLights;

	UPROPERTY(EditAnywhere, Category="Garage|State")
	FString GarageId = TEXT("GARAGE-01");

	UPROPERTY(EditAnywhere, Category="Garage|State")
	FString GarageName = TEXT("Mile Marker Auto Service");

	UPROPERTY(EditAnywhere, Category="Garage|State")
	int32 CurrentDay = 1;

	UPROPERTY(EditAnywhere, Category="Garage|State")
	ECountyGarageRole ActiveRole = ECountyGarageRole::Owner;

	UPROPERTY(EditAnywhere, Category="Garage|Pricing")
	int64 ShopLaborRateCentsPerHour = 12500;

	UPROPERTY(EditAnywhere, Category="Garage|Pricing")
	float TaxRate = 0.07f;

	UPROPERTY(EditAnywhere, Category="Garage|Pricing")
	float ShopSuppliesRate = 0.05f;

	UPROPERTY(VisibleAnywhere, Category="Garage|State")
	float ShopRating = 0.87f;

	UPROPERTY(VisibleAnywhere, Category="Garage|State")
	int32 TotalJobsCompleted = 0;

	UPROPERTY(VisibleAnywhere, Category="Garage|State")
	int32 TotalHiddenFaultsCaught = 0;

	UPROPERTY(VisibleAnywhere, Category="Garage|State")
	int32 TotalComebacks = 0;

	UPROPERTY(VisibleAnywhere, Category="Garage|State")
	int32 NextSequenceNumber = 1;

	UPROPERTY(VisibleAnywhere, Category="Garage|Ledger")
	int64 TotalRepairRevenueCents = 0;

	UPROPERTY(VisibleAnywhere, Category="Garage|Ledger")
	int64 TotalWarrantyRevenueCents = 0;

	UPROPERTY(VisibleAnywhere, Category="Garage|Ledger")
	int64 TotalTowRevenueCents = 0;

	UPROPERTY(VisibleAnywhere, Category="Garage|Ledger")
	int64 TotalPartsExpenseCents = 0;

	UPROPERTY(VisibleAnywhere, Category="Garage|Ledger")
	int64 TotalWageExpenseCents = 0;

	UPROPERTY(VisibleAnywhere, Category="Garage|Ledger")
	int64 TotalMaintenanceExpenseCents = 0;

	UPROPERTY(EditAnywhere, Category="Garage|State")
	FCountyGarageLoungeRecord Lounge;

	UPROPERTY(EditAnywhere, Category="Garage|State")
	TArray<FCountyGarageBayRecord> Bays;

	UPROPERTY(EditAnywhere, Category="Garage|State")
	TArray<FCountyRepairOrderRecord> RepairOrders;

	UPROPERTY(EditAnywhere, Category="Garage|State")
	TArray<FCountyRepairPartOrder> PartOrders;

	UPROPERTY(EditAnywhere, Category="Garage|State")
	TArray<FCountyGarageStaffMember> Staff;

	UPROPERTY(EditAnywhere, Category="Garage|State")
	TArray<FCountyTowIntakeEntry> TowQueue;

	UPROPERTY(EditAnywhere, Category="Garage|State")
	TArray<FCountyWarrantyTicketBridge> WarrantyClaims;
};
