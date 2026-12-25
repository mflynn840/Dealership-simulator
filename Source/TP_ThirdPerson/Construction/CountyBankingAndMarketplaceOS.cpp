// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyBankingAndMarketplaceOS.h"

#include "Algo/Sort.h"
#include "Math/UnrealMathUtility.h"

DEFINE_LOG_CATEGORY(LogCountyBankMarketOS);

namespace
{
	constexpr int64 MaxSafeBalanceCents = 9'000'000'000'000'000LL; // $90 trillion safety cap
	constexpr int32 DefaultSalesTaxBps = 500;                      // 5.00% retail sales tax
	constexpr int64 StockCommissionFlatCents = 495;                // $4.95 flat brokerage fee
	constexpr int64 AchFeeCents = 150;                             // $1.50 ACH transfer fee
	constexpr int64 WireFeeCents = 2500;                           // $25.00 wire transfer fee
	constexpr int64 LateLoanFeeCents = 3500;                       // $35.00 late fee
	constexpr int32 LoanGracePeriodDays = 5;
	constexpr int32 LongTermHoldingDays = 365;
	constexpr int32 SpamVelocityWindowDays = 2;
	constexpr int32 SpamMaxReviewsInWindow = 3;

	int64 ComputeBpsAmount(int64 BaseCents, int32 Bps)
	{
		if (BaseCents == 0 || Bps == 0)
		{
			return 0;
		}
		const double Raw = (static_cast<double>(BaseCents) * static_cast<double>(Bps)) / 10000.0;
		return static_cast<int64>(FMath::RoundHalfToEven(Raw));
	}

	int32 GetDefaultLoanAprBps(ECountyBankOSLoanType LoanType, int32 CreditScore)
	{
		int32 BaseAprBps = 850;
		switch (LoanType)
		{
		case ECountyBankOSLoanType::Personal:
			BaseAprBps = 1090;
			break;
		case ECountyBankOSLoanType::Auto:
			BaseAprBps = 640;
			break;
		case ECountyBankOSLoanType::BusinessSBA:
			BaseAprBps = 720;
			break;
		case ECountyBankOSLoanType::CommercialMortgage:
			BaseAprBps = 590;
			break;
		}

		// Risk-based pricing spread derived from credit score.
		if (CreditScore >= 800) { BaseAprBps -= 140; }
		else if (CreditScore >= 740) { BaseAprBps -= 75; }
		else if (CreditScore >= 670) { BaseAprBps += 0; }
		else if (CreditScore >= 580) { BaseAprBps += 260; }
		else { BaseAprBps += 520; }

		return FMath::Clamp(BaseAprBps, 290, 2990);
	}

	int64 ComputeBaseMonthlyInsuranceCents(ECountyInsuranceType PolicyType, int64 CoverageLimitCents, int64 DeductibleCents)
	{
		int32 RateBpsPerYear = 180; // 1.80% annual of coverage limit
		switch (PolicyType)
		{
		case ECountyInsuranceType::Auto:
			RateBpsPerYear = 320;
			break;
		case ECountyInsuranceType::Property:
			RateBpsPerYear = 95;
			break;
		case ECountyInsuranceType::Health:
			RateBpsPerYear = 480;
			break;
		case ECountyInsuranceType::BusinessLiability:
			RateBpsPerYear = 140;
			break;
		case ECountyInsuranceType::Cargo:
			RateBpsPerYear = 220;
			break;
		}

		const int64 AnnualBase = ComputeBpsAmount(CoverageLimitCents, RateBpsPerYear);
		// Higher deductibles earn up to a 28% discount.
		const double DedRatio = CoverageLimitCents > 0
			? FMath::Clamp(static_cast<double>(DeductibleCents) / static_cast<double>(CoverageLimitCents), 0.0, 0.10)
			: 0.0;
		const double DiscountFactor = 1.0 - (DedRatio * 2.8);
		const int64 MonthlyCents = static_cast<int64>(FMath::RoundHalfToEven((static_cast<double>(AnnualBase) * DiscountFactor) / 12.0));
		return FMath::Max<int64>(1500, MonthlyCents);
	}
}

void UCountyBankingAndMarketplaceOSSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ResetAndSeedWorld(20261225);
}

void UCountyBankingAndMarketplaceOSSubsystem::Deinitialize()
{
	Accounts.Empty();
	TransferHistory.Empty();
	TransferIndexByIdempotency.Empty();
	TransferIndexByTxId.Empty();
	CreditProfiles.Empty();
	Loans.Empty();
	Policies.Empty();
	Claims.Empty();
	Listings.Empty();
	StockOrders.Empty();
	Positions.Empty();
	Catalog.Empty();
	VendorAccounts.Empty();
	Quotes.Empty();
	MarketOrders.Empty();
	MarketSettleReceipts.Empty();
	Reviews.Empty();
	Contacts.Empty();
	Messages.Empty();
	CalendarEvents.Empty();
	TaxBuckets.Empty();
	Super::Deinitialize();
}

void UCountyBankingAndMarketplaceOSSubsystem::ResetAndSeedWorld(int32 Seed)
{
	CurrentGameDay = 1;
	IdSequence = 1;
	MarketRng.Initialize(Seed);
	bHasCachedNormal = false;
	CachedNormal = 0.0;

	Accounts.Empty();
	TransferHistory.Empty();
	TransferIndexByIdempotency.Empty();
	TransferIndexByTxId.Empty();
	CreditProfiles.Empty();
	Loans.Empty();
	Policies.Empty();
	Claims.Empty();
	Listings.Empty();
	StockOrders.Empty();
	Positions.Empty();
	Catalog.Empty();
	VendorAccounts.Empty();
	Quotes.Empty();
	MarketOrders.Empty();
	MarketSettleReceipts.Empty();
	Reviews.Empty();
	Contacts.Empty();
	Messages.Empty();
	CalendarEvents.Empty();
	TaxBuckets.Empty();

	SeedSystemAccounts();
	SeedStockListings();
	SeedVendorCatalog();
	SeedDefaultContacts();
}

FString UCountyBankingAndMarketplaceOSSubsystem::NextId(const FString& Prefix)
{
	const int64 Seq = IdSequence++;
	return FString::Printf(TEXT("%s-%06lld"), *Prefix, Seq);
}

int64 UCountyBankingAndMarketplaceOSSubsystem::RoundHalfToEven(double Value)
{
	return static_cast<int64>(FMath::RoundHalfToEven(Value));
}

double UCountyBankingAndMarketplaceOSSubsystem::NextStandardNormal()
{
	if (bHasCachedNormal)
	{
		bHasCachedNormal = false;
		return CachedNormal;
	}

	double U1 = static_cast<double>(MarketRng.GetFraction());
	double U2 = static_cast<double>(MarketRng.GetFraction());
	U1 = FMath::Max(U1, 1e-12);

	const double Mag = FMath::Sqrt(-2.0 * FMath::Loge(U1));
	const double Angle = 2.0 * PI * U2;
	CachedNormal = Mag * FMath::Sin(Angle);
	bHasCachedNormal = true;
	return Mag * FMath::Cos(Angle);
}

FString UCountyBankingAndMarketplaceOSSubsystem::MakePositionKey(const FString& OwnerId, FName Ticker)
{
	return OwnerId + TEXT("::") + Ticker.ToString().ToUpper();
}

void UCountyBankingAndMarketplaceOSSubsystem::SeedSystemAccounts()
{
	TreasuryAccountId = OpenAccount(TEXT("COUNTY_TREASURY"), TEXT("Enterprise County Treasury"), ECountyBankOSAccountType::CountyTreasury, 0, 0);
	EscrowAccountId = OpenAccount(TEXT("COUNTY_ESCROW"), TEXT("Marketplace Order Escrow"), ECountyBankOSAccountType::OrderEscrow, 0, 0);
	BankReserveAccountId = OpenAccount(TEXT("ECBN_RESERVE"), TEXT("Enterprise County Bank Reserve"), ECountyBankOSAccountType::BusinessOperating, 5'000'000'000LL, 0);
	FeeIncomeAccountId = OpenAccount(TEXT("ECBN_FEES"), TEXT("Bank & Brokerage Fee Revenue"), ECountyBankOSAccountType::BusinessOperating, 0, 0);
	InsurancePoolAccountId = OpenAccount(TEXT("ECBN_INSURANCE"), TEXT("County Mutual Claims Pool"), ECountyBankOSAccountType::BusinessOperating, 2'500'000'000LL, 0);

	if (FCountyBankOSAccount* Treas = Accounts.Find(TreasuryAccountId)) { Treas->DailyTransferLimitCents = 0; }
	if (FCountyBankOSAccount* Escr = Accounts.Find(EscrowAccountId)) { Escr->DailyTransferLimitCents = 0; }
	if (FCountyBankOSAccount* Res = Accounts.Find(BankReserveAccountId)) { Res->DailyTransferLimitCents = 0; }
	if (FCountyBankOSAccount* Fees = Accounts.Find(FeeIncomeAccountId)) { Fees->DailyTransferLimitCents = 0; }
	if (FCountyBankOSAccount* Pool = Accounts.Find(InsurancePoolAccountId)) { Pool->DailyTransferLimitCents = 0; }
}

void UCountyBankingAndMarketplaceOSSubsystem::SeedStockListings()
{
	struct FSeedStock
	{
		const TCHAR* Ticker;
		const TCHAR* Name;
		ECountyStockSector Sector;
		int64 PriceCents;
		int64 Shares;
		float Drift;
		float Vol;
		int32 DivBps;
		bool bCommodity;
	};

	const FSeedStock Seeds[] = {
		{ TEXT("ECMC"), TEXT("Enterprise County Motors Corp."), ECountyStockSector::Automotive, 4850, 2'500'000, 0.08f, 0.28f, 220, false },
		{ TEXT("GVFM"), TEXT("Greenvalley Farm Cooperative"), ECountyStockSector::Agriculture, 2640, 1'800'000, 0.06f, 0.21f, 340, false },
		{ TEXT("SPML"), TEXT("Sunset Pines Motel Holdings"), ECountyStockSector::Hospitality, 1925, 1'200'000, 0.05f, 0.26f, 180, false },
		{ TEXT("EDNK"), TEXT("Enterprise Diner & Kitchen Inc."), ECountyStockSector::Dining, 3180, 1'500'000, 0.07f, 0.24f, 150, false },
		{ TEXT("CRPT"), TEXT("Crestline Petroleum & Fuel"), ECountyStockSector::Energy, 6420, 4'000'000, 0.04f, 0.31f, 410, false },
		{ TEXT("CBLD"), TEXT("CountyBuild Construction Group"), ECountyStockSector::Construction, 5375, 2'100'000, 0.09f, 0.29f, 120, false },
		{ TEXT("LKFV"), TEXT("Lakefront Vista Realty Trust"), ECountyStockSector::RealEstate, 7250, 3'000'000, 0.05f, 0.16f, 520, false },
		{ TEXT("ECBN"), TEXT("Enterprise County Community Bank"), ECountyStockSector::Financials, 4190, 5'000'000, 0.06f, 0.18f, 380, false },
		{ TEXT("WTRL"), TEXT("Waterfront Light & Power Utility"), ECountyStockSector::Utilities, 5810, 3'600'000, 0.03f, 0.12f, 460, false },
		{ TEXT("GDRV"), TEXT("Grand Drive Freight & Logistics"), ECountyStockSector::Logistics, 3760, 2'200'000, 0.07f, 0.25f, 200, false },
		{ TEXT("PXPA"), TEXT("Pixel Pier Arcade Entertainment"), ECountyStockSector::Entertainment, 1480, 900'000, 0.10f, 0.38f, 0, false },
		{ TEXT("CLNC"), TEXT("Cedar Clinic Healthcare Services"), ECountyStockSector::Healthcare, 8140, 2'800'000, 0.06f, 0.15f, 240, false },
		{ TEXT("PKSW"), TEXT("County Packaging Works Corp."), ECountyStockSector::Manufacturing, 2945, 1'600'000, 0.05f, 0.22f, 260, false },
		{ TEXT("MPMK"), TEXT("Maple Street Market Retail"), ECountyStockSector::Retail, 3390, 1'950'000, 0.06f, 0.20f, 290, false },
		{ TEXT("SYNL"), TEXT("Synthesis Materials Studio"), ECountyStockSector::Materials, 4610, 1'400'000, 0.11f, 0.36f, 60, false },
		{ TEXT("CNWT"), TEXT("County Wheat & Timber Futures"), ECountyStockSector::Commodities, 2275, 6'000'000, 0.02f, 0.27f, 0, true }
	};

	double SumPrices = 0.0;
	for (const FSeedStock& S : Seeds)
	{
		FCountyStockListing L;
		L.Ticker = FName(S.Ticker);
		L.CompanyName = S.Name;
		L.Sector = S.Sector;
		L.LastPriceCents = S.PriceCents;
		L.PreviousCloseCents = S.PriceCents;
		L.DayBasePriceCents = S.PriceCents;
		L.SharesOutstanding = S.Shares;
		L.AnnualDrift = S.Drift;
		L.AnnualVolatility = S.Vol;
		L.AnnualDividendYieldBps = S.DivBps;
		L.LastDividendGameDay = 0;
		L.bTradingHalted = false;
		L.bIsCommodity = S.bCommodity;

		FCountyStockBar Day0;
		Day0.GameDay = CurrentGameDay;
		Day0.OpenCents = S.PriceCents;
		Day0.HighCents = S.PriceCents;
		Day0.LowCents = S.PriceCents;
		Day0.CloseCents = S.PriceCents;
		Day0.Volume = 25000 + MarketRng.RandRange(0, 15000);
		L.History.Add(Day0);

		Listings.Add(L.Ticker, L);
		SumPrices += static_cast<double>(S.PriceCents);
	}

	EC16BasePriceSum = FMath::Max(1.0, SumPrices);
}

void UCountyBankingAndMarketplaceOSSubsystem::SeedVendorCatalog()
{
	struct FSeedVendor { const TCHAR* Id; const TCHAR* Name; };
	const FSeedVendor Vendors[] = {
		{ TEXT("VENDOR_AUTO"), TEXT("Heartland Auto Parts Wholesale") },
		{ TEXT("VENDOR_FARM"), TEXT("Greenvalley Growers Co-op") },
		{ TEXT("VENDOR_DINE"), TEXT("Enterprise Culinary Supply") },
		{ TEXT("VENDOR_HARD"), TEXT("BuildMart Commercial Hardware") },
		{ TEXT("VENDOR_ELEC"), TEXT("Apex County Electronics") },
		{ TEXT("VENDOR_MED"), TEXT("Cedar Medical Distributors") },
		{ TEXT("VENDOR_FUEL"), TEXT("Crestline Bulk Energy") },
		{ TEXT("VENDOR_HOSP"), TEXT("Sunset Linen & Hospitality") },
		{ TEXT("VENDOR_PACK"), TEXT("County Packaging Works") },
		{ TEXT("VENDOR_CIVIC"), TEXT("County Office & Civic Supply") }
	};

	for (const FSeedVendor& V : Vendors)
	{
		const FString AcctId = OpenAccount(V.Id, V.Name, ECountyBankOSAccountType::BusinessOperating, 250'000'000LL, 0);
		VendorAccounts.Add(V.Id, AcctId);
	}

	struct FSeedSku
	{
		const TCHAR* Id;
		const TCHAR* Vendor;
		const TCHAR* Name;
		ECountyMarketOSCategory Cat;
		int64 CostCents;
		int64 RefPriceCents;
		int32 Stock;
		int32 LeadDays;
		int32 Quality;
		float WeightKg;
	};

	const FSeedSku Skus[] = {
		// Automotive (5)
		{ TEXT("AUTO-BRAKE-PAD"), TEXT("VENDOR_AUTO"), TEXT("Ceramic Brake Pad Set"), ECountyMarketOSCategory::Automotive, 3200, 5400, 120, 1, 4, 4.2f },
		{ TEXT("AUTO-OIL-5W30"), TEXT("VENDOR_AUTO"), TEXT("Full Synthetic 5W-30 Case (6 qt)"), ECountyMarketOSCategory::Automotive, 2800, 4600, 200, 1, 4, 5.5f },
		{ TEXT("AUTO-TIRE-AS20"), TEXT("VENDOR_AUTO"), TEXT("All-Season Touring Tire 225/55R17"), ECountyMarketOSCategory::Automotive, 8900, 13900, 80, 2, 4, 11.4f },
		{ TEXT("AUTO-BATT-AGM"), TEXT("VENDOR_AUTO"), TEXT("AGM 12V Starting Battery"), ECountyMarketOSCategory::Automotive, 11200, 17900, 60, 1, 5, 19.0f },
		{ TEXT("AUTO-ALT-150A"), TEXT("VENDOR_AUTO"), TEXT("Remanufactured 150A Alternator"), ECountyMarketOSCategory::Automotive, 14500, 23500, 40, 2, 4, 6.8f },
		// Produce (5)
		{ TEXT("PROD-TOMATO-CR"), TEXT("VENDOR_FARM"), TEXT("Heirloom Tomato Crate (20 lb)"), ECountyMarketOSCategory::Produce, 1900, 3200, 90, 1, 4, 9.1f },
		{ TEXT("PROD-POTATO-50"), TEXT("VENDOR_FARM"), TEXT("Russet Potato Sack (50 lb)"), ECountyMarketOSCategory::Produce, 1400, 2400, 140, 1, 3, 22.7f },
		{ TEXT("PROD-APPLE-BOX"), TEXT("VENDOR_FARM"), TEXT("Honeycrisp Orchard Case"), ECountyMarketOSCategory::Produce, 2400, 3900, 75, 1, 5, 18.0f },
		{ TEXT("PROD-GREENS-MX"), TEXT("VENDOR_FARM"), TEXT("Hydroponic Mixed Greens Tote"), ECountyMarketOSCategory::Produce, 1600, 2800, 65, 1, 4, 4.5f },
		{ TEXT("PROD-CORN-CR"), TEXT("VENDOR_FARM"), TEXT("Sweet Corn Bushel Crate"), ECountyMarketOSCategory::Produce, 1200, 2100, 110, 1, 4, 16.0f },
		// Kitchen & Dining (5)
		{ TEXT("DINE-STEAK-CS"), TEXT("VENDOR_DINE"), TEXT("Prime Ribeye Subprimal Case"), ECountyMarketOSCategory::KitchenDining, 18500, 26500, 45, 1, 5, 14.5f },
		{ TEXT("DINE-FLOUR-50"), TEXT("VENDOR_DINE"), TEXT("Bread Flour Bag (50 lb)"), ECountyMarketOSCategory::KitchenDining, 2100, 3300, 150, 1, 4, 22.7f },
		{ TEXT("DINE-COFFEE-5LB"), TEXT("VENDOR_DINE"), TEXT("Single-Origin Espresso Beans (5 lb)"), ECountyMarketOSCategory::KitchenDining, 4200, 6800, 85, 2, 5, 2.3f },
		{ TEXT("DINE-DAIRY-GAL"), TEXT("VENDOR_DINE"), TEXT("Whole Milk Crate (4x1 gal)"), ECountyMarketOSCategory::KitchenDining, 1350, 2150, 120, 1, 4, 15.8f },
		{ TEXT("DINE-OIL-FRY"), TEXT("VENDOR_DINE"), TEXT("High-Oleic Frying Oil Jib (35 lb)"), ECountyMarketOSCategory::KitchenDining, 3600, 5200, 95, 1, 3, 16.2f },
		// Hardware & Tools (5)
		{ TEXT("HARD-DRILL-20V"), TEXT("VENDOR_HARD"), TEXT("Brushless 20V Hammer Drill Kit"), ECountyMarketOSCategory::HardwareTools, 11500, 18900, 55, 2, 5, 3.6f },
		{ TEXT("HARD-LUMBER-2X4"), TEXT("VENDOR_HARD"), TEXT("Kiln-Dried 2x4x8 Stud Bundle (24)"), ECountyMarketOSCategory::HardwareTools, 9200, 14200, 110, 2, 3, 118.0f },
		{ TEXT("HARD-PAINT-5G"), TEXT("VENDOR_HARD"), TEXT("Interior Satin Latex Paint (5 gal)"), ECountyMarketOSCategory::HardwareTools, 9800, 15500, 70, 1, 4, 24.0f },
		{ TEXT("HARD-BOLT-KIT"), TEXT("VENDOR_HARD"), TEXT("Grade-8 Assorted Fastener Bin"), ECountyMarketOSCategory::HardwareTools, 4500, 7600, 130, 1, 4, 8.2f },
		{ TEXT("HARD-WRENCH-ST"), TEXT("VENDOR_HARD"), TEXT("Metric/SAE Combination Wrench Set"), ECountyMarketOSCategory::HardwareTools, 7800, 12900, 65, 2, 5, 5.4f },
		// Electronics (4)
		{ TEXT("ELEC-POS-TERM"), TEXT("VENDOR_ELEC"), TEXT("Dual-Screen Countertop POS Terminal"), ECountyMarketOSCategory::Electronics, 38000, 59900, 35, 3, 5, 4.1f },
		{ TEXT("ELEC-WIFI-PRO"), TEXT("VENDOR_ELEC"), TEXT("Commercial Wi-Fi 7 Access Point"), ECountyMarketOSCategory::Electronics, 16500, 26900, 50, 2, 4, 1.2f },
		{ TEXT("ELEC-CAM-4K"), TEXT("VENDOR_ELEC"), TEXT("PoE 4K Dome Security Camera"), ECountyMarketOSCategory::Electronics, 10800, 18500, 70, 2, 4, 0.9f },
		{ TEXT("ELEC-LED-PANEL"), TEXT("VENDOR_ELEC"), TEXT("2x4 Troffer LED Ceiling Panel (4pk)"), ECountyMarketOSCategory::Electronics, 13400, 21900, 80, 2, 4, 12.6f },
		// Medical (4)
		{ TEXT("MED-GLOVE-CS"), TEXT("VENDOR_MED"), TEXT("Nitrile Exam Gloves Case (1000 ct)"), ECountyMarketOSCategory::Medical, 5800, 9200, 160, 1, 4, 6.2f },
		{ TEXT("MED-FIRSTAID-PRO"), TEXT("VENDOR_MED"), TEXT("OSHA Trauma First-Aid Cabinet"), ECountyMarketOSCategory::Medical, 8900, 14800, 45, 2, 5, 5.8f },
		{ TEXT("MED-MASK-BOX"), TEXT("VENDOR_MED"), TEXT("N95 Respirator Carton (240 ct)"), ECountyMarketOSCategory::Medical, 7200, 11800, 100, 1, 4, 3.1f },
		{ TEXT("MED-THERM-IR"), TEXT("VENDOR_MED"), TEXT("Clinical Infrared Thermometer"), ECountyMarketOSCategory::Medical, 4100, 6900, 80, 1, 4, 0.4f },
		// Fuel & Energy (4)
		{ TEXT("FUEL-DIESEL-55"), TEXT("VENDOR_FUEL"), TEXT("Ultra-Low Sulfur Diesel Drum (55 gal)"), ECountyMarketOSCategory::FuelEnergy, 19500, 26800, 60, 1, 4, 178.0f },
		{ TEXT("FUEL-GAS-87-55"), TEXT("VENDOR_FUEL"), TEXT("Regular 87 Octane Drum (55 gal)"), ECountyMarketOSCategory::FuelEnergy, 17800, 24500, 65, 1, 3, 155.0f },
		{ TEXT("FUEL-PROPANE-TK"), TEXT("VENDOR_FUEL"), TEXT("Refillable Propane Cylinder (100 lb)"), ECountyMarketOSCategory::FuelEnergy, 11500, 17200, 55, 2, 4, 77.0f },
		{ TEXT("FUEL-SOLAR-PNL"), TEXT("VENDOR_FUEL"), TEXT("Monocrystalline 450W Solar Panel"), ECountyMarketOSCategory::FuelEnergy, 18500, 29500, 40, 4, 5, 23.5f },
		// Hospitality (4)
		{ TEXT("HOSP-LINEN-Q"), TEXT("VENDOR_HOSP"), TEXT("Percale Queen Sheet Set (6-pack)"), ECountyMarketOSCategory::Hospitality, 9400, 14900, 90, 2, 4, 11.2f },
		{ TEXT("HOSP-TOWEL-CS"), TEXT("VENDOR_HOSP"), TEXT("Plush Bath Towel Bale (24 ct)"), ECountyMarketOSCategory::Hospitality, 11200, 17400, 75, 2, 5, 16.5f },
		{ TEXT("HOSP-AMENITY-K"), TEXT("VENDOR_HOSP"), TEXT("Guest Bath Amenity Kit (200 ct)"), ECountyMarketOSCategory::Hospitality, 6400, 10800, 130, 1, 4, 8.9f },
		{ TEXT("HOSP-CLEAN-GAL"), TEXT("VENDOR_HOSP"), TEXT("Commercial Sanitizer Case (4x1 gal)"), ECountyMarketOSCategory::Hospitality, 3800, 6400, 140, 1, 4, 16.0f },
		// Packaging (4)
		{ TEXT("PACK-BOX-18"), TEXT("VENDOR_PACK"), TEXT("Heavy-Wall Corrugated Box (25 ct)"), ECountyMarketOSCategory::Packaging, 3200, 5400, 220, 1, 3, 15.0f },
		{ TEXT("PACK-PALLET-WD"), TEXT("VENDOR_PACK"), TEXT("Heat-Treated GMA Wood Pallet (5 ct)"), ECountyMarketOSCategory::Packaging, 6500, 10500, 110, 2, 4, 95.0f },
		{ TEXT("PACK-WRAP-4"), TEXT("VENDOR_PACK"), TEXT("Machine Stretch Film Roll (4 ct)"), ECountyMarketOSCategory::Packaging, 4900, 8200, 150, 1, 4, 18.4f },
		{ TEXT("PACK-LABEL-TH"), TEXT("VENDOR_PACK"), TEXT("Thermal Shipping Labels (12 rolls)"), ECountyMarketOSCategory::Packaging, 2900, 4900, 180, 1, 4, 4.6f },
		// Office & Civic (4)
		{ TEXT("CIVIC-PAPER-CS"), TEXT("VENDOR_CIVIC"), TEXT("Copy Paper Case (5000 sheets)"), ECountyMarketOSCategory::OfficeCivic, 3400, 5200, 200, 1, 3, 22.6f },
		{ TEXT("CIVIC-TONER-BK"), TEXT("VENDOR_CIVIC"), TEXT("High-Yield Laser Toner Cartridge"), ECountyMarketOSCategory::OfficeCivic, 6200, 10400, 95, 2, 4, 1.8f },
		{ TEXT("CIVIC-CHAIR-ERG"), TEXT("VENDOR_CIVIC"), TEXT("Ergonomic Mesh Task Chair"), ECountyMarketOSCategory::OfficeCivic, 16500, 27900, 40, 3, 5, 17.5f },
		{ TEXT("CIVIC-FILING-4"), TEXT("VENDOR_CIVIC"), TEXT("Locking 4-Drawer Steel File Cabinet"), ECountyMarketOSCategory::OfficeCivic, 21000, 34900, 30, 3, 4, 48.0f }
	};

	for (const FSeedSku& S : Skus)
	{
		FCountyMarketOSSKU Sku;
		Sku.SkuId = FName(S.Id);
		Sku.VendorId = S.Vendor;
		Sku.DisplayName = S.Name;
		Sku.Category = S.Cat;
		Sku.UnitCostCents = S.CostCents;
		Sku.ReferencePriceCents = S.RefPriceCents;
		Sku.CurrentPriceCents = S.RefPriceCents;
		Sku.AvailableStock = S.Stock;
		Sku.ReservedStock = 0;
		Sku.EmaDemand = FMath::Max(4.0f, static_cast<float>(S.Stock) * 0.12f);
		Sku.LeadTimeDays = S.LeadDays;
		Sku.QualityTier = S.Quality;
		Sku.UnitWeightKg = S.WeightKg;
		Sku.TaxRateBps = DefaultSalesTaxBps;
		Catalog.Add(Sku.SkuId, Sku);
	}
}

void UCountyBankingAndMarketplaceOSSubsystem::SeedDefaultContacts()
{
	auto AddC = [this](const TCHAR* Id, const TCHAR* Name, const TCHAR* Role, const TCHAR* Phone, const TCHAR* Email, bool bFav)
	{
		FCountyMarketOSContact C;
		C.ContactId = Id;
		C.DisplayName = Name;
		C.RoleOrCompany = Role;
		C.PhoneNumber = Phone;
		C.EmailAddress = Email;
		C.bFavorite = bFav;
		Contacts.Add(C.ContactId, C);
	};

	AddC(TEXT("ECBN_DESK"), TEXT("Avery Shah"), TEXT("County Community Bank"), TEXT("555-0100"), TEXT("ashah@countybank.ec"), true);
	AddC(TEXT("FREIGHT_DISP"), TEXT("Milo Grant"), TEXT("Grand Drive Freight Dispatch"), TEXT("555-0114"), TEXT("dispatch@granddrive.ec"), true);
	AddC(TEXT("VENDOR_AUTO"), TEXT("Heartland Wholesale"), TEXT("Automotive Supply"), TEXT("555-0122"), TEXT("orders@heartlandauto.ec"), false);
	AddC(TEXT("VENDOR_DINE"), TEXT("Culinary Supply Desk"), TEXT("Food & Kitchen Wholesale"), TEXT("555-0138"), TEXT("sales@enterpriseculinary.ec"), false);
	AddC(TEXT("MAYOR_OFFICE"), TEXT("Maya Chen"), TEXT("County Town Hall"), TEXT("555-0199"), TEXT("mayor@enterprisecounty.gov"), true);
	AddC(TEXT("INSURANCE_ADJ"), TEXT("County Mutual Claims"), TEXT("Insurance & Risk"), TEXT("555-0144"), TEXT("claims@countymutual.ec"), false);
	AddC(TEXT("TAX_OFFICE"), TEXT("Cora Wynn"), TEXT("County Revenue Office"), TEXT("555-0177"), TEXT("revenue@enterprisecounty.gov"), false);
}

void UCountyBankingAndMarketplaceOSSubsystem::AdvanceGameDays(int32 NumDays)
{
	if (NumDays <= 0)
	{
		return;
	}

	for (int32 i = 0; i < NumDays; ++i)
	{
		CurrentGameDay += 1;

		// Reset daily outgoing transfer trackers.
		for (auto& Pair : Accounts)
		{
			Pair.Value.SentTodayCents = 0;
		}

		AccrueSavingsInterestDays(1);
		ProcessDailyLoanMaintenance();
		ProcessDailyInsuranceBilling();
		StepExchangeMarketDay();
		RepriceMarketplaceDaily();
	}
}

// ============================================================================
// BANKING & DOUBLE-ENTRY LEDGER
// ============================================================================

FString UCountyBankingAndMarketplaceOSSubsystem::OpenAccount(
	const FString& OwnerId,
	const FString& Label,
	ECountyBankOSAccountType AccountType,
	int64 OpeningDepositCents,
	int32 ApyBasisPoints)
{
	const FString AccountId = NextId(TEXT("ACCT"));
	FCountyBankOSAccount Acct;
	Acct.AccountId = AccountId;
	Acct.OwnerId = OwnerId;
	Acct.Label = Label;
	Acct.AccountType = AccountType;
	Acct.BalanceCents = FMath::Max<int64>(0, FMath::Min(OpeningDepositCents, MaxSafeBalanceCents));
	Acct.HeldCents = 0;
	Acct.ApyBasisPoints = ApyBasisPoints > 0 ? ApyBasisPoints : (AccountType == ECountyBankOSAccountType::Savings ? 425 : 0);
	Acct.DailyTransferLimitCents = (AccountType == ECountyBankOSAccountType::BusinessOperating || AccountType == ECountyBankOSAccountType::BrokerageCash)
		? 25'000'000LL
		: 5'000'000LL;
	Acct.OpenedGameDay = CurrentGameDay;

	Accounts.Add(AccountId, Acct);

	// Update credit profile account diversity if this is a user account.
	if (!OwnerId.StartsWith(TEXT("COUNTY_")) && !OwnerId.StartsWith(TEXT("ECBN_")))
	{
		FCountyBankOSCreditProfile& Profile = CreditProfiles.FindOrAdd(OwnerId);
		Profile.OwnerId = OwnerId;
		TSet<ECountyBankOSAccountType> Types;
		for (const auto& Pair : Accounts)
		{
			if (Pair.Value.OwnerId == OwnerId && !Pair.Value.bClosed)
			{
				Types.Add(Pair.Value.AccountType);
			}
		}
		Profile.DistinctAccountTypes = FMath::Max(1, Types.Num());
	}

	return AccountId;
}

bool UCountyBankingAndMarketplaceOSSubsystem::GetAccount(const FString& AccountId, FCountyBankOSAccount& OutAccount) const
{
	if (const FCountyBankOSAccount* Found = Accounts.Find(AccountId))
	{
		OutAccount = *Found;
		return true;
	}
	return false;
}

int64 UCountyBankingAndMarketplaceOSSubsystem::GetAccountBalanceCents(const FString& AccountId) const
{
	const FCountyBankOSAccount* Found = Accounts.Find(AccountId);
	return Found ? Found->BalanceCents : 0;
}

bool UCountyBankingAndMarketplaceOSSubsystem::SetAccountFrozen(const FString& AccountId, bool bFrozen)
{
	if (FCountyBankOSAccount* Found = Accounts.Find(AccountId))
	{
		Found->bFrozen = bFrozen;
		return true;
	}
	return false;
}

bool UCountyBankingAndMarketplaceOSSubsystem::CloseAccount(const FString& AccountId, const FString& SweepToAccountId)
{
	FCountyBankOSAccount* Found = Accounts.Find(AccountId);
	if (!Found || Found->bClosed || Found->HeldCents > 0)
	{
		return false;
	}

	if (Found->BalanceCents > 0)
	{
		if (SweepToAccountId.IsEmpty() || SweepToAccountId == AccountId)
		{
			return false;
		}
		const FCountyBankOSTransferReceipt R = ExecuteTransferInternal(
			AccountId,
			SweepToAccountId,
			Found->BalanceCents,
			0,
			ECountyBankOSTransferRail::Internal,
			TEXT("CLOSE-") + AccountId,
			TEXT("Account closure sweep"),
			true);
		if (!R.bSuccess)
		{
			return false;
		}
	}

	Found->bClosed = true;
	return true;
}

TArray<FCountyBankOSAccount> UCountyBankingAndMarketplaceOSSubsystem::GetAccountsForOwner(const FString& OwnerId) const
{
	TArray<FCountyBankOSAccount> Result;
	for (const auto& Pair : Accounts)
	{
		if (Pair.Value.OwnerId == OwnerId)
		{
			Result.Add(Pair.Value);
		}
	}
	return Result;
}

FCountyBankOSTransferReceipt UCountyBankingAndMarketplaceOSSubsystem::ExecuteTransferInternal(
	const FString& FromAccountId,
	const FString& ToAccountId,
	int64 AmountCents,
	int64 FeeCents,
	ECountyBankOSTransferRail Rail,
	const FString& IdempotencyKey,
	const FString& Memo,
	bool bBypassFrozenCheck)
{
	FCountyBankOSTransferReceipt Receipt;
	Receipt.IdempotencyKey = IdempotencyKey;
	Receipt.FromAccountId = FromAccountId;
	Receipt.ToAccountId = ToAccountId;
	Receipt.Rail = Rail;
	Receipt.PrincipalCents = AmountCents;
	Receipt.FeeCents = FeeCents;
	Receipt.GameDay = CurrentGameDay;
	Receipt.Memo = Memo;

	// Idempotent deduplication check BEFORE mutating any state.
	if (!IdempotencyKey.IsEmpty())
	{
		if (const int32* ExistingIdx = TransferIndexByIdempotency.Find(IdempotencyKey))
		{
			Receipt = TransferHistory[*ExistingIdx];
			Receipt.bWasDuplicateIdempotentHit = true;
			return Receipt;
		}
	}

	if (AmountCents <= 0 || FeeCents < 0)
	{
		Receipt.ErrorMessage = TEXT("Transfer amount must be positive and fee non-negative.");
		return Receipt;
	}
	if (FromAccountId == ToAccountId)
	{
		Receipt.ErrorMessage = TEXT("Source and destination accounts must differ.");
		return Receipt;
	}

	FCountyBankOSAccount* From = Accounts.Find(FromAccountId);
	FCountyBankOSAccount* To = Accounts.Find(ToAccountId);
	if (!From || !To)
	{
		Receipt.ErrorMessage = TEXT("Account not found.");
		return Receipt;
	}
	if (From->bClosed || To->bClosed)
	{
		Receipt.ErrorMessage = TEXT("One or more accounts are closed.");
		return Receipt;
	}
	if (!bBypassFrozenCheck && (From->bFrozen || To->bFrozen))
	{
		Receipt.ErrorMessage = TEXT("One or more accounts are frozen.");
		return Receipt;
	}

	const int64 TotalDebit = AmountCents + FeeCents;
	if (From->GetAvailableCents() < TotalDebit)
	{
		Receipt.ErrorMessage = TEXT("Insufficient available funds.");
		return Receipt;
	}
	if (!bBypassFrozenCheck && From->DailyTransferLimitCents > 0 && (From->SentTodayCents + TotalDebit) > From->DailyTransferLimitCents)
	{
		Receipt.ErrorMessage = TEXT("Daily transfer limit exceeded.");
		return Receipt;
	}
	if (To->BalanceCents > MaxSafeBalanceCents - AmountCents)
	{
		Receipt.ErrorMessage = TEXT("Destination balance cap exceeded.");
		return Receipt;
	}

	From->BalanceCents -= TotalDebit;
	From->SentTodayCents += TotalDebit;
	To->BalanceCents += AmountCents;

	FCountyBankOSLedgerLine DebitLine;
	DebitLine.AccountId = FromAccountId;
	DebitLine.DebitCents = TotalDebit;
	DebitLine.Memo = Memo;
	Receipt.LedgerLines.Add(DebitLine);

	FCountyBankOSLedgerLine CreditLine;
	CreditLine.AccountId = ToAccountId;
	CreditLine.CreditCents = AmountCents;
	CreditLine.Memo = Memo;
	Receipt.LedgerLines.Add(CreditLine);

	if (FeeCents > 0)
	{
		if (FCountyBankOSAccount* FeeAcct = Accounts.Find(FeeIncomeAccountId))
		{
			FeeAcct->BalanceCents += FeeCents;
		}
		FCountyBankOSLedgerLine FeeLine;
		FeeLine.AccountId = FeeIncomeAccountId;
		FeeLine.CreditCents = FeeCents;
		FeeLine.Memo = TEXT("Transfer fee");
		Receipt.LedgerLines.Add(FeeLine);
	}

	Receipt.bSuccess = true;
	Receipt.TransactionId = NextId(TEXT("TX"));
	Receipt.FromBalanceAfterCents = From->BalanceCents;
	Receipt.ToBalanceAfterCents = To->BalanceCents;

	const int32 NewIndex = TransferHistory.Add(Receipt);
	TransferIndexByTxId.Add(Receipt.TransactionId, NewIndex);
	if (!IdempotencyKey.IsEmpty())
	{
		TransferIndexByIdempotency.Add(IdempotencyKey, NewIndex);
	}

	return Receipt;
}

FCountyBankOSTransferReceipt UCountyBankingAndMarketplaceOSSubsystem::TransferFunds(
	const FString& FromAccountId,
	const FString& ToAccountId,
	int64 AmountCents,
	ECountyBankOSTransferRail Rail,
	const FString& IdempotencyKey,
	const FString& Memo)
{
	int64 FeeCents = 0;
	if (Rail == ECountyBankOSTransferRail::ACH) { FeeCents = AchFeeCents; }
	else if (Rail == ECountyBankOSTransferRail::Wire) { FeeCents = WireFeeCents; }

	return ExecuteTransferInternal(FromAccountId, ToAccountId, AmountCents, FeeCents, Rail, IdempotencyKey, Memo, false);
}

FCountyBankOSTransferReceipt UCountyBankingAndMarketplaceOSSubsystem::ReverseTransfer(const FString& TransactionId, const FString& Reason)
{
	FCountyBankOSTransferReceipt Fail;
	const int32* Idx = TransferIndexByTxId.Find(TransactionId);
	if (!Idx)
	{
		Fail.ErrorMessage = TEXT("Transaction not found.");
		return Fail;
	}

	FCountyBankOSTransferReceipt& Orig = TransferHistory[*Idx];
	if (!Orig.bSuccess || Orig.bReversed)
	{
		Fail.ErrorMessage = TEXT("Transaction cannot be reversed.");
		return Fail;
	}

	const FCountyBankOSTransferReceipt Rev = ExecuteTransferInternal(
		Orig.ToAccountId,
		Orig.FromAccountId,
		Orig.PrincipalCents,
		0,
		ECountyBankOSTransferRail::Internal,
		TEXT("REV-") + TransactionId,
		TEXT("Reversal: ") + Reason,
		true);

	if (Rev.bSuccess)
	{
		Orig.bReversed = true;
	}
	return Rev;
}

int64 UCountyBankingAndMarketplaceOSSubsystem::AccrueSavingsInterestDays(int32 NumDays)
{
	if (NumDays <= 0)
	{
		return 0;
	}

	int64 TotalPaidCents = 0;
	TArray<FString> Keys;
	Accounts.GetKeys(Keys);

	for (const FString& AcctId : Keys)
	{
		FCountyBankOSAccount* Acct = Accounts.Find(AcctId);
		if (!Acct || Acct->bClosed || Acct->ApyBasisPoints <= 0 || Acct->BalanceCents <= 0)
		{
			continue;
		}
		if (AcctId == BankReserveAccountId)
		{
			continue;
		}

		// Daily compounding using APY basis points: (1 + apy)^(days/365) - 1
		const double Apy = static_cast<double>(Acct->ApyBasisPoints) / 10000.0;
		const double GrowthFactor = FMath::Pow(1.0 + Apy, static_cast<double>(NumDays) / 365.0) - 1.0;
		const int64 InterestCents = RoundHalfToEven(static_cast<double>(Acct->BalanceCents) * GrowthFactor);
		if (InterestCents <= 0)
		{
			continue;
		}

		const FCountyBankOSTransferReceipt R = ExecuteTransferInternal(
			BankReserveAccountId,
			AcctId,
			InterestCents,
			0,
			ECountyBankOSTransferRail::Interest,
			FString::Printf(TEXT("INT-%s-%d-%d"), *AcctId, CurrentGameDay, NumDays),
			TEXT("Savings APY interest accrual"),
			true);
		if (R.bSuccess)
		{
			TotalPaidCents += InterestCents;
		}
	}

	return TotalPaidCents;
}

bool UCountyBankingAndMarketplaceOSSubsystem::VerifyAllLedgerEntriesBalanced() const
{
	for (const FCountyBankOSTransferReceipt& R : TransferHistory)
	{
		if (!R.bSuccess)
		{
			continue;
		}
		int64 SumDebits = 0;
		int64 SumCredits = 0;
		for (const FCountyBankOSLedgerLine& Line : R.LedgerLines)
		{
			if (Line.DebitCents < 0 || Line.CreditCents < 0)
			{
				return false;
			}
			SumDebits += Line.DebitCents;
			SumCredits += Line.CreditCents;
		}
		if (SumDebits != SumCredits)
		{
			return false;
		}
	}
	return true;
}

// ============================================================================
// CREDIT SCORE ENGINE (300..850)
// ============================================================================

ECountyBankOSCreditTier UCountyBankingAndMarketplaceOSSubsystem::ClassifyCreditTier(int32 Score)
{
	if (Score >= 800) { return ECountyBankOSCreditTier::Excellent; }
	if (Score >= 740) { return ECountyBankOSCreditTier::VeryGood; }
	if (Score >= 670) { return ECountyBankOSCreditTier::Good; }
	if (Score >= 580) { return ECountyBankOSCreditTier::Fair; }
	return ECountyBankOSCreditTier::Poor;
}

void UCountyBankingAndMarketplaceOSSubsystem::UpdateRevolvingUsage(const FString& OwnerId, int64 BalanceCents, int64 LimitCents)
{
	FCountyBankOSCreditProfile& P = CreditProfiles.FindOrAdd(OwnerId);
	P.OwnerId = OwnerId;
	P.RevolvingBalanceCents = FMath::Max<int64>(0, BalanceCents);
	P.RevolvingLimitCents = FMath::Max<int64>(10000, LimitCents);
	EvaluateCreditScore(OwnerId);
}

int32 UCountyBankingAndMarketplaceOSSubsystem::RecordHardInquiry(const FString& OwnerId, const FString& Reason)
{
	FCountyBankOSCreditProfile& P = CreditProfiles.FindOrAdd(OwnerId);
	P.OwnerId = OwnerId;
	P.HardInquiriesLastYear += 1;
	const FCountyBankOSCreditProfile Updated = EvaluateCreditScore(OwnerId);
	UE_LOG(LogCountyBankMarketOS, Log, TEXT("Hard inquiry for %s (%s): score now %d"), *OwnerId, *Reason, Updated.Score);
	return Updated.Score;
}

void UCountyBankingAndMarketplaceOSSubsystem::RecordBankruptcy(const FString& OwnerId)
{
	FCountyBankOSCreditProfile& P = CreditProfiles.FindOrAdd(OwnerId);
	P.OwnerId = OwnerId;
	P.BankruptcyCount += 1;
	P.LastBankruptcyGameDay = CurrentGameDay;
	EvaluateCreditScore(OwnerId);
	PushSystemNotification(OwnerId, ECountyMarketOSMessageChannel::BankAlert, TEXT("Bankruptcy Recorded"),
		TEXT("A bankruptcy public record has been posted to your county credit file."));
}

FCountyBankOSCreditProfile UCountyBankingAndMarketplaceOSSubsystem::EvaluateCreditScore(const FString& OwnerId)
{
	FCountyBankOSCreditProfile& P = CreditProfiles.FindOrAdd(OwnerId);
	P.OwnerId = OwnerId;

	// Refresh oldest account age from real accounts.
	int32 OldestAge = P.OldestAccountAgeDays;
	for (const auto& Pair : Accounts)
	{
		if (Pair.Value.OwnerId == OwnerId && !Pair.Value.bClosed)
		{
			OldestAge = FMath::Max(OldestAge, FMath::Max(0, CurrentGameDay - Pair.Value.OpenedGameDay));
		}
	}
	P.OldestAccountAgeDays = OldestAge;

	// Base 300 + up to 550 distributed by standard weights:
	// Payment History 35% (192 pts), Utilization 30% (165 pts), Age 15% (83 pts),
	// Hard Inquiries 10% (55 pts), Mix & Public Records 10% (55 pts, minus penalties).
	const int32 TotalPayments = P.OnTimePayments + P.LatePayments + P.MissedPayments;
	if (TotalPayments == 0)
	{
		P.PaymentHistoryPoints = 150;
	}
	else
	{
		const float OnTimeRate = static_cast<float>(P.OnTimePayments) / static_cast<float>(TotalPayments);
		const int32 BaseHist = FMath::RoundToInt(OnTimeRate * 192.0f);
		const int32 Penalty = P.LatePayments * 14 + P.MissedPayments * 35;
		P.PaymentHistoryPoints = FMath::Clamp(BaseHist - Penalty, 0, 192);
	}

	P.UtilizationRatio = P.RevolvingLimitCents > 0
		? static_cast<float>(P.RevolvingBalanceCents) / static_cast<float>(P.RevolvingLimitCents)
		: 0.0f;
	if (P.UtilizationRatio <= 0.01f) { P.UtilizationPoints = 160; }
	else if (P.UtilizationRatio <= 0.10f) { P.UtilizationPoints = 165; }
	else if (P.UtilizationRatio <= 0.30f) { P.UtilizationPoints = FMath::RoundToInt(165.0f - (P.UtilizationRatio - 0.10f) * 180.0f); }
	else if (P.UtilizationRatio <= 0.75f) { P.UtilizationPoints = FMath::RoundToInt(129.0f - (P.UtilizationRatio - 0.30f) * 190.0f); }
	else { P.UtilizationPoints = FMath::Clamp(FMath::RoundToInt(43.0f - (P.UtilizationRatio - 0.75f) * 170.0f), 0, 43); }

	P.AgePoints = FMath::Clamp(FMath::RoundToInt((static_cast<float>(P.OldestAccountAgeDays) / 2555.0f) * 83.0f), 12, 83);
	P.InquiryPoints = FMath::Clamp(55 - (P.HardInquiriesLastYear * 11), 0, 55);

	int32 MixPts = FMath::Clamp(P.DistinctAccountTypes * 14, 14, 55);
	if (P.BankruptcyCount > 0 && P.LastBankruptcyGameDay >= 0)
	{
		const int32 DaysSince = FMath::Max(0, CurrentGameDay - P.LastBankruptcyGameDay);
		// Bankruptcy penalty decays linearly over 7 in-game years (2555 days).
		const float Decay = FMath::Clamp(1.0f - (static_cast<float>(DaysSince) / 2555.0f), 0.15f, 1.0f);
		MixPts -= FMath::RoundToInt(220.0f * Decay * static_cast<float>(P.BankruptcyCount));
	}
	P.MixAndPenaltyPoints = MixPts;

	P.Score = FMath::Clamp(300 + P.PaymentHistoryPoints + P.UtilizationPoints + P.AgePoints + P.InquiryPoints + P.MixAndPenaltyPoints, 300, 850);
	P.Tier = ClassifyCreditTier(P.Score);
	return P;
}

// ============================================================================
// LOANS & MORTGAGES
// ============================================================================

int64 UCountyBankingAndMarketplaceOSSubsystem::ComputeMonthlyInstallmentCents(int64 PrincipalCents, int32 AprBasisPoints, int32 TermMonths)
{
	if (PrincipalCents <= 0 || TermMonths <= 0)
	{
		return 0;
	}
	if (AprBasisPoints <= 0)
	{
		return (PrincipalCents + TermMonths - 1) / TermMonths;
	}

	const double MonthlyRate = (static_cast<double>(AprBasisPoints) / 10000.0) / 12.0;
	const double Factor = FMath::Pow(1.0 + MonthlyRate, static_cast<double>(TermMonths));
	const double Payment = static_cast<double>(PrincipalCents) * (MonthlyRate * Factor) / (Factor - 1.0);
	return FMath::Max<int64>(1, RoundHalfToEven(Payment));
}

TArray<FCountyBankOSAmortizationRow> UCountyBankingAndMarketplaceOSSubsystem::BuildAmortizationSchedule(
	int64 PrincipalCents,
	int32 AprBasisPoints,
	int32 TermMonths,
	int32 StartGameDay)
{
	TArray<FCountyBankOSAmortizationRow> Rows;
	if (PrincipalCents <= 0 || TermMonths <= 0)
	{
		return Rows;
	}

	const int64 FixedPayment = ComputeMonthlyInstallmentCents(PrincipalCents, AprBasisPoints, TermMonths);
	const double MonthlyRate = (static_cast<double>(FMath::Max(0, AprBasisPoints)) / 10000.0) / 12.0;
	int64 Balance = PrincipalCents;

	Rows.Reserve(TermMonths);
	for (int32 M = 1; M <= TermMonths; ++M)
	{
		FCountyBankOSAmortizationRow Row;
		Row.InstallmentNumber = M;
		Row.DueGameDay = StartGameDay + (M * 30);

		const int64 Interest = RoundHalfToEven(static_cast<double>(Balance) * MonthlyRate);
		int64 Principal = FixedPayment - Interest;
		if (M == TermMonths || Principal >= Balance)
		{
			// Exact final-payment penny reconciliation so remaining balance hits 0.
			Principal = Balance;
		}
		if (Principal < 0) { Principal = 0; }

		Row.InterestCents = Interest;
		Row.PrincipalCents = Principal;
		Row.PaymentCents = Principal + Interest;
		Balance -= Principal;
		Row.RemainingPrincipalCents = Balance;
		Row.bPaid = false;
		Rows.Add(Row);
	}
	return Rows;
}

FString UCountyBankingAndMarketplaceOSSubsystem::OriginateLoan(
	const FString& BorrowerOwnerId,
	const FString& LinkedAccountId,
	ECountyBankOSLoanType LoanType,
	int64 PrincipalCents,
	int32 TermMonths,
	const FString& CollateralDescription,
	FString& OutError)
{
	if (PrincipalCents <= 0 || TermMonths <= 0 || TermMonths > 360)
	{
		OutError = TEXT("Invalid loan principal or term.");
		return FString();
	}
	if (!Accounts.Contains(LinkedAccountId))
	{
		OutError = TEXT("Linked deposit account not found.");
		return FString();
	}

	const FCountyBankOSCreditProfile Profile = EvaluateCreditScore(BorrowerOwnerId);
	if (LoanType == ECountyBankOSLoanType::CommercialMortgage && Profile.Score < 580)
	{
		OutError = TEXT("Credit score below commercial mortgage minimum (580).");
		return FString();
	}
	if (Profile.BankruptcyCount > 0 && PrincipalCents > 25'000'000LL)
	{
		OutError = TEXT("Recent bankruptcy limits single loan exposure to $250,000.");
		return FString();
	}

	RecordHardInquiry(BorrowerOwnerId, TEXT("Loan origination"));
	const int32 AprBps = GetDefaultLoanAprBps(LoanType, Profile.Score);
	const FString LoanId = NextId(TEXT("LOAN"));

	const FCountyBankOSTransferReceipt Disb = ExecuteTransferInternal(
		BankReserveAccountId,
		LinkedAccountId,
		PrincipalCents,
		0,
		ECountyBankOSTransferRail::LoanDisbursement,
		TEXT("DISB-") + LoanId,
		TEXT("Loan proceeds disbursement"),
		true);
	if (!Disb.bSuccess)
	{
		OutError = Disb.ErrorMessage;
		return FString();
	}

	FCountyBankOSLoan Loan;
	Loan.LoanId = LoanId;
	Loan.BorrowerOwnerId = BorrowerOwnerId;
	Loan.LinkedAccountId = LinkedAccountId;
	Loan.LoanType = LoanType;
	Loan.Status = ECountyBankOSLoanStatus::Active;
	Loan.OriginalPrincipalCents = PrincipalCents;
	Loan.RemainingPrincipalCents = PrincipalCents;
	Loan.AprBasisPoints = AprBps;
	Loan.TermMonths = TermMonths;
	Loan.MonthlyPaymentCents = ComputeMonthlyInstallmentCents(PrincipalCents, AprBps, TermMonths);
	Loan.OriginatedGameDay = CurrentGameDay;
	Loan.NextDueGameDay = CurrentGameDay + 30;
	Loan.CollateralDescription = CollateralDescription;
	Loan.Schedule = BuildAmortizationSchedule(PrincipalCents, AprBps, TermMonths, CurrentGameDay);

	Loans.Add(LoanId, Loan);

	AddCalendarEvent(
		FString::Printf(TEXT("Loan Payment Due (%s)"), *LoanId),
		TEXT("Auto-draft or manual payment required before grace period ends."),
		ECountyMarketOSCalendarCategory::LoanPayment,
		Loan.NextDueGameDay,
		540,
		30);

	return LoanId;
}

bool UCountyBankingAndMarketplaceOSSubsystem::GetLoan(const FString& LoanId, FCountyBankOSLoan& OutLoan) const
{
	if (const FCountyBankOSLoan* Found = Loans.Find(LoanId))
	{
		OutLoan = *Found;
		return true;
	}
	return false;
}

bool UCountyBankingAndMarketplaceOSSubsystem::MakeLoanPayment(const FString& LoanId, int64 PaymentCents, const FString& IdempotencyKey, FString& OutError)
{
	FCountyBankOSLoan* Loan = Loans.Find(LoanId);
	if (!Loan || Loan->Status == ECountyBankOSLoanStatus::PaidOff)
	{
		OutError = TEXT("Loan not active.");
		return false;
	}
	if (PaymentCents <= 0)
	{
		OutError = TEXT("Payment must be positive.");
		return false;
	}

	const FCountyBankOSTransferReceipt Receipt = ExecuteTransferInternal(
		Loan->LinkedAccountId,
		BankReserveAccountId,
		PaymentCents,
		0,
		ECountyBankOSTransferRail::LoanPayment,
		IdempotencyKey,
		TEXT("Loan payment ") + LoanId,
		false);
	if (!Receipt.bSuccess)
	{
		OutError = Receipt.ErrorMessage;
		return false;
	}
	if (Receipt.bWasDuplicateIdempotentHit)
	{
		return true;
	}

	int64 Remaining = PaymentCents;
	// 1. Pay accrued late fees first.
	const int64 FeePaid = FMath::Min(Remaining, Loan->AccruedFeesCents);
	Loan->AccruedFeesCents -= FeePaid;
	Remaining -= FeePaid;

	// 2. Apply against next unpaid scheduled installment or direct principal payoff.
	for (FCountyBankOSAmortizationRow& Row : Loan->Schedule)
	{
		if (Row.bPaid)
		{
			continue;
		}
		if (Remaining >= Row.PaymentCents)
		{
			Remaining -= Row.PaymentCents;
			Loan->RemainingPrincipalCents = FMath::Max<int64>(0, Loan->RemainingPrincipalCents - Row.PrincipalCents);
			Row.bPaid = true;
			Loan->NextDueGameDay += 30;
			Loan->DaysPastDue = 0;
			Loan->MissedInstallments = FMath::Max(0, Loan->MissedInstallments - 1);
			CreditProfiles.FindOrAdd(Loan->BorrowerOwnerId).OnTimePayments += 1;
		}
		else
		{
			break;
		}
	}

	// Extra principal prepayment.
	if (Remaining > 0 && Loan->RemainingPrincipalCents > 0)
	{
		const int64 ExtraPrincipal = FMath::Min(Remaining, Loan->RemainingPrincipalCents);
		Loan->RemainingPrincipalCents -= ExtraPrincipal;
	}

	if (Loan->RemainingPrincipalCents <= 0 && Loan->AccruedFeesCents <= 0)
	{
		Loan->RemainingPrincipalCents = 0;
		Loan->Status = ECountyBankOSLoanStatus::PaidOff;
	}
	else if (Loan->DaysPastDue == 0)
	{
		Loan->Status = ECountyBankOSLoanStatus::Active;
	}

	EvaluateCreditScore(Loan->BorrowerOwnerId);
	return true;
}

void UCountyBankingAndMarketplaceOSSubsystem::ProcessDailyLoanMaintenance()
{
	TArray<FString> LoanIds;
	Loans.GetKeys(LoanIds);

	for (const FString& LoanId : LoanIds)
	{
		FCountyBankOSLoan* Loan = Loans.Find(LoanId);
		if (!Loan || Loan->Status == ECountyBankOSLoanStatus::PaidOff)
		{
			continue;
		}

		// Autopay attempt on exact due date.
		if (CurrentGameDay == Loan->NextDueGameDay && Loan->bAutopayEnabled)
		{
			FString DummyErr;
			MakeLoanPayment(
				LoanId,
				Loan->MonthlyPaymentCents + Loan->AccruedFeesCents,
				FString::Printf(TEXT("AUTO-%s-%d"), *LoanId, CurrentGameDay),
				DummyErr);
			continue;
		}

		if (CurrentGameDay > Loan->NextDueGameDay)
		{
			Loan->DaysPastDue = CurrentGameDay - Loan->NextDueGameDay;

			// Late fee posted once grace period expires.
			if (Loan->DaysPastDue == LoanGracePeriodDays + 1)
			{
				Loan->AccruedFeesCents += LateLoanFeeCents;
				Loan->MissedInstallments += 1;
				CreditProfiles.FindOrAdd(Loan->BorrowerOwnerId).LatePayments += 1;
				EvaluateCreditScore(Loan->BorrowerOwnerId);
				PushSystemNotification(Loan->BorrowerOwnerId, ECountyMarketOSMessageChannel::BankAlert,
					TEXT("Late Loan Fee Assessed"),
					FString::Printf(TEXT("Loan %s is past grace period. Late fee of $%.2f applied."), *LoanId, LateLoanFeeCents / 100.0));
			}

			if (Loan->DaysPastDue >= 90)
			{
				Loan->Status = ECountyBankOSLoanStatus::DefaultedCollections;
				if (!Loan->bCollectionsWarningIssued)
				{
					Loan->bCollectionsWarningIssued = true;
					CreditProfiles.FindOrAdd(Loan->BorrowerOwnerId).MissedPayments += 1;
					EvaluateCreditScore(Loan->BorrowerOwnerId);
					PushSystemNotification(Loan->BorrowerOwnerId, ECountyMarketOSMessageChannel::BankAlert,
						TEXT("Collections Warning"),
						FString::Printf(TEXT("Loan %s is 90+ days delinquent and escalated to County Collections."), *LoanId));
				}
			}
			else if (Loan->DaysPastDue >= 60) { Loan->Status = ECountyBankOSLoanStatus::Delinquent60; }
			else if (Loan->DaysPastDue >= 30) { Loan->Status = ECountyBankOSLoanStatus::Delinquent30; }
		}
	}
}

// ============================================================================
// INSURANCE POLICIES & CLAIMS
// ============================================================================

FString UCountyBankingAndMarketplaceOSSubsystem::IssueInsurancePolicy(
	const FString& OwnerId,
	const FString& PaymentAccountId,
	ECountyInsuranceType PolicyType,
	int64 CoverageLimitCents,
	int64 DeductibleCents,
	const FString& CoveredAssetRef)
{
	if (!Accounts.Contains(PaymentAccountId) || CoverageLimitCents <= 0)
	{
		return FString();
	}

	const FString PolicyId = NextId(TEXT("POL"));
	const int64 SafeDeductible = FMath::Clamp<int64>(DeductibleCents, 0, CoverageLimitCents / 2);
	const int64 BaseMonthly = ComputeBaseMonthlyInsuranceCents(PolicyType, CoverageLimitCents, SafeDeductible);

	FCountyInsurancePolicy Pol;
	Pol.PolicyId = PolicyId;
	Pol.OwnerId = OwnerId;
	Pol.PaymentAccountId = PaymentAccountId;
	Pol.PolicyType = PolicyType;
	Pol.CoverageLimitCents = CoverageLimitCents;
	Pol.DeductibleCents = SafeDeductible;
	Pol.BaseMonthlyPremiumCents = BaseMonthly;
	Pol.CurrentMonthlyPremiumCents = BaseMonthly;
	Pol.RiskFactorBps = 10000;
	Pol.NextBillingGameDay = CurrentGameDay + 30;
	Pol.bActive = true;
	Pol.CoveredAssetRef = CoveredAssetRef;

	Policies.Add(PolicyId, Pol);

	// Collect first month premium immediately.
	ExecuteTransferInternal(
		PaymentAccountId,
		InsurancePoolAccountId,
		Pol.CurrentMonthlyPremiumCents,
		0,
		ECountyBankOSTransferRail::InsurancePremium,
		TEXT("PREM-INIT-") + PolicyId,
		TEXT("Initial insurance premium"),
		false);

	return PolicyId;
}

bool UCountyBankingAndMarketplaceOSSubsystem::GetInsurancePolicy(const FString& PolicyId, FCountyInsurancePolicy& OutPolicy) const
{
	if (const FCountyInsurancePolicy* Found = Policies.Find(PolicyId))
	{
		OutPolicy = *Found;
		return true;
	}
	return false;
}

FString UCountyBankingAndMarketplaceOSSubsystem::FileInsuranceClaim(
	const FString& PolicyId,
	const FString& IncidentCode,
	int64 ClaimedLossCents,
	const FString& EvidenceSummary,
	FString& OutError)
{
	FCountyInsurancePolicy* Pol = Policies.Find(PolicyId);
	if (!Pol || !Pol->bActive)
	{
		OutError = TEXT("Insurance policy is missing or inactive.");
		return FString();
	}
	if (ClaimedLossCents <= 0)
	{
		OutError = TEXT("Claimed loss must be positive.");
		return FString();
	}

	const FString ClaimId = NextId(TEXT("CLM"));
	FCountyInsuranceClaim Claim;
	Claim.ClaimId = ClaimId;
	Claim.PolicyId = PolicyId;
	Claim.OwnerId = Pol->OwnerId;
	Claim.IncidentCode = IncidentCode;
	Claim.EvidenceSummary = EvidenceSummary;
	Claim.ClaimedLossCents = ClaimedLossCents;
	Claim.FiledGameDay = CurrentGameDay;
	Claim.Status = ECountyInsuranceClaimStatus::UnderReview;

	Pol->ClaimsFiled += 1;
	Claims.Add(ClaimId, Claim);
	return ClaimId;
}

bool UCountyBankingAndMarketplaceOSSubsystem::AdjudicateInsuranceClaim(
	const FString& ClaimId,
	bool bApprove,
	int64 VerifiedLossCents,
	const FString& AdjusterNotes,
	int64& OutPayoutCents)
{
	OutPayoutCents = 0;
	FCountyInsuranceClaim* Claim = Claims.Find(ClaimId);
	if (!Claim || Claim->Status == ECountyInsuranceClaimStatus::Paid || Claim->Status == ECountyInsuranceClaimStatus::Denied)
	{
		return false;
	}
	FCountyInsurancePolicy* Pol = Policies.Find(Claim->PolicyId);
	if (!Pol)
	{
		return false;
	}

	Claim->AdjusterNotes = AdjusterNotes;
	if (!bApprove)
	{
		Claim->Status = ECountyInsuranceClaimStatus::Denied;
		return true;
	}

	const int64 CappedLoss = FMath::Min(FMath::Max<int64>(0, VerifiedLossCents), Pol->CoverageLimitCents);
	const int64 DeductibleApplied = FMath::Min(CappedLoss, Pol->DeductibleCents);
	const int64 NetPayout = FMath::Max<int64>(0, CappedLoss - DeductibleApplied);

	Claim->DeductibleAppliedCents = DeductibleApplied;
	Claim->ApprovedPayoutCents = NetPayout;
	Claim->Status = ECountyInsuranceClaimStatus::Approved;

	if (NetPayout > 0)
	{
		const FCountyBankOSTransferReceipt R = ExecuteTransferInternal(
			InsurancePoolAccountId,
			Pol->PaymentAccountId,
			NetPayout,
			0,
			ECountyBankOSTransferRail::InsurancePayout,
			TEXT("PAYOUT-") + ClaimId,
			TEXT("Insurance claim payout ") + ClaimId,
			true);
		if (!R.bSuccess)
		{
			return false;
		}
		Pol->TotalPaidOutCents += NetPayout;
		OutPayoutCents = NetPayout;
	}

	Claim->Status = ECountyInsuranceClaimStatus::Paid;

	// Risk-adjustment surcharge after paid claims (+12% per paid claim, capped at 2.50x).
	Pol->RiskFactorBps = FMath::Clamp(Pol->RiskFactorBps + 1200, 8000, 25000);
	Pol->CurrentMonthlyPremiumCents = ComputeBpsAmount(Pol->BaseMonthlyPremiumCents, Pol->RiskFactorBps);

	PushSystemNotification(Pol->OwnerId, ECountyMarketOSMessageChannel::BankAlert,
		TEXT("Insurance Claim Paid"),
		FString::Printf(TEXT("Claim %s approved. Payout: $%.2f (deductible $%.2f). New premium: $%.2f/mo."),
			*ClaimId, NetPayout / 100.0, DeductibleApplied / 100.0, Pol->CurrentMonthlyPremiumCents / 100.0));
	return true;
}

void UCountyBankingAndMarketplaceOSSubsystem::ProcessDailyInsuranceBilling()
{
	TArray<FString> Ids;
	Policies.GetKeys(Ids);
	for (const FString& PolId : Ids)
	{
		FCountyInsurancePolicy* Pol = Policies.Find(PolId);
		if (!Pol || !Pol->bActive || CurrentGameDay < Pol->NextBillingGameDay)
		{
			continue;
		}

		const FCountyBankOSTransferReceipt R = ExecuteTransferInternal(
			Pol->PaymentAccountId,
			InsurancePoolAccountId,
			Pol->CurrentMonthlyPremiumCents,
			0,
			ECountyBankOSTransferRail::InsurancePremium,
			FString::Printf(TEXT("PREM-%s-%d"), *PolId, CurrentGameDay),
			TEXT("Monthly insurance premium"),
			false);

		if (R.bSuccess)
		{
			Pol->NextBillingGameDay += 30;
		}
		else
		{
			Pol->bActive = false;
			PushSystemNotification(Pol->OwnerId, ECountyMarketOSMessageChannel::BankAlert,
				TEXT("Policy Lapsed"),
				FString::Printf(TEXT("Policy %s lapsed due to unpaid premium."), *PolId));
		}
	}
}

bool UCountyBankingAndMarketplaceOSSubsystem::GetInsuranceClaim(const FString& ClaimId, FCountyInsuranceClaim& OutClaim) const
{
	if (const FCountyInsuranceClaim* Found = Claims.Find(ClaimId))
	{
		OutClaim = *Found;
		return true;
	}
	return false;
}

// ============================================================================
// STOCK & COMMODITY EXCHANGE (16 TICKERS, GBM STEP, DIVIDENDS, P&L)
// ============================================================================

TArray<FCountyStockListing> UCountyBankingAndMarketplaceOSSubsystem::GetAllStockListings() const
{
	TArray<FCountyStockListing> Result;
	Listings.GenerateValueArray(Result);
	return Result;
}

bool UCountyBankingAndMarketplaceOSSubsystem::GetStockListing(FName Ticker, FCountyStockListing& OutListing) const
{
	if (const FCountyStockListing* Found = Listings.Find(Ticker))
	{
		OutListing = *Found;
		return true;
	}
	return false;
}

float UCountyBankingAndMarketplaceOSSubsystem::GetEC16IndexValue() const
{
	double Sum = 0.0;
	for (const auto& Pair : Listings)
	{
		Sum += static_cast<double>(Pair.Value.LastPriceCents);
	}
	return static_cast<float>((Sum / FMath::Max(1.0, EC16BasePriceSum)) * 1000.0);
}

void UCountyBankingAndMarketplaceOSSubsystem::StepExchangeMarketDay()
{
	constexpr double Dt = 1.0 / 252.0;
	const double SqrtDt = FMath::Sqrt(Dt);

	for (auto& Pair : Listings)
	{
		FCountyStockListing& L = Pair.Value;
		L.PreviousCloseCents = L.LastPriceCents;
		L.bTradingHalted = false;

		// Deterministic GBM step: S_{t+1} = S_t * exp((mu - 0.5*sigma^2)*dt + sigma*sqrt(dt)*Z)
		const double Mu = static_cast<double>(L.AnnualDrift);
		const double Sigma = static_cast<double>(L.AnnualVolatility);
		const double Z = NextStandardNormal();
		const double Exponent = (Mu - 0.5 * Sigma * Sigma) * Dt + Sigma * SqrtDt * Z;

		double RawNext = static_cast<double>(L.LastPriceCents) * FMath::Exp(Exponent);
		// Circuit breaker: clamp single-day move to +/-15%.
		const double MinAllowed = static_cast<double>(L.PreviousCloseCents) * 0.85;
		const double MaxAllowed = static_cast<double>(L.PreviousCloseCents) * 1.15;
		if (RawNext <= MinAllowed || RawNext >= MaxAllowed)
		{
			L.bTradingHalted = true;
			RawNext = FMath::Clamp(RawNext, MinAllowed, MaxAllowed);
		}

		const int64 CloseCents = FMath::Max<int64>(100, RoundHalfToEven(RawNext));
		const int64 OpenCents = L.PreviousCloseCents;
		const double Spread = 0.005 + static_cast<double>(MarketRng.GetFraction()) * 0.025;
		const int64 HighCents = FMath::Max(OpenCents, CloseCents) + RoundHalfToEven(static_cast<double>(FMath::Max(OpenCents, CloseCents)) * Spread);
		const int64 LowCents = FMath::Max<int64>(50, FMath::Min(OpenCents, CloseCents) - RoundHalfToEven(static_cast<double>(FMath::Min(OpenCents, CloseCents)) * Spread));

		L.LastPriceCents = CloseCents;

		FCountyStockBar Bar;
		Bar.GameDay = CurrentGameDay;
		Bar.OpenCents = OpenCents;
		Bar.HighCents = HighCents;
		Bar.LowCents = LowCents;
		Bar.CloseCents = CloseCents;
		Bar.Volume = 18000 + MarketRng.RandRange(0, 60000);
		L.History.Add(Bar);
		if (L.History.Num() > 365)
		{
			L.History.RemoveAt(0);
		}
	}

	MatchOpenLimitOrders();
}

void UCountyBankingAndMarketplaceOSSubsystem::ExecuteStockOrderFill(FCountyStockOrder& Order, int64 FillPriceCents)
{
	FCountyBankOSAccount* CashAcct = Accounts.Find(Order.CashAccountId);
	if (!CashAcct)
	{
		Order.Status = ECountyStockOrderStatus::Rejected;
		Order.StatusReason = TEXT("Cash account missing.");
		return;
	}

	// Release any reserved hold for open limit buy orders first.
	if (Order.ReservedCashCents > 0)
	{
		CashAcct->HeldCents = FMath::Max<int64>(0, CashAcct->HeldCents - Order.ReservedCashCents);
		Order.ReservedCashCents = 0;
	}

	const int64 GrossCents = FillPriceCents * Order.Quantity;
	const FString PosKey = MakePositionKey(Order.OwnerId, Order.Ticker);

	if (Order.Side == ECountyStockOrderSide::Buy)
	{
		const int64 TotalNeeded = GrossCents + StockCommissionFlatCents;
		const FCountyBankOSTransferReceipt R = ExecuteTransferInternal(
			Order.CashAccountId,
			BankReserveAccountId,
			GrossCents,
			StockCommissionFlatCents,
			ECountyBankOSTransferRail::StockTrade,
			TEXT("STK-") + Order.OrderId,
			TEXT("Stock buy ") + Order.Ticker.ToString(),
			false);
		if (!R.bSuccess)
		{
			Order.Status = ECountyStockOrderStatus::Rejected;
			Order.StatusReason = R.ErrorMessage;
			return;
		}

		FCountyStockPosition& Pos = Positions.FindOrAdd(PosKey);
		if (Pos.Shares == 0)
		{
			Pos.OwnerId = Order.OwnerId;
			Pos.Ticker = Order.Ticker;
			Pos.FirstAcquiredGameDay = CurrentGameDay;
		}
		Pos.Shares += Order.Quantity;
		Pos.TotalCostBasisCents += TotalNeeded;
	}
	else
	{
		FCountyStockPosition* Pos = Positions.Find(PosKey);
		if (!Pos || Pos->Shares < Order.Quantity)
		{
			Order.Status = ECountyStockOrderStatus::Rejected;
			Order.StatusReason = TEXT("Insufficient shares to sell.");
			return;
		}

		const int64 Proceeds = FMath::Max<int64>(0, GrossCents - StockCommissionFlatCents);
		const FCountyBankOSTransferReceipt R = ExecuteTransferInternal(
			BankReserveAccountId,
			Order.CashAccountId,
			Proceeds,
			0,
			ECountyBankOSTransferRail::StockTrade,
			TEXT("STK-") + Order.OrderId,
			TEXT("Stock sell ") + Order.Ticker.ToString(),
			true);
		if (!R.bSuccess)
		{
			Order.Status = ECountyStockOrderStatus::Rejected;
			Order.StatusReason = R.ErrorMessage;
			return;
		}

		// Record brokerage commission explicitly via fee ledger credit.
		const double AvgCost = static_cast<double>(Pos->TotalCostBasisCents) / static_cast<double>(Pos->Shares);
		const int64 CostBasisSold = RoundHalfToEven(AvgCost * static_cast<double>(Order.Quantity));
		const int64 RealizedGain = Proceeds - CostBasisSold;

		Pos->Shares -= Order.Quantity;
		Pos->TotalCostBasisCents = FMath::Max<int64>(0, Pos->TotalCostBasisCents - CostBasisSold);
		Pos->RealizedPnLCents += RealizedGain;

		if ((CurrentGameDay - Pos->FirstAcquiredGameDay) >= LongTermHoldingDays)
		{
			Pos->LongTermGainCents += RealizedGain;
		}
		else
		{
			Pos->ShortTermGainCents += RealizedGain;
		}
	}

	Order.ExecutedPriceCents = FillPriceCents;
	Order.CommissionCents = StockCommissionFlatCents;
	Order.ExecutedGameDay = CurrentGameDay;
	Order.Status = ECountyStockOrderStatus::Filled;
	Order.StatusReason = TEXT("Filled");
}

void UCountyBankingAndMarketplaceOSSubsystem::MatchOpenLimitOrders()
{
	TArray<FString> OrderIds;
	StockOrders.GetKeys(OrderIds);
	for (const FString& OrderId : OrderIds)
	{
		FCountyStockOrder* Order = StockOrders.Find(OrderId);
		if (!Order || Order->Status != ECountyStockOrderStatus::Open)
		{
			continue;
		}
		const FCountyStockListing* Listing = Listings.Find(Order->Ticker);
		if (!Listing || Listing->bTradingHalted)
		{
			continue;
		}

		if (Order->Side == ECountyStockOrderSide::Buy && Listing->LastPriceCents <= Order->LimitPriceCents)
		{
			ExecuteStockOrderFill(*Order, Listing->LastPriceCents);
		}
		else if (Order->Side == ECountyStockOrderSide::Sell && Listing->LastPriceCents >= Order->LimitPriceCents)
		{
			ExecuteStockOrderFill(*Order, Listing->LastPriceCents);
		}
	}
}

FString UCountyBankingAndMarketplaceOSSubsystem::PlaceStockOrder(
	const FString& OwnerId,
	const FString& CashAccountId,
	FName Ticker,
	ECountyStockOrderSide Side,
	ECountyStockOrderType OrderType,
	int64 Quantity,
	int64 LimitPriceCents,
	FString& OutError)
{
	const FCountyStockListing* Listing = Listings.Find(Ticker);
	if (!Listing)
	{
		OutError = TEXT("Ticker not listed.");
		return FString();
	}
	if (Quantity <= 0)
	{
		OutError = TEXT("Quantity must be positive.");
		return FString();
	}
	if (OrderType == ECountyStockOrderType::Limit && LimitPriceCents <= 0)
	{
		OutError = TEXT("Limit price must be positive.");
		return FString();
	}
	FCountyBankOSAccount* CashAcct = Accounts.Find(CashAccountId);
	if (!CashAcct || CashAcct->bClosed || CashAcct->bFrozen)
	{
		OutError = TEXT("Cash account unavailable.");
		return FString();
	}

	if (Side == ECountyStockOrderSide::Sell)
	{
		const FCountyStockPosition* Pos = Positions.Find(MakePositionKey(OwnerId, Ticker));
		if (!Pos || Pos->Shares < Quantity)
		{
			OutError = TEXT("Insufficient share position.");
			return FString();
		}
	}

	const FString OrderId = NextId(TEXT("ORD"));
	FCountyStockOrder Order;
	Order.OrderId = OrderId;
	Order.OwnerId = OwnerId;
	Order.CashAccountId = CashAccountId;
	Order.Ticker = Ticker;
	Order.Side = Side;
	Order.OrderType = OrderType;
	Order.Status = ECountyStockOrderStatus::Open;
	Order.Quantity = Quantity;
	Order.LimitPriceCents = LimitPriceCents;
	Order.SubmittedGameDay = CurrentGameDay;

	if (OrderType == ECountyStockOrderType::Market)
	{
		if (Side == ECountyStockOrderSide::Buy && CashAcct->GetAvailableCents() < (Listing->LastPriceCents * Quantity + StockCommissionFlatCents))
		{
			OutError = TEXT("Insufficient cash for market buy.");
			return FString();
		}
		ExecuteStockOrderFill(Order, Listing->LastPriceCents);
	}
	else
	{
		const bool bCanFillNow = (Side == ECountyStockOrderSide::Buy && Listing->LastPriceCents <= LimitPriceCents)
			|| (Side == ECountyStockOrderSide::Sell && Listing->LastPriceCents >= LimitPriceCents);
		if (bCanFillNow)
		{
			ExecuteStockOrderFill(Order, Listing->LastPriceCents);
		}
		else if (Side == ECountyStockOrderSide::Buy)
		{
			const int64 Reserve = LimitPriceCents * Quantity + StockCommissionFlatCents;
			if (CashAcct->GetAvailableCents() < Reserve)
			{
				OutError = TEXT("Insufficient cash to reserve limit buy.");
				return FString();
			}
			CashAcct->HeldCents += Reserve;
			Order.ReservedCashCents = Reserve;
		}
	}

	StockOrders.Add(OrderId, Order);
	return OrderId;
}

bool UCountyBankingAndMarketplaceOSSubsystem::CancelStockOrder(const FString& OrderId)
{
	FCountyStockOrder* Order = StockOrders.Find(OrderId);
	if (!Order || Order->Status != ECountyStockOrderStatus::Open)
	{
		return false;
	}
	if (Order->ReservedCashCents > 0)
	{
		if (FCountyBankOSAccount* CashAcct = Accounts.Find(Order->CashAccountId))
		{
			CashAcct->HeldCents = FMath::Max<int64>(0, CashAcct->HeldCents - Order->ReservedCashCents);
		}
		Order->ReservedCashCents = 0;
	}
	Order->Status = ECountyStockOrderStatus::Cancelled;
	Order->StatusReason = TEXT("Cancelled by user");
	return true;
}

int64 UCountyBankingAndMarketplaceOSSubsystem::DeclareAndPayDividends(FName Ticker, int64 DividendPerShareCents)
{
	FCountyStockListing* Listing = Listings.Find(Ticker);
	if (!Listing || DividendPerShareCents <= 0)
	{
		return 0;
	}

	Listing->LastDividendGameDay = CurrentGameDay;
	int64 TotalDistributedCents = 0;

	for (auto& Pair : Positions)
	{
		FCountyStockPosition& Pos = Pair.Value;
		if (Pos.Ticker != Ticker || Pos.Shares <= 0)
		{
			continue;
		}

		// Deposit dividend into owner's brokerage cash or checking account.
		FString TargetAcct;
		for (const auto& AcctPair : Accounts)
		{
			if (AcctPair.Value.OwnerId == Pos.OwnerId && !AcctPair.Value.bClosed)
			{
				if (AcctPair.Value.AccountType == ECountyBankOSAccountType::BrokerageCash)
				{
					TargetAcct = AcctPair.Key;
					break;
				}
				if (TargetAcct.IsEmpty())
				{
					TargetAcct = AcctPair.Key;
				}
			}
		}

		if (TargetAcct.IsEmpty())
		{
			continue;
		}

		const int64 Payout = Pos.Shares * DividendPerShareCents;
		const FCountyBankOSTransferReceipt R = ExecuteTransferInternal(
			BankReserveAccountId,
			TargetAcct,
			Payout,
			0,
			ECountyBankOSTransferRail::Dividend,
			FString::Printf(TEXT("DIV-%s-%s-%d"), *Pos.OwnerId, *Ticker.ToString(), CurrentGameDay),
			TEXT("Dividend payout ") + Ticker.ToString(),
			true);
		if (R.bSuccess)
		{
			Pos.TotalDividendsCents += Payout;
			TotalDistributedCents += Payout;
		}
	}

	return TotalDistributedCents;
}

bool UCountyBankingAndMarketplaceOSSubsystem::GetStockPosition(const FString& OwnerId, FName Ticker, FCountyStockPosition& OutPosition) const
{
	if (const FCountyStockPosition* Found = Positions.Find(MakePositionKey(OwnerId, Ticker)))
	{
		OutPosition = *Found;
		return true;
	}
	return false;
}

FCountyStockPortfolioSummary UCountyBankingAndMarketplaceOSSubsystem::GetPortfolioSummary(const FString& OwnerId) const
{
	FCountyStockPortfolioSummary Sum;
	Sum.OwnerId = OwnerId;

	for (const auto& Pair : Positions)
	{
		const FCountyStockPosition& Pos = Pair.Value;
		if (Pos.OwnerId != OwnerId)
		{
			continue;
		}
		if (const FCountyStockListing* L = Listings.Find(Pos.Ticker))
		{
			Sum.MarketValueCents += Pos.Shares * L->LastPriceCents;
		}
		Sum.CostBasisCents += Pos.TotalCostBasisCents;
		Sum.RealizedPnLCents += Pos.RealizedPnLCents;
		Sum.ShortTermGainCents += Pos.ShortTermGainCents;
		Sum.LongTermGainCents += Pos.LongTermGainCents;
		Sum.TotalDividendsCents += Pos.TotalDividendsCents;
	}

	Sum.UnrealizedPnLCents = Sum.MarketValueCents - Sum.CostBasisCents;
	return Sum;
}

bool UCountyBankingAndMarketplaceOSSubsystem::GetStockOrder(const FString& OrderId, FCountyStockOrder& OutOrder) const
{
	if (const FCountyStockOrder* Found = StockOrders.Find(OrderId))
	{
		OutOrder = *Found;
		return true;
	}
	return false;
}

// ============================================================================
// B2B WHOLESALE MARKETPLACE (ECON-02 PRICING & ECON-08 ESCROW)
// ============================================================================

TArray<FCountyMarketOSSKU> UCountyBankingAndMarketplaceOSSubsystem::GetAllSKUs() const
{
	TArray<FCountyMarketOSSKU> Result;
	Catalog.GenerateValueArray(Result);
	return Result;
}

TArray<FCountyMarketOSSKU> UCountyBankingAndMarketplaceOSSubsystem::SearchSKUs(
	const FString& Query,
	bool bFilterCategory,
	ECountyMarketOSCategory Category) const
{
	TArray<FCountyMarketOSSKU> Result;
	const FString LowerQuery = Query.ToLower();
	for (const auto& Pair : Catalog)
	{
		const FCountyMarketOSSKU& S = Pair.Value;
		if (bFilterCategory && S.Category != Category)
		{
			continue;
		}
		if (!LowerQuery.IsEmpty() && !S.DisplayName.ToLower().Contains(LowerQuery) && !S.SkuId.ToString().ToLower().Contains(LowerQuery))
		{
			continue;
		}
		Result.Add(S);
	}
	return Result;
}

bool UCountyBankingAndMarketplaceOSSubsystem::GetSKU(FName SkuId, FCountyMarketOSSKU& OutSku) const
{
	if (const FCountyMarketOSSKU* Found = Catalog.Find(SkuId))
	{
		OutSku = *Found;
		return true;
	}
	return false;
}

int32 UCountyBankingAndMarketplaceOSSubsystem::ComputeBulkDiscountBps(int32 Quantity)
{
	if (Quantity >= 100) { return 1800; }
	if (Quantity >= 50) { return 1200; }
	if (Quantity >= 25) { return 750; }
	if (Quantity >= 10) { return 400; }
	return 0;
}

void UCountyBankingAndMarketplaceOSSubsystem::RegisterOrUpdateSKU(const FCountyMarketOSSKU& Sku, const FString& VendorAccountId)
{
	Catalog.Add(Sku.SkuId, Sku);
	if (!Sku.VendorId.IsEmpty() && !VendorAccountId.IsEmpty())
	{
		VendorAccounts.Add(Sku.VendorId, VendorAccountId);
	}
}

void UCountyBankingAndMarketplaceOSSubsystem::RepriceMarketplaceDaily()
{
	// Exact ECON-02 daily EMA pricing curve bounded +/-5% per day with +5% cost floor.
	for (auto& Pair : Catalog)
	{
		FCountyMarketOSSKU& S = Pair.Value;
		const float ObservedReq = static_cast<float>(S.ObservedRequestedToday);
		const float ObservedFul = static_cast<float>(S.ObservedFulfilledToday);

		S.EmaDemand = (3.0f * S.EmaDemand + ObservedReq) / 4.0f;
		const float StockDays = static_cast<float>(S.AvailableStock) / FMath::Max(1.0f, S.EmaDemand);
		const float Coverage = ObservedReq > 0.0f
			? (ObservedFul / FMath::Max(1.0f, ObservedReq))
			: 1.0f;

		const int64 CostFloor = RoundHalfToEven(static_cast<double>(S.UnitCostCents) * 1.05);
		const double Target = static_cast<double>(FMath::Max(CostFloor, S.ReferencePriceCents));
		const double Error = FMath::Clamp(((2.0 - StockDays) / 2.0) + (0.95 - Coverage), -1.0, 1.0);

		const double MinStep = static_cast<double>(S.CurrentPriceCents) * 0.95;
		const double MaxStep = static_cast<double>(S.CurrentPriceCents) * 1.05;
		const double NextRaw = FMath::Clamp(Target * (1.0 + 0.10 * Error), MinStep, MaxStep);
		S.CurrentPriceCents = FMath::Max(CostFloor, RoundHalfToEven(NextRaw));

		S.ObservedRequestedToday = 0;
		S.ObservedFulfilledToday = 0;
	}
}

FCountyMarketOSOfferQuote UCountyBankingAndMarketplaceOSSubsystem::RequestQuote(
	const FString& BuyerOwnerId,
	FName SkuId,
	int32 Quantity,
	bool bIsRfpFirmOffer,
	int64 OverrideFreightCents,
	FString& OutError)
{
	FCountyMarketOSOfferQuote Q;
	FCountyMarketOSSKU* Sku = Catalog.Find(SkuId);
	if (!Sku)
	{
		OutError = TEXT("SKU not found.");
		return Q;
	}
	if (Quantity <= 0)
	{
		OutError = TEXT("Quantity must be positive.");
		return Q;
	}

	Sku->ObservedRequestedToday += Quantity;
	if (Sku->AvailableStock < Quantity)
	{
		OutError = TEXT("Insufficient unreserved stock.");
		return Q;
	}

	const int32 DiscountBps = ComputeBulkDiscountBps(Quantity);
	const int64 DiscountPerUnit = ComputeBpsAmount(Sku->CurrentPriceCents, DiscountBps);
	const int64 EffectiveUnit = FMath::Max<int64>(1, Sku->CurrentPriceCents - DiscountPerUnit);
	const int64 Subtotal = EffectiveUnit * static_cast<int64>(Quantity);
	const int64 Tax = ComputeBpsAmount(Subtotal, Sku->TaxRateBps);
	const int64 Freight = OverrideFreightCents >= 0
		? OverrideFreightCents
		: static_cast<int64>(FMath::RoundHalfToEven(static_cast<double>(Sku->UnitWeightKg) * static_cast<double>(Quantity) * 12.0));

	Q.QuoteId = NextId(TEXT("QT"));
	Q.BuyerOwnerId = BuyerOwnerId;
	Q.VendorId = Sku->VendorId;
	Q.SkuId = SkuId;
	Q.Quantity = Quantity;
	Q.BaseUnitPriceCents = Sku->CurrentPriceCents;
	Q.BulkDiscountBps = DiscountBps;
	Q.EffectiveUnitPriceCents = EffectiveUnit;
	Q.SubtotalCents = Subtotal;
	Q.TaxCents = Tax;
	Q.FreightCents = Freight;
	Q.TotalEscrowCents = Subtotal + Tax + Freight;
	Q.DeliveryLeadDays = Sku->LeadTimeDays;
	Q.ExpiresGameDay = CurrentGameDay + (bIsRfpFirmOffer ? 5 : 2);
	Q.bIsRfpFirmOffer = bIsRfpFirmOffer;

	Quotes.Add(Q.QuoteId, Q);
	return Q;
}

FString UCountyBankingAndMarketplaceOSSubsystem::AcceptQuoteAndEscrow(
	const FString& QuoteId,
	const FString& BuyerAccountId,
	int64 MaxAcceptedDeliveredCents,
	FString& OutError)
{
	FCountyMarketOSOfferQuote* Quote = Quotes.Find(QuoteId);
	if (!Quote || Quote->bConsumed)
	{
		OutError = TEXT("Quote not found or already used.");
		return FString();
	}
	if (CurrentGameDay > Quote->ExpiresGameDay)
	{
		OutError = TEXT("Quote has expired.");
		return FString();
	}
	if (MaxAcceptedDeliveredCents > 0 && Quote->TotalEscrowCents > MaxAcceptedDeliveredCents)
	{
		OutError = TEXT("Delivered quote exceeds buyer max price.");
		return FString();
	}

	FCountyMarketOSSKU* Sku = Catalog.Find(Quote->SkuId);
	if (!Sku || Sku->AvailableStock < Quote->Quantity)
	{
		OutError = TEXT("Stock no longer available.");
		return FString();
	}

	const FString* SellerAcct = VendorAccounts.Find(Quote->VendorId);
	if (!SellerAcct)
	{
		OutError = TEXT("Vendor settlement account missing.");
		return FString();
	}

	const FString OrderId = NextId(TEXT("MORD"));
	const FCountyBankOSTransferReceipt EscrowTx = ExecuteTransferInternal(
		BuyerAccountId,
		EscrowAccountId,
		Quote->TotalEscrowCents,
		0,
		ECountyBankOSTransferRail::MarketEscrow,
		TEXT("ESC-") + OrderId,
		TEXT("Marketplace escrow for ") + Quote->SkuId.ToString(),
		false);
	if (!EscrowTx.bSuccess)
	{
		OutError = EscrowTx.ErrorMessage;
		return FString();
	}

	Sku->AvailableStock -= Quote->Quantity;
	Sku->ReservedStock += Quote->Quantity;
	Quote->bConsumed = true;

	FCountyMarketOSOrder Order;
	Order.OrderId = OrderId;
	Order.QuoteId = QuoteId;
	Order.BuyerOwnerId = Quote->BuyerOwnerId;
	Order.BuyerAccountId = BuyerAccountId;
	Order.VendorId = Quote->VendorId;
	Order.SellerAccountId = *SellerAcct;
	Order.SkuId = Quote->SkuId;
	Order.State = ECountyMarketOSOrderState::Escrowed;
	Order.QuantityOrdered = Quote->Quantity;
	Order.SubtotalCents = Quote->SubtotalCents;
	Order.TaxCents = Quote->TaxCents;
	Order.FreightCents = Quote->FreightCents;
	Order.EscrowedCents = Quote->TotalEscrowCents;
	Order.CarryingCostTotalCents = Sku->UnitCostCents * static_cast<int64>(Quote->Quantity);
	Order.CreatedGameDay = CurrentGameDay;
	Order.ExpectedDeliveryDay = CurrentGameDay + Quote->DeliveryLeadDays;

	MarketOrders.Add(OrderId, Order);
	return OrderId;
}

bool UCountyBankingAndMarketplaceOSSubsystem::DeliverAndSettleOrder(
	const FString& OrderId,
	int32 DeliveredQuantity,
	const FString& IdempotencyKey,
	FString& OutError)
{
	if (!IdempotencyKey.IsEmpty() && MarketSettleReceipts.Contains(IdempotencyKey))
	{
		return true;
	}

	FCountyMarketOSOrder* Order = MarketOrders.Find(OrderId);
	if (!Order)
	{
		OutError = TEXT("Order not found.");
		return false;
	}
	if (Order->State == ECountyMarketOSOrderState::Settled || Order->State == ECountyMarketOSOrderState::Cancelled)
	{
		OutError = TEXT("Order is already terminal.");
		return false;
	}
	if (DeliveredQuantity <= 0 || Order->QuantityDelivered + DeliveredQuantity > Order->QuantityOrdered)
	{
		OutError = TEXT("Invalid delivery quantity.");
		return false;
	}

	const bool bFinalTranche = (Order->QuantityDelivered + DeliveredQuantity) == Order->QuantityOrdered;
	const double Ratio = static_cast<double>(DeliveredQuantity) / static_cast<double>(Order->QuantityOrdered);
	const int64 TrancheSeller = bFinalTranche
		? (Order->SubtotalCents + Order->FreightCents - Order->SettledToSellerCents)
		: RoundHalfToEven(static_cast<double>(Order->SubtotalCents + Order->FreightCents) * Ratio);
	const int64 TrancheTax = bFinalTranche
		? (Order->TaxCents - Order->SettledTaxCents)
		: RoundHalfToEven(static_cast<double>(Order->TaxCents) * Ratio);

	const FCountyBankOSTransferReceipt SellerTx = ExecuteTransferInternal(
		EscrowAccountId,
		Order->SellerAccountId,
		TrancheSeller,
		0,
		ECountyBankOSTransferRail::MarketSettlement,
		TEXT("SETL-S-") + OrderId + TEXT("-") + IdempotencyKey,
		TEXT("Marketplace payout ") + OrderId,
		true);
	if (!SellerTx.bSuccess)
	{
		OutError = SellerTx.ErrorMessage;
		return false;
	}

	if (TrancheTax > 0)
	{
		ExecuteTransferInternal(
			EscrowAccountId,
			TreasuryAccountId,
			TrancheTax,
			0,
			ECountyBankOSTransferRail::TaxSettlement,
			TEXT("SETL-T-") + OrderId + TEXT("-") + IdempotencyKey,
			TEXT("Retail sales tax remittance"),
			true);
	}

	if (FCountyMarketOSSKU* Sku = Catalog.Find(Order->SkuId))
	{
		Sku->ReservedStock = FMath::Max(0, Sku->ReservedStock - DeliveredQuantity);
		Sku->ObservedFulfilledToday += DeliveredQuantity;
	}

	Order->QuantityDelivered += DeliveredQuantity;
	Order->SettledToSellerCents += TrancheSeller;
	Order->SettledTaxCents += TrancheTax;
	Order->EscrowedCents = FMath::Max<int64>(0, Order->EscrowedCents - TrancheSeller - TrancheTax);
	Order->State = bFinalTranche ? ECountyMarketOSOrderState::Settled : ECountyMarketOSOrderState::PartiallyDelivered;

	// Feed quarterly tax estimator automatically.
	RecordTaxableEvent(Order->VendorId, TrancheSeller, 0, 0, TrancheTax);
	RecordTaxableEvent(Order->BuyerOwnerId, 0, TrancheSeller, 0, 0);

	if (!IdempotencyKey.IsEmpty())
	{
		MarketSettleReceipts.Add(IdempotencyKey, DeliveredQuantity);
	}
	return true;
}

bool UCountyBankingAndMarketplaceOSSubsystem::CancelOrderAndRefundEscrow(const FString& OrderId, const FString& Reason, FString& OutError)
{
	FCountyMarketOSOrder* Order = MarketOrders.Find(OrderId);
	if (!Order || Order->State == ECountyMarketOSOrderState::Settled || Order->State == ECountyMarketOSOrderState::Cancelled)
	{
		OutError = TEXT("Order cannot be cancelled.");
		return false;
	}

	const int32 UndeliveredQty = Order->QuantityOrdered - Order->QuantityDelivered;
	if (Order->EscrowedCents > 0)
	{
		const FCountyBankOSTransferReceipt Refund = ExecuteTransferInternal(
			EscrowAccountId,
			Order->BuyerAccountId,
			Order->EscrowedCents,
			0,
			ECountyBankOSTransferRail::MarketEscrow,
			TEXT("REFUND-") + OrderId,
			TEXT("Cancelled order escrow refund: ") + Reason,
			true);
		if (!Refund.bSuccess)
		{
			OutError = Refund.ErrorMessage;
			return false;
		}
		Order->EscrowedCents = 0;
	}

	if (FCountyMarketOSSKU* Sku = Catalog.Find(Order->SkuId))
	{
		Sku->ReservedStock = FMath::Max(0, Sku->ReservedStock - UndeliveredQty);
		Sku->AvailableStock += UndeliveredQty;
	}

	Order->State = ECountyMarketOSOrderState::Cancelled;
	return true;
}

bool UCountyBankingAndMarketplaceOSSubsystem::GetMarketOrder(const FString& OrderId, FCountyMarketOSOrder& OutOrder) const
{
	if (const FCountyMarketOSOrder* Found = MarketOrders.Find(OrderId))
	{
		OutOrder = *Found;
		return true;
	}
	return false;
}

// ============================================================================
// REVIEWS & ANTI-SPAM WEIGHTED RATINGS
// ============================================================================

FString UCountyBankingAndMarketplaceOSSubsystem::SubmitPartyReview(
	const FString& ReviewerId,
	const FString& TargetPartyId,
	const FString& OrderId,
	int32 Stars,
	const FString& Comment,
	FString& OutError)
{
	if (Stars < 1 || Stars > 5)
	{
		OutError = TEXT("Stars must be between 1 and 5.");
		return FString();
	}

	bool bVerified = false;
	if (!OrderId.IsEmpty())
	{
		FCountyMarketOSOrder* Order = MarketOrders.Find(OrderId);
		if (!Order || Order->State != ECountyMarketOSOrderState::Settled || Order->bReviewSubmitted)
		{
			OutError = TEXT("Order ineligible for review or already reviewed.");
			return FString();
		}
		bVerified = (Order->BuyerOwnerId == ReviewerId || Order->VendorId == ReviewerId);
		if (bVerified)
		{
			Order->bReviewSubmitted = true;
		}
	}

	// Anti-spam burst check: >3 reviews by same reviewer in 2 days or duplicate body.
	int32 RecentCount = 0;
	bool bDuplicateText = false;
	for (const FCountyMarketOSReview& Existing : Reviews)
	{
		if (Existing.ReviewerId == ReviewerId && (CurrentGameDay - Existing.GameDay) <= SpamVelocityWindowDays)
		{
			RecentCount += 1;
			if (!Comment.IsEmpty() && Existing.Comment.Equals(Comment, ESearchCase::IgnoreCase))
			{
				bDuplicateText = true;
			}
		}
	}

	const bool bSpam = bDuplicateText || (RecentCount >= SpamMaxReviewsInWindow);
	float Weight = bVerified ? 1.0f : 0.35f;
	if (bSpam)
	{
		Weight = 0.0f;
	}

	FCountyMarketOSReview Rev;
	Rev.ReviewId = NextId(TEXT("REV"));
	Rev.OrderId = OrderId;
	Rev.ReviewerId = ReviewerId;
	Rev.TargetPartyId = TargetPartyId;
	Rev.Stars = Stars;
	Rev.Comment = Comment;
	Rev.GameDay = CurrentGameDay;
	Rev.bVerifiedOrder = bVerified;
	Rev.EffectiveWeight = Weight;
	Rev.bFlaggedSpam = bSpam;

	Reviews.Add(Rev);
	return Rev.ReviewId;
}

float UCountyBankingAndMarketplaceOSSubsystem::GetWeightedPartyRating(const FString& TargetPartyId, int32& OutAcceptedReviewCount) const
{
	OutAcceptedReviewCount = 0;
	double WeightedSum = 0.0;
	double TotalWeight = 0.0;

	for (const FCountyMarketOSReview& Rev : Reviews)
	{
		if (Rev.TargetPartyId != TargetPartyId || Rev.bFlaggedSpam || Rev.EffectiveWeight <= 0.0f)
		{
			continue;
		}
		const int32 AgeDays = FMath::Max(0, CurrentGameDay - Rev.GameDay);
		const double RecencyDecay = FMath::Exp(-static_cast<double>(AgeDays) / 180.0);
		const double W = static_cast<double>(Rev.EffectiveWeight) * RecencyDecay;
		WeightedSum += static_cast<double>(Rev.Stars) * W;
		TotalWeight += W;
		OutAcceptedReviewCount += 1;
	}

	return TotalWeight > 0.0 ? static_cast<float>(WeightedSum / TotalWeight) : 0.0f;
}

// ============================================================================
// SMARTPHONE OS APPS: CONTACTS, MESSAGES, CALENDAR, TAX ESTIMATOR
// ============================================================================

void UCountyBankingAndMarketplaceOSSubsystem::UpsertContact(const FCountyMarketOSContact& Contact)
{
	if (!Contact.ContactId.IsEmpty())
	{
		Contacts.Add(Contact.ContactId, Contact);
	}
}

TArray<FCountyMarketOSContact> UCountyBankingAndMarketplaceOSSubsystem::SearchContacts(const FString& Query) const
{
	TArray<FCountyMarketOSContact> Result;
	const FString Lower = Query.ToLower();
	for (const auto& Pair : Contacts)
	{
		const FCountyMarketOSContact& C = Pair.Value;
		if (Lower.IsEmpty()
			|| C.DisplayName.ToLower().Contains(Lower)
			|| C.RoleOrCompany.ToLower().Contains(Lower)
			|| C.PhoneNumber.Contains(Lower))
		{
			Result.Add(C);
		}
	}
	return Result;
}

void UCountyBankingAndMarketplaceOSSubsystem::PushSystemNotification(
	const FString& RecipientId,
	ECountyMarketOSMessageChannel Channel,
	const FString& Subject,
	const FString& Body)
{
	SendMessage(TEXT("SYS-") + RecipientId, Channel, TEXT("COUNTY_OS"), RecipientId, Subject, Body);
}

FString UCountyBankingAndMarketplaceOSSubsystem::SendMessage(
	const FString& ThreadId,
	ECountyMarketOSMessageChannel Channel,
	const FString& SenderId,
	const FString& RecipientId,
	const FString& Subject,
	const FString& Body)
{
	FCountyMarketOSMessage Msg;
	Msg.MessageId = NextId(TEXT("MSG"));
	Msg.ThreadId = ThreadId.IsEmpty() ? (SenderId + TEXT("_") + RecipientId) : ThreadId;
	Msg.Channel = Channel;
	Msg.SenderId = SenderId;
	Msg.RecipientId = RecipientId;
	Msg.Subject = Subject;
	Msg.Body = Body;
	Msg.GameDay = CurrentGameDay;
	Msg.MinuteOfDay = 540;
	Msg.bRead = false;
	Messages.Add(Msg);
	return Msg.MessageId;
}

int32 UCountyBankingAndMarketplaceOSSubsystem::MarkThreadRead(const FString& ThreadId, const FString& RecipientId)
{
	int32 Marked = 0;
	for (FCountyMarketOSMessage& Msg : Messages)
	{
		if (Msg.ThreadId == ThreadId && Msg.RecipientId == RecipientId && !Msg.bRead)
		{
			Msg.bRead = true;
			Marked += 1;
		}
	}
	return Marked;
}

int32 UCountyBankingAndMarketplaceOSSubsystem::GetUnreadMessageCount(const FString& RecipientId) const
{
	int32 Unread = 0;
	for (const FCountyMarketOSMessage& Msg : Messages)
	{
		if (Msg.RecipientId == RecipientId && !Msg.bRead && !Msg.bArchived)
		{
			Unread += 1;
		}
	}
	return Unread;
}

TArray<FCountyMarketOSMessage> UCountyBankingAndMarketplaceOSSubsystem::GetThreadMessages(const FString& ThreadId) const
{
	TArray<FCountyMarketOSMessage> Result;
	for (const FCountyMarketOSMessage& Msg : Messages)
	{
		if (Msg.ThreadId == ThreadId)
		{
			Result.Add(Msg);
		}
	}
	return Result;
}

FString UCountyBankingAndMarketplaceOSSubsystem::AddCalendarEvent(
	const FString& Title,
	const FString& Notes,
	ECountyMarketOSCalendarCategory Category,
	int32 GameDay,
	int32 MinuteOfDay,
	int32 RecurrenceDays)
{
	FCountyMarketOSCalendarEvent Ev;
	Ev.EventId = NextId(TEXT("EVT"));
	Ev.Title = Title;
	Ev.Notes = Notes;
	Ev.Category = Category;
	Ev.GameDay = GameDay;
	Ev.MinuteOfDay = FMath::Clamp(MinuteOfDay, 0, 1439);
	Ev.RecurrenceDays = FMath::Max(0, RecurrenceDays);
	CalendarEvents.Add(Ev.EventId, Ev);
	return Ev.EventId;
}

TArray<FCountyMarketOSCalendarEvent> UCountyBankingAndMarketplaceOSSubsystem::GetUpcomingCalendarEvents(int32 HorizonDays) const
{
	TArray<FCountyMarketOSCalendarEvent> Result;
	const int32 MaxDay = CurrentGameDay + FMath::Max(0, HorizonDays);
	for (const auto& Pair : CalendarEvents)
	{
		const FCountyMarketOSCalendarEvent& Ev = Pair.Value;
		if (!Ev.bDismissed && Ev.GameDay >= CurrentGameDay && Ev.GameDay <= MaxDay)
		{
			Result.Add(Ev);
		}
	}
	Algo::Sort(Result, [](const FCountyMarketOSCalendarEvent& A, const FCountyMarketOSCalendarEvent& B)
	{
		return A.GameDay != B.GameDay ? A.GameDay < B.GameDay : A.MinuteOfDay < B.MinuteOfDay;
	});
	return Result;
}

void UCountyBankingAndMarketplaceOSSubsystem::DismissCalendarEvent(const FString& EventId)
{
	if (FCountyMarketOSCalendarEvent* Ev = CalendarEvents.Find(EventId))
	{
		Ev->bDismissed = true;
	}
}

void UCountyBankingAndMarketplaceOSSubsystem::RecordTaxableEvent(
	const FString& OwnerId,
	int64 GrossRevenueDeltaCents,
	int64 DeductibleExpenseDeltaCents,
	int64 PayrollDeltaCents,
	int64 SalesTaxCollectedDeltaCents)
{
	if (OwnerId.IsEmpty())
	{
		return;
	}
	FCountyMarketOSTaxQuarterSummary& Bucket = TaxBuckets.FindOrAdd(OwnerId);
	Bucket.OwnerId = OwnerId;
	Bucket.GrossRevenueCents += GrossRevenueDeltaCents;
	Bucket.DeductibleExpensesCents += DeductibleExpenseDeltaCents;
	Bucket.PayrollExpenseCents += PayrollDeltaCents;
	Bucket.SalesTaxCollectedCents += SalesTaxCollectedDeltaCents;
}

FCountyMarketOSTaxQuarterSummary UCountyBankingAndMarketplaceOSSubsystem::EstimateQuarterlyTaxReturn(
	const FString& OwnerId,
	int32 TaxYear,
	int32 Quarter) const
{
	FCountyMarketOSTaxQuarterSummary Out;
	Out.OwnerId = OwnerId;
	Out.TaxYear = TaxYear;
	Out.Quarter = FMath::Clamp(Quarter, 1, 4);

	if (const FCountyMarketOSTaxQuarterSummary* Bucket = TaxBuckets.Find(OwnerId))
	{
		Out.GrossRevenueCents = Bucket->GrossRevenueCents;
		Out.DeductibleExpensesCents = Bucket->DeductibleExpensesCents;
		Out.PayrollExpenseCents = Bucket->PayrollExpenseCents;
		Out.SalesTaxCollectedCents = Bucket->SalesTaxCollectedCents;
	}

	const FCountyStockPortfolioSummary Port = GetPortfolioSummary(OwnerId);
	Out.ShortTermCapitalGainsCents = Port.ShortTermGainCents;
	Out.LongTermCapitalGainsCents = Port.LongTermGainCents;

	Out.NetOperatingIncomeCents = Out.GrossRevenueCents - Out.DeductibleExpensesCents - Out.PayrollExpenseCents;
	const int64 TaxableIncome = FMath::Max<int64>(0, Out.NetOperatingIncomeCents);

	// Progressive county + simplified income brackets:
	// First $15,000 @ 10%, next $35,000 @ 16%, remainder @ 22%.
	int64 IncomeTax = 0;
	const int64 Tier1 = FMath::Min<int64>(TaxableIncome, 1'500'000LL);
	IncomeTax += ComputeBpsAmount(Tier1, 1000);
	if (TaxableIncome > 1'500'000LL)
	{
		const int64 Tier2 = FMath::Min<int64>(TaxableIncome - 1'500'000LL, 3'500'000LL);
		IncomeTax += ComputeBpsAmount(Tier2, 1600);
	}
	if (TaxableIncome > 5'000'000LL)
	{
		IncomeTax += ComputeBpsAmount(TaxableIncome - 5'000'000LL, 2200);
	}

	const int64 ShortTermTax = ComputeBpsAmount(FMath::Max<int64>(0, Out.ShortTermCapitalGainsCents), 2200);
	const int64 LongTermTax = ComputeBpsAmount(FMath::Max<int64>(0, Out.LongTermCapitalGainsCents), 1200);

	Out.EstimatedIncomeTaxCents = IncomeTax;
	Out.EstimatedCapGainsTaxCents = ShortTermTax + LongTermTax;
	Out.EstimatedTotalDueCents = Out.EstimatedIncomeTaxCents + Out.EstimatedCapGainsTaxCents;
	Out.SafeHarborInstallmentCents = RoundHalfToEven(static_cast<double>(Out.EstimatedTotalDueCents) * 0.25);
	return Out;
}
