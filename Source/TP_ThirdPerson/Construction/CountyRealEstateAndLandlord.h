// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Combat/CountyInteractable.h"
#include "GameFramework/Actor.h"
#include "CountyRealEstateAndLandlord.generated.h"

class UBoxComponent;
class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/** County planning districts used across the MLS catalog and comparable sales engine. */
UENUM(BlueprintType)
enum class ECountyREDistrict : uint8
{
	Urban,
	Commercial,
	Civic,
	Industrial,
	Rural,
	Wilderness,
	Residential,
	Lakefront
};

/** Physical property classifications in the county MLS catalog. */
UENUM(BlueprintType)
enum class ECountyREPropertyType : uint8
{
	StarterHome,
	FamilyHome,
	Duplex,
	Triplex,
	RetailStorefront,
	OfficeSuite,
	Warehouse,
	LakefrontEstate,
	Farmstead,
	VacantParcel,
	MixedUseBuilding,
	IndustrialBay
};

/** County zoning codes governing permitted use and rental/development rules. */
UENUM(BlueprintType)
enum class ECountyREZoning : uint8
{
	R1_SingleFamily,
	R2_MultiFamily,
	C1_NeighborhoodRetail,
	C2_CommercialCore,
	I1_LightIndustrial,
	AG_Agricultural,
	CV_Civic,
	W1_Wilderness
};

/** Physical condition tier impacting appraisal, staging appeal, and rentability. */
UENUM(BlueprintType)
enum class ECountyRECondition : uint8
{
	Distressed,
	Fair,
	Good,
	Renovated,
	TurnkeyLuxury
};

/** Brokerage listing lifecycle state machine. */
UENUM(BlueprintType)
enum class ECountyREListingStatus : uint8
{
	Draft,
	AppraisalPending,
	Listed,
	ShowingActive,
	OfferReceived,
	UnderContract,
	EscrowTitleSearch,
	InspectionPhase,
	ClearToClose,
	Closed,
	Withdrawn,
	Expired
};

/** Negotiation status for a purchase offer. */
UENUM(BlueprintType)
enum class ECountyREOfferStatus : uint8
{
	Submitted,
	CounteredBySeller,
	CounteredByBuyer,
	Accepted,
	Rejected,
	Withdrawn,
	Expired
};

/** Title encumbrance categories discovered during title search. */
UENUM(BlueprintType)
enum class ECountyRELienType : uint8
{
	None,
	TaxLien,
	MechanicsLien,
	MunicipalFine,
	UtilityLien,
	HOALien,
	SecondMortgage
};

/** Severity ranking for physical inspection findings. */
UENUM(BlueprintType)
enum class ECountyREInspectionSeverity : uint8
{
	Pass,
	MinorAdvisory,
	ModerateRepair,
	SafetyHazard,
	StructuralCritical
};

/** Lease lifecycle states (strictly enforces notice & grace rules — no instant eviction). */
UENUM(BlueprintType)
enum class ECountyRELeaseStatus : uint8
{
	Vacant,
	ApplicantReview,
	Active,
	RenewalOffered,
	NoticeToCure,
	NoticeToQuit,
	EvictionFiled,
	Vacated,
	Terminated
};

/** Screening status for prospective rental applicants. */
UENUM(BlueprintType)
enum class ECountyREApplicantStatus : uint8
{
	Pending,
	Approved,
	Waitlisted,
	Rejected,
	LeaseSigned
};

/** Work-order trade categories for property maintenance. */
UENUM(BlueprintType)
enum class ECountyREMaintenanceCategory : uint8
{
	Plumbing,
	HVAC,
	Electrical,
	Roof,
	Appliance,
	Pest,
	Locksmith
};

/** Urgency tiers for maintenance dispatch. */
UENUM(BlueprintType)
enum class ECountyREMaintenancePriority : uint8
{
	Routine,
	Urgent,
	Emergency
};

/** Resolution workflow state for a maintenance ticket. */
UENUM(BlueprintType)
enum class ECountyREMaintenanceStatus : uint8
{
	Open,
	Assigned,
	InProgress,
	AwaitingParts,
	Completed,
	Deferred
};

/** Value-add renovation categories supported by the ROI calculator. */
UENUM(BlueprintType)
enum class ECountyRERenovationType : uint8
{
	Kitchen,
	Bath,
	Roof,
	Solar,
	Landscaping,
	CurbAppeal,
	ADU
};

/** Active player shift role inside the brokerage / property management office. */
UENUM(BlueprintType)
enum class ECountyRERole : uint8
{
	Broker,
	ListingAgent,
	BuyerAgent,
	PropertyManager,
	MaintenanceTech,
	Inspector,
	Owner
};

/** Utility connection status for a parcel or building. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyREUtilityHookups
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bWater = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bSewer = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bElectric = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bGas = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bFiber = false;

	int32 GetHookupCount() const
	{
		return (bWater ? 1 : 0) + (bSewer ? 1 : 0) + (bElectric ? 1 : 0) + (bGas ? 1 : 0) + (bFiber ? 1 : 0);
	}

	bool HasHabitableUtilities() const { return bWater && bElectric && bSewer; }
};

/** Historical closed sale used as a comparable in appraisals (actual in-game sales only). */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyREComparableSale
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString CompId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString Address;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	ECountyREDistrict District = ECountyREDistrict::Residential;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	ECountyREPropertyType PropertyType = ECountyREPropertyType::StarterHome;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 SqFt = 1400;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 Beds = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	float Baths = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	ECountyRECondition Condition = ECountyRECondition::Good;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 SalePriceCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 ClosedDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 DaysOnMarket = 21;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	float DistanceMiles = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 AdjustmentCents = 0;
};

/** Appraisal valuation output grounded in selected comparable sales. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyREAppraisalReport
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString ReportId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString PropertyId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 AppraisalDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 AppraisedValueCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 PricePerSqFtCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 LowRangeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 HighRangeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	float Confidence = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	TArray<FCountyREComparableSale> Comps;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString SummaryNotes;
};

/** Title lien discovered on a property deed during escrow title search. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyRETitleLienRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString LienId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString PropertyId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	ECountyRELienType LienType = ECountyRELienType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString CreditorName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 PrincipalCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 ClearanceFeeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 RecordedDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bCleared = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 ClearedDay = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString Notes;

	int64 GetTotalPayoffCents() const { return bCleared ? 0 : (PrincipalCents + ClearanceFeeCents); }
};

/** Individual defect or pass finding in a property inspection report. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyREInspectionItem
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString SystemName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	ECountyREInspectionSeverity Severity = ECountyREInspectionSeverity::Pass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 EstimatedRepairCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bSafetyViolation = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bResolved = false;
};

/** Formal physical inspection report attached to an escrow transaction. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyREInspectionReport
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString ReportId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString PropertyId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString InspectorName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 InspectionDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	TArray<FCountyREInspectionItem> Items;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 TotalRepairEstimateCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 OverallScore = 85;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bPassedHabitability = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString GradeLetter = TEXT("B");
};

/** Exclusive or open listing authorization signed by the deed owner. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyListingAgreement
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString AgreementId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString PropertyId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString OwnerName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString BrokerageName = TEXT("Enterprise County Realty");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 AuthorizedListPriceCents = 0;

	/** Total broker commission in basis points (e.g., 600 = 6.00%). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 TotalCommissionBps = 600;

	/** Portion of total commission to listing side in bps (e.g., 5000 = 50% of gross). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 ListingSplitShareBps = 5000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 StartDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 ExpiryDay = 91;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bExclusiveRightToSell = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bOwnerSigned = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bFrozenByAcceptedOffer = false;
};

/** Open house staging session affecting buyer appeal and qualified lead count. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyREOpenHouseRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString SessionId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString PropertyId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 Day = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 Attendees = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 QualifiedLeads = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 StagingBudgetCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	float AppealMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	float FeedbackScore = 0.78f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString StagingTheme;
};

/** Purchase offer and counteroffer negotiation record. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyREOfferRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString OfferId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString PropertyId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString BuyerName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 OfferPriceCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 EarnestMoneyCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 DownPaymentBps = 2000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bFinancingContingency = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bInspectionContingency = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 InspectionPeriodDays = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 SubmittedDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 ClosingTargetDay = 31;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 SellerCreditCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 RevisionRound = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	ECountyREOfferStatus Status = ECountyREOfferStatus::Submitted;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bEarnestDeposited = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bBuyerFundsVerified = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString Notes;
};

/** Escrow ledger tracking earnest funds, title search, liens, and inspection readiness. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyREEscrowAccount
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString EscrowId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString PropertyId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString OfferId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString BuyerName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString SellerName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 OpenedDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 TargetClosingDay = 31;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 EarnestHeldCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 AdditionalFundsHeldCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 TitleSearchFeeCents = 45000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 RecordingFeeCents = 17500;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 TransferTaxBps = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bTitleSearchCompleted = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bTitleClean = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bInspectionCompleted = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bClearToClose = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bClosed = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bCancelledRefunded = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	TArray<FCountyRETitleLienRecord> DiscoveredLiens;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FCountyREInspectionReport InspectionReport;

	int64 GetTotalUnclearedLiensCents() const
	{
		int64 Sum = 0;
		for (const FCountyRETitleLienRecord& Lien : DiscoveredLiens)
		{
			Sum += Lien.GetTotalPayoffCents();
		}
		return Sum;
	}
};

/** Exact integer-cent settlement statement generated once upon deed transfer. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyREClosingSettlement
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString SettlementId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString PropertyId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString OfferId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString EscrowId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 ClosingDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 DayOfTaxYear = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 GrossSalePriceCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 AnnualPropertyTaxCents = 0;

	/** Tax share owed by seller for days owned before closing (exact integer cents). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 SellerProratedTaxCents = 0;

	/** Remaining tax share allocated to buyer from closing day through year end. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 BuyerProratedTaxCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 GrossCommissionCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 ListingBrokerageCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 BuyerBrokerageCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 TransferTaxCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 TitleAndRecordingFeeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 SellerCreditToBuyerCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 LienPayoffsCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 EarnestMoneyAppliedCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 BuyerNetCashDueCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 SellerNetProceedsCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString PreviousOwner;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString NewOwner;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString PreservedLeaseId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bLeasePreserved = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bCommissionDisbursed = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString IdempotencyKey;
};

/** Full MLS listing record across county districts. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyListingRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString PropertyId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString MLSNumber;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString Address;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	ECountyREDistrict District = ECountyREDistrict::Residential;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	ECountyREPropertyType PropertyType = ECountyREPropertyType::StarterHome;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	ECountyREZoning Zoning = ECountyREZoning::R1_SingleFamily;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 SqFt = 1400;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	float LotAcres = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 Beds = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	float Baths = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 YearBuilt = 1998;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	ECountyRECondition Condition = ECountyRECondition::Good;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 ListPriceCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 MarketValueCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 TaxAssessmentCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 AnnualPropertyTaxCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 HOAMonthlyFeeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FCountyREUtilityHookups Utilities;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString OwnerName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	ECountyREListingStatus Status = ECountyREListingStatus::Draft;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	float StagingAppealMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 DaysOnMarket = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 MonthlyRentEstimateCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 RenovationValueBonusCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 EnergyRating = 65;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString ActiveLeaseId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString ParcelTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	FString Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	bool bHasSeededLien = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	ECountyRELienType SeededLienType = ECountyRELienType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 SeededLienAmountCents = 0;
};

/** Rental applicant evaluated strictly by lawful game affordability, credit, and references. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyTenantApplicant
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	FString ApplicantId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	FString PropertyId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	FString FullName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 CreditScore = 680;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int64 MonthlyGrossIncomeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	float ReferenceScore = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 EmploymentMonths = 24;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	bool bHasPet = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 PetCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	bool bSmoker = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 DesiredMoveInDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int64 MaxAffordableRentCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 ScreeningScore = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	ECountyREApplicantStatus Status = ECountyREApplicantStatus::Pending;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	FString DecisionNotes;
};

/** Single monthly rent billing entry with grace-period & late-fee tracking. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyTenantPaymentEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	FString EntryId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	FString LeaseId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 BillingMonthIndex = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 DueDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 GraceExpiryDay = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 PaidDay = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int64 RentDueCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int64 LateFeeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int64 AmountPaidCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	bool bGracePeriodUsed = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	bool bLateFeeAssessed = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	bool bPaidInFull = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	FString Memo;
};

/** Active or historical residential/commercial lease preserving tenant rights across deed transfers. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyLeaseRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	FString LeaseId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	FString PropertyId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	FString LandlordName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	FString TenantId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	FString TenantName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 StartDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 EndDay = 366;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int64 MonthlyRentCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int64 SecurityDepositCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int64 DepositEscrowHeldCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int64 ValidatedRepairDeductionsCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int64 DepositRefundedCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int64 PetDepositCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 GracePeriodDays = 7;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 LateFeeBps = 500;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 RenewalIncreaseCapBps = 500;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int64 PendingRenewalRentCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int64 UnpaidBalanceCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	ECountyRELeaseStatus Status = ECountyRELeaseStatus::Active;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 NoticeIssuedDay = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 CureDeadlineDay = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 EvictionFiledDay = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	FString EvictionReason;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 LastAnnualInspectionDay = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 LastInspectionScore = 90;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	float TenantSatisfaction = 0.88f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	float HabitabilityScore = 0.94f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	FString TenantAccessKeyToken;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 ArchivedBelongingsCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	bool bBelongingsArchivedOnClose = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 DeedTransferCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	TArray<FCountyTenantPaymentEntry> PaymentHistory;
};

/** Maintenance work order tied to a rental property and tenant satisfaction/habitability. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyREMaintenanceTicket
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	FString TicketId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	FString PropertyId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	FString LeaseId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	ECountyREMaintenanceCategory Category = ECountyREMaintenanceCategory::Plumbing;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	ECountyREMaintenancePriority Priority = ECountyREMaintenancePriority::Routine;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	ECountyREMaintenanceStatus Status = ECountyREMaintenanceStatus::Open;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	FString Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	FString Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 OpenedDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 ResolvedDay = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int64 PartsCostCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int64 LaborCostCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	bool bHabitabilityCritical = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	float SatisfactionImpact = 0.06f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	FString AssignedTechnician;
};

/** Renovation estimate and active/completed ROI project record. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyRERenovationProject
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	FString ProjectId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	FString PropertyId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	ECountyRERenovationType RenovationType = ECountyRERenovationType::Kitchen;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int64 EstimatedCostCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int64 EstimatedValueAddCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int64 EstimatedMonthlyRentBoostCents = 0;

	/** Equity return on investment in basis points (e.g., 1250 = 12.50%). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 EquityROIBps = 0;

	/** Simple payback horizon in months from incremental rent lift alone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	float RentPaybackMonths = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 EnergyRatingBoost = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 DurationDays = 14;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	int32 DaysRemaining = 14;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	bool bCompleted = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landlord")
	bool bUpgradeCondition = false;
};

/** SQLite-ready persistent snapshot for Real Estate Brokerage & Landlord state. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyRESnapshot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 SchemaVersion = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 CurrentDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	ECountyRERole ActiveRole = ECountyRERole::Broker;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 NextSequenceId = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 LifetimeCommissionCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 LifetimeRentCollectedCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 LifetimeMaintenanceSpentCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int64 LifetimeRenovationSpentCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 TotalClosings = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 TotalEvictions = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	int32 TotalMaintenanceCompleted = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	TArray<FCountyListingRecord> Listings;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	TArray<FCountyREComparableSale> ComparableSales;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	TArray<FCountyREAppraisalReport> AppraisalReports;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	TArray<FCountyListingAgreement> ListingAgreements;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	TArray<FCountyREOpenHouseRecord> OpenHouses;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	TArray<FCountyREOfferRecord> Offers;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	TArray<FCountyREEscrowAccount> Escrows;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	TArray<FCountyREClosingSettlement> Settlements;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	TArray<FCountyTenantApplicant> Applicants;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	TArray<FCountyLeaseRecord> Leases;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	TArray<FCountyREMaintenanceTicket> MaintenanceTickets;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	TArray<FCountyRERenovationProject> Renovations;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealEstate")
	TArray<FString> ProcessedIdempotencyKeys;
};

/**
 * Physical modular Real Estate Brokerage & Property Management office actor (BUS-05 + BUS-18).
 * Implements the full MLS catalog (16+ listings across 8 districts), comparable-sales appraisal,
 * listing agreements, open-house staging, offer/counteroffer negotiation, escrow & title lien
 * clearance, inspection reports, exact integer-cent closing settlement with deed transfer,
 * tenant screening, lease management with active-lease preservation, maintenance dispatch,
 * eviction notice compliance workflow, renovation ROI calculator, and SQLite snapshots.
 */
UCLASS()
class TP_THIRDPERSON_API ACountyRealEstateOffice : public AActor, public ICountyInteractable
{
	GENERATED_BODY()

public:
	ACountyRealEstateOffice();
	virtual void BeginPlay() override;

	/** Seeds the default 16 county listings and comparable sales history if empty. */
	UFUNCTION(BlueprintCallable, Category="RealEstate")
	void EnsureCatalogInitialized();

	UFUNCTION(BlueprintCallable, Category="RealEstate")
	void SetActiveRole(ECountyRERole NewRole);

	UFUNCTION(BlueprintCallable, Category="RealEstate")
	void AdvanceDays(int32 Days);

	// ---- Brokerage Deal Pipeline (BUS-18) ----

	/** Generates a comparable-sales appraisal report using closed county sales. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Brokerage")
	bool RunAppraisal(const FString& PropertyId, FCountyREAppraisalReport& OutReport);

	/** Executes a listing agreement from the current deed owner. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Brokerage")
	bool SignListingAgreement(
		const FString& PropertyId,
		const FString& OwnerName,
		int64 ListPriceCents,
		int32 TotalCommissionBps,
		int32 ListingSplitShareBps,
		int32 DurationDays,
		bool bExclusive,
		FCountyListingAgreement& OutAgreement);

	/** Hosts a staged open house increasing the listing's buyer appeal multiplier. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Brokerage")
	bool HostOpenHouse(
		const FString& PropertyId,
		const FString& StagingTheme,
		int64 StagingBudgetCents,
		FCountyREOpenHouseRecord& OutSession);

	/** Submits a buyer purchase offer with contingencies and earnest money. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Brokerage")
	bool SubmitOffer(
		const FString& PropertyId,
		const FString& BuyerName,
		int64 OfferPriceCents,
		int64 EarnestMoneyCents,
		int32 DownPaymentBps,
		bool bFinancingContingency,
		bool bInspectionContingency,
		int32 ClosingDaysFromNow,
		bool bBuyerFundsVerified,
		FCountyREOfferRecord& OutOffer);

	/** Submits a counteroffer revising price, seller credit, or closing window. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Brokerage")
	bool CounterOffer(
		const FString& OfferId,
		bool bFromSeller,
		int64 CounterPriceCents,
		int64 SellerCreditCents,
		int32 NewClosingTargetDay,
		const FString& Notes);

	/** Accepts an active offer, freezes listing agreement price/commission, and opens escrow. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Brokerage")
	bool AcceptOfferAndOpenEscrow(const FString& OfferId, FCountyREEscrowAccount& OutEscrow);

	/** Cancels an active offer or escrow, refunding earnest money when permitted. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Brokerage")
	bool CancelOfferOrEscrow(const FString& OfferId, const FString& Reason, int64& OutRefundedEarnestCents);

	/** Runs title search, surfacing any seeded or municipal/tax/mechanic liens. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Brokerage")
	bool RunTitleSearch(const FString& EscrowId, TArray<FCountyRETitleLienRecord>& OutLiens);

	/** Pays off and clears a title lien discovered during escrow. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Brokerage")
	bool ClearTitleLien(const FString& EscrowId, const FString& LienId, bool bUseSellerProceedsAtClose = false);

	/** Generates a physical inspection report assessing habitability and defect costs. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Brokerage")
	bool RunPropertyInspection(const FString& EscrowId, const FString& InspectorName, FCountyREInspectionReport& OutReport);

	/** Resolves an inspection defect item before closing. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Brokerage")
	bool ResolveInspectionItem(const FString& EscrowId, const FString& ItemId);

	/** Verifies title/inspection/funds readiness and marks escrow ClearToClose. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Brokerage")
	bool MarkEscrowClearToClose(const FString& EscrowId, FString& OutBlockingReason);

	/**
	 * Executes final closing settlement in exact integer cents: prorated taxes, commission split
	 * paid exactly once, transfer tax, lien payoffs, earnest money credit, and deed transfer
	 * preserving any active lease and tenant access key token.
	 */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Brokerage")
	bool CloseEscrowAndTransferDeed(const FString& EscrowId, FCountyREClosingSettlement& OutSettlement);

	/** Helper for exact prorated tax calculation in integer cents (no float drift). */
	UFUNCTION(BlueprintPure, Category="RealEstate|Brokerage")
	static void CalculateProratedPropertyTaxCents(
		int64 AnnualTaxCents,
		int32 DayOfTaxYear,
		int32 DaysInYear,
		int64& OutSellerShareCents,
		int64& OutBuyerShareCents);

	// ---- Landlord & Property Management Engine (BUS-05) ----

	/** Submits and scores a rental applicant strictly on game affordability, credit, and references. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Landlord")
	bool SubmitTenantApplicant(
		const FString& PropertyId,
		const FString& FullName,
		int32 CreditScore,
		int64 MonthlyGrossIncomeCents,
		float ReferenceScore,
		int32 EmploymentMonths,
		bool bHasPet,
		int32 PetCount,
		bool bSmoker,
		FCountyTenantApplicant& OutApplicant);

	/** Approves or rejects a screened tenant applicant. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Landlord")
	bool ReviewTenantApplicant(const FString& ApplicantId, bool bApprove, const FString& Notes);

	/** Signs a lease with an approved applicant, collects security deposit into escrow, issues access token. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Landlord")
	bool SignLease(
		const FString& ApplicantId,
		int64 MonthlyRentCents,
		int64 SecurityDepositCents,
		int64 PetDepositCents,
		int32 TermDays,
		FCountyLeaseRecord& OutLease);

	/** Posts monthly rent billing idempotently (same month cannot be billed twice). */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Landlord")
	bool PostMonthlyRentBill(const FString& LeaseId, int32 BillingMonthIndex, FCountyTenantPaymentEntry& OutEntry);

	/** Records tenant rent payment, honoring 7-day grace period before assessing late fees. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Landlord")
	bool CollectRentPayment(const FString& LeaseId, int32 BillingMonthIndex, int64 PaymentAmountCents, int32 PaidDay);

	/** Evaluates overdue rent invoices past grace period and assesses late fee exactly once. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Landlord")
	int32 ProcessOverdueRentLateFees();

	/** Files a tenant maintenance work order reducing habitability/satisfaction until completed. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Landlord")
	bool OpenMaintenanceTicket(
		const FString& PropertyId,
		ECountyREMaintenanceCategory Category,
		ECountyREMaintenancePriority Priority,
		const FString& Title,
		const FString& Description,
		FCountyREMaintenanceTicket& OutTicket);

	/** Completes a maintenance ticket, charges parts/labor, and restores tenant satisfaction & habitability. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Landlord")
	bool CompleteMaintenanceTicket(const FString& TicketId, const FString& TechnicianName);

	/** Conducts an annual compliance/habitability inspection on an active lease. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Landlord")
	bool PerformAnnualLeaseInspection(const FString& LeaseId, int32& OutScore, FString& OutNotes);

	/** Offers a lease renewal strictly enforcing the rent-increase cap (in bps). */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Landlord")
	bool OfferLeaseRenewal(const FString& LeaseId, int64 ProposedMonthlyRentCents, int32 ExtensionDays);

	/** Tenant accepts pending lease renewal offer. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Landlord")
	bool AcceptLeaseRenewal(const FString& LeaseId, int32 ExtensionDays);

	/** Step 1 of lawful eviction workflow: issues formal Notice to Cure with cure period. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Landlord")
	bool IssueNoticeToCure(const FString& LeaseId, const FString& Reason, int32 CureDays = 7);

	/** Step 2: escalates uncured notice to formal Notice to Quit. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Landlord")
	bool IssueNoticeToQuit(const FString& LeaseId, int32 QuitWindowDays = 14);

	/** Step 3: files court eviction notice after Notice to Quit window expires (no instant eviction). */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Landlord")
	bool FileEvictionNotice(const FString& LeaseId);

	/** Closes lease, archives belongings, and returns security deposit less validated repair deductions. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Landlord")
	bool CloseLeaseAndSettleDeposit(
		const FString& LeaseId,
		int64 ValidatedRepairDeductionsCents,
		int32 BelongingsCount,
		int64& OutRefundedDepositCents);

	/** Computes renovation ROI, equity lift, rent boost, payback horizon, and energy boost. */
	UFUNCTION(BlueprintPure, Category="RealEstate|Renovation")
	FCountyRERenovationProject CalculateRenovationROI(
		const FString& PropertyId,
		ECountyRERenovationType RenovationType) const;

	/** Starts and funds a renovation project on a property. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Renovation")
	bool StartRenovationProject(
		const FString& PropertyId,
		ECountyRERenovationType RenovationType,
		FCountyRERenovationProject& OutProject);

	/** Advances active renovation schedules and applies finished value/rent/condition upgrades. */
	UFUNCTION(BlueprintCallable, Category="RealEstate|Renovation")
	int32 TickRenovationProjects(int32 DaysElapsed = 1);

	// ---- Queries & Snapshot ----

	UFUNCTION(BlueprintPure, Category="RealEstate")
	bool FindListing(const FString& PropertyId, FCountyListingRecord& OutListing) const;

	UFUNCTION(BlueprintPure, Category="RealEstate")
	bool FindLease(const FString& LeaseId, FCountyLeaseRecord& OutLease) const;

	UFUNCTION(BlueprintPure, Category="RealEstate")
	bool FindEscrow(const FString& EscrowId, FCountyREEscrowAccount& OutEscrow) const;

	UFUNCTION(BlueprintPure, Category="RealEstate")
	TArray<FCountyListingRecord> GetListingsByDistrict(ECountyREDistrict District) const;

	UFUNCTION(BlueprintPure, Category="RealEstate")
	int32 GetListingCount() const { return Listings.Num(); }

	UFUNCTION(BlueprintPure, Category="RealEstate")
	int32 GetActiveLeaseCount() const;

	UFUNCTION(BlueprintPure, Category="RealEstate")
	int32 GetOpenMaintenanceCount() const;

	UFUNCTION(BlueprintPure, Category="RealEstate")
	int32 GetCurrentDay() const { return CurrentDay; }

	UFUNCTION(BlueprintPure, Category="RealEstate")
	ECountyRERole GetActiveRole() const { return ActiveRole; }

	UFUNCTION(BlueprintPure, Category="RealEstate")
	int64 GetLifetimeCommissionCents() const { return LifetimeCommissionCents; }

	UFUNCTION(BlueprintPure, Category="RealEstate")
	int64 GetLifetimeRentCollectedCents() const { return LifetimeRentCollectedCents; }

	UFUNCTION(BlueprintPure, Category="RealEstate")
	int32 GetTotalClosings() const { return TotalClosings; }

	UFUNCTION(BlueprintPure, Category="RealEstate")
	FCountyRESnapshot CaptureSnapshot() const;

	UFUNCTION(BlueprintCallable, Category="RealEstate")
	void RestoreSnapshot(const FCountyRESnapshot& Snapshot);

	UFUNCTION(BlueprintPure, Category="RealEstate")
	static FString DistrictToLabel(ECountyREDistrict District);

	UFUNCTION(BlueprintPure, Category="RealEstate")
	static FString PropertyTypeToLabel(ECountyREPropertyType PropertyType);

	UFUNCTION(BlueprintPure, Category="RealEstate")
	static FString ZoningToLabel(ECountyREZoning Zoning);

	UFUNCTION(BlueprintPure, Category="RealEstate")
	static FString ConditionToLabel(ECountyRECondition Condition);

	UFUNCTION(BlueprintPure, Category="RealEstate")
	static FString RenovationTypeToLabel(ECountyRERenovationType Type);

	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool Interact_Implementation(AActor* Interactor) override;

	static constexpr int32 DefaultGracePeriodDays = 7;
	static constexpr int32 MinApplicantCreditScore = 580;
	static constexpr float MinIncomeToRentRatio = 2.5f;
	static constexpr int32 DefaultMaxCommissionBps = 1000;
	static constexpr int32 DefaultRenewalCapBps = 500;
	static constexpr int32 DaysInTaxYear = 365;

private:
	FString MakeNextId(const FString& Prefix);
	void SeedCountyCatalog();
	void SeedComparableSales();
	void SeedStarterTenancy();
	void RebuildVisualModules();
	void RefreshSignText();
	void GetPlayerStatMultipliers(float& OutCharmMult, float& OutIntelMult, float& OutDexMult) const;
	bool TryDebit(int64 AmountCents, const FString& Reason) const;
	void CreditRevenue(int64 AmountCents, const FString& Reason) const;
	static int64 ConditionMultiplierBps(ECountyRECondition Condition);
	static ECountyRECondition StepConditionUp(ECountyRECondition Condition);
	static int32 CalculateScreeningScore(const FCountyTenantApplicant& Applicant, int64 MonthlyRentCents);
	static void GetMaintenanceBaseCosts(
		ECountyREMaintenanceCategory Category,
		ECountyREMaintenancePriority Priority,
		int64& OutPartsCents,
		int64& OutLaborCents,
		bool& OutHabitabilityCritical,
		float& OutSatImpact);

	FCountyListingRecord* FindListingMutable(const FString& PropertyId);
	FCountyListingAgreement* FindAgreementForPropertyMutable(const FString& PropertyId);
	FCountyREOfferRecord* FindOfferMutable(const FString& OfferId);
	FCountyREEscrowAccount* FindEscrowMutable(const FString& EscrowId);
	FCountyTenantApplicant* FindApplicantMutable(const FString& ApplicantId);
	FCountyLeaseRecord* FindLeaseMutable(const FString& LeaseId);
	FCountyREMaintenanceTicket* FindTicketMutable(const FString& TicketId);

	UPROPERTY(VisibleAnywhere, Category="RealEstate")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category="RealEstate")
	TObjectPtr<UBoxComponent> InteractVolume;

	UPROPERTY(VisibleAnywhere, Category="RealEstate")
	TObjectPtr<UTextRenderComponent> SignText;

	UPROPERTY(VisibleAnywhere, Category="RealEstate")
	TObjectPtr<UTextRenderComponent> StatusSignText;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> DynamicParts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> DynamicLights;

	UPROPERTY(EditAnywhere, Category="RealEstate")
	int32 CurrentDay = 1;

	UPROPERTY(EditAnywhere, Category="RealEstate")
	ECountyRERole ActiveRole = ECountyRERole::Broker;

	UPROPERTY(VisibleAnywhere, Category="RealEstate")
	int32 NextSequenceId = 100;

	UPROPERTY(VisibleAnywhere, Category="RealEstate")
	int64 LifetimeCommissionCents = 0;

	UPROPERTY(VisibleAnywhere, Category="RealEstate")
	int64 LifetimeRentCollectedCents = 0;

	UPROPERTY(VisibleAnywhere, Category="RealEstate")
	int64 LifetimeMaintenanceSpentCents = 0;

	UPROPERTY(VisibleAnywhere, Category="RealEstate")
	int64 LifetimeRenovationSpentCents = 0;

	UPROPERTY(VisibleAnywhere, Category="RealEstate")
	int32 TotalClosings = 0;

	UPROPERTY(VisibleAnywhere, Category="RealEstate")
	int32 TotalEvictions = 0;

	UPROPERTY(VisibleAnywhere, Category="RealEstate")
	int32 TotalMaintenanceCompleted = 0;

	UPROPERTY(EditAnywhere, Category="RealEstate")
	TArray<FCountyListingRecord> Listings;

	UPROPERTY(EditAnywhere, Category="RealEstate")
	TArray<FCountyREComparableSale> ComparableSales;

	UPROPERTY(VisibleAnywhere, Category="RealEstate")
	TArray<FCountyREAppraisalReport> AppraisalReports;

	UPROPERTY(VisibleAnywhere, Category="RealEstate")
	TArray<FCountyListingAgreement> ListingAgreements;

	UPROPERTY(VisibleAnywhere, Category="RealEstate")
	TArray<FCountyREOpenHouseRecord> OpenHouses;

	UPROPERTY(VisibleAnywhere, Category="RealEstate")
	TArray<FCountyREOfferRecord> Offers;

	UPROPERTY(VisibleAnywhere, Category="RealEstate")
	TArray<FCountyREEscrowAccount> Escrows;

	UPROPERTY(VisibleAnywhere, Category="RealEstate")
	TArray<FCountyREClosingSettlement> Settlements;

	UPROPERTY(VisibleAnywhere, Category="RealEstate")
	TArray<FCountyTenantApplicant> Applicants;

	UPROPERTY(VisibleAnywhere, Category="RealEstate")
	TArray<FCountyLeaseRecord> Leases;

	UPROPERTY(VisibleAnywhere, Category="RealEstate")
	TArray<FCountyREMaintenanceTicket> MaintenanceTickets;

	UPROPERTY(VisibleAnywhere, Category="RealEstate")
	TArray<FCountyRERenovationProject> Renovations;

	UPROPERTY(VisibleAnywhere, Category="RealEstate")
	TArray<FString> ProcessedIdempotencyKeys;
};
