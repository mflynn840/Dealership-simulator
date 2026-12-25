// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Construction/CountyBankingAndMarketplaceOS.h"
#include "Construction/CountyFreightAndLogistics.h"
#include "Engine/GameInstance.h"
#include "Misc/AutomationTest.h"
#include "Quests/CountyExtendedCampaignRuntime.h"
#include "UObject/Package.h"

namespace
{
	UCountyBankingAndMarketplaceOSSubsystem* MakeBankSub(int32 Seed = 20261225)
	{
		UGameInstance* GI = NewObject<UGameInstance>(GetTransientPackage());
		UCountyBankingAndMarketplaceOSSubsystem* Sub = NewObject<UCountyBankingAndMarketplaceOSSubsystem>(GI);
		Sub->ResetAndSeedWorld(Seed);
		return Sub;
	}

	UCountyFreightAndLogisticsSubsystem* MakeFreightSub(int32 Seed = 42069)
	{
		UGameInstance* GI = NewObject<UGameInstance>(GetTransientPackage());
		UCountyFreightAndLogisticsSubsystem* Sub = NewObject<UCountyFreightAndLogisticsSubsystem>(GI);
		Sub->ResetAndSeedNetwork(Seed);
		return Sub;
	}

	UCountyExtendedCampaignRuntimeSubsystem* MakeQuestSub(int32 Seed = 7772026)
	{
		UGameInstance* GI = NewObject<UGameInstance>(GetTransientPackage());
		UCountyExtendedCampaignRuntimeSubsystem* Sub = NewObject<UCountyExtendedCampaignRuntimeSubsystem>(GI);
		Sub->ResetAndSeedCampaigns(Seed);
		return Sub;
	}
}

// ============================================================================
// BANKING, CREDIT, LOANS & INSURANCE TESTS
// ============================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6BankingTransfersTest,
	"EnterpriseCounty.Wave6.Economy.BankingTransfersAndIdempotency",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6BankingTransfersTest::RunTest(const FString& Parameters)
{
	UCountyBankingAndMarketplaceOSSubsystem* Sub = MakeBankSub();
	const FString Checking = Sub->OpenAccount(TEXT("PLAYER"), TEXT("Checking"), ECountyBankOSAccountType::Checking, 100000);
	const FString Business = Sub->OpenAccount(TEXT("PLAYER"), TEXT("Operating"), ECountyBankOSAccountType::BusinessOperating, 25000);

	// Internal transfer with idempotency key.
	const FCountyBankOSTransferReceipt R1 = Sub->TransferFunds(Checking, Business, 30000, ECountyBankOSTransferRail::Internal, TEXT("IDEM-001"), TEXT("Seed operating"));
	const FCountyBankOSTransferReceipt R2 = Sub->TransferFunds(Checking, Business, 30000, ECountyBankOSTransferRail::Internal, TEXT("IDEM-001"), TEXT("Retry seed"));

	TestTrue(TEXT("First transfer succeeds"), R1.bSuccess);
	TestFalse(TEXT("First transfer not duplicate"), R1.bWasDuplicateIdempotentHit);
	TestTrue(TEXT("Second transfer returns cached receipt"), R2.bWasDuplicateIdempotentHit);
	TestEqual(TEXT("Checking debited exactly once"), Sub->GetAccountBalanceCents(Checking), 70000LL);
	TestEqual(TEXT("Business credited exactly once"), Sub->GetAccountBalanceCents(Business), 55000LL);

	// Wire transfer incurs $25.00 fee.
	const FCountyBankOSTransferReceipt Wire = Sub->TransferFunds(Checking, Business, 10000, ECountyBankOSTransferRail::Wire, TEXT("WIRE-001"), TEXT("Urgent wire"));
	TestTrue(TEXT("Wire succeeds"), Wire.bSuccess);
	TestEqual(TEXT("Wire fee is 2500 cents"), Wire.FeeCents, 2500LL);
	TestEqual(TEXT("Checking after wire + fee"), Sub->GetAccountBalanceCents(Checking), 57500LL);
	TestEqual(TEXT("Business after wire"), Sub->GetAccountBalanceCents(Business), 65000LL);

	// Reversal restores principal.
	const FCountyBankOSTransferReceipt Rev = Sub->ReverseTransfer(R1.TransactionId, TEXT("Customer request"));
	TestTrue(TEXT("Reversal succeeds"), Rev.bSuccess);
	TestTrue(TEXT("Double-entry ledger balanced"), Sub->VerifyAllLedgerEntriesBalanced());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6SavingsAPYTest,
	"EnterpriseCounty.Wave6.Economy.SavingsAPYAndLedgerBalance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6SavingsAPYTest::RunTest(const FString& Parameters)
{
	UCountyBankingAndMarketplaceOSSubsystem* Sub = MakeBankSub();
	const FString Savings = Sub->OpenAccount(TEXT("PLAYER"), TEXT("High-Yield Savings"), ECountyBankOSAccountType::Savings, 1'000'000LL, 500); // $10,000 @ 5.00% APY
	const int64 Paid = Sub->AccrueSavingsInterestDays(365);

	TestTrue(TEXT("Annual APY paid ~$500"), Paid >= 49900LL && Paid <= 50100LL);
	TestEqual(TEXT("Savings balance reflects APY"), Sub->GetAccountBalanceCents(Savings), 1'000'000LL + Paid);
	TestTrue(TEXT("Ledger stays balanced after interest"), Sub->VerifyAllLedgerEntriesBalanced());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6CreditScoreTest,
	"EnterpriseCounty.Wave6.Economy.CreditScoreAndFactors",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6CreditScoreTest::RunTest(const FString& Parameters)
{
	UCountyBankingAndMarketplaceOSSubsystem* Sub = MakeBankSub();
	Sub->OpenAccount(TEXT("ALICE"), TEXT("Checking"), ECountyBankOSAccountType::Checking, 50000);
	Sub->OpenAccount(TEXT("ALICE"), TEXT("Savings"), ECountyBankOSAccountType::Savings, 50000);
	Sub->OpenAccount(TEXT("ALICE"), TEXT("Tax"), ECountyBankOSAccountType::TaxReserve, 10000);

	Sub->UpdateRevolvingUsage(TEXT("ALICE"), 50000, 1000000); // 5% utilization
	const FCountyBankOSCreditProfile Good = Sub->EvaluateCreditScore(TEXT("ALICE"));
	TestTrue(TEXT("Low utilization yields strong score"), Good.Score >= 680 && Good.Score <= 850);

	// High utilization + inquiry + bankruptcy drops score dramatically.
	Sub->UpdateRevolvingUsage(TEXT("ALICE"), 950000, 1000000);
	Sub->RecordHardInquiry(TEXT("ALICE"), TEXT("Auto refi"));
	const FCountyBankOSCreditProfile Stressed = Sub->EvaluateCreditScore(TEXT("ALICE"));
	TestTrue(TEXT("High utilization + inquiry drops score"), Stressed.Score < Good.Score);

	Sub->RecordBankruptcy(TEXT("ALICE"));
	const FCountyBankOSCreditProfile Bankrupt = Sub->EvaluateCreditScore(TEXT("ALICE"));
	TestTrue(TEXT("Bankruptcy tanks score within [300,850]"), Bankrupt.Score >= 300 && Bankrupt.Score < Stressed.Score);
	TestTrue(TEXT("Unread bank alert pushed"), Sub->GetUnreadMessageCount(TEXT("ALICE")) >= 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6LoansTest,
	"EnterpriseCounty.Wave6.Economy.LoansAmortizationAndDefault",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6LoansTest::RunTest(const FString& Parameters)
{
	// Verify schedule hits exact 0 remaining principal.
	const TArray<FCountyBankOSAmortizationRow> Sched = UCountyBankingAndMarketplaceOSSubsystem::BuildAmortizationSchedule(1'200'000LL, 600, 12, 1);
	TestEqual(TEXT("Schedule has 12 rows"), Sched.Num(), 12);
	TestEqual(TEXT("Final principal balance is exact zero"), Sched.Last().RemainingPrincipalCents, 0LL);

	UCountyBankingAndMarketplaceOSSubsystem* Sub = MakeBankSub();
	const FString Acct = Sub->OpenAccount(TEXT("BOB"), TEXT("Checking"), ECountyBankOSAccountType::Checking, 0);
	FString Err;
	const FString LoanId = Sub->OriginateLoan(TEXT("BOB"), Acct, ECountyBankOSLoanType::Auto, 500000, 12, TEXT("2025 Civic Sedan"), Err);
	TestFalse(TEXT("Loan originated"), LoanId.IsEmpty());
	TestEqual(TEXT("Loan proceeds deposited"), Sub->GetAccountBalanceCents(Acct), 500000LL);

	// Disable autopay and drain funds to simulate default.
	Sub->TransferFunds(Acct, Sub->GetTreasuryAccountId(), 500000, ECountyBankOSTransferRail::Internal, TEXT("DRAIN-BOB"), TEXT("Spend"));
	Sub->AdvanceGameDays(125); // Past 30 (due) + 90 DPD.

	FCountyBankOSLoan Loan;
	TestTrue(TEXT("Loan fetched"), Sub->GetLoan(LoanId, Loan));
	TestEqual(TEXT("Loan escalated to DefaultedCollections"), static_cast<int32>(Loan.Status), static_cast<int32>(ECountyBankOSLoanStatus::DefaultedCollections));
	TestTrue(TEXT("Collections warning issued"), Loan.bCollectionsWarningIssued);
	TestTrue(TEXT("Late fee accrued"), Loan.AccruedFeesCents > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6InsuranceTest,
	"EnterpriseCounty.Wave6.Economy.InsuranceClaimsAndRisk",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6InsuranceTest::RunTest(const FString& Parameters)
{
	UCountyBankingAndMarketplaceOSSubsystem* Sub = MakeBankSub();
	const FString Acct = Sub->OpenAccount(TEXT("CAROL"), TEXT("Checking"), ECountyBankOSAccountType::Checking, 500000);
	const FString PolId = Sub->IssueInsurancePolicy(TEXT("CAROL"), Acct, ECountyInsuranceType::Cargo, 5'000'000LL, 50000, TEXT("TRAILER-04"));
	TestFalse(TEXT("Policy issued"), PolId.IsEmpty());

	FCountyInsurancePolicy Before;
	Sub->GetInsurancePolicy(PolId, Before);

	FString Err;
	const FString ClaimId = Sub->FileInsuranceClaim(PolId, TEXT("TEMP_SPOIL"), 400000, TEXT("Reefer compressor failure log"), Err);
	TestFalse(TEXT("Claim filed"), ClaimId.IsEmpty());

	int64 Payout = 0;
	TestTrue(TEXT("Claim adjudicated"), Sub->AdjudicateInsuranceClaim(ClaimId, true, 300000, TEXT("Verified invoice"), Payout));
	TestEqual(TEXT("Payout equals verified loss minus deductible"), Payout, 250000LL);

	FCountyInsurancePolicy After;
	Sub->GetInsurancePolicy(PolId, After);
	TestTrue(TEXT("Risk multiplier rose after paid claim"), After.RiskFactorBps > Before.RiskFactorBps);
	TestTrue(TEXT("Monthly premium adjusted upward"), After.CurrentMonthlyPremiumCents > Before.CurrentMonthlyPremiumCents);
	return true;
}

// ============================================================================
// STOCK EXCHANGE & B2B MARKETPLACE TESTS
// ============================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6StockExchangeTest,
	"EnterpriseCounty.Wave6.Economy.StockExchangeOrdersDividendsPnL",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6StockExchangeTest::RunTest(const FString& Parameters)
{
	UCountyBankingAndMarketplaceOSSubsystem* Sub = MakeBankSub(998877);
	TestEqual(TEXT("16 tickers seeded"), Sub->GetAllStockListings().Num(), 16);
	TestTrue(TEXT("EC16 index starts near 1000"), FMath::IsNearlyEqual(Sub->GetEC16IndexValue(), 1000.0f, 1.0f));

	const FString Cash = Sub->OpenAccount(TEXT("TRADER"), TEXT("Brokerage"), ECountyBankOSAccountType::BrokerageCash, 500000);
	FString Err;
	const FString BuyId = Sub->PlaceStockOrder(TEXT("TRADER"), Cash, TEXT("ECMC"), ECountyStockOrderSide::Buy, ECountyStockOrderType::Market, 10, 0, Err);
	TestFalse(TEXT("Market buy placed"), BuyId.IsEmpty());

	FCountyStockPosition Pos;
	TestTrue(TEXT("Position exists"), Sub->GetStockPosition(TEXT("TRADER"), TEXT("ECMC"), Pos));
	TestEqual(TEXT("Owns 10 shares"), Pos.Shares, 10LL);

	const int64 DivPaid = Sub->DeclareAndPayDividends(TEXT("ECMC"), 50);
	TestEqual(TEXT("Dividend paid for 10 shares @ $0.50"), DivPaid, 500LL);

	for (int32 Day = 0; Day < 5; ++Day)
	{
		Sub->StepExchangeMarketDay();
	}

	const FString SellId = Sub->PlaceStockOrder(TEXT("TRADER"), Cash, TEXT("ECMC"), ECountyStockOrderSide::Sell, ECountyStockOrderType::Market, 10, 0, Err);
	TestFalse(TEXT("Market sell placed"), SellId.IsEmpty());

	const FCountyStockPortfolioSummary Summary = Sub->GetPortfolioSummary(TEXT("TRADER"));
	TestEqual(TEXT("Short-term gain tracked"), Summary.ShortTermGainCents, Summary.RealizedPnLCents);
	TestEqual(TEXT("Dividends tracked in summary"), Summary.TotalDividendsCents, 500LL);
	TestTrue(TEXT("Ledger balanced after stock trades"), Sub->VerifyAllLedgerEntriesBalanced());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6MarketplaceEscrowTest,
	"EnterpriseCounty.Wave6.Economy.MarketplaceEscrowAndPricing",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6MarketplaceEscrowTest::RunTest(const FString& Parameters)
{
	UCountyBankingAndMarketplaceOSSubsystem* Sub = MakeBankSub();
	TestTrue(TEXT("Vendor catalog has 40+ SKUs"), Sub->GetAllSKUs().Num() >= 40);

	// Exact ECON-08 worked fixture:
	// Buyer EC 500.00, Seller EC 100.00, Treasury EC 0, 1 crate @ EC 350.00 + 5% tax = EC 367.50.
	const FString BuyerAcct = Sub->OpenAccount(TEXT("FIX_BUYER"), TEXT("Buyer"), ECountyBankOSAccountType::Checking, 50000);
	const FString SellerAcct = Sub->OpenAccount(TEXT("FIX_SELLER"), TEXT("Seller"), ECountyBankOSAccountType::BusinessOperating, 10000);

	FCountyMarketOSSKU FixtureSku;
	FixtureSku.SkuId = TEXT("FIX-FURN-CRATE");
	FixtureSku.VendorId = TEXT("FIX_SELLER");
	FixtureSku.DisplayName = TEXT("ECON-08 Furniture Crate");
	FixtureSku.Category = ECountyMarketOSCategory::Hospitality;
	FixtureSku.UnitCostCents = 3700;
	FixtureSku.ReferencePriceCents = 35000;
	FixtureSku.CurrentPriceCents = 35000;
	FixtureSku.AvailableStock = 2;
	FixtureSku.TaxRateBps = 500;
	Sub->RegisterOrUpdateSKU(FixtureSku, SellerAcct);

	FString Err;
	const FCountyMarketOSOfferQuote Q = Sub->RequestQuote(TEXT("FIX_BUYER"), TEXT("FIX-FURN-CRATE"), 1, true, 0, Err);
	TestEqual(TEXT("Subtotal is EC 350.00"), Q.SubtotalCents, 35000LL);
	TestEqual(TEXT("Tax is EC 17.50"), Q.TaxCents, 1750LL);
	TestEqual(TEXT("Total escrow is EC 367.50"), Q.TotalEscrowCents, 36750LL);

	const FString OrderId = Sub->AcceptQuoteAndEscrow(Q.QuoteId, BuyerAcct, 40000, Err);
	TestFalse(TEXT("Order accepted into escrow"), OrderId.IsEmpty());
	TestEqual(TEXT("Buyer cash EC 132.50"), Sub->GetAccountBalanceCents(BuyerAcct), 13250LL);
	TestEqual(TEXT("Seller cash unchanged EC 100.00"), Sub->GetAccountBalanceCents(SellerAcct), 10000LL);
	TestEqual(TEXT("Escrow holds EC 367.50"), Sub->GetAccountBalanceCents(Sub->GetEscrowAccountId()), 36750LL);

	// Settle twice with same idempotency key.
	TestTrue(TEXT("Settle succeeds"), Sub->DeliverAndSettleOrder(OrderId, 1, TEXT("ECON08-DELIV"), Err));
	TestTrue(TEXT("Repeat settle idempotent"), Sub->DeliverAndSettleOrder(OrderId, 1, TEXT("ECON08-DELIV"), Err));

	TestEqual(TEXT("Escrow drained to 0"), Sub->GetAccountBalanceCents(Sub->GetEscrowAccountId()), 0LL);
	TestEqual(TEXT("Seller cash EC 450.00"), Sub->GetAccountBalanceCents(SellerAcct), 45000LL);
	TestEqual(TEXT("Treasury tax EC 17.50"), Sub->GetAccountBalanceCents(Sub->GetTreasuryAccountId()), 1750LL);
	TestEqual(TEXT("Conservation of total EC 600.00"),
		Sub->GetAccountBalanceCents(BuyerAcct) + Sub->GetAccountBalanceCents(SellerAcct) + Sub->GetAccountBalanceCents(Sub->GetTreasuryAccountId()),
		60000LL);

	// Cancellation fixture refunds escrow with zero tax using a funded second buyer account.
	const FString Buyer2Acct = Sub->OpenAccount(TEXT("FIX_BUYER_2"), TEXT("Buyer 2"), ECountyBankOSAccountType::Checking, 50000);
	const FCountyMarketOSOfferQuote Q2 = Sub->RequestQuote(TEXT("FIX_BUYER_2"), TEXT("FIX-FURN-CRATE"), 1, false, 0, Err);
	const FString Order2 = Sub->AcceptQuoteAndEscrow(Q2.QuoteId, Buyer2Acct, 40000, Err);
	TestTrue(TEXT("Order2 cancelled"), Sub->CancelOrderAndRefundEscrow(Order2, TEXT("Buyer changed mind"), Err));
	TestEqual(TEXT("Buyer2 refunded back to EC 500.00"), Sub->GetAccountBalanceCents(Buyer2Acct), 50000LL);
	TestEqual(TEXT("Treasury unchanged on cancel"), Sub->GetAccountBalanceCents(Sub->GetTreasuryAccountId()), 1750LL);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6ReviewsAndOSAppsTest,
	"EnterpriseCounty.Wave6.Economy.MarketplaceReviewsAndOSApps",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6ReviewsAndOSAppsTest::RunTest(const FString& Parameters)
{
	UCountyBankingAndMarketplaceOSSubsystem* Sub = MakeBankSub();
	FString Err;
	Sub->SubmitPartyReview(TEXT("USER1"), TEXT("VENDOR_AUTO"), TEXT(""), 5, TEXT("Great brakes"), Err);
	Sub->SubmitPartyReview(TEXT("USER1"), TEXT("VENDOR_AUTO"), TEXT(""), 1, TEXT("Great brakes"), Err); // Duplicate text -> spam filtered!

	int32 Accepted = 0;
	const float Avg = Sub->GetWeightedPartyRating(TEXT("VENDOR_AUTO"), Accepted);
	TestEqual(TEXT("Spam duplicate excluded from accepted count"), Accepted, 1);
	TestTrue(TEXT("Weighted rating remains 5.0"), FMath::IsNearlyEqual(Avg, 5.0f, 0.01f));

	// Messaging & unread badges.
	Sub->SendMessage(TEXT("TH-1"), ECountyMarketOSMessageChannel::SMS, TEXT("ECBN_DESK"), TEXT("ME"), TEXT("Rate"), TEXT("Welcome!"));
	Sub->SendMessage(TEXT("TH-1"), ECountyMarketOSMessageChannel::SMS, TEXT("ECBN_DESK"), TEXT("ME"), TEXT("Rate"), TEXT("Follow up"));
	TestEqual(TEXT("Two unread messages"), Sub->GetUnreadMessageCount(TEXT("ME")), 2);
	TestEqual(TEXT("Marked 2 messages read"), Sub->MarkThreadRead(TEXT("TH-1"), TEXT("ME")), 2);
	TestEqual(TEXT("Zero unread remaining"), Sub->GetUnreadMessageCount(TEXT("ME")), 0);

	// Calendar + tax estimator.
	Sub->AddCalendarEvent(TEXT("Q1 Tax Filing"), TEXT("County revenue"), ECountyMarketOSCalendarCategory::TaxDeadline, 5, 600, 90);
	TestTrue(TEXT("Upcoming calendar event visible"), Sub->GetUpcomingCalendarEvents(10).Num() >= 1);

	Sub->RecordTaxableEvent(TEXT("ME"), 4'000'000LL, 1'000'000LL, 500'000LL, 200'000LL);
	const FCountyMarketOSTaxQuarterSummary Tax = Sub->EstimateQuarterlyTaxReturn(TEXT("ME"), 1, 1);
	TestEqual(TEXT("Net operating income is $25,000"), Tax.NetOperatingIncomeCents, 2'500'000LL);
	TestTrue(TEXT("Estimated tax > 0"), Tax.EstimatedTotalDueCents > 0);
	return true;
}

// ============================================================================
// FREIGHT & LOGISTICS TESTS
// ============================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6FreightBOLAndSealTest,
	"EnterpriseCounty.Wave6.Economy.FreightNetworkBOLAndSealTamper",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6FreightBOLAndSealTest::RunTest(const FString& Parameters)
{
	UCountyFreightAndLogisticsSubsystem* Freight = MakeFreightSub();
	TestEqual(TEXT("10 depots seeded"), Freight->GetAllDepots().Num(), 10);

	FCountyFreightRouteEdge Edge;
	TestTrue(TEXT("Route matrix edge exists"), Freight->GetRouteEdge(ECountyFreightDepotId::RegionalAirportCargo, ECountyFreightDepotId::DealershipLot, Edge));
	TestTrue(TEXT("Edge distance positive"), Edge.DistanceKm > 0.0f);

	FCountyBOLPalletLine Line;
	Line.SkuId = TEXT("AUTO-TIRE-AS20");
	Line.PalletCount = 4;
	Line.WeightKgPerPallet = 420.0f;
	Line.CubeMetersPerPallet = 2.0f;
	Line.DeclaredValueCentsPerPallet = 120000;

	const FCountyBOLManifest M = Freight->CreateManifest(ECountyFreightDepotId::CivicWarehouse, ECountyFreightDepotId::DealershipLot, { Line }, TEXT("CivicWarehouse"));
	TestEqual(TEXT("Total weight 1680 kg"), M.TotalWeightKg, 1680.0f);
	TestEqual(TEXT("Total declared value $4,800"), M.TotalDeclaredValueCents, 480000LL);

	const FString JobId = Freight->PostFreightJob(TEXT("Tires to Lot 01"), ECountyFreightJobType::Local, TEXT("Civic"), TEXT("Dealership"), M, 85000, 2, 1080);
	FString Err;
	TestTrue(TEXT("Job accepted"), Freight->AcceptAndAssignJob(JobId, TEXT("DRV-1"), Err));
	TestTrue(TEXT("Departed"), Freight->CompleteLoadingAndDepart(JobId, 90, Err)); // 30 min detention = 2 quarter hrs = $50

	// Tampered seal triggers Disputed + automatic seal-tamper claim!
	TestTrue(TEXT("Delivered with wrong seal"), Freight->ArriveUnloadAndDeliver(JobId, 60, 2, 1000, TEXT("ECSEAL-WRONG-9999"), TEXT("Recv"), Err));
	FCountyFreightJob Job;
	Freight->GetFreightJob(JobId, Job);
	TestEqual(TEXT("Seal marked TamperedBroken"), static_cast<int32>(Job.Manifest.SealStatus), static_cast<int32>(ECountyBOLSealStatus::TamperedBroken));
	TestTrue(TEXT("Seal tamper claim recorded"), Job.Claims.Num() >= 1);
	TestEqual(TEXT("Detention fee for 30 min over grace is $50"), Job.DetentionFeeCents, 5000LL);

	const FCountyFreightSettlementReceipt S1 = Freight->SettleFreightJob(JobId, TEXT("FSETL-1"));
	const FCountyFreightSettlementReceipt S2 = Freight->SettleFreightJob(JobId, TEXT("FSETL-1"));
	TestTrue(TEXT("Settlement succeeded"), S1.bSuccess);
	TestTrue(TEXT("Repeat settlement idempotent"), S2.bDuplicateIdempotentHit);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6FreightColdHOSWeighSLATest,
	"EnterpriseCounty.Wave6.Economy.FreightColdChainHOSWeighAndSLA",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6FreightColdHOSWeighSLATest::RunTest(const FString& Parameters)
{
	UCountyFreightAndLogisticsSubsystem* Freight = MakeFreightSub();
	Freight->RegisterOrResetDriver(TEXT("DRV-COLD"));

	FString Viol;
	TestTrue(TEXT("400 min drive legal"), Freight->LogDriverDuty(TEXT("DRV-COLD"), 400, 60, Viol));
	TestFalse(TEXT("500 continuous drive triggers 8h break violation"), Freight->LogDriverDuty(TEXT("DRV-COLD"), 100, 0, Viol));

	Freight->LogDriverRestBreak(TEXT("DRV-COLD"), 600);
	FCountyFreightDriverHOS Hos;
	Freight->GetDriverHOS(TEXT("DRV-COLD"), Hos);
	TestFalse(TEXT("10h sleeper reset clears out-of-service"), Hos.bOutOfServiceForRest);

	FCountyBOLPalletLine Line;
	Line.SkuId = TEXT("DINE-STEAK-CS");
	Line.PalletCount = 3;
	Line.WeightKgPerPallet = 300.0f;
	Line.bColdChain = true;
	Line.MinTempC = 1.0f;
	Line.MaxTempC = 5.0f;
	Line.DeclaredValueCentsPerPallet = 200000;

	const FCountyBOLManifest M = Freight->CreateManifest(ECountyFreightDepotId::GreenvalleyFarm, ECountyFreightDepotId::DinerKitchen, { Line }, TEXT("Farm"));
	const FString JobId = Freight->PostFreightJob(TEXT("Chilled Beef Run"), ECountyFreightJobType::ColdChain, TEXT("Farm"), TEXT("Diner"), M, 100000, 3, 1080);

	bool bExcursion = false;
	TestTrue(TEXT("Temp logged"), Freight->RecordReeferTemperature(JobId, 11.5f, bExcursion));
	TestTrue(TEXT("Cold-chain excursion triggered"), bExcursion);

	const FCountyFreightInspectionRecord Insp = Freight->RunWeighStationInspection(JobId, 9500.0f);
	TestFalse(TEXT("Cold-chain excursion flagged in inspection"), Insp.bColdChainCompliant);

	int64 Bonus = 0, Penalty = 0;
	UCountyFreightAndLogisticsSubsystem::ComputeOnTimeSLAAdjustment(100000, 3, 1080, 3, 1020, Bonus, Penalty);
	TestEqual(TEXT("Early delivery grants 8% bonus"), Bonus, 8000LL);
	TestEqual(TEXT("Early delivery has 0 penalty"), Penalty, 0LL);

	UCountyFreightAndLogisticsSubsystem::ComputeOnTimeSLAAdjustment(100000, 3, 1080, 3, 1200, Bonus, Penalty);
	TestEqual(TEXT("2-hour late delivery triggers 8% penalty"), Penalty, 8000LL);
	return true;
}

// ============================================================================
// EXTENDED 28-CAMPAIGN (84-CHAPTER) QUEST & FACTION TESTS
// ============================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6CampaignCatalogTest,
	"EnterpriseCounty.Wave6.Campaigns.CatalogCoverageAndPrerequisites",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6CampaignCatalogTest::RunTest(const FString& Parameters)
{
	UCountyExtendedCampaignRuntimeSubsystem* Quests = MakeQuestSub();
	TestTrue(TEXT("Covers 27+ campaigns (28 incl. Cafe)"), Quests->GetCampaignCount() >= 27);
	TestEqual(TEXT("Exact 28 campaigns"), Quests->GetCampaignCount(), 28);
	TestEqual(TEXT("Exact 84 chapters (3 per campaign)"), Quests->GetChapterCount(), 84);

	for (const FName& Key : Quests->GetAllCampaignKeys())
	{
		const TArray<FCountyExtQuestChapterDef> Chaps = Quests->GetChaptersForCampaign(Key);
		TestEqual(FString::Printf(TEXT("%s has 3 chapters"), *Key.ToString()), Chaps.Num(), 3);
		TestTrue(TEXT("Chapter 1 has no prerequisite"), Chaps[0].PrerequisiteChapterId.IsNone());
		TestEqual(TEXT("Chapter 2 chains from Chapter 1"), Chaps[1].PrerequisiteChapterId, Chaps[0].ChapterId);
		TestEqual(TEXT("Chapter 3 chains from Chapter 2"), Chaps[2].PrerequisiteChapterId, Chaps[1].ChapterId);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6BranchingReceiptsTest,
	"EnterpriseCounty.Wave6.Campaigns.BranchingFlagsAndIdempotentReceipts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6BranchingReceiptsTest::RunTest(const FString& Parameters)
{
	UCountyExtendedCampaignRuntimeSubsystem* Quests = MakeQuestSub();
	FString Err;

	// Chapter 2 must be locked before Chapter 1 completes.
	TestFalse(TEXT("Arcade Ch2 locked initially"), Quests->StartChapter(TEXT("arcade-02-the-broken-cabinet"), Err));
	TestTrue(TEXT("Arcade Ch1 starts cleanly"), Quests->StartChapter(TEXT("arcade-01-quarter-after-quarter"), Err));
	TestTrue(TEXT("Arcade Ch1 progress advances"), Quests->AdvanceObjectiveProgress(TEXT("arcade-01-quarter-after-quarter"), 1));

	const FCountyExtQuestCompletionReceipt R1 = Quests->CompleteChapterWithChoice(TEXT("arcade-01-quarter-after-quarter"), ECountyExtQuestChoice::ChoiceA, TEXT("QIDEM-ARC1"));
	const FCountyExtQuestCompletionReceipt R2 = Quests->CompleteChapterWithChoice(TEXT("arcade-01-quarter-after-quarter"), ECountyExtQuestChoice::ChoiceA, TEXT("QIDEM-ARC1"));

	TestTrue(TEXT("Ch1 completion succeeds"), R1.bSuccess);
	TestTrue(TEXT("Repeat completion hits idempotent cache"), R2.bDuplicateIdempotentHit);
	TestEqual(TEXT("Cash reward paid only once"), Quests->GetTotalEarnedQuestCashCents(), R1.RewardCashCents);
	TestTrue(TEXT("ChoiceA persistent story flag set"), Quests->HasStoryFlag(TEXT("ARCADE_GROUP_BLOCK")));
	TestFalse(TEXT("ChoiceB story flag NOT set"), Quests->HasStoryFlag(TEXT("ARCADE_NEW_CABINET")));

	// Chapter 2 is now unlocked!
	TestTrue(TEXT("Arcade Ch2 unlocked after Ch1"), Quests->StartChapter(TEXT("arcade-02-the-broken-cabinet"), Err));
	TestTrue(TEXT("Campaign completion ~33.3%"), FMath::IsNearlyEqual(Quests->GetCampaignCompletionPercent(TEXT("Arcade")), 33.33f, 0.5f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6FactionsTest,
	"EnterpriseCounty.Wave6.Campaigns.FactionReputationAndTiers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6FactionsTest::RunTest(const FString& Parameters)
{
	UCountyExtendedCampaignRuntimeSubsystem* Quests = MakeQuestSub();
	TestEqual(TEXT("8 county factions seeded"), Quests->GetAllFactionStandings().Num(), 8);

	Quests->ApplyFactionRepDelta(ECountyFactionId::Citizens, 500, TEXT("Town festival grant"));
	TestEqual(TEXT("Citizens Allied tier"), static_cast<int32>(Quests->GetFactionStanding(ECountyFactionId::Citizens).Tier), static_cast<int32>(ECountyFactionTier::Allied));

	Quests->ApplyFactionRepDelta(ECountyFactionId::Underworld, -2000, TEXT("Clamped negative test"));
	TestEqual(TEXT("Score clamped at -1000"), Quests->GetFactionStanding(ECountyFactionId::Underworld).Score, -1000);
	TestEqual(TEXT("Underworld Hostile tier"), static_cast<int32>(Quests->GetFactionStanding(ECountyFactionId::Underworld).Tier), static_cast<int32>(ECountyFactionTier::Hostile));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6RadiantContractsTest,
	"EnterpriseCounty.Wave6.Campaigns.RadiantContractGenerator",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6RadiantContractsTest::RunTest(const FString& Parameters)
{
	UCountyExtendedCampaignRuntimeSubsystem* SubA = MakeQuestSub(12345);
	UCountyExtendedCampaignRuntimeSubsystem* SubB = MakeQuestSub(12345);

	const TArray<FCountyRadiantContract> AvailA = SubA->GetAvailableRadiantContracts();
	const TArray<FCountyRadiantContract> AvailB = SubB->GetAvailableRadiantContracts();
	TestEqual(TEXT("8 initial radiant gigs generated"), AvailA.Num(), 8);
	TestEqual(TEXT("Deterministic seed yields same payout"), AvailA[0].PayoutCents, AvailB[0].PayoutCents);

	const FString ContractId = AvailA[0].ContractId;
	FString Err;
	TestTrue(TEXT("Accepted radiant contract"), SubA->AcceptRadiantContract(ContractId, Err));

	int64 Paid1 = 0, Paid2 = 0;
	TestTrue(TEXT("Completed radiant contract"), SubA->CompleteRadiantContract(ContractId, TEXT("RAD-SETL-1"), Paid1, Err));
	TestTrue(TEXT("Repeat radiant completion idempotent"), SubA->CompleteRadiantContract(ContractId, TEXT("RAD-SETL-1"), Paid2, Err));
	TestEqual(TEXT("Idempotent payout matches"), Paid1, Paid2);
	TestEqual(TEXT("Total cash includes payout once"), SubA->GetTotalEarnedQuestCashCents(), Paid1);

	const int32 Expired = SubA->ExpireOverdueRadiantContracts(30);
	TestTrue(TEXT("Overdue contracts expire cleanly"), Expired >= 1);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
