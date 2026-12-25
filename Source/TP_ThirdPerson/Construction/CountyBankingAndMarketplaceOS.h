// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CountyBankingAndMarketplaceOS.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogCountyBankMarketOS, Log, All);

// ============================================================================
// BANKING, CREDIT, LOANS & INSURANCE ENUMS
// ============================================================================

UENUM(BlueprintType)
enum class ECountyBankOSAccountType : uint8
{
	Checking UMETA(DisplayName = "Checking"),
	Savings UMETA(DisplayName = "Savings"),
	BusinessOperating UMETA(DisplayName = "Business Operating"),
	PayrollEscrow UMETA(DisplayName = "Payroll Escrow"),
	TaxReserve UMETA(DisplayName = "Tax Reserve"),
	BrokerageCash UMETA(DisplayName = "Brokerage Cash"),
	OrderEscrow UMETA(DisplayName = "Order Escrow"),
	CountyTreasury UMETA(DisplayName = "County Treasury")
};

UENUM(BlueprintType)
enum class ECountyBankOSTransferRail : uint8
{
	Internal UMETA(DisplayName = "Internal"),
	ACH UMETA(DisplayName = "ACH"),
	Wire UMETA(DisplayName = "Wire"),
	Interest UMETA(DisplayName = "Interest"),
	Fee UMETA(DisplayName = "Fee"),
	LoanDisbursement UMETA(DisplayName = "Loan Disbursement"),
	LoanPayment UMETA(DisplayName = "Loan Payment"),
	InsurancePremium UMETA(DisplayName = "Insurance Premium"),
	InsurancePayout UMETA(DisplayName = "Insurance Payout"),
	MarketEscrow UMETA(DisplayName = "Market Escrow"),
	MarketSettlement UMETA(DisplayName = "Market Settlement"),
	TaxSettlement UMETA(DisplayName = "Tax Settlement"),
	StockTrade UMETA(DisplayName = "Stock Trade"),
	Dividend UMETA(DisplayName = "Dividend")
};

UENUM(BlueprintType)
enum class ECountyBankOSCreditTier : uint8
{
	Poor UMETA(DisplayName = "Poor (300-579)"),
	Fair UMETA(DisplayName = "Fair (580-669)"),
	Good UMETA(DisplayName = "Good (670-739)"),
	VeryGood UMETA(DisplayName = "Very Good (740-799)"),
	Excellent UMETA(DisplayName = "Excellent (800-850)")
};

UENUM(BlueprintType)
enum class ECountyBankOSLoanType : uint8
{
	Personal UMETA(DisplayName = "Personal Loan"),
	Auto UMETA(DisplayName = "Auto Loan"),
	BusinessSBA UMETA(DisplayName = "Business SBA Loan"),
	CommercialMortgage UMETA(DisplayName = "Commercial Mortgage")
};

UENUM(BlueprintType)
enum class ECountyBankOSLoanStatus : uint8
{
	Active UMETA(DisplayName = "Active"),
	Delinquent30 UMETA(DisplayName = "Delinquent 30 DPD"),
	Delinquent60 UMETA(DisplayName = "Delinquent 60 DPD"),
	Delinquent90 UMETA(DisplayName = "Delinquent 90+ DPD"),
	DefaultedCollections UMETA(DisplayName = "Defaulted / Collections"),
	PaidOff UMETA(DisplayName = "Paid Off")
};

UENUM(BlueprintType)
enum class ECountyInsuranceType : uint8
{
	Auto UMETA(DisplayName = "Auto"),
	Property UMETA(DisplayName = "Property"),
	Health UMETA(DisplayName = "Health"),
	BusinessLiability UMETA(DisplayName = "Business Liability"),
	Cargo UMETA(DisplayName = "Cargo")
};

UENUM(BlueprintType)
enum class ECountyInsuranceClaimStatus : uint8
{
	Submitted UMETA(DisplayName = "Submitted"),
	UnderReview UMETA(DisplayName = "Under Review"),
	Approved UMETA(DisplayName = "Approved"),
	Denied UMETA(DisplayName = "Denied"),
	Paid UMETA(DisplayName = "Paid")
};

// ============================================================================
// STOCK EXCHANGE ENUMS
// ============================================================================

UENUM(BlueprintType)
enum class ECountyStockSector : uint8
{
	Automotive UMETA(DisplayName = "Automotive"),
	Agriculture UMETA(DisplayName = "Agriculture"),
	Hospitality UMETA(DisplayName = "Hospitality"),
	Dining UMETA(DisplayName = "Dining"),
	Energy UMETA(DisplayName = "Energy"),
	Construction UMETA(DisplayName = "Construction"),
	RealEstate UMETA(DisplayName = "Real Estate"),
	Financials UMETA(DisplayName = "Financials"),
	Utilities UMETA(DisplayName = "Utilities"),
	Logistics UMETA(DisplayName = "Logistics"),
	Entertainment UMETA(DisplayName = "Entertainment"),
	Healthcare UMETA(DisplayName = "Healthcare"),
	Manufacturing UMETA(DisplayName = "Manufacturing"),
	Retail UMETA(DisplayName = "Retail"),
	Materials UMETA(DisplayName = "Materials"),
	Commodities UMETA(DisplayName = "Commodities")
};

UENUM(BlueprintType)
enum class ECountyStockOrderSide : uint8
{
	Buy UMETA(DisplayName = "Buy"),
	Sell UMETA(DisplayName = "Sell")
};

UENUM(BlueprintType)
enum class ECountyStockOrderType : uint8
{
	Market UMETA(DisplayName = "Market"),
	Limit UMETA(DisplayName = "Limit")
};

UENUM(BlueprintType)
enum class ECountyStockOrderStatus : uint8
{
	Open UMETA(DisplayName = "Open"),
	Filled UMETA(DisplayName = "Filled"),
	Cancelled UMETA(DisplayName = "Cancelled"),
	Rejected UMETA(DisplayName = "Rejected")
};

// ============================================================================
// B2B MARKETPLACE & OS APP ENUMS
// ============================================================================

UENUM(BlueprintType)
enum class ECountyMarketOSCategory : uint8
{
	Automotive UMETA(DisplayName = "Automotive"),
	Produce UMETA(DisplayName = "Produce"),
	KitchenDining UMETA(DisplayName = "Kitchen & Dining"),
	HardwareTools UMETA(DisplayName = "Hardware & Tools"),
	Electronics UMETA(DisplayName = "Electronics"),
	Medical UMETA(DisplayName = "Medical"),
	FuelEnergy UMETA(DisplayName = "Fuel & Energy"),
	Hospitality UMETA(DisplayName = "Hospitality"),
	Packaging UMETA(DisplayName = "Packaging"),
	OfficeCivic UMETA(DisplayName = "Office & Civic")
};

UENUM(BlueprintType)
enum class ECountyMarketOSOrderState : uint8
{
	Draft UMETA(DisplayName = "Draft"),
	Offered UMETA(DisplayName = "Offered"),
	Accepted UMETA(DisplayName = "Accepted"),
	Escrowed UMETA(DisplayName = "Escrowed"),
	InTransit UMETA(DisplayName = "In Transit"),
	PartiallyDelivered UMETA(DisplayName = "Partially Delivered"),
	Delivered UMETA(DisplayName = "Delivered"),
	Settled UMETA(DisplayName = "Settled"),
	Cancelled UMETA(DisplayName = "Cancelled"),
	Disputed UMETA(DisplayName = "Disputed"),
	Expired UMETA(DisplayName = "Expired")
};

UENUM(BlueprintType)
enum class ECountyMarketOSMessageChannel : uint8
{
	SMS UMETA(DisplayName = "SMS"),
	Email UMETA(DisplayName = "Email"),
	BankAlert UMETA(DisplayName = "Bank Alert"),
	MarketNotice UMETA(DisplayName = "Marketplace Notice"),
	DispatchNotice UMETA(DisplayName = "Dispatch Notice")
};

UENUM(BlueprintType)
enum class ECountyMarketOSCalendarCategory : uint8
{
	General UMETA(DisplayName = "General"),
	LoanPayment UMETA(DisplayName = "Loan Payment"),
	InsuranceRenewal UMETA(DisplayName = "Insurance Renewal"),
	DeliveryWindow UMETA(DisplayName = "Delivery Window"),
	TaxDeadline UMETA(DisplayName = "Tax Deadline"),
	Meeting UMETA(DisplayName = "Meeting")
};

// ============================================================================
// BANKING, CREDIT, LOAN & INSURANCE STRUCTS (STRICT INTEGER CENTS)
// ============================================================================

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyBankOSAccount
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	FString AccountId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	FString OwnerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	FString Label;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	ECountyBankOSAccountType AccountType = ECountyBankOSAccountType::Checking;

	/** Exact balance in integer EC cents. Never floating-point! */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int64 BalanceCents = 0;

	/** Reserved / held balance (e.g. open limit orders or escrow holds). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int64 HeldCents = 0;

	/** Annual percentage yield in basis points (e.g., 425 = 4.25% APY). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 ApyBasisPoints = 0;

	/** Daily outgoing transfer cap in cents (0 = unlimited for system accounts). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int64 DailyTransferLimitCents = 5000000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int64 SentTodayCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 OpenedGameDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	bool bFrozen = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	bool bClosed = false;

	int64 GetAvailableCents() const { return BalanceCents - HeldCents; }
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyBankOSLedgerLine
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	FString AccountId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int64 DebitCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int64 CreditCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	FString Memo;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyBankOSTransferReceipt
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	bool bSuccess = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	bool bWasDuplicateIdempotentHit = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	FString TransactionId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	FString IdempotencyKey;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	FString FromAccountId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	FString ToAccountId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	ECountyBankOSTransferRail Rail = ECountyBankOSTransferRail::Internal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int64 PrincipalCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int64 FeeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int64 FromBalanceAfterCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int64 ToBalanceAfterCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 GameDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	FString Memo;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	FString ErrorMessage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	bool bReversed = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	TArray<FCountyBankOSLedgerLine> LedgerLines;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyBankOSCreditProfile
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	FString OwnerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 Score = 680;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	ECountyBankOSCreditTier Tier = ECountyBankOSCreditTier::Good;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int64 RevolvingBalanceCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int64 RevolvingLimitCents = 1000000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 OnTimePayments = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 LatePayments = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 MissedPayments = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 OldestAccountAgeDays = 180;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 HardInquiriesLastYear = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 DistinctAccountTypes = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 BankruptcyCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 LastBankruptcyGameDay = -1;

	/** Sub-component breakdown for UI display. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	float UtilizationRatio = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 PaymentHistoryPoints = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 UtilizationPoints = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 AgePoints = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 InquiryPoints = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 MixAndPenaltyPoints = 0;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyBankOSAmortizationRow
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 InstallmentNumber = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 DueGameDay = 30;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int64 PaymentCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int64 PrincipalCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int64 InterestCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int64 RemainingPrincipalCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	bool bPaid = false;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyBankOSLoan
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	FString LoanId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	FString BorrowerOwnerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	FString LinkedAccountId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	ECountyBankOSLoanType LoanType = ECountyBankOSLoanType::Personal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	ECountyBankOSLoanStatus Status = ECountyBankOSLoanStatus::Active;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int64 OriginalPrincipalCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int64 RemainingPrincipalCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int64 AccruedFeesCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 AprBasisPoints = 650;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 TermMonths = 12;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int64 MonthlyPaymentCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 OriginatedGameDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 NextDueGameDay = 31;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 DaysPastDue = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	int32 MissedInstallments = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	bool bAutopayEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	bool bCollectionsWarningIssued = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	FString CollateralDescription;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyBankOS")
	TArray<FCountyBankOSAmortizationRow> Schedule;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyInsurancePolicy
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	FString PolicyId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	FString OwnerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	FString PaymentAccountId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	ECountyInsuranceType PolicyType = ECountyInsuranceType::Auto;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	int64 CoverageLimitCents = 5000000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	int64 DeductibleCents = 50000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	int64 BaseMonthlyPremiumCents = 15000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	int64 CurrentMonthlyPremiumCents = 15000;

	/** Risk score multiplier in basis points (10000 = 1.00x). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	int32 RiskFactorBps = 10000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	int32 NextBillingGameDay = 31;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	int32 ClaimsFiled = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	int64 TotalPaidOutCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	bool bActive = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	FString CoveredAssetRef;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyInsuranceClaim
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	FString ClaimId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	FString PolicyId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	FString OwnerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	FString IncidentCode;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	FString EvidenceSummary;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	int64 ClaimedLossCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	int64 DeductibleAppliedCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	int64 ApprovedPayoutCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	int32 FiledGameDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	ECountyInsuranceClaimStatus Status = ECountyInsuranceClaimStatus::Submitted;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyInsurance")
	FString AdjusterNotes;
};

// ============================================================================
// STOCK & COMMODITY EXCHANGE STRUCTS
// ============================================================================

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyStockBar
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int32 GameDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 OpenCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 HighCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 LowCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 CloseCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 Volume = 0;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyStockListing
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	FName Ticker;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	FString CompanyName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	ECountyStockSector Sector = ECountyStockSector::Automotive;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 LastPriceCents = 10000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 PreviousCloseCents = 10000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 DayBasePriceCents = 10000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 SharesOutstanding = 1000000;

	/** Annualized drift mu (e.g., 0.06 = +6%/yr). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	float AnnualDrift = 0.05f;

	/** Annualized volatility sigma (e.g., 0.22 = 22%/yr). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	float AnnualVolatility = 0.20f;

	/** Annual dividend yield in basis points (e.g., 300 = 3.00%/yr paid quarterly). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int32 AnnualDividendYieldBps = 200;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int32 LastDividendGameDay = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	bool bTradingHalted = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	bool bIsCommodity = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	TArray<FCountyStockBar> History;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyStockOrder
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	FString OrderId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	FString OwnerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	FString CashAccountId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	FName Ticker;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	ECountyStockOrderSide Side = ECountyStockOrderSide::Buy;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	ECountyStockOrderType OrderType = ECountyStockOrderType::Market;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	ECountyStockOrderStatus Status = ECountyStockOrderStatus::Open;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 Quantity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 LimitPriceCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 ExecutedPriceCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 CommissionCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 ReservedCashCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int32 SubmittedGameDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int32 ExecutedGameDay = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	FString StatusReason;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyStockPosition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	FString OwnerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	FName Ticker;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 Shares = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 TotalCostBasisCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 RealizedPnLCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 ShortTermGainCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 LongTermGainCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 TotalDividendsCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int32 FirstAcquiredGameDay = 1;

	int64 GetAverageCostCents() const { return Shares > 0 ? TotalCostBasisCents / Shares : 0; }
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyStockPortfolioSummary
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	FString OwnerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 MarketValueCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 CostBasisCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 UnrealizedPnLCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 RealizedPnLCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 ShortTermGainCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 LongTermGainCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyStock")
	int64 TotalDividendsCents = 0;
};

// ============================================================================
// B2B WHOLESALE MARKETPLACE & SMARTPHONE OS APPS
// ============================================================================

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyMarketOSSKU
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FName SkuId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString VendorId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	ECountyMarketOSCategory Category = ECountyMarketOSCategory::HardwareTools;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 UnitCostCents = 1000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 ReferencePriceCents = 1500;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 CurrentPriceCents = 1500;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int32 AvailableStock = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int32 ReservedStock = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int32 ObservedRequestedToday = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int32 ObservedFulfilledToday = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	float EmaDemand = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int32 LeadTimeDays = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int32 QualityTier = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	float UnitWeightKg = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int32 TaxRateBps = 500;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyMarketOSOfferQuote
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString QuoteId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString BuyerOwnerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString VendorId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FName SkuId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int32 Quantity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 BaseUnitPriceCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int32 BulkDiscountBps = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 EffectiveUnitPriceCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 SubtotalCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 TaxCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 FreightCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 TotalEscrowCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int32 DeliveryLeadDays = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int32 ExpiresGameDay = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	bool bIsRfpFirmOffer = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	bool bConsumed = false;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyMarketOSOrder
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString OrderId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString QuoteId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString BuyerOwnerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString BuyerAccountId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString VendorId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString SellerAccountId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FName SkuId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	ECountyMarketOSOrderState State = ECountyMarketOSOrderState::Draft;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int32 QuantityOrdered = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int32 QuantityDelivered = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 SubtotalCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 TaxCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 FreightCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 EscrowedCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 SettledToSellerCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 SettledTaxCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 CarryingCostTotalCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int32 CreatedGameDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int32 ExpectedDeliveryDay = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	bool bReviewSubmitted = false;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyMarketOSReview
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString ReviewId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString OrderId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString ReviewerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString TargetPartyId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int32 Stars = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString Comment;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int32 GameDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	bool bVerifiedOrder = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	float EffectiveWeight = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	bool bFlaggedSpam = false;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyMarketOSContact
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString ContactId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString RoleOrCompany;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString PhoneNumber;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString EmailAddress;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	bool bFavorite = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	bool bBlocked = false;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyMarketOSMessage
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString MessageId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString ThreadId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	ECountyMarketOSMessageChannel Channel = ECountyMarketOSMessageChannel::SMS;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString SenderId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString RecipientId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString Subject;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString Body;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int32 GameDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int32 MinuteOfDay = 540;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	bool bRead = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	bool bArchived = false;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyMarketOSCalendarEvent
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString EventId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString Notes;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	ECountyMarketOSCalendarCategory Category = ECountyMarketOSCalendarCategory::General;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int32 GameDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int32 MinuteOfDay = 540;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int32 RecurrenceDays = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	bool bDismissed = false;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyMarketOSTaxQuarterSummary
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	FString OwnerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int32 TaxYear = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int32 Quarter = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 GrossRevenueCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 DeductibleExpensesCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 PayrollExpenseCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 ShortTermCapitalGainsCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 LongTermCapitalGainsCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 SalesTaxCollectedCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 NetOperatingIncomeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 EstimatedIncomeTaxCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 EstimatedCapGainsTaxCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 EstimatedTotalDueCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyMarketOS")
	int64 SafeHarborInstallmentCents = 0;
};

// ============================================================================
// SUBSYSTEM
// ============================================================================

/**
 * Authoritative Smartphone OS backend uniting Banking/Credit/Loans/Insurance,
 * the 16-ticker County Stock & Commodity Exchange, B2B Wholesale Marketplace
 * with ECON-02 dynamic pricing & ECON-08 escrow settlement, and OS apps
 * (Contacts, SMS/Email threads, Calendar reminders, Tax estimator).
 * All monetary amounts use strict integer EC cents (int64).
 */
UCLASS()
class TP_THIRDPERSON_API UCountyBankingAndMarketplaceOSSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Deterministic setup helper so headless automation tests can bootstrap cleanly. */
	UFUNCTION(BlueprintCallable, Category = "CountyBankOS")
	void ResetAndSeedWorld(int32 Seed = 20261225);

	UFUNCTION(BlueprintPure, Category = "CountyBankOS")
	int32 GetCurrentGameDay() const { return CurrentGameDay; }

	UFUNCTION(BlueprintCallable, Category = "CountyBankOS")
	void AdvanceGameDays(int32 NumDays);

	// ---- BANKING & LEDGER ----

	UFUNCTION(BlueprintCallable, Category = "CountyBankOS|Banking")
	FString OpenAccount(const FString& OwnerId, const FString& Label, ECountyBankOSAccountType AccountType, int64 OpeningDepositCents, int32 ApyBasisPoints = 0);

	UFUNCTION(BlueprintPure, Category = "CountyBankOS|Banking")
	bool GetAccount(const FString& AccountId, FCountyBankOSAccount& OutAccount) const;

	UFUNCTION(BlueprintPure, Category = "CountyBankOS|Banking")
	int64 GetAccountBalanceCents(const FString& AccountId) const;

	UFUNCTION(BlueprintCallable, Category = "CountyBankOS|Banking")
	bool SetAccountFrozen(const FString& AccountId, bool bFrozen);

	UFUNCTION(BlueprintCallable, Category = "CountyBankOS|Banking")
	bool CloseAccount(const FString& AccountId, const FString& SweepToAccountId);

	UFUNCTION(BlueprintCallable, Category = "CountyBankOS|Banking")
	TArray<FCountyBankOSAccount> GetAccountsForOwner(const FString& OwnerId) const;

	UFUNCTION(BlueprintCallable, Category = "CountyBankOS|Banking")
	FCountyBankOSTransferReceipt TransferFunds(
		const FString& FromAccountId,
		const FString& ToAccountId,
		int64 AmountCents,
		ECountyBankOSTransferRail Rail,
		const FString& IdempotencyKey,
		const FString& Memo);

	UFUNCTION(BlueprintCallable, Category = "CountyBankOS|Banking")
	FCountyBankOSTransferReceipt ReverseTransfer(const FString& TransactionId, const FString& Reason);

	UFUNCTION(BlueprintCallable, Category = "CountyBankOS|Banking")
	int64 AccrueSavingsInterestDays(int32 NumDays);

	UFUNCTION(BlueprintPure, Category = "CountyBankOS|Banking")
	bool VerifyAllLedgerEntriesBalanced() const;

	UFUNCTION(BlueprintPure, Category = "CountyBankOS|Banking")
	int32 GetLedgerReceiptCount() const { return TransferHistory.Num(); }

	UFUNCTION(BlueprintPure, Category = "CountyBankOS|Banking")
	FString GetTreasuryAccountId() const { return TreasuryAccountId; }

	UFUNCTION(BlueprintPure, Category = "CountyBankOS|Banking")
	FString GetEscrowAccountId() const { return EscrowAccountId; }

	// ---- CREDIT SCORE ----

	UFUNCTION(BlueprintCallable, Category = "CountyBankOS|Credit")
	FCountyBankOSCreditProfile EvaluateCreditScore(const FString& OwnerId);

	UFUNCTION(BlueprintCallable, Category = "CountyBankOS|Credit")
	int32 RecordHardInquiry(const FString& OwnerId, const FString& Reason);

	UFUNCTION(BlueprintCallable, Category = "CountyBankOS|Credit")
	void RecordBankruptcy(const FString& OwnerId);

	UFUNCTION(BlueprintCallable, Category = "CountyBankOS|Credit")
	void UpdateRevolvingUsage(const FString& OwnerId, int64 BalanceCents, int64 LimitCents);

	UFUNCTION(BlueprintPure, Category = "CountyBankOS|Credit")
	static ECountyBankOSCreditTier ClassifyCreditTier(int32 Score);

	// ---- LOANS & MORTGAGES ----

	UFUNCTION(BlueprintCallable, Category = "CountyBankOS|Loans")
	static int64 ComputeMonthlyInstallmentCents(int64 PrincipalCents, int32 AprBasisPoints, int32 TermMonths);

	UFUNCTION(BlueprintCallable, Category = "CountyBankOS|Loans")
	static TArray<FCountyBankOSAmortizationRow> BuildAmortizationSchedule(int64 PrincipalCents, int32 AprBasisPoints, int32 TermMonths, int32 StartGameDay);

	UFUNCTION(BlueprintCallable, Category = "CountyBankOS|Loans")
	FString OriginateLoan(
		const FString& BorrowerOwnerId,
		const FString& LinkedAccountId,
		ECountyBankOSLoanType LoanType,
		int64 PrincipalCents,
		int32 TermMonths,
		const FString& CollateralDescription,
		FString& OutError);

	UFUNCTION(BlueprintPure, Category = "CountyBankOS|Loans")
	bool GetLoan(const FString& LoanId, FCountyBankOSLoan& OutLoan) const;

	UFUNCTION(BlueprintCallable, Category = "CountyBankOS|Loans")
	bool MakeLoanPayment(const FString& LoanId, int64 PaymentCents, const FString& IdempotencyKey, FString& OutError);

	UFUNCTION(BlueprintCallable, Category = "CountyBankOS|Loans")
	void ProcessDailyLoanMaintenance();

	// ---- INSURANCE ----

	UFUNCTION(BlueprintCallable, Category = "CountyInsurance")
	FString IssueInsurancePolicy(
		const FString& OwnerId,
		const FString& PaymentAccountId,
		ECountyInsuranceType PolicyType,
		int64 CoverageLimitCents,
		int64 DeductibleCents,
		const FString& CoveredAssetRef);

	UFUNCTION(BlueprintPure, Category = "CountyInsurance")
	bool GetInsurancePolicy(const FString& PolicyId, FCountyInsurancePolicy& OutPolicy) const;

	UFUNCTION(BlueprintCallable, Category = "CountyInsurance")
	FString FileInsuranceClaim(
		const FString& PolicyId,
		const FString& IncidentCode,
		int64 ClaimedLossCents,
		const FString& EvidenceSummary,
		FString& OutError);

	UFUNCTION(BlueprintCallable, Category = "CountyInsurance")
	bool AdjudicateInsuranceClaim(
		const FString& ClaimId,
		bool bApprove,
		int64 VerifiedLossCents,
		const FString& AdjusterNotes,
		int64& OutPayoutCents);

	UFUNCTION(BlueprintCallable, Category = "CountyInsurance")
	void ProcessDailyInsuranceBilling();

	UFUNCTION(BlueprintPure, Category = "CountyInsurance")
	bool GetInsuranceClaim(const FString& ClaimId, FCountyInsuranceClaim& OutClaim) const;

	// ---- STOCK & COMMODITY EXCHANGE ----

	UFUNCTION(BlueprintPure, Category = "CountyStock")
	TArray<FCountyStockListing> GetAllStockListings() const;

	UFUNCTION(BlueprintPure, Category = "CountyStock")
	bool GetStockListing(FName Ticker, FCountyStockListing& OutListing) const;

	UFUNCTION(BlueprintPure, Category = "CountyStock")
	float GetEC16IndexValue() const;

	UFUNCTION(BlueprintCallable, Category = "CountyStock")
	void StepExchangeMarketDay();

	UFUNCTION(BlueprintCallable, Category = "CountyStock")
	FString PlaceStockOrder(
		const FString& OwnerId,
		const FString& CashAccountId,
		FName Ticker,
		ECountyStockOrderSide Side,
		ECountyStockOrderType OrderType,
		int64 Quantity,
		int64 LimitPriceCents,
		FString& OutError);

	UFUNCTION(BlueprintCallable, Category = "CountyStock")
	bool CancelStockOrder(const FString& OrderId);

	UFUNCTION(BlueprintCallable, Category = "CountyStock")
	int64 DeclareAndPayDividends(FName Ticker, int64 DividendPerShareCents);

	UFUNCTION(BlueprintPure, Category = "CountyStock")
	bool GetStockPosition(const FString& OwnerId, FName Ticker, FCountyStockPosition& OutPosition) const;

	UFUNCTION(BlueprintPure, Category = "CountyStock")
	FCountyStockPortfolioSummary GetPortfolioSummary(const FString& OwnerId) const;

	UFUNCTION(BlueprintPure, Category = "CountyStock")
	bool GetStockOrder(const FString& OrderId, FCountyStockOrder& OutOrder) const;

	// ---- B2B WHOLESALE MARKETPLACE ----

	UFUNCTION(BlueprintPure, Category = "CountyMarketOS|Catalog")
	TArray<FCountyMarketOSSKU> GetAllSKUs() const;

	UFUNCTION(BlueprintPure, Category = "CountyMarketOS|Catalog")
	TArray<FCountyMarketOSSKU> SearchSKUs(const FString& Query, bool bFilterCategory, ECountyMarketOSCategory Category) const;

	UFUNCTION(BlueprintPure, Category = "CountyMarketOS|Catalog")
	bool GetSKU(FName SkuId, FCountyMarketOSSKU& OutSku) const;

	/** ECON-02 deterministic bulk discount in basis points (0..1800 = 0..18%). */
	UFUNCTION(BlueprintPure, Category = "CountyMarketOS|Catalog")
	static int32 ComputeBulkDiscountBps(int32 Quantity);

	UFUNCTION(BlueprintCallable, Category = "CountyMarketOS|Catalog")
	void RepriceMarketplaceDaily();

	/** Creates a custom SKU for tests or live vendor onboarding. */
	UFUNCTION(BlueprintCallable, Category = "CountyMarketOS|Catalog")
	void RegisterOrUpdateSKU(const FCountyMarketOSSKU& Sku, const FString& VendorAccountId);

	UFUNCTION(BlueprintCallable, Category = "CountyMarketOS|Orders")
	FCountyMarketOSOfferQuote RequestQuote(
		const FString& BuyerOwnerId,
		FName SkuId,
		int32 Quantity,
		bool bIsRfpFirmOffer,
		int64 OverrideFreightCents,
		FString& OutError);

	UFUNCTION(BlueprintCallable, Category = "CountyMarketOS|Orders")
	FString AcceptQuoteAndEscrow(
		const FString& QuoteId,
		const FString& BuyerAccountId,
		int64 MaxAcceptedDeliveredCents,
		FString& OutError);

	UFUNCTION(BlueprintCallable, Category = "CountyMarketOS|Orders")
	bool DeliverAndSettleOrder(const FString& OrderId, int32 DeliveredQuantity, const FString& IdempotencyKey, FString& OutError);

	UFUNCTION(BlueprintCallable, Category = "CountyMarketOS|Orders")
	bool CancelOrderAndRefundEscrow(const FString& OrderId, const FString& Reason, FString& OutError);

	UFUNCTION(BlueprintPure, Category = "CountyMarketOS|Orders")
	bool GetMarketOrder(const FString& OrderId, FCountyMarketOSOrder& OutOrder) const;

	// ---- REVIEWS & RATINGS ----

	UFUNCTION(BlueprintCallable, Category = "CountyMarketOS|Reviews")
	FString SubmitPartyReview(
		const FString& ReviewerId,
		const FString& TargetPartyId,
		const FString& OrderId,
		int32 Stars,
		const FString& Comment,
		FString& OutError);

	UFUNCTION(BlueprintPure, Category = "CountyMarketOS|Reviews")
	float GetWeightedPartyRating(const FString& TargetPartyId, int32& OutAcceptedReviewCount) const;

	// ---- SMARTPHONE OS APPS (CONTACTS, MESSAGES, CALENDAR, TAX) ----

	UFUNCTION(BlueprintCallable, Category = "CountyMarketOS|OS")
	void UpsertContact(const FCountyMarketOSContact& Contact);

	UFUNCTION(BlueprintPure, Category = "CountyMarketOS|OS")
	TArray<FCountyMarketOSContact> SearchContacts(const FString& Query) const;

	UFUNCTION(BlueprintCallable, Category = "CountyMarketOS|OS")
	FString SendMessage(
		const FString& ThreadId,
		ECountyMarketOSMessageChannel Channel,
		const FString& SenderId,
		const FString& RecipientId,
		const FString& Subject,
		const FString& Body);

	UFUNCTION(BlueprintCallable, Category = "CountyMarketOS|OS")
	int32 MarkThreadRead(const FString& ThreadId, const FString& RecipientId);

	UFUNCTION(BlueprintPure, Category = "CountyMarketOS|OS")
	int32 GetUnreadMessageCount(const FString& RecipientId) const;

	UFUNCTION(BlueprintPure, Category = "CountyMarketOS|OS")
	TArray<FCountyMarketOSMessage> GetThreadMessages(const FString& ThreadId) const;

	UFUNCTION(BlueprintCallable, Category = "CountyMarketOS|OS")
	FString AddCalendarEvent(
		const FString& Title,
		const FString& Notes,
		ECountyMarketOSCalendarCategory Category,
		int32 GameDay,
		int32 MinuteOfDay,
		int32 RecurrenceDays = 0);

	UFUNCTION(BlueprintPure, Category = "CountyMarketOS|OS")
	TArray<FCountyMarketOSCalendarEvent> GetUpcomingCalendarEvents(int32 HorizonDays) const;

	UFUNCTION(BlueprintCallable, Category = "CountyMarketOS|OS")
	void DismissCalendarEvent(const FString& EventId);

	UFUNCTION(BlueprintCallable, Category = "CountyMarketOS|Tax")
	void RecordTaxableEvent(
		const FString& OwnerId,
		int64 GrossRevenueDeltaCents,
		int64 DeductibleExpenseDeltaCents,
		int64 PayrollDeltaCents,
		int64 SalesTaxCollectedDeltaCents);

	UFUNCTION(BlueprintPure, Category = "CountyMarketOS|Tax")
	FCountyMarketOSTaxQuarterSummary EstimateQuarterlyTaxReturn(const FString& OwnerId, int32 TaxYear, int32 Quarter) const;

private:
	void SeedSystemAccounts();
	void SeedStockListings();
	void SeedVendorCatalog();
	void SeedDefaultContacts();

	FString NextId(const FString& Prefix);
	double NextStandardNormal();
	FCountyBankOSTransferReceipt ExecuteTransferInternal(
		const FString& FromAccountId,
		const FString& ToAccountId,
		int64 AmountCents,
		int64 FeeCents,
		ECountyBankOSTransferRail Rail,
		const FString& IdempotencyKey,
		const FString& Memo,
		bool bBypassFrozenCheck);
	void ExecuteStockOrderFill(FCountyStockOrder& Order, int64 FillPriceCents);
	void MatchOpenLimitOrders();
	void PushSystemNotification(const FString& RecipientId, ECountyMarketOSMessageChannel Channel, const FString& Subject, const FString& Body);
	static FString MakePositionKey(const FString& OwnerId, FName Ticker);
	static int64 RoundHalfToEven(double Value);

	int32 CurrentGameDay = 1;
	int64 IdSequence = 1;
	FRandomStream MarketRng;
	bool bHasCachedNormal = false;
	double CachedNormal = 0.0;

	FString TreasuryAccountId;
	FString EscrowAccountId;
	FString BankReserveAccountId;
	FString FeeIncomeAccountId;
	FString InsurancePoolAccountId;

	double EC16BasePriceSum = 1.0;

	// Banking storage
	TMap<FString, FCountyBankOSAccount> Accounts;
	TArray<FCountyBankOSTransferReceipt> TransferHistory;
	TMap<FString, int32> TransferIndexByIdempotency;
	TMap<FString, int32> TransferIndexByTxId;
	TMap<FString, FCountyBankOSCreditProfile> CreditProfiles;
	TMap<FString, FCountyBankOSLoan> Loans;
	TMap<FString, FCountyInsurancePolicy> Policies;
	TMap<FString, FCountyInsuranceClaim> Claims;

	// Exchange storage
	TMap<FName, FCountyStockListing> Listings;
	TMap<FString, FCountyStockOrder> StockOrders;
	TMap<FString, FCountyStockPosition> Positions;

	// Marketplace storage
	TMap<FName, FCountyMarketOSSKU> Catalog;
	TMap<FString, FString> VendorAccounts;
	TMap<FString, FCountyMarketOSOfferQuote> Quotes;
	TMap<FString, FCountyMarketOSOrder> MarketOrders;
	TMap<FString, int32> MarketSettleReceipts;
	TArray<FCountyMarketOSReview> Reviews;

	// Smartphone OS Apps storage
	TMap<FString, FCountyMarketOSContact> Contacts;
	TArray<FCountyMarketOSMessage> Messages;
	TMap<FString, FCountyMarketOSCalendarEvent> CalendarEvents;
	TMap<FString, FCountyMarketOSTaxQuarterSummary> TaxBuckets;
};
