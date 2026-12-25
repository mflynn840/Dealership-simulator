// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Construction/CountyGasAndGarage.h"
#include "Misc/AutomationTest.h"

namespace
{
	ACountyGasStationBuilding* MakeTestStation()
	{
		ACountyGasStationBuilding* Station = NewObject<ACountyGasStationBuilding>();
		Station->EnsureInitialized();
		return Station;
	}

	ACountyAutoGarageBuilding* MakeTestGarage()
	{
		ACountyAutoGarageBuilding* Garage = NewObject<ACountyAutoGarageBuilding>();
		Garage->EnsureInitialized();
		return Garage;
	}
}

// ============================================================================
// Gas Station Tests
// ============================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyGasTankerDeliveryClampTest,
	"EnterpriseCounty.Wave6.GasGarage.TankerDeliveryAndCapacityClamp",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyGasTankerDeliveryClampTest::RunTest(const FString& Parameters)
{
	ACountyGasStationBuilding* Station = MakeTestStation();
	if (!TestNotNull(TEXT("Created station"), Station)) return false;

	const float Before = Station->GetTankCurrentLiters(ECountyFuelGrade::Regular87);
	TestEqual(TEXT("Starter Regular87 level"), Before, 12000.0f);

	// Order more than remaining headspace (8000L headspace vs 12000L ordered).
	const FString OrderId = Station->OrderFuelDelivery(ECountyFuelGrade::Regular87, 12000.0f, ECountyFuelDeliveryType::Scheduled);
	TestFalse(TEXT("Delivery order id returned"), OrderId.IsEmpty());

	// Advance past ETA — should pause at VaporCheck until cleared.
	TestEqual(TEXT("Does not unload before vapor check"), Station->AdvanceFuelDeliveries(40.0f, false), 0);
	TestEqual(TEXT("Tank unchanged before vapor check"), Station->GetTankCurrentLiters(ECountyFuelGrade::Regular87), Before);

	// Pass vapor check and unload.
	TestTrue(TEXT("Vapor recovery check passed"), Station->CompleteVaporRecoveryCheck(OrderId, true));
	TestEqual(TEXT("Delivery completes after vapor check"), Station->AdvanceFuelDeliveries(1.0f, false), 1);

	const float After = Station->GetTankCurrentLiters(ECountyFuelGrade::Regular87);
	TestEqual(TEXT("Tank strictly clamped at capacity 20000L"), After, ACountyGasStationBuilding::DefaultTankCapacityLiters);

	const FCountyGasStationSnapshot Snap = Station->GetStationSnapshot();
	TestEqual(TEXT("One delivery record stored"), Snap.Deliveries.Num(), 1);
	TestEqual(TEXT("Delivered liters clamped to 8000L headspace"), Snap.Deliveries[0].PrimaryDeliveredLiters, 8000.0f);
	TestTrue(TEXT("Refund issued for excess unaccepted fuel"), Snap.Deliveries[0].RefundedCents > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyGasSplitLoadAndSpillTest,
	"EnterpriseCounty.Wave6.GasGarage.SplitLoadVaporAndSpill",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyGasSplitLoadAndSpillTest::RunTest(const FString& Parameters)
{
	ACountyGasStationBuilding* Station = MakeTestStation();
	if (!TestNotNull(TEXT("Created station"), Station)) return false;

	const float RegBefore = Station->GetTankCurrentLiters(ECountyFuelGrade::Regular87);
	const float DslBefore = Station->GetTankCurrentLiters(ECountyFuelGrade::Diesel);

	const FString OrderId = Station->OrderFuelDelivery(
		ECountyFuelGrade::Regular87, 3000.0f,
		ECountyFuelDeliveryType::SplitLoad,
		true, ECountyFuelGrade::Diesel, 2500.0f);
	TestFalse(TEXT("Split-load order created"), OrderId.IsEmpty());
	TestTrue(TEXT("Pass vapor check"), Station->CompleteVaporRecoveryCheck(OrderId, true));

	// Force spill check to verify incident logging and spilled volume deduction.
	TestEqual(TEXT("Split-load completed"), Station->AdvanceFuelDeliveries(60.0f, true), 1);
	TestTrue(TEXT("Primary tank increased despite small spill"), Station->GetTankCurrentLiters(ECountyFuelGrade::Regular87) > RegBefore);
	TestEqual(TEXT("Secondary diesel compartment delivered"), Station->GetTankCurrentLiters(ECountyFuelGrade::Diesel), DslBefore + 2500.0f);
	TestTrue(TEXT("Spill safety incident logged"), Station->GetOpenSafetyIncidentCount() >= 1);

	const FCountyGasStationSnapshot Snap = Station->GetStationSnapshot();
	TestTrue(TEXT("Spill flag set on delivery"), Snap.Deliveries[0].bSpillOccurred);
	TestTrue(TEXT("Clean fuel spill succeeds"), Station->CleanFuelSpill(Snap.SafetyIncidents[0].IncidentId, TEXT("Earl")));
	TestEqual(TEXT("No open safety incidents remain"), Station->GetOpenSafetyIncidentCount(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyGasDipstickAndLeakSensorTest,
	"EnterpriseCounty.Wave6.GasGarage.DipstickAndLeakSensors",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyGasDipstickAndLeakSensorTest::RunTest(const FString& Parameters)
{
	ACountyGasStationBuilding* Station = MakeTestStation();
	if (!TestNotNull(TEXT("Created station"), Station)) return false;

	TestTrue(TEXT("Inject variance"), Station->InjectTankVarianceForSimulation(ECountyFuelGrade::Mid89, 145.0f, 80.0f));
	const float Variance = Station->PerformDipstickReconciliation(ECountyFuelGrade::Mid89);
	TestEqual(TEXT("Dipstick measures exact variance"), Variance, 145.0f);
	TestTrue(TEXT("Leak and water alerts opened"), Station->GetOpenSafetyIncidentCount() >= 2);

	TestTrue(TEXT("Inspect and repair sensors clears fault"), Station->InspectTankLeakSensors(true));
	TestEqual(TEXT("Post-repair dipstick variance zero"), Station->PerformDipstickReconciliation(ECountyFuelGrade::Mid89), 0.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyGasDynamicRackAndEssentialReserveTest,
	"EnterpriseCounty.Wave6.GasGarage.DynamicRackAndNoMintReserve",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyGasDynamicRackAndEssentialReserveTest::RunTest(const FString& Parameters)
{
	ACountyGasStationBuilding* Station = MakeTestStation();
	if (!TestNotNull(TEXT("Created station"), Station)) return false;

	const int32 BaseRack = Station->GetTankWholesalePrice(ECountyFuelGrade::Regular87);
	Station->UpdateDynamicRackPrices(1.25f, 0.05f);
	TestTrue(TEXT("Rack price rises with demand"), Station->GetTankWholesalePrice(ECountyFuelGrade::Regular87) > BaseRack);

	// Drain tank down to reserve floor using an essential route session.
	Station->SetEssentialReservePolicy(true, 600.0f);
	const float StartL = Station->GetTankCurrentLiters(ECountyFuelGrade::Premium93);
	const float PublicAvail = Station->GetTankAvailablePublicLiters(ECountyFuelGrade::Premium93);
	TestEqual(TEXT("Public stock excludes 600L essential reserve"), PublicAvail, StartL - 600.0f);

	// Public customer drains exactly all public fuel — reserve remains untouched.
	TestTrue(TEXT("Public drain preauth"), Station->StartPumpPreauth(1, ECountyFuelGrade::Premium93, PublicAvail, 20000000, TEXT("PUB-1"), true, true, false));
	Station->TickPumpDispense(1, 20000.0f);
	int64 Settled = 0;
	int64 Refund = 0;
	TestTrue(TEXT("Settle public drain"), Station->StopAndSettlePump(1, Settled, Refund));
	TestEqual(TEXT("Exactly 600L reserve remains"), Station->GetTankCurrentLiters(ECountyFuelGrade::Premium93), 600.0f);

	// Zero-supply fallback: second public driver is refused (never mints fuel!).
	TestFalse(TEXT("Public driver refused at reserve floor"), Station->StartPumpPreauth(1, ECountyFuelGrade::Premium93, 20.0f, 10000, TEXT("PUB-2"), true, true, false));
	TestEqual(TEXT("Reserve not minted or altered"), Station->GetTankCurrentLiters(ECountyFuelGrade::Premium93), 600.0f);

	// Essential route MAY draw from the bounded reserve.
	TestTrue(TEXT("Essential route allowed into reserve"), Station->StartPumpPreauth(1, ECountyFuelGrade::Premium93, 100.0f, 50000, TEXT("AMB-1"), true, true, true));
	Station->TickPumpDispense(1, 500.0f);
	TestTrue(TEXT("Essential route settled"), Station->StopAndSettlePump(1, Settled, Refund));
	TestEqual(TEXT("Tank holds exactly 500L after essential draw"), Station->GetTankCurrentLiters(ECountyFuelGrade::Premium93), 500.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyGasPumpPreauthEscrowRefundTest,
	"EnterpriseCounty.Wave6.GasGarage.PumpPreauthEscrowAndRefund",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyGasPumpPreauthEscrowRefundTest::RunTest(const FString& Parameters)
{
	ACountyGasStationBuilding* Station = MakeTestStation();
	if (!TestNotNull(TEXT("Created station"), Station)) return false;

	const int32 Price = Station->GetTankRetailPrice(ECountyFuelGrade::Regular87);
	const float TankStart = Station->GetTankCurrentLiters(ECountyFuelGrade::Regular87);

	// Moving vehicle cannot fuel.
	TestFalse(TEXT("Refuse moving vehicle"), Station->StartPumpPreauth(1, ECountyFuelGrade::Regular87, 30.0f, 10000, TEXT("V-MOVE"), false, true, false));

	// Stationary vehicle preauths $100 for up to 50L, stops early after ~20L.
	TestTrue(TEXT("Start valid preauth"), Station->StartPumpPreauth(1, ECountyFuelGrade::Regular87, 50.0f, 10000, TEXT("V-OK"), true, true, false));
	const float Dispensed = Station->TickPumpDispense(1, 20.0f);
	TestTrue(TEXT("Dispensed partial fuel"), Dispensed > 10.0f && Dispensed < 25.0f);

	int64 Settled = 0;
	int64 Refund = 0;
	TestTrue(TEXT("Stop and settle early"), Station->StopAndSettlePump(1, Settled, Refund));
	TestEqual(TEXT("Escrow conserves exactly"), Settled + Refund, static_cast<int64>(10000));
	TestEqual(TEXT("Settled matches exact dispensed liters"), Settled, FMath::RoundToInt64(static_cast<double>(Dispensed) * Price));
	TestTrue(TEXT("Unused escrow refunded"), Refund > 0);
	TestTrue(TEXT("Unpumped reserved liters returned to tank"), FMath::IsNearlyEqual(Station->GetTankCurrentLiters(ECountyFuelGrade::Regular87), TankStart - Dispensed, 0.05f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyGasTwoPumpsLastFuelTest,
	"EnterpriseCounty.Wave6.GasGarage.TwoPumpsCompetingLastFuel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyGasTwoPumpsLastFuelTest::RunTest(const FString& Parameters)
{
	ACountyGasStationBuilding* Station = MakeTestStation();
	if (!TestNotNull(TEXT("Created station"), Station)) return false;

	Station->SetEssentialReservePolicy(false, 0.0f);
	const float AllRegular = Station->GetTankCurrentLiters(ECountyFuelGrade::Regular87);

	// Pump 1 atomically reserves all remaining fuel except 15L.
	TestTrue(TEXT("Pump 1 reserves bulk"), Station->StartPumpPreauth(1, ECountyFuelGrade::Regular87, AllRegular - 15.0f, 50000000, TEXT("TRK-1"), true, true, false));
	TestTrue(TEXT("Only 15L remains for pump 2"), FMath::IsNearlyEqual(Station->GetTankCurrentLiters(ECountyFuelGrade::Regular87), 15.0f, 0.01f));

	// Pump 2 requests 40L but is strictly capped at 15L — zero duplication!
	TestTrue(TEXT("Pump 2 gets capped remainder"), Station->StartPumpPreauth(2, ECountyFuelGrade::Regular87, 40.0f, 20000, TEXT("CAR-2"), true, true, false));
	TestTrue(TEXT("Tank at exactly 0L"), FMath::IsNearlyEqual(Station->GetTankCurrentLiters(ECountyFuelGrade::Regular87), 0.0f, 0.01f));

	Station->TickPumpDispense(1, 30000.0f);
	Station->TickPumpDispense(2, 500.0f);

	int64 S1 = 0, R1 = 0, S2 = 0, R2 = 0;
	TestTrue(TEXT("Pump 1 settle"), Station->StopAndSettlePump(1, S1, R1));
	TestTrue(TEXT("Pump 2 settle"), Station->StopAndSettlePump(2, S2, R2));

	const FCountyGasStationSnapshot Snap = Station->GetStationSnapshot();
	const FCountyFuelTankRecord& Reg = Snap.Tanks[0];
	TestTrue(TEXT("Dispensed liters reconcile with starting tank"), FMath::IsNearlyEqual(Reg.LifetimeDispensedLiters + Reg.CurrentLiters, AllRegular, 0.05f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyGasDriveOffAndCalibrationTest,
	"EnterpriseCounty.Wave6.GasGarage.DriveOffAndNozzleCalibration",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyGasDriveOffAndCalibrationTest::RunTest(const FString& Parameters)
{
	ACountyGasStationBuilding* Station = MakeTestStation();
	if (!TestNotNull(TEXT("Created station"), Station)) return false;

	TestTrue(TEXT("Start session"), Station->StartPumpPreauth(1, ECountyFuelGrade::Regular87, 50.0f, 1000, TEXT("GETAWAY-99"), true, true, false));
	Station->TickPumpDispense(1, 10.0f);
	TestTrue(TEXT("Trigger drive-off alert"), Station->TriggerDriveOffAlert(1));
	TestEqual(TEXT("Drive-off logged as safety incident"), Station->GetOpenSafetyIncidentCount(), 1);

	const FString ReportId = Station->FileDriveOffPoliceReport(1, TEXT("Earl"));
	TestFalse(TEXT("Police report id created"), ReportId.IsEmpty());
	TestEqual(TEXT("Drive-off resolved by report"), Station->GetOpenSafetyIncidentCount(), 0);

	TestTrue(TEXT("Calibrate nozzle"), Station->CalibratePumpNozzle(1));
	TestTrue(TEXT("Service nozzle"), Station->ServicePumpNozzle(1));
	const FCountyGasStationSnapshot Snap = Station->GetStationSnapshot();
	TestEqual(TEXT("Nozzle wear reset to 0"), Snap.Pumps[0].NozzleWear, 0.0f);
	TestEqual(TEXT("Calibration drift reset to 0"), Snap.Pumps[0].CalibrationDriftPercent, 0.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyGasEVChargingSessionTest,
	"EnterpriseCounty.Wave6.GasGarage.EVChargingAndGridLoad",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyGasEVChargingSessionTest::RunTest(const FString& Parameters)
{
	ACountyGasStationBuilding* Station = MakeTestStation();
	if (!TestNotNull(TEXT("Created station"), Station)) return false;

	TestTrue(TEXT("Install EV stall 1"), Station->ExpandAddEVCharger(150.0f));
	TestTrue(TEXT("Install EV stall 2"), Station->ExpandAddEVCharger(150.0f));
	TestTrue(TEXT("Install EV stall 3"), Station->ExpandAddEVCharger(200.0f));

	TestTrue(TEXT("Start EV stall 1"), Station->StartEVChargeSession(1, 40.0f, 5000, TEXT("EV-A")));
	TestTrue(TEXT("Start EV stall 2"), Station->StartEVChargeSession(2, 40.0f, 5000, TEXT("EV-B")));
	TestTrue(TEXT("Start EV stall 3 load-shares within grid cap"), Station->StartEVChargeSession(3, 40.0f, 5000, TEXT("EV-C")));
	TestTrue(TEXT("Site load respects grid cap"), Station->GetTotalSiteLoadKW() <= 450.01f);

	Station->TickEVChargeSession(1, 1200.0f);
	int64 Settled = 0, Refund = 0;
	TestTrue(TEXT("Settle EV stall 1"), Station->StopAndSettleEVCharge(1, Settled, Refund));
	TestTrue(TEXT("EV revenue > 0"), Settled > 0);
	TestEqual(TEXT("EV escrow strictly conserved"), Settled + Refund, static_cast<int64>(5000));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyGasCarWashAndStoreTest,
	"EnterpriseCounty.Wave6.GasGarage.CarWashAndConvenienceStore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyGasCarWashAndStoreTest::RunTest(const FString& Parameters)
{
	ACountyGasStationBuilding* Station = MakeTestStation();
	if (!TestNotNull(TEXT("Created station"), Station)) return false;

	// Store purchase, restock, air/vac & propane.
	const int32 SnacksStart = Station->GetStoreItemStock(ECountyConvenienceItem::Snacks);
	int64 Rev = 0;
	TestTrue(TEXT("Sell 4 snacks"), Station->PurchaseConvenienceItems(ECountyConvenienceItem::Snacks, 4, Rev));
	TestEqual(TEXT("Snack stock reduced"), Station->GetStoreItemStock(ECountyConvenienceItem::Snacks), SnacksStart - 4);
	TestTrue(TEXT("Restock snacks"), Station->RestockConvenienceItem(ECountyConvenienceItem::Snacks, 10));
	TestTrue(TEXT("Use air/vac"), Station->UseAirVacStation(Rev));
	TestTrue(TEXT("Exchange propane"), Station->ExchangePropaneTank(Rev));

	// Car wash install, upgrade, cycle, chemical consumption & water recycling.
	TestFalse(TEXT("Car wash fails before install"), Station->StartCarWashCycle(ECountyCarWashTier::Basic, TEXT("CAR-0")));
	TestTrue(TEXT("Install basic car wash"), Station->InstallOrUpgradeCarWash(ECountyCarWashTier::Basic));
	TestTrue(TEXT("Upgrade to ceramic car wash"), Station->InstallOrUpgradeCarWash(ECountyCarWashTier::Ceramic));

	const float WaterBefore = Station->GetCarWashRecord().WaterTankLiters;
	const float SoapBefore = Station->GetCarWashRecord().SoapLiters;
	const float CeramicBefore = Station->GetCarWashRecord().CeramicSealantLiters;

	TestTrue(TEXT("Start ceramic wash"), Station->StartCarWashCycle(ECountyCarWashTier::Ceramic, TEXT("CAR-LUX")));
	TestTrue(TEXT("Water consumed net of recycling"), Station->GetCarWashRecord().WaterTankLiters < WaterBefore);
	TestTrue(TEXT("Water recycled > 0"), Station->GetCarWashRecord().LifetimeWaterRecycledLiters > 0.0f);
	TestTrue(TEXT("Soap consumed"), Station->GetCarWashRecord().SoapLiters < SoapBefore);
	TestTrue(TEXT("Ceramic sealant consumed"), Station->GetCarWashRecord().CeramicSealantLiters < CeramicBefore);

	// Advance wash through completion.
	TestTrue(TEXT("Complete wash cycle"), Station->TickCarWash(120.0f));
	TestEqual(TEXT("Lifetime washes incremented"), Station->GetCarWashRecord().LifetimeWashes, 1);
	TestTrue(TEXT("Refill water & chemicals"), Station->RefillCarWashWaterAndChemicals());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyGasExpansionCapsAndStaffTest,
	"EnterpriseCounty.Wave6.GasGarage.StationExpansionCapsAndStaff",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyGasExpansionCapsAndStaffTest::RunTest(const FString& Parameters)
{
	ACountyGasStationBuilding* Station = MakeTestStation();
	if (!TestNotNull(TEXT("Created station"), Station)) return false;

	for (int32 i = ACountyGasStationBuilding::MinFuelPumps; i < ACountyGasStationBuilding::MaxFuelPumps; ++i)
	{
		TestTrue(TEXT("Expand fuel pump"), Station->ExpandAddFuelPump());
	}
	TestEqual(TEXT("Reached max fuel pumps"), Station->GetPumpCount(), ACountyGasStationBuilding::MaxFuelPumps);
	TestFalse(TEXT("Refuse pump beyond cap"), Station->ExpandAddFuelPump());

	for (int32 i = 0; i < ACountyGasStationBuilding::MaxEVChargers; ++i)
	{
		TestTrue(TEXT("Expand EV charger"), Station->ExpandAddEVCharger(150.0f));
	}
	TestEqual(TEXT("Reached max EV chargers"), Station->GetEVChargerCount(), ACountyGasStationBuilding::MaxEVChargers);
	TestFalse(TEXT("Refuse EV beyond cap"), Station->ExpandAddEVCharger(150.0f));

	const FString HireId = Station->HireStaff(TEXT("Tessa"), ECountyGasStaffRole::CarWashTech, 0, 2000);
	TestFalse(TEXT("Hired staff id valid"), HireId.IsEmpty());
	const int64 Payroll = Station->ProcessPayrollShift(8.0f);
	TestTrue(TEXT("Payroll > 0"), Payroll > 0);
	TestTrue(TEXT("Fire staff"), Station->FireStaff(HireId));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyGasSnapshotRoundTripTest,
	"EnterpriseCounty.Wave6.GasGarage.StationSnapshotRoundTrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyGasSnapshotRoundTripTest::RunTest(const FString& Parameters)
{
	ACountyGasStationBuilding* Source = MakeTestStation();
	if (!TestNotNull(TEXT("Created source station"), Source)) return false;

	Source->ExpandAddFuelPump();
	Source->ExpandAddEVCharger(200.0f);
	Source->InstallOrUpgradeCarWash(ECountyCarWashTier::Deluxe);
	Source->SetFuelRetailPrice(ECountyFuelGrade::Diesel, 149);
	Source->AdvanceDay();

	const FCountyGasStationSnapshot Snap = Source->GetStationSnapshot();

	ACountyGasStationBuilding* Restored = NewObject<ACountyGasStationBuilding>();
	TestTrue(TEXT("Apply snapshot succeeds"), Restored->ApplyStationSnapshot(Snap));
	TestEqual(TEXT("Pump count preserved"), Restored->GetPumpCount(), Source->GetPumpCount());
	TestEqual(TEXT("EV count preserved"), Restored->GetEVChargerCount(), Source->GetEVChargerCount());
	TestEqual(TEXT("Day preserved"), Restored->GetCurrentDay(), Source->GetCurrentDay());
	TestEqual(TEXT("Diesel price preserved"), Restored->GetTankRetailPrice(ECountyFuelGrade::Diesel), 149);
	TestEqual(TEXT("Car wash tier preserved"), static_cast<uint8>(Restored->GetCarWashRecord().MaxUnlockedTier), static_cast<uint8>(ECountyCarWashTier::Deluxe));
	return true;
}

// ============================================================================
// Auto Service Garage Tests
// ============================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyGarageJobCatalog20TypesTest,
	"EnterpriseCounty.Wave6.GasGarage.RepairJobCatalogAll20Types",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyGarageJobCatalog20TypesTest::RunTest(const FString& Parameters)
{
	const TArray<FCountyRepairJobSpec> Specs = ACountyAutoGarageBuilding::GetAllRepairJobSpecs();
	TestEqual(TEXT("Exactly 20 repair job types"), Specs.Num(), 20);

	TSet<FString> Names;
	for (const FCountyRepairJobSpec& Spec : Specs)
	{
		TestFalse(TEXT("DisplayName non-empty"), Spec.DisplayName.IsEmpty());
		TestTrue(TEXT("Labor hours positive"), Spec.BaseLaborHours > 0.0f);
		TestTrue(TEXT("Parts cost positive"), Spec.BasePartsCostCents > 0);
		Names.Add(Spec.DisplayName);

		ECountyRepairJobType Parsed = ECountyRepairJobType::OilChange;
		TestTrue(FString::Printf(TEXT("Parse %s"), *Spec.DisplayName), ACountyAutoGarageBuilding::ParseRepairJobType(Spec.DisplayName, Parsed));
		TestEqual(TEXT("Round-trip enum match"), static_cast<uint8>(Parsed), static_cast<uint8>(Spec.JobType));
	}
	TestEqual(TEXT("All 20 display names unique"), Names.Num(), 20);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyGarageFullPipelineTest,
	"EnterpriseCounty.Wave6.GasGarage.GarageFullPipelineObdToInvoice",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyGarageFullPipelineTest::RunTest(const FString& Parameters)
{
	ACountyAutoGarageBuilding* Garage = MakeTestGarage();
	if (!TestNotNull(TEXT("Created garage"), Garage)) return false;

	Garage->InstallDiagnosticBay();
	const FString OrderId = Garage->CreateRepairOrder(
		TEXT("VEH-77"), TEXT("2022 County Hauler"), TEXT("Nolan Price"),
		ECountyRepairJobType::BrakePads, 300000,
		true, ECountyRepairJobType::Rotors);
	TestFalse(TEXT("Repair order created"), OrderId.IsEmpty());

	TestTrue(TEXT("OBD diagnostic scan succeeds"), Garage->RunObdDiagnosticScan(OrderId, true));
	FCountyRepairOrderRecord Order;
	TestTrue(TEXT("Fetch order"), Garage->GetRepairOrder(OrderId, Order));
	TestTrue(TEXT("Hidden fault discovered"), Order.bHiddenFaultDiscovered);
	TestEqual(TEXT("Stage EstimateReady"), static_cast<uint8>(Order.Stage), static_cast<uint8>(ECountyRepairOrderStage::EstimateReady));
	TestEqual(TEXT("Hidden rotor job added"), Order.AdditionalJobs.Num(), 1);

	TestTrue(TEXT("Estimate approved"), Garage->PresentEstimateForApproval(OrderId, 0.2f, 0, false));
	TestTrue(TEXT("Parts reserved in stock"), Garage->ReserveOrOrderParts(OrderId, false, 0.0f, true));
	TestTrue(TEXT("Assign to bay"), Garage->AssignOrderToBay(OrderId));

	// Wrench through required labor hours.
	Garage->PerformWrenchingStep(OrderId, 10.0f);
	Garage->GetRepairOrder(OrderId, Order);
	TestEqual(TEXT("Stage QualityRoadTest"), static_cast<uint8>(Order.Stage), static_cast<uint8>(ECountyRepairOrderStage::QualityRoadTest));

	TestTrue(TEXT("Road test passed"), Garage->RunQualityRoadTest(OrderId, true));
	// BrakePads is warranty-eligible so pipeline routes to WarrantyFiling.
	const FString ClaimId = Garage->FileDealershipWarrantyClaim(OrderId, TEXT("DWT-9001"));
	TestFalse(TEXT("Warranty claim filed"), ClaimId.IsEmpty());
	TestTrue(TEXT("Warranty approved 100%"), Garage->ResolveWarrantyClaim(ClaimId, true, 1.0f, TEXT("OEM pad bulletin")));

	int64 Invoice = 0;
	TestTrue(TEXT("Final invoice settled"), Garage->SettleFinalInvoice(OrderId, Invoice));
	TestTrue(TEXT("Invoice > 0"), Invoice > 0);
	Garage->GetRepairOrder(OrderId, Order);
	TestTrue(TEXT("Warranty payout credited against customer owed"), Order.PaidCents < Order.FinalInvoiceCents);

	TestTrue(TEXT("Release vehicle pickup"), Garage->ReleaseVehiclePickup(OrderId));
	Garage->GetRepairOrder(OrderId, Order);
	TestEqual(TEXT("Final stage PickedUp"), static_cast<uint8>(Order.Stage), static_cast<uint8>(ECountyRepairOrderStage::PickedUp));
	TestEqual(TEXT("Total jobs completed = 1"), Garage->GetTotalJobsCompleted(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyGarageCharmNegotiationAndBackorderTest,
	"EnterpriseCounty.Wave6.GasGarage.CharmNegotiationAndBackorder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyGarageCharmNegotiationAndBackorderTest::RunTest(const FString& Parameters)
{
	ACountyAutoGarageBuilding* Garage = MakeTestGarage();
	if (!TestNotNull(TEXT("Created garage"), Garage)) return false;

	const FString OrderId = Garage->CreateRepairOrder(
		TEXT("VEH-MOD"), TEXT("2020 Sierra LX"), TEXT("Mina Cho"),
		ECountyRepairJobType::Alternator, 70000, false);
	Garage->RunObdDiagnosticScan(OrderId);

	const FCountyGarageEstimateBreakdown LowCharm = Garage->BuildRepairEstimate(OrderId, 0.0f);
	const FCountyGarageEstimateBreakdown HighCharm = Garage->BuildRepairEstimate(OrderId, 0.55f);
	TestTrue(TEXT("High charm boosts approval probability"), HighCharm.ApprovalProbability > LowCharm.ApprovalProbability);

	// Tight budget passes with high Charm/Rhetoric modifier.
	TestTrue(TEXT("Charm negotiation wins customer approval"), Garage->PresentEstimateForApproval(OrderId, 0.65f, 0, false));

	// Backordered parts stall order in WaitingParts until ETA elapses.
	TestTrue(TEXT("Order backordered parts"), Garage->ReserveOrOrderParts(OrderId, true, 12.0f, true));
	FCountyRepairOrderRecord Order;
	Garage->GetRepairOrder(OrderId, Order);
	TestEqual(TEXT("Order waiting on backorder"), static_cast<uint8>(Order.Stage), static_cast<uint8>(ECountyRepairOrderStage::WaitingParts));

	TestEqual(TEXT("Half ETA not delivered yet"), Garage->AdvancePartDeliveries(6.0f), 0);
	TestEqual(TEXT("Remaining ETA delivers part"), Garage->AdvancePartDeliveries(6.0f), 1);
	Garage->GetRepairOrder(OrderId, Order);
	TestEqual(TEXT("Order automatically advances to Wrenching"), static_cast<uint8>(Order.Stage), static_cast<uint8>(ECountyRepairOrderStage::Wrenching));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyGarageTowQueueAndExpansionTest,
	"EnterpriseCounty.Wave6.GasGarage.TowQueueAndExpansionCaps",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyGarageTowQueueAndExpansionTest::RunTest(const FString& Parameters)
{
	ACountyAutoGarageBuilding* Garage = MakeTestGarage();
	if (!TestNotNull(TEXT("Created garage"), Garage)) return false;

	const FString TowId = Garage->EnqueueTowInRequest(
		TEXT("VEH-STRAND"), TEXT("2018 County Van"), TEXT("Roy Alvarez"),
		ECountyTowPriority::RoadsideStranded, ECountyRepairJobType::Radiator,
		TEXT("Steam from hood on Route 9"), 14.0f, 250000);
	TestFalse(TEXT("Tow request queued"), TowId.IsEmpty());
	TestEqual(TEXT("Pending tow count = 1"), Garage->GetPendingTowCount(), 1);

	const FString OrderId = Garage->AcceptTowInToOrder(TowId);
	TestFalse(TEXT("Tow accepted into repair order"), OrderId.IsEmpty());
	TestEqual(TEXT("Pending tow count = 0"), Garage->GetPendingTowCount(), 0);

	// Modular lift cap 2..6.
	for (int32 i = ACountyAutoGarageBuilding::MinServiceLifts; i < ACountyAutoGarageBuilding::MaxServiceLifts; ++i)
	{
		TestTrue(TEXT("Add lift bay"), Garage->ExpandAddServiceBay(i % 2 == 0));
	}
	TestEqual(TEXT("Max lifts reached"), Garage->GetServiceLiftCount(), ACountyAutoGarageBuilding::MaxServiceLifts);
	TestFalse(TEXT("Refuse lift beyond max"), Garage->ExpandAddServiceBay(false));

	// Specialty bays & lounge upgrades.
	TestTrue(TEXT("Install diagnostic bay"), Garage->InstallDiagnosticBay());
	TestFalse(TEXT("Duplicate diagnostic bay refused"), Garage->InstallDiagnosticBay());
	TestTrue(TEXT("Install paint booth"), Garage->InstallPaintBooth());
	TestTrue(TEXT("Install alignment rack"), Garage->InstallAlignmentRack());
	TestTrue(TEXT("Install tire balancer"), Garage->InstallTireBalancer());
	TestTrue(TEXT("Upgrade lounge T2"), Garage->UpgradeWaitingLounge());
	TestTrue(TEXT("Upgrade lounge T3"), Garage->UpgradeWaitingLounge());
	TestFalse(TEXT("Refuse lounge T4"), Garage->UpgradeWaitingLounge());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyGarageSnapshotRoundTripTest,
	"EnterpriseCounty.Wave6.GasGarage.GarageSnapshotRoundTrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyGarageSnapshotRoundTripTest::RunTest(const FString& Parameters)
{
	ACountyAutoGarageBuilding* Source = MakeTestGarage();
	if (!TestNotNull(TEXT("Created source garage"), Source)) return false;

	Source->ExpandAddServiceBay(true);
	Source->InstallPaintBooth();
	Source->SetShopLaborRate(14500);
	Source->UpgradeWaitingLounge();
	Source->AdvanceDay();

	const FCountyAutoGarageSnapshot Snap = Source->GetGarageSnapshot();

	ACountyAutoGarageBuilding* Restored = NewObject<ACountyAutoGarageBuilding>();
	TestTrue(TEXT("Apply garage snapshot"), Restored->ApplyGarageSnapshot(Snap));
	TestEqual(TEXT("Lift count preserved"), Restored->GetServiceLiftCount(), Source->GetServiceLiftCount());
	TestTrue(TEXT("Paint booth preserved"), Restored->HasSpecialtyBay(ECountyGarageBayType::PaintBooth));
	TestEqual(TEXT("Lounge tier preserved"), Restored->GetLoungeRecord().TierLevel, 2);
	TestEqual(TEXT("Open orders preserved"), Restored->GetOpenRepairOrderCount(), Source->GetOpenRepairOrderCount());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
