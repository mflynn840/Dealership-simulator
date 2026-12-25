// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Construction/CountyFarmAndMarket.h"
#include "Construction/CountyRealEstateAndLandlord.h"
#include "Misc/AutomationTest.h"

// =========================================================================
// EnterpriseCounty.Wave6.RealEstate.*
// =========================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyRECatalogAndDistrictsTest,
	"EnterpriseCounty.Wave6.RealEstate.CatalogAndDistricts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyRECatalogAndDistrictsTest::RunTest(const FString& Parameters)
{
	ACountyRealEstateOffice* Office = NewObject<ACountyRealEstateOffice>();
	Office->EnsureCatalogInitialized();

	TestTrue(TEXT("Catalog seeds at least 16 MLS listings"), Office->GetListingCount() >= 16);

	const ECountyREDistrict AllDistricts[] = {
		ECountyREDistrict::Urban,
		ECountyREDistrict::Commercial,
		ECountyREDistrict::Civic,
		ECountyREDistrict::Industrial,
		ECountyREDistrict::Rural,
		ECountyREDistrict::Wilderness,
		ECountyREDistrict::Residential,
		ECountyREDistrict::Lakefront
	};
	for (const ECountyREDistrict Dist : AllDistricts)
	{
		TestTrue(
			FString::Printf(TEXT("District %s has at least one listing"), *ACountyRealEstateOffice::DistrictToLabel(Dist)),
			Office->GetListingsByDistrict(Dist).Num() >= 1);
	}

	FCountyListingRecord Farmstead;
	TestTrue(TEXT("PROP-11 Greenvalley Farmstead exists"), Office->FindListing(TEXT("PROP-11"), Farmstead));
	TestEqual(TEXT("PROP-11 is Farmstead type"), Farmstead.PropertyType, ECountyREPropertyType::Farmstead);
	TestEqual(TEXT("PROP-11 is AG zoned"), Farmstead.Zoning, ECountyREZoning::AG_Agricultural);
	TestTrue(TEXT("PROP-11 carries seeded municipal fine lien"), Farmstead.bHasSeededLien);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyREAppraisalCompsTest,
	"EnterpriseCounty.Wave6.RealEstate.AppraisalComps",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyREAppraisalCompsTest::RunTest(const FString& Parameters)
{
	ACountyRealEstateOffice* Office = NewObject<ACountyRealEstateOffice>();
	Office->EnsureCatalogInitialized();

	FCountyREAppraisalReport Report;
	TestTrue(TEXT("Appraisal succeeds for PROP-02"), Office->RunAppraisal(TEXT("PROP-02"), Report));
	TestEqual(TEXT("Appraisal uses 3 comparable sales"), Report.Comps.Num(), 3);
	TestTrue(TEXT("Appraised value is positive"), Report.AppraisedValueCents > 20000000);
	TestTrue(TEXT("Price per sqft computed"), Report.PricePerSqFtCents > 0);
	TestTrue(TEXT("Low range <= high range"), Report.LowRangeCents <= Report.HighRangeCents);
	TestTrue(TEXT("Confidence within [0.5, 1.0]"), Report.Confidence >= 0.5f && Report.Confidence <= 1.0f);
	TestFalse(TEXT("Unknown property fails appraisal"), Office->RunAppraisal(TEXT("PROP-999"), Report));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyREProratedTaxExactCentsTest,
	"EnterpriseCounty.Wave6.RealEstate.ProratedTaxExactCents",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyREProratedTaxExactCentsTest::RunTest(const FString& Parameters)
{
	const int64 AnnualTaxes[] = { 219001, 396003, 515007, 962099, 1580005 };
	const int32 Days[] = { 1, 73, 182, 240, 364, 365 };

	for (const int64 Annual : AnnualTaxes)
	{
		for (const int32 Day : Days)
		{
			int64 SellerShare = 0;
			int64 BuyerShare = 0;
			ACountyRealEstateOffice::CalculateProratedPropertyTaxCents(Annual, Day, 365, SellerShare, BuyerShare);
			TestEqual(
				FString::Printf(TEXT("Exact cent conservation for tax %lld day %d"), Annual, Day),
				SellerShare + BuyerShare,
				Annual);
			TestTrue(TEXT("Seller share non-negative"), SellerShare >= 0);
			TestTrue(TEXT("Buyer share non-negative"), BuyerShare >= 0);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyREDealPipelineClosingAndLienTest,
	"EnterpriseCounty.Wave6.RealEstate.DealPipelineClosingAndLien",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyREDealPipelineClosingAndLienTest::RunTest(const FString& Parameters)
{
	ACountyRealEstateOffice* Office = NewObject<ACountyRealEstateOffice>();
	Office->EnsureCatalogInitialized();
	Office->AdvanceDays(100); // Day 101 for non-trivial tax proration

	FCountyListingAgreement Agreement;
	TestFalse(TEXT("Non-owner cannot sign listing agreement"),
		Office->SignListingAgreement(TEXT("PROP-03"), TEXT("Wrong Person"), 36000000, 600, 5000, 90, true, Agreement));
	TestTrue(TEXT("Deed owner signs listing agreement"),
		Office->SignListingAgreement(TEXT("PROP-03"), TEXT("Northgate Holdings LLC"), 36000000, 600, 5000, 90, true, Agreement));

	FCountyREOpenHouseRecord Session;
	TestTrue(TEXT("Open house stages PROP-03"), Office->HostOpenHouse(TEXT("PROP-03"), TEXT("Modern Craftsman"), 100000, Session));
	TestTrue(TEXT("Staging appeal multiplier > 1.0"), Session.AppealMultiplier > 1.0f);
	TestTrue(TEXT("Open house generates qualified leads"), Session.QualifiedLeads >= 1);

	FCountyREOfferRecord UnverifiedOffer;
	TestTrue(TEXT("Submit unverified offer"),
		Office->SubmitOffer(TEXT("PROP-03"), TEXT("Unfunded Buyer"), 35500000, 500000, 2000, true, true, 30, false, UnverifiedOffer));
	FCountyREEscrowAccount BadEscrow;
	TestFalse(TEXT("Unverified buyer funds rejected at escrow open"), Office->AcceptOfferAndOpenEscrow(UnverifiedOffer.OfferId, BadEscrow));

	FCountyREOfferRecord Offer;
	TestTrue(TEXT("Submit verified offer"),
		Office->SubmitOffer(TEXT("PROP-03"), TEXT("Maya Lin Investments"), 35000000, 1000000, 2000, true, true, 30, true, Offer));
	TestTrue(TEXT("Seller counteroffer succeeds"),
		Office->CounterOffer(Offer.OfferId, true, 35800000, 200000, 140, TEXT("Split closing credit")));

	FCountyREEscrowAccount Escrow;
	TestTrue(TEXT("Accepted counteroffer opens escrow"), Office->AcceptOfferAndOpenEscrow(Offer.OfferId, Escrow));

	// Title search surfaces seeded mechanic's lien on PROP-03
	TArray<FCountyRETitleLienRecord> Liens;
	TestTrue(TEXT("Title search succeeds"), Office->RunTitleSearch(Escrow.EscrowId, Liens));
	TestEqual(TEXT("PROP-03 has 1 seeded lien"), Liens.Num(), 1);
	TestEqual(TEXT("Lien type is MechanicsLien"), Liens[0].LienType, ECountyRELienType::MechanicsLien);

	FCountyREInspectionReport Inspection;
	TestTrue(TEXT("Inspection succeeds"), Office->RunPropertyInspection(Escrow.EscrowId, TEXT("Samira Patel, PE"), Inspection));
	TestTrue(TEXT("Good duplex passes habitability"), Inspection.bPassedHabitability);

	FString Blocking;
	TestFalse(TEXT("Uncleared lien blocks ClearToClose"), Office->MarkEscrowClearToClose(Escrow.EscrowId, Blocking));
	TestTrue(TEXT("Blocking reason mentions lien"), Blocking.Contains(TEXT("lien")));

	TestTrue(TEXT("Clear lien from seller proceeds"), Office->ClearTitleLien(Escrow.EscrowId, Liens[0].LienId, true));
	TestTrue(TEXT("Escrow now ClearToClose"), Office->MarkEscrowClearToClose(Escrow.EscrowId, Blocking));

	FCountyREClosingSettlement Settlement;
	TestTrue(TEXT("Closing settlement succeeds"), Office->CloseEscrowAndTransferDeed(Escrow.EscrowId, Settlement));

	// Verify exact integer-cent settlement arithmetic!
	TestEqual(TEXT("Prorated tax sums exactly to annual tax"),
		Settlement.SellerProratedTaxCents + Settlement.BuyerProratedTaxCents,
		Settlement.AnnualPropertyTaxCents);
	TestEqual(TEXT("Brokerage splits sum exactly to gross commission"),
		Settlement.ListingBrokerageCents + Settlement.BuyerBrokerageCents,
		Settlement.GrossCommissionCents);
	TestEqual(TEXT("6% commission on $358,000 = $21,480"), Settlement.GrossCommissionCents, 2148000LL);
	TestEqual(TEXT("Lien payoff accounted from seller proceeds"), Settlement.LienPayoffsCents, 635000LL);

	// Double-close must reject (commission paid exactly once!).
	FCountyREClosingSettlement DupSettlement;
	TestFalse(TEXT("Duplicate closing blocked by idempotency"), Office->CloseEscrowAndTransferDeed(Escrow.EscrowId, DupSettlement));
	TestEqual(TEXT("Total closings remains 1"), Office->GetTotalClosings(), 1);
	TestEqual(TEXT("Lifetime commission paid once"), Office->GetLifetimeCommissionCents(), 2148000LL);

	// Active lease MUST be preserved across deed transfer!
	TestTrue(TEXT("Active lease preserved flag set"), Settlement.bLeasePreserved);
	TestEqual(TEXT("Preserved lease ID matches seeded lease"), Settlement.PreservedLeaseId, FString(TEXT("LEASE-0001")));
	FCountyLeaseRecord Lease;
	TestTrue(TEXT("Lease lookup succeeds"), Office->FindLease(TEXT("LEASE-0001"), Lease));
	TestEqual(TEXT("Lease landlord updated to new deed owner"), Lease.LandlordName, FString(TEXT("Maya Lin Investments")));
	TestEqual(TEXT("Deed transfer count incremented"), Lease.DeedTransferCount, 1);
	TestEqual(TEXT("Tenant access key token intact"), Lease.TenantAccessKeyToken, FString(TEXT("KEY-PROP03-ELENA-01")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyRECancelEscrowRefundTest,
	"EnterpriseCounty.Wave6.RealEstate.CancelEscrowRefund",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyRECancelEscrowRefundTest::RunTest(const FString& Parameters)
{
	ACountyRealEstateOffice* Office = NewObject<ACountyRealEstateOffice>();
	Office->EnsureCatalogInitialized();

	FCountyREOfferRecord Offer;
	TestTrue(TEXT("Submit offer"), Office->SubmitOffer(TEXT("PROP-01"), TEXT("Buyer A"), 18800000, 750000, 1000, true, true, 30, true, Offer));
	FCountyREEscrowAccount Escrow;
	TestTrue(TEXT("Open escrow"), Office->AcceptOfferAndOpenEscrow(Offer.OfferId, Escrow));

	int64 Refunded = 0;
	TestTrue(TEXT("Cancel escrow succeeds"), Office->CancelOfferOrEscrow(Offer.OfferId, TEXT("Inspection contingency"), Refunded));
	TestEqual(TEXT("Full earnest money refunded"), Refunded, 750000LL);

	FCountyListingRecord Listing;
	TestTrue(TEXT("PROP-01 returned to Listed"), Office->FindListing(TEXT("PROP-01"), Listing));
	TestEqual(TEXT("Status back to Listed"), Listing.Status, ECountyREListingStatus::Listed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyRELandlordScreeningRentGraceEvictionTest,
	"EnterpriseCounty.Wave6.RealEstate.LandlordScreeningRentGraceEviction",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyRELandlordScreeningRentGraceEvictionTest::RunTest(const FString& Parameters)
{
	ACountyRealEstateOffice* Office = NewObject<ACountyRealEstateOffice>();
	Office->EnsureCatalogInitialized();

	// Screen applicant with strong credit & income ratio
	FCountyTenantApplicant App;
	TestTrue(TEXT("Submit qualified applicant"),
		Office->SubmitTenantApplicant(TEXT("PROP-01"), TEXT("Jordan Hayes"), 745, 580000, 0.92f, 36, true, 1, false, App));
	TestTrue(TEXT("Screening score is strong (>= 75)"), App.ScreeningScore >= 75);
	TestTrue(TEXT("Approve applicant"), Office->ReviewTenantApplicant(App.ApplicantId, true, TEXT("Strong income ratio")));

	FCountyLeaseRecord Lease;
	TestTrue(TEXT("Sign lease"), Office->SignLease(App.ApplicantId, 145000, 145000, 35000, 365, Lease));
	TestEqual(TEXT("Deposit escrow holds security + pet deposit"), Lease.DepositEscrowHeldCents, 180000LL);
	TestFalse(TEXT("Tenant access key generated"), Lease.TenantAccessKeyToken.IsEmpty());

	// Idempotent monthly billing
	FCountyTenantPaymentEntry Bill1;
	TestTrue(TEXT("Post month 1 rent bill"), Office->PostMonthlyRentBill(Lease.LeaseId, 1, Bill1));
	FCountyTenantPaymentEntry DupBill;
	TestFalse(TEXT("Duplicate month 1 bill rejected"), Office->PostMonthlyRentBill(Lease.LeaseId, 1, DupBill));

	// Pay within 7-day grace period -> NO late fee!
	TestTrue(TEXT("Collect month 1 inside grace period"), Office->CollectRentPayment(Lease.LeaseId, 1, 145000, Bill1.DueDay + 5));
	Office->FindLease(Lease.LeaseId, Lease);
	TestTrue(TEXT("Grace period flag set"), Lease.PaymentHistory[0].bGracePeriodUsed);
	TestFalse(TEXT("No late fee inside grace window"), Lease.PaymentHistory[0].bLateFeeAssessed);

	// Post month 2 (due StartDay + 30, grace expires StartDay + 37) and advance past grace -> 5% late fee assessed once!
	FCountyTenantPaymentEntry Bill2;
	TestTrue(TEXT("Post month 2 rent bill"), Office->PostMonthlyRentBill(Lease.LeaseId, 2, Bill2));
	Office->AdvanceDays(40); // past month 2 grace; AdvanceDays calls ProcessOverdueRentLateFees()
	TestEqual(TEXT("Overdue late fee is idempotent after auto-assessment"), Office->ProcessOverdueRentLateFees(), 0);
	Office->FindLease(Lease.LeaseId, Lease);
	TestTrue(TEXT("Late fee flag set on overdue month 2"), Lease.PaymentHistory[1].bLateFeeAssessed);
	TestEqual(TEXT("5% late fee on $1,450 = $72.50"), Lease.PaymentHistory[1].LateFeeCents, 7250LL);

	// Rent-increase cap enforcement (5% cap -> max $1,522.50)
	TestFalse(TEXT("Renewal exceeding 5% cap rejected"), Office->OfferLeaseRenewal(Lease.LeaseId, 165000, 365));
	TestTrue(TEXT("Renewal within 5% cap accepted"), Office->OfferLeaseRenewal(Lease.LeaseId, 150000, 365));
	TestTrue(TEXT("Tenant accepts renewal"), Office->AcceptLeaseRenewal(Lease.LeaseId, 365));

	// Eviction notice workflow cannot skip cure/quit windows
	TestTrue(TEXT("Issue Notice to Cure (7 days)"), Office->IssueNoticeToCure(Lease.LeaseId, TEXT("Chronic nonpayment"), 7));
	TestFalse(TEXT("Cannot escalate to Notice to Quit immediately"), Office->IssueNoticeToQuit(Lease.LeaseId, 14));
	Office->AdvanceDays(7);
	TestTrue(TEXT("Escalate to Notice to Quit after cure window"), Office->IssueNoticeToQuit(Lease.LeaseId, 14));
	TestFalse(TEXT("Cannot file eviction before quit window"), Office->FileEvictionNotice(Lease.LeaseId));
	Office->AdvanceDays(14);
	TestTrue(TEXT("File eviction notice after quit window"), Office->FileEvictionNotice(Lease.LeaseId));

	// Close lease, archive belongings, return deposit less validated deductions
	int64 DepositRefund = 0;
	TestTrue(TEXT("Close lease and settle deposit"), Office->CloseLeaseAndSettleDeposit(Lease.LeaseId, 40000, 12, DepositRefund));
	TestEqual(TEXT("Deposit refund = $1,800 - $400 = $1,400"), DepositRefund, 140000LL);
	Office->FindLease(Lease.LeaseId, Lease);
	TestTrue(TEXT("Belongings archived on close"), Lease.bBelongingsArchivedOnClose);
	TestEqual(TEXT("Archived item count recorded"), Lease.ArchivedBelongingsCount, 12);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyREMaintenanceHabitabilityAndROITest,
	"EnterpriseCounty.Wave6.RealEstate.MaintenanceHabitabilityAndROI",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyREMaintenanceHabitabilityAndROITest::RunTest(const FString& Parameters)
{
	ACountyRealEstateOffice* Office = NewObject<ACountyRealEstateOffice>();
	Office->EnsureCatalogInitialized();

	FCountyLeaseRecord Before;
	Office->FindLease(TEXT("LEASE-0001"), Before);

	FCountyREMaintenanceTicket Ticket;
	TestTrue(TEXT("Open urgent HVAC ticket"),
		Office->OpenMaintenanceTicket(TEXT("PROP-03"), ECountyREMaintenanceCategory::HVAC, ECountyREMaintenancePriority::Urgent, TEXT("Furnace blower stall"), TEXT("No heat in north unit"), Ticket));

	FCountyLeaseRecord During;
	Office->FindLease(TEXT("LEASE-0001"), During);
	TestTrue(TEXT("Critical ticket drops habitability"), During.HabitabilityScore < Before.HabitabilityScore);
	TestTrue(TEXT("Open ticket drops tenant satisfaction"), During.TenantSatisfaction < Before.TenantSatisfaction);

	int64 InspScoreDuring = 0;
	FString InspNotes;
	int32 ScoreOut = 0;
	TestTrue(TEXT("Annual inspection runs"), Office->PerformAnnualLeaseInspection(TEXT("LEASE-0001"), ScoreOut, InspNotes));
	InspScoreDuring = ScoreOut;

	TestTrue(TEXT("Complete maintenance ticket"), Office->CompleteMaintenanceTicket(Ticket.TicketId, TEXT("HVAC Tech Rick")));
	FCountyLeaseRecord After;
	Office->FindLease(TEXT("LEASE-0001"), After);
	TestTrue(TEXT("Completed ticket restores satisfaction"), After.TenantSatisfaction > During.TenantSatisfaction);
	TestTrue(TEXT("Annual inspection improves after repair"), Office->PerformAnnualLeaseInspection(TEXT("LEASE-0001"), ScoreOut, InspNotes) && ScoreOut > InspScoreDuring);

	// Renovation ROI & completion
	const FCountyRERenovationProject SolarROI = Office->CalculateRenovationROI(TEXT("PROP-02"), ECountyRERenovationType::Solar);
	TestTrue(TEXT("Solar ROI has positive equity lift"), SolarROI.EstimatedValueAddCents > SolarROI.EstimatedCostCents);
	TestTrue(TEXT("Solar boosts energy rating significantly"), SolarROI.EnergyRatingBoost >= 20);

	FCountyListingRecord PropBefore;
	Office->FindListing(TEXT("PROP-02"), PropBefore);

	FCountyRERenovationProject Started;
	TestTrue(TEXT("Start kitchen remodel"), Office->StartRenovationProject(TEXT("PROP-02"), ECountyRERenovationType::Kitchen, Started));
	TestEqual(TEXT("Project finishes after duration days"), Office->TickRenovationProjects(Started.DurationDays), 1);

	FCountyListingRecord PropAfter;
	Office->FindListing(TEXT("PROP-02"), PropAfter);
	TestTrue(TEXT("Renovation increases market value"), PropAfter.MarketValueCents > PropBefore.MarketValueCents);
	TestTrue(TEXT("Renovation increases rent estimate"), PropAfter.MonthlyRentEstimateCents > PropBefore.MonthlyRentEstimateCents);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyRESnapshotRoundTripTest,
	"EnterpriseCounty.Wave6.RealEstate.SnapshotRoundTrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyRESnapshotRoundTripTest::RunTest(const FString& Parameters)
{
	ACountyRealEstateOffice* Source = NewObject<ACountyRealEstateOffice>();
	Source->EnsureCatalogInitialized();
	Source->AdvanceDays(15);

	FCountyREAppraisalReport Apr;
	Source->RunAppraisal(TEXT("PROP-01"), Apr);
	FCountyREMaintenanceTicket Tkt;
	Source->OpenMaintenanceTicket(TEXT("PROP-03"), ECountyREMaintenanceCategory::Plumbing, ECountyREMaintenancePriority::Routine, TEXT("Dripping faucet"), TEXT("Unit A sink"), Tkt);

	const FCountyRESnapshot Snap = Source->CaptureSnapshot();

	ACountyRealEstateOffice* Restored = NewObject<ACountyRealEstateOffice>();
	Restored->RestoreSnapshot(Snap);

	TestEqual(TEXT("Day matches"), Restored->GetCurrentDay(), Source->GetCurrentDay());
	TestEqual(TEXT("Listing count matches"), Restored->GetListingCount(), Source->GetListingCount());
	TestEqual(TEXT("Active lease count matches"), Restored->GetActiveLeaseCount(), Source->GetActiveLeaseCount());
	TestEqual(TEXT("Open maintenance count matches"), Restored->GetOpenMaintenanceCount(), Source->GetOpenMaintenanceCount());
	return true;
}

// =========================================================================
// EnterpriseCounty.Wave6.Farm.*
// =========================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyFarmCropCatalogAndSeasonsTest,
	"EnterpriseCounty.Wave6.Farm.CropCatalogAndSeasons",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyFarmCropCatalogAndSeasonsTest::RunTest(const FString& Parameters)
{
	const ECountyCropVariety AllCrops[] = {
		ECountyCropVariety::SweetCorn, ECountyCropVariety::WinterWheat, ECountyCropVariety::Soybeans,
		ECountyCropVariety::Tomatoes, ECountyCropVariety::Strawberries, ECountyCropVariety::Apples,
		ECountyCropVariety::Pumpkins, ECountyCropVariety::Potatoes, ECountyCropVariety::Lavender,
		ECountyCropVariety::Sunflowers, ECountyCropVariety::Garlic, ECountyCropVariety::Blueberries,
		ECountyCropVariety::Alfalfa, ECountyCropVariety::Hay
	};
	TestEqual(TEXT("All 14 crop varieties cataloged"), static_cast<int32>(UE_ARRAY_COUNT(AllCrops)), 14);

	for (const ECountyCropVariety V : AllCrops)
	{
		const FCountyCropSpec Spec = ACountyFarmEstate::GetCropSpec(V);
		TestTrue(FString::Printf(TEXT("%s has positive GDD"), *Spec.DisplayName), Spec.RequiredGDD > 0.0f);
		TestTrue(FString::Printf(TEXT("%s has positive price"), *Spec.DisplayName), Spec.BasePricePerUnitCents > 0);
		TestTrue(FString::Printf(TEXT("%s has valid season mask"), *Spec.DisplayName), Spec.PlantingSeasonMask != 0);
	}

	ACountyFarmEstate* Farm = NewObject<ACountyFarmEstate>();
	Farm->EnsureFarmInitialized();
	Farm->SetSeasonAndDay(ECountyFarmSeason::Spring, 1);

	TestTrue(TEXT("Till plot 4"), Farm->TillPlot(4));
	TestFalse(TEXT("WinterWheat blocked in Spring season"), Farm->PlantCrop(4, ECountyCropVariety::WinterWheat, true));
	TestTrue(TEXT("Soybeans allowed in Spring season"), Farm->PlantCrop(4, ECountyCropVariety::Soybeans, true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyFarmGDDGrowthRotationAndDoubleHarvestTest,
	"EnterpriseCounty.Wave6.Farm.GDDGrowthRotationAndDoubleHarvest",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyFarmGDDGrowthRotationAndDoubleHarvestTest::RunTest(const FString& Parameters)
{
	ACountyFarmEstate* Farm = NewObject<ACountyFarmEstate>();
	Farm->EnsureFarmInitialized();
	Farm->SetSeasonAndDay(ECountyFarmSeason::Spring, 1);

	// Harvest pre-seeded Ready plot 1 and verify double-harvest guard
	FCountyFarmStorageLot FirstLot;
	TestTrue(TEXT("Harvest ready starter strawberry plot"), Farm->HarvestPlot(1, FirstLot));
	TestTrue(TEXT("Harvested units > 0"), FirstLot.RemainingUnits > 0);
	FCountyFarmStorageLot DupLot;
	TestFalse(TEXT("Double harvest strictly blocked"), Farm->HarvestPlot(1, DupLot));

	// Grow Soybeans (legume nitrogen-fixer) on plot 3 -> harvest -> rotate to SweetCorn (grain) for rotation bonus!
	TestTrue(TEXT("Plant Soybeans on tilled plot 3"), Farm->PlantCrop(3, ECountyCropVariety::Soybeans, true));
	for (int32 Step = 0; Step < 2; ++Step)
	{
		Farm->ApplySoilAction(3, ECountySoilAction::Irrigate);
		Farm->AdvanceFarmDays(10, true);
	}

	FCountyCropPlotRecord Plot3;
	TestTrue(TEXT("Plot 3 reached Ready via GDD"), Farm->FindCropPlot(3, Plot3) && Plot3.State == ECountyCropPlotState::Ready);
	const float NBeforeSoyHarvest = Plot3.Soil.Nitrogen;

	FCountyFarmStorageLot SoyLot;
	TestTrue(TEXT("Harvest Soybeans"), Farm->HarvestPlot(3, SoyLot));
	Farm->FindCropPlot(3, Plot3);
	TestTrue(TEXT("Legume harvest increased soil nitrogen"), Plot3.Soil.Nitrogen > NBeforeSoyHarvest);

	// Rotate to SweetCorn -> expect strong legume-to-grain rotation bonus (+2200 bps)!
	TestTrue(TEXT("Till plot 3 for rotation"), Farm->TillPlot(3));
	Farm->SetSeasonAndDay(ECountyFarmSeason::Summer, Farm->GetCurrentDay());
	TestTrue(TEXT("Plant SweetCorn after Soybeans"), Farm->PlantCrop(3, ECountyCropVariety::SweetCorn, true));
	Farm->FindCropPlot(3, Plot3);
	TestEqual(TEXT("Legume->Grain rotation bonus is +22%"), Plot3.RotationBonusBps, 2200);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyFarmOrganicComplianceTest,
	"EnterpriseCounty.Wave6.Farm.OrganicCompliance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyFarmOrganicComplianceTest::RunTest(const FString& Parameters)
{
	ACountyFarmEstate* Farm = NewObject<ACountyFarmEstate>();
	Farm->EnsureFarmInitialized();

	FString Reason;
	TestFalse(TEXT("Cannot certify organic before 30 compliant days"), Farm->ApplyForOrganicCertification(Reason));

	// Compost keeps organic streak alive
	TestTrue(TEXT("Organic compost treatment succeeds"), Farm->ApplySoilAction(4, ECountySoilAction::FertilizeOrganicCompost));
	Farm->AdvanceFarmDays(14, true);
	Farm->AdvanceFarmDays(14, true);
	Farm->AdvanceFarmDays(5, true);

	TestTrue(TEXT("Organic certification succeeds after 30+ compliant days"), Farm->ApplyForOrganicCertification(Reason));
	TestTrue(TEXT("Farm reports certified organic"), Farm->IsOrganicCertified());

	// Synthetic NPK breaks organic certification & streak immediately!
	TestTrue(TEXT("Synthetic NPK succeeds"), Farm->ApplySoilAction(4, ECountySoilAction::FertilizeSyntheticNPK));
	TestFalse(TEXT("Synthetic NPK revokes organic certification"), Farm->IsOrganicCertified());
	TestEqual(TEXT("Organic violation count incremented"), Farm->GetOrganicTracker().ViolationCount, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyFarmLivestockBreedingCompostAuctionTest,
	"EnterpriseCounty.Wave6.Farm.LivestockBreedingCompostAuction",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyFarmLivestockBreedingCompostAuctionTest::RunTest(const FString& Parameters)
{
	ACountyFarmEstate* Farm = NewObject<ACountyFarmEstate>();
	Farm->EnsureFarmInitialized();

	// Advance enough days for chicken pen (Pen 1) to produce eggs, manure compost, and breeding cycle
	for (int32 i = 0; i < 12; ++i)
	{
		Farm->FeedAndWaterPen(1);
		Farm->RepairAndCleanPen(1);
		Farm->AdvanceFarmDays(1, true);
	}

	int32 Eggs = 0;
	int32 Compost = 0;
	TestTrue(TEXT("Collect eggs and compost from chicken pen"), Farm->CollectPenOutputs(1, Eggs, Compost));
	TestTrue(TEXT("Eggs output > 0"), Eggs > 0);
	TestTrue(TEXT("Compost output > 0"), Compost > 0);

	int32 ChicksBorn = 0;
	TestTrue(TEXT("Breed chicken flock"), Farm->BreedLivestockPen(1, ChicksBorn));
	TestTrue(TEXT("Offspring born > 0"), ChicksBorn > 0);

	// Auction proceeds strictly match quote
	const int64 Quote = Farm->CalculateLivestockAuctionValueCents(1, 2);
	TestTrue(TEXT("Auction quote positive"), Quote > 0);
	int64 Proceeds = 0;
	TestTrue(TEXT("Sell 2 chickens at auction"), Farm->SellLivestockAtAuction(1, 2, Proceeds));
	TestEqual(TEXT("Auction proceeds match quote"), Proceeds, Quote);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyFarmMarketSpoilageContractsCSATest,
	"EnterpriseCounty.Wave6.Farm.MarketSpoilageContractsCSA",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyFarmMarketSpoilageContractsCSATest::RunTest(const FString& Parameters)
{
	ACountyFarmEstate* Farm = NewObject<ACountyFarmEstate>();
	Farm->EnsureFarmInitialized();

	// Harvest ready strawberry lot
	FCountyFarmStorageLot BerryLot;
	TestTrue(TEXT("Harvest strawberries"), Farm->HarvestPlot(1, BerryLot));

	// Jump to Fall Harvest & Pumpkin Fest window (Day 82 -> Fall day 22)
	Farm->SetSeasonAndDay(ECountyFarmSeason::Fall, 82);
	FString FestName;
	float FestMult = 1.0f;
	Farm->GetActiveFestivalInfo(FestName, FestMult);
	TestEqual(TEXT("Harvest festival active"), FestName, FString(TEXT("Autumn Harvest & Pumpkin Fest")));
	TestTrue(TEXT("Festival demand multiplier > 1.5x"), FestMult >= 1.5f);

	// Direct-to-consumer Farmers Market stall sale
	FCountyMarketStallRecord StallRec;
	TestTrue(TEXT("Sell berries at market stall"), Farm->SellAtFarmersMarketStall(BerryLot.LotId, 8, 560, StallRec));
	TestTrue(TEXT("Market stall sold units > 0"), StallRec.UnitsSold > 0);
	TestTrue(TEXT("Market gross revenue > 0"), StallRec.GrossRevenueCents > 0);

	// Wholesale B2B contract to Enterprise Diner & Kitchen
	FCountyFarmWholesaleContract Contract;
	TestTrue(TEXT("Create B2B contract with Enterprise Diner"),
		Farm->CreateWholesaleContract(TEXT("Enterprise Diner & Kitchen"), ECountyFarmBuyerChannel::WholesaleRestaurant, ECountyFarmProductType::Strawberries, 6, 460, 70, false, 14, Contract));
	int64 ContractPayout = 0;
	TestTrue(TEXT("Deliver to wholesale contract"), Farm->DeliverToWholesaleContract(Contract.ContractId, BerryLot.LotId, 6, ContractPayout));
	TestEqual(TEXT("Exact wholesale payout = 6 * 460 = 2760"), ContractPayout, 2760LL);

	// CSA subscription box fulfillment
	FCountyCSASubscription Sub;
	TestTrue(TEXT("Enroll CSA household"), Farm->EnrollCSASubscription(TEXT("Rivera Family"), 4200, 4, 8, false, Sub));
	int64 CSAPayout = 0;
	TestTrue(TEXT("Fulfill weekly CSA box"), Farm->FulfillWeeklyCSABox(Sub.SubscriptionId, CSAPayout));
	TestEqual(TEXT("CSA payout matches weekly price"), CSAPayout, 4200LL);

	// Cold storage spoilage ages produce down to spoiled units
	const int32 Spoiled = Farm->RunSpoilageCheck(60);
	TestTrue(TEXT("Long aging triggers spoilage"), Spoiled > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyFarmSnapshotRoundTripTest,
	"EnterpriseCounty.Wave6.Farm.SnapshotRoundTrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyFarmSnapshotRoundTripTest::RunTest(const FString& Parameters)
{
	ACountyFarmEstate* Source = NewObject<ACountyFarmEstate>();
	Source->EnsureFarmInitialized();
	Source->ExpandAddCropPlot();
	Source->AdvanceFarmDays(5, true);

	const FCountyFarmSnapshot Snap = Source->CaptureSnapshot();

	ACountyFarmEstate* Restored = NewObject<ACountyFarmEstate>();
	Restored->RestoreSnapshot(Snap);

	TestEqual(TEXT("Day matches"), Restored->GetCurrentDay(), Source->GetCurrentDay());
	TestEqual(TEXT("Season matches"), Restored->GetCurrentSeason(), Source->GetCurrentSeason());
	TestEqual(TEXT("Plot count matches"), Restored->GetCropPlotCount(), Source->GetCropPlotCount());
	TestEqual(TEXT("Livestock pen count matches"), Restored->GetLivestockPenCount(), Source->GetLivestockPenCount());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
