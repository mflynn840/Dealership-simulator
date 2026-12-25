// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyRealEstateAndLandlord.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Construction/CountyConstructionSubsystem.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Lifecycle/CountyPlayerLifeSubsystem.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
	int64 MulDivRoundInt64(const int64 Value, const int64 Numerator, const int64 Denominator)
	{
		if (Denominator <= 0)
		{
			return 0;
		}
		const bool bNegative = (Value < 0) ^ (Numerator < 0);
		const int64 AbsValue = FMath::Abs(Value);
		const int64 AbsNum = FMath::Abs(Numerator);
		const int64 Result = (AbsValue * AbsNum + (Denominator / 2)) / Denominator;
		return bNegative ? -Result : Result;
	}

	int64 MulBpsInt64(const int64 AmountCents, const int32 Bps)
	{
		return MulDivRoundInt64(AmountCents, static_cast<int64>(Bps), 10000);
	}

	FString ConditionLetterGrade(const int32 Score)
	{
		if (Score >= 92) return TEXT("A");
		if (Score >= 82) return TEXT("B");
		if (Score >= 70) return TEXT("C");
		if (Score >= 55) return TEXT("D");
		return TEXT("F");
	}
}

ACountyRealEstateOffice::ACountyRealEstateOffice()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("RealEstateRoot"));
	SetRootComponent(Root);

	InteractVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("RealEstateInteractVolume"));
	InteractVolume->SetupAttachment(Root);
	InteractVolume->SetBoxExtent(FVector(280.f, 220.f, 160.f));
	InteractVolume->SetRelativeLocation(FVector(0.f, -80.f, 120.f));
	InteractVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractVolume->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	SignText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("RealEstateSignText"));
	SignText->SetupAttachment(Root);
	SignText->SetRelativeLocation(FVector(0.f, -340.f, 415.f));
	SignText->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
	SignText->SetHorizontalAlignment(EHTA_Center);
	SignText->SetWorldSize(30.f);
	SignText->SetTextRenderColor(FColor(126, 214, 186));
	SignText->SetText(FText::FromString(TEXT("ENTERPRISE COUNTY REALTY & MANAGEMENT")));

	StatusSignText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("RealEstateStatusSignText"));
	StatusSignText->SetupAttachment(Root);
	StatusSignText->SetRelativeLocation(FVector(0.f, -340.f, 372.f));
	StatusSignText->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
	StatusSignText->SetHorizontalAlignment(EHTA_Center);
	StatusSignText->SetWorldSize(18.f);
	StatusSignText->SetTextRenderColor(FColor(238, 240, 232));
	StatusSignText->SetText(FText::FromString(TEXT("[E] MLS · Escrow · Leases · Maintenance")));
}

void ACountyRealEstateOffice::BeginPlay()
{
	Super::BeginPlay();
	EnsureCatalogInitialized();
	RebuildVisualModules();
}

void ACountyRealEstateOffice::EnsureCatalogInitialized()
{
	if (Listings.IsEmpty())
	{
		SeedCountyCatalog();
	}
	if (ComparableSales.IsEmpty())
	{
		SeedComparableSales();
	}
	if (Leases.IsEmpty())
	{
		SeedStarterTenancy();
	}
	RefreshSignText();
}

FString ACountyRealEstateOffice::MakeNextId(const FString& Prefix)
{
	++NextSequenceId;
	return FString::Printf(TEXT("%s-%04d"), *Prefix, NextSequenceId);
}

void ACountyRealEstateOffice::SetActiveRole(const ECountyRERole NewRole)
{
	ActiveRole = NewRole;
	RefreshSignText();
}

void ACountyRealEstateOffice::AdvanceDays(const int32 Days)
{
	const int32 SafeDays = FMath::Clamp(Days, 1, 365);
	CurrentDay += SafeDays;

	for (FCountyListingRecord& Listing : Listings)
	{
		if (Listing.Status == ECountyREListingStatus::Listed || Listing.Status == ECountyREListingStatus::ShowingActive)
		{
			Listing.DaysOnMarket += SafeDays;
		}
	}

	ProcessOverdueRentLateFees();
	TickRenovationProjects(SafeDays);
	RefreshSignText();
}

void ACountyRealEstateOffice::SeedCountyCatalog()
{
	Listings.Reset();

	auto AddListing = [this](
		const FString& Id,
		const FString& MLS,
		const FString& Address,
		const ECountyREDistrict District,
		const ECountyREPropertyType Type,
		const ECountyREZoning Zoning,
		const int32 SqFt,
		const float Acres,
		const int32 Beds,
		const float Baths,
		const int32 YearBuilt,
		const ECountyRECondition Condition,
		const int64 ListPriceCents,
		const int64 TaxAssessCents,
		const int64 AnnualTaxCents,
		const int64 HOACents,
		const int64 RentEstCents,
		const bool bWater,
		const bool bSewer,
		const bool bElectric,
		const bool bGas,
		const bool bFiber,
		const FString& InOwner,
		const ECountyREListingStatus Status,
		const FString& Parcel,
		const FString& Desc,
		const bool bHasLien = false,
		const ECountyRELienType LienType = ECountyRELienType::None,
		const int64 LienAmountCents = 0)
	{
		FCountyListingRecord Rec;
		Rec.PropertyId = Id;
		Rec.MLSNumber = MLS;
		Rec.Address = Address;
		Rec.District = District;
		Rec.PropertyType = Type;
		Rec.Zoning = Zoning;
		Rec.SqFt = SqFt;
		Rec.LotAcres = Acres;
		Rec.Beds = Beds;
		Rec.Baths = Baths;
		Rec.YearBuilt = YearBuilt;
		Rec.Condition = Condition;
		Rec.ListPriceCents = ListPriceCents;
		Rec.MarketValueCents = ListPriceCents;
		Rec.TaxAssessmentCents = TaxAssessCents;
		Rec.AnnualPropertyTaxCents = AnnualTaxCents;
		Rec.HOAMonthlyFeeCents = HOACents;
		Rec.MonthlyRentEstimateCents = RentEstCents;
		Rec.Utilities.bWater = bWater;
		Rec.Utilities.bSewer = bSewer;
		Rec.Utilities.bElectric = bElectric;
		Rec.Utilities.bGas = bGas;
		Rec.Utilities.bFiber = bFiber;
		Rec.OwnerName = InOwner;
		Rec.Status = Status;
		Rec.ParcelTag = Parcel;
		Rec.Description = Desc;
		Rec.EnergyRating = (Condition == ECountyRECondition::TurnkeyLuxury) ? 88
			: (Condition == ECountyRECondition::Renovated) ? 80
			: (Condition == ECountyRECondition::Good) ? 68
			: (Condition == ECountyRECondition::Fair) ? 54 : 38;
		Rec.bHasSeededLien = bHasLien;
		Rec.SeededLienType = LienType;
		Rec.SeededLienAmountCents = LienAmountCents;
		Listings.Add(Rec);
	};

	// 16 realistic county listings spanning all 8 districts
	AddListing(TEXT("PROP-01"), TEXT("MLS-2601"), TEXT("118 Maple Creek Rd"),
		ECountyREDistrict::Residential, ECountyREPropertyType::StarterHome, ECountyREZoning::R1_SingleFamily,
		1180, 0.19f, 3, 1.5f, 1986, ECountyRECondition::Fair,
		18900000, 17400000, 219000, 0, 145000, true, true, true, true, false,
		TEXT("Arthur Pendelton"), ECountyREListingStatus::Listed, TEXT("RES-101"),
		TEXT("Classic starter ranch near Maple Creek Elementary with detached workshop shed."));

	AddListing(TEXT("PROP-02"), TEXT("MLS-2602"), TEXT("404 Birchwood Ln"),
		ECountyREDistrict::Residential, ECountyREPropertyType::FamilyHome, ECountyREZoning::R1_SingleFamily,
		2140, 0.34f, 4, 2.5f, 2004, ECountyRECondition::Good,
		32900000, 31500000, 396000, 6500, 235000, true, true, true, true, true,
		TEXT("Hannah Brooks"), ECountyREListingStatus::Listed, TEXT("RES-104"),
		TEXT("Two-story craftsman with fenced backyard, covered porch, and updated HVAC."));

	AddListing(TEXT("PROP-03"), TEXT("MLS-2603"), TEXT("72 Oakridge Duplex Ct"),
		ECountyREDistrict::Residential, ECountyREPropertyType::Duplex, ECountyREZoning::R2_MultiFamily,
		2460, 0.28f, 4, 3.0f, 1995, ECountyRECondition::Good,
		36500000, 35800000, 442000, 0, 290000, true, true, true, true, true,
		TEXT("Northgate Holdings LLC"), ECountyREListingStatus::Listed, TEXT("RES-202"),
		TEXT("Separately metered side-by-side duplex with strong commuter tenant history."),
		true, ECountyRELienType::MechanicsLien, 620000);

	AddListing(TEXT("PROP-04"), TEXT("MLS-2604"), TEXT("210 Harbor St Triplex"),
		ECountyREDistrict::Urban, ECountyREPropertyType::Triplex, ECountyREZoning::R2_MultiFamily,
		3120, 0.22f, 6, 3.0f, 1978, ECountyRECondition::Fair,
		42500000, 41200000, 515000, 0, 390000, true, true, true, true, true,
		TEXT("Victor Alvarez"), ECountyREListingStatus::Listed, TEXT("URB-110"),
		TEXT("Walkable three-unit brick building two blocks from downtown transit hub."));

	AddListing(TEXT("PROP-05"), TEXT("MLS-2605"), TEXT("55 Central Ave Lofts"),
		ECountyREDistrict::Urban, ECountyREPropertyType::MixedUseBuilding, ECountyREZoning::C2_CommercialCore,
		4200, 0.14f, 4, 4.0f, 1954, ECountyRECondition::Renovated,
		68500000, 66000000, 891000, 18000, 560000, true, true, true, true, true,
		TEXT("Civic Square Ventures"), ECountyREListingStatus::Listed, TEXT("URB-205"),
		TEXT("Ground-floor coffee shop footprint with two sunlit upstairs residential lofts."));

	AddListing(TEXT("PROP-06"), TEXT("MLS-2606"), TEXT("14 Main St Retail Block"),
		ECountyREDistrict::Commercial, ECountyREPropertyType::RetailStorefront, ECountyREZoning::C1_NeighborhoodRetail,
		2800, 0.18f, 0, 2.0f, 1969, ECountyRECondition::Good,
		54000000, 52000000, 728000, 12000, 445000, true, true, true, true, true,
		TEXT("Evelyn Mercer"), ECountyREListingStatus::Listed, TEXT("COM-014"),
		TEXT("High-visibility corner storefront with glass display bays and alley loading."));

	AddListing(TEXT("PROP-07"), TEXT("MLS-2607"), TEXT("309 Commerce Pkwy Suites"),
		ECountyREDistrict::Commercial, ECountyREPropertyType::OfficeSuite, ECountyREZoning::C2_CommercialCore,
		3850, 0.31f, 0, 3.0f, 2012, ECountyRECondition::Renovated,
		74000000, 71500000, 962000, 24000, 620000, true, true, true, true, true,
		TEXT("Redwood Partners"), ECountyREListingStatus::Listed, TEXT("COM-309"),
		TEXT("Turnkey medical/legal office suite featuring fiber trunk and 14 paved stalls."));

	AddListing(TEXT("PROP-08"), TEXT("MLS-2608"), TEXT("88 Courthouse Way Annex"),
		ECountyREDistrict::Civic, ECountyREPropertyType::OfficeSuite, ECountyREZoning::CV_Civic,
		2950, 0.40f, 0, 2.5f, 1988, ECountyRECondition::Good,
		49500000, 48000000, 0, 0, 385000, true, true, true, true, true,
		TEXT("Enterprise County Trust"), ECountyREListingStatus::Listed, TEXT("CIV-088"),
		TEXT("Surplus civic annex suited for nonprofit offices, records bureau, or clinic."));

	AddListing(TEXT("PROP-09"), TEXT("MLS-2609"), TEXT("1201 Foundry Rd Warehouse"),
		ECountyREDistrict::Industrial, ECountyREPropertyType::Warehouse, ECountyREZoning::I1_LightIndustrial,
		8600, 1.35f, 0, 2.0f, 1991, ECountyRECondition::Fair,
		62000000, 59500000, 812000, 0, 510000, true, true, true, true, false,
		TEXT("Ironline Logistics"), ECountyREListingStatus::Listed, TEXT("IND-1201"),
		TEXT("Clear-span steel warehouse with two dock-high bays and 3-phase power."),
		true, ECountyRELienType::TaxLien, 1450000);

	AddListing(TEXT("PROP-10"), TEXT("MLS-2610"), TEXT("1255 Depot Spur Flex Bay"),
		ECountyREDistrict::Industrial, ECountyREPropertyType::IndustrialBay, ECountyREZoning::I1_LightIndustrial,
		5200, 0.85f, 0, 1.5f, 2008, ECountyRECondition::Good,
		48500000, 47000000, 610000, 0, 395000, true, true, true, false, true,
		TEXT("Apex Fabrication Co"), ECountyREListingStatus::Listed, TEXT("IND-1255"),
		TEXT("Modern contractor bay with 16ft roll-up door, fenced yard, and mezzanine."));

	AddListing(TEXT("PROP-11"), TEXT("MLS-2611"), TEXT("910 Greenvalley Farmstead"),
		ECountyREDistrict::Rural, ECountyREPropertyType::Farmstead, ECountyREZoning::AG_Agricultural,
		2350, 18.50f, 3, 2.0f, 1948, ECountyRECondition::Fair,
		58500000, 57000000, 345000, 0, 265000, true, false, true, true, false,
		TEXT("Mabel Greenvalley Estate"), ECountyREListingStatus::Listed, TEXT("RUR-910"),
		TEXT("Heritage farmhouse, red timber barn, irrigated loam plots, and spring creek."),
		true, ECountyRELienType::MunicipalFine, 325000);

	AddListing(TEXT("PROP-12"), TEXT("MLS-2612"), TEXT("642 Old Mill Rd Acreage"),
		ECountyREDistrict::Rural, ECountyREPropertyType::VacantParcel, ECountyREZoning::AG_Agricultural,
		0, 12.00f, 0, 0.0f, 0, ECountyRECondition::Good,
		16800000, 16200000, 118000, 0, 0, true, false, true, false, false,
		TEXT("County Land Bank"), ECountyREListingStatus::Listed, TEXT("RUR-642"),
		TEXT("Cleared pastureland ideal for orchard planting, barn expansion, or homestead."));

	AddListing(TEXT("PROP-13"), TEXT("MLS-2613"), TEXT("01 Sunset Bluff Wilderness"),
		ECountyREDistrict::Wilderness, ECountyREPropertyType::VacantParcel, ECountyREZoning::W1_Wilderness,
		0, 24.00f, 0, 0.0f, 0, ECountyRECondition::Good,
		14200000, 13600000, 92000, 0, 0, false, false, false, false, false,
		TEXT("Pine Crest Timber"), ECountyREListingStatus::Listed, TEXT("WLD-001"),
		TEXT("Secluded pine ridge parcel with gravel fire road and dramatic canyon overlook."));

	AddListing(TEXT("PROP-14"), TEXT("MLS-2614"), TEXT("19 Timberline Cabin Lot"),
		ECountyREDistrict::Wilderness, ECountyREPropertyType::StarterHome, ECountyREZoning::W1_Wilderness,
		920, 4.20f, 2, 1.0f, 1999, ECountyRECondition::Distressed,
		12800000, 12200000, 114000, 0, 105000, true, false, true, false, false,
		TEXT("Caleb Boone"), ECountyREListingStatus::Listed, TEXT("WLD-019"),
		TEXT("Off-grid cedar cabin needing roof flashing, stove flue work, and deck boards."));

	AddListing(TEXT("PROP-15"), TEXT("MLS-2615"), TEXT("808 Heron Point Estate"),
		ECountyREDistrict::Lakefront, ECountyREPropertyType::LakefrontEstate, ECountyREZoning::R1_SingleFamily,
		4100, 1.45f, 5, 4.5f, 2018, ECountyRECondition::TurnkeyLuxury,
		124500000, 121000000, 1580000, 32000, 680000, true, true, true, true, true,
		TEXT("Sloane Gallagher"), ECountyREListingStatus::Listed, TEXT("LKF-808"),
		TEXT("Panoramic Lake Heron residence with private boat dock, stone hearth, and guest wing."));

	AddListing(TEXT("PROP-16"), TEXT("MLS-2616"), TEXT("412 Cove View Retreat"),
		ECountyREDistrict::Lakefront, ECountyREPropertyType::FamilyHome, ECountyREZoning::R1_SingleFamily,
		2280, 0.62f, 3, 2.5f, 2006, ECountyRECondition::Renovated,
		69500000, 67500000, 880000, 19000, 415000, true, true, true, true, true,
		TEXT("Nolan Pierce"), ECountyREListingStatus::Listed, TEXT("LKF-412"),
		TEXT("Remodeled cove home with cedar dock access, vaulted kitchen, and sunrise deck."));
}

void ACountyRealEstateOffice::SeedComparableSales()
{
	ComparableSales.Reset();

	auto AddComp = [this](
		const FString& Id,
		const FString& Addr,
		const ECountyREDistrict Dist,
		const ECountyREPropertyType Type,
		const int32 SqFt,
		const int32 Beds,
		const float Baths,
		const ECountyRECondition Cond,
		const int64 PriceCents,
		const int32 Day,
		const int32 DOM,
		const float Miles)
	{
		FCountyREComparableSale C;
		C.CompId = Id;
		C.Address = Addr;
		C.District = Dist;
		C.PropertyType = Type;
		C.SqFt = SqFt;
		C.Beds = Beds;
		C.Baths = Baths;
		C.Condition = Cond;
		C.SalePriceCents = PriceCents;
		C.ClosedDay = Day;
		C.DaysOnMarket = DOM;
		C.DistanceMiles = Miles;
		ComparableSales.Add(C);
	};

	// Residential
	AddComp(TEXT("CMP-01"), TEXT("104 Maple Creek Rd"), ECountyREDistrict::Residential, ECountyREPropertyType::StarterHome, 1120, 3, 1.5f, ECountyRECondition::Fair, 18100000, -18, 22, 0.2f);
	AddComp(TEXT("CMP-02"), TEXT("132 Maple Creek Rd"), ECountyREDistrict::Residential, ECountyREPropertyType::StarterHome, 1260, 3, 2.0f, ECountyRECondition::Good, 20400000, -34, 14, 0.3f);
	AddComp(TEXT("CMP-03"), TEXT("398 Birchwood Ln"), ECountyREDistrict::Residential, ECountyREPropertyType::FamilyHome, 2080, 4, 2.5f, ECountyRECondition::Good, 31900000, -25, 19, 0.2f);
	AddComp(TEXT("CMP-04"), TEXT("419 Birchwood Ln"), ECountyREDistrict::Residential, ECountyREPropertyType::FamilyHome, 2250, 4, 3.0f, ECountyRECondition::Renovated, 35600000, -41, 11, 0.4f);
	AddComp(TEXT("CMP-05"), TEXT("66 Oakridge Duplex Ct"), ECountyREDistrict::Residential, ECountyREPropertyType::Duplex, 2400, 4, 3.0f, ECountyRECondition::Good, 35800000, -28, 26, 0.1f);
	AddComp(TEXT("CMP-06"), TEXT("91 Elmwood Duplex Pl"), ECountyREDistrict::Residential, ECountyREPropertyType::Duplex, 2550, 4, 3.0f, ECountyRECondition::Good, 37900000, -52, 31, 0.6f);

	// Urban
	AddComp(TEXT("CMP-07"), TEXT("198 Harbor St"), ECountyREDistrict::Urban, ECountyREPropertyType::Triplex, 3000, 6, 3.0f, ECountyRECondition::Fair, 41200000, -19, 27, 0.2f);
	AddComp(TEXT("CMP-08"), TEXT("224 Harbor St"), ECountyREDistrict::Urban, ECountyREPropertyType::Triplex, 3240, 6, 3.5f, ECountyRECondition::Good, 45900000, -44, 18, 0.3f);
	AddComp(TEXT("CMP-09"), TEXT("41 Central Ave"), ECountyREDistrict::Urban, ECountyREPropertyType::MixedUseBuilding, 4050, 4, 4.0f, ECountyRECondition::Renovated, 66800000, -33, 21, 0.2f);

	// Commercial
	AddComp(TEXT("CMP-10"), TEXT("22 Main St"), ECountyREDistrict::Commercial, ECountyREPropertyType::RetailStorefront, 2650, 0, 2.0f, ECountyRECondition::Good, 51500000, -21, 29, 0.1f);
	AddComp(TEXT("CMP-11"), TEXT("48 Main St"), ECountyREDistrict::Commercial, ECountyREPropertyType::RetailStorefront, 2950, 0, 2.0f, ECountyRECondition::Renovated, 59000000, -60, 17, 0.4f);
	AddComp(TEXT("CMP-12"), TEXT("290 Commerce Pkwy"), ECountyREDistrict::Commercial, ECountyREPropertyType::OfficeSuite, 3700, 0, 3.0f, ECountyRECondition::Renovated, 71200000, -39, 24, 0.3f);

	// Civic
	AddComp(TEXT("CMP-13"), TEXT("74 Courthouse Way"), ECountyREDistrict::Civic, ECountyREPropertyType::OfficeSuite, 2850, 0, 2.5f, ECountyRECondition::Good, 47800000, -47, 35, 0.2f);

	// Industrial
	AddComp(TEXT("CMP-14"), TEXT("1180 Foundry Rd"), ECountyREDistrict::Industrial, ECountyREPropertyType::Warehouse, 8200, 0, 2.0f, ECountyRECondition::Fair, 59800000, -29, 41, 0.3f);
	AddComp(TEXT("CMP-15"), TEXT("1290 Foundry Rd"), ECountyREDistrict::Industrial, ECountyREPropertyType::Warehouse, 9100, 0, 2.0f, ECountyRECondition::Good, 66400000, -56, 33, 0.5f);
	AddComp(TEXT("CMP-16"), TEXT("1240 Depot Spur"), ECountyREDistrict::Industrial, ECountyREPropertyType::IndustrialBay, 5000, 0, 1.5f, ECountyRECondition::Good, 46900000, -37, 25, 0.2f);

	// Rural
	AddComp(TEXT("CMP-17"), TEXT("885 Greenvalley Rd"), ECountyREDistrict::Rural, ECountyREPropertyType::Farmstead, 2200, 3, 2.0f, ECountyRECondition::Fair, 55800000, -42, 48, 0.9f);
	AddComp(TEXT("CMP-18"), TEXT("940 Cider Mill Ln"), ECountyREDistrict::Rural, ECountyREPropertyType::Farmstead, 2450, 4, 2.0f, ECountyRECondition::Good, 62200000, -68, 36, 1.4f);
	AddComp(TEXT("CMP-19"), TEXT("610 Old Mill Rd"), ECountyREDistrict::Rural, ECountyREPropertyType::VacantParcel, 0, 0, 0.0f, ECountyRECondition::Good, 15900000, -51, 55, 0.8f);

	// Wilderness
	AddComp(TEXT("CMP-20"), TEXT("07 Sunset Bluff"), ECountyREDistrict::Wilderness, ECountyREPropertyType::VacantParcel, 0, 0, 0.0f, ECountyRECondition::Good, 13800000, -44, 62, 1.1f);
	AddComp(TEXT("CMP-21"), TEXT("12 Timberline Rd"), ECountyREDistrict::Wilderness, ECountyREPropertyType::StarterHome, 980, 2, 1.0f, ECountyRECondition::Fair, 14600000, -38, 40, 0.7f);

	// Lakefront
	AddComp(TEXT("CMP-22"), TEXT("792 Heron Point"), ECountyREDistrict::Lakefront, ECountyREPropertyType::LakefrontEstate, 3950, 5, 4.0f, ECountyRECondition::TurnkeyLuxury, 119800000, -26, 20, 0.3f);
	AddComp(TEXT("CMP-23"), TEXT("824 Heron Point"), ECountyREDistrict::Lakefront, ECountyREPropertyType::LakefrontEstate, 4250, 5, 4.5f, ECountyRECondition::TurnkeyLuxury, 129500000, -54, 15, 0.5f);
	AddComp(TEXT("CMP-24"), TEXT("405 Cove View"), ECountyREDistrict::Lakefront, ECountyREPropertyType::FamilyHome, 2190, 3, 2.5f, ECountyRECondition::Renovated, 66800000, -31, 18, 0.2f);
}

void ACountyRealEstateOffice::SeedStarterTenancy()
{
	// Seed one active lease on PROP-03 (Oakridge Duplex) so deed transfer lease preservation works immediately.
	if (FCountyListingRecord* Duplex = FindListingMutable(TEXT("PROP-03")))
	{
		FCountyLeaseRecord Lease;
		Lease.LeaseId = TEXT("LEASE-0001");
		Lease.PropertyId = Duplex->PropertyId;
		Lease.LandlordName = Duplex->OwnerName;
		Lease.TenantId = TEXT("TEN-0001");
		Lease.TenantName = TEXT("Elena Rostova");
		Lease.StartDay = 1;
		Lease.EndDay = 366;
		Lease.MonthlyRentCents = 285000;
		Lease.SecurityDepositCents = 285000;
		Lease.DepositEscrowHeldCents = 285000;
		Lease.GracePeriodDays = DefaultGracePeriodDays;
		Lease.LateFeeBps = 500;
		Lease.RenewalIncreaseCapBps = DefaultRenewalCapBps;
		Lease.Status = ECountyRELeaseStatus::Active;
		Lease.TenantAccessKeyToken = TEXT("KEY-PROP03-ELENA-01");
		Lease.TenantSatisfaction = 0.90f;
		Lease.HabitabilityScore = 0.95f;
		Lease.LastAnnualInspectionDay = 1;
		Lease.LastInspectionScore = 92;
		Leases.Add(Lease);
		Duplex->ActiveLeaseId = Lease.LeaseId;
	}
}

void ACountyRealEstateOffice::GetPlayerStatMultipliers(float& OutCharmMult, float& OutIntelMult, float& OutDexMult) const
{
	OutCharmMult = 1.0f;
	OutIntelMult = 1.0f;
	OutDexMult = 1.0f;

	if (UWorld* World = GetWorld())
	{
		if (UCountyPlayerLifeSubsystem* Life = World->GetSubsystem<UCountyPlayerLifeSubsystem>())
		{
			const FCountyPlayerStatsRecord& Stats = Life->GetDynasty().Stats;
			OutCharmMult = Life->GetSalesTipMultiplier();
			OutIntelMult = Life->GetMechanicPayoutMultiplier();
			OutDexMult = 0.82f + Stats.Dexterity * 0.06f;
		}
	}
}

bool ACountyRealEstateOffice::TryDebit(const int64 AmountCents, const FString& Reason) const
{
	if (AmountCents <= 0)
	{
		return true;
	}
	if (UWorld* World = GetWorld())
	{
		if (UCountyConstructionSubsystem* Con = World->GetSubsystem<UCountyConstructionSubsystem>())
		{
			return Con->DebitPlayer(AmountCents, Reason);
		}
	}
	return true;
}

void ACountyRealEstateOffice::CreditRevenue(const int64 AmountCents, const FString& Reason) const
{
	if (AmountCents <= 0)
	{
		return;
	}
	if (UWorld* World = GetWorld())
	{
		if (UCountyConstructionSubsystem* Con = World->GetSubsystem<UCountyConstructionSubsystem>())
		{
			Con->CreditPlayerRevenue(AmountCents, Reason);
		}
	}
}

int64 ACountyRealEstateOffice::ConditionMultiplierBps(const ECountyRECondition Condition)
{
	switch (Condition)
	{
	case ECountyRECondition::Distressed:    return 8200;
	case ECountyRECondition::Fair:          return 9300;
	case ECountyRECondition::Good:          return 10000;
	case ECountyRECondition::Renovated:     return 11100;
	case ECountyRECondition::TurnkeyLuxury: return 12400;
	default:                                return 10000;
	}
}

ECountyRECondition ACountyRealEstateOffice::StepConditionUp(const ECountyRECondition Condition)
{
	switch (Condition)
	{
	case ECountyRECondition::Distressed:    return ECountyRECondition::Fair;
	case ECountyRECondition::Fair:          return ECountyRECondition::Good;
	case ECountyRECondition::Good:          return ECountyRECondition::Renovated;
	case ECountyRECondition::Renovated:     return ECountyRECondition::TurnkeyLuxury;
	case ECountyRECondition::TurnkeyLuxury:
	default:                                return ECountyRECondition::TurnkeyLuxury;
	}
}

// =========================================================================
// Brokerage Deal Pipeline (BUS-18)
// =========================================================================

bool ACountyRealEstateOffice::RunAppraisal(const FString& PropertyId, FCountyREAppraisalReport& OutReport)
{
	EnsureCatalogInitialized();
	FCountyListingRecord* Listing = FindListingMutable(PropertyId);
	if (!Listing)
	{
		return false;
	}

	// Score candidate comparable sales preferring same district and property type.
	struct FScoredComp
	{
		int32 Index = 0;
		int32 Score = 0;
	};
	TArray<FScoredComp> Candidates;
	for (int32 i = 0; i < ComparableSales.Num(); ++i)
	{
		const FCountyREComparableSale& Comp = ComparableSales[i];
		int32 Score = 0;
		if (Comp.District == Listing->District) Score += 60;
		if (Comp.PropertyType == Listing->PropertyType) Score += 50;
		const int32 SqFtDiff = FMath::Abs(Comp.SqFt - Listing->SqFt);
		if (SqFtDiff <= 250) Score += 25;
		else if (SqFtDiff <= 600) Score += 10;
		if (Comp.Condition == Listing->Condition) Score += 12;
		Candidates.Add({ i, Score });
	}
	Candidates.Sort([](const FScoredComp& A, const FScoredComp& B) { return A.Score > B.Score; });

	TArray<FCountyREComparableSale> Selected;
	int64 AdjustedSum = 0;
	int64 MinAdj = MAX_int64;
	int64 MaxAdj = 0;
	const int32 TargetCount = FMath::Min(3, Candidates.Num());

	for (int32 k = 0; k < TargetCount; ++k)
	{
		FCountyREComparableSale Comp = ComparableSales[Candidates[k].Index];
		int64 Adjustment = 0;

		// Living-area adjustment at $105/sqft (10500 cents)
		if (Listing->SqFt > 0 && Comp.SqFt > 0)
		{
			Adjustment += static_cast<int64>(Listing->SqFt - Comp.SqFt) * 10500;
		}
		// Bed/bath adjustments
		Adjustment += static_cast<int64>(Listing->Beds - Comp.Beds) * 950000;
		Adjustment += FMath::RoundToInt64((Listing->Baths - Comp.Baths) * 650000.0f);

		// Condition normalization
		const int64 SubjectBps = ConditionMultiplierBps(Listing->Condition);
		const int64 CompBps = ConditionMultiplierBps(Comp.Condition);
		if (CompBps > 0 && SubjectBps != CompBps)
		{
			Adjustment += MulDivRoundInt64(Comp.SalePriceCents, SubjectBps - CompBps, CompBps);
		}

		Comp.AdjustmentCents = Adjustment;
		const int64 AdjustedValue = FMath::Max<int64>(500000, Comp.SalePriceCents + Adjustment);
		AdjustedSum += AdjustedValue;
		MinAdj = FMath::Min(MinAdj, AdjustedValue);
		MaxAdj = FMath::Max(MaxAdj, AdjustedValue);
		Selected.Add(Comp);
	}

	if (Selected.IsEmpty())
	{
		return false;
	}

	const int64 BaseAppraised = (AdjustedSum / Selected.Num()) + Listing->RenovationValueBonusCents;
	const int32 UtilityBonusBps = (Listing->Utilities.bFiber ? 150 : 0) + (Listing->Utilities.HasHabitableUtilities() ? 0 : -500);
	const int64 FinalAppraised = FMath::Max<int64>(500000, BaseAppraised + MulBpsInt64(BaseAppraised, UtilityBonusBps));

	FCountyREAppraisalReport Report;
	Report.ReportId = MakeNextId(TEXT("APR"));
	Report.PropertyId = Listing->PropertyId;
	Report.AppraisalDay = CurrentDay;
	Report.AppraisedValueCents = FinalAppraised;
	Report.PricePerSqFtCents = (Listing->SqFt > 0) ? (FinalAppraised / Listing->SqFt) : 0;
	Report.LowRangeCents = (MinAdj == MAX_int64) ? FinalAppraised : (MinAdj + Listing->RenovationValueBonusCents);
	Report.HighRangeCents = (MaxAdj == 0) ? FinalAppraised : (MaxAdj + Listing->RenovationValueBonusCents);
	Report.Confidence = FMath::Clamp(0.68f + 0.08f * Selected.Num() + ((Candidates[0].Score >= 110) ? 0.06f : -0.05f), 0.50f, 0.98f);
	Report.Comps = Selected;
	Report.SummaryNotes = FString::Printf(
		TEXT("Grounded in %d county comparable sales (%s district). Adjusted range $%lld-$%lld."),
		Selected.Num(),
		*DistrictToLabel(Listing->District),
		Report.LowRangeCents / 100,
		Report.HighRangeCents / 100);

	Listing->MarketValueCents = FinalAppraised;
	if (Listing->Status == ECountyREListingStatus::Draft || Listing->Status == ECountyREListingStatus::AppraisalPending)
	{
		Listing->Status = ECountyREListingStatus::Listed;
	}

	AppraisalReports.Add(Report);
	OutReport = Report;
	RefreshSignText();
	return true;
}

bool ACountyRealEstateOffice::SignListingAgreement(
	const FString& PropertyId,
	const FString& OwnerName,
	const int64 ListPriceCents,
	const int32 TotalCommissionBps,
	const int32 ListingSplitShareBps,
	const int32 DurationDays,
	const bool bExclusive,
	FCountyListingAgreement& OutAgreement)
{
	EnsureCatalogInitialized();
	FCountyListingRecord* Listing = FindListingMutable(PropertyId);
	if (!Listing || OwnerName.TrimStartAndEnd().IsEmpty() || ListPriceCents <= 0)
	{
		return false;
	}

	// Only deed owner may authorize a listing agreement.
	if (!Listing->OwnerName.Equals(OwnerName, ESearchCase::IgnoreCase))
	{
		return false;
	}

	// Reject modifying a frozen agreement after offer acceptance.
	if (const FCountyListingAgreement* Existing = FindAgreementForPropertyMutable(PropertyId))
	{
		if (Existing->bFrozenByAcceptedOffer)
		{
			return false;
		}
	}

	const int32 ClampedCommBps = FMath::Clamp(TotalCommissionBps, 100, DefaultMaxCommissionBps);
	const int32 ClampedSplitBps = FMath::Clamp(ListingSplitShareBps, 0, 10000);
	const int32 SafeDuration = FMath::Clamp(DurationDays, 14, 365);

	FCountyListingAgreement Agreement;
	Agreement.AgreementId = MakeNextId(TEXT("LAG"));
	Agreement.PropertyId = Listing->PropertyId;
	Agreement.OwnerName = Listing->OwnerName;
	Agreement.AuthorizedListPriceCents = ListPriceCents;
	Agreement.TotalCommissionBps = ClampedCommBps;
	Agreement.ListingSplitShareBps = ClampedSplitBps;
	Agreement.StartDay = CurrentDay;
	Agreement.ExpiryDay = CurrentDay + SafeDuration;
	Agreement.bExclusiveRightToSell = bExclusive;
	Agreement.bOwnerSigned = true;
	Agreement.bFrozenByAcceptedOffer = false;

	ListingAgreements.RemoveAll([&PropertyId](const FCountyListingAgreement& A) { return A.PropertyId == PropertyId && !A.bFrozenByAcceptedOffer; });
	ListingAgreements.Add(Agreement);

	Listing->ListPriceCents = ListPriceCents;
	if (Listing->Status == ECountyREListingStatus::Draft || Listing->Status == ECountyREListingStatus::AppraisalPending
		|| Listing->Status == ECountyREListingStatus::Withdrawn || Listing->Status == ECountyREListingStatus::Expired)
	{
		Listing->Status = ECountyREListingStatus::Listed;
	}

	OutAgreement = Agreement;
	RefreshSignText();
	return true;
}

bool ACountyRealEstateOffice::HostOpenHouse(
	const FString& PropertyId,
	const FString& StagingTheme,
	const int64 StagingBudgetCents,
	FCountyREOpenHouseRecord& OutSession)
{
	EnsureCatalogInitialized();
	FCountyListingRecord* Listing = FindListingMutable(PropertyId);
	if (!Listing)
	{
		return false;
	}
	if (Listing->Status != ECountyREListingStatus::Listed && Listing->Status != ECountyREListingStatus::ShowingActive)
	{
		return false;
	}

	const int64 SafeBudget = FMath::Max<int64>(0, StagingBudgetCents);
	if (!TryDebit(SafeBudget, FString::Printf(TEXT("Open House Staging: %s"), *Listing->Address)))
	{
		return false;
	}

	float CharmMult = 1.0f;
	float IntelMult = 1.0f;
	float DexMult = 1.0f;
	GetPlayerStatMultipliers(CharmMult, IntelMult, DexMult);

	const float BudgetBoost = FMath::Clamp(static_cast<float>(SafeBudget) / 150000.0f, 0.0f, 0.18f);
	const float AppealMult = FMath::Clamp(1.0f + BudgetBoost + (CharmMult - 0.85f) * 0.25f, 1.0f, 1.32f);
	const int32 BaseAttendees = 6 + static_cast<int32>(Listing->Condition) * 2 + (Listing->District == ECountyREDistrict::Lakefront ? 4 : 0);
	const int32 Attendees = FMath::Max(4, FMath::RoundToInt(static_cast<float>(BaseAttendees) * AppealMult));
	const int32 QualifiedLeads = FMath::Max(1, FMath::RoundToInt(static_cast<float>(Attendees) * (0.28f + BudgetBoost)));

	FCountyREOpenHouseRecord Session;
	Session.SessionId = MakeNextId(TEXT("OPH"));
	Session.PropertyId = Listing->PropertyId;
	Session.Day = CurrentDay;
	Session.Attendees = Attendees;
	Session.QualifiedLeads = QualifiedLeads;
	Session.StagingBudgetCents = SafeBudget;
	Session.AppealMultiplier = AppealMult;
	Session.FeedbackScore = FMath::Clamp(0.68f + BudgetBoost + (CharmMult - 0.90f) * 0.20f, 0.35f, 0.99f);
	Session.StagingTheme = StagingTheme.IsEmpty() ? TEXT("Warm Modern Neutral") : StagingTheme;

	Listing->StagingAppealMultiplier = FMath::Max(Listing->StagingAppealMultiplier, AppealMult);
	Listing->Status = ECountyREListingStatus::ShowingActive;

	OpenHouses.Add(Session);
	OutSession = Session;
	RefreshSignText();
	return true;
}

bool ACountyRealEstateOffice::SubmitOffer(
	const FString& PropertyId,
	const FString& BuyerName,
	const int64 OfferPriceCents,
	const int64 EarnestMoneyCents,
	const int32 DownPaymentBps,
	const bool bFinancingContingency,
	const bool bInspectionContingency,
	const int32 ClosingDaysFromNow,
	const bool bBuyerFundsVerified,
	FCountyREOfferRecord& OutOffer)
{
	EnsureCatalogInitialized();
	FCountyListingRecord* Listing = FindListingMutable(PropertyId);
	if (!Listing || BuyerName.TrimStartAndEnd().IsEmpty() || OfferPriceCents <= 0 || EarnestMoneyCents < 0)
	{
		return false;
	}
	if (Listing->Status != ECountyREListingStatus::Listed
		&& Listing->Status != ECountyREListingStatus::ShowingActive
		&& Listing->Status != ECountyREListingStatus::OfferReceived)
	{
		return false;
	}

	FCountyREOfferRecord Offer;
	Offer.OfferId = MakeNextId(TEXT("OFR"));
	Offer.PropertyId = Listing->PropertyId;
	Offer.BuyerName = BuyerName;
	Offer.OfferPriceCents = OfferPriceCents;
	Offer.EarnestMoneyCents = EarnestMoneyCents;
	Offer.DownPaymentBps = FMath::Clamp(DownPaymentBps, 0, 10000);
	Offer.bFinancingContingency = bFinancingContingency;
	Offer.bInspectionContingency = bInspectionContingency;
	Offer.InspectionPeriodDays = bInspectionContingency ? 10 : 0;
	Offer.SubmittedDay = CurrentDay;
	Offer.ClosingTargetDay = CurrentDay + FMath::Clamp(ClosingDaysFromNow, 7, 120);
	Offer.RevisionRound = 1;
	Offer.Status = ECountyREOfferStatus::Submitted;
	Offer.bBuyerFundsVerified = bBuyerFundsVerified;
	Offer.bEarnestDeposited = false;
	Offer.Notes = TEXT("Initial buyer purchase offer.");

	Listing->Status = ECountyREListingStatus::OfferReceived;
	Offers.Add(Offer);
	OutOffer = Offer;
	RefreshSignText();
	return true;
}

bool ACountyRealEstateOffice::CounterOffer(
	const FString& OfferId,
	const bool bFromSeller,
	const int64 CounterPriceCents,
	const int64 SellerCreditCents,
	const int32 NewClosingTargetDay,
	const FString& Notes)
{
	FCountyREOfferRecord* Offer = FindOfferMutable(OfferId);
	if (!Offer || CounterPriceCents <= 0 || SellerCreditCents < 0)
	{
		return false;
	}
	if (Offer->Status != ECountyREOfferStatus::Submitted
		&& Offer->Status != ECountyREOfferStatus::CounteredBySeller
		&& Offer->Status != ECountyREOfferStatus::CounteredByBuyer)
	{
		return false;
	}

	Offer->OfferPriceCents = CounterPriceCents;
	Offer->SellerCreditCents = FMath::Min(SellerCreditCents, CounterPriceCents / 5);
	if (NewClosingTargetDay > CurrentDay)
	{
		Offer->ClosingTargetDay = NewClosingTargetDay;
	}
	++Offer->RevisionRound;
	Offer->Status = bFromSeller ? ECountyREOfferStatus::CounteredBySeller : ECountyREOfferStatus::CounteredByBuyer;
	Offer->Notes = Notes;
	return true;
}

bool ACountyRealEstateOffice::AcceptOfferAndOpenEscrow(const FString& OfferId, FCountyREEscrowAccount& OutEscrow)
{
	FCountyREOfferRecord* Offer = FindOfferMutable(OfferId);
	if (!Offer)
	{
		return false;
	}
	if (Offer->Status != ECountyREOfferStatus::Submitted
		&& Offer->Status != ECountyREOfferStatus::CounteredBySeller
		&& Offer->Status != ECountyREOfferStatus::CounteredByBuyer)
	{
		return false;
	}
	// Buyer funds must be verified before entering escrow (BUS-18 invariant).
	if (!Offer->bBuyerFundsVerified)
	{
		return false;
	}

	FCountyListingRecord* Listing = FindListingMutable(Offer->PropertyId);
	if (!Listing)
	{
		return false;
	}

	// Ensure no other active escrow already exists for this property.
	for (const FCountyREEscrowAccount& Existing : Escrows)
	{
		if (Existing.PropertyId == Listing->PropertyId && !Existing.bClosed && !Existing.bCancelledRefunded)
		{
			return false;
		}
	}

	Offer->Status = ECountyREOfferStatus::Accepted;
	Offer->bEarnestDeposited = true;

	// Reject competing pending offers on the same property.
	for (FCountyREOfferRecord& Other : Offers)
	{
		if (Other.PropertyId == Listing->PropertyId && Other.OfferId != Offer->OfferId
			&& (Other.Status == ECountyREOfferStatus::Submitted
				|| Other.Status == ECountyREOfferStatus::CounteredBySeller
				|| Other.Status == ECountyREOfferStatus::CounteredByBuyer))
		{
			Other.Status = ECountyREOfferStatus::Rejected;
			Other.Notes = TEXT("Another offer entered escrow.");
		}
	}

	// Freeze agreed price & commission on listing agreement (BUS-18).
	if (FCountyListingAgreement* Agreement = FindAgreementForPropertyMutable(Listing->PropertyId))
	{
		Agreement->bFrozenByAcceptedOffer = true;
	}
	else
	{
		FCountyListingAgreement DefaultAgree;
		DefaultAgree.AgreementId = MakeNextId(TEXT("LAG"));
		DefaultAgree.PropertyId = Listing->PropertyId;
		DefaultAgree.OwnerName = Listing->OwnerName;
		DefaultAgree.AuthorizedListPriceCents = Listing->ListPriceCents;
		DefaultAgree.TotalCommissionBps = 600;
		DefaultAgree.ListingSplitShareBps = 5000;
		DefaultAgree.StartDay = CurrentDay;
		DefaultAgree.ExpiryDay = CurrentDay + 90;
		DefaultAgree.bExclusiveRightToSell = true;
		DefaultAgree.bOwnerSigned = true;
		DefaultAgree.bFrozenByAcceptedOffer = true;
		ListingAgreements.Add(DefaultAgree);
	}

	FCountyREEscrowAccount Escrow;
	Escrow.EscrowId = MakeNextId(TEXT("ESC"));
	Escrow.PropertyId = Listing->PropertyId;
	Escrow.OfferId = Offer->OfferId;
	Escrow.BuyerName = Offer->BuyerName;
	Escrow.SellerName = Listing->OwnerName;
	Escrow.OpenedDay = CurrentDay;
	Escrow.TargetClosingDay = Offer->ClosingTargetDay;
	Escrow.EarnestHeldCents = Offer->EarnestMoneyCents;
	Escrow.TitleSearchFeeCents = 45000;
	Escrow.RecordingFeeCents = 17500;
	Escrow.TransferTaxBps = 100;

	Listing->Status = ECountyREListingStatus::UnderContract;
	Escrows.Add(Escrow);
	OutEscrow = Escrow;
	RefreshSignText();
	return true;
}

bool ACountyRealEstateOffice::CancelOfferOrEscrow(
	const FString& OfferId,
	const FString& Reason,
	int64& OutRefundedEarnestCents)
{
	OutRefundedEarnestCents = 0;
	FCountyREOfferRecord* Offer = FindOfferMutable(OfferId);
	if (!Offer)
	{
		return false;
	}
	if (Offer->Status == ECountyREOfferStatus::Withdrawn || Offer->Status == ECountyREOfferStatus::Rejected)
	{
		return false;
	}

	for (FCountyREEscrowAccount& Escrow : Escrows)
	{
		if (Escrow.OfferId == Offer->OfferId)
		{
			if (Escrow.bClosed || Escrow.bCancelledRefunded)
			{
				return false;
			}
			OutRefundedEarnestCents = Escrow.EarnestHeldCents;
			Escrow.EarnestHeldCents = 0;
			Escrow.bCancelledRefunded = true;
			break;
		}
	}

	Offer->Status = ECountyREOfferStatus::Withdrawn;
	Offer->Notes = Reason;

	if (FCountyListingRecord* Listing = FindListingMutable(Offer->PropertyId))
	{
		if (Listing->Status != ECountyREListingStatus::Closed)
		{
			Listing->Status = ECountyREListingStatus::Listed;
		}
	}
	if (FCountyListingAgreement* Agreement = FindAgreementForPropertyMutable(Offer->PropertyId))
	{
		Agreement->bFrozenByAcceptedOffer = false;
	}
	RefreshSignText();
	return true;
}

bool ACountyRealEstateOffice::RunTitleSearch(const FString& EscrowId, TArray<FCountyRETitleLienRecord>& OutLiens)
{
	OutLiens.Reset();
	FCountyREEscrowAccount* Escrow = FindEscrowMutable(EscrowId);
	if (!Escrow || Escrow->bClosed || Escrow->bCancelledRefunded)
	{
		return false;
	}

	FCountyListingRecord* Listing = FindListingMutable(Escrow->PropertyId);
	if (!Listing)
	{
		return false;
	}

	if (!Escrow->bTitleSearchCompleted)
	{
		Escrow->DiscoveredLiens.Reset();
		if (Listing->bHasSeededLien && Listing->SeededLienAmountCents > 0)
		{
			FCountyRETitleLienRecord Lien;
			Lien.LienId = MakeNextId(TEXT("LIEN"));
			Lien.PropertyId = Listing->PropertyId;
			Lien.LienType = Listing->SeededLienType;
			Lien.PrincipalCents = Listing->SeededLienAmountCents;
			Lien.ClearanceFeeCents = 15000;
			Lien.RecordedDay = FMath::Max(1, CurrentDay - 45);
			Lien.bCleared = false;
			switch (Lien.LienType)
			{
			case ECountyRELienType::TaxLien:       Lien.CreditorName = TEXT("Enterprise County Treasurer"); break;
			case ECountyRELienType::MechanicsLien: Lien.CreditorName = TEXT("Timberline Contracting LLC"); break;
			case ECountyRELienType::MunicipalFine: Lien.CreditorName = TEXT("County Code Enforcement"); break;
			case ECountyRELienType::UtilityLien:   Lien.CreditorName = TEXT("Enterprise Water & Power"); break;
			case ECountyRELienType::HOALien:       Lien.CreditorName = TEXT("District HOA Association"); break;
			case ECountyRELienType::SecondMortgage:Lien.CreditorName = TEXT("First Valley Credit Union"); break;
			default:                               Lien.CreditorName = TEXT("County Recorder"); break;
			}
			Lien.Notes = TEXT("Recorded encumbrance surfaced during escrow title commitment.");
			Escrow->DiscoveredLiens.Add(Lien);
		}
		Escrow->bTitleSearchCompleted = true;
	}

	Escrow->bTitleClean = (Escrow->GetTotalUnclearedLiensCents() == 0);
	Listing->Status = ECountyREListingStatus::EscrowTitleSearch;
	OutLiens = Escrow->DiscoveredLiens;
	return true;
}

bool ACountyRealEstateOffice::ClearTitleLien(
	const FString& EscrowId,
	const FString& LienId,
	const bool bUseSellerProceedsAtClose)
{
	FCountyREEscrowAccount* Escrow = FindEscrowMutable(EscrowId);
	if (!Escrow || Escrow->bClosed || Escrow->bCancelledRefunded)
	{
		return false;
	}

	for (FCountyRETitleLienRecord& Lien : Escrow->DiscoveredLiens)
	{
		if (Lien.LienId == LienId && !Lien.bCleared)
		{
			const int64 PayoffCents = Lien.GetTotalPayoffCents();
			if (!bUseSellerProceedsAtClose)
			{
				if (!TryDebit(PayoffCents, FString::Printf(TEXT("Clear Title Lien %s (%s)"), *Lien.LienId, *Lien.CreditorName)))
				{
					return false;
				}
			}
			Lien.bCleared = true;
			Lien.ClearedDay = CurrentDay;
			Lien.Notes += bUseSellerProceedsAtClose ? TEXT(" [Marked for payoff from seller proceeds]") : TEXT(" [Paid & released]");
			Escrow->bTitleClean = (Escrow->GetTotalUnclearedLiensCents() == 0);
			if (FCountyListingRecord* Listing = FindListingMutable(Escrow->PropertyId))
			{
				if (Escrow->bTitleClean)
				{
					Listing->bHasSeededLien = false;
					Listing->SeededLienAmountCents = 0;
				}
			}
			return true;
		}
	}
	return false;
}

bool ACountyRealEstateOffice::RunPropertyInspection(
	const FString& EscrowId,
	const FString& InspectorName,
	FCountyREInspectionReport& OutReport)
{
	FCountyREEscrowAccount* Escrow = FindEscrowMutable(EscrowId);
	if (!Escrow || Escrow->bClosed || Escrow->bCancelledRefunded)
	{
		return false;
	}
	FCountyListingRecord* Listing = FindListingMutable(Escrow->PropertyId);
	if (!Listing)
	{
		return false;
	}

	FCountyREInspectionReport Report;
	Report.ReportId = MakeNextId(TEXT("INS"));
	Report.PropertyId = Listing->PropertyId;
	Report.InspectorName = InspectorName.IsEmpty() ? TEXT("Samira Patel, PE") : InspectorName;
	Report.InspectionDay = CurrentDay;

	auto AddItem = [&](const FString& System, const FString& Desc, const ECountyREInspectionSeverity Sev, const int64 CostCents, const bool bSafety)
	{
		FCountyREInspectionItem Item;
		Item.ItemId = MakeNextId(TEXT("ITM"));
		Item.SystemName = System;
		Item.Description = Desc;
		Item.Severity = Sev;
		Item.EstimatedRepairCents = CostCents;
		Item.bSafetyViolation = bSafety;
		Item.bResolved = (Sev == ECountyREInspectionSeverity::Pass);
		Report.Items.Add(Item);
		if (!Item.bResolved)
		{
			Report.TotalRepairEstimateCents += CostCents;
		}
	};

	const bool bHasStructures = (Listing->SqFt > 0);
	if (!bHasStructures)
	{
		AddItem(TEXT("Parcel Survey"), TEXT("Boundary pins located and setback corridor verified."), ECountyREInspectionSeverity::Pass, 0, false);
		AddItem(TEXT("Soil & Drainage"), TEXT("Surface runoff slopes away from proposed building envelope."), ECountyREInspectionSeverity::MinorAdvisory, 95000, false);
	}
	else if (Listing->Condition == ECountyRECondition::Distressed)
	{
		AddItem(TEXT("Roofing"), TEXT("Exposed ridge flashing and aged shingles require replacement."), ECountyREInspectionSeverity::SafetyHazard, 980000, true);
		AddItem(TEXT("Electrical"), TEXT("Outdated sub-panel lacking GFCI protection in wet areas."), ECountyREInspectionSeverity::SafetyHazard, 340000, true);
		AddItem(TEXT("Plumbing"), TEXT("Slow trap drain and minor crawlspace pipe weep."), ECountyREInspectionSeverity::ModerateRepair, 210000, false);
	}
	else if (Listing->Condition == ECountyRECondition::Fair)
	{
		AddItem(TEXT("Roofing"), TEXT("Shingles mid-life; minor flashing seal recommended."), ECountyREInspectionSeverity::MinorAdvisory, 115000, false);
		AddItem(TEXT("HVAC"), TEXT("Filter housing dirty; thermostat calibration off by 2F."), ECountyREInspectionSeverity::ModerateRepair, 85000, false);
		AddItem(TEXT("Electrical"), TEXT("Main breaker panel labeled cleanly and passes load test."), ECountyREInspectionSeverity::Pass, 0, false);
	}
	else if (Listing->Condition == ECountyRECondition::Good)
	{
		AddItem(TEXT("Structure"), TEXT("Foundation, joists, and framing sound with no settling."), ECountyREInspectionSeverity::Pass, 0, false);
		AddItem(TEXT("Plumbing"), TEXT("Water heater approaching year 9; pressure valve good."), ECountyREInspectionSeverity::MinorAdvisory, 45000, false);
		AddItem(TEXT("HVAC"), TEXT("Cooling delta-T within spec across all supply registers."), ECountyREInspectionSeverity::Pass, 0, false);
	}
	else
	{
		AddItem(TEXT("Structure"), TEXT("Modern envelope, tight insulation, and clean attic ventilation."), ECountyREInspectionSeverity::Pass, 0, false);
		AddItem(TEXT("Electrical"), TEXT("200A panel with surge suppression and AFCI breakers."), ECountyREInspectionSeverity::Pass, 0, false);
		AddItem(TEXT("Plumbing"), TEXT("PEX manifold, tankless heater, and spotless shutoff valves."), ECountyREInspectionSeverity::Pass, 0, false);
	}

	int32 Score = 96;
	bool bAnySafetyUnresolved = false;
	for (const FCountyREInspectionItem& Item : Report.Items)
	{
		if (Item.bResolved) continue;
		switch (Item.Severity)
		{
		case ECountyREInspectionSeverity::MinorAdvisory:      Score -= 4; break;
		case ECountyREInspectionSeverity::ModerateRepair:     Score -= 11; break;
		case ECountyREInspectionSeverity::SafetyHazard:       Score -= 22; bAnySafetyUnresolved = true; break;
		case ECountyREInspectionSeverity::StructuralCritical: Score -= 35; bAnySafetyUnresolved = true; break;
		default: break;
		}
	}
	Report.OverallScore = FMath::Clamp(Score, 20, 100);
	Report.bPassedHabitability = !bAnySafetyUnresolved;
	Report.GradeLetter = ConditionLetterGrade(Report.OverallScore);

	Escrow->InspectionReport = Report;
	Escrow->bInspectionCompleted = true;
	Listing->Status = ECountyREListingStatus::InspectionPhase;
	OutReport = Report;
	return true;
}

bool ACountyRealEstateOffice::ResolveInspectionItem(const FString& EscrowId, const FString& ItemId)
{
	FCountyREEscrowAccount* Escrow = FindEscrowMutable(EscrowId);
	if (!Escrow || Escrow->bClosed || Escrow->bCancelledRefunded)
	{
		return false;
	}

	bool bFound = false;
	for (FCountyREInspectionItem& Item : Escrow->InspectionReport.Items)
	{
		if (Item.ItemId == ItemId && !Item.bResolved)
		{
			if (!TryDebit(Item.EstimatedRepairCents, FString::Printf(TEXT("Pre-Close Repair: %s"), *Item.SystemName)))
			{
				return false;
			}
			Item.bResolved = true;
			bFound = true;
			break;
		}
	}
	if (!bFound)
	{
		return false;
	}

	// Recompute repair estimate, score, and habitability pass flag.
	int64 RemainingCost = 0;
	int32 Score = 96;
	bool bAnySafety = false;
	for (const FCountyREInspectionItem& Item : Escrow->InspectionReport.Items)
	{
		if (Item.bResolved) continue;
		RemainingCost += Item.EstimatedRepairCents;
		switch (Item.Severity)
		{
		case ECountyREInspectionSeverity::MinorAdvisory:      Score -= 4; break;
		case ECountyREInspectionSeverity::ModerateRepair:     Score -= 11; break;
		case ECountyREInspectionSeverity::SafetyHazard:       Score -= 22; bAnySafety = true; break;
		case ECountyREInspectionSeverity::StructuralCritical: Score -= 35; bAnySafety = true; break;
		default: break;
		}
	}
	Escrow->InspectionReport.TotalRepairEstimateCents = RemainingCost;
	Escrow->InspectionReport.OverallScore = FMath::Clamp(Score, 20, 100);
	Escrow->InspectionReport.bPassedHabitability = !bAnySafety;
	Escrow->InspectionReport.GradeLetter = ConditionLetterGrade(Escrow->InspectionReport.OverallScore);
	return true;
}

bool ACountyRealEstateOffice::MarkEscrowClearToClose(const FString& EscrowId, FString& OutBlockingReason)
{
	OutBlockingReason.Reset();
	FCountyREEscrowAccount* Escrow = FindEscrowMutable(EscrowId);
	if (!Escrow)
	{
		OutBlockingReason = TEXT("Escrow account not found.");
		return false;
	}
	if (Escrow->bClosed || Escrow->bCancelledRefunded)
	{
		OutBlockingReason = TEXT("Escrow is already finalized or cancelled.");
		return false;
	}
	if (!Escrow->bTitleSearchCompleted)
	{
		OutBlockingReason = TEXT("Title search has not been completed.");
		return false;
	}
	if (Escrow->GetTotalUnclearedLiensCents() > 0)
	{
		OutBlockingReason = TEXT("Uncleared title liens remain on the deed.");
		return false;
	}
	if (!Escrow->bInspectionCompleted)
	{
		OutBlockingReason = TEXT("Property inspection has not been completed.");
		return false;
	}
	if (!Escrow->InspectionReport.bPassedHabitability)
	{
		OutBlockingReason = TEXT("Unresolved inspection safety hazards block closing.");
		return false;
	}

	Escrow->bClearToClose = true;
	if (FCountyListingRecord* Listing = FindListingMutable(Escrow->PropertyId))
	{
		Listing->Status = ECountyREListingStatus::ClearToClose;
	}
	return true;
}

void ACountyRealEstateOffice::CalculateProratedPropertyTaxCents(
	const int64 AnnualTaxCents,
	const int32 DayOfTaxYear,
	const int32 DaysInYear,
	int64& OutSellerShareCents,
	int64& OutBuyerShareCents)
{
	OutSellerShareCents = 0;
	OutBuyerShareCents = 0;
	if (AnnualTaxCents <= 0 || DaysInYear <= 0)
	{
		return;
	}

	const int32 ClampedDay = FMath::Clamp(DayOfTaxYear, 0, DaysInYear);
	// Exact integer split: BuyerShare = AnnualTax - SellerShare guarantees zero cent loss!
	OutSellerShareCents = MulDivRoundInt64(AnnualTaxCents, static_cast<int64>(ClampedDay), static_cast<int64>(DaysInYear));
	OutBuyerShareCents = AnnualTaxCents - OutSellerShareCents;
}

bool ACountyRealEstateOffice::CloseEscrowAndTransferDeed(const FString& EscrowId, FCountyREClosingSettlement& OutSettlement)
{
	FCountyREEscrowAccount* Escrow = FindEscrowMutable(EscrowId);
	if (!Escrow || Escrow->bClosed || Escrow->bCancelledRefunded)
	{
		return false;
	}

	FString Blocking;
	if (!Escrow->bClearToClose && !MarkEscrowClearToClose(EscrowId, Blocking))
	{
		return false;
	}

	const FString IdempKey = FString::Printf(TEXT("CLOSE-%s"), *Escrow->EscrowId);
	if (ProcessedIdempotencyKeys.Contains(IdempKey))
	{
		return false;
	}

	FCountyListingRecord* Listing = FindListingMutable(Escrow->PropertyId);
	FCountyREOfferRecord* Offer = FindOfferMutable(Escrow->OfferId);
	if (!Listing || !Offer)
	{
		return false;
	}

	const FCountyListingAgreement* Agreement = FindAgreementForPropertyMutable(Listing->PropertyId);
	const int32 TotalCommBps = Agreement ? Agreement->TotalCommissionBps : 600;
	const int32 ListingSplitBps = Agreement ? Agreement->ListingSplitShareBps : 5000;

	const int32 DayOfYear = ((CurrentDay - 1) % DaysInTaxYear) + 1;
	int64 SellerTaxCents = 0;
	int64 BuyerTaxCents = 0;
	CalculateProratedPropertyTaxCents(Listing->AnnualPropertyTaxCents, DayOfYear, DaysInTaxYear, SellerTaxCents, BuyerTaxCents);

	const int64 GrossPrice = Offer->OfferPriceCents;
	const int64 GrossComm = MulBpsInt64(GrossPrice, TotalCommBps);
	const int64 ListingBrokerage = MulBpsInt64(GrossComm, ListingSplitBps);
	const int64 BuyerBrokerage = GrossComm - ListingBrokerage;
	const int64 TransferTax = MulBpsInt64(GrossPrice, Escrow->TransferTaxBps);
	const int64 TitleAndRecording = Escrow->TitleSearchFeeCents + Escrow->RecordingFeeCents;
	const int64 SellerCredit = Offer->SellerCreditCents;
	const int64 EarnestApplied = Escrow->EarnestHeldCents;

	int64 LienPayoffs = 0;
	for (const FCountyRETitleLienRecord& Lien : Escrow->DiscoveredLiens)
	{
		if (Lien.bCleared && Lien.Notes.Contains(TEXT("seller proceeds")))
		{
			LienPayoffs += (Lien.PrincipalCents + Lien.ClearanceFeeCents);
		}
	}

	// Buyer cash-to-close: price + title/recording - earnest - seller credit - seller prorated tax credit
	const int64 BuyerNetCashDue = FMath::Max<int64>(0,
		GrossPrice + TitleAndRecording - EarnestApplied - SellerCredit - SellerTaxCents);

	// Seller net proceeds: price - commission - transfer tax - seller prorated tax - seller credit - lien payoffs
	const int64 SellerNetProceeds = GrossPrice - GrossComm - TransferTax - SellerTaxCents - SellerCredit - LienPayoffs;

	FCountyREClosingSettlement Settlement;
	Settlement.SettlementId = MakeNextId(TEXT("STL"));
	Settlement.PropertyId = Listing->PropertyId;
	Settlement.OfferId = Offer->OfferId;
	Settlement.EscrowId = Escrow->EscrowId;
	Settlement.ClosingDay = CurrentDay;
	Settlement.DayOfTaxYear = DayOfYear;
	Settlement.GrossSalePriceCents = GrossPrice;
	Settlement.AnnualPropertyTaxCents = Listing->AnnualPropertyTaxCents;
	Settlement.SellerProratedTaxCents = SellerTaxCents;
	Settlement.BuyerProratedTaxCents = BuyerTaxCents;
	Settlement.GrossCommissionCents = GrossComm;
	Settlement.ListingBrokerageCents = ListingBrokerage;
	Settlement.BuyerBrokerageCents = BuyerBrokerage;
	Settlement.TransferTaxCents = TransferTax;
	Settlement.TitleAndRecordingFeeCents = TitleAndRecording;
	Settlement.SellerCreditToBuyerCents = SellerCredit;
	Settlement.LienPayoffsCents = LienPayoffs;
	Settlement.EarnestMoneyAppliedCents = EarnestApplied;
	Settlement.BuyerNetCashDueCents = BuyerNetCashDue;
	Settlement.SellerNetProceedsCents = SellerNetProceeds;
	Settlement.PreviousOwner = Listing->OwnerName;
	Settlement.NewOwner = Offer->BuyerName;
	Settlement.IdempotencyKey = IdempKey;
	Settlement.bCommissionDisbursed = true;

	// Deed transfer strictly preserves any active tenant lease and access token (BUS-05 + BUS-18)!
	if (!Listing->ActiveLeaseId.IsEmpty())
	{
		if (FCountyLeaseRecord* ActiveLease = FindLeaseMutable(Listing->ActiveLeaseId))
		{
			if (ActiveLease->Status != ECountyRELeaseStatus::Vacated && ActiveLease->Status != ECountyRELeaseStatus::Terminated)
			{
				ActiveLease->LandlordName = Offer->BuyerName;
				++ActiveLease->DeedTransferCount;
				Settlement.PreservedLeaseId = ActiveLease->LeaseId;
				Settlement.bLeasePreserved = true;
			}
		}
	}

	// Disburse brokerage commission exactly once.
	CreditRevenue(GrossComm, FString::Printf(TEXT("Brokerage Commission Closing %s (%s)"), *Settlement.SettlementId, *Listing->Address));
	LifetimeCommissionCents += GrossComm;
	++TotalClosings;

	Listing->OwnerName = Offer->BuyerName;
	Listing->MarketValueCents = GrossPrice;
	Listing->Status = ECountyREListingStatus::Closed;

	Escrow->bClosed = true;
	Escrow->EarnestHeldCents = 0;

	// Feed closed sale back into county comps database so future appraisals use actual in-game sales!
	FCountyREComparableSale NewComp;
	NewComp.CompId = MakeNextId(TEXT("CMP"));
	NewComp.Address = Listing->Address;
	NewComp.District = Listing->District;
	NewComp.PropertyType = Listing->PropertyType;
	NewComp.SqFt = Listing->SqFt;
	NewComp.Beds = Listing->Beds;
	NewComp.Baths = Listing->Baths;
	NewComp.Condition = Listing->Condition;
	NewComp.SalePriceCents = GrossPrice;
	NewComp.ClosedDay = CurrentDay;
	NewComp.DaysOnMarket = FMath::Max(1, Listing->DaysOnMarket);
	NewComp.DistanceMiles = 0.0f;
	ComparableSales.Add(NewComp);

	ProcessedIdempotencyKeys.Add(IdempKey);
	Settlements.Add(Settlement);
	OutSettlement = Settlement;
	RefreshSignText();
	return true;
}

// =========================================================================
// Landlord & Property Management Engine (BUS-05)
// =========================================================================

int32 ACountyRealEstateOffice::CalculateScreeningScore(const FCountyTenantApplicant& Applicant, const int64 MonthlyRentCents)
{
	int32 Score = 0;
	// Credit score component (0..40 pts)
	const int32 CreditNorm = FMath::Clamp(Applicant.CreditScore - 500, 0, 350);
	Score += (CreditNorm * 40) / 350;

	// Income-to-rent affordability ratio component (0..35 pts)
	if (MonthlyRentCents > 0)
	{
		const float Ratio = static_cast<float>(Applicant.MonthlyGrossIncomeCents) / static_cast<float>(MonthlyRentCents);
		if (Ratio >= 3.5f) Score += 35;
		else if (Ratio >= 3.0f) Score += 30;
		else if (Ratio >= MinIncomeToRentRatio) Score += 22;
		else if (Ratio >= 2.0f) Score += 10;
	}

	// Reference score (0..15 pts)
	Score += FMath::RoundToInt(FMath::Clamp(Applicant.ReferenceScore, 0.0f, 1.0f) * 15.0f);

	// Employment tenure (0..10 pts)
	Score += FMath::Clamp(Applicant.EmploymentMonths / 3, 0, 10);

	return FMath::Clamp(Score, 0, 100);
}

bool ACountyRealEstateOffice::SubmitTenantApplicant(
	const FString& PropertyId,
	const FString& FullName,
	const int32 CreditScore,
	const int64 MonthlyGrossIncomeCents,
	const float ReferenceScore,
	const int32 EmploymentMonths,
	const bool bHasPet,
	const int32 PetCount,
	const bool bSmoker,
	FCountyTenantApplicant& OutApplicant)
{
	EnsureCatalogInitialized();
	const FCountyListingRecord* Listing = FindListingMutable(PropertyId);
	if (!Listing || FullName.TrimStartAndEnd().IsEmpty() || MonthlyGrossIncomeCents < 0)
	{
		return false;
	}

	const int64 RefRent = FMath::Max<int64>(50000, Listing->MonthlyRentEstimateCents);

	FCountyTenantApplicant App;
	App.ApplicantId = MakeNextId(TEXT("APP"));
	App.PropertyId = Listing->PropertyId;
	App.FullName = FullName;
	App.CreditScore = FMath::Clamp(CreditScore, 300, 850);
	App.MonthlyGrossIncomeCents = MonthlyGrossIncomeCents;
	App.ReferenceScore = FMath::Clamp(ReferenceScore, 0.0f, 1.0f);
	App.EmploymentMonths = FMath::Max(0, EmploymentMonths);
	App.bHasPet = bHasPet && (PetCount > 0);
	App.PetCount = App.bHasPet ? FMath::Clamp(PetCount, 1, 6) : 0;
	App.bSmoker = bSmoker;
	App.DesiredMoveInDay = CurrentDay + 7;
	App.MaxAffordableRentCents = FMath::RoundToInt64(static_cast<float>(MonthlyGrossIncomeCents) / MinIncomeToRentRatio);
	App.ScreeningScore = CalculateScreeningScore(App, RefRent);
	App.Status = ECountyREApplicantStatus::Pending;

	if (App.CreditScore >= MinApplicantCreditScore && App.MaxAffordableRentCents >= RefRent)
	{
		App.DecisionNotes = TEXT("Meets credit and income-to-rent criteria.");
	}
	else
	{
		App.DecisionNotes = TEXT("Below standard credit or affordability threshold.");
	}

	Applicants.Add(App);
	OutApplicant = App;
	return true;
}

bool ACountyRealEstateOffice::ReviewTenantApplicant(const FString& ApplicantId, const bool bApprove, const FString& Notes)
{
	FCountyTenantApplicant* App = FindApplicantMutable(ApplicantId);
	if (!App || App->Status == ECountyREApplicantStatus::LeaseSigned)
	{
		return false;
	}

	App->Status = bApprove ? ECountyREApplicantStatus::Approved : ECountyREApplicantStatus::Rejected;
	if (!Notes.IsEmpty())
	{
		App->DecisionNotes = Notes;
	}
	return true;
}

bool ACountyRealEstateOffice::SignLease(
	const FString& ApplicantId,
	const int64 MonthlyRentCents,
	const int64 SecurityDepositCents,
	const int64 PetDepositCents,
	const int32 TermDays,
	FCountyLeaseRecord& OutLease)
{
	FCountyTenantApplicant* App = FindApplicantMutable(ApplicantId);
	if (!App || App->Status != ECountyREApplicantStatus::Approved || MonthlyRentCents <= 0 || SecurityDepositCents < 0)
	{
		return false;
	}

	FCountyListingRecord* Listing = FindListingMutable(App->PropertyId);
	if (!Listing)
	{
		return false;
	}

	// Refuse signing a new lease while an existing lease is still open (must close & archive first).
	if (!Listing->ActiveLeaseId.IsEmpty())
	{
		if (const FCountyLeaseRecord* Existing = FindLeaseMutable(Listing->ActiveLeaseId))
		{
			if (Existing->Status != ECountyRELeaseStatus::Vacated && Existing->Status != ECountyRELeaseStatus::Terminated)
			{
				return false;
			}
		}
	}

	const int64 EffectivePetDeposit = App->bHasPet ? FMath::Max<int64>(0, PetDepositCents) : 0;

	FCountyLeaseRecord Lease;
	Lease.LeaseId = MakeNextId(TEXT("LEASE"));
	Lease.PropertyId = Listing->PropertyId;
	Lease.LandlordName = Listing->OwnerName;
	Lease.TenantId = App->ApplicantId;
	Lease.TenantName = App->FullName;
	Lease.StartDay = CurrentDay;
	Lease.EndDay = CurrentDay + FMath::Clamp(TermDays, 30, 1095);
	Lease.MonthlyRentCents = MonthlyRentCents;
	Lease.SecurityDepositCents = SecurityDepositCents;
	Lease.PetDepositCents = EffectivePetDeposit;
	Lease.DepositEscrowHeldCents = SecurityDepositCents + EffectivePetDeposit;
	Lease.GracePeriodDays = DefaultGracePeriodDays;
	Lease.LateFeeBps = 500;
	Lease.RenewalIncreaseCapBps = DefaultRenewalCapBps;
	Lease.Status = ECountyRELeaseStatus::Active;
	Lease.TenantAccessKeyToken = FString::Printf(TEXT("KEY-%s-%s"), *Listing->PropertyId, *Lease.LeaseId);
	Lease.TenantSatisfaction = 0.88f;
	Lease.HabitabilityScore = Listing->Utilities.HasHabitableUtilities() ? 0.94f : 0.65f;
	Lease.LastAnnualInspectionDay = CurrentDay;
	Lease.LastInspectionScore = 90;

	App->Status = ECountyREApplicantStatus::LeaseSigned;
	Listing->ActiveLeaseId = Lease.LeaseId;

	Leases.Add(Lease);
	OutLease = Lease;
	RefreshSignText();
	return true;
}

bool ACountyRealEstateOffice::PostMonthlyRentBill(
	const FString& LeaseId,
	const int32 BillingMonthIndex,
	FCountyTenantPaymentEntry& OutEntry)
{
	FCountyLeaseRecord* Lease = FindLeaseMutable(LeaseId);
	if (!Lease || BillingMonthIndex <= 0)
	{
		return false;
	}
	if (Lease->Status == ECountyRELeaseStatus::Vacated || Lease->Status == ECountyRELeaseStatus::Terminated)
	{
		return false;
	}

	// Idempotent: same billing month may never be posted twice!
	for (const FCountyTenantPaymentEntry& Existing : Lease->PaymentHistory)
	{
		if (Existing.BillingMonthIndex == BillingMonthIndex)
		{
			return false;
		}
	}

	FCountyTenantPaymentEntry Entry;
	Entry.EntryId = MakeNextId(TEXT("BILL"));
	Entry.LeaseId = Lease->LeaseId;
	Entry.BillingMonthIndex = BillingMonthIndex;
	Entry.DueDay = Lease->StartDay + (BillingMonthIndex - 1) * 30;
	Entry.GraceExpiryDay = Entry.DueDay + Lease->GracePeriodDays;
	Entry.RentDueCents = Lease->MonthlyRentCents;
	Entry.Memo = FString::Printf(TEXT("Month %d Rent Invoice"), BillingMonthIndex);

	Lease->UnpaidBalanceCents += Entry.RentDueCents;
	Lease->PaymentHistory.Add(Entry);
	OutEntry = Entry;
	return true;
}

bool ACountyRealEstateOffice::CollectRentPayment(
	const FString& LeaseId,
	const int32 BillingMonthIndex,
	const int64 PaymentAmountCents,
	const int32 PaidDay)
{
	FCountyLeaseRecord* Lease = FindLeaseMutable(LeaseId);
	if (!Lease || PaymentAmountCents <= 0)
	{
		return false;
	}

	for (FCountyTenantPaymentEntry& Entry : Lease->PaymentHistory)
	{
		if (Entry.BillingMonthIndex != BillingMonthIndex)
		{
			continue;
		}
		if (Entry.bPaidInFull)
		{
			return false;
		}

		// Assess late fee only if paid AFTER grace period expiry and not already assessed.
		if (PaidDay > Entry.GraceExpiryDay && !Entry.bLateFeeAssessed)
		{
			const int64 LateFee = MulBpsInt64(Entry.RentDueCents, Lease->LateFeeBps);
			Entry.LateFeeCents = LateFee;
			Entry.bLateFeeAssessed = true;
			Lease->UnpaidBalanceCents += LateFee;
		}
		else if (PaidDay > Entry.DueDay && PaidDay <= Entry.GraceExpiryDay)
		{
			Entry.bGracePeriodUsed = true;
		}

		const int64 TotalOwed = Entry.RentDueCents + Entry.LateFeeCents - Entry.AmountPaidCents;
		const int64 Applied = FMath::Min(PaymentAmountCents, TotalOwed);
		Entry.AmountPaidCents += Applied;
		Entry.PaidDay = PaidDay;
		Lease->UnpaidBalanceCents = FMath::Max<int64>(0, Lease->UnpaidBalanceCents - Applied);

		if (Entry.AmountPaidCents >= (Entry.RentDueCents + Entry.LateFeeCents))
		{
			Entry.bPaidInFull = true;
			Lease->TenantSatisfaction = FMath::Clamp(Lease->TenantSatisfaction + 0.02f, 0.05f, 1.0f);
		}

		CreditRevenue(Applied, FString::Printf(TEXT("Rent Collected %s M%d"), *Lease->LeaseId, BillingMonthIndex));
		LifetimeRentCollectedCents += Applied;
		return true;
	}
	return false;
}

int32 ACountyRealEstateOffice::ProcessOverdueRentLateFees()
{
	int32 AssessedCount = 0;
	for (FCountyLeaseRecord& Lease : Leases)
	{
		if (Lease.Status == ECountyRELeaseStatus::Vacated || Lease.Status == ECountyRELeaseStatus::Terminated)
		{
			continue;
		}
		for (FCountyTenantPaymentEntry& Entry : Lease.PaymentHistory)
		{
			if (!Entry.bPaidInFull && !Entry.bLateFeeAssessed && CurrentDay > Entry.GraceExpiryDay)
			{
				const int64 LateFee = MulBpsInt64(Entry.RentDueCents, Lease.LateFeeBps);
				Entry.LateFeeCents = LateFee;
				Entry.bLateFeeAssessed = true;
				Lease.UnpaidBalanceCents += LateFee;
				++AssessedCount;
			}
		}
	}
	return AssessedCount;
}

void ACountyRealEstateOffice::GetMaintenanceBaseCosts(
	const ECountyREMaintenanceCategory Category,
	const ECountyREMaintenancePriority Priority,
	int64& OutPartsCents,
	int64& OutLaborCents,
	bool& OutHabitabilityCritical,
	float& OutSatImpact)
{
	OutHabitabilityCritical = false;
	switch (Category)
	{
	case ECountyREMaintenanceCategory::Plumbing:   OutPartsCents = 14500; OutLaborCents = 21000; OutHabitabilityCritical = true;  OutSatImpact = 0.09f; break;
	case ECountyREMaintenanceCategory::HVAC:       OutPartsCents = 28500; OutLaborCents = 32000; OutHabitabilityCritical = true;  OutSatImpact = 0.11f; break;
	case ECountyREMaintenanceCategory::Electrical: OutPartsCents = 16500; OutLaborCents = 26000; OutHabitabilityCritical = true;  OutSatImpact = 0.10f; break;
	case ECountyREMaintenanceCategory::Roof:       OutPartsCents = 64000; OutLaborCents = 48000; OutHabitabilityCritical = true;  OutSatImpact = 0.12f; break;
	case ECountyREMaintenanceCategory::Appliance:  OutPartsCents = 24000; OutLaborCents = 13500; OutHabitabilityCritical = false; OutSatImpact = 0.06f; break;
	case ECountyREMaintenanceCategory::Pest:       OutPartsCents = 9500;  OutLaborCents = 17500; OutHabitabilityCritical = true;  OutSatImpact = 0.08f; break;
	case ECountyREMaintenanceCategory::Locksmith:
	default:                                       OutPartsCents = 8500;  OutLaborCents = 11000; OutHabitabilityCritical = false; OutSatImpact = 0.05f; break;
	}

	if (Priority == ECountyREMaintenancePriority::Urgent)
	{
		OutLaborCents = MulDivRoundInt64(OutLaborCents, 125, 100);
		OutSatImpact += 0.04f;
	}
	else if (Priority == ECountyREMaintenancePriority::Emergency)
	{
		OutLaborCents = MulDivRoundInt64(OutLaborCents, 160, 100);
		OutHabitabilityCritical = true;
		OutSatImpact += 0.08f;
	}
}

bool ACountyRealEstateOffice::OpenMaintenanceTicket(
	const FString& PropertyId,
	const ECountyREMaintenanceCategory Category,
	const ECountyREMaintenancePriority Priority,
	const FString& Title,
	const FString& Description,
	FCountyREMaintenanceTicket& OutTicket)
{
	EnsureCatalogInitialized();
	FCountyListingRecord* Listing = FindListingMutable(PropertyId);
	if (!Listing || Title.TrimStartAndEnd().IsEmpty())
	{
		return false;
	}

	int64 Parts = 0;
	int64 Labor = 0;
	bool bCritical = false;
	float SatImpact = 0.05f;
	GetMaintenanceBaseCosts(Category, Priority, Parts, Labor, bCritical, SatImpact);

	FCountyREMaintenanceTicket Ticket;
	Ticket.TicketId = MakeNextId(TEXT("MNT"));
	Ticket.PropertyId = Listing->PropertyId;
	Ticket.LeaseId = Listing->ActiveLeaseId;
	Ticket.Category = Category;
	Ticket.Priority = Priority;
	Ticket.Status = ECountyREMaintenanceStatus::Open;
	Ticket.Title = Title;
	Ticket.Description = Description;
	Ticket.OpenedDay = CurrentDay;
	Ticket.PartsCostCents = Parts;
	Ticket.LaborCostCents = Labor;
	Ticket.bHabitabilityCritical = bCritical;
	Ticket.SatisfactionImpact = SatImpact;

	// Open ticket immediately impacts active tenant satisfaction & habitability compliance.
	if (!Ticket.LeaseId.IsEmpty())
	{
		if (FCountyLeaseRecord* Lease = FindLeaseMutable(Ticket.LeaseId))
		{
			Lease->TenantSatisfaction = FMath::Clamp(Lease->TenantSatisfaction - SatImpact, 0.05f, 1.0f);
			if (bCritical)
			{
				Lease->HabitabilityScore = FMath::Clamp(Lease->HabitabilityScore - 0.16f, 0.10f, 1.0f);
			}
		}
	}

	MaintenanceTickets.Add(Ticket);
	OutTicket = Ticket;
	RefreshSignText();
	return true;
}

bool ACountyRealEstateOffice::CompleteMaintenanceTicket(const FString& TicketId, const FString& TechnicianName)
{
	FCountyREMaintenanceTicket* Ticket = FindTicketMutable(TicketId);
	if (!Ticket || Ticket->Status == ECountyREMaintenanceStatus::Completed)
	{
		return false;
	}

	const int64 TotalCost = Ticket->PartsCostCents + Ticket->LaborCostCents;
	if (!TryDebit(TotalCost, FString::Printf(TEXT("Maintenance Ticket %s: %s"), *Ticket->TicketId, *Ticket->Title)))
	{
		return false;
	}

	Ticket->Status = ECountyREMaintenanceStatus::Completed;
	Ticket->ResolvedDay = CurrentDay;
	Ticket->AssignedTechnician = TechnicianName.IsEmpty() ? TEXT("County Maintenance Crew") : TechnicianName;
	LifetimeMaintenanceSpentCents += TotalCost;
	++TotalMaintenanceCompleted;

	if (!Ticket->LeaseId.IsEmpty())
	{
		if (FCountyLeaseRecord* Lease = FindLeaseMutable(Ticket->LeaseId))
		{
			Lease->TenantSatisfaction = FMath::Clamp(Lease->TenantSatisfaction + Ticket->SatisfactionImpact * 1.15f, 0.05f, 1.0f);
			if (Ticket->bHabitabilityCritical)
			{
				Lease->HabitabilityScore = FMath::Clamp(Lease->HabitabilityScore + 0.18f, 0.10f, 1.0f);
			}
		}
	}
	RefreshSignText();
	return true;
}

bool ACountyRealEstateOffice::PerformAnnualLeaseInspection(const FString& LeaseId, int32& OutScore, FString& OutNotes)
{
	OutScore = 0;
	OutNotes.Reset();
	FCountyLeaseRecord* Lease = FindLeaseMutable(LeaseId);
	if (!Lease || Lease->Status == ECountyRELeaseStatus::Vacated || Lease->Status == ECountyRELeaseStatus::Terminated)
	{
		return false;
	}

	int32 OpenCritical = 0;
	int32 OpenRoutine = 0;
	for (const FCountyREMaintenanceTicket& Ticket : MaintenanceTickets)
	{
		if (Ticket.PropertyId == Lease->PropertyId && Ticket.Status != ECountyREMaintenanceStatus::Completed)
		{
			if (Ticket.bHabitabilityCritical) ++OpenCritical;
			else ++OpenRoutine;
		}
	}

	OutScore = FMath::Clamp(FMath::RoundToInt(Lease->HabitabilityScore * 100.0f) - OpenCritical * 12 - OpenRoutine * 4, 20, 100);
	Lease->LastAnnualInspectionDay = CurrentDay;
	Lease->LastInspectionScore = OutScore;
	OutNotes = FString::Printf(TEXT("Annual inspection score %d/100 (%d critical open, %d routine open)."), OutScore, OpenCritical, OpenRoutine);
	return true;
}

bool ACountyRealEstateOffice::OfferLeaseRenewal(
	const FString& LeaseId,
	const int64 ProposedMonthlyRentCents,
	const int32 ExtensionDays)
{
	FCountyLeaseRecord* Lease = FindLeaseMutable(LeaseId);
	if (!Lease || ProposedMonthlyRentCents <= 0 || ExtensionDays <= 0)
	{
		return false;
	}
	if (Lease->Status != ECountyRELeaseStatus::Active && Lease->Status != ECountyRELeaseStatus::RenewalOffered)
	{
		return false;
	}

	// Enforce statutory rent-increase cap!
	const int64 MaxAllowedRent = Lease->MonthlyRentCents + MulBpsInt64(Lease->MonthlyRentCents, Lease->RenewalIncreaseCapBps);
	if (ProposedMonthlyRentCents > MaxAllowedRent)
	{
		return false;
	}

	Lease->PendingRenewalRentCents = ProposedMonthlyRentCents;
	Lease->Status = ECountyRELeaseStatus::RenewalOffered;
	return true;
}

bool ACountyRealEstateOffice::AcceptLeaseRenewal(const FString& LeaseId, const int32 ExtensionDays)
{
	FCountyLeaseRecord* Lease = FindLeaseMutable(LeaseId);
	if (!Lease || Lease->Status != ECountyRELeaseStatus::RenewalOffered || Lease->PendingRenewalRentCents <= 0)
	{
		return false;
	}

	Lease->MonthlyRentCents = Lease->PendingRenewalRentCents;
	Lease->PendingRenewalRentCents = 0;
	Lease->EndDay += FMath::Clamp(ExtensionDays, 30, 730);
	Lease->Status = ECountyRELeaseStatus::Active;
	Lease->TenantSatisfaction = FMath::Clamp(Lease->TenantSatisfaction + 0.04f, 0.05f, 1.0f);
	return true;
}

bool ACountyRealEstateOffice::IssueNoticeToCure(const FString& LeaseId, const FString& Reason, const int32 CureDays)
{
	FCountyLeaseRecord* Lease = FindLeaseMutable(LeaseId);
	if (!Lease || Lease->Status != ECountyRELeaseStatus::Active)
	{
		return false;
	}

	Lease->Status = ECountyRELeaseStatus::NoticeToCure;
	Lease->NoticeIssuedDay = CurrentDay;
	Lease->CureDeadlineDay = CurrentDay + FMath::Clamp(CureDays, 3, 30);
	Lease->EvictionReason = Reason.IsEmpty() ? TEXT("Unpaid rent balance past grace period") : Reason;
	Lease->TenantSatisfaction = FMath::Clamp(Lease->TenantSatisfaction - 0.18f, 0.05f, 1.0f);
	return true;
}

bool ACountyRealEstateOffice::IssueNoticeToQuit(const FString& LeaseId, const int32 QuitWindowDays)
{
	FCountyLeaseRecord* Lease = FindLeaseMutable(LeaseId);
	if (!Lease || Lease->Status != ECountyRELeaseStatus::NoticeToCure)
	{
		return false;
	}
	// Cannot skip cure deadline (no instant eviction).
	if (CurrentDay < Lease->CureDeadlineDay)
	{
		return false;
	}

	Lease->Status = ECountyRELeaseStatus::NoticeToQuit;
	Lease->NoticeIssuedDay = CurrentDay;
	Lease->CureDeadlineDay = CurrentDay + FMath::Clamp(QuitWindowDays, 7, 60);
	return true;
}

bool ACountyRealEstateOffice::FileEvictionNotice(const FString& LeaseId)
{
	FCountyLeaseRecord* Lease = FindLeaseMutable(LeaseId);
	if (!Lease || Lease->Status != ECountyRELeaseStatus::NoticeToQuit)
	{
		return false;
	}
	if (CurrentDay < Lease->CureDeadlineDay)
	{
		return false;
	}

	Lease->Status = ECountyRELeaseStatus::EvictionFiled;
	Lease->EvictionFiledDay = CurrentDay;
	++TotalEvictions;
	return true;
}

bool ACountyRealEstateOffice::CloseLeaseAndSettleDeposit(
	const FString& LeaseId,
	const int64 ValidatedRepairDeductionsCents,
	const int32 BelongingsCount,
	int64& OutRefundedDepositCents)
{
	OutRefundedDepositCents = 0;
	FCountyLeaseRecord* Lease = FindLeaseMutable(LeaseId);
	if (!Lease || Lease->Status == ECountyRELeaseStatus::Vacated || Lease->Status == ECountyRELeaseStatus::Terminated)
	{
		return false;
	}

	const int64 SafeDeduction = FMath::Clamp<int64>(ValidatedRepairDeductionsCents, 0, Lease->DepositEscrowHeldCents);
	const int64 Refund = Lease->DepositEscrowHeldCents - SafeDeduction;

	Lease->ValidatedRepairDeductionsCents = SafeDeduction;
	Lease->DepositRefundedCents = Refund;
	Lease->DepositEscrowHeldCents = 0;
	Lease->ArchivedBelongingsCount = FMath::Max(0, BelongingsCount);
	Lease->bBelongingsArchivedOnClose = true;
	Lease->Status = (Lease->Status == ECountyRELeaseStatus::EvictionFiled)
		? ECountyRELeaseStatus::Terminated
		: ECountyRELeaseStatus::Vacated;

	OutRefundedDepositCents = Refund;

	if (FCountyListingRecord* Listing = FindListingMutable(Lease->PropertyId))
	{
		if (Listing->ActiveLeaseId == Lease->LeaseId)
		{
			Listing->ActiveLeaseId.Reset();
		}
	}
	RefreshSignText();
	return true;
}

// =========================================================================
// Renovation ROI Calculator & Scheduler
// =========================================================================

FCountyRERenovationProject ACountyRealEstateOffice::CalculateRenovationROI(
	const FString& PropertyId,
	const ECountyRERenovationType RenovationType) const
{
	FCountyRERenovationProject Proj;
	Proj.PropertyId = PropertyId;
	Proj.RenovationType = RenovationType;

	int64 BaseCost = 1800000;
	int64 BaseValueAdd = 2250000;
	int64 RentBoost = 22000;
	int32 Duration = 18;
	int32 EnergyBoost = 4;
	bool bUpgradeCond = false;

	switch (RenovationType)
	{
	case ECountyRERenovationType::Kitchen:     BaseCost = 2400000; BaseValueAdd = 3120000; RentBoost = 28500; Duration = 21; EnergyBoost = 3;  bUpgradeCond = true;  break;
	case ECountyRERenovationType::Bath:        BaseCost = 1250000; BaseValueAdd = 1560000; RentBoost = 15500; Duration = 12; EnergyBoost = 2;  bUpgradeCond = false; break;
	case ECountyRERenovationType::Roof:        BaseCost = 1650000; BaseValueAdd = 1980000; RentBoost = 8000;  Duration = 10; EnergyBoost = 6;  bUpgradeCond = true;  break;
	case ECountyRERenovationType::Solar:       BaseCost = 1950000; BaseValueAdd = 2450000; RentBoost = 17500; Duration = 14; EnergyBoost = 22; bUpgradeCond = false; break;
	case ECountyRERenovationType::Landscaping: BaseCost = 650000;  BaseValueAdd = 890000;  RentBoost = 8500;  Duration = 7;  EnergyBoost = 2;  bUpgradeCond = false; break;
	case ECountyRERenovationType::CurbAppeal:  BaseCost = 480000;  BaseValueAdd = 720000;  RentBoost = 7000;  Duration = 6;  EnergyBoost = 1;  bUpgradeCond = false; break;
	case ECountyRERenovationType::ADU:         BaseCost = 6800000; BaseValueAdd = 9450000; RentBoost = 115000;Duration = 45; EnergyBoost = 8;  bUpgradeCond = true;  break;
	default: break;
	}

	// Scale lightly for larger square footage properties.
	for (const FCountyListingRecord& Listing : Listings)
	{
		if (Listing.PropertyId == PropertyId)
		{
			const float Scale = (Listing.SqFt > 0) ? FMath::Clamp(static_cast<float>(Listing.SqFt) / 1800.0f, 0.80f, 1.85f) : 1.0f;
			if (RenovationType != ECountyRERenovationType::ADU)
			{
				BaseCost = FMath::RoundToInt64(static_cast<float>(BaseCost) * Scale);
				BaseValueAdd = FMath::RoundToInt64(static_cast<float>(BaseValueAdd) * Scale);
				RentBoost = FMath::RoundToInt64(static_cast<float>(RentBoost) * (0.75f + Scale * 0.25f));
			}
			break;
		}
	}

	Proj.EstimatedCostCents = BaseCost;
	Proj.EstimatedValueAddCents = BaseValueAdd;
	Proj.EstimatedMonthlyRentBoostCents = RentBoost;
	Proj.DurationDays = Duration;
	Proj.DaysRemaining = Duration;
	Proj.EnergyRatingBoost = EnergyBoost;
	Proj.bUpgradeCondition = bUpgradeCond;
	Proj.EquityROIBps = (BaseCost > 0)
		? static_cast<int32>(MulDivRoundInt64(BaseValueAdd - BaseCost, 10000, BaseCost))
		: 0;
	Proj.RentPaybackMonths = (RentBoost > 0)
		? (static_cast<float>(BaseCost) / static_cast<float>(RentBoost))
		: 0.0f;
	return Proj;
}

bool ACountyRealEstateOffice::StartRenovationProject(
	const FString& PropertyId,
	const ECountyRERenovationType RenovationType,
	FCountyRERenovationProject& OutProject)
{
	EnsureCatalogInitialized();
	if (!FindListingMutable(PropertyId))
	{
		return false;
	}

	FCountyRERenovationProject Proj = CalculateRenovationROI(PropertyId, RenovationType);
	if (!TryDebit(Proj.EstimatedCostCents, FString::Printf(TEXT("Renovation %s (%s)"), *RenovationTypeToLabel(RenovationType), *PropertyId)))
	{
		return false;
	}

	Proj.ProjectId = MakeNextId(TEXT("RENO"));
	LifetimeRenovationSpentCents += Proj.EstimatedCostCents;
	Renovations.Add(Proj);
	OutProject = Proj;
	return true;
}

int32 ACountyRealEstateOffice::TickRenovationProjects(const int32 DaysElapsed)
{
	const int32 SafeDays = FMath::Max(0, DaysElapsed);
	int32 CompletedNow = 0;

	for (FCountyRERenovationProject& Proj : Renovations)
	{
		if (Proj.bCompleted)
		{
			continue;
		}
		Proj.DaysRemaining = FMath::Max(0, Proj.DaysRemaining - SafeDays);
		if (Proj.DaysRemaining == 0)
		{
			Proj.bCompleted = true;
			++CompletedNow;
			if (FCountyListingRecord* Listing = FindListingMutable(Proj.PropertyId))
			{
				Listing->RenovationValueBonusCents += Proj.EstimatedValueAddCents;
				Listing->MarketValueCents += Proj.EstimatedValueAddCents;
				Listing->MonthlyRentEstimateCents += Proj.EstimatedMonthlyRentBoostCents;
				Listing->EnergyRating = FMath::Clamp(Listing->EnergyRating + Proj.EnergyRatingBoost, 0, 100);
				if (Proj.bUpgradeCondition)
				{
					Listing->Condition = StepConditionUp(Listing->Condition);
				}
			}
		}
	}
	return CompletedNow;
}

// =========================================================================
// Queries, Labels & Snapshot Save/Restore
// =========================================================================

bool ACountyRealEstateOffice::FindListing(const FString& PropertyId, FCountyListingRecord& OutListing) const
{
	for (const FCountyListingRecord& L : Listings)
	{
		if (L.PropertyId == PropertyId)
		{
			OutListing = L;
			return true;
		}
	}
	return false;
}

bool ACountyRealEstateOffice::FindLease(const FString& LeaseId, FCountyLeaseRecord& OutLease) const
{
	for (const FCountyLeaseRecord& L : Leases)
	{
		if (L.LeaseId == LeaseId)
		{
			OutLease = L;
			return true;
		}
	}
	return false;
}

bool ACountyRealEstateOffice::FindEscrow(const FString& EscrowId, FCountyREEscrowAccount& OutEscrow) const
{
	for (const FCountyREEscrowAccount& E : Escrows)
	{
		if (E.EscrowId == EscrowId)
		{
			OutEscrow = E;
			return true;
		}
	}
	return false;
}

TArray<FCountyListingRecord> ACountyRealEstateOffice::GetListingsByDistrict(const ECountyREDistrict District) const
{
	TArray<FCountyListingRecord> Result;
	for (const FCountyListingRecord& L : Listings)
	{
		if (L.District == District)
		{
			Result.Add(L);
		}
	}
	return Result;
}

int32 ACountyRealEstateOffice::GetActiveLeaseCount() const
{
	int32 Count = 0;
	for (const FCountyLeaseRecord& L : Leases)
	{
		if (L.Status == ECountyRELeaseStatus::Active
			|| L.Status == ECountyRELeaseStatus::RenewalOffered
			|| L.Status == ECountyRELeaseStatus::NoticeToCure
			|| L.Status == ECountyRELeaseStatus::NoticeToQuit
			|| L.Status == ECountyRELeaseStatus::EvictionFiled)
		{
			++Count;
		}
	}
	return Count;
}

int32 ACountyRealEstateOffice::GetOpenMaintenanceCount() const
{
	int32 Count = 0;
	for (const FCountyREMaintenanceTicket& T : MaintenanceTickets)
	{
		if (T.Status != ECountyREMaintenanceStatus::Completed)
		{
			++Count;
		}
	}
	return Count;
}

FCountyRESnapshot ACountyRealEstateOffice::CaptureSnapshot() const
{
	FCountyRESnapshot Snap;
	Snap.SchemaVersion = 1;
	Snap.CurrentDay = CurrentDay;
	Snap.ActiveRole = ActiveRole;
	Snap.NextSequenceId = NextSequenceId;
	Snap.LifetimeCommissionCents = LifetimeCommissionCents;
	Snap.LifetimeRentCollectedCents = LifetimeRentCollectedCents;
	Snap.LifetimeMaintenanceSpentCents = LifetimeMaintenanceSpentCents;
	Snap.LifetimeRenovationSpentCents = LifetimeRenovationSpentCents;
	Snap.TotalClosings = TotalClosings;
	Snap.TotalEvictions = TotalEvictions;
	Snap.TotalMaintenanceCompleted = TotalMaintenanceCompleted;
	Snap.Listings = Listings;
	Snap.ComparableSales = ComparableSales;
	Snap.AppraisalReports = AppraisalReports;
	Snap.ListingAgreements = ListingAgreements;
	Snap.OpenHouses = OpenHouses;
	Snap.Offers = Offers;
	Snap.Escrows = Escrows;
	Snap.Settlements = Settlements;
	Snap.Applicants = Applicants;
	Snap.Leases = Leases;
	Snap.MaintenanceTickets = MaintenanceTickets;
	Snap.Renovations = Renovations;
	Snap.ProcessedIdempotencyKeys = ProcessedIdempotencyKeys;
	return Snap;
}

void ACountyRealEstateOffice::RestoreSnapshot(const FCountyRESnapshot& Snapshot)
{
	CurrentDay = FMath::Max(1, Snapshot.CurrentDay);
	ActiveRole = Snapshot.ActiveRole;
	NextSequenceId = FMath::Max(100, Snapshot.NextSequenceId);
	LifetimeCommissionCents = Snapshot.LifetimeCommissionCents;
	LifetimeRentCollectedCents = Snapshot.LifetimeRentCollectedCents;
	LifetimeMaintenanceSpentCents = Snapshot.LifetimeMaintenanceSpentCents;
	LifetimeRenovationSpentCents = Snapshot.LifetimeRenovationSpentCents;
	TotalClosings = Snapshot.TotalClosings;
	TotalEvictions = Snapshot.TotalEvictions;
	TotalMaintenanceCompleted = Snapshot.TotalMaintenanceCompleted;
	Listings = Snapshot.Listings;
	ComparableSales = Snapshot.ComparableSales;
	AppraisalReports = Snapshot.AppraisalReports;
	ListingAgreements = Snapshot.ListingAgreements;
	OpenHouses = Snapshot.OpenHouses;
	Offers = Snapshot.Offers;
	Escrows = Snapshot.Escrows;
	Settlements = Snapshot.Settlements;
	Applicants = Snapshot.Applicants;
	Leases = Snapshot.Leases;
	MaintenanceTickets = Snapshot.MaintenanceTickets;
	Renovations = Snapshot.Renovations;
	ProcessedIdempotencyKeys = Snapshot.ProcessedIdempotencyKeys;

	if (Listings.IsEmpty())
	{
		EnsureCatalogInitialized();
	}
	else
	{
		RefreshSignText();
	}
}

FString ACountyRealEstateOffice::DistrictToLabel(const ECountyREDistrict District)
{
	switch (District)
	{
	case ECountyREDistrict::Urban:       return TEXT("Urban");
	case ECountyREDistrict::Commercial:  return TEXT("Commercial");
	case ECountyREDistrict::Civic:       return TEXT("Civic");
	case ECountyREDistrict::Industrial:  return TEXT("Industrial");
	case ECountyREDistrict::Rural:       return TEXT("Rural");
	case ECountyREDistrict::Wilderness:  return TEXT("Wilderness");
	case ECountyREDistrict::Residential: return TEXT("Residential");
	case ECountyREDistrict::Lakefront:   return TEXT("Lakefront");
	default:                             return TEXT("Unknown");
	}
}

FString ACountyRealEstateOffice::PropertyTypeToLabel(const ECountyREPropertyType PropertyType)
{
	switch (PropertyType)
	{
	case ECountyREPropertyType::StarterHome:      return TEXT("Starter Home");
	case ECountyREPropertyType::FamilyHome:       return TEXT("Family Home");
	case ECountyREPropertyType::Duplex:           return TEXT("Duplex");
	case ECountyREPropertyType::Triplex:          return TEXT("Triplex");
	case ECountyREPropertyType::RetailStorefront: return TEXT("Retail Storefront");
	case ECountyREPropertyType::OfficeSuite:      return TEXT("Office Suite");
	case ECountyREPropertyType::Warehouse:        return TEXT("Warehouse");
	case ECountyREPropertyType::LakefrontEstate:  return TEXT("Lakefront Estate");
	case ECountyREPropertyType::Farmstead:        return TEXT("Farmstead");
	case ECountyREPropertyType::VacantParcel:     return TEXT("Vacant Parcel");
	case ECountyREPropertyType::MixedUseBuilding: return TEXT("Mixed-Use Building");
	case ECountyREPropertyType::IndustrialBay:    return TEXT("Industrial Bay");
	default:                                      return TEXT("Property");
	}
}

FString ACountyRealEstateOffice::ZoningToLabel(const ECountyREZoning Zoning)
{
	switch (Zoning)
	{
	case ECountyREZoning::R1_SingleFamily:     return TEXT("R-1 Single Family");
	case ECountyREZoning::R2_MultiFamily:      return TEXT("R-2 Multi-Family");
	case ECountyREZoning::C1_NeighborhoodRetail:return TEXT("C-1 Neighborhood Retail");
	case ECountyREZoning::C2_CommercialCore:   return TEXT("C-2 Commercial Core");
	case ECountyREZoning::I1_LightIndustrial:  return TEXT("I-1 Light Industrial");
	case ECountyREZoning::AG_Agricultural:     return TEXT("AG Agricultural");
	case ECountyREZoning::CV_Civic:            return TEXT("CV Civic");
	case ECountyREZoning::W1_Wilderness:       return TEXT("W-1 Wilderness");
	default:                                   return TEXT("Unzoned");
	}
}

FString ACountyRealEstateOffice::ConditionToLabel(const ECountyRECondition Condition)
{
	switch (Condition)
	{
	case ECountyRECondition::Distressed:    return TEXT("Distressed");
	case ECountyRECondition::Fair:          return TEXT("Fair");
	case ECountyRECondition::Good:          return TEXT("Good");
	case ECountyRECondition::Renovated:     return TEXT("Renovated");
	case ECountyRECondition::TurnkeyLuxury: return TEXT("Turnkey Luxury");
	default:                                return TEXT("Good");
	}
}

FString ACountyRealEstateOffice::RenovationTypeToLabel(const ECountyRERenovationType Type)
{
	switch (Type)
	{
	case ECountyRERenovationType::Kitchen:     return TEXT("Kitchen Remodel");
	case ECountyRERenovationType::Bath:        return TEXT("Bath Refresh");
	case ECountyRERenovationType::Roof:        return TEXT("Roof Replacement");
	case ECountyRERenovationType::Solar:       return TEXT("Solar Array");
	case ECountyRERenovationType::Landscaping: return TEXT("Landscaping");
	case ECountyRERenovationType::CurbAppeal:  return TEXT("Curb Appeal");
	case ECountyRERenovationType::ADU:         return TEXT("Backyard ADU");
	default:                                   return TEXT("Renovation");
	}
}

// =========================================================================
// Internal Lookup Helpers & Modular Office Visuals
// =========================================================================

FCountyListingRecord* ACountyRealEstateOffice::FindListingMutable(const FString& PropertyId)
{
	for (FCountyListingRecord& L : Listings)
	{
		if (L.PropertyId == PropertyId) return &L;
	}
	return nullptr;
}

FCountyListingAgreement* ACountyRealEstateOffice::FindAgreementForPropertyMutable(const FString& PropertyId)
{
	for (FCountyListingAgreement& A : ListingAgreements)
	{
		if (A.PropertyId == PropertyId) return &A;
	}
	return nullptr;
}

FCountyREOfferRecord* ACountyRealEstateOffice::FindOfferMutable(const FString& OfferId)
{
	for (FCountyREOfferRecord& O : Offers)
	{
		if (O.OfferId == OfferId) return &O;
	}
	return nullptr;
}

FCountyREEscrowAccount* ACountyRealEstateOffice::FindEscrowMutable(const FString& EscrowId)
{
	for (FCountyREEscrowAccount& E : Escrows)
	{
		if (E.EscrowId == EscrowId) return &E;
	}
	return nullptr;
}

FCountyTenantApplicant* ACountyRealEstateOffice::FindApplicantMutable(const FString& ApplicantId)
{
	for (FCountyTenantApplicant& A : Applicants)
	{
		if (A.ApplicantId == ApplicantId) return &A;
	}
	return nullptr;
}

FCountyLeaseRecord* ACountyRealEstateOffice::FindLeaseMutable(const FString& LeaseId)
{
	for (FCountyLeaseRecord& L : Leases)
	{
		if (L.LeaseId == LeaseId) return &L;
	}
	return nullptr;
}

FCountyREMaintenanceTicket* ACountyRealEstateOffice::FindTicketMutable(const FString& TicketId)
{
	for (FCountyREMaintenanceTicket& T : MaintenanceTickets)
	{
		if (T.TicketId == TicketId) return &T;
	}
	return nullptr;
}

void ACountyRealEstateOffice::RefreshSignText()
{
	if (!StatusSignText)
	{
		return;
	}
	int32 ActiveListings = 0;
	for (const FCountyListingRecord& L : Listings)
	{
		if (L.Status != ECountyREListingStatus::Closed && L.Status != ECountyREListingStatus::Withdrawn)
		{
			++ActiveListings;
		}
	}
	StatusSignText->SetText(FText::FromString(FString::Printf(
		TEXT("Day %d · %d Listings · %d Leases · %d Open Tickets"),
		CurrentDay,
		ActiveListings,
		GetActiveLeaseCount(),
		GetOpenMaintenanceCount())));
}

void ACountyRealEstateOffice::RebuildVisualModules()
{
	for (UStaticMeshComponent* Part : DynamicParts)
	{
		if (Part) Part->DestroyComponent();
	}
	DynamicParts.Reset();
	for (UPointLightComponent* Light : DynamicLights)
	{
		if (Light) Light->DestroyComponent();
	}
	DynamicLights.Reset();

	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!CubeMesh || !BaseMat)
	{
		return;
	}

	auto AddBox = [&](const FName Name, const FVector& Loc, const FVector& Scale, const FLinearColor& Color)
	{
		UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this, Name);
		Comp->SetupAttachment(Root);
		Comp->SetStaticMesh(CubeMesh);
		Comp->SetRelativeLocation(Loc);
		Comp->SetRelativeScale3D(Scale);
		if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMat, Comp))
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
			Comp->SetMaterial(0, MID);
		}
		Comp->RegisterComponent();
		DynamicParts.Add(Comp);
	};

	// Compact modular brokerage office shell + glass storefront + listing display board.
	AddBox(TEXT("RE_Foundation"), FVector(0.f, 0.f, 10.f), FVector(7.2f, 5.6f, 0.2f), FLinearColor(0.28f, 0.30f, 0.32f));
	AddBox(TEXT("RE_BackWall"), FVector(0.f, 260.f, 160.f), FVector(7.2f, 0.3f, 3.0f), FLinearColor(0.86f, 0.84f, 0.79f));
	AddBox(TEXT("RE_LeftWall"), FVector(-345.f, 0.f, 160.f), FVector(0.3f, 5.4f, 3.0f), FLinearColor(0.84f, 0.82f, 0.77f));
	AddBox(TEXT("RE_RightWall"), FVector(345.f, 0.f, 160.f), FVector(0.3f, 5.4f, 3.0f), FLinearColor(0.84f, 0.82f, 0.77f));
	AddBox(TEXT("RE_Roof"), FVector(0.f, 0.f, 325.f), FVector(7.6f, 6.2f, 0.35f), FLinearColor(0.14f, 0.28f, 0.26f));
	AddBox(TEXT("RE_ListingBoard"), FVector(-140.f, -240.f, 155.f), FVector(2.2f, 0.14f, 1.4f), FLinearColor(0.10f, 0.18f, 0.20f));
	AddBox(TEXT("RE_ClosingDesk"), FVector(120.f, 60.f, 50.f), FVector(2.4f, 1.1f, 0.8f), FLinearColor(0.42f, 0.28f, 0.16f));

	UPointLightComponent* WarmLight = NewObject<UPointLightComponent>(this, TEXT("RE_LobbyLight"));
	WarmLight->SetupAttachment(Root);
	WarmLight->SetRelativeLocation(FVector(0.f, 0.f, 270.f));
	WarmLight->SetIntensity(3200.f);
	WarmLight->SetLightColor(FLinearColor(1.0f, 0.92f, 0.78f));
	WarmLight->SetAttenuationRadius(750.f);
	WarmLight->RegisterComponent();
	DynamicLights.Add(WarmLight);

	RefreshSignText();
}

FText ACountyRealEstateOffice::GetInteractionPrompt_Implementation(AActor* /*Interactor*/) const
{
	return FText::FromString(FString::Printf(
		TEXT("[E] Enterprise County Realty (%d MLS · %d Leases · %d Tickets) — Manage Deals & Properties"),
		Listings.Num(),
		GetActiveLeaseCount(),
		GetOpenMaintenanceCount()));
}

bool ACountyRealEstateOffice::Interact_Implementation(AActor* /*Interactor*/)
{
	EnsureCatalogInitialized();

	// Smart urgent cycle: Complete open maintenance -> Advance appraisal on first draft/listed -> Process overdue rent.
	for (const FCountyREMaintenanceTicket& T : MaintenanceTickets)
	{
		if (T.Status != ECountyREMaintenanceStatus::Completed)
		{
			return CompleteMaintenanceTicket(T.TicketId, TEXT("On-Call Tech"));
		}
	}

	if (ProcessOverdueRentLateFees() > 0)
	{
		return true;
	}

	if (!Listings.IsEmpty())
	{
		FCountyREAppraisalReport Report;
		return RunAppraisal(Listings[0].PropertyId, Report);
	}
	return false;
}
