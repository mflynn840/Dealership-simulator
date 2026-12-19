// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CountyConstructionTypes.generated.h"

UENUM(BlueprintType)
enum class ECountyMaterialType : uint8
{
	Concrete,
	Lumber,
	Steel,
	Fasteners,
	Glass,
	Cladding,
	Count UMETA(Hidden)
};

UENUM(BlueprintType)
enum class ECountyBuildPieceKind : uint8
{
	Foundation,
	WoodFrame,
	Wall,
	HalfWall,
	Floor,
	Roof,
	SlopedRoof,
	DoorFrame,
	WindowWall,
	Column,
	Stairs,
	Fence
};

UENUM(BlueprintType)
enum class ECountyBuildFinishStyle : uint8
{
	ClassicPlaster,
	RedBrick,
	NaturalCedar,
	IndustrialSteel,
	SlateConcrete,
	SageStorefront
};

UENUM(BlueprintType)
enum class ECountyMachineKind : uint8
{
	UtilityPanel,
	WaterNode,
	StorageRack,
	PosTerminal,
	Workbench,
	LumberCutter,
	GoodsPacker,
	KitchenStation,
	BotanicalPlanter,
	SynthesisStation,
	CuringRack,
	AirScrubber,
	FuelPump,
	RepairLift,
	WasherDryer,
	ArcadeCabinet,
	ClinicExamBed,
	WarehouseRack
};

UENUM(BlueprintType)
enum class ECountyBusinessType : uint8
{
	CarDealership,
	RetailStore,
	Restaurant,
	GasStation,
	Landlord,
	ContractorBuilder,
	Factory,
	Farm,
	BotanicalCoop,
	SynthesisLab,
	Laundromat,
	Arcade,
	RealEstateBrokerage,
	DoctorsOffice,
	Count UMETA(Hidden)
};

UENUM(BlueprintType)
enum class ECountyEmployeeRole : uint8
{
	Salesperson,
	LotAttendant,
	Mechanic,
	Cashier,
	Stocker,
	Manager,
	Cook,
	Server,
	Cleaner,
	ReceivingDriver,
	MaintenanceTech,
	Builder,
	Foreman,
	MachineOperator,
	Assembler,
	WarehouseWorker,
	FarmWorker,
	Attendant,
	RealEstateAgent,
	Inspector,
	Receptionist,
	Clinician,
	Accountant,
	PublicOfficer,
	Count UMETA(Hidden)
};

UENUM(BlueprintType)
enum class ECountyEmployeeRank : uint8
{
	Trainee,
	Associate,
	Senior,
	Lead
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyMaterialCost
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Concrete = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Lumber = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Steel = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Fasteners = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Glass = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Cladding = 0;

	int32 GetByType(const ECountyMaterialType Type) const
	{
		switch (Type)
		{
		case ECountyMaterialType::Concrete: return Concrete;
		case ECountyMaterialType::Lumber: return Lumber;
		case ECountyMaterialType::Steel: return Steel;
		case ECountyMaterialType::Fasteners: return Fasteners;
		case ECountyMaterialType::Glass: return Glass;
		case ECountyMaterialType::Cladding: return Cladding;
		default: return 0;
		}
	}

	void AddByType(const ECountyMaterialType Type, const int32 Delta)
	{
		switch (Type)
		{
		case ECountyMaterialType::Concrete: Concrete += Delta; break;
		case ECountyMaterialType::Lumber: Lumber += Delta; break;
		case ECountyMaterialType::Steel: Steel += Delta; break;
		case ECountyMaterialType::Fasteners: Fasteners += Delta; break;
		case ECountyMaterialType::Glass: Glass += Delta; break;
		case ECountyMaterialType::Cladding: Cladding += Delta; break;
		default: break;
		}
	}

	int32 TotalUnits() const
	{
		return Concrete + Lumber + Steel + Fasteners + Glass + Cladding;
	}
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyTemplateModuleSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 GridX = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 GridY = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 FloorLevel = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ECountyBuildPieceKind Kind = ECountyBuildPieceKind::Foundation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 RotationDegrees = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ECountyBuildFinishStyle FinishStyle = ECountyBuildFinishStyle::ClassicPlaster;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyTemplateMachineSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector LocalOffsetCm = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float YawDegrees = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ECountyMachineKind MachineKind = ECountyMachineKind::Workbench;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyBuildingTemplate
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString TemplateId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Category;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FCountyTemplateModuleSpec> Modules;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FCountyTemplateMachineSpec> Machines;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyDeliveryOrder
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FString OrderId;

	UPROPERTY(BlueprintReadOnly)
	FString PlotId;

	UPROPERTY(BlueprintReadOnly)
	FString PlotDisplayName;

	UPROPERTY(BlueprintReadOnly)
	FCountyMaterialCost Materials;

	UPROPERTY(BlueprintReadOnly)
	TArray<ECountyMachineKind> OrderedMachines;

	UPROPERTY(BlueprintReadOnly)
	int64 TotalCostCents = 0;

	UPROPERTY(BlueprintReadOnly)
	float ProgressAlpha = 0.0f;

	UPROPERTY(BlueprintReadOnly)
	bool bCompleted = false;

	UPROPERTY(BlueprintReadOnly)
	FString StatusLabel;
};

class ACountyBuildModuleActor;
class ACountyPlacedMachine;
class ACountyBuildPlot;
class ACountyEmployeeCharacter;
class ACountyBusinessMentorNPC;
class ACountyBusinessCounter;
class APawn;

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyEmployeeRecord
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FString EmployeeId;

	UPROPERTY(BlueprintReadOnly)
	FString FullName;

	UPROPERTY(BlueprintReadOnly)
	ECountyEmployeeRole Role = ECountyEmployeeRole::Salesperson;

	UPROPERTY(BlueprintReadOnly)
	ECountyEmployeeRank Rank = ECountyEmployeeRank::Trainee;

	UPROPERTY(BlueprintReadOnly)
	FString AssignedPlotId;

	UPROPERTY(BlueprintReadOnly)
	int64 HourlyWageCents = 2200; // $22/hr default

	UPROPERTY(BlueprintReadOnly)
	int64 ExpectedWageCents = 2200;

	UPROPERTY(BlueprintReadOnly)
	int32 Skill = 35; // [0..100]

	UPROPERTY(BlueprintReadOnly)
	int32 Happiness = 78; // [0..100], <= 15 for consecutive checks triggers quit

	UPROPERTY(BlueprintReadOnly)
	int32 UnhappyTicks = 0;

	UPROPERTY(BlueprintReadOnly)
	float LastPraisedWorldTime = -999.0f;

	UPROPERTY(BlueprintReadOnly)
	bool bIsManager = false;

	UPROPERTY(BlueprintReadOnly)
	FString MoodBanner = TEXT("Steady");

	UPROPERTY(Transient)
	TWeakObjectPtr<ACountyEmployeeCharacter> WorldActor;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyBusinessOperationState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	ECountyBusinessType BusinessType = ECountyBusinessType::CarDealership;

	UPROPERTY(BlueprintReadOnly)
	FString CompanyName = TEXT("New Enterprise LLC");

	UPROPERTY(BlueprintReadOnly)
	bool bIsOpen = false;

	UPROPERTY(BlueprintReadOnly)
	float PriceMultiplier = 1.0f;

	UPROPERTY(BlueprintReadOnly)
	int32 LoopStepIndex = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 LoopsCompleted = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 CustomerQueueCount = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 Reputation = 60;

	UPROPERTY(BlueprintReadOnly)
	int64 TotalRevenueCents = 0;

	UPROPERTY(BlueprintReadOnly)
	int64 TotalPayrollCents = 0;

	UPROPERTY(BlueprintReadOnly)
	int64 OperatingExpensesCents = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 UpgradeTier = 1; // Levels 1..3

	UPROPERTY(BlueprintReadOnly)
	int32 QualityRating = 65; // 0..100 quality & review score

	UPROPERTY(BlueprintReadOnly)
	int32 MarketingBoostTicks = 0;

	UPROPERTY(BlueprintReadOnly)
	bool bAutoRestock = true;

	UPROPERTY(BlueprintReadOnly)
	float AutoWorkAccum = 0.0f;

	UPROPERTY(BlueprintReadOnly)
	int64 CompanyWalletCents = 0;

	UPROPERTY(BlueprintReadOnly)
	int64 FuelTankStockMl = 0;

	UPROPERTY(BlueprintReadOnly)
	int64 FuelTankCapacityMl = 2000000;

	UPROPERTY(BlueprintReadOnly)
	int64 FuelPricePerLiterCents = 150;

	UPROPERTY(BlueprintReadOnly)
	bool bFuelReserveEnabled = true;

	UPROPERTY(BlueprintReadOnly)
	bool bPropertyLeased = false;

	UPROPERTY(BlueprintReadOnly)
	FString ActiveTenantName;

	UPROPERTY(BlueprintReadOnly)
	int32 RentPeriodsCollected = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 MaintenanceRequestsOpen = 0;

	UPROPERTY(BlueprintReadOnly)
	bool bListedForSale = false;

	UPROPERTY(BlueprintReadOnly)
	int64 ListingAskingCents = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 ContractorMilestonesDone = 0;

	UPROPERTY(BlueprintReadOnly)
	bool bContractorInspectionPassed = false;

	UPROPERTY(BlueprintReadOnly)
	int32 ClinicSuppliesRemaining = 8;

	UPROPERTY(BlueprintReadOnly)
	int32 ClinicVisitsCompleted = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 ArcadeHighScore = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 RepairOrdersCompleted = 0;

	UPROPERTY(Transient)
	TWeakObjectPtr<ACountyBusinessCounter> CounterActor;

	UPROPERTY(Transient)
	TWeakObjectPtr<ACountyBusinessMentorNPC> MentorActor;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyNpcTownFirm
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FString FirmId;

	UPROPERTY(BlueprintReadOnly)
	FString FirmName;

	UPROPERTY(BlueprintReadOnly)
	FString OwnerNpcName;

	UPROPERTY(BlueprintReadOnly)
	ECountyBusinessType BusinessType = ECountyBusinessType::CarDealership;

	/** Runs automatically whenever no player owns a plot of this business type. */
	UPROPERTY(BlueprintReadOnly)
	bool bNpcActivelyRunning = true;

	UPROPERTY(BlueprintReadOnly)
	int32 NpcStaffCount = 3;

	UPROPERTY(BlueprintReadOnly)
	int32 Reputation = 68;

	UPROPERTY(BlueprintReadOnly)
	int32 DailyCustomersServed = 0;

	UPROPERTY(BlueprintReadOnly)
	int64 DailyRevenueCents = 0;

	UPROPERTY(BlueprintReadOnly)
	int64 WholesaleContractPayoutCents = 65000;

	UPROPERTY(BlueprintReadOnly)
	FString SpecialtySummary;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyDealershipCarSpec
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FString CarId;

	// Populated for a purchased unit sent to the handover spawner.
	UPROPERTY(BlueprintReadOnly)
	FGuid VehicleInstanceId;

	bool bLotInventory = false;

	UPROPERTY(BlueprintReadOnly)
	FString DisplayName;

	UPROPERTY(BlueprintReadOnly)
	FString Category;

	/** Fleet or heavy commercial vehicle that is ordered by contract instead of displayed as retail stock. */
	UPROPERTY(BlueprintReadOnly)
	bool bSpecialOrder = false;

	UPROPERTY(BlueprintReadOnly)
	int64 PriceCents = 2500000;

	UPROPERTY(BlueprintReadOnly)
	int32 Horsepower = 260;

	UPROPERTY(BlueprintReadOnly)
	int32 VariantIndex = 0;

	UPROPERTY(BlueprintReadOnly)
	FLinearColor PaintColor = FLinearColor(0.75f, 0.12f, 0.10f, 1.0f);

	UPROPERTY(BlueprintReadOnly)
	FString ChassisHint; // County chassis families and optional locally licensed Fab vehicle bodies
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyCatalogItemSpec
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FString ItemId;

	UPROPERTY(BlueprintReadOnly)
	FString DisplayName;

	UPROPERTY(BlueprintReadOnly)
	FString Category;

	UPROPERTY(BlueprintReadOnly)
	FString TradeUnit;

	UPROPERTY(BlueprintReadOnly)
	int64 UnitPriceCents = 1000;

	UPROPERTY(BlueprintReadOnly)
	int32 StackLimit = 40;

	UPROPERTY(BlueprintReadOnly)
	FString Tags;
};

USTRUCT()
struct FCountyPlotState
{
	GENERATED_BODY()

	FString PlotId;
	FString DisplayName;
	FString ZoneType;
	FVector CenterWorld = FVector::ZeroVector;
	FVector SizeCm = FVector(2000.0f, 2000.0f, 0.0f);
	FVector DeliveryZoneWorld = FVector::ZeroVector;
	int64 PriceCents = 1000000; // $10,000.00 default
	bool bOwned = false;
	bool bDeliveryBayUpgraded = false;
	ECountyBusinessType PendingBusinessType = ECountyBusinessType::CarDealership;
	FCountyBusinessOperationState Business;
	FGuid DealerLotUnit;
	TWeakObjectPtr<APawn> DealerDisplayPawn;
	float TestDriveDistanceCm = 0.0f;
	TOptional<FVector> LastTestDrivePosition;
	FCountyMaterialCost MaterialStock;
	TMap<ECountyMachineKind, int32> MachineStock;
	TWeakObjectPtr<ACountyBuildPlot> PlotActor;
	TArray<TWeakObjectPtr<ACountyBuildModuleActor>> BuiltModules;
	TArray<TWeakObjectPtr<ACountyPlacedMachine>> PlacedMachines;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyWorldPolicyState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	bool bAllowRestrictedLab = false;

	UPROPERTY(BlueprintReadWrite)
	bool bBotanicalLicensed = true;

	UPROPERTY(BlueprintReadWrite)
	bool bAllowOptInScenarios = true;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyBankLoanView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FString LoanId;

	UPROPERTY(BlueprintReadOnly)
	int64 PrincipalCents = 0;

	UPROPERTY(BlueprintReadOnly)
	int64 RemainingCents = 0;

	UPROPERTY(BlueprintReadOnly)
	bool bActive = false;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyRepairTicketView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FString OrderId;

	UPROPERTY(BlueprintReadOnly)
	FString PlotId;

	UPROPERTY(BlueprintReadOnly)
	FString ServiceLabel;

	UPROPERTY(BlueprintReadOnly)
	int64 EstimatedCents = 0;

	UPROPERTY(BlueprintReadOnly)
	bool bWarrantyCovered = false;

	UPROPERTY(BlueprintReadOnly)
	bool bSettled = false;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyAgencyCaseView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FString CaseId;

	UPROPERTY(BlueprintReadOnly)
	FString AgencyName;

	UPROPERTY(BlueprintReadOnly)
	FString Summary;

	UPROPERTY(BlueprintReadOnly)
	FString StatusLabel;
};
