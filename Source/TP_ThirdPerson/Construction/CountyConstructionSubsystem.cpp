// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyConstructionSubsystem.h"

#include "Combat/CountyPoliceDispatchSubsystem.h"
#include "Combat/CountyRadioBroadcastSubsystem.h"
#include "Combat/CountyTrainingRange.h"
#include "Components/StaticMeshComponent.h"
#include "Construction/CountyBuildActors.h"
#include "Construction/CountyBuildingDoor.h"
#include "Construction/CountyBusinessActors.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

namespace
{
	constexpr int64 StartingPlayerBalanceCents = 100000000; // $1,000,000.00!
	constexpr int64 StandardPlotPriceCents = 1000000;        // $10,000.00 per plot!
	constexpr int64 DeliveryBayUpgradeCostCents = 500000;    // $5,000.00 upgrade!

	county::sim::EntityId MakeDeterministicId(const uint64 Seed)
	{
		county::sim::EntityId::Bytes Bytes{};
		for (int32 i = 0; i < 8; ++i)
		{
			Bytes[i] = static_cast<uint8>((Seed >> (i * 8)) & 0xFF);
			Bytes[8 + i] = static_cast<uint8>(((Seed ^ 0x9E3779B97F4A7C15ULL) >> (i * 8)) & 0xFF);
		}
		Bytes[6] = static_cast<uint8>((Bytes[6] & 0x0f) | 0x70);
		Bytes[8] = static_cast<uint8>((Bytes[8] & 0x3f) | 0x80);
		return county::sim::EntityId(Bytes);
	}
}

void UCountyConstructionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Construction = std::make_unique<county::sim::ConstructionRegistry>(Bank);
	PlayerOwnerId = MakeDeterministicId(101);
	PlayerWalletId = MakeDeterministicId(202);
	TreasuryWalletId = MakeDeterministicId(909);

	(void)Bank.open_wallet(PlayerWalletId, PlayerOwnerId, "personal");
	(void)Bank.open_wallet(TreasuryWalletId, MakeDeterministicId(900), "treasury");
	(void)Bank.opening_balance(
		MakeDeterministicId(303), PlayerOwnerId, PlayerWalletId,
		StartingPlayerBalanceCents, "Opening Resident Capital ($1,000,000)",
		county::sim::SimTime::make(0).value_or(county::sim::SimTime{}));

	county::sim::BusinessSnapshot businessMarket;
	businessMarket.supplier_wallet = MakeDeterministicId(1041);
	businessMarket.buyer_wallet = MakeDeterministicId(1042);
	businessMarket.supplier_stock.fill(2400);
	const auto MarketOwner = MakeDeterministicId(1040);
	(void)Bank.open_wallet(businessMarket.supplier_wallet, MarketOwner, "regional_supplier");
	(void)Bank.open_wallet(businessMarket.buyer_wallet, MarketOwner, "customer_market");
	(void)Bank.opening_balance(MakeDeterministicId(1043), MarketOwner, businessMarket.buyer_wallet,
		50000000, "Initial funded county customer demand", county::sim::SimTime{});
	BusinessOperations = std::make_unique<county::sim::BusinessOperations>(Bank, std::move(businessMarket));

	DomainEscrowWalletId = MakeDeterministicId(1050);
	DomainPublicWalletId = MakeDeterministicId(1051);
	DomainLenderWalletId = MakeDeterministicId(1052);
	DomainWarrantyWalletId = MakeDeterministicId(1053);
	(void)Bank.open_wallet(DomainEscrowWalletId, MarketOwner, "escrow");
	(void)Bank.open_wallet(DomainPublicWalletId, MarketOwner, "treasury");
	(void)Bank.open_wallet(DomainLenderWalletId, MarketOwner, "treasury");
	(void)Bank.open_wallet(DomainWarrantyWalletId, MarketOwner, "escrow");
	(void)Bank.opening_balance(MakeDeterministicId(1054), MarketOwner, DomainPublicWalletId,
		20000000, "Public county coverage & responder reserve", county::sim::SimTime{});
	(void)Bank.opening_balance(MakeDeterministicId(1055), MarketOwner, DomainLenderWalletId,
		50000000, "County community bank lending reserve", county::sim::SimTime{});
	(void)Bank.opening_balance(MakeDeterministicId(1056), MarketOwner, DomainWarrantyWalletId,
		10000000, "Dealership warranty & service reserve", county::sim::SimTime{});
	CountyDomains = std::make_unique<county::sim::CountyDomains>(Bank);

	TransactionLog.Add(TEXT("+$1,000,000  Enterprise County Resident Capital"));
	InitStarterPlots();
	InitStarterBlueprints();
	InitExtendedBusinessTemplates();
	InitDealershipAndProductCatalog();
	PurchasedVehicles = std::make_unique<county::sim::Dealership>(Bank, PlayerOwnerId, PlayerOwnerId, PlayerWalletId);
	InitNpcTownFirms();
	RefreshCandidatePool();
}

void UCountyConstructionSubsystem::Deinitialize()
{
	DestroyGhostActors();
	ActiveCustomers.Reset();
	CountyDomains.reset();
	BusinessOperations.reset();
	PurchasedVehicles.reset();
	Construction.reset();
	Super::Deinitialize();
}

bool UCountyConstructionSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UCountyConstructionSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UCountyConstructionSubsystem, STATGROUP_Tickables);
}

void UCountyConstructionSubsystem::InitStarterPlots()
{
	Plots.Reset();
	auto AddPlot = [this](const TCHAR* Id, const TCHAR* Name, const TCHAR* Zone,
		const FVector Center, const FVector Size, const FVector DeliveryOffset)
	{
		FCountyPlotState P;
		P.PlotId = Id;
		P.DisplayName = Name;
		P.ZoneType = Zone;
		P.CenterWorld = Center;
		P.SizeCm = Size;
		P.DeliveryZoneWorld = Center + DeliveryOffset;
		P.PriceCents = StandardPlotPriceCents;
		Plots.Add(P);
	};

	AddPlot(TEXT("Plot_MainStreetShop"), TEXT("Lot 01 · Main St Corner"), TEXT("Commercial"),
		FVector(-13800.0f, 2400.0f, 584.0f), FVector(2000.0f, 2000.0f, 0.0f), FVector(0.0f, -1200.0f, 0.0f));
	AddPlot(TEXT("Plot_DowntownCorner"), TEXT("Lot 02 · Downtown Plaza"), TEXT("Commercial"),
		FVector(-16400.0f, 2400.0f, 584.0f), FVector(2000.0f, 2000.0f, 0.0f), FVector(0.0f, -1200.0f, 0.0f));
	AddPlot(TEXT("Plot_CivicSquareEast"), TEXT("Lot 03 · Civic East Lot"), TEXT("Commercial"),
		FVector(-19400.0f, 2600.0f, 584.0f), FVector(2000.0f, 2000.0f, 0.0f), FVector(0.0f, -1250.0f, 0.0f));
	AddPlot(TEXT("Plot_MidtownHomes"), TEXT("Lot 04 · Midtown Heights"), TEXT("Residential"),
		FVector(-19400.0f, 11400.0f, 584.0f), FVector(2000.0f, 2000.0f, 0.0f), FVector(0.0f, 1200.0f, 0.0f));
	AddPlot(TEXT("Plot_IndustrialNorth"), TEXT("Lot 05 · East Foundry Yard"), TEXT("Industrial"),
		FVector(6000.0f, -14600.0f, 584.0f), FVector(2400.0f, 2400.0f, 0.0f), FVector(0.0f, 1400.0f, 0.0f));
	AddPlot(TEXT("Plot_IndustrialSouth"), TEXT("Lot 06 · Back-Alley Depot"), TEXT("Industrial"),
		FVector(-15400.0f, -14600.0f, 584.0f), FVector(2400.0f, 2400.0f, 0.0f), FVector(0.0f, 1400.0f, 0.0f));
	AddPlot(TEXT("Plot_RoadsideFuel"), TEXT("Lot 07 · Mile Marker Station"), TEXT("Commercial"),
		FVector(-8200.0f, 2400.0f, 584.0f), FVector(2000.0f, 2000.0f, 0.0f), FVector(0.0f, -1200.0f, 0.0f));
	AddPlot(TEXT("Plot_GreenvalleyFarm"), TEXT("Lot 08 · Greenvalley Acreage"), TEXT("Agricultural"),
		FVector(11000.0f, 6200.0f, 584.0f), FVector(2800.0f, 2800.0f, 0.0f), FVector(0.0f, -1500.0f, 0.0f));
	AddPlot(TEXT("Plot_CivicWarehouse"), TEXT("Lot 09 · Freight & Repair Hub"), TEXT("Industrial"),
		FVector(-5200.0f, -14600.0f, 584.0f), FVector(2400.0f, 2400.0f, 0.0f), FVector(0.0f, 1400.0f, 0.0f));
	AddPlot(TEXT("Plot_LakefrontEstate"), TEXT("Lot 10 · Northwood Lakefront Estate"), TEXT("Residential"),
		FVector(14200.0f, 14800.0f, 584.0f), FVector(2600.0f, 2600.0f, 0.0f), FVector(0.0f, -1400.0f, 0.0f));
	Plots.Last().PriceCents = 4500000; // $45,000 premier lakefront parcel
}

void UCountyConstructionSubsystem::InitStarterBlueprints()
{
	Blueprints.Reset();

	// 1. Starter Shop (6x6m)
	{
		FCountyBuildingTemplate T;
		T.TemplateId = TEXT("bp_starter_shop");
		T.DisplayName = TEXT("Corner Retail Shop (6x6m)");
		T.Category = TEXT("Commercial");
		for (int32 gx = -1; gx <= 1; ++gx)
		{
			for (int32 gy = -1; gy <= 1; ++gy)
			{
				T.Modules.Add({gx, gy, 0, ECountyBuildPieceKind::Foundation, 0, ECountyBuildFinishStyle::SlateConcrete});
				T.Modules.Add({gx, gy, 0, ECountyBuildPieceKind::Roof, 0, ECountyBuildFinishStyle::IndustrialSteel});
			}
		}
		T.Modules.Add({0, -1, 0, ECountyBuildPieceKind::DoorFrame, 90, ECountyBuildFinishStyle::SageStorefront});
		T.Modules.Add({-1, -1, 0, ECountyBuildPieceKind::WindowWall, 90, ECountyBuildFinishStyle::SageStorefront});
		T.Modules.Add({1, -1, 0, ECountyBuildPieceKind::WindowWall, 90, ECountyBuildFinishStyle::SageStorefront});
		for (int32 gx = -1; gx <= 1; ++gx)
		{
			T.Modules.Add({gx, 1, 0, ECountyBuildPieceKind::Wall, 90, ECountyBuildFinishStyle::RedBrick});
		}
		for (int32 gy = -1; gy <= 1; ++gy)
		{
			T.Modules.Add({-1, gy, 0, ECountyBuildPieceKind::Wall, 0, ECountyBuildFinishStyle::RedBrick});
			T.Modules.Add({1, gy, 0, ECountyBuildPieceKind::Wall, 0, ECountyBuildFinishStyle::RedBrick});
		}
		T.Machines.Add({FVector(-120.0f, 120.0f, 34.0f), 0.0f, ECountyMachineKind::UtilityPanel});
		T.Machines.Add({FVector(0.0f, 0.0f, 34.0f), 90.0f, ECountyMachineKind::PosTerminal});
		T.Machines.Add({FVector(120.0f, 120.0f, 34.0f), 0.0f, ECountyMachineKind::StorageRack});
		Blueprints.Add(T);
	}

	// 2. Backroom Botanical & Synth Lab (6x6m) - Equipment for Drug Businesses!
	{
		FCountyBuildingTemplate T;
		T.TemplateId = TEXT("bp_backroom_op");
		T.DisplayName = TEXT("Enclosed Grow & Synth Lab (6x6m)");
		T.Category = TEXT("Restricted Ops");
		for (int32 gx = -1; gx <= 1; ++gx)
		{
			for (int32 gy = -1; gy <= 1; ++gy)
			{
				T.Modules.Add({gx, gy, 0, ECountyBuildPieceKind::Foundation, 0, ECountyBuildFinishStyle::SlateConcrete});
				T.Modules.Add({gx, gy, 0, ECountyBuildPieceKind::Roof, 0, ECountyBuildFinishStyle::IndustrialSteel});
			}
		}
		T.Modules.Add({0, -1, 0, ECountyBuildPieceKind::DoorFrame, 90, ECountyBuildFinishStyle::IndustrialSteel});
		T.Modules.Add({-1, -1, 0, ECountyBuildPieceKind::Wall, 90, ECountyBuildFinishStyle::IndustrialSteel});
		T.Modules.Add({1, -1, 0, ECountyBuildPieceKind::Wall, 90, ECountyBuildFinishStyle::IndustrialSteel});
		for (int32 gx = -1; gx <= 1; ++gx)
		{
			T.Modules.Add({gx, 1, 0, ECountyBuildPieceKind::Wall, 90, ECountyBuildFinishStyle::IndustrialSteel});
		}
		for (int32 gy = -1; gy <= 1; ++gy)
		{
			T.Modules.Add({-1, gy, 0, ECountyBuildPieceKind::Wall, 0, ECountyBuildFinishStyle::IndustrialSteel});
			T.Modules.Add({1, gy, 0, ECountyBuildPieceKind::Wall, 0, ECountyBuildFinishStyle::IndustrialSteel});
		}
		T.Machines.Add({FVector(-160.0f, 140.0f, 34.0f), 0.0f, ECountyMachineKind::UtilityPanel});
		T.Machines.Add({FVector(-60.0f, 140.0f, 34.0f), 0.0f, ECountyMachineKind::WaterNode});
		T.Machines.Add({FVector(140.0f, 140.0f, 34.0f), 0.0f, ECountyMachineKind::AirScrubber});
		T.Machines.Add({FVector(-140.0f, -20.0f, 34.0f), 0.0f, ECountyMachineKind::BotanicalPlanter});
		T.Machines.Add({FVector(120.0f, -20.0f, 34.0f), 0.0f, ECountyMachineKind::SynthesisStation});
		T.Machines.Add({FVector(20.0f, 130.0f, 34.0f), 90.0f, ECountyMachineKind::CuringRack});
		Blueprints.Add(T);
	}

	// 3. Framed Carpentry Workshop (6x6m with exposed framing + Workshop machines)
	{
		FCountyBuildingTemplate T;
		T.TemplateId = TEXT("bp_woodshop_factory");
		T.DisplayName = TEXT("Carpentry & Manufacturing Bay (6x6m)");
		T.Category = TEXT("Industrial");
		for (int32 gx = -1; gx <= 1; ++gx)
		{
			for (int32 gy = -1; gy <= 1; ++gy)
			{
				T.Modules.Add({gx, gy, 0, ECountyBuildPieceKind::Foundation, 0, ECountyBuildFinishStyle::SlateConcrete});
				T.Modules.Add({gx, gy, 0, ECountyBuildPieceKind::SlopedRoof, 0, ECountyBuildFinishStyle::NaturalCedar});
			}
		}
		T.Modules.Add({0, -1, 0, ECountyBuildPieceKind::DoorFrame, 90, ECountyBuildFinishStyle::NaturalCedar});
		T.Modules.Add({-1, -1, 0, ECountyBuildPieceKind::WoodFrame, 90, ECountyBuildFinishStyle::NaturalCedar});
		T.Modules.Add({1, -1, 0, ECountyBuildPieceKind::WoodFrame, 90, ECountyBuildFinishStyle::NaturalCedar});
		for (int32 gx = -1; gx <= 1; ++gx)
		{
			T.Modules.Add({gx, 1, 0, ECountyBuildPieceKind::Wall, 90, ECountyBuildFinishStyle::NaturalCedar});
		}
		for (int32 gy = -1; gy <= 1; ++gy)
		{
			T.Modules.Add({-1, gy, 0, ECountyBuildPieceKind::Wall, 0, ECountyBuildFinishStyle::NaturalCedar});
			T.Modules.Add({1, gy, 0, ECountyBuildPieceKind::Wall, 0, ECountyBuildFinishStyle::NaturalCedar});
		}
		T.Machines.Add({FVector(-150.0f, 120.0f, 34.0f), 0.0f, ECountyMachineKind::UtilityPanel});
		T.Machines.Add({FVector(-120.0f, -20.0f, 34.0f), 0.0f, ECountyMachineKind::LumberCutter});
		T.Machines.Add({FVector(120.0f, -20.0f, 34.0f), 0.0f, ECountyMachineKind::Workbench});
		T.Machines.Add({FVector(120.0f, 120.0f, 34.0f), 0.0f, ECountyMachineKind::GoodsPacker});
		Blueprints.Add(T);
	}

	// 4. Lakefront Custom Residence (8x8m two-story starter frame with deck & utilities)
	{
		FCountyBuildingTemplate T;
		T.TemplateId = TEXT("bp_lakefront_home");
		T.DisplayName = TEXT("Northwood Lakefront Home (8x8m)");
		T.Category = TEXT("Residential");
		for (int32 gx = -1; gx <= 1; ++gx)
		{
			for (int32 gy = -1; gy <= 1; ++gy)
			{
				T.Modules.Add({gx, gy, 0, ECountyBuildPieceKind::Foundation, 0, ECountyBuildFinishStyle::NaturalCedar});
				T.Modules.Add({gx, gy, 0, ECountyBuildPieceKind::SlopedRoof, 0, ECountyBuildFinishStyle::NaturalCedar});
			}
		}
		T.Modules.Add({0, -1, 0, ECountyBuildPieceKind::DoorFrame, 90, ECountyBuildFinishStyle::NaturalCedar});
		T.Modules.Add({-1, -1, 0, ECountyBuildPieceKind::WindowWall, 90, ECountyBuildFinishStyle::NaturalCedar});
		T.Modules.Add({1, -1, 0, ECountyBuildPieceKind::WindowWall, 90, ECountyBuildFinishStyle::NaturalCedar});
		for (int32 gx = -1; gx <= 1; ++gx)
		{
			T.Modules.Add({gx, 1, 0, ECountyBuildPieceKind::WindowWall, 90, ECountyBuildFinishStyle::NaturalCedar});
		}
		for (int32 gy = -1; gy <= 1; ++gy)
		{
			T.Modules.Add({-1, gy, 0, ECountyBuildPieceKind::Wall, 0, ECountyBuildFinishStyle::NaturalCedar});
			T.Modules.Add({1, gy, 0, ECountyBuildPieceKind::Wall, 0, ECountyBuildFinishStyle::NaturalCedar});
		}
		T.Machines.Add({FVector(-140.0f, 120.0f, 34.0f), 0.0f, ECountyMachineKind::UtilityPanel});
		T.Machines.Add({FVector(0.0f, 120.0f, 34.0f), 0.0f, ECountyMachineKind::WaterNode});
		T.Machines.Add({FVector(120.0f, -20.0f, 34.0f), 0.0f, ECountyMachineKind::KitchenStation});
		Blueprints.Add(T);
	}
}

void UCountyConstructionSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (!InWorld.GetPhysicsScene())
	{
		return;
	}
	if (!bWorldPopulated)
	{
		bWorldPopulated = true;
		SpawnWorldPropsAndDoors(InWorld);
	}
}

void UCountyConstructionSubsystem::SpawnWorldPropsAndDoors(UWorld& InWorld)
{
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// 1. Spawn the 6 buyable plots ($10k each) cleanly on the ground!
	for (FCountyPlotState& Plot : Plots)
	{
		ACountyBuildPlot* Actor = InWorld.SpawnActor<ACountyBuildPlot>(
			ACountyBuildPlot::StaticClass(), Plot.CenterWorld, FRotator::ZeroRotator, SP);
		if (Actor)
		{
			Actor->ConfigurePlot(Plot.PlotId, Plot.DisplayName, Plot.ZoneType, Plot.SizeCm, Plot.DeliveryZoneWorld, Plot.PriceCents);
			Actor->RefreshVisualState(Plot.bOwned, Plot.bDeliveryBayUpgraded, Plot.MaterialStock, 0);
			Plot.PlotActor = Actor;
		}
	}

	// 2. Put the Gun Table + Dummy Practice Targets + Nearby Test NPC safely on West Town Hall Plaza (facing away from X=-22000 Ave!)
	if (!IsValid(TownHallArmoryActor))
	{
		const FVector ArmoryLoc(-24150.0f, -2600.0f, 586.0f);
		if (ACountyTrainingRange* Armory = InWorld.SpawnActor<ACountyTrainingRange>(
			ACountyTrainingRange::StaticClass(), ArmoryLoc, FRotator(0.0f, 180.0f, 0.0f), SP))
		{
			Armory->ConfigureAsTownHallArmory();
			TownHallArmoryActor = Armory;
		}
	}

	// 2.5 Spawn Enterprise Auto Dealership Showroom with 10 showcase cars!
	SpawnDealershipShowroom(InWorld);

	// 2.6 Spawn Mile Marker Gas Station canopy, dual pumps, and NPC attendant at Plot_RoadsideFuel!
	bool bHasGasPump = false;
	for (TActorIterator<ACountyGasStationPump> It(&InWorld); It; ++It)
	{
		bHasGasPump = true;
		break;
	}
	if (!bHasGasPump)
	{
		if (const FCountyPlotState* GasPlot = FindPlotById(TEXT("Plot_RoadsideFuel")))
		{
			if (ACountyGasStationPump* Station = InWorld.SpawnActor<ACountyGasStationPump>(
				ACountyGasStationPump::StaticClass(), GasPlot->CenterWorld, FRotator::ZeroRotator, SP))
			{
				Station->ConfigureStation(GasPlot->PlotId);
			}
		}
	}

	// 3. Ensure every placed Buildings04 building has an interactive swinging door in its open doorway!
	for (TActorIterator<AActor> It(&InWorld); It; ++It)
	{
		AActor* Bldg = *It;
		if (!IsValid(Bldg) || !Bldg->GetClass()->GetName().Contains(TEXT("Bp_Building")))
		{
			continue;
		}

		TArray<UStaticMeshComponent*> Meshes;
		Bldg->GetComponents<UStaticMeshComponent>(Meshes);
		bool bCivic = Bldg->GetName().Contains(TEXT("Building05")) || Bldg->GetName().Contains(TEXT("Building07"));
		for (UStaticMeshComponent* Comp : Meshes)
		{
			if (!Comp || !Comp->GetStaticMesh())
			{
				continue;
			}
			const FString MeshName = Comp->GetStaticMesh()->GetName();
			if (MeshName.StartsWith(TEXT("Sm_Door")))
			{
				// Only put ground-floor entryway doors so upper balconies aren't littered
				const FVector WorldPos = Comp->GetComponentLocation();
				if (WorldPos.Z > 880.0f)
				{
					continue;
				}
				const FRotator WorldRot = Comp->GetComponentRotation();
				const FVector CompScale = Comp->GetComponentScale().GetAbs();
				const float DoorW = FMath::Clamp(115.0f * CompScale.Y, 95.0f, 185.0f);
				const float DoorH = FMath::Clamp(225.0f * CompScale.Z, 195.0f, 265.0f);
				if (ACountyBuildingDoor* Door = InWorld.SpawnActor<ACountyBuildingDoor>(
					ACountyBuildingDoor::StaticClass(), WorldPos, WorldRot, SP))
				{
					Door->ConfigureDoor(DoorW, DoorH, bCivic, false);
				}
			}
		}
	}
}

double UCountyConstructionSubsystem::GetSimulationSeconds() const
{
	const UWorld* World = GetWorld();
	return FMath::Max(0.0, SimulationOffsetSeconds + (World ? World->GetTimeSeconds() : 0.0));
}

county::sim::SimTime UCountyConstructionSubsystem::CurrentSimTime() const
{
	return county::sim::SimTime::make(FMath::TruncToInt64(GetSimulationSeconds())).value_or(county::sim::SimTime{});
}

int64 UCountyConstructionSubsystem::GetPlayerBalanceCents() const
{
	const auto W = Bank.wallet(PlayerWalletId);
	return W ? W->balance_minor_units : 0;
}

FString UCountyConstructionSubsystem::GetFormattedBalance() const
{
	const int64 Dollars = GetPlayerBalanceCents() / 100;
	return FString::Printf(TEXT("$%s"), *FText::AsNumber(Dollars).ToString());
}

void UCountyConstructionSubsystem::PostBanner(const FString& Text)
{
	LastStatusBanner = Text;
	BannerTimer = 5.0f;
}

bool UCountyConstructionSubsystem::DebitPlayer(const int64 AmountCents, const FString& Reason)
{
	if (AmountCents <= 0)
	{
		return true;
	}
	const auto Res = Bank.transfer(
		MakeDeterministicId(50000 + CommandCounter++),
		PlayerOwnerId,
		PlayerWalletId,
		TreasuryWalletId,
		AmountCents,
		std::string(TCHAR_TO_UTF8(*Reason)),
		county::sim::SimTime::make(1).value_or(county::sim::SimTime{}));
	if (Res.error == county::sim::BankError::None)
	{
		TransactionLog.Insert(FString::Printf(TEXT("-$%lld  %s"), AmountCents / 100, *Reason), 0);
		if (TransactionLog.Num() > 24) TransactionLog.SetNum(24);
		return true;
	}
	return false;
}

void UCountyConstructionSubsystem::CreditPlayerRevenue(const int64 AmountCents, const FString& Reason)
{
	if (AmountCents <= 0)
	{
		return;
	}
	// Seed treasury reserve if needed so sales/payouts always reconcile cleanly without overdraft
	(void)Bank.opening_balance(
		MakeDeterministicId(70000 + CommandCounter++),
		MakeDeterministicId(900),
		TreasuryWalletId,
		AmountCents,
		"Market Buyer Settlement",
		county::sim::SimTime::make(2).value_or(county::sim::SimTime{}));

	const auto Res = Bank.transfer(
		MakeDeterministicId(80000 + CommandCounter++),
		PlayerOwnerId,
		TreasuryWalletId,
		PlayerWalletId,
		AmountCents,
		std::string(TCHAR_TO_UTF8(*Reason)),
		county::sim::SimTime::make(2).value_or(county::sim::SimTime{}));
	if (Res.error == county::sim::BankError::None)
	{
		TransactionLog.Insert(FString::Printf(TEXT("+$%lld  %s"), AmountCents / 100, *Reason), 0);
		if (TransactionLog.Num() > 24) TransactionLog.SetNum(24);
		PostBanner(FString::Printf(TEXT("Received +$%lld (%s)"), AmountCents / 100, *Reason));
		PlayCountySFX(GetWorld(), TEXT("/Game/County/Audio/SFX/SFX_CashRegister.SFX_CashRegister"), FVector::ZeroVector, 0.55f);
	}
}

FCountyPlotState* UCountyConstructionSubsystem::FindPlotMutable(const FString& PlotId)
{
	for (FCountyPlotState& P : Plots)
	{
		if (P.PlotId == PlotId) return &P;
	}
	return nullptr;
}

const FCountyPlotState* UCountyConstructionSubsystem::FindPlotById(const FString& PlotId) const
{
	for (const FCountyPlotState& P : Plots)
	{
		if (P.PlotId == PlotId) return &P;
	}
	return nullptr;
}

FString UCountyConstructionSubsystem::FindPlotAtLocation(const FVector& WorldPos) const
{
	for (const FCountyPlotState& P : Plots)
	{
		const float HX = P.SizeCm.X * 0.5f + 350.0f;
		const float HY = P.SizeCm.Y * 0.5f + 350.0f;
		if (FMath::Abs(WorldPos.X - P.CenterWorld.X) <= HX && FMath::Abs(WorldPos.Y - P.CenterWorld.Y) <= HY)
		{
			return P.PlotId;
		}
	}
	return FString();
}

FString UCountyConstructionSubsystem::GetFirstOwnedPlotId() const
{
	for (const FCountyPlotState& P : Plots)
	{
		if (P.bOwned) return P.PlotId;
	}
	return Plots.Num() > 0 ? Plots[0].PlotId : FString();
}

bool UCountyConstructionSubsystem::PurchasePlot(const FString& PlotId)
{
	const FCountyPlotState* Existing = FindPlotById(PlotId);
	return PurchasePlotAsBusiness(PlotId, Existing ? Existing->PendingBusinessType : ECountyBusinessType::CarDealership);
}

bool UCountyConstructionSubsystem::PurchasePlotAsBusiness(const FString& PlotId, const ECountyBusinessType BusinessType)
{
	FCountyPlotState* P = FindPlotMutable(PlotId);
	if (!P || P->bOwned)
	{
		return false;
	}
	if (!DebitPlayer(P->PriceCents, FString::Printf(TEXT("Deed Purchase (%s): %s"), *GetBusinessDisplayName(BusinessType), *P->DisplayName)))
	{
		PostBanner(TEXT("Insufficient funds to buy property!"));
		return false;
	}
	P->bOwned = true;
	P->PendingBusinessType = BusinessType;
	P->Business.BusinessType = BusinessType;
	P->Business.CompanyName = FString::Printf(TEXT("%s (%s)"), *P->DisplayName, *GetBusinessDisplayName(BusinessType));
	P->Business.CustomerQueueCount = 2;
	EnsurePlotDomainInitialized(*P);
	SyncNpcTownFirmsWithPlayerOwnership();
	if (P->PlotActor.IsValid())
	{
		P->PlotActor->RefreshVisualState(true, P->bDeliveryBayUpgraded, P->MaterialStock, P->MachineStock.Num());
	}
	SpawnBusinessEntitiesForPlot(*P);
	PlayCountySFX(GetWorld(), TEXT("/Game/County/Audio/SFX/SFX_CashRegister.SFX_CashRegister"), P->CenterWorld, 0.7f);
	PostBanner(FString::Printf(TEXT("Purchased %s as %s! Meet Coach Jordan or open Phone [P]!"),
		*P->DisplayName, *GetBusinessDisplayName(BusinessType)));
	return true;
}

bool UCountyConstructionSubsystem::SetPlotPendingBusinessType(const FString& PlotId, const ECountyBusinessType BusinessType)
{
	if (FCountyPlotState* P = FindPlotMutable(PlotId))
	{
		P->PendingBusinessType = BusinessType;
		return true;
	}
	return false;
}

bool UCountyConstructionSubsystem::UpgradeDeliveryBay(const FString& PlotId)
{
	FCountyPlotState* P = FindPlotMutable(PlotId);
	if (!P || !P->bOwned || P->bDeliveryBayUpgraded)
	{
		return false;
	}
	if (!DebitPlayer(DeliveryBayUpgradeCostCents, FString::Printf(TEXT("Delivery Bay Upgrade: %s"), *P->DisplayName)))
	{
		PostBanner(TEXT("Need $5,000 to upgrade Delivery Bay!"));
		return false;
	}
	P->bDeliveryBayUpgraded = true;
	if (P->PlotActor.IsValid())
	{
		P->PlotActor->RefreshVisualState(P->bOwned, true, P->MaterialStock, P->MachineStock.Num());
	}
	PostBanner(FString::Printf(TEXT("%s upgraded to Covered Delivery Bay (Fast Truck Unload Ready)!"), *P->DisplayName));
	return true;
}

int64 UCountyConstructionSubsystem::GetMaterialUnitPriceCents(const ECountyMaterialType Type)
{
	switch (Type)
	{
	case ECountyMaterialType::Concrete: return 1200;   // $12
	case ECountyMaterialType::Lumber: return 1500;     // $15
	case ECountyMaterialType::Steel: return 2500;      // $25
	case ECountyMaterialType::Fasteners: return 500;   // $5
	case ECountyMaterialType::Glass: return 1800;      // $18
	case ECountyMaterialType::Cladding: return 2000;   // $20
	default: return 1000;
	}
}

FString UCountyConstructionSubsystem::GetMaterialDisplayName(const ECountyMaterialType Type)
{
	switch (Type)
	{
	case ECountyMaterialType::Concrete: return TEXT("Concrete Blocks");
	case ECountyMaterialType::Lumber: return TEXT("Structural Lumber");
	case ECountyMaterialType::Steel: return TEXT("Steel Columns");
	case ECountyMaterialType::Fasteners: return TEXT("Fastener Packs");
	case ECountyMaterialType::Glass: return TEXT("Tempered Glass");
	case ECountyMaterialType::Cladding: return TEXT("Custom Cladding");
	default: return TEXT("Material");
	}
}

FCountyMaterialCost UCountyConstructionSubsystem::GetPieceMaterialCost(const ECountyBuildPieceKind Kind)
{
	FCountyMaterialCost Cost;
	switch (Kind)
	{
	case ECountyBuildPieceKind::Foundation: Cost.Concrete = 4; break;
	case ECountyBuildPieceKind::Floor: Cost.Lumber = 2; Cost.Fasteners = 1; break;
	case ECountyBuildPieceKind::WoodFrame: Cost.Lumber = 2; Cost.Fasteners = 1; break;
	case ECountyBuildPieceKind::Wall: Cost.Lumber = 2; Cost.Fasteners = 1; Cost.Cladding = 1; break;
	case ECountyBuildPieceKind::HalfWall: Cost.Lumber = 1; Cost.Fasteners = 1; break;
	case ECountyBuildPieceKind::Roof: Cost.Lumber = 2; Cost.Fasteners = 1; break;
	case ECountyBuildPieceKind::SlopedRoof: Cost.Lumber = 2; Cost.Fasteners = 1; Cost.Cladding = 1; break;
	case ECountyBuildPieceKind::DoorFrame: Cost.Lumber = 3; Cost.Fasteners = 1; break;
	case ECountyBuildPieceKind::WindowWall: Cost.Lumber = 2; Cost.Glass = 1; Cost.Fasteners = 1; break;
	case ECountyBuildPieceKind::Column: Cost.Steel = 2; break;
	case ECountyBuildPieceKind::Stairs: Cost.Lumber = 4; Cost.Fasteners = 1; break;
	case ECountyBuildPieceKind::Fence: Cost.Lumber = 1; break;
	}
	return Cost;
}

FString UCountyConstructionSubsystem::GetPieceDisplayName(const ECountyBuildPieceKind Kind)
{
	switch (Kind)
	{
	case ECountyBuildPieceKind::Foundation: return TEXT("Foundation (4 Conc)");
	case ECountyBuildPieceKind::WoodFrame: return TEXT("Wood Framing (2 Lum, 1 Fast)");
	case ECountyBuildPieceKind::Wall: return TEXT("Solid Wall (2 Lum, 1 Fast, 1 Clad)");
	case ECountyBuildPieceKind::HalfWall: return TEXT("Half Wall (1 Lum, 1 Fast)");
	case ECountyBuildPieceKind::Floor: return TEXT("Floor Deck (2 Lum, 1 Fast)");
	case ECountyBuildPieceKind::Roof: return TEXT("Flat Roof (2 Lum, 1 Fast)");
	case ECountyBuildPieceKind::SlopedRoof: return TEXT("Sloped Roof (2 Lum, 1 Fast, 1 Clad)");
	case ECountyBuildPieceKind::DoorFrame: return TEXT("Door Frame + Door (3 Lum, 1 Fast)");
	case ECountyBuildPieceKind::WindowWall: return TEXT("Window Wall (2 Lum, 1 Glass, 1 Fast)");
	case ECountyBuildPieceKind::Column: return TEXT("Steel Column (2 Steel)");
	case ECountyBuildPieceKind::Stairs: return TEXT("Staircase (4 Lum, 1 Fast)");
	case ECountyBuildPieceKind::Fence: return TEXT("Fence Segment (1 Lum)");
	default: return TEXT("Piece");
	}
}

FString UCountyConstructionSubsystem::GetFinishDisplayName(const ECountyBuildFinishStyle Style)
{
	switch (Style)
	{
	case ECountyBuildFinishStyle::ClassicPlaster: return TEXT("White Plaster");
	case ECountyBuildFinishStyle::RedBrick: return TEXT("Red Brick");
	case ECountyBuildFinishStyle::NaturalCedar: return TEXT("Natural Cedar");
	case ECountyBuildFinishStyle::IndustrialSteel: return TEXT("Industrial Steel");
	case ECountyBuildFinishStyle::SlateConcrete: return TEXT("Slate Concrete");
	case ECountyBuildFinishStyle::SageStorefront: return TEXT("Sage Storefront");
	default: return TEXT("Default");
	}
}

bool UCountyConstructionSubsystem::OrderMaterialsAndEquipment(
	const FString& PlotId,
	const FCountyMaterialCost& Materials,
	const TArray<ECountyMachineKind>& Machines)
{
	const FCountyPlotState* Plot = FindPlotById(PlotId);
	if (!Plot || !Plot->bOwned)
	{
		PostBanner(TEXT("Buy the plot before ordering a BuildMart delivery!"));
		return false;
	}
	if (Materials.TotalUnits() <= 0 && Machines.Num() == 0)
	{
		return false;
	}

	int64 TotalCost = 0;
	for (int32 i = 0; i < static_cast<int32>(ECountyMaterialType::Count); ++i)
	{
		const ECountyMaterialType T = static_cast<ECountyMaterialType>(i);
		TotalCost += static_cast<int64>(Materials.GetByType(T)) * GetMaterialUnitPriceCents(T);
	}
	for (const ECountyMachineKind M : Machines)
	{
		TotalCost += ACountyPlacedMachine::GetMachinePriceCents(M);
	}

	if (!DebitPlayer(TotalCost, FString::Printf(TEXT("BuildMart Order -> %s"), *Plot->DisplayName)))
	{
		PostBanner(TEXT("Insufficient funds for BuildMart order!"));
		return false;
	}

	FCountyDeliveryOrder Order;
	Order.OrderId = FString::Printf(TEXT("ORD-%04llu"), CommandCounter++);
	Order.PlotId = PlotId;
	Order.PlotDisplayName = Plot->DisplayName;
	Order.Materials = Materials;
	Order.OrderedMachines = Machines;
	Order.TotalCostCents = TotalCost;
	Order.StatusLabel = TEXT("Truck Dispatched");
	Orders.Insert(Order, 0);

	SpawnDeliveryTruck(Order, *Plot);

	PostBanner(FString::Printf(TEXT("BuildMart dispatched truck to %s (-$%lld)"), *Plot->DisplayName, TotalCost / 100));
	return true;
}

void UCountyConstructionSubsystem::SpawnDeliveryTruck(const FCountyDeliveryOrder& Order, const FCountyPlotState& Plot)
{
	if (!GetWorld() || !GetWorld()->GetPhysicsScene() || Order.bCompleted)
	{
		return;
	}
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ACountyDeliveryTruck* Truck = GetWorld()->SpawnActor<ACountyDeliveryTruck>(
		ACountyDeliveryTruck::StaticClass(), FVector(-3000.0f, -12000.0f, 585.0f), FRotator::ZeroRotator, Spawn))
	{
		Truck->DispatchOrder(Order.OrderId, Plot.DeliveryZoneWorld, Plot.bDeliveryBayUpgraded, 585.0f, Order.ProgressAlpha);
		ActiveTrucks.Add(Truck);
	}
}

void UCountyConstructionSubsystem::UpdateDeliveryOrderProgress(const FString& OrderId, const float ProgressAlpha)
{
	for (FCountyDeliveryOrder& O : Orders)
	{
		if (O.OrderId == OrderId)
		{
			O.ProgressAlpha = ProgressAlpha;
			O.StatusLabel = FString::Printf(TEXT("En Route (%d%%)"), FMath::RoundToInt(ProgressAlpha * 100.0f));
			break;
		}
	}
}

void UCountyConstructionSubsystem::CompleteDeliveryOrder(const FString& OrderId)
{
	for (FCountyDeliveryOrder& O : Orders)
	{
		if (O.OrderId == OrderId && !O.bCompleted)
		{
			O.bCompleted = true;
			O.ProgressAlpha = 1.0f;
			O.StatusLabel = TEXT("Delivered");
			if (FCountyPlotState* P = FindPlotMutable(O.PlotId))
			{
				for (int32 i = 0; i < static_cast<int32>(ECountyMaterialType::Count); ++i)
				{
					const ECountyMaterialType T = static_cast<ECountyMaterialType>(i);
					P->MaterialStock.AddByType(T, O.Materials.GetByType(T));
				}
				for (const ECountyMachineKind M : O.OrderedMachines)
				{
					P->MachineStock.FindOrAdd(M) += 1;
				}
				if (P->PlotActor.IsValid())
				{
					P->PlotActor->RefreshVisualState(P->bOwned, P->bDeliveryBayUpgraded, P->MaterialStock, P->MachineStock.Num());
				}
				PostBanner(FString::Printf(TEXT("BuildMart Delivered to %s!"), *P->DisplayName));
			}
			break;
		}
	}
}

void UCountyConstructionSubsystem::ToggleBuildMode(APlayerController* PC)
{
	SetBuildModeActive(!bBuildModeActive, PC);
}

void UCountyConstructionSubsystem::SetBuildModeActive(const bool bActive, APlayerController* PC)
{
	bBuildModeActive = bActive;
	if (!bBuildModeActive)
	{
		DestroyGhostActors();
		return;
	}
	RefreshGhostTransformAndValidity(PC);
}

void UCountyConstructionSubsystem::SelectPieceKind(const ECountyBuildPieceKind Kind)
{
	bPlacingMachine = false;
	SelectedPieceKind = Kind;
	DestroyGhostActors();
}

void UCountyConstructionSubsystem::SelectMachineKind(const ECountyMachineKind Kind)
{
	bPlacingMachine = true;
	SelectedMachineKind = Kind;
	DestroyGhostActors();
}

void UCountyConstructionSubsystem::SetPlacingMachineMode(const bool bMachineMode)
{
	bPlacingMachine = bMachineMode;
	DestroyGhostActors();
}

void UCountyConstructionSubsystem::RotateGhost(const int32 StepDegrees)
{
	const int32 Inc = bPlacingMachine ? 15 : 90;
	CurrentRotationDeg = (CurrentRotationDeg + (StepDegrees >= 0 ? Inc : -Inc) + 360) % 360;
}

void UCountyConstructionSubsystem::StepFloorLevel(const int32 Delta)
{
	CurrentFloorLevel = FMath::Clamp(CurrentFloorLevel + Delta, 0, 2);
}

void UCountyConstructionSubsystem::CycleFinishStyle()
{
	SelectedFinishStyle = static_cast<ECountyBuildFinishStyle>((static_cast<int32>(SelectedFinishStyle) + 1) % 6);
}

void UCountyConstructionSubsystem::SetFinishStyle(const ECountyBuildFinishStyle Style)
{
	SelectedFinishStyle = Style;
}

void UCountyConstructionSubsystem::DestroyGhostActors()
{
	if (IsValid(GhostModuleActor))
	{
		GhostModuleActor->Destroy();
		GhostModuleActor = nullptr;
	}
	if (IsValid(GhostMachineActor))
	{
		GhostMachineActor->Destroy();
		GhostMachineActor = nullptr;
	}
}

void UCountyConstructionSubsystem::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (BannerTimer > 0.0f)
	{
		BannerTimer = FMath::Max(0.0f, BannerTimer - DeltaTime);
		if (BannerTimer <= 0.0f)
		{
			LastStatusBanner.Reset();
		}
	}

	ActiveTrucks.RemoveAll([](const TObjectPtr<ACountyDeliveryTruck>& T) { return !IsValid(T); });

	if (bBuildModeActive && GetWorld())
	{
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
		{
			RefreshGhostTransformAndValidity(PC);
		}
	}

	TickBusinessesAndEmployees(DeltaTime);
}

void UCountyConstructionSubsystem::RefreshGhostTransformAndValidity(APlayerController* PC)
{
	UWorld* World = GetWorld();
	if (!World || !PC || !PC->GetPawn())
	{
		return;
	}

	FVector ViewLoc;
	FRotator ViewRot;
	PC->GetPlayerViewPoint(ViewLoc, ViewRot);
	const FVector AimWorld = ViewLoc + ViewRot.Vector() * 480.0f;

	ActiveBuildPlotId = FindPlotAtLocation(AimWorld);
	if (ActiveBuildPlotId.IsEmpty())
	{
		ActiveBuildPlotId = FindPlotAtLocation(PC->GetPawn()->GetActorLocation());
	}

	const FCountyPlotState* Plot = FindPlotById(ActiveBuildPlotId);
	if (!Plot)
	{
		bLastGhostValid = false;
		LastGhostReason = TEXT("Stand near a Property Plot to build");
		DestroyGhostActors();
		return;
	}

	const int32 GX = FMath::RoundToInt((AimWorld.X - Plot->CenterWorld.X) / 200.0f);
	const int32 GY = FMath::RoundToInt((AimWorld.Y - Plot->CenterWorld.Y) / 200.0f);
	GhostGridX = GX;
	GhostGridY = GY;
	const FVector SnappedPos(
		Plot->CenterWorld.X + GX * 200.0f,
		Plot->CenterWorld.Y + GY * 200.0f,
		Plot->CenterWorld.Z + CurrentFloorLevel * 300.0f);
	GhostMachineWorld = FVector(AimWorld.X, AimWorld.Y, Plot->CenterWorld.Z + CurrentFloorLevel * 300.0f + 32.0f);

	if (bPlacingMachine)
	{
		if (IsValid(GhostModuleActor)) { GhostModuleActor->Destroy(); GhostModuleActor = nullptr; }
		if (!IsValid(GhostMachineActor))
		{
			FActorSpawnParameters SP;
			SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			GhostMachineActor = World->SpawnActor<ACountyPlacedMachine>(ACountyPlacedMachine::StaticClass(), GhostMachineWorld, FRotator::ZeroRotator, SP);
			if (GhostMachineActor)
			{
				GhostMachineActor->ConfigureMachine(Plot->PlotId, SelectedMachineKind, true, true);
			}
		}

		bLastGhostValid = Plot->bOwned;
		if (!Plot->bOwned)
		{
			LastGhostReason = TEXT("Plot not owned — Buy for $10,000");
		}
		else if (const int32* Qty = Plot->MachineStock.Find(SelectedMachineKind); !Qty || *Qty <= 0)
		{
			bLastGhostValid = false;
			LastGhostReason = FString::Printf(TEXT("Order %s via Phone [P] -> BuildMart!"), *ACountyPlacedMachine::GetMachineDisplayName(SelectedMachineKind));
		}
		else
		{
			LastGhostReason = FString::Printf(TEXT("Ready to install %s on %s"), *ACountyPlacedMachine::GetMachineDisplayName(SelectedMachineKind), *Plot->DisplayName);
		}

		if (GhostMachineActor)
		{
			GhostMachineActor->SetActorLocationAndRotation(GhostMachineWorld, FRotator(0.0f, static_cast<float>(CurrentRotationDeg), 0.0f));
			GhostMachineActor->SetGhostValidity(bLastGhostValid);
		}
	}
	else
	{
		if (IsValid(GhostMachineActor)) { GhostMachineActor->Destroy(); GhostMachineActor = nullptr; }
		const bool bNeedsRebuild = !IsValid(GhostModuleActor)
			|| GhostModuleActor->GetPieceKind() != SelectedPieceKind
			|| GhostModuleActor->GetFinishStyle() != SelectedFinishStyle;
		if (bNeedsRebuild)
		{
			DestroyGhostActors();
			FActorSpawnParameters SP;
			SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			GhostModuleActor = World->SpawnActor<ACountyBuildModuleActor>(ACountyBuildModuleActor::StaticClass(), SnappedPos, FRotator(0.0f, static_cast<float>(CurrentRotationDeg), 0.0f), SP);
			if (GhostModuleActor)
			{
				GhostModuleActor->BuildGeometry(TEXT("GHOST"), Plot->PlotId, GX, GY, CurrentFloorLevel, SelectedPieceKind, CurrentRotationDeg, SelectedFinishStyle, true, true);
			}
		}

		FString CheckReason;
		bLastGhostValid = false;
		if (!Plot->bOwned)
		{
			CheckReason = TEXT("Plot not owned — Buy for $10,000 [E] or Phone [P]");
		}
		else
		{
			const float HX = Plot->SizeCm.X * 0.5f;
			const float HY = Plot->SizeCm.Y * 0.5f;
			if (FMath::Abs(GX * 200.0f) >= HX || FMath::Abs(GY * 200.0f) >= HY)
			{
				CheckReason = TEXT("Outside plot boundary");
			}
			else if (!ValidateModuleSupport(*Plot, SelectedPieceKind, GX, GY, CurrentFloorLevel))
			{
				CheckReason = (SelectedPieceKind == ECountyBuildPieceKind::Roof || SelectedPieceKind == ECountyBuildPieceKind::SlopedRoof)
					? TEXT("Roof needs Wall or Floor support underneath")
					: TEXT("Needs Foundation or Floor support underneath");
			}
			else if (ValidateModuleOverlap(*Plot, SelectedPieceKind, GX, GY, CurrentFloorLevel))
			{
				CheckReason = TEXT("Overlaps existing piece in this cell");
			}
			else
			{
				const FCountyMaterialCost Need = GetPieceMaterialCost(SelectedPieceKind);
				bool bHaveStock = true;
				for (int32 i = 0; i < static_cast<int32>(ECountyMaterialType::Count); ++i)
				{
					const ECountyMaterialType T = static_cast<ECountyMaterialType>(i);
					if (Plot->MaterialStock.GetByType(T) < Need.GetByType(T))
					{
						CheckReason = FString::Printf(TEXT("Need %d %s (Order on Phone [P] -> BuildMart!)"),
							Need.GetByType(T), *GetMaterialDisplayName(T));
						bHaveStock = false;
						break;
					}
				}
				if (bHaveStock)
				{
					bLastGhostValid = true;
					CheckReason = FString::Printf(TEXT("Click to build %s on %s"), *GetPieceDisplayName(SelectedPieceKind), *Plot->DisplayName);
				}
			}
		}
		LastGhostReason = CheckReason;
		if (GhostModuleActor)
		{
			GhostModuleActor->SetActorLocationAndRotation(SnappedPos, FRotator(0.0f, static_cast<float>(CurrentRotationDeg), 0.0f));
			GhostModuleActor->SetGhostValidity(bLastGhostValid);
		}
	}
}

bool UCountyConstructionSubsystem::ValidateModuleSupport(
	const FCountyPlotState& Plot, const ECountyBuildPieceKind Kind, const int32 GX, const int32 GY, const int32 FloorLevel) const
{
	if (Kind == ECountyBuildPieceKind::Foundation || Kind == ECountyBuildPieceKind::Fence)
	{
		return FloorLevel == 0;
	}
	for (const TWeakObjectPtr<ACountyBuildModuleActor>& M : Plot.BuiltModules)
	{
		if (!M.IsValid()) continue;
		const ECountyBuildPieceKind MK = M->GetPieceKind();
		if (M->GetGridX() == GX && M->GetGridY() == GY && M->GetFloorLevel() == FloorLevel)
		{
			if (Kind == ECountyBuildPieceKind::Roof || Kind == ECountyBuildPieceKind::SlopedRoof)
			{
				if (MK == ECountyBuildPieceKind::Wall || MK == ECountyBuildPieceKind::WoodFrame
					|| MK == ECountyBuildPieceKind::DoorFrame || MK == ECountyBuildPieceKind::WindowWall
					|| MK == ECountyBuildPieceKind::Floor || MK == ECountyBuildPieceKind::Foundation)
				{
					return true;
				}
			}
			else if (MK == ECountyBuildPieceKind::Foundation || MK == ECountyBuildPieceKind::Floor)
			{
				return true;
			}
		}
		if (FloorLevel > 0 && M->GetGridX() == GX && M->GetGridY() == GY && M->GetFloorLevel() == FloorLevel - 1)
		{
			if (MK == ECountyBuildPieceKind::Wall || MK == ECountyBuildPieceKind::Column || MK == ECountyBuildPieceKind::Floor)
			{
				return true;
			}
		}
	}
	return false;
}

bool UCountyConstructionSubsystem::ValidateModuleOverlap(
	const FCountyPlotState& Plot, const ECountyBuildPieceKind Kind, const int32 GX, const int32 GY, const int32 FloorLevel) const
{
	auto IsWallSlot = [](const ECountyBuildPieceKind K)
	{
		return K == ECountyBuildPieceKind::Wall || K == ECountyBuildPieceKind::WoodFrame
			|| K == ECountyBuildPieceKind::HalfWall || K == ECountyBuildPieceKind::DoorFrame
			|| K == ECountyBuildPieceKind::WindowWall;
	};
	for (const TWeakObjectPtr<ACountyBuildModuleActor>& M : Plot.BuiltModules)
	{
		if (!M.IsValid() || M->GetGridX() != GX || M->GetGridY() != GY || M->GetFloorLevel() != FloorLevel)
		{
			continue;
		}
		const ECountyBuildPieceKind MK = M->GetPieceKind();
		if (MK == Kind) return true;
		if (IsWallSlot(MK) && IsWallSlot(Kind) && (M->GetRotationDeg() % 180) == (CurrentRotationDeg % 180)) return true;
	}
	return false;
}

bool UCountyConstructionSubsystem::TryPlaceAtGhost(APlayerController* PC)
{
	if (!bBuildModeActive) return false;
	RefreshGhostTransformAndValidity(PC);
	FString Reason;
	if (bPlacingMachine)
	{
		return PlaceMachineOnPlot(ActiveBuildPlotId, SelectedMachineKind, GhostMachineWorld, static_cast<float>(CurrentRotationDeg), Reason);
	}
	return PlaceModuleOnPlot(ActiveBuildPlotId, SelectedPieceKind, GhostGridX, GhostGridY, CurrentFloorLevel, CurrentRotationDeg, SelectedFinishStyle, Reason);
}

bool UCountyConstructionSubsystem::PlaceModuleOnPlot(
	const FString& PlotId,
	const ECountyBuildPieceKind Kind,
	const int32 GridX,
	const int32 GridY,
	const int32 FloorLevel,
	const int32 RotationDeg,
	const ECountyBuildFinishStyle Finish,
	FString& OutReason)
{
	FCountyPlotState* Plot = FindPlotMutable(PlotId);
	if (!Plot || !Plot->bOwned)
	{
		OutReason = TEXT("Plot not owned");
		return false;
	}
	const float HX = Plot->SizeCm.X * 0.5f;
	const float HY = Plot->SizeCm.Y * 0.5f;
	if (FMath::Abs(GridX * 200.0f) >= HX || FMath::Abs(GridY * 200.0f) >= HY)
	{
		OutReason = TEXT("Out of bounds");
		return false;
	}
	if (!ValidateModuleSupport(*Plot, Kind, GridX, GridY, FloorLevel))
	{
		OutReason = TEXT("Needs supporting Foundation/Floor");
		return false;
	}
	const int32 SavedRot = CurrentRotationDeg;
	CurrentRotationDeg = RotationDeg;
	const bool bOverlap = ValidateModuleOverlap(*Plot, Kind, GridX, GridY, FloorLevel);
	CurrentRotationDeg = SavedRot;
	if (bOverlap)
	{
		OutReason = TEXT("Overlaps existing module");
		return false;
	}

	const FCountyMaterialCost Cost = GetPieceMaterialCost(Kind);
	for (int32 i = 0; i < static_cast<int32>(ECountyMaterialType::Count); ++i)
	{
		const ECountyMaterialType T = static_cast<ECountyMaterialType>(i);
		if (Plot->MaterialStock.GetByType(T) < Cost.GetByType(T))
		{
			OutReason = FString::Printf(TEXT("Need %d %s delivered from BuildMart"), Cost.GetByType(T), *GetMaterialDisplayName(T));
			PostBanner(OutReason);
			return false;
		}
	}
	for (int32 i = 0; i < static_cast<int32>(ECountyMaterialType::Count); ++i)
	{
		const ECountyMaterialType T = static_cast<ECountyMaterialType>(i);
		Plot->MaterialStock.AddByType(T, -Cost.GetByType(T));
	}

	if (GetWorld())
	{
		const FVector Pos(
			Plot->CenterWorld.X + GridX * 200.0f,
			Plot->CenterWorld.Y + GridY * 200.0f,
			Plot->CenterWorld.Z + FloorLevel * 300.0f);
		FActorSpawnParameters SP;
		SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ACountyBuildModuleActor* Mod = GetWorld()->SpawnActor<ACountyBuildModuleActor>(
			ACountyBuildModuleActor::StaticClass(), Pos, FRotator(0.0f, static_cast<float>(RotationDeg), 0.0f), SP))
		{
			const FString ModId = FString::Printf(TEXT("MOD-%04llu"), CommandCounter++);
			Mod->BuildGeometry(ModId, Plot->PlotId, GridX, GridY, FloorLevel, Kind, RotationDeg, Finish, false, true);
			Plot->BuiltModules.Add(Mod);
			PlayCountySFX(GetWorld(), TEXT("/Game/County/Audio/SFX/SFX_BuildHammer.SFX_BuildHammer"), Pos, 0.65f);
		}
	}
	if (Plot->PlotActor.IsValid())
	{
		Plot->PlotActor->RefreshVisualState(Plot->bOwned, Plot->bDeliveryBayUpgraded, Plot->MaterialStock, Plot->MachineStock.Num());
	}
	OutReason = TEXT("Built");
	return true;
}

bool UCountyConstructionSubsystem::PlaceMachineOnPlot(
	const FString& PlotId,
	const ECountyMachineKind Kind,
	const FVector& WorldPos,
	const float YawDeg,
	FString& OutReason)
{
	FCountyPlotState* Plot = FindPlotMutable(PlotId);
	if (!Plot || !Plot->bOwned)
	{
		OutReason = TEXT("Plot not owned");
		return false;
	}
	int32* StockCount = Plot->MachineStock.Find(Kind);
	if (!StockCount || *StockCount <= 0)
	{
		OutReason = TEXT("Order machine from BuildMart first");
		PostBanner(OutReason);
		return false;
	}
	*StockCount -= 1;

	if (GetWorld())
	{
		FActorSpawnParameters SP;
		SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ACountyPlacedMachine* Mach = GetWorld()->SpawnActor<ACountyPlacedMachine>(
			ACountyPlacedMachine::StaticClass(), WorldPos, FRotator(0.0f, YawDeg, 0.0f), SP))
		{
			Mach->ConfigureMachine(Plot->PlotId, Kind, false, true);
			Plot->PlacedMachines.Add(Mach);
		}
	}
	if (Plot->PlotActor.IsValid())
	{
		Plot->PlotActor->RefreshVisualState(Plot->bOwned, Plot->bDeliveryBayUpgraded, Plot->MaterialStock, Plot->MachineStock.Num());
	}
	PostBanner(FString::Printf(TEXT("Installed %s"), *ACountyPlacedMachine::GetMachineDisplayName(Kind)));
	OutReason = TEXT("Installed");
	return true;
}

bool UCountyConstructionSubsystem::UpgradeOrCustomizeModule(ACountyBuildModuleActor* Module)
{
	if (!IsValid(Module)) return false;
	FCountyPlotState* Plot = FindPlotMutable(Module->GetPlotId());
	if (!Plot || !Plot->bOwned) return false;

	if (Module->GetPieceKind() == ECountyBuildPieceKind::WoodFrame)
	{
		if (Plot->MaterialStock.Cladding < 1)
		{
			PostBanner(TEXT("Need 1 Cladding delivered from BuildMart to finish framing!"));
			return false;
		}
		Plot->MaterialStock.Cladding -= 1;
		Module->BuildGeometry(
			Module->GetModuleId(), Module->GetPlotId(),
			Module->GetGridX(), Module->GetGridY(), Module->GetFloorLevel(),
			ECountyBuildPieceKind::Wall, Module->GetRotationDeg(), SelectedFinishStyle, false, true);
		PostBanner(FString::Printf(TEXT("Finished framing into %s Wall!"), *GetFinishDisplayName(SelectedFinishStyle)));
		if (Plot->PlotActor.IsValid())
		{
			Plot->PlotActor->RefreshVisualState(Plot->bOwned, Plot->bDeliveryBayUpgraded, Plot->MaterialStock, Plot->MachineStock.Num());
		}
		return true;
	}

	const ECountyBuildFinishStyle NextStyle = SelectedFinishStyle != Module->GetFinishStyle()
		? SelectedFinishStyle
		: static_cast<ECountyBuildFinishStyle>((static_cast<int32>(Module->GetFinishStyle()) + 1) % 6);
	Module->BuildGeometry(
		Module->GetModuleId(), Module->GetPlotId(),
		Module->GetGridX(), Module->GetGridY(), Module->GetFloorLevel(),
		Module->GetPieceKind(), Module->GetRotationDeg(), NextStyle, false, true);
	PostBanner(FString::Printf(TEXT("Customized finish -> %s"), *GetFinishDisplayName(NextStyle)));
	return true;
}

bool UCountyConstructionSubsystem::TryUpgradeAimedModule(APlayerController* PC)
{
	if (!GetWorld() || !PC) return false;
	FVector Loc; FRotator Rot;
	PC->GetPlayerViewPoint(Loc, Rot);
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Loc, Loc + Rot.Vector() * 650.0f, ECC_Visibility))
	{
		if (ACountyBuildModuleActor* Mod = Cast<ACountyBuildModuleActor>(Hit.GetActor()))
		{
			return UpgradeOrCustomizeModule(Mod);
		}
	}
	return false;
}

bool UCountyConstructionSubsystem::TryDemolishAimedModule(APlayerController* PC)
{
	if (!GetWorld() || !PC) return false;
	FVector Loc; FRotator Rot;
	PC->GetPlayerViewPoint(Loc, Rot);
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Loc, Loc + Rot.Vector() * 650.0f, ECC_Visibility))
	{
		if (ACountyBuildModuleActor* Mod = Cast<ACountyBuildModuleActor>(Hit.GetActor()))
		{
			if (FCountyPlotState* Plot = FindPlotMutable(Mod->GetPlotId()))
			{
				const FCountyMaterialCost Cost = GetPieceMaterialCost(Mod->GetPieceKind());
				for (int32 i = 0; i < static_cast<int32>(ECountyMaterialType::Count); ++i)
				{
					const ECountyMaterialType T = static_cast<ECountyMaterialType>(i);
					Plot->MaterialStock.AddByType(T, Cost.GetByType(T) / 2);
				}
				Plot->BuiltModules.RemoveAll([Mod](const TWeakObjectPtr<ACountyBuildModuleActor>& M) { return M.Get() == Mod; });
				if (Plot->PlotActor.IsValid())
				{
					Plot->PlotActor->RefreshVisualState(Plot->bOwned, Plot->bDeliveryBayUpgraded, Plot->MaterialStock, Plot->MachineStock.Num());
				}
			}
			Mod->Destroy();
			PostBanner(TEXT("Dismantled module (50% materials salvaged to plot stock)"));
			return true;
		}
	}
	return false;
}

FCountyMaterialCost UCountyConstructionSubsystem::ComputeTemplateMaterialCost(const FCountyBuildingTemplate& Template)
{
	FCountyMaterialCost Total;
	for (const FCountyTemplateModuleSpec& M : Template.Modules)
	{
		const FCountyMaterialCost C = GetPieceMaterialCost(M.Kind);
		for (int32 i = 0; i < static_cast<int32>(ECountyMaterialType::Count); ++i)
		{
			const ECountyMaterialType T = static_cast<ECountyMaterialType>(i);
			Total.AddByType(T, C.GetByType(T));
		}
	}
	return Total;
}

bool UCountyConstructionSubsystem::SavePlotAsBlueprint(const FString& PlotId, const FString& Name)
{
	const FCountyPlotState* Plot = FindPlotById(PlotId);
	if (!Plot || !Plot->bOwned || Plot->BuiltModules.Num() == 0)
	{
		PostBanner(TEXT("Build at least 1 structure piece before saving Blueprint!"));
		return false;
	}
	FCountyBuildingTemplate T;
	T.TemplateId = FString::Printf(TEXT("custom_%llu"), CommandCounter++);
	T.DisplayName = Name.IsEmpty() ? FString::Printf(TEXT("Custom Build (%s)"), *Plot->DisplayName) : Name;
	T.Category = TEXT("Custom Blueprint");
	for (const TWeakObjectPtr<ACountyBuildModuleActor>& M : Plot->BuiltModules)
	{
		if (M.IsValid())
		{
			T.Modules.Add({M->GetGridX(), M->GetGridY(), M->GetFloorLevel(), M->GetPieceKind(), M->GetRotationDeg(), M->GetFinishStyle()});
		}
	}
	for (const TWeakObjectPtr<ACountyPlacedMachine>& Mac : Plot->PlacedMachines)
	{
		if (Mac.IsValid())
		{
			T.Machines.Add({Mac->GetActorLocation() - Plot->CenterWorld, static_cast<float>(Mac->GetActorRotation().Yaw), Mac->GetMachineKind()});
		}
	}
	Blueprints.Add(T);
	PostBanner(FString::Printf(TEXT("Saved Blueprint: %s (%d pieces)"), *T.DisplayName, T.Modules.Num()));
	return true;
}

bool UCountyConstructionSubsystem::ApplyBlueprintToPlot(const FString& PlotId, const FString& TemplateId, FString& OutReason)
{
	FCountyPlotState* Plot = FindPlotMutable(PlotId);
	if (!Plot || !Plot->bOwned)
	{
		OutReason = TEXT("Own the plot first!");
		return false;
	}
	const FCountyBuildingTemplate* T = Blueprints.FindByPredicate([&](const FCountyBuildingTemplate& B) { return B.TemplateId == TemplateId; });
	if (!T)
	{
		OutReason = TEXT("Blueprint not found");
		return false;
	}
	const FCountyMaterialCost Need = ComputeTemplateMaterialCost(*T);
	for (int32 i = 0; i < static_cast<int32>(ECountyMaterialType::Count); ++i)
	{
		const ECountyMaterialType MatT = static_cast<ECountyMaterialType>(i);
		if (Plot->MaterialStock.GetByType(MatT) < Need.GetByType(MatT))
		{
			OutReason = FString::Printf(TEXT("Missing %d %s — Order from BuildMart via Phone [P]!"),
				Need.GetByType(MatT) - Plot->MaterialStock.GetByType(MatT), *GetMaterialDisplayName(MatT));
			PostBanner(OutReason);
			return false;
		}
	}
	int32 BuiltCount = 0;
	for (const FCountyTemplateModuleSpec& M : T->Modules)
	{
		FString ModReason;
		if (PlaceModuleOnPlot(PlotId, M.Kind, M.GridX, M.GridY, M.FloorLevel, M.RotationDegrees, M.FinishStyle, ModReason))
		{
			++BuiltCount;
		}
	}
	for (const FCountyTemplateMachineSpec& Mac : T->Machines)
	{
		FString MacReason;
		PlaceMachineOnPlot(PlotId, Mac.MachineKind, Plot->CenterWorld + Mac.LocalOffsetCm, Mac.YawDegrees, MacReason);
	}
	OutReason = FString::Printf(TEXT("Constructed Blueprint %s (%d modules)!"), *T->DisplayName, BuiltCount);
	PostBanner(OutReason);
	return BuiltCount > 0;
}

bool UCountyConstructionSubsystem::CheckPlotHasUtilitiesForMachine(const FString& PlotId, const ECountyMachineKind Kind) const
{
	const FCountyPlotState* Plot = FindPlotById(PlotId);
	if (!Plot) return false;
	const int32 NeedPwr = FMath::Max(0, ACountyPlacedMachine::GetMachinePowerDraw(Kind));
	const int32 NeedWtr = FMath::Max(0, ACountyPlacedMachine::GetMachineWaterDraw(Kind));
	bool HasPwr = NeedPwr == 0;
	bool HasWtr = NeedWtr == 0;
	for (const TWeakObjectPtr<ACountyPlacedMachine>& M : Plot->PlacedMachines)
	{
		if (!M.IsValid()) continue;
		if (M->GetMachineKind() == ECountyMachineKind::UtilityPanel) HasPwr = true;
		if (M->GetMachineKind() == ECountyMachineKind::WaterNode) HasWtr = true;
	}
	return HasPwr && HasWtr;
}

void UCountyConstructionSubsystem::HandleIllicitMachineCycleCompleted(const FString& PlotId, const FVector& WorldLoc)
{
	const FCountyPlotState* Plot = FindPlotById(PlotId);
	bool HasScrubber = false;
	if (Plot)
	{
		for (const TWeakObjectPtr<ACountyPlacedMachine>& M : Plot->PlacedMachines)
		{
			if (M.IsValid() && M->GetMachineKind() == ECountyMachineKind::AirScrubber)
			{
				HasScrubber = true;
				break;
			}
		}
	}
	if (!HasScrubber && GetWorld())
	{
		if (UCountyPoliceDispatchSubsystem* Police = GetWorld()->GetSubsystem<UCountyPoliceDispatchSubsystem>())
		{
			Police->TriggerDispatchAlert(WorldLoc, GetWorld()->GetFirstPlayerController());
			PostBanner(TEXT("ALERT: Unfiltered lab vapor triggered Sheriff dispatch! Install an Air Scrubber!"));
		}
	}
}

FVector UCountyConstructionSubsystem::GetTownHallArmoryLocation() const
{
	return IsValid(TownHallArmoryActor) ? TownHallArmoryActor->GetActorLocation() : FVector(-24150.0f, -2600.0f, 586.0f);
}

TArray<FVector> UCountyConstructionSubsystem::GetActiveDeliveryTruckLocations() const
{
	TArray<FVector> Out;
	for (const TObjectPtr<ACountyDeliveryTruck>& T : ActiveTrucks)
	{
		if (IsValid(T))
		{
			Out.Add(T->GetActorLocation());
		}
	}
	return Out;
}
