// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyConstructionSubsystem.h"

#include "Construction/CountyBuildActors.h"
#include "Construction/CountyBusinessActors.h"
#include "Construction/CountyMotelAndJobs.h"
#include "Construction/CountyRestaurantAndDineOut.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/SecureHash.h"
#include "Sound/SoundWave.h"

namespace
{
	using county::sim::BusinessActivity;

	TOptional<BusinessActivity> StockedActivity(const ECountyBusinessType Type)
	{
		switch (Type)
		{
		case ECountyBusinessType::RetailStore: return BusinessActivity::Retail;
		case ECountyBusinessType::Restaurant: return BusinessActivity::Restaurant;
		case ECountyBusinessType::Factory: return BusinessActivity::Factory;
		case ECountyBusinessType::Farm: return BusinessActivity::Farm;
		case ECountyBusinessType::Laundromat: return BusinessActivity::Laundry;
		case ECountyBusinessType::Arcade: return BusinessActivity::Arcade;
		default: return {};
		}
	}

	county::sim::EntityId BusinessIdForPlot(const FString& PlotId)
	{
		FGuid Guid;
		const FString Key = TEXT("business.site.") + PlotId;
		if (!FGuid::ParseExact(FMD5::HashAnsiString(*Key), EGuidFormats::Digits, Guid))
		{
			return {};
		}
		return county::sim::EntityId::parse(TCHAR_TO_UTF8(*Guid.ToString(EGuidFormats::DigitsWithHyphensLower)))
			.value_or(county::sim::EntityId{});
	}

	county::sim::EntityId WorkerBusinessId(const FString& EmployeeId)
	{
		FGuid Guid;
		const FString Key = TEXT("business.worker.") + EmployeeId;
		if (!FGuid::ParseExact(FMD5::HashAnsiString(*Key), EGuidFormats::Digits, Guid))
		{
			return {};
		}
		return county::sim::EntityId::parse(TCHAR_TO_UTF8(*Guid.ToString(EGuidFormats::DigitsWithHyphensLower)))
			.value_or(county::sim::EntityId{});
	}

	county::sim::EntityId VehicleBusinessId(const FGuid& Guid)
	{
		return county::sim::EntityId::parse(TCHAR_TO_UTF8(*Guid.ToString(EGuidFormats::DigitsWithHyphensLower)))
			.value_or(county::sim::EntityId{});
	}

	county::sim::EntityId NamedBusinessId(const FString& Key)
	{
		FGuid Guid;
		if (!FGuid::ParseExact(FMD5::HashAnsiString(*Key), EGuidFormats::Digits, Guid)) return {};
		return VehicleBusinessId(Guid);
	}

	TOptional<ECountyMachineKind> MachineForStep(const ECountyBusinessType Type, const int32 Step)
	{
		switch (Type)
		{
		case ECountyBusinessType::RetailStore:
			if (Step == 1) return ECountyMachineKind::StorageRack;
			if (Step >= 2) return ECountyMachineKind::PosTerminal;
			break;
		case ECountyBusinessType::Restaurant:
			if (Step == 1 || Step == 2) return ECountyMachineKind::KitchenStation;
			if (Step == 3) return ECountyMachineKind::PosTerminal;
			break;
		case ECountyBusinessType::Factory:
			if (Step == 1) return ECountyMachineKind::LumberCutter;
			if (Step == 2) return ECountyMachineKind::GoodsPacker;
			break;
		case ECountyBusinessType::Farm:
			if (Step == 1) return ECountyMachineKind::WaterNode;
			break;
		case ECountyBusinessType::Laundromat:
			if (Step == 1 || Step == 2) return ECountyMachineKind::WasherDryer;
			if (Step == 3) return ECountyMachineKind::PosTerminal;
			break;
		case ECountyBusinessType::Arcade:
			if (Step == 1 || Step == 2) return ECountyMachineKind::ArcadeCabinet;
			if (Step == 3) return ECountyMachineKind::PosTerminal;
			break;
		case ECountyBusinessType::GasStation:
			if (Step == 1 || Step == 2) return ECountyMachineKind::FuelPump;
			if (Step == 3) return ECountyMachineKind::PosTerminal;
			break;
		case ECountyBusinessType::DoctorsOffice:
			if (Step == 1 || Step == 2) return ECountyMachineKind::ClinicExamBed;
			if (Step == 3) return ECountyMachineKind::PosTerminal;
			break;
		case ECountyBusinessType::BotanicalCoop:
			if (Step == 1) return ECountyMachineKind::BotanicalPlanter;
			if (Step == 2) return ECountyMachineKind::CuringRack;
			break;
		case ECountyBusinessType::SynthesisLab:
			if (Step == 1) return ECountyMachineKind::SynthesisStation;
			if (Step == 2) return ECountyMachineKind::AirScrubber;
			break;
		case ECountyBusinessType::ContractorBuilder:
			if (Step == 1) return ECountyMachineKind::LumberCutter;
			if (Step == 2) return ECountyMachineKind::Workbench;
			break;
		default: break;
		}
		return {};
	}
}

void UCountyConstructionSubsystem::PlayCountySFX(
	UWorld* World, const TCHAR* AssetPath, const FVector& WorldLoc, const float Volume)
{
	if (!World || GIsAutomationTesting || IsRunningDedicatedServer())
	{
		return;
	}
	if (USoundWave* Wave = LoadObject<USoundWave>(nullptr, AssetPath))
	{
		if (WorldLoc.IsNearlyZero())
		{
			UGameplayStatics::PlaySound2D(World, Wave, Volume, FMath::FRandRange(0.96f, 1.04f));
		}
		else
		{
			UGameplayStatics::PlaySoundAtLocation(World, Wave, WorldLoc, Volume, FMath::FRandRange(0.94f, 1.06f));
		}
	}
}

FString UCountyConstructionSubsystem::GetBusinessDisplayName(const ECountyBusinessType Type)
{
	switch (Type)
	{
	case ECountyBusinessType::CarDealership: return TEXT("Car Dealership");
	case ECountyBusinessType::RetailStore: return TEXT("Retail Store");
	case ECountyBusinessType::Restaurant: return TEXT("Restaurant");
	case ECountyBusinessType::GasStation: return TEXT("Gas Station");
	case ECountyBusinessType::Landlord: return TEXT("Landlord Rentals");
	case ECountyBusinessType::ContractorBuilder: return TEXT("Contractor / Builder");
	case ECountyBusinessType::Factory: return TEXT("Manufacturing Factory");
	case ECountyBusinessType::Farm: return TEXT("Agricultural Farm");
	case ECountyBusinessType::BotanicalCoop: return TEXT("Botanical Co-op");
	case ECountyBusinessType::SynthesisLab: return TEXT("Specialty Synthesis Lab");
	case ECountyBusinessType::Laundromat: return TEXT("Laundromat");
	case ECountyBusinessType::Arcade: return TEXT("Arcade");
	case ECountyBusinessType::RealEstateBrokerage: return TEXT("Real Estate Brokerage");
	case ECountyBusinessType::DoctorsOffice: return TEXT("Doctor's Office");
	default: return TEXT("Enterprise Business");
	}
}

FString UCountyConstructionSubsystem::GetBusinessCategoryName(const ECountyBusinessType Type)
{
	switch (Type)
	{
	case ECountyBusinessType::CarDealership:
	case ECountyBusinessType::RetailStore:
	case ECountyBusinessType::Restaurant:
	case ECountyBusinessType::GasStation:
	case ECountyBusinessType::RealEstateBrokerage:
		return TEXT("Commercial");
	case ECountyBusinessType::Factory:
	case ECountyBusinessType::ContractorBuilder:
		return TEXT("Industrial");
	case ECountyBusinessType::Farm:
		return TEXT("Agricultural");
	case ECountyBusinessType::BotanicalCoop:
	case ECountyBusinessType::SynthesisLab:
		return TEXT("Regulated / Restricted");
	default:
		return TEXT("Services");
	}
}

FString UCountyConstructionSubsystem::GetBusinessMentorOverview(const ECountyBusinessType Type)
{
	switch (Type)
	{
	case ECountyBusinessType::CarDealership:
		return TEXT("Coach Jordan: Car Dealership Loop — Order wholesale cars, inspect display pads, host test drives, and close title transfers.");
	case ECountyBusinessType::RetailStore:
		return TEXT("Coach Jordan: Retail Store Loop — Receive stock crates, fill shelf facings, price items, and check out buyer baskets.");
	case ECountyBusinessType::Restaurant:
		return TEXT("Coach Jordan: Restaurant Loop — Prep raw ingredients, cook hot dishes, serve tables, and clear dishes between diners.");
	case ECountyBusinessType::GasStation:
		return TEXT("Coach Jordan: Gas Station Loop — Accept tanker fuel, open pump bays, fuel cars safely, and close pump + snack sales.");
	case ECountyBusinessType::Landlord:
		return TEXT("Coach Jordan: Landlord Loop — Furnish rental units, approve tenant leases, collect scheduled rent, and keep utilities serviced.");
	case ECountyBusinessType::ContractorBuilder:
		return TEXT("Coach Jordan: Contractor Loop — Accept client bids, deliver site materials, frame and finish modules, and clear inspections.");
	case ECountyBusinessType::Factory:
		return TEXT("Coach Jordan: Factory Loop — Hook power panels, load timber into cutters and workbenches, pack goods, and fulfill bulk contracts.");
	case ECountyBusinessType::Farm:
		return TEXT("Coach Jordan: Farm Loop — Hook water irrigation, plant seed tokens, advance grow cycles, and ship produce to markets.");
	case ECountyBusinessType::BotanicalCoop:
		return TEXT("Coach Jordan: Botanical Co-op Loop — Run powered planters and curing racks, inspect permits, and complete harvest contracts.");
	case ECountyBusinessType::SynthesisLab:
		return TEXT("Coach Jordan: Synthesis Lab Loop — Always keep an Air Scrubber powered beside Synthesis Stations before shipping batches!");
	case ECountyBusinessType::Laundromat:
		return TEXT("Coach Jordan: Laundromat Loop — Supply detergent and water, run wash loads, transfer to dryers, and collect folding fees.");
	case ECountyBusinessType::Arcade:
		return TEXT("Coach Jordan: Arcade Loop — Power up cabinets, issue play tokens, run customer sessions, and service machines.");
	case ECountyBusinessType::RealEstateBrokerage:
		return TEXT("Coach Jordan: Brokerage Loop — Pull county comps, host deed showings, clear buyer escrow, and collect broker commissions.");
	case ECountyBusinessType::DoctorsOffice:
		return TEXT("Coach Jordan: Doctor's Office Loop — Check patients in, run triage & care stations, use medical kits, and settle billing.");
	default:
		return TEXT("Coach Jordan: Work your counter loop with [E] or hire staff via Phone [P]!");
	}
}

FString UCountyConstructionSubsystem::GetBusinessLoopStepLabel(
	const ECountyBusinessType Type, const int32 StepIndex, int64& OutCostCents, int64& OutRewardCents)
{
	const int32 S = ((StepIndex % 4) + 4) % 4;
	OutCostCents = 0;
	OutRewardCents = 0;
	switch (Type)
	{
	case ECountyBusinessType::CarDealership:
		if (S == 0) { OutCostCents = 350000; return TEXT("1/4 Order Wholesale Vehicle (-$3,500)"); }
		if (S == 1) { return TEXT("2/4 Inspect & Stage on Showroom Pad"); }
		if (S == 2) { return TEXT("3/4 Drive the display car, return it to the delivery pad and park"); }
		OutRewardCents = 540000; return TEXT("4/4 Close Title Sale (+$5,400)");
	case ECountyBusinessType::RetailStore:
		if (S == 0) { OutCostCents = 12000; return TEXT("1/4 Receive Merchandise Crate (-$120)"); }
		if (S == 1) { return TEXT("2/4 Stock Shelf Facings & Fridge"); }
		if (S == 2) { return TEXT("3/4 Ring Customer Basket at POS"); }
		OutRewardCents = 26000; return TEXT("4/4 Collect Retail Settlement (+$260)");
	case ECountyBusinessType::Restaurant:
		if (S == 0) { OutCostCents = 8500; return TEXT("1/4 Prep Fresh Ingredients (-$85)"); }
		if (S == 1) { return TEXT("2/4 Cook Kitchen Order"); }
		if (S == 2) { return TEXT("3/4 Serve Dining Table"); }
		OutRewardCents = 22000; return TEXT("4/4 Collect Check & Bus Table (+$220)");
	case ECountyBusinessType::GasStation:
		if (S == 0) { OutCostCents = 40000; return TEXT("1/4 Receive Tanker Fuel Drop (-$400)"); }
		if (S == 1) { return TEXT("2/4 Open Pump Bays"); }
		if (S == 2) { return TEXT("3/4 Dispense Fuel & Snacks"); }
		OutRewardCents = 69000; return TEXT("4/4 Settle Pump Escrow (+$690)");
	case ECountyBusinessType::Landlord:
		if (S == 0) { OutCostCents = 25000; return TEXT("1/4 Furnish & Maintain Unit (-$250)"); }
		if (S == 1) { return TEXT("2/4 List Unit & Screen Tenant"); }
		if (S == 2) { return TEXT("3/4 Sign Escrow Lease Agreement"); }
		OutRewardCents = 52000; return TEXT("4/4 Collect Scheduled Rent (+$520)");
	case ECountyBusinessType::ContractorBuilder:
		if (S == 0) { OutCostCents = 30000; return TEXT("1/4 Stage Job Materials & Bid (-$300)"); }
		if (S == 1) { return TEXT("2/4 Frame Walls & Install Modules"); }
		if (S == 2) { return TEXT("3/4 Pass County Code Inspection"); }
		OutRewardCents = 120000; return TEXT("4/4 Settle Build Milestone (+$1,200)");
	case ECountyBusinessType::Factory:
		if (S == 0) { OutCostCents = 18000; return TEXT("1/4 Load Lumber & Fasteners (-$180)"); }
		if (S == 1) { return TEXT("2/4 Run Cutter & Workbench Line"); }
		if (S == 2) { return TEXT("3/4 Pack Crate on Goods Packer"); }
		OutRewardCents = 48000; return TEXT("4/4 Ship Wholesale Lot (+$480)");
	case ECountyBusinessType::Farm:
		if (S == 0) { OutCostCents = 6000; return TEXT("1/4 Till & Sow Crop Seeds (-$60)"); }
		if (S == 1) { return TEXT("2/4 Irrigate via Water Node"); }
		if (S == 2) { return TEXT("3/4 Harvest Mature Produce"); }
		OutRewardCents = 21000; return TEXT("4/4 Ship Produce to Market (+$210)");
	case ECountyBusinessType::BotanicalCoop:
		if (S == 0) { OutCostCents = 14000; return TEXT("1/4 Stock Co-op Seed Tokens (-$140)"); }
		if (S == 1) { return TEXT("2/4 Cultivate in Hydro Planter"); }
		if (S == 2) { return TEXT("3/4 Cure Batch on Drying Rack"); }
		OutRewardCents = 46000; return TEXT("4/4 Fulfill Licensed Contract (+$460)");
	case ECountyBusinessType::SynthesisLab:
		if (S == 0) { OutCostCents = 24000; return TEXT("1/4 Load Fictional Precursors (-$240)"); }
		if (S == 1) { return TEXT("2/4 Run Abstract Synthesis Batch"); }
		if (S == 2) { return TEXT("3/4 Run Air Scrubber & Package"); }
		OutRewardCents = 82000; return TEXT("4/4 Close Underground Order (+$820)");
	case ECountyBusinessType::Laundromat:
		if (S == 0) { OutCostCents = 4500; return TEXT("1/4 Stock Detergent & Water (-$45)"); }
		if (S == 1) { return TEXT("2/4 Run Washer Batch"); }
		if (S == 2) { return TEXT("3/4 Transfer Load to Dryer"); }
		OutRewardCents = 14500; return TEXT("4/4 Collect Laundry Service Fee (+$145)");
	case ECountyBusinessType::Arcade:
		if (S == 0) { OutCostCents = 5000; return TEXT("1/4 Prep Cabinets & Prize Counter (-$50)"); }
		if (S == 1) { return TEXT("2/4 Issue Play Token Bundles"); }
		if (S == 2) { return TEXT("3/4 Host Customer Arcade Session"); }
		OutRewardCents = 19500; return TEXT("4/4 Settle Session & Maintain (+$195)");
	case ECountyBusinessType::RealEstateBrokerage:
		if (S == 0) { OutCostCents = 15000; return TEXT("1/4 Pull Market Comps & List (-$150)"); }
		if (S == 1) { return TEXT("2/4 Conduct Client Showing"); }
		if (S == 2) { return TEXT("3/4 Clear Title & Escrow Check"); }
		OutRewardCents = 145000; return TEXT("4/4 Close Broker Commission (+$1,450)");
	case ECountyBusinessType::DoctorsOffice:
		if (S == 0) { OutCostCents = 11000; return TEXT("1/4 Prep Exam Kit & Supplies (-$110)"); }
		if (S == 1) { return TEXT("2/4 Triage Checked-In Patient"); }
		if (S == 2) { return TEXT("3/4 Complete Treatment Session"); }
		OutRewardCents = 36000; return TEXT("4/4 Settle Clinic Billing (+$360)");
	default:
		OutRewardCents = 15000; return TEXT("Complete Business Step");
	}
}

FString UCountyConstructionSubsystem::GetEmployeeRoleDisplayName(const ECountyEmployeeRole Role)
{
	switch (Role)
	{
	case ECountyEmployeeRole::Salesperson: return TEXT("Salesperson");
	case ECountyEmployeeRole::LotAttendant: return TEXT("Lot Attendant");
	case ECountyEmployeeRole::Mechanic: return TEXT("Mechanic");
	case ECountyEmployeeRole::Cashier: return TEXT("Cashier");
	case ECountyEmployeeRole::Stocker: return TEXT("Stocker");
	case ECountyEmployeeRole::Manager: return TEXT("Manager");
	case ECountyEmployeeRole::Cook: return TEXT("Cook");
	case ECountyEmployeeRole::Server: return TEXT("Server");
	case ECountyEmployeeRole::Cleaner: return TEXT("Cleaner");
	case ECountyEmployeeRole::ReceivingDriver: return TEXT("Receiving Driver");
	case ECountyEmployeeRole::MaintenanceTech: return TEXT("Maintenance Tech");
	case ECountyEmployeeRole::Builder: return TEXT("Builder");
	case ECountyEmployeeRole::Foreman: return TEXT("Foreman");
	case ECountyEmployeeRole::MachineOperator: return TEXT("Machine Operator");
	case ECountyEmployeeRole::Assembler: return TEXT("Assembler");
	case ECountyEmployeeRole::WarehouseWorker: return TEXT("Warehouse Worker");
	case ECountyEmployeeRole::FarmWorker: return TEXT("Farm Worker");
	case ECountyEmployeeRole::Attendant: return TEXT("Attendant");
	case ECountyEmployeeRole::RealEstateAgent: return TEXT("Real Estate Agent");
	case ECountyEmployeeRole::Inspector: return TEXT("Inspector");
	case ECountyEmployeeRole::Receptionist: return TEXT("Receptionist");
	case ECountyEmployeeRole::Clinician: return TEXT("Clinician");
	case ECountyEmployeeRole::Accountant: return TEXT("Accountant");
	case ECountyEmployeeRole::PublicOfficer: return TEXT("Public Officer");
	default: return TEXT("Staff");
	}
}

FString UCountyConstructionSubsystem::GetEmployeeRankDisplayName(const ECountyEmployeeRank Rank)
{
	switch (Rank)
	{
	case ECountyEmployeeRank::Trainee: return TEXT("Trainee");
	case ECountyEmployeeRank::Associate: return TEXT("Associate");
	case ECountyEmployeeRank::Senior: return TEXT("Senior");
	case ECountyEmployeeRank::Lead: return TEXT("Lead");
	default: return TEXT("Associate");
	}
}

int64 UCountyConstructionSubsystem::GetBaseHourlyWageForRoleCents(
	const ECountyEmployeeRole Role, const ECountyEmployeeRank Rank)
{
	int64 Base = 1800; // $18/hr baseline
	switch (Role)
	{
	case ECountyEmployeeRole::Clinician:
	case ECountyEmployeeRole::Accountant:
	case ECountyEmployeeRole::Manager: Base = 3600; break;
	case ECountyEmployeeRole::RealEstateAgent:
	case ECountyEmployeeRole::Foreman:
	case ECountyEmployeeRole::PublicOfficer: Base = 3100; break;
	case ECountyEmployeeRole::Mechanic:
	case ECountyEmployeeRole::Inspector:
	case ECountyEmployeeRole::MachineOperator:
	case ECountyEmployeeRole::Builder: Base = 2600; break;
	case ECountyEmployeeRole::Salesperson:
	case ECountyEmployeeRole::Cook:
	case ECountyEmployeeRole::ReceivingDriver:
	case ECountyEmployeeRole::MaintenanceTech: Base = 2300; break;
	default: Base = 1800; break;
	}
	return Base + static_cast<int64>(Rank) * 600; // +$6/hr expectation per rank tier
}

void UCountyConstructionSubsystem::InitExtendedBusinessTemplates()
{
	auto AddTemplate = [this](
		const TCHAR* Id,
		const TCHAR* Name,
		const TCHAR* Cat,
		ECountyBuildFinishStyle Style,
		int32 HalfW,
		int32 HalfD,
		TArray<ECountyMachineKind> Machines)
	{
		if (Blueprints.ContainsByPredicate([&](const FCountyBuildingTemplate& E) { return E.TemplateId == Id; }))
		{
			return;
		}
		FCountyBuildingTemplate T;
		T.TemplateId = Id;
		T.DisplayName = Name;
		T.Category = Cat;
		for (int32 x = -HalfW; x <= HalfW; ++x)
		{
			for (int32 y = -HalfD; y <= HalfD; ++y)
			{
				T.Modules.Add({x, y, 0, ECountyBuildPieceKind::Foundation, 0, Style});
				T.Modules.Add({x, y, 0, ECountyBuildPieceKind::Roof, 0, Style});
				if (y == -HalfD)
				{
					T.Modules.Add({x, y, 0, (x == 0) ? ECountyBuildPieceKind::DoorFrame : ECountyBuildPieceKind::WindowWall, 0, Style});
				}
				else if (y == HalfD)
				{
					T.Modules.Add({x, y, 0, ECountyBuildPieceKind::Wall, 180, Style});
				}
				if (x == -HalfW)
				{
					T.Modules.Add({x, y, 0, ECountyBuildPieceKind::Wall, 90, Style});
				}
				else if (x == HalfW)
				{
					T.Modules.Add({x, y, 0, ECountyBuildPieceKind::Wall, 270, Style});
				}
			}
		}
		for (int32 i = 0; i < Machines.Num(); ++i)
		{
			const float XOff = -150.0f + (i % 3) * 150.0f;
			const float YOff = -80.0f + (i / 3) * 160.0f;
			T.Machines.Add({FVector(XOff, YOff, 34.0f), 0.0f, Machines[i]});
		}
		Blueprints.Add(T);
	};

	AddTemplate(TEXT("TPL_CarDealership"), TEXT("Car Dealership Showroom"), TEXT("CarDealership"),
		ECountyBuildFinishStyle::SageStorefront, 1, 1, {ECountyMachineKind::UtilityPanel, ECountyMachineKind::PosTerminal, ECountyMachineKind::RepairLift});
	AddTemplate(TEXT("TPL_RetailStore"), TEXT("Retail Corner Store"), TEXT("RetailStore"),
		ECountyBuildFinishStyle::ClassicPlaster, 1, 1, {ECountyMachineKind::UtilityPanel, ECountyMachineKind::StorageRack, ECountyMachineKind::PosTerminal});
	AddTemplate(TEXT("TPL_Restaurant"), TEXT("Enterprise Diner & Kitchen"), TEXT("Restaurant"),
		ECountyBuildFinishStyle::RedBrick, 1, 1, {ECountyMachineKind::UtilityPanel, ECountyMachineKind::WaterNode, ECountyMachineKind::KitchenStation, ECountyMachineKind::PosTerminal});
	AddTemplate(TEXT("TPL_GasStation"), TEXT("Roadside Gas Station"), TEXT("GasStation"),
		ECountyBuildFinishStyle::IndustrialSteel, 1, 1, {ECountyMachineKind::UtilityPanel, ECountyMachineKind::FuelPump, ECountyMachineKind::PosTerminal, ECountyMachineKind::StorageRack});
	AddTemplate(TEXT("TPL_Landlord"), TEXT("Turnkey Rental Duplex"), TEXT("Landlord"),
		ECountyBuildFinishStyle::NaturalCedar, 1, 1, {ECountyMachineKind::UtilityPanel, ECountyMachineKind::WaterNode, ECountyMachineKind::StorageRack});
	AddTemplate(TEXT("TPL_Contractor"), TEXT("Contractor Builder Yard"), TEXT("ContractorBuilder"),
		ECountyBuildFinishStyle::IndustrialSteel, 1, 1, {ECountyMachineKind::UtilityPanel, ECountyMachineKind::LumberCutter, ECountyMachineKind::Workbench});
	AddTemplate(TEXT("TPL_Factory"), TEXT("Automated Manufacturing Hall"), TEXT("Factory"),
		ECountyBuildFinishStyle::IndustrialSteel, 1, 1, {ECountyMachineKind::UtilityPanel, ECountyMachineKind::LumberCutter, ECountyMachineKind::Workbench, ECountyMachineKind::GoodsPacker});
	AddTemplate(TEXT("TPL_Farm"), TEXT("County Farmstead & Barn"), TEXT("Farm"),
		ECountyBuildFinishStyle::NaturalCedar, 1, 1, {ECountyMachineKind::UtilityPanel, ECountyMachineKind::WaterNode, ECountyMachineKind::StorageRack});
	AddTemplate(TEXT("TPL_BotanicalCoop"), TEXT("Licensed Botanical Greenhouse"), TEXT("BotanicalCoop"),
		ECountyBuildFinishStyle::SageStorefront, 1, 1, {ECountyMachineKind::UtilityPanel, ECountyMachineKind::WaterNode, ECountyMachineKind::BotanicalPlanter, ECountyMachineKind::CuringRack});
	AddTemplate(TEXT("TPL_SynthesisLab"), TEXT("Vented Specialty Lab Shell"), TEXT("SynthesisLab"),
		ECountyBuildFinishStyle::SlateConcrete, 1, 1, {ECountyMachineKind::UtilityPanel, ECountyMachineKind::WaterNode, ECountyMachineKind::SynthesisStation, ECountyMachineKind::AirScrubber});
	AddTemplate(TEXT("TPL_Laundromat"), TEXT("Town Coin Laundromat"), TEXT("Laundromat"),
		ECountyBuildFinishStyle::ClassicPlaster, 1, 1, {ECountyMachineKind::UtilityPanel, ECountyMachineKind::WaterNode, ECountyMachineKind::WasherDryer, ECountyMachineKind::PosTerminal});
	AddTemplate(TEXT("TPL_Arcade"), TEXT("Neon Arcade Lounge"), TEXT("Arcade"),
		ECountyBuildFinishStyle::RedBrick, 1, 1, {ECountyMachineKind::UtilityPanel, ECountyMachineKind::ArcadeCabinet, ECountyMachineKind::PosTerminal});
	AddTemplate(TEXT("TPL_RealEstate"), TEXT("County Realty Office"), TEXT("RealEstateBrokerage"),
		ECountyBuildFinishStyle::SageStorefront, 1, 1, {ECountyMachineKind::UtilityPanel, ECountyMachineKind::PosTerminal, ECountyMachineKind::StorageRack});
	AddTemplate(TEXT("TPL_DoctorsOffice"), TEXT("Community Medical Clinic"), TEXT("DoctorsOffice"),
		ECountyBuildFinishStyle::ClassicPlaster, 1, 1, {ECountyMachineKind::UtilityPanel, ECountyMachineKind::WaterNode, ECountyMachineKind::ClinicExamBed, ECountyMachineKind::PosTerminal});
}

void UCountyConstructionSubsystem::SpawnBusinessEntitiesForPlot(FCountyPlotState& Plot)
{
	UWorld* World = GetWorld();
	if (!World || !World->GetPhysicsScene())
	{
		return;
	}
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	const FVector CounterLoc = Plot.CenterWorld + FVector(0.0f, -Plot.SizeCm.Y * 0.34f, 0.0f);
	if (!Plot.Business.CounterActor.IsValid())
	{
		if (ACountyBusinessCounter* Counter = World->SpawnActor<ACountyBusinessCounter>(
			ACountyBusinessCounter::StaticClass(), CounterLoc, FRotator::ZeroRotator, SP))
		{
			Counter->ConfigureCounter(Plot.PlotId, Plot.Business.BusinessType);
			Plot.Business.CounterActor = Counter;
		}
	}
	if (Plot.Business.CounterActor.IsValid())
	{
		int64 IgnCost = 0, IgnRew = 0;
		const FString Label = GetBusinessLoopStepLabel(Plot.Business.BusinessType, Plot.Business.LoopStepIndex, IgnCost, IgnRew);
		Plot.Business.CounterActor->RefreshDisplay(Plot.Business, Label);
	}

	if (!Plot.Business.MentorActor.IsValid())
	{
		const FVector MentorLoc = CounterLoc + FVector(190.0f, -90.0f, 0.0f);
		if (ACountyBusinessMentorNPC* Mentor = World->SpawnActor<ACountyBusinessMentorNPC>(
			ACountyBusinessMentorNPC::StaticClass(), MentorLoc, FRotator(0.0f, 180.0f, 0.0f), SP))
		{
			Mentor->ConfigureForPlot(Plot.PlotId, Plot.Business.BusinessType, Plot.CenterWorld, Plot.DeliveryZoneWorld, CounterLoc);
			Plot.Business.MentorActor = Mentor;
			Mentor->StartGuidedWalkthrough(!GIsAutomationTesting);
		}
	}
}

bool UCountyConstructionSubsystem::SetPlotBusinessType(const FString& PlotId, const ECountyBusinessType Type)
{
	FCountyPlotState* P = FindPlotMutable(PlotId);
	if (!P)
	{
		return false;
	}
	if (const auto* Site = BusinessOperations ? BusinessOperations->site(BusinessIdForPlot(PlotId)) : nullptr;
		Site && Site->next_action != county::sim::BusinessAction::Receive && Type != P->Business.BusinessType)
	{
		PostBanner(TEXT("Complete the current customer order before changing the business type."));
		return false;
	}
	if (P->DealerLotUnit.IsValid() && Type != P->Business.BusinessType)
	{
		PostBanner(TEXT("Complete the held vehicle sale before changing business type."));
		return false;
	}
	if (P->bOwned && Type == P->Business.BusinessType)
	{
		return true;
	}
	P->PendingBusinessType = Type;
	if (!P->bOwned)
	{
		return true;
	}
	P->Business.BusinessType = Type;
	P->Business.CompanyName = FString::Printf(TEXT("%s (%s)"), *P->DisplayName, *GetBusinessDisplayName(Type));
	P->Business.LoopStepIndex = 0;
	P->Business.LoopsCompleted = 0;
	P->Business.TotalRevenueCents = 0;
	P->Business.OperatingExpensesCents = 0;
	P->Business.TotalPayrollCents = 0;
	SyncNpcTownFirmsWithPlayerOwnership();

	if (P->Business.CounterActor.IsValid())
	{
		int64 C = 0, R = 0;
		P->Business.CounterActor->ConfigureCounter(P->PlotId, Type);
		P->Business.CounterActor->RefreshDisplay(P->Business, GetBusinessLoopStepLabel(Type, 0, C, R));
	}
	if (P->Business.MentorActor.IsValid())
	{
		const FVector CounterLoc = P->Business.CounterActor.IsValid()
			? P->Business.CounterActor->GetActorLocation()
			: P->CenterWorld + FVector(0.0f, -P->SizeCm.Y * 0.34f, 0.0f);
		P->Business.MentorActor->ConfigureForPlot(P->PlotId, Type, P->CenterWorld, P->DeliveryZoneWorld, CounterLoc);
		P->Business.MentorActor->StartGuidedWalkthrough(!GIsAutomationTesting);
	}
	PostBanner(FString::Printf(TEXT("%s converted to %s! Coach Jordan updated."), *P->DisplayName, *GetBusinessDisplayName(Type)));
	return true;
}

bool UCountyConstructionSubsystem::ToggleBusinessOpen(const FString& PlotId)
{
	FCountyPlotState* P = FindPlotMutable(PlotId);
	if (!P || !P->bOwned)
	{
		return false;
	}
	P->Business.bIsOpen = !P->Business.bIsOpen;
	if (P->Business.CounterActor.IsValid())
	{
		int64 C = 0, R = 0;
		P->Business.CounterActor->RefreshDisplay(
			P->Business, GetBusinessLoopStepLabel(P->Business.BusinessType, P->Business.LoopStepIndex, C, R));
	}
	PostBanner(FString::Printf(TEXT("%s is now %s!"), *P->Business.CompanyName, P->Business.bIsOpen ? TEXT("OPEN") : TEXT("CLOSED")));
	return true;
}

bool UCountyConstructionSubsystem::AdjustBusinessPriceMultiplier(const FString& PlotId, const float Delta)
{
	FCountyPlotState* P = FindPlotMutable(PlotId);
	if (!P || !P->bOwned) return false;
	P->Business.PriceMultiplier = FMath::Clamp(P->Business.PriceMultiplier + Delta, 0.70f, 1.50f);
	return true;
}

FString UCountyConstructionSubsystem::GetBusinessSignatureDetails(const ECountyBusinessType Type)
{
	switch (Type)
	{
	case ECountyBusinessType::CarDealership:
		return TEXT("Specialties: 10 Showroom Chassis · Financing & Titles · Trade-Ins · Synergy: Workbench + POS Terminal");
	case ECountyBusinessType::RetailStore:
		return TEXT("Specialties: Groceries, Apparel, Hardware & Packaged Goods · Synergy: Storage Racks + POS Terminal");
	case ECountyBusinessType::Restaurant:
		return TEXT("Specialties: Hot Diner Plates, Takeout Orders & Beverage Service · Synergy: Water Node + Kitchen Station");
	case ECountyBusinessType::GasStation:
		return TEXT("Specialties: Fleet Diesel, Octane Fuel Bays & 24h Convenience Snacks · Synergy: Utility Panel + Storage Rack");
	case ECountyBusinessType::Landlord:
		return TEXT("Specialties: Furnished Apartments, Commercial Leases & Utilities · Synergy: Water Node + Interiors");
	case ECountyBusinessType::ContractorBuilder:
		return TEXT("Specialties: Turnkey Build Contracts, Framing & Code Signoffs · Synergy: Lumber Cutter + Workbench");
	case ECountyBusinessType::Factory:
		return TEXT("Specialties: Bulk Furniture Lots, Cut Timber & Crated Exports · Synergy: Lumber Cutter + Goods Packer");
	case ECountyBusinessType::Farm:
		return TEXT("Specialties: Fresh Produce Crates, Livestock Feed & Regional Supply · Synergy: Water Node + Storage Rack");
	case ECountyBusinessType::BotanicalCoop:
		return TEXT("Specialties: Licensed Hydro Cultivars & Cured Batches · Synergy: Water Node + Planter + Curing Rack");
	case ECountyBusinessType::SynthesisLab:
		return TEXT("Specialties: High-Margin Specialty Batches (Requires Air Scrubber) · Synergy: Synthesis Station + Air Scrubber");
	case ECountyBusinessType::Laundromat:
		return TEXT("Specialties: Wash-and-Fold Service, Bulk Commercial Linen & Vending · Synergy: Water Node + POS");
	case ECountyBusinessType::Arcade:
		return TEXT("Specialties: Arcade Tokens, High-Score Tournaments & Prize Counter · Synergy: Utility Panel + POS");
	case ECountyBusinessType::RealEstateBrokerage:
		return TEXT("Specialties: Deed Brokerage, Appraisals & Escrow Closings · Synergy: POS Terminal + Storage Rack");
	case ECountyBusinessType::DoctorsOffice:
		return TEXT("Specialties: Walk-in Triage, Wellness Physicals & Lab Diagnostics · Synergy: Water Node + Medical Stock");
	default:
		return TEXT("Multi-step Enterprise Operation");
	}
}

int32 UCountyConstructionSubsystem::GetPlotMachineSynergyBonusPercent(const FString& PlotId) const
{
	const FCountyPlotState* Plot = FindPlotById(PlotId);
	if (!Plot)
	{
		return 0;
	}
	TSet<ECountyMachineKind> UniqueKinds;
	for (const TWeakObjectPtr<ACountyPlacedMachine>& M : Plot->PlacedMachines)
	{
		if (M.IsValid())
		{
			UniqueKinds.Add(M->GetMachineKind());
		}
	}
	for (const auto& Pair : Plot->MachineStock)
	{
		if (Pair.Value > 0)
		{
			UniqueKinds.Add(Pair.Key);
		}
	}
	int32 Bonus = FMath::Min(35, UniqueKinds.Num() * 7);
	if (Plot->bDeliveryBayUpgraded)
	{
		Bonus += 10;
	}
	return FMath::Clamp(Bonus, 0, 45);
}

bool UCountyConstructionSubsystem::UpgradeBusinessTier(const FString& PlotId)
{
	FCountyPlotState* P = FindPlotMutable(PlotId);
	if (!P || !P->bOwned || P->Business.UpgradeTier >= 3)
	{
		return false;
	}
	const int64 UpgradeCost = (P->Business.UpgradeTier == 1) ? 250000 : 500000;
	if (!DebitPlayer(UpgradeCost, FString::Printf(TEXT("Business Upgrade Tier %d: %s"), P->Business.UpgradeTier + 1, *P->DisplayName)))
	{
		PostBanner(FString::Printf(TEXT("Need $%lld to upgrade %s!"), UpgradeCost / 100, *P->DisplayName));
		return false;
	}
	P->Business.UpgradeTier += 1;
	P->Business.OperatingExpensesCents += UpgradeCost;
	P->Business.QualityRating = FMath::Clamp(P->Business.QualityRating + 12, 0, 100);
	P->Business.Reputation = FMath::Clamp(P->Business.Reputation + 8, 0, 100);
	PlayCountySFX(GetWorld(), TEXT("/Game/County/Audio/SFX/SFX_CashRegister.SFX_CashRegister"), P->CenterWorld, 0.7f);
	PostBanner(FString::Printf(TEXT("Upgraded %s to Tier %d (+25%% Payout & Quality %d%%)!"),
		*P->Business.CompanyName, P->Business.UpgradeTier, P->Business.QualityRating));
	return true;
}

bool UCountyConstructionSubsystem::RunBusinessMarketingCampaign(const FString& PlotId)
{
	FCountyPlotState* P = FindPlotMutable(PlotId);
	if (!P || !P->bOwned)
	{
		return false;
	}
	constexpr int64 CampaignCost = 50000; // $500
	if (!DebitPlayer(CampaignCost, FString::Printf(TEXT("EC 98.7 FM Ad Campaign: %s"), *P->DisplayName)))
	{
		PostBanner(TEXT("Need $500 for Marketing Campaign!"));
		return false;
	}
	P->Business.OperatingExpensesCents += CampaignCost;
	P->Business.MarketingBoostTicks += 10;
	P->Business.CustomerQueueCount += 6;
	P->Business.Reputation = FMath::Clamp(P->Business.Reputation + 4, 0, 100);
	PlayCountySFX(GetWorld(), TEXT("/Game/County/Audio/SFX/SFX_PhoneClick.SFX_PhoneClick"), FVector::ZeroVector, 0.7f);
	PostBanner(FString::Printf(TEXT("EC 98.7 FM Radio Ad LIVE for %s (+6 Customers, +30%% Traffic)!"), *P->Business.CompanyName));
	return true;
}

bool UCountyConstructionSubsystem::ToggleBusinessAutoRestock(const FString& PlotId)
{
	FCountyPlotState* P = FindPlotMutable(PlotId);
	if (!P || !P->bOwned)
	{
		return false;
	}
	P->Business.bAutoRestock = !P->Business.bAutoRestock;
	PostBanner(FString::Printf(TEXT("%s Auto-Restock: %s"), *P->DisplayName, P->Business.bAutoRestock ? TEXT("ON") : TEXT("OFF")));
	return true;
}

bool UCountyConstructionSubsystem::AdvanceBusinessLoopStep(const FString& PlotId, const bool bManualPlayerAction,
	const TOptional<ECountyMachineKind> AtMachine)
{
	FCountyPlotState* P = FindPlotMutable(PlotId);
	if (!P || !P->bOwned || !GetWorld() || GetWorld()->GetNetMode() == NM_Client)
	{
		return false;
	}
	if (P->Business.BusinessType == ECountyBusinessType::CarDealership)
	{
		return AdvanceDealerLot(*P, bManualPlayerAction);
	}
	if (const auto Activity = StockedActivity(P->Business.BusinessType))
	{
		return AdvanceStockedBusiness(*P, *Activity, bManualPlayerAction, AtMachine);
	}
	return AdvanceSpecializedBusiness(*P, bManualPlayerAction, AtMachine);
}

bool UCountyConstructionSubsystem::AdvanceDealerLot(FCountyPlotState& Plot, const bool bManualPlayerAction)
{
	using namespace county::sim;
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client || !PurchasedVehicles || !BusinessOperations)
	{
		return false;
	}
	const int32 Step = Plot.Business.LoopStepIndex;
	if (!bManualPlayerAction && (!Plot.Business.bIsOpen || Step == 2 ||
		(Step == 0 && !Plot.Business.bAutoRestock)))
	{
		return false;
	}

	const auto Now = CurrentSimTime();
	const auto CommandId = VehicleBusinessId(FGuid::NewGuid());
	const FVector Pad = Plot.DeliveryZoneWorld + FVector(0, 0, 45);
	auto RequestDelivery = [this, &Pad, &Plot]() {
		const auto* Spec = DealershipCars.FindByPredicate([](const FCountyDealershipCarSpec& Entry)
			{ return Entry.CarId == TEXT("car_civic_sedan"); });
		if (Spec)
		{
			auto Delivery = *Spec;
			Delivery.VehicleInstanceId = Plot.DealerLotUnit;
			Delivery.bLotInventory = true;
			OnVehiclePurchaseSpawnRequested.Broadcast(Delivery, Pad, FRotator(0, -90, 0));
		}
	};

	if (Step == 0)
	{
		const auto Model = DefinitionId::parse("vehicle.car_civic_sedan");
		const FGuid Guid = FGuid::NewGuid();
		const auto VehicleId = VehicleBusinessId(Guid);
		const auto BulkCost = Money::from_minor_units(350000);
		const auto Asking = Money::from_minor_units(FMath::RoundToInt64(540000.0 * Plot.Business.PriceMultiplier));
		if (!Model || PurchasedVehicles->order({CommandId, PlayerOwnerId, VehicleId, *Model,
				BusinessOperations->snapshot().supplier_wallet, BulkCost, Asking, 0, 100}, Now) != DealerError::None)
		{
			if (bManualPlayerAction) PostBanner(TEXT("The wholesale order could not be funded."));
			return false;
		}
		Plot.DealerLotUnit = Guid;
		Plot.Business.OperatingExpensesCents += BulkCost.minor_units();
		Plot.TestDriveDistanceCm = 0.0f;
		Plot.LastTestDrivePosition.Reset();
		RequestDelivery();
	}
	else
	{
		const auto* Unit = FindPurchasedVehicle(Plot.DealerLotUnit);
		if (!Unit) return false;
		if (Step == 1)
		{
			if (Unit->status == DealerStockStatus::Ordered)
			{
				RequestDelivery();
			}
			if (Unit->status != DealerStockStatus::Delivered || !Plot.DealerDisplayPawn.IsValid() ||
				PurchasedVehicles->list(PlayerOwnerId, Unit->id, Unit->revision, Unit->asking_price) != DealerError::None)
			{
				if (bManualPlayerAction) PostBanner(TEXT("Clear the dealership delivery pad and retry receiving the same unit."));
				return false;
			}
		}
		else
		{
			APawn* DisplayPawn = Plot.DealerDisplayPawn.Get();
			if (!DisplayPawn || DisplayPawn->IsPawnControlled() || DisplayPawn->GetVelocity().SizeSquared() > FMath::Square(30.0f) ||
				FVector::DistSquared2D(DisplayPawn->GetActorLocation(), Pad) > FMath::Square(700.0f) ||
				Plot.TestDriveDistanceCm < 3000.0f)
			{
				if (bManualPlayerAction) PostBanner(TEXT("Drive this inventory unit at least 30 m, then park and exit at its delivery pad."));
				return false;
			}
			if (Step == 3)
			{
				const auto BuyerWallet = BusinessOperations->snapshot().buyer_wallet;
				const auto Buyer = Bank.wallet(BuyerWallet);
				if (!Buyer) return false;
				const DealerCustomer Customer{Buyer->owner_id, BuyerWallet, Unit->asking_price, Unit->asking_price, 0};
				const EntityId QuoteId = VehicleBusinessId(FGuid::NewGuid());
				if (PurchasedVehicles->accept_offer(PlayerOwnerId, QuoteId, Unit->id, Unit->revision, Customer,
						Unit->asking_price, 0, Now) != DealerError::None ||
					PurchasedVehicles->sell({CommandId, PlayerOwnerId, QuoteId}, Now) != DealerError::None)
				{
					if (bManualPlayerAction) PostBanner(TEXT("No funded buyer is available for this quote."));
					return false;
				}
				Plot.Business.TotalRevenueCents += Unit->asking_price.minor_units();
				Plot.Business.LoopsCompleted++;
				Plot.Business.Reputation = FMath::Min(100, Plot.Business.Reputation + 1);
				Plot.DealerLotUnit.Invalidate();
				Plot.DealerDisplayPawn.Reset();
				DisplayPawn->Destroy();
			}
		}
	}

	Plot.Business.LoopStepIndex = (Step + 1) % 4;
	if (Plot.Business.CounterActor.IsValid())
	{
		int64 Cost = 0, Revenue = 0;
		const FString Prompt = GetBusinessLoopStepLabel(Plot.Business.BusinessType, Plot.Business.LoopStepIndex, Cost, Revenue);
		Plot.Business.CounterActor->RefreshDisplay(Plot.Business, Prompt);
	}
	return true;
}

void UCountyConstructionSubsystem::TrackDealerTestDrive(const FGuid& InstanceId, const APawn* DrivenPawn,
	const float DeltaSeconds)
{
	if (!InstanceId.IsValid() || !DrivenPawn || !Cast<APlayerController>(DrivenPawn->GetController()) ||
		!GetWorld() || GetWorld()->GetNetMode() == NM_Client || DeltaSeconds <= 0.0f)
	{
		return;
	}
	for (FCountyPlotState& Plot : Plots)
	{
		if (Plot.DealerLotUnit == InstanceId && Plot.DealerDisplayPawn.Get() == DrivenPawn &&
			Plot.Business.LoopStepIndex == 2)
		{
			const FVector CurrentPosition = DrivenPawn->GetActorLocation();
			if (Plot.LastTestDrivePosition.IsSet())
			{
				const float Distance = FVector::Dist2D(CurrentPosition, Plot.LastTestDrivePosition.GetValue());
				if (Distance <= 15000.0f * FMath::Min(DeltaSeconds, 0.25f))
				{
					Plot.TestDriveDistanceCm = FMath::Min(3100.0f, Plot.TestDriveDistanceCm + Distance);
				}
			}
			Plot.LastTestDrivePosition = CurrentPosition;
			break;
		}
	}
}

FString UCountyConstructionSubsystem::GetBusinessOrderSummary(const FString& PlotId) const
{
	using namespace county::sim;
	if (!BusinessOperations) return {};
	const auto* Site = BusinessOperations->site(BusinessIdForPlot(PlotId));
	const auto* Profile = Site ? business_profile(Site->activity) : nullptr;
	if (!Profile) return {};
	const bool bHasQuote = Site->quoted_price > 0;
	const FString Quote = bHasQuote
		? FString::Printf(TEXT(" · Order value $%.2f"), Site->quoted_price / 100.0)
		: FString();
	return FString::Printf(TEXT("%s on site: %lld · %s ready: %lld%s"),
		UTF8_TO_TCHAR(Profile->input.data()), Site->inputs,
		UTF8_TO_TCHAR(Profile->output.data()), Site->outputs, *Quote);
}

bool UCountyConstructionSubsystem::GetBusinessMachinePrompt(const FString& PlotId, const ECountyMachineKind Kind,
	FText& OutPrompt) const
{
	const FCountyPlotState* Plot = FindPlotById(PlotId);
	if (!Plot || !Plot->bOwned)
	{
		return false;
	}
	bool bBusinessMachine = false;
	for (int32 Step = 1; Step < 4; ++Step)
	{
		bBusinessMachine |= MachineForStep(Plot->Business.BusinessType, Step) == TOptional<ECountyMachineKind>(Kind);
	}
	if (!bBusinessMachine)
	{
		return false;
	}
	int64 Cost = 0, Revenue = 0;
	const int32 CurrentStep = Plot->Business.LoopStepIndex;
	const FString Task = GetBusinessLoopStepLabel(Plot->Business.BusinessType, CurrentStep, Cost, Revenue);
	OutPrompt = FText::FromString(Plot->Business.bIsOpen && MachineForStep(Plot->Business.BusinessType, CurrentStep) == TOptional<ECountyMachineKind>(Kind)
		? FString::Printf(TEXT("E  %s"), *Task)
		: FString::Printf(TEXT("Upcoming work: %s"), *Task));
	return true;
}

bool UCountyConstructionSubsystem::AdvanceStockedBusiness(FCountyPlotState& Plot, const BusinessActivity Activity,
	const bool bManualPlayerAction, const TOptional<ECountyMachineKind> AtMachine)
{
	using namespace county::sim;
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client || !BusinessOperations || !Plot.Business.bIsOpen)
	{
		if (bManualPlayerAction) PostBanner(TEXT("Open the business on server/standalone to run this order."));
		return false;
	}

	const EntityId SiteId = BusinessIdForPlot(Plot.PlotId);
	const BusinessSite* Site = BusinessOperations->site(SiteId);
	if (!Site)
	{
		if (!BusinessOperations->register_site(SiteId, PlayerOwnerId, PlayerWalletId, Activity))
		{
			return false;
		}
		Site = BusinessOperations->site(SiteId);
	}
	else if (Site->activity != Activity && !BusinessOperations->change_activity(SiteId, PlayerOwnerId, Activity))
	{
		return false;
	}

	if (!Site || (!bManualPlayerAction && !Plot.Business.bAutoRestock && Site->next_action == BusinessAction::Receive))
	{
		return false;
	}

	const int32 Step = static_cast<int32>(Site->next_action);
	const TOptional<ECountyMachineKind> RequiredMachine = MachineForStep(Plot.Business.BusinessType, Step);
	if (AtMachine.IsSet() && AtMachine != RequiredMachine)
	{
		PostBanner(TEXT("The current order is at a different workstation."));
		return false;
	}
	if (RequiredMachine && Plot.PlacedMachines.ContainsByPredicate([RequiredMachine](const auto& Machine)
		{ return Machine.IsValid() && Machine->GetMachineKind() == *RequiredMachine; }))
	{
		if (bManualPlayerAction && !AtMachine)
		{
			PostBanner(TEXT("Use the installed workstation to complete this step."));
			return false;
		}
		if (!CheckPlotHasUtilitiesForMachine(Plot.PlotId, *RequiredMachine))
		{
			if (bManualPlayerAction) PostBanner(TEXT("The workstation needs its utilities connected."));
			return false;
		}
	}

	const FString CommandText = FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower);
	const auto CommandId = EntityId::parse(TCHAR_TO_UTF8(*CommandText));
	const auto Now = CurrentSimTime();
	if (!CommandId) return false;
	const BusinessAction Action = Site->next_action;
	const int64 FrozenPrice = Site->quoted_price;
	const int64 Price = FMath::RoundToInt64(Plot.Business.PriceMultiplier * 10000.0);
	const auto Result = BusinessOperations->execute({*CommandId, PlayerOwnerId, SiteId, Site->revision, Action, Price}, Now);
	if (Result.error != BusinessError::None)
	{
		if (bManualPlayerAction)
		{
			switch (Result.error)
			{
			case BusinessError::Busy: PostBanner(TEXT("Work is still in progress. Check this workstation again shortly.")); break;
			case BusinessError::StockExhausted: PostBanner(TEXT("The supplier is out of stock.")); break;
			case BusinessError::PaymentRejected: PostBanner(TEXT("Settlement failed. Check available funds.")); break;
			default: PostBanner(TEXT("This order cannot advance.")); break;
			}
		}
		return false;
	}

	// Existing HUD and quest code reads this view of committed progress.
	Plot.Business.LoopStepIndex = static_cast<int32>(Site->next_action);
	if (Action == BusinessAction::Settle && Plot.Business.LoopsCompleted < MAX_int32)
	{
		++Plot.Business.LoopsCompleted;
	}
	Plot.Business.CustomerQueueCount = Site->next_action == BusinessAction::Settle ? 1 : 0;
	if (Action == BusinessAction::Receive || Action == BusinessAction::Settle)
	{
		const BusinessProfile* Profile = business_profile(Activity);
		const int64 Amount = Action == BusinessAction::Receive ? -Profile->input_price
			: FrozenPrice;
		int64 Cost = 0, Revenue = 0;
		const FString Label = GetBusinessLoopStepLabel(Plot.Business.BusinessType, Step, Cost, Revenue);
		if (Action == BusinessAction::Receive)
		{
			Plot.Business.OperatingExpensesCents += Profile->input_price;
		}
		else
		{
			Plot.Business.TotalRevenueCents += FrozenPrice;
			Plot.Business.Reputation = FMath::Min(100, Plot.Business.Reputation + 1);
		}
		TransactionLog.Insert(FString::Printf(TEXT("%s  %s"),
			*FText::AsNumber(Amount / 100.0).ToString(), *Label), 0);
		if (TransactionLog.Num() > 24) TransactionLog.SetNum(24);
	}

	if (Plot.Business.CounterActor.IsValid())
	{
		int64 Cost = 0, Revenue = 0;
		const FString Label = GetBusinessLoopStepLabel(Plot.Business.BusinessType, Plot.Business.LoopStepIndex, Cost, Revenue);
		Plot.Business.CounterActor->RefreshDisplay(Plot.Business, Label);
	}
	if (bManualPlayerAction)
	{
		const auto Profile = business_profile(Activity);
		PostBanner(FString::Printf(TEXT("%s · %s: %lld · %s: %lld"), *Plot.Business.CompanyName,
			UTF8_TO_TCHAR(Profile->input.data()), Site->inputs, UTF8_TO_TCHAR(Profile->output.data()), Site->outputs));
	}
	return true;
}

bool UCountyConstructionSubsystem::SummonBusinessMentor(const FString& PlotId, const bool bStartTour)
{
	FCountyPlotState* P = FindPlotMutable(PlotId);
	if (!P || !P->bOwned)
	{
		return false;
	}
	SpawnBusinessEntitiesForPlot(*P);
	if (P->Business.MentorActor.IsValid() && bStartTour)
	{
		P->Business.MentorActor->StartGuidedWalkthrough(!GIsAutomationTesting);
	}
	return P->Business.MentorActor.IsValid();
}

FString UCountyConstructionSubsystem::GetActiveMentorSubtitle() const
{
	for (const FCountyPlotState& P : Plots)
	{
		if (P.Business.MentorActor.IsValid())
		{
			const FString Sub = P.Business.MentorActor->GetCurrentSubtitle();
			if (!Sub.IsEmpty())
			{
				return Sub;
			}
		}
	}
	return FString();
}

void UCountyConstructionSubsystem::RefreshCandidatePool()
{
	CandidatePool.Reset();
	static const TCHAR* FirstNames[] = {
		TEXT("Maya"), TEXT("Devon"), TEXT("Elena"), TEXT("Marcus"), TEXT("Sofia"), TEXT("Carter"),
		TEXT("Nadia"), TEXT("Liam"), TEXT("Hannah"), TEXT("Owen"), TEXT("Chloe"), TEXT("Trevor"),
		TEXT("Priya"), TEXT("Gabe"), TEXT("Zoe"), TEXT("Lucas"), TEXT("Avery"), TEXT("Caleb"),
		TEXT("Kendra"), TEXT("Julian"), TEXT("Tess"), TEXT("Mateo"), TEXT("Morgan"), TEXT("Sam")
	};
	static const TCHAR* LastNames[] = {
		TEXT("Reyes"), TEXT("Keller"), TEXT("Brooks"), TEXT("Patel"), TEXT("Vance"), TEXT("Ortiz"),
		TEXT("Chen"), TEXT("Mercer"), TEXT("Hayes"), TEXT("Bennett"), TEXT("Morales"), TEXT("Grant"),
		TEXT("Foster"), TEXT("Kim"), TEXT("Reed"), TEXT("Diaz"), TEXT("Shaw"), TEXT("Cole"),
		TEXT("Price"), TEXT("Sato"), TEXT("Warren"), TEXT("Bryant"), TEXT("Quinn"), TEXT("Hart")
	};

	const int32 NumRoles = static_cast<int32>(ECountyEmployeeRole::Count);
	for (int32 r = 0; r < NumRoles; ++r)
	{
		const ECountyEmployeeRole Role = static_cast<ECountyEmployeeRole>(r);
		FCountyEmployeeRecord Cand;
		Cand.EmployeeId = FString::Printf(TEXT("EMP-%04llu"), EmployeeCounter++);
		Cand.FullName = FString::Printf(TEXT("%s %s"), FirstNames[r % 24], LastNames[(r * 7) % 24]);
		Cand.Role = Role;
		Cand.Rank = ECountyEmployeeRank::Trainee;
		Cand.Skill = 28 + ((r * 11) % 35);
		Cand.ExpectedWageCents = GetBaseHourlyWageForRoleCents(Role, Cand.Rank);
		Cand.HourlyWageCents = Cand.ExpectedWageCents;
		Cand.Happiness = 78;
		CandidatePool.Add(Cand);
	}
}

bool UCountyConstructionSubsystem::HireEmployee(const FString& CandidateId, const FString& PlotId)
{
	const FCountyPlotState* Plot = FindPlotById(PlotId);
	if (!Plot || !Plot->bOwned || !GetWorld() || GetWorld()->GetNetMode() == NM_Client)
	{
		PostBanner(TEXT("Buy a business plot on server/standalone before hiring staff."));
		return false;
	}
	const int32 Idx = CandidatePool.IndexOfByPredicate([&](const FCountyEmployeeRecord& C) { return C.EmployeeId == CandidateId; });
	if (Idx == INDEX_NONE)
	{
		return false;
	}

	FCountyEmployeeRecord Rec = CandidatePool[Idx];
	if (!BusinessOperations || !BusinessOperations->hire(
		WorkerBusinessId(Rec.EmployeeId), PlayerOwnerId, PlayerWalletId, BusinessIdForPlot(PlotId)))
	{
		return false;
	}
	CandidatePool.RemoveAt(Idx);
	Rec.AssignedPlotId = PlotId;
	Rec.Happiness = 82;
	Rec.UnhappyTicks = 0;
	Rec.MoodBanner = TEXT("Excited to Start");

	if (UWorld* World = GetWorld(); World && World->GetPhysicsScene())
	{
		const int32 N = HiredEmployees.Num();
		const FVector SpawnLoc = Plot->CenterWorld + FVector(-220.0f + (N % 4) * 140.0f, -200.0f + (N / 4) * 120.0f, 0.0f);
		FActorSpawnParameters SP;
		SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ACountyEmployeeCharacter* Actor = World->SpawnActor<ACountyEmployeeCharacter>(
			ACountyEmployeeCharacter::StaticClass(), SpawnLoc, FRotator::ZeroRotator, SP))
		{
			const FVector CounterLoc = Plot->Business.CounterActor.IsValid()
				? Plot->Business.CounterActor->GetActorLocation()
				: Plot->CenterWorld;
			Actor->ConfigureEmployee(Rec, Plot->CenterWorld, CounterLoc);
			Actor->ShowSpeechReaction(TEXT("Ready to work, Boss!"));
			Rec.WorldActor = Actor;
		}
	}

	HiredEmployees.Add(Rec);
	PlayCountySFX(GetWorld(), TEXT("/Game/County/Audio/SFX/SFX_PhoneClick.SFX_PhoneClick"), FVector::ZeroVector, 0.65f);
	PostBanner(FString::Printf(TEXT("Hired %s as %s at %s ($%lld/hr)!"),
		*Rec.FullName, *GetEmployeeRoleDisplayName(Rec.Role), *Plot->DisplayName, Rec.HourlyWageCents / 100));

	if (CandidatePool.Num() < 8)
	{
		RefreshCandidatePool();
	}
	return true;
}

bool UCountyConstructionSubsystem::HireEmployeeByRole(const ECountyEmployeeRole Role, const FString& PlotId)
{
	for (const FCountyEmployeeRecord& Cand : CandidatePool)
	{
		if (Cand.Role == Role)
		{
			return HireEmployee(Cand.EmployeeId, PlotId);
		}
	}
	RefreshCandidatePool();
	for (const FCountyEmployeeRecord& Cand : CandidatePool)
	{
		if (Cand.Role == Role)
		{
			return HireEmployee(Cand.EmployeeId, PlotId);
		}
	}
	return false;
}

bool UCountyConstructionSubsystem::FireEmployee(const FString& EmployeeId)
{
	const int32 Idx = HiredEmployees.IndexOfByPredicate([&](const FCountyEmployeeRecord& E) { return E.EmployeeId == EmployeeId; });
	if (Idx == INDEX_NONE) return false;

	if (!BusinessOperations || !BusinessOperations->terminate(WorkerBusinessId(EmployeeId), PlayerOwnerId))
	{
		return false;
	}
	const FString EmpName = HiredEmployees[Idx].FullName;
	if (HiredEmployees[Idx].WorldActor.IsValid())
	{
		HiredEmployees[Idx].WorldActor->Destroy();
	}
	HiredEmployees.RemoveAt(Idx);
	PostBanner(FString::Printf(TEXT("Terminated employment of %s."), *EmpName));
	return true;
}

bool UCountyConstructionSubsystem::PraiseEmployee(const FString& EmployeeId)
{
	for (FCountyEmployeeRecord& E : HiredEmployees)
	{
		if (E.EmployeeId == EmployeeId)
		{
			const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
			if (Now - E.LastPraisedWorldTime < 6.0f && !GIsAutomationTesting)
			{
				PostBanner(FString::Printf(TEXT("%s appreciates it, give them a moment!"), *E.FullName));
				return false;
			}
			E.LastPraisedWorldTime = Now;
			E.Happiness = FMath::Clamp(E.Happiness + 14, 0, 100);
			E.UnhappyTicks = 0;
			E.MoodBanner = TEXT("Praised!");
			if (E.WorldActor.IsValid())
			{
				E.WorldActor->ShowSpeechReaction(TEXT("Thanks Boss! Feels great!"));
				E.WorldActor->UpdateFromRecord(E);
			}
			PostBanner(FString::Printf(TEXT("Praised %s -> Morale %d%%!"), *E.FullName, E.Happiness));
			return true;
		}
	}
	return false;
}

bool UCountyConstructionSubsystem::PromoteEmployee(const FString& EmployeeId)
{
	for (FCountyEmployeeRecord& E : HiredEmployees)
	{
		if (E.EmployeeId == EmployeeId)
		{
			if (E.Rank == ECountyEmployeeRank::Lead)
			{
				PostBanner(FString::Printf(TEXT("%s is already at Lead rank!"), *E.FullName));
				return false;
			}
			E.Rank = static_cast<ECountyEmployeeRank>(static_cast<uint8>(E.Rank) + 1);
			E.ExpectedWageCents = GetBaseHourlyWageForRoleCents(E.Role, E.Rank);
			E.Skill = FMath::Clamp(E.Skill + 8, 0, 100);
			E.Happiness = FMath::Clamp(E.Happiness + 16, 0, 100);
			E.UnhappyTicks = 0;
			E.MoodBanner = TEXT("Promoted!");
			if (E.WorldActor.IsValid())
			{
				E.WorldActor->ShowSpeechReaction(TEXT("Promoted! Won't let you down!"));
				E.WorldActor->UpdateFromRecord(E);
			}
			PlayCountySFX(GetWorld(), TEXT("/Game/County/Audio/SFX/SFX_MachineReady.SFX_MachineReady"), FVector::ZeroVector, 0.55f);
			PostBanner(FString::Printf(TEXT("Promoted %s to %s (Fair Pay now $%lld/hr)"),
				*E.FullName, *GetEmployeeRankDisplayName(E.Rank), E.ExpectedWageCents / 100));
			return true;
		}
	}
	return false;
}

bool UCountyConstructionSubsystem::DemoteEmployee(const FString& EmployeeId)
{
	for (FCountyEmployeeRecord& E : HiredEmployees)
	{
		if (E.EmployeeId == EmployeeId)
		{
			if (E.Rank == ECountyEmployeeRank::Trainee)
			{
				E.Happiness = FMath::Clamp(E.Happiness - 25, 0, 100);
			}
			else
			{
				E.Rank = static_cast<ECountyEmployeeRank>(static_cast<uint8>(E.Rank) - 1);
				E.ExpectedWageCents = GetBaseHourlyWageForRoleCents(E.Role, E.Rank);
				E.Happiness = FMath::Clamp(E.Happiness - 24, 0, 100);
			}
			E.MoodBanner = TEXT("Demoted");
			if (E.WorldActor.IsValid())
			{
				E.WorldActor->ShowSpeechReaction(TEXT("Ouch... that stings."));
				E.WorldActor->UpdateFromRecord(E);
			}
			PostBanner(FString::Printf(TEXT("Demoted %s -> Morale dropped to %d%%!"), *E.FullName, E.Happiness));
			if (E.Happiness <= 5)
			{
				StepEmployeeMoraleAndPayroll(0.25f);
			}
			return true;
		}
	}
	return false;
}

bool UCountyConstructionSubsystem::AdjustEmployeeWage(const FString& EmployeeId, const int64 DeltaCents)
{
	for (FCountyEmployeeRecord& E : HiredEmployees)
	{
		if (E.EmployeeId == EmployeeId)
		{
			E.HourlyWageCents = FMath::Max(500LL, E.HourlyWageCents + DeltaCents); // $5/hr minimum floor clamp
			if (DeltaCents > 0)
			{
				E.Happiness = FMath::Clamp(E.Happiness + 8, 0, 100);
				E.MoodBanner = TEXT("Got a Raise");
			}
			else if (DeltaCents < 0)
			{
				E.Happiness = FMath::Clamp(E.Happiness - 10, 0, 100);
				E.MoodBanner = TEXT("Pay Cut");
			}
			if (E.WorldActor.IsValid())
			{
				E.WorldActor->UpdateFromRecord(E);
			}
			return true;
		}
	}
	return false;
}

bool UCountyConstructionSubsystem::MatchEmployeeFairWage(const FString& EmployeeId)
{
	for (FCountyEmployeeRecord& E : HiredEmployees)
	{
		if (E.EmployeeId == EmployeeId)
		{
			E.HourlyWageCents = E.ExpectedWageCents;
			E.Happiness = FMath::Clamp(E.Happiness + 10, 0, 100);
			E.UnhappyTicks = 0;
			E.MoodBanner = TEXT("Fairly Paid");
			if (E.WorldActor.IsValid())
			{
				E.WorldActor->UpdateFromRecord(E);
			}
			return true;
		}
	}
	return false;
}

void UCountyConstructionSubsystem::StepEmployeeMoraleAndPayroll(const float SimHours)
{
	if (!BusinessOperations || !GetWorld() || GetWorld()->GetNetMode() == NM_Client ||
		!FMath::IsFinite(SimHours) || SimHours <= 0.0f || SimHours > 24.0f)
	{
		return;
	}
	const auto Now = CurrentSimTime();
	TArray<int32> QuittingIndices;
	for (int32 i = 0; i < HiredEmployees.Num(); ++i)
	{
		FCountyEmployeeRecord& E = HiredEmployees[i];
		const int64 PayAmount = FMath::RoundToInt64(static_cast<double>(E.HourlyWageCents) * SimHours);
		const auto Payment = BusinessOperations->pay_worker(
			VehicleBusinessId(FGuid::NewGuid()), PlayerOwnerId, WorkerBusinessId(E.EmployeeId), PayAmount, Now);
		const bool bPaid = Payment.error == county::sim::BankError::None;
		if (bPaid)
		{
			TransactionLog.Insert(FString::Printf(TEXT("-$%lld  Payroll: %s"), PayAmount / 100, *E.FullName), 0);
			if (TransactionLog.Num() > 24) TransactionLog.SetNum(24);
		}
		if (FCountyPlotState* Plot = FindPlotMutable(E.AssignedPlotId))
		{
			if (bPaid) Plot->Business.TotalPayrollCents += PayAmount;
		}

		// Evaluate Happiness from wage fairness per NPC-03!
		if (!bPaid)
		{
			E.Happiness = FMath::Clamp(E.Happiness - 30, 0, 100);
			E.MoodBanner = TEXT("Unpaid!");
		}
		else if (E.HourlyWageCents < (E.ExpectedWageCents * 75) / 100)
		{
			E.Happiness = FMath::Clamp(E.Happiness - 18, 0, 100);
			E.MoodBanner = TEXT("Severely Underpaid!");
		}
		else if (E.HourlyWageCents < E.ExpectedWageCents)
		{
			E.Happiness = FMath::Clamp(E.Happiness - 8, 0, 100);
			E.MoodBanner = TEXT("Underpaid");
		}
		else if (E.HourlyWageCents >= (E.ExpectedWageCents * 120) / 100)
		{
			E.Happiness = FMath::Clamp(E.Happiness + 5, 0, 100);
			E.MoodBanner = TEXT("Generous Pay");
		}
		else
		{
			E.Happiness = FMath::Clamp(E.Happiness + 1, 0, 100);
			E.MoodBanner = TEXT("Steady");
		}

		// Deterministic NPC-03 skill curve: gain = max(1, floor(4 * (100 - skill) / 100))
		const int32 Gain = FMath::Max(1, (4 * (100 - E.Skill)) / 100);
		E.Skill = FMath::Clamp(E.Skill + Gain, 0, 100);

		if (E.Happiness <= 15)
		{
			++E.UnhappyTicks;
			if (E.UnhappyTicks >= 2 || E.Happiness <= 5)
			{
				QuittingIndices.Add(i);
				continue;
			}
		}
		else
		{
			E.UnhappyTicks = 0;
		}

		if (E.WorldActor.IsValid())
		{
			E.WorldActor->UpdateFromRecord(E);
		}
	}

	// Process quits from highest index down
	for (int32 q = QuittingIndices.Num() - 1; q >= 0; --q)
	{
		const int32 Idx = QuittingIndices[q];
		const FString Name = HiredEmployees[Idx].FullName;
		const FString RoleName = GetEmployeeRoleDisplayName(HiredEmployees[Idx].Role);
		(void)BusinessOperations->terminate(WorkerBusinessId(HiredEmployees[Idx].EmployeeId), PlayerOwnerId);
		if (HiredEmployees[Idx].WorldActor.IsValid())
		{
			HiredEmployees[Idx].WorldActor->Destroy();
		}
		HiredEmployees.RemoveAt(Idx);
		PostBanner(FString::Printf(TEXT("QUIT NOTICE: %s (%s) got too unhappy and QUIT!"), *Name, *RoleName));
	}
}

void UCountyConstructionSubsystem::TickBusinessesAndEmployees(const float DeltaTime)
{
	EmployeePayrollAccum += DeltaTime;
	if (EmployeePayrollAccum >= 10.0f)
	{
		EmployeePayrollAccum = 0.0f;
		if (HiredEmployees.Num() > 0)
		{
			StepEmployeeMoraleAndPayroll(1.0f);
		}
	}

	// Staffed Open businesses automatically run customer loop steps over time!
	for (FCountyPlotState& Plot : Plots)
	{
		if (!Plot.bOwned || !Plot.Business.bIsOpen)
		{
			continue;
		}
		int32 StaffOnPlot = 0;
		for (const FCountyEmployeeRecord& E : HiredEmployees)
		{
			if (E.AssignedPlotId == Plot.PlotId) ++StaffOnPlot;
		}
		if (StaffOnPlot <= 0)
		{
			continue;
		}
		const float SpeedMult = (1.0f + StaffOnPlot * 0.35f) * (1.0f + (Plot.Business.UpgradeTier - 1) * 0.22f)
			* (Plot.Business.MarketingBoostTicks > 0 ? 1.30f : 1.0f);
		Plot.Business.AutoWorkAccum += DeltaTime * SpeedMult;
		if (Plot.Business.AutoWorkAccum >= 6.5f)
		{
			Plot.Business.AutoWorkAccum = 0.0f;
			AdvanceBusinessLoopStep(Plot.PlotId, false);
		}
	}

	// Simulate all NPC-run Town Firms for business types the player does NOT currently own!
	NpcTownSimAccum += DeltaTime;
	if (NpcTownSimAccum >= 5.0f)
	{
		NpcTownSimAccum = 0.0f;
		StepNpcTownFirms(5.0f);
	}

	StepCustomerSimulation(DeltaTime);
}

void UCountyConstructionSubsystem::InitNpcTownFirms()
{
	NpcTownFirms.Reset();
	auto AddFirm = [this](const TCHAR* Id, const TCHAR* Name, const TCHAR* Owner, ECountyBusinessType Type,
		int32 Staff, int64 ContractPayCents, const TCHAR* Summary)
	{
		FCountyNpcTownFirm F;
		F.FirmId = Id;
		F.FirmName = Name;
		F.OwnerNpcName = Owner;
		F.BusinessType = Type;
		F.bNpcActivelyRunning = true;
		F.NpcStaffCount = Staff;
		F.Reputation = 64 + (NpcTownFirms.Num() % 18);
		F.WholesaleContractPayoutCents = ContractPayCents;
		F.SpecialtySummary = Summary;
		if (const auto Activity = StockedActivity(Type); Activity && BusinessOperations)
		{
			const auto FirmOwner = NamedBusinessId(F.FirmId + TEXT(".owner"));
			const auto FirmWallet = NamedBusinessId(F.FirmId + TEXT(".wallet"));
			(void)Bank.open_wallet(FirmWallet, FirmOwner, "company");
			(void)Bank.opening_balance(NamedBusinessId(F.FirmId + TEXT(".capital")), FirmOwner,
				FirmWallet, 1000000, "Initial NPC business capital", county::sim::SimTime{});
			(void)BusinessOperations->register_site(BusinessIdForPlot(F.FirmId), FirmOwner, FirmWallet, *Activity);
		}
		NpcTownFirms.Add(F);
	};

	AddFirm(TEXT("NPC-FIRM-01"), TEXT("Heartland Auto Mall"), TEXT("Arthur Pendelton"), ECountyBusinessType::CarDealership, 5, 165000, TEXT("County sedan & truck sales"));
	AddFirm(TEXT("NPC-FIRM-02"), TEXT("Main Street General"), TEXT("Rosa Morales"), ECountyBusinessType::RetailStore, 4, 42000, TEXT("Everyday groceries & supplies"));
	AddFirm(TEXT("NPC-FIRM-03"), TEXT("Route 98 Diner"), TEXT("Clara Jenkins"), ECountyBusinessType::Restaurant, 4, 38000, TEXT("Hot plate lunches & coffee"));
	AddFirm(TEXT("NPC-FIRM-04"), TEXT("Enterprise Fuel & Mart"), TEXT("Dale Kowalski"), ECountyBusinessType::GasStation, 3, 72000, TEXT("24h pumps & travel snacks"));
	AddFirm(TEXT("NPC-FIRM-05"), TEXT("Civic Housing Trust"), TEXT("Evelyn Vance"), ECountyBusinessType::Landlord, 3, 55000, TEXT("Midtown duplex leasing"));
	AddFirm(TEXT("NPC-FIRM-06"), TEXT("Summit Civil Builders"), TEXT("Hector Ortiz"), ECountyBusinessType::ContractorBuilder, 6, 130000, TEXT("Municipal framing & concrete"));
	AddFirm(TEXT("NPC-FIRM-07"), TEXT("County Wood & Steel"), TEXT("Nolan Greer"), ECountyBusinessType::Factory, 7, 110000, TEXT("Prefab boards & crated goods"));
	AddFirm(TEXT("NPC-FIRM-08"), TEXT("Greenvalley Family Farms"), TEXT("Miriam Cho"), ECountyBusinessType::Farm, 5, 48000, TEXT("Raw produce & harvest grain"));
	AddFirm(TEXT("NPC-FIRM-09"), TEXT("Verified Botanicals Co."), TEXT("Julian Reed"), ECountyBusinessType::BotanicalCoop, 3, 95000, TEXT("Licensed greenhouse crop lots"));
	AddFirm(TEXT("NPC-FIRM-10"), TEXT("Back-Alley Chem Collective"), TEXT("Unknown Broker"), ECountyBusinessType::SynthesisLab, 2, 180000, TEXT("Underground synthetic lots"));
	AddFirm(TEXT("NPC-FIRM-11"), TEXT("Soapbox Spin & Wash"), TEXT("Tessa Navarro"), ECountyBusinessType::Laundromat, 2, 32000, TEXT("Commercial linen & dry clean"));
	AddFirm(TEXT("NPC-FIRM-12"), TEXT("Neon Pixel Arcade"), TEXT("Miles Bennett"), ECountyBusinessType::Arcade, 3, 40000, TEXT("Cabinet tokens & leagues"));
	AddFirm(TEXT("NPC-FIRM-13"), TEXT("Keystone Realty Group"), TEXT("Patricia Shaw"), ECountyBusinessType::RealEstateBrokerage, 4, 155000, TEXT("Deed escrow & lot listings"));
	AddFirm(TEXT("NPC-FIRM-14"), TEXT("Mercy Creek Clinic"), TEXT("Dr. Samuel Patel"), ECountyBusinessType::DoctorsOffice, 5, 88000, TEXT("Outpatient triage & wellness"));
	SyncNpcTownFirmsWithPlayerOwnership();
}

void UCountyConstructionSubsystem::SyncNpcTownFirmsWithPlayerOwnership()
{
	TSet<ECountyBusinessType> PlayerOwnedTypes;
	for (const FCountyPlotState& Plot : Plots)
	{
		if (Plot.bOwned)
		{
			PlayerOwnedTypes.Add(Plot.Business.BusinessType);
		}
	}
	for (FCountyNpcTownFirm& Firm : NpcTownFirms)
	{
		// NPC runs the town business whenever NO player owns a plot of that type!
		Firm.bNpcActivelyRunning = !PlayerOwnedTypes.Contains(Firm.BusinessType);
	}
}

void UCountyConstructionSubsystem::StepNpcTownFirms(const float SimSeconds)
{
	using namespace county::sim;
	if (SimSeconds <= 0.0f || !GetWorld() || GetWorld()->GetNetMode() == NM_Client || !BusinessOperations)
	{
		return;
	}
	SyncNpcTownFirmsWithPlayerOwnership();
	const auto Now = CurrentSimTime();
	for (FCountyNpcTownFirm& Firm : NpcTownFirms)
	{
		const auto Id = BusinessIdForPlot(Firm.FirmId);
		const auto* Site = Firm.bNpcActivelyRunning ? BusinessOperations->site(Id) : nullptr;
		if (!Site) continue;
		const auto Before = Site->cycles;
		const auto Result = BusinessOperations->execute(
			{VehicleBusinessId(FGuid::NewGuid()), Site->owner, Id, Site->revision, Site->next_action}, Now);
		if (Result.error == BusinessError::None && Site->cycles != Before)
		{
			Firm.DailyCustomersServed = static_cast<int32>(FMath::Min<int64>(Site->cycles, MAX_int32));
			Firm.DailyRevenueCents = Site->revenue;
		}
	}
}

FString UCountyConstructionSubsystem::GetNpcFirmSupplyPrompt(const FCountyNpcTownFirm& Firm) const
{
	const auto Activity = StockedActivity(Firm.BusinessType);
	if (!Activity || !Firm.bNpcActivelyRunning || !BusinessOperations)
	{
		return {};
	}
	const auto* Site = BusinessOperations->site(BusinessIdForPlot(Firm.FirmId));
	if (!Site || Site->prepaid_inputs != 0) return {};
	const auto* Profile = county::sim::business_profile(*Activity);
	const FCountyCatalogItemSpec* Item = ProductCatalog.FindByPredicate([Profile](const FCountyCatalogItemSpec& Entry)
		{ return Entry.ItemId == UTF8_TO_TCHAR(Profile->input_id.data()); });
	return Item ? FString::Printf(TEXT("Deliver %lld × %s (+$%lld)"), Profile->input_units,
		*Item->DisplayName, Profile->input_price / 100) : FString();
}

bool UCountyConstructionSubsystem::FulfillNpcFirmSupplyContract(const FString& FirmId)
{
	using namespace county::sim;
	FCountyNpcTownFirm* Firm = NpcTownFirms.FindByPredicate([&](const FCountyNpcTownFirm& F) { return F.FirmId == FirmId; });
	if (!Firm || !Firm->bNpcActivelyRunning || !BusinessOperations || !GetWorld() || GetWorld()->GetNetMode() == NM_Client)
	{
		return false;
	}
	const auto Activity = StockedActivity(Firm->BusinessType);
	if (!Activity) return false;
	const auto* Profile = business_profile(*Activity);
	int32* Owned = PlayerCatalogStock.Find(UTF8_TO_TCHAR(Profile->input_id.data()));
	if (!Owned || *Owned < Profile->input_units)
	{
		PostBanner(FString::Printf(TEXT("Bring %lld × %s from the catalog inventory."),
			Profile->input_units, UTF8_TO_TCHAR(Profile->input.data())));
		return false;
	}

	const SimTime Now = CurrentSimTime();
	if (!BusinessOperations->supply_inputs(VehicleBusinessId(FGuid::NewGuid()), PlayerOwnerId, PlayerWalletId,
		BusinessIdForPlot(FirmId), Profile->input_id, Profile->input_units, Now))
	{
		PostBanner(TEXT("The firm has a delivery waiting or cannot fund this contract."));
		return false;
	}
	*Owned -= static_cast<int32>(Profile->input_units);
	TransactionLog.Insert(FString::Printf(TEXT("+$%lld  Delivered supplies to %s"),
		Profile->input_price / 100, *Firm->FirmName), 0);
	if (TransactionLog.Num() > 24) TransactionLog.SetNum(24);
	PostBanner(FString::Printf(TEXT("Delivered supplies to %s."), *Firm->FirmName));
	return true;
}

void UCountyConstructionSubsystem::InitDealershipAndProductCatalog()
{
	DealershipCars.Reset();
	auto AddCar = [this](const TCHAR* Id, const TCHAR* Name, const TCHAR* Cat, const int64 PriceCents,
		const int32 HP, const int32 VarIdx, const FLinearColor Col, const TCHAR* Hint, const bool bSpecialOrder)
	{
		FCountyDealershipCarSpec C;
		C.CarId = Id;
		C.DisplayName = Name;
		C.Category = Cat;
		C.bSpecialOrder = bSpecialOrder;
		C.PriceCents = PriceCents;
		C.Horsepower = HP;
		C.VariantIndex = VarIdx;
		C.PaintColor = Col;
		C.ChassisHint = Hint;
		DealershipCars.Add(C);
	};

	// Public sports and utility showroom: 8 sport models and 9 useful personal/work vehicles.
	AddCar(TEXT("car_county_compact"),    TEXT("County Civic Compact"),         TEXT("Starter"),      650000, 125,  0, FLinearColor(0.28f, 0.46f, 0.68f, 1.0f), TEXT("CitySport02"), false);
	AddCar(TEXT("car_trail_buggy"),       TEXT("County Trail 4x4"),             TEXT("Utility"),     1250000, 195,  0, FLinearColor(0.54f, 0.48f, 0.30f, 1.0f), TEXT("OffroadBuggy"), false);
	AddCar(TEXT("car_apex_coupe"),        TEXT("Apex GT Sports Coupe"),         TEXT("Sport"),       4200000, 440,  1, FLinearColor(0.78f, 0.08f, 0.08f, 1.0f), TEXT("SportsCar"), false);
	AddCar(TEXT("car_midnight_gt"),       TEXT("Midnight Track GT"),            TEXT("Sport"),       5800000, 560,  2, FLinearColor(0.08f, 0.09f, 0.11f, 1.0f), TEXT("CitySport05"), false);
	AddCar(TEXT("car_gold_roadster"),     TEXT("Gold Coast Touring Coupe"),     TEXT("Sport"),       4950000, 465,  3, FLinearColor(0.84f, 0.64f, 0.18f, 1.0f), TEXT("CitySport07"), false);
	AddCar(TEXT("car_cargo_van"),         TEXT("Enterprise High-Roof Van"),    TEXT("Utility"),     2850000, 275,  4, FLinearColor(0.92f, 0.93f, 0.95f, 1.0f), TEXT("CargoVan"), false);
	AddCar(TEXT("car_buildmart_van"),     TEXT("BuildMart Utility Van"),       TEXT("Utility"),     3100000, 290,  5, FLinearColor(0.92f, 0.40f, 0.06f, 1.0f), TEXT("CityVan01"), false);
	AddCar(TEXT("car_civic_sedan"),       TEXT("Civic Commuter Sport Sedan"),  TEXT("Sport"),       1850000, 205,  6, FLinearColor(0.68f, 0.72f, 0.77f, 1.0f), TEXT("CitySport02"), false);
	AddCar(TEXT("car_rancher_pickup"),    TEXT("Rancher Work Truck"),           TEXT("Utility"),     3400000, 345,  7, FLinearColor(0.14f, 0.42f, 0.22f, 1.0f), TEXT("CityTruck04"), false);
	AddCar(TEXT("car_overland_suv"),      TEXT("Overland Family SUV"),          TEXT("Utility"),     3650000, 320,  8, FLinearColor(0.12f, 0.24f, 0.56f, 1.0f), TEXT("FabSUV"), false);
	AddCar(TEXT("car_interceptor"),       TEXT("Pinnacle Sport Sedan"),          TEXT("Sport"),       4400000, 480,  9, FLinearColor(0.10f, 0.12f, 0.16f, 1.0f), TEXT("CitySport03"), false);
	AddCar(TEXT("car_townline_hatch"),    TEXT("Townline Sport Hatch"),         TEXT("Sport"),       2390000, 205, 10, FLinearColor(0.18f, 0.42f, 0.78f, 1.0f), TEXT("FabHatchback"), false);
	AddCar(TEXT("car_roadline_sport"),    TEXT("Roadline Performance Coupe"),   TEXT("Sport"),       4680000, 425, 11, FLinearColor(0.78f, 0.12f, 0.08f, 1.0f), TEXT("FabSportsCar"), false);
	AddCar(TEXT("car_workhorse_pickup"),  TEXT("Workhorse 4x4 Pickup"),          TEXT("Utility"),     3280000, 310, 12, FLinearColor(0.20f, 0.38f, 0.22f, 1.0f), TEXT("FabPickup"), false);
	AddCar(TEXT("car_enterprise_box"),    TEXT("Enterprise Box Truck"),         TEXT("Utility"),     4250000, 250, 13, FLinearColor(0.82f, 0.84f, 0.86f, 1.0f), TEXT("FabBoxTruck"), false);
	AddCar(TEXT("car_enterprise_flatbed"),TEXT("Enterprise Flatbed"),           TEXT("Utility"),     3980000, 285, 14, FLinearColor(0.36f, 0.40f, 0.34f, 1.0f), TEXT("FabFlatbed"), false);
	AddCar(TEXT("car_track_special"),     TEXT("County Apex Track Special"),    TEXT("Sport"),       5350000, 515, 15, FLinearColor(0.50f, 0.10f, 0.72f, 1.0f), TEXT("CitySport06"), false);
	AddCar(TEXT("car_metro_van"),         TEXT("Metro Delivery Van"),           TEXT("Utility"),     3250000, 300, 16, FLinearColor(0.84f, 0.88f, 0.92f, 1.0f), TEXT("CityVan09"), false);

	// Heavy county fleet bodies remain contract special orders, outside the retail display pads.
	AddCar(TEXT("fleet_county_semi"),     TEXT("County Freight Semi"),          TEXT("County Fleet"), 14500000, 450, 17, FLinearColor(0.24f, 0.30f, 0.38f, 1.0f), TEXT("CitySemi08"), true);
	AddCar(TEXT("fleet_county_bus"),      TEXT("County Transit Bus"),            TEXT("County Fleet"), 11800000, 320, 18, FLinearColor(0.20f, 0.38f, 0.72f, 1.0f), TEXT("CityBus10"), true);
	AddCar(TEXT("fleet_county_refuse"),   TEXT("County Refuse Truck"),           TEXT("County Fleet"), 13200000, 360, 19, FLinearColor(0.18f, 0.42f, 0.22f, 1.0f), TEXT("CityRefuse11"), true);

	// Seed ALL 24 Starter Product Catalog items from Docs/plan/ITEM_CATALOG.md (CAT-02)
	ProductCatalog.Reset();
	auto AddItem = [this](const TCHAR* Id, const TCHAR* Name, const TCHAR* Cat, const TCHAR* Unit,
		const int64 PriceCents, const int32 Stack, const TCHAR* Tags)
	{
		FCountyCatalogItemSpec S;
		S.ItemId = Id;
		S.DisplayName = Name;
		S.Category = Cat;
		S.TradeUnit = Unit;
		S.UnitPriceCents = PriceCents;
		S.StackLimit = Stack;
		S.Tags = Tags;
		ProductCatalog.Add(S);
	};

	AddItem(TEXT("item.raw_food"),          TEXT("Raw Food Produce"),      TEXT("Food & Farm"),    TEXT("crate"),   400,  20, TEXT("farm, perishable, restaurant"));
	AddItem(TEXT("item.packaged_food"),     TEXT("Packaged Food Pack"),    TEXT("Retail"),         TEXT("unit"),    800,  50, TEXT("grocery, household, 7-day shelf life"));
	AddItem(TEXT("item.meal"),              TEXT("Prepared Diner Meal"),   TEXT("Restaurant"),     TEXT("unit"),    1200, 10, TEXT("restaurant, ready meal"));
	AddItem(TEXT("item.water_supply"),      TEXT("Clean Water Utility"),   TEXT("Utilities"),      TEXT("unit"),    200,  99, TEXT("water node supply"));
	AddItem(TEXT("item.fuel"),              TEXT("Transport Fuel"),        TEXT("Energy & Fleet"), TEXT("L"),       1000, 99, TEXT("gas station, vehicles"));
	AddItem(TEXT("item.lumber"),            TEXT("Structural Lumber"),     TEXT("Construction"),   TEXT("board"),   1500, 40, TEXT("factory, framing"));
	AddItem(TEXT("item.cut_board"),         TEXT("Precision Cut Board"),   TEXT("Manufacturing"),  TEXT("piece"),   2200, 40, TEXT("assembly, carpentry"));
	AddItem(TEXT("item.fasteners"),         TEXT("Steel Fasteners"),       TEXT("Construction"),   TEXT("pack"),    500,  100,TEXT("assembly, construction"));
	AddItem(TEXT("item.furniture"),         TEXT("Finished Furniture"),    TEXT("Goods"),          TEXT("crate"),   35000, 4, TEXT("households, export"));
	AddItem(TEXT("item.steel"),             TEXT("Structural Steel"),      TEXT("Construction"),   TEXT("piece"),   2500, 40, TEXT("columns, upgrades, repair"));
	AddItem(TEXT("item.concrete"),          TEXT("Concrete Foundation"),   TEXT("Construction"),   TEXT("block"),   1200, 40, TEXT("foundations, slab"));
	AddItem(TEXT("item.glass"),             TEXT("Tempered Glass Pane"),   TEXT("Construction"),   TEXT("panel"),   1800, 20, TEXT("windows, storefronts"));
	AddItem(TEXT("item.packaging"),         TEXT("Shipping Cartons"),      TEXT("Logistics"),      TEXT("carton"),  200,  100,TEXT("food & factory packing"));
	AddItem(TEXT("item.repair_kit"),        TEXT("Service Repair Kit"),    TEXT("Maintenance"),    TEXT("kit"),     2500, 10, TEXT("machine & vehicle service"));
	AddItem(TEXT("item.detergent"),         TEXT("Commercial Detergent"),  TEXT("Services"),       TEXT("unit"),    300,  50, TEXT("laundromat wash load"));
	AddItem(TEXT("item.medical_supply"),    TEXT("Clinic Medical Kit"),    TEXT("Medical"),        TEXT("unit"),    1500, 30, TEXT("doctors office care"));
	AddItem(TEXT("item.office_supply"),     TEXT("Office Admin Supplies"), TEXT("Commercial"),     TEXT("unit"),    500,  50, TEXT("brokerage, firms, agencies"));
	AddItem(TEXT("item.arcade_part"),       TEXT("Arcade Cabinet Part"),   TEXT("Entertainment"),  TEXT("unit"),    2000, 20, TEXT("arcade cabinet maintenance"));
	AddItem(TEXT("item.decor"),             TEXT("Interior Decor Set"),    TEXT("Interiors"),      TEXT("unit"),    5000, 10, TEXT("home & showroom furnishing"));
	AddItem(TEXT("item.seed_food"),         TEXT("Lawful Crop Seeds"),     TEXT("Agriculture"),    TEXT("unit"),    200,  100,TEXT("farm grow_plot"));
	AddItem(TEXT("item.crop_output"),       TEXT("Licensed Crop Token"),   TEXT("Botanical"),      TEXT("token"),   4500, 20, TEXT("fictional regulated crop"));
	AddItem(TEXT("item.contraband_input"),  TEXT("Synthetic Reagent Token"),TEXT("Specialty Ops"), TEXT("token"),   6000, 20, TEXT("fictional restricted precursor"));
	AddItem(TEXT("item.contraband_output"), TEXT("Sealed Batch Crate"),    TEXT("Specialty Ops"),  TEXT("token"),   18500,20, TEXT("fictional restricted output"));
	AddItem(TEXT("item.salvage"),           TEXT("Recycled Salvage"),      TEXT("Materials"),      TEXT("unit"),    400,  40, TEXT("demolition recovery & repair"));
}

FVector UCountyConstructionSubsystem::GetDealershipDeliveryPadLocation() const
{
	return FVector(-14100.0f, 1550.0f, 625.0f);
}

void UCountyConstructionSubsystem::SpawnDealershipShowroom(UWorld& InWorld)
{
	if (IsValid(DealershipShowroomActor))
	{
		return;
	}
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector Loc(-13800.0f, 4450.0f, 585.0f);
	if (ACountyDealershipShowroom* Showroom = InWorld.SpawnActor<ACountyDealershipShowroom>(
		ACountyDealershipShowroom::StaticClass(), Loc, FRotator::ZeroRotator, SP))
	{
		Showroom->BuildShowroom(DealershipCars);
		DealershipShowroomActor = Showroom;
	}
	// Second retail dealership lot ("Heartland Auto Mall") where new players buy their first basic car as a customer!
	const FVector RetailLoc(-16400.0f, 3950.0f, 585.0f);
	if (ACountyDealershipShowroom* FirstCarLot = InWorld.SpawnActor<ACountyDealershipShowroom>(
		ACountyDealershipShowroom::StaticClass(), RetailLoc, FRotator(0.0f, -90.0f, 0.0f), SP))
	{
		TArray<FCountyDealershipCarSpec> StarterCars;
		for (const FCountyDealershipCarSpec& Spec : DealershipCars)
		{
			if (Spec.CarId == TEXT("car_county_compact") || Spec.CarId == TEXT("car_trail_buggy") || Spec.CarId == TEXT("car_townline_hatch"))
			{
				StarterCars.Add(Spec);
			}
		}
		FirstCarLot->Tags.AddUnique(TEXT("HeartlandFirstCarLot"));
		FirstCarLot->BuildShowroom(StarterCars);
	}
	// Physical modular Sunset Pines Motel (2->12 rooms, customizable via Phone, Bellhop/Desk/Cleaner/Owner roles!)
	const FVector MotelLoc(-18800.0f, 1250.0f, 585.0f);
	if (ACountyMotelBuilding* Motel = InWorld.SpawnActor<ACountyMotelBuilding>(
		ACountyMotelBuilding::StaticClass(), MotelLoc, FRotator::ZeroRotator, SP))
	{
		Motel->Tags.AddUnique(TEXT("SunsetPinesMotel"));
	}
	// Physical modular Enterprise Diner & Kitchen (Sims Dine Out restaurant loop: 2->10 tables!)
	const FVector DinerLoc(-15600.0f, 1250.0f, 585.0f);
	if (ACountyRestaurantBuilding* Diner = InWorld.SpawnActor<ACountyRestaurantBuilding>(
		ACountyRestaurantBuilding::StaticClass(), DinerLoc, FRotator::ZeroRotator, SP))
	{
		Diner->Tags.AddUnique(TEXT("EnterpriseDinerAndKitchen"));
	}
}

const county::sim::DealerVehicle* UCountyConstructionSubsystem::FindPurchasedVehicle(const FGuid& InstanceId) const
{
	const FString IdText = InstanceId.ToString(EGuidFormats::DigitsWithHyphensLower);
	const auto Id = county::sim::EntityId::parse(TCHAR_TO_UTF8(*IdText));
	return PurchasedVehicles && Id ? PurchasedVehicles->vehicle(*Id) : nullptr;
}

bool UCountyConstructionSubsystem::ConfirmPurchasedVehicleDelivery(const FGuid& InstanceId, APawn* DeliveredPawn)
{
	const county::sim::DealerVehicle* Vehicle = FindPurchasedVehicle(InstanceId);
	if (!Vehicle || !GetWorld() || GetWorld()->GetNetMode() == NM_Client)
	{
		return false;
	}
	FCountyPlotState* StockPlot = Plots.FindByPredicate([&InstanceId](const FCountyPlotState& Plot)
		{ return Plot.DealerLotUnit == InstanceId; });
	if ((StockPlot && !IsValid(DeliveredPawn)) ||
		PurchasedVehicles->receive(PlayerOwnerId, Vehicle->id, Vehicle->revision) != county::sim::DealerError::None)
	{
		return false;
	}
	if (StockPlot)
	{
		StockPlot->DealerDisplayPawn = DeliveredPawn;
	}
	return true;
}

bool UCountyConstructionSubsystem::PurchaseDealershipVehicle(const FString& CarId)
{
	using namespace county::sim;
	UWorld* World = GetWorld();
	if (!PurchasedVehicles || !World || World->GetNetMode() == NM_Client)
	{
		return false;
	}

	const FCountyDealershipCarSpec* Spec = DealershipCars.FindByPredicate(
		[&](const FCountyDealershipCarSpec& C) { return C.CarId == CarId; });
	if (!Spec)
	{
		return false;
	}
	const FString ModelName = TEXT("vehicle.") + Spec->CarId;
	const auto Model = DefinitionId::parse(TCHAR_TO_UTF8(*ModelName));
	const FGuid InstanceId = FGuid::NewGuid();
	const FString InstanceText = InstanceId.ToString(EGuidFormats::DigitsWithHyphensLower);
	const auto VehicleId = EntityId::parse(TCHAR_TO_UTF8(*InstanceText));
	const FString CommandText = FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower);
	const auto CommandId = EntityId::parse(TCHAR_TO_UTF8(*CommandText));
	if (!Model || !VehicleId || !CommandId)
	{
		return false;
	}
	const Money Price = Money::from_minor_units(Spec->PriceCents);
	const SimTime Now = CurrentSimTime();
	const DealerError Result = PurchasedVehicles->order(
		{*CommandId, PlayerOwnerId, *VehicleId, *Model, TreasuryWalletId, Price, Price}, Now);
	if (Result != DealerError::None)
	{
		PostBanner(FString::Printf(TEXT("Could not purchase %s ($%lld)."), *Spec->DisplayName, Spec->PriceCents / 100));
		return false;
	}

	TransactionLog.Insert(FString::Printf(TEXT("-$%lld  Dealership Purchase: %s"), Spec->PriceCents / 100, *Spec->DisplayName), 0);
	if (TransactionLog.Num() > 24)
	{
		TransactionLog.SetNum(24);
	}
	OwnedVehicleIds.Add(Spec->CarId);
	const FVector PadLoc = GetDealershipDeliveryPadLocation() + FVector(0.0f, (OwnedVehicleIds.Num() % 3) * 380.0f, 0.0f);
	FCountyDealershipCarSpec PurchasedSpec = *Spec;
	PurchasedSpec.VehicleInstanceId = InstanceId;
	OnVehiclePurchaseSpawnRequested.Broadcast(PurchasedSpec, PadLoc, FRotator(0.0f, -90.0f, 0.0f));
	PlayCountySFX(World, TEXT("/Game/County/Audio/SFX/SFX_CashRegister.SFX_CashRegister"), PadLoc, 0.7f);
	PostBanner(FString::Printf(TEXT("Purchased %s (-$%lld). Delivery requested at the handover pad."),
		*Spec->DisplayName, Spec->PriceCents / 100));
	return true;
}

bool UCountyConstructionSubsystem::PurchaseCatalogItem(
	const FString& ItemId, const int32 Quantity, const FString& OptionalPlotId)
{
	if (!GetWorld() || GetWorld()->GetNetMode() == NM_Client)
	{
		return false;
	}
	const FCountyCatalogItemSpec* Item = ProductCatalog.FindByPredicate(
		[&](const FCountyCatalogItemSpec& Spec) { return Spec.ItemId == ItemId; });
	if (!Item)
	{
		PostBanner(TEXT("This item is no longer available."));
		return false;
	}
	FString Error;
	if (!ValidateCatalogStockPurchase(*Item, Quantity, Error))
	{
		PostBanner(Error);
		return false;
	}

	// Older callers can still request immediate material placement at a specific plot.
	// The storefront uses the existing BuildMart route when it quotes delivery.
	TOptional<ECountyMaterialType> Material;
	if (ItemId == TEXT("item.concrete")) Material = ECountyMaterialType::Concrete;
	else if (ItemId == TEXT("item.lumber")) Material = ECountyMaterialType::Lumber;
	else if (ItemId == TEXT("item.steel")) Material = ECountyMaterialType::Steel;
	else if (ItemId == TEXT("item.fasteners")) Material = ECountyMaterialType::Fasteners;
	else if (ItemId == TEXT("item.glass")) Material = ECountyMaterialType::Glass;
	else if (ItemId == TEXT("item.salvage")) Material = ECountyMaterialType::Cladding;

	FCountyPlotState* Plot = !OptionalPlotId.IsEmpty() && Material.IsSet() ? FindPlotMutable(OptionalPlotId) : nullptr;
	if (!OptionalPlotId.IsEmpty() && Material.IsSet()
		&& (!Plot || !Plot->bOwned || Plot->MaterialStock.GetByType(*Material) > MAX_int32 - Quantity))
	{
		PostBanner(TEXT("That plot cannot receive the requested quantity."));
		return false;
	}

	const int64 TotalCost = Item->UnitPriceCents * static_cast<int64>(Quantity);
	if (!DebitPlayer(TotalCost, FString::Printf(TEXT("Catalog Buy: %dx %s"), Quantity, *Item->DisplayName)))
	{
		PostBanner(TEXT("Your account has insufficient funds."));
		return false;
	}

	if (Plot)
	{
		Plot->MaterialStock.AddByType(*Material, Quantity);
		if (Plot->PlotActor.IsValid())
		{
			Plot->PlotActor->RefreshVisualState(Plot->bOwned, Plot->bDeliveryBayUpgraded, Plot->MaterialStock, Plot->MachineStock.Num());
		}
	}
	else
	{
		PlayerCatalogStock.FindOrAdd(Item->ItemId) += Quantity;
	}

	PlayCountySFX(GetWorld(), TEXT("/Game/County/Audio/SFX/SFX_CashRegister.SFX_CashRegister"), FVector::ZeroVector, 0.55f);
	PostBanner(FString::Printf(TEXT("Purchased %dx %s (-$%lld)"), Quantity, *Item->DisplayName, TotalCost / 100));
	return true;
}
