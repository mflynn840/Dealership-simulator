// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CountyFreightAndLogistics.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogCountyFreight, Log, All);

// ============================================================================
// FREIGHT & LOGISTICS ENUMS
// ============================================================================

UENUM(BlueprintType)
enum class ECountyFreightDepotId : uint8
{
	RegionalAirportCargo UMETA(DisplayName = "Regional Airport Cargo"),
	CivicWarehouse UMETA(DisplayName = "Civic Warehouse"),
	GreenvalleyFarm UMETA(DisplayName = "Greenvalley Farm"),
	FuelRack UMETA(DisplayName = "Fuel Rack"),
	DealershipLot UMETA(DisplayName = "Dealership Lot"),
	DinerKitchen UMETA(DisplayName = "Diner Kitchen"),
	SunsetMotel UMETA(DisplayName = "Sunset Motel"),
	RetailPlaza UMETA(DisplayName = "Retail Plaza"),
	FactoryFloor UMETA(DisplayName = "Factory Floor"),
	LakefrontMarina UMETA(DisplayName = "Lakefront Marina")
};

UENUM(BlueprintType)
enum class ECountyFreightJobType : uint8
{
	Local UMETA(DisplayName = "Local"),
	Regional UMETA(DisplayName = "Regional"),
	Rush UMETA(DisplayName = "Rush"),
	ColdChain UMETA(DisplayName = "Cold Chain"),
	Oversized UMETA(DisplayName = "Oversized"),
	Hazmat UMETA(DisplayName = "Hazmat")
};

UENUM(BlueprintType)
enum class ECountyFreightJobStatus : uint8
{
	Posted UMETA(DisplayName = "Posted"),
	Accepted UMETA(DisplayName = "Accepted"),
	Loading UMETA(DisplayName = "Loading"),
	InTransit UMETA(DisplayName = "In Transit"),
	Unloading UMETA(DisplayName = "Unloading"),
	Delivered UMETA(DisplayName = "Delivered"),
	Settled UMETA(DisplayName = "Settled"),
	Disputed UMETA(DisplayName = "Disputed"),
	Cancelled UMETA(DisplayName = "Cancelled")
};

UENUM(BlueprintType)
enum class ECountyBOLSealStatus : uint8
{
	Intact UMETA(DisplayName = "Intact"),
	TamperedBroken UMETA(DisplayName = "Tampered / Broken"),
	Missing UMETA(DisplayName = "Missing"),
	AuthorizedBreak UMETA(DisplayName = "Authorized Break & Resealed")
};

UENUM(BlueprintType)
enum class ECountyFreightInspectionResult : uint8
{
	Pass UMETA(DisplayName = "Pass"),
	Warning UMETA(DisplayName = "Warning"),
	Citation UMETA(DisplayName = "Citation"),
	OutOfService UMETA(DisplayName = "Out of Service")
};

UENUM(BlueprintType)
enum class ECountyFreightClaimReason : uint8
{
	Shortage UMETA(DisplayName = "Shortage"),
	PhysicalDamage UMETA(DisplayName = "Physical Damage"),
	SealTamper UMETA(DisplayName = "Seal Tamper"),
	ColdChainExcursion UMETA(DisplayName = "Cold Chain Excursion"),
	LateDelivery UMETA(DisplayName = "Late Delivery")
};

// ============================================================================
// FREIGHT & LOGISTICS STRUCTS
// ============================================================================

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyFreightDepot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	ECountyFreightDepotId DepotId = ECountyFreightDepotId::CivicWarehouse;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	FString ZoneCode;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	FVector WorldLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	float ElevationMeters = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int32 TotalDockBays = 4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int32 OccupiedDockBays = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	bool bSupportsColdStorage = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	bool bSupportsHazmat = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	bool bSupportsOversized = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int32 OpenMinuteOfDay = 360;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int32 CloseMinuteOfDay = 1320;

	/** Congestion multiplier >= 1.0 applied to dock wait estimates. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	float CongestionFactor = 1.0f;

	int32 GetFreeDockBays() const { return FMath::Max(0, TotalDockBays - OccupiedDockBays); }
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyFreightRouteEdge
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	ECountyFreightDepotId Origin = ECountyFreightDepotId::CivicWarehouse;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	ECountyFreightDepotId Destination = ECountyFreightDepotId::RetailPlaza;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	float DistanceKm = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int32 BaseTravelMinutes = 12;

	/** Positive = uphill climb, negative = downhill grade (percentage). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	float GradePercent = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	bool bHasWeighStation = false;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyBOLPalletLine
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	FName SkuId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	FString Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	int32 PalletCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	float WeightKgPerPallet = 350.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	float CubeMetersPerPallet = 1.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	bool bHazmat = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	FString HazmatClassCode;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	bool bColdChain = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	float MinTempC = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	float MaxTempC = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	bool bFragile = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	int64 DeclaredValueCentsPerPallet = 50000;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyBOLCustodyEvent
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	int32 SequenceNumber = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	FString FromParty;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	FString ToParty;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	ECountyFreightDepotId Location = ECountyFreightDepotId::CivicWarehouse;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	FString ObservedSealNumber;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	ECountyBOLSealStatus SealStatus = ECountyBOLSealStatus::Intact;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	FString SignatureToken;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	int32 GameDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	int32 MinuteOfDay = 480;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	FString Notes;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyBOLManifest
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	FString BolId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	ECountyFreightDepotId ShipperDepot = ECountyFreightDepotId::CivicWarehouse;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	ECountyFreightDepotId ConsigneeDepot = ECountyFreightDepotId::RetailPlaza;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	TArray<FCountyBOLPalletLine> Lines;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	int32 TotalPallets = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	float TotalWeightKg = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	float TotalCubeMeters = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	int64 TotalDeclaredValueCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	bool bContainsHazmat = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	bool bRequiresColdChain = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	float RequiredMinTempC = -99.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	float RequiredMaxTempC = 99.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	float MinRecordedTempC = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	float MaxRecordedTempC = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	bool bTempExcursionDetected = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	FString ExpectedSealNumber;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	FString CurrentSealNumber;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	ECountyBOLSealStatus SealStatus = ECountyBOLSealStatus::Intact;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	FString CurrentCustodian;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBOL")
	TArray<FCountyBOLCustodyEvent> CustodyLog;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyFreightDriverHOS
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight|HOS")
	FString DriverId;

	/** Driving minutes used in current 11-hour (660 min) daily limit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight|HOS")
	int32 DrivingMinutesToday = 0;

	/** On-duty minutes used in current 14-hour (840 min) shift window. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight|HOS")
	int32 OnDutyMinutesToday = 0;

	/** Continuous driving minutes since last >=30 min break (limit 480 min). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight|HOS")
	int32 DrivingMinutesSinceBreak = 0;

	/** Rolling 8-day cycle minutes (limit 70 hours = 4200 min). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight|HOS")
	int32 CycleMinutes8Day = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight|HOS")
	int32 ViolationCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight|HOS")
	bool bOutOfServiceForRest = false;

	/** 0.0 = rested, 1.0 = severely fatigued. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight|HOS")
	float FatigueScore = 0.0f;

	int32 GetRemainingDrivingMinutes() const { return FMath::Max(0, 660 - DrivingMinutesToday); }
	int32 GetRemainingOnDutyMinutes() const { return FMath::Max(0, 840 - OnDutyMinutesToday); }
	int32 GetRemainingCycleMinutes() const { return FMath::Max(0, 4200 - CycleMinutes8Day); }
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyFreightInspectionRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	FString InspectionId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	FString JobId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	FString DriverId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	ECountyFreightInspectionResult Result = ECountyFreightInspectionResult::Pass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	float GrossVehicleWeightKg = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	float MaxAllowedWeightKg = 36287.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	bool bHazmatPlacardValid = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	bool bSealIntact = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	bool bColdChainCompliant = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	bool bHosCompliant = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int64 FineCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	FString Notes;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyFreightClaim
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	FString ClaimId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	FString JobId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	ECountyFreightClaimReason Reason = ECountyFreightClaimReason::PhysicalDamage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int64 ClaimedAmountCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int64 ApprovedDeductionCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	FString Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	bool bResolved = false;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyFreightSettlementReceipt
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	bool bSuccess = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	bool bDuplicateIdempotentHit = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	FString JobId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	FString IdempotencyKey;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int64 BaseRateCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int64 FuelSurchargeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int64 DetentionFeeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int64 SlaBonusCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int64 SlaPenaltyCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int64 DamageAndClaimDeductionsCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int64 InspectionFineDeductionsCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int64 NetPayoutCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	FString ErrorMessage;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyFreightJob
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	FString JobId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	FString Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	ECountyFreightJobType JobType = ECountyFreightJobType::Local;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	ECountyFreightJobStatus Status = ECountyFreightJobStatus::Posted;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	FString ShipperCompany;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	FString ConsigneeCompany;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	FString AssignedDriverId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int32 ReservedOriginBay = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int32 ReservedDestBay = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	FCountyBOLManifest Manifest;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int64 BaseRateCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int64 FuelSurchargeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int64 DetentionFeeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int64 SlaBonusCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int64 SlaPenaltyCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int64 InspectionFinesCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int32 FreeDockMinutes = 60;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int32 ActualLoadingMinutes = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int32 ActualUnloadingMinutes = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int32 DeadlineGameDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int32 DeadlineMinuteOfDay = 1080;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int32 DeliveredGameDay = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	int32 DeliveredMinuteOfDay = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	bool bHasHazmatPlacard = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFreight")
	TArray<FCountyFreightClaim> Claims;
};

// ============================================================================
// SUBSYSTEM
// ============================================================================

/**
 * County Freight Network, Palletized Bill of Lading (BOL) manifest tracker,
 * seal-tamper verification, cold-chain excursion monitor, driver HOS clock,
 * weigh-station inspection engine, dock detention timer, and exact
 * integer-cent dispatch settlement subsystem.
 */
UCLASS()
class TP_THIRDPERSON_API UCountyFreightAndLogisticsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "CountyFreight")
	void ResetAndSeedNetwork(int32 Seed = 42069);

	// ---- DEPOT NETWORK & MATRIX ----

	UFUNCTION(BlueprintPure, Category = "CountyFreight|Network")
	TArray<FCountyFreightDepot> GetAllDepots() const;

	UFUNCTION(BlueprintPure, Category = "CountyFreight|Network")
	bool GetDepot(ECountyFreightDepotId DepotId, FCountyFreightDepot& OutDepot) const;

	UFUNCTION(BlueprintPure, Category = "CountyFreight|Network")
	bool GetRouteEdge(ECountyFreightDepotId Origin, ECountyFreightDepotId Destination, FCountyFreightRouteEdge& OutEdge) const;

	UFUNCTION(BlueprintCallable, Category = "CountyFreight|Network")
	bool ReserveDockBay(ECountyFreightDepotId DepotId, int32& OutBayIndex);

	UFUNCTION(BlueprintCallable, Category = "CountyFreight|Network")
	bool ReleaseDockBay(ECountyFreightDepotId DepotId);

	UFUNCTION(BlueprintCallable, Category = "CountyFreight|Network")
	void SetDieselPriceCentsPerGallon(int64 PriceCentsPerGallon);

	UFUNCTION(BlueprintPure, Category = "CountyFreight|Network")
	int64 GetDieselPriceCentsPerGallon() const { return CurrentDieselPriceCentsPerGal; }

	// ---- COST & SLA CALCULATORS ----

	UFUNCTION(BlueprintPure, Category = "CountyFreight|Pricing")
	int64 ComputeFuelSurchargeCents(float DistanceKm, float PayloadKg, float GradePercent) const;

	UFUNCTION(BlueprintPure, Category = "CountyFreight|Pricing")
	static int64 ComputeDetentionFeeCents(int32 TotalDockMinutes, int32 FreeMinutes, int64 RateCentsPerQuarterHour = 2500);

	UFUNCTION(BlueprintPure, Category = "CountyFreight|Pricing")
	static void ComputeOnTimeSLAAdjustment(
		int64 BaseRateCents,
		int32 DeadlineDay,
		int32 DeadlineMinute,
		int32 DeliveredDay,
		int32 DeliveredMinute,
		int64& OutBonusCents,
		int64& OutPenaltyCents);

	// ---- BOL & MANIFEST ----

	UFUNCTION(BlueprintCallable, Category = "CountyBOL")
	FCountyBOLManifest CreateManifest(
		ECountyFreightDepotId ShipperDepot,
		ECountyFreightDepotId ConsigneeDepot,
		const TArray<FCountyBOLPalletLine>& Lines,
		const FString& ShipperPartyName);

	UFUNCTION(BlueprintCallable, Category = "CountyBOL")
	bool VerifyAndRecordSealCheck(const FString& JobId, const FString& ObservedSealNumber, const FString& InspectorParty, bool bAuthorizedBreak, FString& OutResealedNumber);

	UFUNCTION(BlueprintCallable, Category = "CountyBOL")
	bool RecordReeferTemperature(const FString& JobId, float TemperatureC, bool& bOutExcursionTriggered);

	UFUNCTION(BlueprintCallable, Category = "CountyBOL")
	bool RecordCustodyHandoff(
		const FString& JobId,
		const FString& FromParty,
		const FString& ToParty,
		ECountyFreightDepotId Location,
		const FString& ObservedSealNumber,
		int32 GameDay,
		int32 MinuteOfDay,
		const FString& Notes);

	// ---- DRIVER HOS ----

	UFUNCTION(BlueprintCallable, Category = "CountyFreight|HOS")
	void RegisterOrResetDriver(const FString& DriverId);

	UFUNCTION(BlueprintPure, Category = "CountyFreight|HOS")
	bool GetDriverHOS(const FString& DriverId, FCountyFreightDriverHOS& OutHOS) const;

	UFUNCTION(BlueprintCallable, Category = "CountyFreight|HOS")
	bool LogDriverDuty(const FString& DriverId, int32 DrivingMinutes, int32 NonDrivingOnDutyMinutes, FString& OutViolationNote);

	UFUNCTION(BlueprintCallable, Category = "CountyFreight|HOS")
	void LogDriverRestBreak(const FString& DriverId, int32 RestMinutes);

	// ---- DISPATCH & JOB BOARD ----

	UFUNCTION(BlueprintCallable, Category = "CountyFreight|Dispatch")
	TArray<FString> GenerateJobBoard(int32 Count, int32 GameDay);

	UFUNCTION(BlueprintCallable, Category = "CountyFreight|Dispatch")
	FString PostFreightJob(
		const FString& Title,
		ECountyFreightJobType JobType,
		const FString& ShipperCompany,
		const FString& ConsigneeCompany,
		const FCountyBOLManifest& Manifest,
		int64 BaseRateCents,
		int32 DeadlineDay,
		int32 DeadlineMinute);

	UFUNCTION(BlueprintPure, Category = "CountyFreight|Dispatch")
	bool GetFreightJob(const FString& JobId, FCountyFreightJob& OutJob) const;

	UFUNCTION(BlueprintPure, Category = "CountyFreight|Dispatch")
	TArray<FCountyFreightJob> GetPostedJobs(bool bFilterType, ECountyFreightJobType JobType) const;

	UFUNCTION(BlueprintCallable, Category = "CountyFreight|Dispatch")
	bool AcceptAndAssignJob(const FString& JobId, const FString& DriverId, FString& OutError);

	UFUNCTION(BlueprintCallable, Category = "CountyFreight|Dispatch")
	bool CompleteLoadingAndDepart(const FString& JobId, int32 LoadingMinutes, FString& OutError);

	UFUNCTION(BlueprintCallable, Category = "CountyFreight|Dispatch")
	FCountyFreightInspectionRecord RunWeighStationInspection(const FString& JobId, float TractorTareWeightKg, float MaxAllowedGVWRKg = 36287.0f);

	UFUNCTION(BlueprintCallable, Category = "CountyFreight|Dispatch")
	bool ArriveUnloadAndDeliver(
		const FString& JobId,
		int32 UnloadingMinutes,
		int32 DeliveredDay,
		int32 DeliveredMinute,
		const FString& ObservedSealNumber,
		const FString& ReceiverSignature,
		FString& OutError);

	UFUNCTION(BlueprintCallable, Category = "CountyFreight|Dispatch")
	FString FileFreightClaim(const FString& JobId, ECountyFreightClaimReason Reason, int64 ClaimedAmountCents, const FString& Description);

	UFUNCTION(BlueprintCallable, Category = "CountyFreight|Dispatch")
	FCountyFreightSettlementReceipt SettleFreightJob(const FString& JobId, const FString& IdempotencyKey);

	UFUNCTION(BlueprintCallable, Category = "CountyFreight|Dispatch")
	bool CancelFreightJob(const FString& JobId, FString& OutError);

private:
	void SeedDepots();
	void BuildRouteMatrix();
	FString NextId(const FString& Prefix);
	FString GenerateSealNumber();
	static FString MakeEdgeKey(ECountyFreightDepotId Origin, ECountyFreightDepotId Destination);
	static FString DepotToString(ECountyFreightDepotId DepotId);
	void RecalculateFatigue(FCountyFreightDriverHOS& Hos) const;

	int64 IdSequence = 1;
	FRandomStream FreightRng;
	int64 BaseDieselPriceCentsPerGal = 350;
	int64 CurrentDieselPriceCentsPerGal = 415;

	TMap<ECountyFreightDepotId, FCountyFreightDepot> Depots;
	TMap<FString, FCountyFreightRouteEdge> RouteMatrix;
	TMap<FString, FCountyFreightJob> Jobs;
	TMap<FString, FCountyFreightDriverHOS> Drivers;
	TArray<FCountyFreightInspectionRecord> Inspections;
	TMap<FString, FCountyFreightSettlementReceipt> SettlementReceipts;
};
