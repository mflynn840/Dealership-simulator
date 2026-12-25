// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#if WITH_DEV_AUTOMATION_TESTS

#include "County/CountyVehicleRealismComponent.h"
#include "County/CountyVehicleCustomizationAndTuning.h"
#include "County/CountyCargoAndTowingComponent.h"
#include "County/CountyVehicleHUDModel.h"

#include "Misc/AutomationTest.h"
#include "Math/UnrealMathUtility.h"

namespace CountyVehWave6Tests
{
	static void InitFreshSim(FCountyVehRealismConfig& OutConfig, FCountyVehRealismState& OutState)
	{
		OutConfig = FCountyVehRealismConfig();
		OutState = FCountyVehRealismState();
		OutState.FuelLiters = OutConfig.FuelCapacityLiters;
		OutState.LoadedFuelGrade = OutConfig.RequiredFuelGrade;
		OutState.AverageConsumptionLPer100Km = OutConfig.BaseCombinedLitersPer100Km;
		OutState.OilLevelLiters = OutConfig.OilCapacityLiters;
		OutState.OilViscosityScore = 1.0f;
		OutState.CoolantLevelLiters = OutConfig.CoolantCapacityLiters;
		OutState.EngineTempC = 88.0f;
		OutState.OilTempC = 92.0f;
		OutState.EngineHealthPercent = 100.0f;
		OutState.BatteryChargeFraction = 1.0f;
		OutState.BatteryVoltage = 12.68f;
		OutState.AlternatorHealth = 1.0f;
		OutState.EngineState = ECountyVehRealismEngineState::Running;
		OutState.Controls.bParkingBrakeEngaged = false;
		OutState.Controls.bSeatbeltFastened = true;

		OutState.Wheels.SetNum(4);
		for (int32 Idx = 0; Idx < 4; ++Idx)
		{
			OutState.Wheels[Idx].Corner = static_cast<ECountyVehRealismWheelIndex>(Idx);
			OutState.Wheels[Idx].TreadDepthMm = OutConfig.NewTreadDepthMm;
			OutState.Wheels[Idx].TirePressurePsi = (Idx < 2) ? OutConfig.TargetFrontTirePsi : OutConfig.TargetRearTirePsi;
			OutState.Wheels[Idx].BrakePadThicknessMm = OutConfig.NewBrakePadMm;
			OutState.Wheels[Idx].Condition = ECountyVehRealismTireCondition::Healthy;
		}
		OutState.DamageZones.SetNum(9);
		for (int32 Idx = 0; Idx < 9; ++Idx)
		{
			OutState.DamageZones[Idx].Zone = static_cast<ECountyVehRealismDamageZone>(Idx);
			OutState.DamageZones[Idx].IntegrityPercent = 100.0f;
		}
	}
} // namespace CountyVehWave6Tests

// 1. Fuel consumption scaling: idle vs cruise vs heavy cargo load vs uphill grade vs low tire PSI vs EV regen
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyVehFuelConsumptionVsLoadTest,
	"EnterpriseCounty.Wave6.Vehicles.FuelConsumptionVsLoad",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyVehFuelConsumptionVsLoadTest::RunTest(const FString& Parameters)
{
	FCountyVehRealismConfig Cfg;
	FCountyVehRealismState IdleState, LightState, HeavyState, HillState, FlatPsiState;
	CountyVehWave6Tests::InitFreshSim(Cfg, IdleState);
	CountyVehWave6Tests::InitFreshSim(Cfg, LightState);
	CountyVehWave6Tests::InitFreshSim(Cfg, HeavyState);
	CountyVehWave6Tests::InitFreshSim(Cfg, HillState);
	CountyVehWave6Tests::InitFreshSim(Cfg, FlatPsiState);

	FCountyVehicleSimInput IdleIn;
	IdleIn.bIgnitionOn = true;
	IdleIn.SpeedKmh = 0.0f;
	IdleIn.EngineRpm = 800.0f;

	FCountyVehicleSimInput LightIn;
	LightIn.bIgnitionOn = true;
	LightIn.SpeedKmh = 90.0f;
	LightIn.EngineRpm = 2400.0f;
	LightIn.ThrottleInput = 0.35f;
	LightIn.CurrentGear = 5;

	FCountyVehicleSimInput HeavyIn = LightIn;
	HeavyIn.AdditionalLoadMassKg = 1400.0f;

	FCountyVehicleSimInput HillIn = HeavyIn;
	HillIn.RoadGradePercent = 9.0f;

	for (FCountyVehRealismWheelState& Wheel : FlatPsiState.Wheels)
	{
		Wheel.TirePressurePsi = 18.0f;
	}

	for (int32 Step = 0; Step < 120; ++Step)
	{
		UCountyVehicleRealismComponent::SimulateStep(Cfg, IdleState, 0.5f, IdleIn);
		UCountyVehicleRealismComponent::SimulateStep(Cfg, LightState, 0.5f, LightIn);
		UCountyVehicleRealismComponent::SimulateStep(Cfg, HeavyState, 0.5f, HeavyIn);
		UCountyVehicleRealismComponent::SimulateStep(Cfg, HillState, 0.5f, HillIn);
		UCountyVehicleRealismComponent::SimulateStep(Cfg, FlatPsiState, 0.5f, LightIn);
	}

	const float IdleUsed = Cfg.FuelCapacityLiters - IdleState.FuelLiters;
	const float LightUsed = Cfg.FuelCapacityLiters - LightState.FuelLiters;
	const float HeavyUsed = Cfg.FuelCapacityLiters - HeavyState.FuelLiters;
	const float HillUsed = Cfg.FuelCapacityLiters - HillState.FuelLiters;
	const float FlatPsiUsed = Cfg.FuelCapacityLiters - FlatPsiState.FuelLiters;

	TestTrue(TEXT("Idle uses measurable positive fuel"), IdleUsed > 0.005f);
	TestTrue(TEXT("Cruise uses more fuel than idle"), LightUsed > IdleUsed);
	TestTrue(TEXT("Heavy load uses more fuel than unloaded cruise"), HeavyUsed > LightUsed * 1.35f);
	TestTrue(TEXT("Uphill grade raises fuel consumption significantly"), HillUsed > HeavyUsed * 1.50f);
	TestTrue(TEXT("Underinflated tires increase fuel burn"), FlatPsiUsed > LightUsed);

	// Octane mismatch vs misfuel compatibility
	float KnockLowOct = 0.0f;
	const float CompatLowOct = UCountyVehicleRealismComponent::ComputeFuelGradeCompatibility(
		ECountyVehRealismFuelGrade::Octane93, ECountyVehRealismFuelGrade::Octane87, KnockLowOct);
	TestTrue(TEXT("87 in 93 tank produces knock penalty"), KnockLowOct > 0.05f && CompatLowOct < 1.0f);

	float KnockMisfuel = 0.0f;
	const float CompatMisfuel = UCountyVehicleRealismComponent::ComputeFuelGradeCompatibility(
		ECountyVehRealismFuelGrade::Octane87, ECountyVehRealismFuelGrade::Diesel, KnockMisfuel);
	TestTrue(TEXT("Diesel in gasoline engine is catastrophic misfuel"), KnockMisfuel > 0.6f && CompatMisfuel < 0.35f);

	// EV regenerative braking energy recovery
	FCountyVehRealismConfig EvCfg;
	FCountyVehRealismState EvState;
	CountyVehWave6Tests::InitFreshSim(EvCfg, EvState);
	EvCfg.RequiredFuelGrade = ECountyVehRealismFuelGrade::ElectricKWh;
	EvCfg.FuelCapacityLiters = 82.0f;
	EvState.LoadedFuelGrade = ECountyVehRealismFuelGrade::ElectricKWh;
	EvState.FuelLiters = 50.0f;
	FCountyVehicleSimInput RegenIn;
	RegenIn.bIgnitionOn = true;
	RegenIn.SpeedKmh = 95.0f;
	RegenIn.BrakeInput = 0.85f;
	RegenIn.RoadGradePercent = -7.0f;
	RegenIn.bIsCoastingRegen = true;
	for (int32 Step = 0; Step < 60; ++Step)
	{
		UCountyVehicleRealismComponent::SimulateStep(EvCfg, EvState, 0.5f, RegenIn);
	}
	TestTrue(TEXT("EV downhill regenerative braking recovers battery charge"), EvState.FuelLiters > 50.0f);
	return true;
}

// 2. Overheating, thermostat opening, radiator fan kick-in, coolant leak & head-gasket damage
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyVehOverheatingAndLeakTest,
	"EnterpriseCounty.Wave6.Vehicles.OverheatingAndCoolantLeak",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyVehOverheatingAndLeakTest::RunTest(const FString& Parameters)
{
	FCountyVehRealismConfig Cfg;
	FCountyVehRealismState State;
	CountyVehWave6Tests::InitFreshSim(Cfg, State);
	State.EngineTempC = 22.0f;
	State.RadiatorLeakLitersPerMin = 2.4f;

	FCountyVehicleSimInput HardIn;
	HardIn.bIgnitionOn = true;
	HardIn.SpeedKmh = 35.0f;
	HardIn.EngineRpm = 5400.0f;
	HardIn.ThrottleInput = 0.92f;
	HardIn.RoadGradePercent = 10.0f;
	HardIn.AmbientTempC = 32.0f;
	HardIn.CurrentGear = 2;

	bool bSawThermostatOpen = false;
	bool bSawFanActivate = false;
	bool bSawOverheatWarning = false;

	for (int32 Step = 0; Step < 280; ++Step)
	{
		UCountyVehicleRealismComponent::SimulateStep(Cfg, State, 0.5f, HardIn);
		if (State.ThermostatOpenFraction > 0.5f) bSawThermostatOpen = true;
		if (State.bRadiatorFanActive) bSawFanActivate = true;
		if (State.ActiveWarnings.Contains(ECountyVehRealismWarning::HighTemp)) bSawOverheatWarning = true;
	}

	TestTrue(TEXT("Thermostat opened during warmup"), bSawThermostatOpen);
	TestTrue(TEXT("Radiator electric fan activated under heat"), bSawFanActivate);
	TestTrue(TEXT("Radiator leak drained coolant significantly"), State.CoolantLevelLiters < Cfg.CoolantCapacityLiters * 0.25f);
	TestTrue(TEXT("HighTemp warning lamp illuminated"), bSawOverheatWarning);
	TestTrue(TEXT("Sustained overheating caused engine health damage"), State.EngineHealthPercent < 90.0f);
	return true;
}

// 3. Tire puncture/blowout, hydroplaning wet grip vs tread depth, and brake fade curve
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyVehTireGripAndBrakeFadeTest,
	"EnterpriseCounty.Wave6.Vehicles.TirePunctureGripAndBrakeFade",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyVehTireGripAndBrakeFadeTest::RunTest(const FString& Parameters)
{
	FCountyVehRealismConfig Cfg;
	FCountyVehRealismState State;
	CountyVehWave6Tests::InitFreshSim(Cfg, State);

	FCountyVehRealismWheelState NewWheel = State.Wheels[0];
	FCountyVehRealismWheelState BaldWheel = State.Wheels[0];
	BaldWheel.TreadDepthMm = 0.7f;

	const float NewWetGrip = UCountyVehicleRealismComponent::ComputeTireGripMultiplier(
		Cfg, NewWheel, ECountyVehRealismSurfaceType::Wet, 1.0f);
	const float BaldWetGrip = UCountyVehicleRealismComponent::ComputeTireGripMultiplier(
		Cfg, BaldWheel, ECountyVehRealismSurfaceType::Wet, 1.0f);
	const float NewSnowGrip = UCountyVehicleRealismComponent::ComputeTireGripMultiplier(
		Cfg, NewWheel, ECountyVehRealismSurfaceType::Snow, 1.0f);

	TestTrue(TEXT("Worn tire hydroplanes sharply compared to new tire on wet road"), BaldWetGrip < NewWetGrip * 0.65f);
	TestTrue(TEXT("Snow grip is lower than wet grip"), NewSnowGrip < NewWetGrip);

	// Slow leak -> blowout & TPMS warning
	State.Wheels[1].Condition = ECountyVehRealismTireCondition::Puncture;
	State.Wheels[1].LeakRatePsiPerMin = 12.0f;

	FCountyVehicleSimInput BrakeIn;
	BrakeIn.bIgnitionOn = true;
	BrakeIn.SpeedKmh = 135.0f;
	BrakeIn.BrakeInput = 0.95f;
	BrakeIn.CurrentGear = 4;

	for (int32 Step = 0; Step < 220; ++Step)
	{
		UCountyVehicleRealismComponent::SimulateStep(Cfg, State, 1.0f, BrakeIn);
	}

	TestEqual(TEXT("Punctured tire leaked down to blowout"), State.Wheels[1].Condition, ECountyVehRealismTireCondition::Blowout);
	TestTrue(TEXT("TPMS warning active after tire failure"), State.ActiveWarnings.Contains(ECountyVehRealismWarning::TPMS));
	TestTrue(TEXT("Sustained hard braking heated rotors above fade onset"), State.Wheels[0].BrakeTempC > Cfg.BrakeFadeStartTempC);
	TestTrue(TEXT("Brake fade factor reduced stopping power"), State.Wheels[0].BrakeFadeFactor < 0.85f);
	return true;
}

// 4. Body damage zone routing, radiator knock-on leak, integer-cents repair quotes, and controls
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyVehDamageZonesAndControlsTest,
	"EnterpriseCounty.Wave6.Vehicles.BodyDamageZonesAndLights",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyVehDamageZonesAndControlsTest::RunTest(const FString& Parameters)
{
	FCountyVehRealismConfig Cfg;
	FCountyVehRealismState State;
	CountyVehWave6Tests::InitFreshSim(Cfg, State);

	const ECountyVehRealismDamageZone FrontZone = UCountyVehicleRealismComponent::ApplyCollisionImpulseToState(
		Cfg, State, 20000.0f, FVector(1.0f, 0.0f, 0.0f), 65.0f);
	TestTrue(TEXT("Frontal impact hits Hood or FrontBumper"),
		FrontZone == ECountyVehRealismDamageZone::FrontBumper || FrontZone == ECountyVehRealismDamageZone::Hood);
	TestTrue(TEXT("Severe frontal impact causes radiator leak"), State.RadiatorLeakLitersPerMin > 0.0f);

	const ECountyVehRealismDamageZone RearZone = UCountyVehicleRealismComponent::ApplyCollisionImpulseToState(
		Cfg, State, 9500.0f, FVector(-1.0f, 0.0f, 0.0f), 20.0f);
	TestEqual(TEXT("Rear impact routes to RearBumper"), RearZone, ECountyVehRealismDamageZone::RearBumper);

	const ECountyVehRealismDamageZone BottomZone = UCountyVehicleRealismComponent::ApplyCollisionImpulseToState(
		Cfg, State, 8500.0f, FVector(0.0f, 0.2f, -1.0f), 30.0f);
	TestEqual(TEXT("Bottom impact routes to Undercarriage"), BottomZone, ECountyVehRealismDamageZone::Undercarriage);
	TestTrue(TEXT("Undercarriage impact induces oil leak"), State.OilLeakLitersPerMin > 0.0f);

	const FCountyVehRealismRepairQuote Quote = UCountyVehicleRealismComponent::ComputeRepairQuote(Cfg, State);
	TestTrue(TEXT("Repair quote contains line items"), Quote.LineItems.Num() >= 3);
	TestEqual(TEXT("Total equals subtotal plus tax"), Quote.TotalCents, Quote.SubtotalCents + Quote.TaxCents);

	// Auto headlights, wipers, cruise disengage on brake
	State.Controls.HeadlightMode = ECountyVehRealismHeadlightMode::Auto;
	State.Controls.WiperMode = ECountyVehRealismWiperMode::Auto;
	State.Controls.CruiseState = ECountyVehRealismCruiseState::Active;
	State.Controls.CruiseTargetSpeedKmh = 95.0f;
	State.Controls.TurnSignal = ECountyVehRealismTurnSignal::Left;
	State.Controls.bSeatbeltFastened = false;

	FCountyVehicleSimInput RainNightIn;
	RainNightIn.bIgnitionOn = true;
	RainNightIn.SpeedKmh = 80.0f;
	RainNightIn.AmbientLightNormalized = 0.15f;
	RainNightIn.RainIntensity = 0.85f;
	RainNightIn.BrakeInput = 0.25f;
	RainNightIn.CurrentGear = 4;

	UCountyVehicleRealismComponent::SimulateStep(Cfg, State, 0.2f, RainNightIn);
	TestTrue(TEXT("Auto headlights switch on low beams at night"), State.Controls.bLowBeamOn);
	TestEqual(TEXT("Auto wipers ramp to high in heavy rain"), State.Controls.WiperEffectiveSpeed, 3);
	TestEqual(TEXT("Brake input cancels cruise to Standby"), State.Controls.CruiseState, ECountyVehRealismCruiseState::Standby);
	TestTrue(TEXT("Seatbelt chime active when moving unbuckled"), State.Controls.bSeatbeltChimeActive);
	return true;
}

// 5. Battery drain, starter cranking voltage dip, and alternator charging
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyVehBatteryAndStarterTest,
	"EnterpriseCounty.Wave6.Vehicles.BatteryStarterAndAlternator",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyVehBatteryAndStarterTest::RunTest(const FString& Parameters)
{
	FCountyVehRealismConfig Cfg;
	FCountyVehRealismState State;
	CountyVehWave6Tests::InitFreshSim(Cfg, State);
	State.EngineState = ECountyVehRealismEngineState::Stopped;
	State.BatteryChargeFraction = 0.85f;

	FCountyVehicleSimInput CrankIn;
	CrankIn.bIgnitionOn = true;
	CrankIn.bStarterPressed = true;
	CrankIn.AmbientTempC = 20.0f;

	UCountyVehicleRealismComponent::SimulateStep(Cfg, State, 0.25f, CrankIn);
	TestEqual(TEXT("Pressing starter enters Cranking"), State.EngineState, ECountyVehRealismEngineState::Cranking);
	TestTrue(TEXT("Voltage dips under starter load"), State.BatteryVoltage < 10.6f);

	for (int32 Step = 0; Step < 8; ++Step)
	{
		UCountyVehicleRealismComponent::SimulateStep(Cfg, State, 0.25f, CrankIn);
	}
	TestEqual(TEXT("Healthy engine starts after cranking"), State.EngineState, ECountyVehRealismEngineState::Running);

	FCountyVehicleSimInput RunIn;
	RunIn.bIgnitionOn = true;
	RunIn.EngineRpm = 2200.0f;
	const float ChargeBefore = State.BatteryChargeFraction;
	for (int32 Step = 0; Step < 120; ++Step)
	{
		UCountyVehicleRealismComponent::SimulateStep(Cfg, State, 1.0f, RunIn);
	}
	TestTrue(TEXT("Alternator recharges battery above cranked level"), State.BatteryChargeFraction > ChargeBefore);
	TestTrue(TEXT("Running alternator pushes system voltage near 14V"), State.BatteryVoltage > 13.4f);

	// Dead battery refuses to crank
	State.EngineState = ECountyVehRealismEngineState::Stopped;
	State.BatteryChargeFraction = 0.08f;
	UCountyVehicleRealismComponent::SimulateStep(Cfg, State, 0.2f, CrankIn);
	TestEqual(TEXT("Dead battery prevents starter cranking"), State.EngineState, ECountyVehRealismEngineState::Stopped);
	return true;
}

// 6. Customization catalog, legality checks, license plate rules, and resale depreciation
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyVehCustomizationAndResaleTest,
	"EnterpriseCounty.Wave6.Vehicles.CustomizationLegalityAndResale",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyVehCustomizationAndResaleTest::RunTest(const FString& Parameters)
{
	const TArray<FCountyVehModPaintSwatch> Palette = UCountyVehicleCustomizationLibrary::GetFactoryPaintPalette();
	TestTrue(TEXT("Factory paint palette has 30+ curated swatches"), Palette.Num() >= 30);

	FCountyVehModPaintSwatch Found;
	TestTrue(TEXT("Palette lookup EC-029 succeeds"), UCountyVehicleCustomizationLibrary::FindPaintSwatchByCode(TEXT("EC-029"), Found));

	// License plate validation
	TestTrue(TEXT("Clean plate accepted"), UCountyVehicleCustomizationLibrary::ValidateLicensePlate(TEXT("apex 7")).bIsValid);
	TestFalse(TEXT("Too short plate rejected"), UCountyVehicleCustomizationLibrary::ValidateLicensePlate(TEXT("A")).bIsValid);
	TestFalse(TEXT("Reserved GOV prefix rejected"), UCountyVehicleCustomizationLibrary::ValidateLicensePlate(TEXT("GOV123")).bIsValid);
	TestFalse(TEXT("Profane plate rejected"), UCountyVehicleCustomizationLibrary::ValidateLicensePlate(TEXT("SH1T 99")).bIsValid);

	FCountyVehModBaseSpecs Base;
	Base.BaseHorsepower = 250;
	Base.BaseTorqueNm = 340;
	Base.BaseCurbWeightKg = 1500.0f;

	FCountyVehModLoadout StockLoadout;
	const FCountyVehModPerformanceReport StockReport = UCountyVehicleCustomizationLibrary::ComputePerformanceReport(Base, StockLoadout);
	TestTrue(TEXT("Stock vehicle is street legal"), StockReport.bStreetLegal);

	FCountyVehModLoadout IllegalBuild;
	IllegalBuild.WindowTintPercent = 55.0f;
	IllegalBuild.ExhaustStyle = ECountyVehModExhaustStyle::StraightPipe;
	IllegalBuild.EngineTune = ECountyVehModEngineTune::Turbo;
	IllegalBuild.TireCompound = ECountyVehModTireCompound::Slick;
	IllegalBuild.HornStyle = ECountyVehModHornStyle::TrainHorn;
	IllegalBuild.RideHeightDeltaCm = -5.5f;

	const FCountyVehModPerformanceReport IllegalReport = UCountyVehicleCustomizationLibrary::ComputePerformanceReport(Base, IllegalBuild);
	TestFalse(TEXT("Illegal build fails street legality"), IllegalReport.bStreetLegal);
	TestFalse(TEXT("Tint exceeds limit"), IllegalReport.bWindowTintLegal);
	TestFalse(TEXT("Exhaust exceeds dB limit"), IllegalReport.bExhaustNoiseLegal);
	TestFalse(TEXT("Slick tires flagged illegal"), IllegalReport.bTiresStreetLegal);
	TestFalse(TEXT("Train horn flagged illegal"), IllegalReport.bHornStreetLegal);
	TestFalse(TEXT("Slammed ride height flagged illegal"), IllegalReport.bSuspensionHeightLegal);
	TestTrue(TEXT("Turbo build yields more HP and faster 0-60"), IllegalReport.EffectiveHorsepower > StockReport.EffectiveHorsepower && IllegalReport.ZeroTo60MphSec < StockReport.ZeroTo60MphSec);

	const int64 LegalResale = UCountyVehicleCustomizationLibrary::ComputeResaleDepreciationCents(3500000, 2.0f, 35000.0f, 9000, 800000, false);
	const int64 IllegalResale = UCountyVehicleCustomizationLibrary::ComputeResaleDepreciationCents(3500000, 2.0f, 35000.0f, 9000, 800000, true);
	TestTrue(TEXT("Illegal mods penalize resale value vs legal mods"), IllegalResale < LegalResale);
	return true;
}

// 7. Financing amortization exact cents accuracy, credit tiers, early payoff, and denials
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyVehFinancingAmortizationTest,
	"EnterpriseCounty.Wave6.Vehicles.FinancingAmortizationCents",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyVehFinancingAmortizationTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("790 is SuperPrime"), UCountyVehicleCustomizationLibrary::GetCreditTierForScore(790), ECountyVehFinanceCreditTier::SuperPrime);
	TestEqual(TEXT("620 is Subprime"), UCountyVehicleCustomizationLibrary::GetCreditTierForScore(620), ECountyVehFinanceCreditTier::Subprime);
	TestTrue(TEXT("Higher credit earns lower APR"),
		UCountyVehicleCustomizationLibrary::GetBaselineAprBps(800, false) < UCountyVehicleCustomizationLibrary::GetBaselineAprBps(600, false));

	FCountyVehFinanceLoanRequest Req;
	Req.VehiclePriceCents = 3450000;
	Req.DownPaymentCents = 500000;
	Req.TradeInNetEquityCents = 250000;
	Req.TradeInTaxCreditCents = 250000;
	Req.SalesTaxRateBps = 750;
	Req.DocFeeCents = 49500;
	Req.CreditScore = 740;
	Req.TermMonths = 60;

	const FCountyVehFinanceLoanQuote Quote = UCountyVehicleCustomizationLibrary::CalculateLoanQuote(Req);
	TestTrue(TEXT("Prime loan approved"), Quote.bApproved);
	TestEqual(TEXT("Schedule has exactly 60 rows"), Quote.AmortizationSchedule.Num(), 60);

	int64 SumPrincipal = 0;
	int64 SumInterest = 0;
	int64 SumPayments = 0;
	for (const FCountyVehFinancePaymentRow& Row : Quote.AmortizationSchedule)
	{
		SumPrincipal += Row.PrincipalCents;
		SumInterest += Row.InterestCents;
		SumPayments += Row.PaymentCents;
	}
	TestEqual(TEXT("Sum of principal equals AmountFinancedCents with 0 cents drift"), SumPrincipal, Quote.AmountFinancedCents);
	TestEqual(TEXT("Final ending balance is exactly 0 cents"), Quote.AmortizationSchedule.Last().EndingBalanceCents, static_cast<int64>(0));
	TestEqual(TEXT("Sum of payments equals principal + interest"), SumPayments, SumPrincipal + SumInterest);

	const FCountyVehFinancePayoffQuote Payoff = UCountyVehicleCustomizationLibrary::CalculateEarlyPayoff(Quote, 24, 10, 0);
	TestTrue(TEXT("Early payoff after 24 months saves interest"), Payoff.InterestSavedCents > 0);
	TestEqual(TEXT("Remaining principal matches month 24 ending balance"), Payoff.RemainingPrincipalCents, Quote.AmortizationSchedule[23].EndingBalanceCents);

	FCountyVehFinanceLoanRequest BadTerm = Req;
	BadTerm.TermMonths = 96;
	TestFalse(TEXT("Term > 84 months declined"), UCountyVehicleCustomizationLibrary::CalculateLoanQuote(BadTerm).bApproved);
	return true;
}

// 8. Wholesale auction bidding, proxy bids, soft-close anti-snipe, reserve & fees
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyVehWholesaleAuctionTest,
	"EnterpriseCounty.Wave6.Vehicles.WholesaleAuctionBidding",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyVehWholesaleAuctionTest::RunTest(const FString& Parameters)
{
	FCountyVehFinanceAuctionLot Lot;
	Lot.LotId = TEXT("LOT-404");
	Lot.VehicleTitle = TEXT("2022 Pickup Crew Cab");
	Lot.StartingBidCents = 1000000;
	Lot.ReservePriceCents = 1400000;
	Lot.MinIncrementCents = 50000;
	Lot.RemainingSeconds = 10.0f;
	Lot.SoftCloseThresholdSeconds = 15.0f;
	Lot.SoftCloseExtensionSeconds = 25.0f;

	UCountyVehicleCustomizationLibrary::StartAuctionLot(Lot);
	FString Reason;

	TestTrue(TEXT("DealerA opens with proxy up to $15,000"),
		UCountyVehicleCustomizationLibrary::PlaceAuctionBid(Lot, TEXT("DealerA"), 1000000, 1500000, Reason));
	TestTrue(TEXT("Soft-close extended timer on late bid"), Lot.RemainingSeconds >= 24.9f);

	// DealerB bids below DealerA's proxy max -> auto-defended!
	TestFalse(TEXT("DealerB outbid automatically by DealerA proxy"),
		UCountyVehicleCustomizationLibrary::PlaceAuctionBid(Lot, TEXT("DealerB"), 1200000, 1300000, Reason));
	TestEqual(TEXT("DealerA remains high bidder"), Lot.HighBidderId, FString(TEXT("DealerA")));
	TestEqual(TEXT("Price stepped up to beat DealerB by one increment"), Lot.CurrentBidCents, static_cast<int64>(1350000));

	// DealerC beats proxy max
	TestTrue(TEXT("DealerC beats DealerA proxy max"),
		UCountyVehicleCustomizationLibrary::PlaceAuctionBid(Lot, TEXT("DealerC"), 1600000, 1600000, Reason));
	TestEqual(TEXT("DealerC takes the lead"), Lot.HighBidderId, FString(TEXT("DealerC")));

	UCountyVehicleCustomizationLibrary::TickAuctionLot(Lot, 30.0f);
	TestEqual(TEXT("Lot sold once reserve met and clock expires"), Lot.Status, ECountyVehFinanceAuctionStatus::Sold);
	TestTrue(TEXT("Buyer fee applied"), Lot.BuyerFeeCents > 0);
	TestEqual(TEXT("Seller net equals hammer minus seller fee"), Lot.SellerNetProceedsCents, Lot.CurrentBidCents - Lot.SellerFeeCents);
	return true;
}

// 9. Cargo CoG shift, capacity limits, fragile G-force shock, strap decay & cold-chain drift
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyVehCargoCoGAndShockTest,
	"EnterpriseCounty.Wave6.Vehicles.CargoCoGAndFragileShock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyVehCargoCoGAndShockTest::RunTest(const FString& Parameters)
{
	FCountyCargoBayConfig Bay;
	Bay.MaxPayloadKg = 1000.0f;
	Bay.MaxVolumeLiters = 4000.0f;
	Bay.EmptyVehicleMassKg = 2000.0f;
	Bay.bHasReeferUnit = true;
	Bay.ReeferTargetTempC = 2.0f;
	Bay.InsulationRValue = 3.0f;

	TArray<FCountyCargoItem> Items;
	FCountyCargoItem Glass;
	Glass.ItemId = TEXT("C-FRAG-1");
	Glass.Category = ECountyCargoCategory::Fragile;
	Glass.MassKg = 500.0f;
	Glass.VolumeLiters = 600.0f;
	Glass.LocalOffsetCm = FVector(-150.0f, 30.0f, 90.0f);
	Glass.MaxSafeShockG = 1.4f;
	Items.Add(Glass);

	FCountyCargoItem Produce;
	Produce.ItemId = TEXT("C-COLD-1");
	Produce.Category = ECountyCargoCategory::ColdChain;
	Produce.MassKg = 200.0f;
	Produce.VolumeLiters = 400.0f;
	Produce.LocalOffsetCm = FVector(-120.0f, -20.0f, 60.0f);
	Produce.CurrentTempC = 4.0f;
	Produce.MinSafeTempC = 0.0f;
	Produce.MaxSafeTempC = 7.0f;
	Items.Add(Produce);

	FCountyCargoTelemetry Tel;
	FCountyTrailerState Trailer;
	FCountyTrailerHookupStatus Hookup;

	FCountyCargoSimInput RoughIn;
	RoughIn.SpeedKmh = 85.0f;
	RoughIn.LongitudinalAccelG = -1.2f;
	RoughIn.LateralAccelG = 1.1f;
	RoughIn.VerticalBumpG = 1.6f;
	RoughIn.RoadRoughness = 0.9f;
	RoughIn.bVehicleBraking = true;
	RoughIn.AmbientTempC = 38.0f;
	RoughIn.bCargoDoorOpen = true;
	RoughIn.bReeferCompressorRunning = false;

	for (int32 Step = 0; Step < 40; ++Step)
	{
		UCountyCargoAndTowingComponent::SimulateCargoAndTrailerStep(
			Bay, Items, Tel, ECountyTrailerHitchClass::Class3, Trailer, Hookup, 0.5f, RoughIn);
	}

	TestTrue(TEXT("Cargo shifts CoG rearward (-X)"), Tel.CoGShiftCm.X < -20.0f);
	TestTrue(TEXT("Front weight distribution drops with rear cargo"), Tel.EffectiveFrontWeightFraction < Bay.EmptyFrontWeightFraction);
	TestTrue(TEXT("Fragile item suffered G-force shock damage"), Items[0].IntegrityPercent < 95.0f);
	TestTrue(TEXT("Straps decayed under harsh braking & rough roads"), Items[0].StrapIntegrityPercent < 95.0f);
	TestTrue(TEXT("Cold-chain cargo warmed above safe temperature"), Items[1].CurrentTempC > Items[1].MaxSafeTempC);
	TestTrue(TEXT("Cold-chain alert raised"), Tel.bColdChainAlert);
	return true;
}

// 10. Trailer hitch ratings, tongue weight sway instability, braking multiplier & tow-truck state machine
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyVehTrailerSwayAndTowTest,
	"EnterpriseCounty.Wave6.Vehicles.TrailerSwayAndTowStateMachine",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyVehTrailerSwayAndTowTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Class 5 hitch rating exceeds Class 3"),
		UCountyCargoAndTowingComponent::GetHitchClassRatingKg(ECountyTrailerHitchClass::Class5)
		> UCountyCargoAndTowingComponent::GetHitchClassRatingKg(ECountyTrailerHitchClass::Class3));

	FCountyCargoBayConfig Bay;
	TArray<FCountyCargoItem> Items;
	FCountyCargoTelemetry Tel;
	FCountyTrailerHookupStatus Hookup;

	// Light tongue-weight bumper-pull trailer at high speed -> sway warning
	FCountyTrailerState Unstable;
	Unstable.bIsAttached = true;
	Unstable.HitchType = ECountyTrailerHitchType::ReceiverFrame;
	Unstable.EmptyTrailerMassKg = 700.0f;
	Unstable.TrailerCargoMassKg = 1800.0f;
	Unstable.TongueWeightRatio = 0.055f;
	Unstable.bHasAntiSwayBar = false;

	// Properly balanced fifth-wheel with anti-sway bar
	FCountyTrailerState Stable = Unstable;
	Stable.HitchType = ECountyTrailerHitchType::Gooseneck;
	Stable.TongueWeightRatio = 0.18f;
	Stable.bHasAntiSwayBar = true;

	FCountyCargoSimInput HighwayCrosswind;
	HighwayCrosswind.SpeedKmh = 115.0f;
	HighwayCrosswind.CrosswindKph = 45.0f;
	HighwayCrosswind.SteeringImpulseDeg = 5.0f;

	for (int32 Step = 0; Step < 30; ++Step)
	{
		UCountyCargoAndTowingComponent::SimulateCargoAndTrailerStep(
			Bay, Items, Tel, ECountyTrailerHitchClass::Class4, Unstable, Hookup, 0.15f, HighwayCrosswind);
		UCountyCargoAndTowingComponent::SimulateCargoAndTrailerStep(
			Bay, Items, Tel, ECountyTrailerHitchClass::Class4, Stable, Hookup, 0.15f, HighwayCrosswind);
	}

	TestTrue(TEXT("Under-tongue-weight trailer triggers unsafe flag"), Unstable.bTongueWeightUnsafe);
	TestTrue(TEXT("Unstable trailer sways more than balanced gooseneck"),
		FMath::Abs(Unstable.SwayAngleDeg) > FMath::Abs(Stable.SwayAngleDeg));
	TestTrue(TEXT("Attached heavy trailer raises braking distance multiplier > 1.0"),
		Unstable.BrakingDistanceMultiplier > 1.0f);

	// Tow-truck hookup state machine progression Idle -> Towing
	Hookup.State = ECountyTrailerHookupState::Approaching;
	Hookup.TargetVehicleId = TEXT("VEH-BROKEN-01");
	Hookup.TargetVehicleMassKg = 1650.0f;
	for (int32 Step = 0; Step < 40; ++Step)
	{
		UCountyCargoAndTowingComponent::SimulateCargoAndTrailerStep(
			Bay, Items, Tel, ECountyTrailerHitchClass::Class4, Stable, Hookup, 0.5f, FCountyCargoSimInput());
	}
	TestEqual(TEXT("Tow hookup progressed cleanly to Towing"), Hookup.State, ECountyTrailerHookupState::Towing);
	TestTrue(TEXT("Safety chains secured before towing"), Hookup.bSafetyChainsSecured);
	TestTrue(TEXT("After-hours tow fee exceeds daytime fee"),
		UCountyCargoAndTowingComponent::EstimateTowFeeCents(20.0f, 1800.0f, true)
		> UCountyCargoAndTowingComponent::EstimateTowFeeCents(20.0f, 1800.0f, false));
	return true;
}

// 11. Pure HUD model formatting, shift light, warnings ordering, damage silhouette & audio params
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyVehHUDModelFormattingTest,
	"EnterpriseCounty.Wave6.Vehicles.HUDModelFormatting",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyVehHUDModelFormattingTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Park formats as P"), UCountyVehicleHUDLibrary::FormatGearText(0, true, false), FString(TEXT("P")));
	TestEqual(TEXT("Reverse formats as R"), UCountyVehicleHUDLibrary::FormatGearText(-1, false, false), FString(TEXT("R")));
	TestEqual(TEXT("Neutral formats as N"), UCountyVehicleHUDLibrary::FormatGearText(0, false, false), FString(TEXT("N")));
	TestEqual(TEXT("EV forward formats as D"), UCountyVehicleHUDLibrary::FormatGearText(3, false, true), FString(TEXT("D")));
	TestEqual(TEXT("6th gear formats as 6"), UCountyVehicleHUDLibrary::FormatGearText(6, false, false), FString(TEXT("6")));

	FCountyVehRealismConfig Cfg;
	FCountyVehRealismState State;
	CountyVehWave6Tests::InitFreshSim(Cfg, State);
	State.OdometerKm = 19868.2;
	State.Controls.CruiseState = ECountyVehRealismCruiseState::Active;
	State.Controls.CruiseTargetSpeedKmh = 104.6f;
	State.Controls.TurnSignal = ECountyVehRealismTurnSignal::Left;
	State.Controls.bSignalLampLit = true;
	State.ActiveWarnings.Add(ECountyVehRealismWarning::LowFuel);
	State.ActiveWarnings.Add(ECountyVehRealismWarning::HighTemp);
	State.DamageZones[0].IntegrityPercent = 25.0f;

	FCountyVehHUDBuildInput In;
	In.UnitSystem = ECountyVehHUDUnitSystem::ImperialMPH;
	In.SpeedKmh = 104.6f;
	In.EngineRpm = 6100.0f;
	In.ThrottleInput = 0.08f;
	In.PreviousThrottle = 0.92f;
	In.CurrentGear = 4;
	In.PreviousGear = 3;
	In.MaxBoostPsi = 14.5f;

	const FCountyVehHUDSnapshot Snap = UCountyVehicleHUDLibrary::BuildHUDSnapshot(Cfg, State, In);
	TestEqual(TEXT("Speed converts ~104.6 km/h to 65 MPH"), Snap.DisplayedSpeedInt, 65);
	TestEqual(TEXT("Speed unit label is MPH"), Snap.SpeedUnitLabel, FString(TEXT("MPH")));
	TestEqual(TEXT("RPM near redline activates NearRedline shift light"), Snap.ShiftLight, ECountyVehHUDShiftLight::NearRedline);
	TestTrue(TEXT("Boost gauge visible on turbocharged vehicle"), Snap.bShowBoostGauge);
	TestTrue(TEXT("Left turn indicator lit"), Snap.bLeftTurnLit);
	TestFalse(TEXT("Right turn indicator off"), Snap.bRightTurnLit);
	TestTrue(TEXT("Critical HighTemp warning sorted before LowFuel"),
		Snap.Warnings.Num() >= 2 && Snap.Warnings[0].Warning == ECountyVehRealismWarning::HighTemp);
	TestEqual(TEXT("Damaged front bumper classified Critical"), Snap.DamageSilhouette[0].Status, ECountyVehHUDZoneStatus::Critical);
	TestTrue(TEXT("Wastegate blowoff triggers on sudden throttle lift"), Snap.AudioParams.bWastegateBlowoffTrigger);
	TestTrue(TEXT("Shift-pop triggers on high-RPM upshift"), Snap.AudioParams.bShiftPopTrigger);
	TestTrue(TEXT("Odometer formatted with comma separator"), Snap.OdometerText.Contains(TEXT(",")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
