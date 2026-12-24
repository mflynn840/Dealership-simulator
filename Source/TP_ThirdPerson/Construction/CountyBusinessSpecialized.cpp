// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyConstructionSubsystem.h"

#include "Combat/CountyHealthComponent.h"
#include "Construction/CountyArcadeMinigameWidget.h"
#include "Construction/CountyBuildActors.h"
#include "Construction/CountyBusinessActors.h"
#include "Construction/CountyBusinessCheckpoint.h"
#include "Construction/CountyLedgerCheckpoint.h"
#include "Construction/CountyWorldSaveGame.h"
#include "CountyGameplayContracts/CountyVehicleInterfaces.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/SecureHash.h"
#include "Quests/CountyQuestSubsystem.h"

namespace
{
	county::sim::EntityId DomainIdForKey(const FString& Key)
	{
		FGuid Guid;
		if (!FGuid::ParseExact(FMD5::HashAnsiString(*Key), EGuidFormats::Digits, Guid))
		{
			return {};
		}
		return county::sim::EntityId::parse(TCHAR_TO_UTF8(*Guid.ToString(EGuidFormats::DigitsWithHyphensLower)))
			.value_or(county::sim::EntityId{});
	}

	TOptional<ECountyMachineKind> SpecializedMachineForStep(const ECountyBusinessType Type, const int32 Step)
	{
		switch (Type)
		{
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
		default:
			break;
		}
		return {};
	}
}

void UCountyConstructionSubsystem::EnsurePlotDomainInitialized(FCountyPlotState& Plot)
{
	if (!CountyDomains) return;
	const auto SiteId = DomainIdForKey(TEXT("business.site.") + Plot.PlotId);
	const auto WalletId = DomainIdForKey(TEXT("company.wallet.") + Plot.PlotId);
	(void)Bank.open_wallet(WalletId, PlayerOwnerId, "company");
	if (const auto W = Bank.wallet(WalletId))
	{
		Plot.Business.CompanyWalletCents = W->balance_minor_units;
	}

	(void)CountyDomains->register_fuel_station(
		SiteId, PlayerOwnerId, PlayerWalletId, DomainEscrowWalletId,
		Plot.Business.FuelTankCapacityMl, 50000, Plot.Business.FuelPricePerLiterCents);
	(void)CountyDomains->register_repair_shop(
		SiteId, PlayerOwnerId, PlayerWalletId, DomainWarrantyWalletId);
	(void)CountyDomains->register_property(
		SiteId, PlayerOwnerId, PlayerWalletId, Plot.PriceCents > 0 ? Plot.PriceCents : 1500000, true);
	(void)CountyDomains->register_clinic(
		SiteId, PlayerOwnerId, PlayerWalletId, DomainPublicWalletId, Plot.Business.ClinicSuppliesRemaining);
	(void)CountyDomains->register_warehouse(
		DomainIdForKey(TEXT("county.warehouse.main")), PlayerOwnerId, PlayerWalletId, 2000);
}

bool UCountyConstructionSubsystem::DepositToCompanyWallet(const FString& PlotId, const int64 AmountCents)
{
	FCountyPlotState* Plot = FindPlotMutable(PlotId);
	if (!Plot || !Plot->bOwned || AmountCents <= 0 || !GetWorld() || GetWorld()->GetNetMode() == NM_Client)
	{
		return false;
	}
	EnsurePlotDomainInitialized(*Plot);
	const auto CompanyWalletId = DomainIdForKey(TEXT("company.wallet.") + PlotId);
	const auto CmdId = DomainIdForKey(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
	const auto Res = Bank.transfer(CmdId, PlayerOwnerId, PlayerWalletId, CompanyWalletId,
		AmountCents, "Owner capital deposit", CurrentSimTime());
	if (Res.error != county::sim::BankError::None)
	{
		PostBanner(TEXT("Insufficient personal funds for company deposit."));
		return false;
	}
	Plot->Business.CompanyWalletCents = Res.credit_wallet_balance;
	TransactionLog.Insert(FString::Printf(TEXT("-$%lld  Capital Deposit -> %s"), AmountCents / 100, *Plot->DisplayName), 0);
	if (TransactionLog.Num() > 24) TransactionLog.SetNum(24);
	return true;
}

bool UCountyConstructionSubsystem::WithdrawFromCompanyWallet(const FString& PlotId, const int64 AmountCents, const bool bRequesterIsOwner)
{
	FCountyPlotState* Plot = FindPlotMutable(PlotId);
	if (!Plot || !Plot->bOwned || AmountCents <= 0 || !GetWorld() || GetWorld()->GetNetMode() == NM_Client)
	{
		return false;
	}
	if (!bRequesterIsOwner)
	{
		PostBanner(TEXT("Denied: Employees cannot withdraw company funds."));
		return false;
	}
	EnsurePlotDomainInitialized(*Plot);
	const auto CompanyWalletId = DomainIdForKey(TEXT("company.wallet.") + PlotId);
	const auto CmdId = DomainIdForKey(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
	const auto Res = Bank.transfer(CmdId, PlayerOwnerId, CompanyWalletId, PlayerWalletId,
		AmountCents, "Company owner draw", CurrentSimTime());
	if (Res.error != county::sim::BankError::None)
	{
		PostBanner(TEXT("Company wallet has insufficient funds for withdrawal."));
		return false;
	}
	Plot->Business.CompanyWalletCents = Res.debit_wallet_balance;
	TransactionLog.Insert(FString::Printf(TEXT("+$%lld  Owner Draw <- %s"), AmountCents / 100, *Plot->DisplayName), 0);
	if (TransactionLog.Num() > 24) TransactionLog.SetNum(24);
	return true;
}

bool UCountyConstructionSubsystem::PromoteEmployeeToManager(const FString& EmployeeId)
{
	for (FCountyEmployeeRecord& E : HiredEmployees)
	{
		if (E.EmployeeId == EmployeeId)
		{
			const auto WorkerId = DomainIdForKey(TEXT("business.worker.") + EmployeeId);
			if (BusinessOperations && !BusinessOperations->set_worker_role(WorkerId, PlayerOwnerId, county::sim::CompanyRole::Manager))
			{
				return false;
			}
			E.bIsManager = true;
			E.MoodBanner = TEXT("Site Manager");
			if (E.WorldActor.IsValid())
			{
				E.WorldActor->ShowSpeechReaction(TEXT("Honored to manage operations!"));
				E.WorldActor->UpdateFromRecord(E);
			}
			return true;
		}
	}
	return false;
}

bool UCountyConstructionSubsystem::AdvanceSpecializedBusiness(FCountyPlotState& Plot, const bool bManualPlayerAction,
	const TOptional<ECountyMachineKind> AtMachine)
{
	using namespace county::sim;
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client || !CountyDomains || !BusinessOperations)
	{
		return false;
	}
	EnsurePlotDomainInitialized(Plot);

	const int32 Step = ((Plot.Business.LoopStepIndex % 4) + 4) % 4;
	const TOptional<ECountyMachineKind> RequiredMachine = SpecializedMachineForStep(Plot.Business.BusinessType, Step);
	if (AtMachine.IsSet() && RequiredMachine.IsSet() && AtMachine != RequiredMachine)
	{
		PostBanner(TEXT("The current step belongs at a different station."));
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
			if (bManualPlayerAction) PostBanner(TEXT("Connect Utility Panel / Water Node first."));
			return false;
		}
	}

	const ECountyBusinessType Type = Plot.Business.BusinessType;
	const auto SiteId = DomainIdForKey(TEXT("business.site.") + Plot.PlotId);
	const auto BuyerWallet = BusinessOperations->snapshot().buyer_wallet;
	const auto SupplierWallet = BusinessOperations->snapshot().supplier_wallet;
	const SimTime Now = CurrentSimTime();
	const auto CmdId = DomainIdForKey(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
	int64 StepCost = 0;
	int64 StepReward = 0;
	const FString StepText = GetBusinessLoopStepLabel(Type, Step, StepCost, StepReward);

	bool bStepOk = false;
	switch (Type)
	{
	case ECountyBusinessType::GasStation:
		if (Step == 0)
		{
			bStepOk = DeliverFuelTanker(Plot.PlotId, 200);
		}
		else if (Step == 1 || Step == 2)
		{
			bStepOk = DispenseFuelToVehicle(Plot.PlotId, Step == 2 ? 40 : 20, false);
		}
		else
		{
			// Convenience snack & pump reconciliation
			const auto Tx = Bank.transfer(CmdId, PlayerOwnerId, BuyerWallet, PlayerWalletId,
				FMath::RoundToInt64(24000.0 * Plot.Business.PriceMultiplier), "Gas station convenience & pump closeout", Now);
			bStepOk = (Tx.error == BankError::None);
			if (bStepOk)
			{
				Plot.Business.TotalRevenueCents += FMath::RoundToInt64(24000.0 * Plot.Business.PriceMultiplier);
				Plot.Business.LoopsCompleted += 1;
				Plot.Business.Reputation = FMath::Clamp(Plot.Business.Reputation + 1, 0, 100);
			}
		}
		break;

	case ECountyBusinessType::Landlord:
		if (Step == 0)
		{
			bStepOk = CompleteRentalMaintenance(Plot.PlotId);
		}
		else if (Step == 1 || Step == 2)
		{
			bStepOk = Plot.Business.bPropertyLeased
				? true
				: SignRentalLease(Plot.PlotId, TEXT("Cedar Household"), 52000, 52000);
		}
		else
		{
			bStepOk = CollectScheduledRent(Plot.PlotId, Plot.Business.RentPeriodsCollected + 1);
		}
		break;

	case ECountyBusinessType::RealEstateBrokerage:
		if (Step == 0)
		{
			bStepOk = ListPropertyOnBrokerage(Plot.PlotId, FMath::RoundToInt64(2900000.0 * Plot.Business.PriceMultiplier), 500);
		}
		else if (Step == 1 || Step == 2)
		{
			bStepOk = Plot.Business.bListedForSale;
		}
		else
		{
			bStepOk = ClosePropertyBrokerageSale(Plot.PlotId, TEXT("Enterprise Buyer Group"));
		}
		break;

	case ECountyBusinessType::ContractorBuilder:
		if (Step == 0)
		{
			bStepOk = AcceptConstructionBid(Plot.PlotId, TEXT("TPL_RetailStore"), 120000);
		}
		else if (Step == 1)
		{
			const auto ConId = DomainIdForKey(TEXT("contract.") + Plot.PlotId);
			bStepOk = (CountyDomains->deliver_contract_materials(PlayerOwnerId, ConId, 20) == DomainError::None)
				&& (CountyDomains->advance_contract_phase(PlayerOwnerId, ConId) == DomainError::None);
		}
		else if (Step == 2)
		{
			bStepOk = RunContractorCodeInspection(Plot.PlotId, true);
		}
		else
		{
			bStepOk = CompleteContractorMilestone(Plot.PlotId);
		}
		break;

	case ECountyBusinessType::DoctorsOffice:
		if (Step == 0)
		{
			const auto Tx = Bank.transfer(CmdId, PlayerOwnerId, PlayerWalletId, SupplierWallet, 11000, "Clinic supply restock", Now);
			bStepOk = (Tx.error == BankError::None);
			if (bStepOk)
			{
				Plot.Business.OperatingExpensesCents += 11000;
				Plot.Business.ClinicSuppliesRemaining += 4;
				(void)CountyDomains->register_clinic(SiteId, PlayerOwnerId, PlayerWalletId, DomainPublicWalletId, 4);
			}
		}
		else if (Step == 1 || Step == 2)
		{
			bStepOk = Plot.Business.ClinicSuppliesRemaining > 0;
		}
		else
		{
			bStepOk = CompleteClinicVisit(Plot.PlotId, World->GetFirstPlayerController() ? World->GetFirstPlayerController()->GetPawn() : nullptr, true, true);
		}
		break;

	case ECountyBusinessType::BotanicalCoop:
	case ECountyBusinessType::SynthesisLab:
	{
		const bool bSynth = (Type == ECountyBusinessType::SynthesisLab);
		if (bSynth && !WorldPolicy.bAllowRestrictedLab)
		{
			if (bManualPlayerAction) PostBanner(TEXT("Blocked by Lawful County Policy (Enable Restricted Scenarios in Phone if desired)."));
			return false;
		}
		if (!bSynth && !WorldPolicy.bBotanicalLicensed)
		{
			if (bManualPlayerAction) PostBanner(TEXT("Botanical Co-op license is currently suspended."));
			return false;
		}
		if (Step == 0)
		{
			const auto Tx = Bank.transfer(CmdId, PlayerOwnerId, PlayerWalletId, SupplierWallet, StepCost,
				bSynth ? "Fictional reagent token lot" : "Co-op seed token lot", Now);
			bStepOk = (Tx.error == BankError::None);
			if (bStepOk) Plot.Business.OperatingExpensesCents += StepCost;
		}
		else if (Step == 1 || Step == 2)
		{
			const bool bHasScrubber = Plot.PlacedMachines.ContainsByPredicate([](const auto& M)
				{ return M.IsValid() && M->GetMachineKind() == ECountyMachineKind::AirScrubber; });
			if (Step == 2 && bSynth && !bHasScrubber)
			{
				HandleIllicitMachineCycleCompleted(Plot.PlotId, Plot.CenterWorld);
			}
			bStepOk = CountyDomains->run_restricted_production(SiteId, bSynth, bHasScrubber || Step == 1, 1) == DomainError::None;
		}
		else
		{
			if (CountyDomains->restricted_token_balance(SiteId) <= 0)
			{
				return false;
			}
			const int64 Payout = FMath::RoundToInt64(static_cast<double>(StepReward) * Plot.Business.PriceMultiplier);
			const auto Tx = Bank.transfer(CmdId, PlayerOwnerId, BuyerWallet, PlayerWalletId, Payout,
				bSynth ? "Bounded scenario batch settlement" : "Licensed botanical contract settlement", Now);
			bStepOk = (Tx.error == BankError::None);
			if (bStepOk)
			{
				Plot.Business.TotalRevenueCents += Payout;
				Plot.Business.LoopsCompleted += 1;
				Plot.Business.Reputation = FMath::Clamp(Plot.Business.Reputation + 1, 0, 100);
			}
		}
		break;
	}

	default:
		break;
	}

	if (!bStepOk)
	{
		return false;
	}

	Plot.Business.LoopStepIndex = (Step + 1) % 4;
	if (Plot.Business.CounterActor.IsValid())
	{
		int64 NextC = 0, NextR = 0;
		Plot.Business.CounterActor->RefreshDisplay(
			Plot.Business, GetBusinessLoopStepLabel(Type, Plot.Business.LoopStepIndex, NextC, NextR));
	}
	if (bManualPlayerAction)
	{
		PostBanner(FString::Printf(TEXT("%s: Completed [%s]"), *GetBusinessDisplayName(Type), *StepText));
	}
	return true;
}

bool UCountyConstructionSubsystem::DeliverFuelTanker(const FString& PlotId, const int64 Liters)
{
	FCountyPlotState* Plot = FindPlotMutable(PlotId);
	if (!Plot || !Plot->bOwned || !CountyDomains || !BusinessOperations || Liters <= 0) return false;
	EnsurePlotDomainInitialized(*Plot);
	const auto SiteId = DomainIdForKey(TEXT("business.site.") + PlotId);
	const auto CmdId = DomainIdForKey(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
	const int64 WholesaleCents = Liters * 90; // $0.90/L wholesale
	const auto Err = CountyDomains->deliver_fuel(CmdId, PlayerOwnerId, SiteId,
		BusinessOperations->snapshot().supplier_wallet, Liters, WholesaleCents, CurrentSimTime());
	if (Err != county::sim::DomainError::None)
	{
		PostBanner(TEXT("Fuel tanker delivery rejected (check tank capacity or funds)."));
		return false;
	}
	if (const auto* St = CountyDomains->fuel_station(SiteId))
	{
		Plot->Business.FuelTankStockMl = St->stock_ml;
	}
	Plot->Business.OperatingExpensesCents += WholesaleCents;
	TransactionLog.Insert(FString::Printf(TEXT("-$%lld  Fuel Tanker (%lld L) -> %s"), WholesaleCents / 100, Liters, *Plot->DisplayName), 0);
	if (TransactionLog.Num() > 24) TransactionLog.SetNum(24);
	return true;
}

bool UCountyConstructionSubsystem::DispenseFuelToVehicle(const FString& PlotId, const int64 RequestedLiters, const bool bStopEarlyHalfFill)
{
	FCountyPlotState* Plot = FindPlotMutable(PlotId);
	if (!Plot || !Plot->bOwned || !CountyDomains || !BusinessOperations || RequestedLiters <= 0) return false;
	EnsurePlotDomainInitialized(*Plot);
	const auto SiteId = DomainIdForKey(TEXT("business.site.") + PlotId);
	const auto PumpId = DomainIdForKey(TEXT("fuel.pump.1.") + PlotId);
	const auto VehId = DomainIdForKey(TEXT("fuel.vehicle.") + PlotId);
	const auto BuyerWallet = BusinessOperations->snapshot().buyer_wallet;
	const auto MarketOwner = DomainIdForKey(TEXT("fuel.driver.market"));
	// Ensure driver entity matches buyer_wallet owner
	const auto WalletInfo = Bank.wallet(BuyerWallet);
	const auto DriverId = WalletInfo ? WalletInfo->owner_id : MarketOwner;
	const county::sim::SimTime Now = CurrentSimTime();

	const auto StartCmd = DomainIdForKey(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
	if (CountyDomains->start_pump(StartCmd, PumpId, SiteId, DriverId, BuyerWallet, VehId, RequestedLiters, Now) != county::sim::DomainError::None)
	{
		PostBanner(TEXT("Fuel pump cannot start (tank below reserve or pump busy)."));
		return false;
	}

	const int64 ActualMl = bStopEarlyHalfFill ? (RequestedLiters * 500) : (RequestedLiters * 1000);
	const int64 DispensedMl = CountyDomains->dispense_pump(PumpId, ActualMl);
	const auto SettleCmd = DomainIdForKey(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
	if (CountyDomains->settle_pump(SettleCmd, DriverId, PumpId, Now) != county::sim::DomainError::None)
	{
		return false;
	}

	// Refuel nearest physical vehicle implementing ICountyVehicleInterface on or near the station
	if (UWorld* World = GetWorld())
	{
		APawn* NearestVeh = nullptr;
		double BestDistSq = FMath::Square(1800.0);
		for (TActorIterator<APawn> It(World); It; ++It)
		{
			if (!It->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass())) continue;
			const double DistSq = FVector::DistSquared(It->GetActorLocation(), Plot->CenterWorld);
			if (DistSq < BestDistSq)
			{
				BestDistSq = DistSq;
				NearestVeh = *It;
			}
		}
		if (NearestVeh)
		{
			CountyGameplayContracts::Vehicle::RefuelLiters(NearestVeh, static_cast<float>(DispensedMl) / 1000.0f);
		}
	}

	if (const auto* St = CountyDomains->fuel_station(SiteId))
	{
		Plot->Business.FuelTankStockMl = St->stock_ml;
		Plot->Business.TotalRevenueCents = St->revenue_cents;
	}
	return true;
}

bool UCountyConstructionSubsystem::SignRentalLease(const FString& PlotId, const FString& TenantName,
	const int64 RentCents, const int64 DepositCents)
{
	FCountyPlotState* Plot = FindPlotMutable(PlotId);
	if (!Plot || !Plot->bOwned || !CountyDomains || !BusinessOperations) return false;
	EnsurePlotDomainInitialized(*Plot);
	const auto SiteId = DomainIdForKey(TEXT("business.site.") + PlotId);
	const auto LeaseId = DomainIdForKey(TEXT("lease.") + PlotId);
	const auto BuyerWallet = BusinessOperations->snapshot().buyer_wallet;
	const auto WalletInfo = Bank.wallet(BuyerWallet);
	const auto TenantId = WalletInfo ? WalletInfo->owner_id : PlayerOwnerId;
	const auto CmdId = DomainIdForKey(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
	if (CountyDomains->sign_lease(CmdId, SiteId, LeaseId, TenantId, BuyerWallet, DomainEscrowWalletId,
		RentCents, DepositCents, CurrentSimTime()) != county::sim::DomainError::None)
	{
		return false;
	}
	Plot->Business.bPropertyLeased = true;
	Plot->Business.ActiveTenantName = TenantName;
	return true;
}

bool UCountyConstructionSubsystem::CollectScheduledRent(const FString& PlotId, const int64 PeriodIndex)
{
	FCountyPlotState* Plot = FindPlotMutable(PlotId);
	if (!Plot || !Plot->bOwned || !CountyDomains) return false;
	EnsurePlotDomainInitialized(*Plot);
	const auto SiteId = DomainIdForKey(TEXT("business.site.") + PlotId);
	const auto CmdId = DomainIdForKey(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
	if (CountyDomains->collect_rent(CmdId, PlayerOwnerId, SiteId, PeriodIndex, CurrentSimTime()) != county::sim::DomainError::None)
	{
		return false;
	}
	if (const auto* Prop = CountyDomains->property(SiteId))
	{
		Plot->Business.TotalRevenueCents += Prop->lease.monthly_rent_cents;
	}
	Plot->Business.RentPeriodsCollected += 1;
	Plot->Business.LoopsCompleted += 1;
	return true;
}

bool UCountyConstructionSubsystem::CompleteRentalMaintenance(const FString& PlotId)
{
	FCountyPlotState* Plot = FindPlotMutable(PlotId);
	if (!Plot || !Plot->bOwned || !BusinessOperations) return false;
	if (!DebitPlayer(25000, FString::Printf(TEXT("Rental Unit Maintenance: %s"), *Plot->DisplayName)))
	{
		return false;
	}
	Plot->Business.OperatingExpensesCents += 25000;
	Plot->Business.MaintenanceRequestsOpen = FMath::Max(0, Plot->Business.MaintenanceRequestsOpen - 1);
	Plot->Business.QualityRating = FMath::Clamp(Plot->Business.QualityRating + 3, 0, 100);
	return true;
}

bool UCountyConstructionSubsystem::ListPropertyOnBrokerage(const FString& PlotId, const int64 AskingPriceCents, const int32 CommissionBps)
{
	FCountyPlotState* Plot = FindPlotMutable(PlotId);
	if (!Plot || !Plot->bOwned || !CountyDomains) return false;
	EnsurePlotDomainInitialized(*Plot);
	const auto SiteId = DomainIdForKey(TEXT("business.site.") + PlotId);
	const auto* Prop = CountyDomains->property(SiteId);
	if (!Prop) return false;
	const auto BrokerWalletId = DomainIdForKey(TEXT("company.wallet.") + PlotId);
	if (CountyDomains->list_property_for_sale(PlayerOwnerId, SiteId, Prop->revision, PlayerOwnerId,
		BrokerWalletId, AskingPriceCents, CommissionBps) != county::sim::DomainError::None)
	{
		return false;
	}
	Plot->Business.bListedForSale = true;
	Plot->Business.ListingAskingCents = AskingPriceCents;
	return true;
}

bool UCountyConstructionSubsystem::ClosePropertyBrokerageSale(const FString& PlotId, const FString& BuyerName)
{
	FCountyPlotState* Plot = FindPlotMutable(PlotId);
	if (!Plot || !Plot->bOwned || !CountyDomains || !BusinessOperations) return false;
	EnsurePlotDomainInitialized(*Plot);
	const auto SiteId = DomainIdForKey(TEXT("business.site.") + PlotId);
	const auto* Prop = CountyDomains->property(SiteId);
	if (!Prop || !Prop->listed_for_sale) return false;
	const auto BuyerWallet = BusinessOperations->snapshot().buyer_wallet;
	const auto WalletInfo = Bank.wallet(BuyerWallet);
	const auto BuyerId = WalletInfo ? WalletInfo->owner_id : DomainIdForKey(TEXT("buyer.") + BuyerName);

	const auto OfferCmd = DomainIdForKey(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
	if (CountyDomains->submit_property_escrow(OfferCmd, SiteId, BuyerId, BuyerWallet, DomainEscrowWalletId,
		Prop->asking_price_cents, CurrentSimTime()) != county::sim::DomainError::None)
	{
		return false;
	}
	Prop = CountyDomains->property(SiteId);
	const auto CloseCmd = DomainIdForKey(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
	if (!Prop || CountyDomains->close_property_sale(CloseCmd, PlayerOwnerId, SiteId, Prop->revision,
		CurrentSimTime()) != county::sim::DomainError::None)
	{
		return false;
	}
	const int64 Commission = (Plot->Business.ListingAskingCents * 500 + 5000) / 10000;
	Plot->Business.TotalRevenueCents += Commission;
	Plot->Business.CompanyWalletCents += Commission;
	Plot->Business.bListedForSale = false;
	Plot->Business.LoopsCompleted += 1;
	return true;
}

bool UCountyConstructionSubsystem::AcceptConstructionBid(const FString& PlotId, const FString& PlanId, const int64 MilestonePayoutCents)
{
	FCountyPlotState* Plot = FindPlotMutable(PlotId);
	if (!Plot || !Plot->bOwned || !CountyDomains || !BusinessOperations) return false;
	EnsurePlotDomainInitialized(*Plot);
	const auto ConId = DomainIdForKey(TEXT("contract.") + PlotId);
	if (CountyDomains->contract(ConId)) return true;
	const auto BuyerWallet = BusinessOperations->snapshot().buyer_wallet;
	const auto WalletInfo = Bank.wallet(BuyerWallet);
	const auto ClientId = WalletInfo ? WalletInfo->owner_id : PlayerOwnerId;
	const auto CmdId = DomainIdForKey(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
	if (CountyDomains->accept_contractor_bid(CmdId, ConId, PlayerOwnerId, PlayerWalletId, ClientId, BuyerWallet,
		DomainEscrowWalletId, DomainIdForKey(PlotId), TCHAR_TO_UTF8(*PlanId), 20, 3, MilestonePayoutCents,
		CurrentSimTime()) != county::sim::DomainError::None)
	{
		return false;
	}
	Plot->Business.bContractorInspectionPassed = false;
	return true;
}

bool UCountyConstructionSubsystem::RunContractorCodeInspection(const FString& PlotId, const bool bPassInspection)
{
	FCountyPlotState* Plot = FindPlotMutable(PlotId);
	if (!Plot || !Plot->bOwned || !CountyDomains) return false;
	const auto ConId = DomainIdForKey(TEXT("contract.") + PlotId);
	const auto InspectorId = DomainIdForKey(TEXT("county.building.inspector"));
	if (CountyDomains->inspect_contract_work(InspectorId, ConId, bPassInspection, bPassInspection ? 0 : 1) != county::sim::DomainError::None)
	{
		return false;
	}
	Plot->Business.bContractorInspectionPassed = bPassInspection;
	return true;
}

bool UCountyConstructionSubsystem::CompleteContractorMilestone(const FString& PlotId)
{
	FCountyPlotState* Plot = FindPlotMutable(PlotId);
	if (!Plot || !Plot->bOwned || !CountyDomains) return false;
	const auto ConId = DomainIdForKey(TEXT("contract.") + PlotId);
	const auto CmdId = DomainIdForKey(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
	if (CountyDomains->settle_contract_milestone(CmdId, PlayerOwnerId, ConId, CurrentSimTime()) != county::sim::DomainError::None)
	{
		PostBanner(TEXT("Code inspection required before milestone settlement!"));
		return false;
	}
	if (const auto* C = CountyDomains->contract(ConId))
	{
		Plot->Business.ContractorMilestonesDone = C->settled_milestones;
		Plot->Business.TotalRevenueCents += C->milestone_payout_cents;
	}
	Plot->Business.LoopsCompleted += 1;
	return true;
}

bool UCountyConstructionSubsystem::CompleteClinicVisit(const FString& PlotId, AActor* PatientActor,
	const bool bConsentGranted, const bool bUsePublicCoverage)
{
	FCountyPlotState* Plot = FindPlotMutable(PlotId);
	if (!Plot || !Plot->bOwned || !CountyDomains || !BusinessOperations) return false;
	EnsurePlotDomainInitialized(*Plot);
	if (!bConsentGranted)
	{
		PostBanner(TEXT("Patient consent is required before clinic care."));
		return false;
	}
	const auto SiteId = DomainIdForKey(TEXT("business.site.") + PlotId);
	const auto ApptId = DomainIdForKey(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
	const auto BuyerWallet = BusinessOperations->snapshot().buyer_wallet;
	const auto WalletInfo = Bank.wallet(BuyerWallet);
	const auto PatientId = WalletInfo ? WalletInfo->owner_id : PlayerOwnerId;

	int32 CurrentHealth = 70;
	UCountyHealthComponent* HealthComp = PatientActor ? PatientActor->FindComponentByClass<UCountyHealthComponent>() : nullptr;
	if (HealthComp)
	{
		CurrentHealth = HealthComp->GetCurrentHealth();
	}

	if (CountyDomains->check_in_patient(ApptId, SiteId, PatientId, BuyerWallet, 0, CurrentHealth,
		36000, bConsentGranted, bUsePublicCoverage) != county::sim::DomainError::None)
	{
		return false;
	}
	const auto CmdId = DomainIdForKey(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
	if (CountyDomains->complete_and_bill_visit(CmdId, PlayerOwnerId, ApptId, CurrentSimTime()) != county::sim::DomainError::None)
	{
		PostBanner(TEXT("Clinic visit failed (check medical supply kits or billing)."));
		return false;
	}
	if (HealthComp && !HealthComp->IsDead())
	{
		HealthComp->ApplyHealing(30, GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr);
	}
	if (const auto* Clinic = CountyDomains->clinic(SiteId))
	{
		Plot->Business.ClinicSuppliesRemaining = static_cast<int32>(Clinic->supply_kits);
		Plot->Business.TotalRevenueCents = Clinic->revenue_cents;
	}
	Plot->Business.ClinicVisitsCompleted += 1;
	Plot->Business.LoopsCompleted += 1;
	return true;
}

bool UCountyConstructionSubsystem::OpenArcadeCabinetGame(const FString& PlotId, APlayerController* PC)
{
	FCountyPlotState* Plot = FindPlotMutable(PlotId);
	if (!Plot || !Plot->bOwned || !PC) return false;
	if (IsValid(ActiveArcadeWidget))
	{
		ActiveArcadeWidget->RemoveFromParent();
		ActiveArcadeWidget = nullptr;
	}
	UCountyArcadeMinigameWidget* Widget = CreateWidget<UCountyArcadeMinigameWidget>(PC);
	if (!Widget) return false;
	Widget->StartSession(PlotId, Plot->Business.ArcadeHighScore);
	Widget->AddToViewport(50);
	ActiveArcadeWidget = Widget;
	return true;
}

void UCountyConstructionSubsystem::RecordArcadeScore(const FString& PlotId, const int32 Score)
{
	if (FCountyPlotState* Plot = FindPlotMutable(PlotId))
	{
		if (Score > Plot->Business.ArcadeHighScore)
		{
			Plot->Business.ArcadeHighScore = Score;
			PostBanner(FString::Printf(TEXT("New Arcade Cabinet High Score on %s: %d!"), *Plot->DisplayName, Score));
		}
	}
}

bool UCountyConstructionSubsystem::CreateAndCompleteVehicleRepair(const FString& PlotId, const FString& ServiceName, const bool bWarrantyCovered)
{
	FCountyPlotState* Plot = FindPlotMutable(PlotId);
	if (!Plot || !Plot->bOwned || !CountyDomains || !BusinessOperations) return false;
	EnsurePlotDomainInitialized(*Plot);
	const auto ShopId = DomainIdForKey(TEXT("business.site.") + PlotId);
	const auto OrderId = DomainIdForKey(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
	const auto VehId = Plot->DealerLotUnit.IsValid()
		? DomainIdForKey(Plot->DealerLotUnit.ToString(EGuidFormats::DigitsWithHyphensLower))
		: DomainIdForKey(TEXT("repair.veh.") + PlotId);
	const auto BuyerWallet = BusinessOperations->snapshot().buyer_wallet;
	const auto WalletInfo = Bank.wallet(BuyerWallet);
	const auto CustomerId = WalletInfo ? WalletInfo->owner_id : PlayerOwnerId;

	if (const auto* Shop = CountyDomains->repair_shop(ShopId); Shop && Shop->parts_stock < 1)
	{
		const auto RestockCmd = DomainIdForKey(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
		(void)CountyDomains->restock_repair_parts(RestockCmd, PlayerOwnerId, ShopId,
			BusinessOperations->snapshot().supplier_wallet, 4, 10000, CurrentSimTime());
	}

	if (CountyDomains->create_repair_order(OrderId, ShopId, VehId, CustomerId, BuyerWallet,
		county::sim::RepairServiceKind::Brakes, 1, 22000, bWarrantyCovered) != county::sim::DomainError::None)
	{
		return false;
	}
	if (CountyDomains->approve_and_assign_bay(PlayerOwnerId, OrderId, 0) != county::sim::DomainError::None)
	{
		return false;
	}
	const auto SettleCmd = DomainIdForKey(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
	if (CountyDomains->complete_repair_and_invoice(SettleCmd, PlayerOwnerId, OrderId, CurrentSimTime()) != county::sim::DomainError::None)
	{
		return false;
	}

	if (APawn* VehPawn = Plot->DealerDisplayPawn.Get();
		VehPawn && VehPawn->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass()))
	{
		CountyGameplayContracts::Vehicle::RepairCondition(VehPawn, 2500.0f, ServiceName);
	}
	Plot->Business.RepairOrdersCompleted += 1;
	Plot->Business.TotalRevenueCents += 22000;
	RepairTickets.Insert({FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8), PlotId, ServiceName, 22000, bWarrantyCovered, true}, 0);
	if (RepairTickets.Num() > 16) RepairTickets.SetNum(16);
	return true;
}

bool UCountyConstructionSubsystem::ReceiveWarehouseStock(const FString& ItemId, const int32 Quantity)
{
	if (!CountyDomains || Quantity <= 0) return false;
	const auto WhId = DomainIdForKey(TEXT("county.warehouse.main"));
	(void)CountyDomains->register_warehouse(WhId, PlayerOwnerId, PlayerWalletId, 2000);
	if (CountyDomains->warehouse_receive(PlayerOwnerId, WhId, TCHAR_TO_UTF8(*ItemId), Quantity) != county::sim::DomainError::None)
	{
		return false;
	}
	WarehouseBins.FindOrAdd(ItemId) += Quantity;
	return true;
}

bool UCountyConstructionSubsystem::DispatchWarehouseManifest(const FString& DestPlotId, const FString& ItemId, const int32 Quantity)
{
	FCountyPlotState* DestPlot = FindPlotMutable(DestPlotId);
	if (!DestPlot || !DestPlot->bOwned || !CountyDomains || !BusinessOperations || Quantity <= 0) return false;
	const auto WhId = DomainIdForKey(TEXT("county.warehouse.main"));
	const auto ManId = DomainIdForKey(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
	const auto CmdId = DomainIdForKey(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
	const auto BuyerWallet = BusinessOperations->snapshot().buyer_wallet;
	const auto WalletInfo = Bank.wallet(BuyerWallet);
	const auto BuyerId = WalletInfo ? WalletInfo->owner_id : PlayerOwnerId;

	if (CountyDomains->dispatch_warehouse_manifest(CmdId, PlayerOwnerId, ManId, WhId, BuyerId, BuyerWallet,
		DomainIdForKey(DestPlotId), TCHAR_TO_UTF8(*ItemId), Quantity, 5000, CurrentSimTime()) != county::sim::DomainError::None)
	{
		PostBanner(TEXT("Warehouse bin has insufficient stock for dispatch."));
		return false;
	}
	if (int32* Bin = WarehouseBins.Find(ItemId))
	{
		*Bin = FMath::Max(0, *Bin - Quantity);
	}
	PlayerCatalogStock.FindOrAdd(ItemId) += Quantity;
	return true;
}

bool UCountyConstructionSubsystem::OriginateBusinessLoan(const int64 PrincipalCents, const int32 RateBps)
{
	if (!CountyDomains || PrincipalCents <= 0 || !GetWorld() || GetWorld()->GetNetMode() == NM_Client) return false;
	const FGuid LoanGuid = FGuid::NewGuid();
	const auto LoanId = DomainIdForKey(LoanGuid.ToString(EGuidFormats::DigitsWithHyphensLower));
	const auto CmdId = DomainIdForKey(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
	if (CountyDomains->originate_loan(CmdId, LoanId, PlayerOwnerId, PlayerWalletId, DomainLenderWalletId,
		PrincipalCents, RateBps, CurrentSimTime()) != county::sim::DomainError::None)
	{
		return false;
	}
	const auto* Loan = CountyDomains->loan(LoanId);
	FCountyBankLoanView View;
	View.LoanId = LoanGuid.ToString(EGuidFormats::DigitsWithHyphensLower);
	View.PrincipalCents = PrincipalCents;
	View.RemainingCents = Loan ? Loan->remaining_cents : PrincipalCents;
	View.bActive = true;
	ActiveLoans.Add(View);
	TransactionLog.Insert(FString::Printf(TEXT("+$%lld  Bank Loan Originated"), PrincipalCents / 100), 0);
	if (TransactionLog.Num() > 24) TransactionLog.SetNum(24);
	return true;
}

bool UCountyConstructionSubsystem::RepayBusinessLoan(const FString& LoanIdStr, const int64 AmountCents)
{
	if (!CountyDomains || AmountCents <= 0 || !GetWorld() || GetWorld()->GetNetMode() == NM_Client) return false;
	const auto LoanId = DomainIdForKey(LoanIdStr);
	const auto CmdId = DomainIdForKey(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
	if (CountyDomains->repay_loan(CmdId, PlayerOwnerId, LoanId, AmountCents, CurrentSimTime()) != county::sim::DomainError::None)
	{
		return false;
	}
	const auto* Loan = CountyDomains->loan(LoanId);
	for (FCountyBankLoanView& V : ActiveLoans)
	{
		if (V.LoanId == LoanIdStr)
		{
			V.RemainingCents = Loan ? Loan->remaining_cents : 0;
			V.bActive = Loan ? Loan->active : false;
		}
	}
	return true;
}

bool UCountyConstructionSubsystem::RunPublicServiceAction(const FString& AgencyKind, const FString& SubjectPlotId, const bool bIndependentReview)
{
	if (!CountyDomains) return false;
	county::sim::PublicAgencyKind Agency = county::sim::PublicAgencyKind::Police;
	if (AgencyKind.Equals(TEXT("FBI"), ESearchCase::IgnoreCase)) Agency = county::sim::PublicAgencyKind::FBI;
	else if (AgencyKind.Equals(TEXT("IRS"), ESearchCase::IgnoreCase)) Agency = county::sim::PublicAgencyKind::IRS;

	const auto CaseId = DomainIdForKey(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
	const auto OfficerId = DomainIdForKey(TEXT("agency.officer.1"));
	const auto ReviewerId = DomainIdForKey(TEXT("agency.reviewer.2"));
	const auto SubjectId = DomainIdForKey(TEXT("business.site.") + SubjectPlotId);
	if (CountyDomains->open_agency_case(CaseId, Agency, OfficerId, SubjectId, 2026 + AgencyCases.Num(), 4500, true) != county::sim::DomainError::None)
	{
		return false;
	}
	if (bIndependentReview)
	{
		(void)CountyDomains->review_agency_case(ReviewerId, CaseId, true);
	}
	AgencyCases.Insert({FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8), AgencyKind,
		FString::Printf(TEXT("%s audit on %s"), *AgencyKind, *SubjectPlotId),
		bIndependentReview ? TEXT("Approved (Independent Review)") : TEXT("Submitted")}, 0);
	if (AgencyCases.Num() > 16) AgencyCases.SetNum(16);
	return true;
}

bool UCountyConstructionSubsystem::RunOptInScenarioAction(const bool bIsCrisisResponse, const bool bOptedIn)
{
	if (!CountyDomains || !GetWorld()) return false;
	const auto SessId = DomainIdForKey(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
	const auto CmdId = DomainIdForKey(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
	const int64 Allowance = bIsCrisisResponse ? 15000 : 12000;
	const bool bOk = CountyDomains->complete_scenario(CmdId, SessId, PlayerOwnerId, PlayerWalletId, DomainPublicWalletId,
		bIsCrisisResponse, bOptedIn, Allowance, CurrentSimTime(), 30) == county::sim::DomainError::None;
	if (bOk)
	{
		PostBanner(bIsCrisisResponse ? TEXT("Crisis Responder Task Completed (+$150 allowance)") : TEXT("Opt-in Scenario Completed (+$120 reward)"));
	}
	return bOk;
}

void UCountyConstructionSubsystem::SetWorldPolicy(const FCountyWorldPolicyState& NewPolicy)
{
	WorldPolicy = NewPolicy;
	if (CountyDomains)
	{
		CountyDomains->set_policy({NewPolicy.bAllowRestrictedLab, NewPolicy.bBotanicalLicensed, NewPolicy.bAllowOptInScenarios});
	}
}

void UCountyConstructionSubsystem::NotifyCustomerAbandoned(const FString& PlotId)
{
	if (FCountyPlotState* Plot = FindPlotMutable(PlotId))
	{
		Plot->Business.Reputation = FMath::Clamp(Plot->Business.Reputation - 2, 0, 100);
		Plot->Business.CustomerQueueCount = FMath::Max(0, Plot->Business.CustomerQueueCount - 1);
	}
}

int32 UCountyConstructionSubsystem::GetActiveCustomerCount() const
{
	int32 Count = 0;
	for (const TObjectPtr<ACountyCustomerNPC>& C : ActiveCustomers)
	{
		if (IsValid(C) && !C->IsLeaving()) ++Count;
	}
	return Count;
}

void UCountyConstructionSubsystem::StepCustomerSimulation(const float DeltaTime)
{
	ActiveCustomers.RemoveAll([](const TObjectPtr<ACountyCustomerNPC>& C) { return !IsValid(C); });
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client || !World->GetPhysicsScene()) return;

	CustomerSpawnAccum += DeltaTime;
	if (CustomerSpawnAccum < 4.5f) return;
	CustomerSpawnAccum = 0.0f;

	if (GetActiveCustomerCount() >= 10) return;

	for (FCountyPlotState& Plot : Plots)
	{
		if (!Plot.bOwned || !Plot.Business.bIsOpen || GetActiveCustomerCount() >= 10) continue;
		const int32 ExistingOnPlot = ActiveCustomers.FilterByPredicate([&Plot](const TObjectPtr<ACountyCustomerNPC>& C)
			{ return IsValid(C) && !C->IsLeaving() && C->GetTargetPlotId() == Plot.PlotId; }).Num();
		if (ExistingOnPlot >= 2) continue;

		const FVector SpawnLoc = Plot.DeliveryZoneWorld + FVector(FMath::FRandRange(-200.0f, 200.0f), -220.0f, 0.0f);
		const FVector QueueLoc = Plot.Business.CounterActor.IsValid()
			? Plot.Business.CounterActor->GetActorLocation() + FVector(FMath::FRandRange(-110.0f, 110.0f), -130.0f, 0.0f)
			: Plot.CenterWorld + FVector(0.0f, -200.0f, 0.0f);
		FActorSpawnParameters SP;
		SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ACountyCustomerNPC* Cust = World->SpawnActor<ACountyCustomerNPC>(
			ACountyCustomerNPC::StaticClass(), SpawnLoc, FRotator::ZeroRotator, SP))
		{
			static const TCHAR* Names[] = {TEXT("Alex"), TEXT("Sam"), TEXT("Taylor"), TEXT("Casey"), TEXT("Morgan"), TEXT("Riley")};
			const int32 Idx = FMath::Abs(Plot.Business.LoopsCompleted + ActiveCustomers.Num()) % 6;
			Cust->ConfigureCustomer(Names[Idx], Plot.PlotId, SpawnLoc, QueueLoc, 35000);
			ActiveCustomers.Add(Cust);
		}
	}
}

bool UCountyConstructionSubsystem::SaveCountyWorld(const FString& SlotName)
{
	UCountyWorldSaveGame* Save = NewObject<UCountyWorldSaveGame>();
	Save->SchemaVersion = UCountyWorldSaveGame::CurrentSchemaVersion;
	return CaptureCountyWorld(*Save)
		&& UGameplayStatics::SaveGameToSlot(Save, SlotName, UCountyWorldSaveGame::DefaultUserIndex);
}

bool UCountyConstructionSubsystem::CaptureCountyWorld(UCountyWorldSaveGame& Save) const
{
	if (!GetWorld() || GetWorld()->GetNetMode() == NM_Client)
	{
		return false;
	}
	UCountyWorldSaveGame* SaveObj = &Save;
	SaveObj->Plots.Reset();
	SaveObj->Employees.Reset();
	SaveObj->Orders = Orders;
	SaveObj->MarketplaceOrderHistory = MarketplaceOrders;
	SaveObj->CustomBlueprints = Blueprints.FilterByPredicate([](const FCountyBuildingTemplate& Blueprint)
	{
		return Blueprint.TemplateId.StartsWith(TEXT("custom_"));
	});
	SaveObj->PlayerBalanceCents = GetPlayerBalanceCents();
	SaveObj->SimulationSeconds = GetSimulationSeconds();
	if (!BusinessOperations || !CountyDomains
		|| !CountyLedgerCheckpoint::Capture(Bank, CommandCounter, SaveObj->BankLedger)
		|| !CountyBusinessCheckpoint::Capture(BusinessOperations->snapshot(), CountyDomains->snapshot(), SaveObj->BusinessCheckpoint))
	{
		return false;
	}
	SaveObj->PlayerCatalogStock = PlayerCatalogStock;
	SaveObj->OwnedVehicleIds = OwnedVehicleIds;
	SaveObj->TransactionLog = TransactionLog;
	SaveObj->WorldPolicy = WorldPolicy;
	SaveObj->Loans = ActiveLoans;
	SaveObj->WarehouseBins = WarehouseBins;

	for (const FCountyPlotState& P : Plots)
	{
		FCountySavedPlotRecord Rec;
		Rec.PlotId = P.PlotId;
		Rec.bOwned = P.bOwned;
		Rec.bDeliveryBayUpgraded = P.bDeliveryBayUpgraded;
		Rec.PendingBusinessType = P.PendingBusinessType;
		Rec.BusinessType = P.Business.BusinessType;
		Rec.CompanyName = P.Business.CompanyName;
		Rec.bIsOpen = P.Business.bIsOpen;
		Rec.PriceMultiplier = P.Business.PriceMultiplier;
		Rec.LoopStepIndex = P.Business.LoopStepIndex;
		Rec.LoopsCompleted = P.Business.LoopsCompleted;
		Rec.Reputation = P.Business.Reputation;
		Rec.TotalRevenueCents = P.Business.TotalRevenueCents;
		Rec.TotalPayrollCents = P.Business.TotalPayrollCents;
		Rec.OperatingExpensesCents = P.Business.OperatingExpensesCents;
		Rec.UpgradeTier = P.Business.UpgradeTier;
		Rec.QualityRating = P.Business.QualityRating;
		Rec.bAutoRestock = P.Business.bAutoRestock;
		Rec.CompanyWalletCents = P.Business.CompanyWalletCents;
		Rec.FuelTankStockMl = P.Business.FuelTankStockMl;
		Rec.FuelPricePerLiterCents = P.Business.FuelPricePerLiterCents;
		Rec.bFuelReserveEnabled = P.Business.bFuelReserveEnabled;
		Rec.bPropertyLeased = P.Business.bPropertyLeased;
		Rec.ActiveTenantName = P.Business.ActiveTenantName;
		Rec.RentPeriodsCollected = P.Business.RentPeriodsCollected;
		Rec.MaintenanceRequestsOpen = P.Business.MaintenanceRequestsOpen;
		Rec.bListedForSale = P.Business.bListedForSale;
		Rec.ListingAskingCents = P.Business.ListingAskingCents;
		Rec.ContractorMilestonesDone = P.Business.ContractorMilestonesDone;
		Rec.bContractorInspectionPassed = P.Business.bContractorInspectionPassed;
		Rec.ClinicSuppliesRemaining = P.Business.ClinicSuppliesRemaining;
		Rec.ClinicVisitsCompleted = P.Business.ClinicVisitsCompleted;
		Rec.ArcadeHighScore = P.Business.ArcadeHighScore;
		Rec.RepairOrdersCompleted = P.Business.RepairOrdersCompleted;
		Rec.MaterialStock = P.MaterialStock;
		Rec.MachineStock = P.MachineStock;
		for (const TWeakObjectPtr<ACountyBuildModuleActor>& M : P.BuiltModules)
		{
			if (M.IsValid())
			{
				Rec.Modules.Add({M->GetPieceKind(), M->GetGridX(), M->GetGridY(), M->GetFloorLevel(), M->GetRotationDeg(), M->GetFinishStyle(), M->GetModuleId()});
			}
		}
		for (const TWeakObjectPtr<ACountyPlacedMachine>& Mac : P.PlacedMachines)
		{
			if (Mac.IsValid())
			{
				Rec.Machines.Add({Mac->GetMachineKind(), Mac->GetActorLocation(), static_cast<float>(Mac->GetActorRotation().Yaw),
					Mac->GetPersistentMachineId(), Mac->IsRunningCycle(), Mac->GetCycleProgress(), Mac->GetReadyBatches()});
			}
		}
		SaveObj->Plots.Add(Rec);
	}

	for (const FCountyEmployeeRecord& E : HiredEmployees)
	{
		FCountySavedEmployeeRecord ER;
		ER.EmployeeId = E.EmployeeId;
		ER.FullName = E.FullName;
		ER.Role = E.Role;
		ER.Rank = E.Rank;
		ER.AssignedPlotId = E.AssignedPlotId;
		ER.HourlyWageCents = E.HourlyWageCents;
		ER.ExpectedWageCents = E.ExpectedWageCents;
		ER.Skill = E.Skill;
		ER.Happiness = E.Happiness;
		ER.bIsManager = E.bIsManager;
		SaveObj->Employees.Add(ER);
	}

	if (const UCountyQuestSubsystem* Quests = GetWorld() ? GetWorld()->GetSubsystem<UCountyQuestSubsystem>() : nullptr)
	{
		Quests->ExportPersistenceState(SaveObj->QuestMainStep, SaveObj->QuestUnderworldStep,
			SaveObj->QuestTracked, SaveObj->QuestSideProgress,
			SaveObj->CampaignChapterProgress, SaveObj->CampaignChoices);
		SaveObj->StartupMentorStage = Quests->CaptureStartupMentorStage();
	}

	return true;
}

bool UCountyConstructionSubsystem::LoadCountyWorld(const FString& SlotName)
{
	if (!GetWorld() || GetWorld()->GetNetMode() == NM_Client)
	{
		return false;
	}
	const UCountyWorldSaveGame* Save = Cast<UCountyWorldSaveGame>(
		UGameplayStatics::LoadGameFromSlot(SlotName, UCountyWorldSaveGame::DefaultUserIndex));
	return Save && RestoreCountyWorld(*Save);
}

bool UCountyConstructionSubsystem::RestoreCountyWorld(const UCountyWorldSaveGame& Save)
{
	if (!GetWorld() || GetWorld()->GetNetMode() == NM_Client || !Save.IsCompatible())
	{
		return false;
	}
	const UCountyWorldSaveGame* SaveObj = &Save;
	for (const FCountySavedPlotRecord& Plot : SaveObj->Plots)
	{
		if (!FindPlotById(Plot.PlotId))
		{
			return false;
		}
	}

	county::sim::BusinessSnapshot LoadedBusinesses;
	county::sim::CountyDomainsSnapshot LoadedDomains;
	const bool bHasBusinessSnapshot = !SaveObj->BusinessCheckpoint.IsEmpty();
	if (bHasBusinessSnapshot && !CountyBusinessCheckpoint::Restore(SaveObj->BusinessCheckpoint, LoadedBusinesses, LoadedDomains))
	{
		return false;
	}
	if (!SaveObj->BankLedger.IsEmpty())
	{
		county::sim::Bank LoadedBank;
		uint64 LoadedCommandCounter = 0;
		if (!CountyLedgerCheckpoint::Restore(SaveObj->BankLedger, LoadedBank, LoadedCommandCounter,
			bHasBusinessSnapshot ? &LoadedBusinesses : nullptr))
		{
			return false;
		}
		const auto Wallet = LoadedBank.wallet(PlayerWalletId);
		if (!Wallet || Wallet->balance_minor_units != SaveObj->PlayerBalanceCents)
		{
			return false;
		}
		// Domain adapters keep their reference to this Bank instance. Replace its values
		// only after checking every saved wallet and replaying the journal successfully.
		Bank = std::move(LoadedBank);
		CommandCounter = LoadedCommandCounter;
		if (bHasBusinessSnapshot)
		{
			BusinessOperations = std::make_unique<county::sim::BusinessOperations>(Bank, std::move(LoadedBusinesses));
			CountyDomains = std::make_unique<county::sim::CountyDomains>(Bank, std::move(LoadedDomains));
			SimulationOffsetSeconds = SaveObj->SimulationSeconds - GetWorld()->GetTimeSeconds();
		}
	}
	else
	{
		// Version 1 only saved the resident balance, with no authoritative journal.
		const int64 Difference = SaveObj->PlayerBalanceCents - GetPlayerBalanceCents();
		if (Difference > 0)
		{
			CreditPlayerRevenue(Difference, TEXT("Restored Legacy Balance"));
		}
		else if (Difference < 0 && !DebitPlayer(-Difference, TEXT("Restored Legacy Balance")))
		{
			return false;
		}
	}

	MarketplaceOrders = SaveObj->MarketplaceOrderHistory;
	PlayerCatalogStock = SaveObj->PlayerCatalogStock;
	OwnedVehicleIds = SaveObj->OwnedVehicleIds;
	TransactionLog = SaveObj->TransactionLog;
	SetWorldPolicy(SaveObj->WorldPolicy);
	ActiveLoans = SaveObj->Loans;
	WarehouseBins = SaveObj->WarehouseBins;

	for (const FCountySavedPlotRecord& Rec : SaveObj->Plots)
	{
		FCountyPlotState* P = FindPlotMutable(Rec.PlotId);
		if (!P) continue;
		P->bOwned = Rec.bOwned;
		P->bDeliveryBayUpgraded = Rec.bDeliveryBayUpgraded;
		P->PendingBusinessType = Rec.PendingBusinessType;
		P->Business.BusinessType = Rec.BusinessType;
		P->Business.CompanyName = Rec.CompanyName;
		P->Business.bIsOpen = Rec.bIsOpen;
		P->Business.PriceMultiplier = Rec.PriceMultiplier;
		P->Business.LoopStepIndex = Rec.LoopStepIndex;
		P->Business.LoopsCompleted = Rec.LoopsCompleted;
		P->Business.Reputation = Rec.Reputation;
		P->Business.TotalRevenueCents = Rec.TotalRevenueCents;
		P->Business.TotalPayrollCents = Rec.TotalPayrollCents;
		P->Business.OperatingExpensesCents = Rec.OperatingExpensesCents;
		P->Business.UpgradeTier = Rec.UpgradeTier;
		P->Business.QualityRating = Rec.QualityRating;
		P->Business.bAutoRestock = Rec.bAutoRestock;
		P->Business.CompanyWalletCents = Rec.CompanyWalletCents;
		P->Business.FuelTankStockMl = Rec.FuelTankStockMl;
		P->Business.FuelPricePerLiterCents = Rec.FuelPricePerLiterCents;
		P->Business.bFuelReserveEnabled = Rec.bFuelReserveEnabled;
		P->Business.bPropertyLeased = Rec.bPropertyLeased;
		P->Business.ActiveTenantName = Rec.ActiveTenantName;
		P->Business.RentPeriodsCollected = Rec.RentPeriodsCollected;
		P->Business.MaintenanceRequestsOpen = Rec.MaintenanceRequestsOpen;
		P->Business.bListedForSale = Rec.bListedForSale;
		P->Business.ListingAskingCents = Rec.ListingAskingCents;
		P->Business.ContractorMilestonesDone = Rec.ContractorMilestonesDone;
		P->Business.bContractorInspectionPassed = Rec.bContractorInspectionPassed;
		P->Business.ClinicSuppliesRemaining = Rec.ClinicSuppliesRemaining;
		P->Business.ClinicVisitsCompleted = Rec.ClinicVisitsCompleted;
		P->Business.ArcadeHighScore = Rec.ArcadeHighScore;
		P->Business.RepairOrdersCompleted = Rec.RepairOrdersCompleted;
		P->MaterialStock = Rec.MaterialStock;
		P->MachineStock = Rec.MachineStock;

		if (P->bOwned)
		{
			EnsurePlotDomainInitialized(*P);
			SpawnBusinessEntitiesForPlot(*P);
			if (P->PlotActor.IsValid())
			{
				P->PlotActor->RefreshVisualState(true, P->bDeliveryBayUpgraded, P->MaterialStock, P->MachineStock.Num());
			}
			// These actors reconstruct committed records without replaying placement costs.
			UWorld* World = GetWorld();
			FActorSpawnParameters Spawn;
			Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			if (P->BuiltModules.IsEmpty())
			{
				for (const FCountySavedModuleRecord& Module : Rec.Modules)
				{
					const FVector Position = P->CenterWorld + FVector(Module.GridX * 200.0, Module.GridY * 200.0, Module.FloorLevel * 300.0);
					ACountyBuildModuleActor* Actor = World->SpawnActor<ACountyBuildModuleActor>(
						ACountyBuildModuleActor::StaticClass(), Position, FRotator(0.0, Module.RotationDeg, 0.0), Spawn);
					if (!Actor)
					{
						return false;
					}
					const FString Id = Module.ModuleId.IsEmpty() ? FString::Printf(TEXT("MOD-%04llu"), CommandCounter++) : Module.ModuleId;
					Actor->BuildGeometry(Id, P->PlotId, Module.GridX, Module.GridY, Module.FloorLevel,
						Module.Kind, Module.RotationDeg, Module.Finish, false, true);
					P->BuiltModules.Add(Actor);
				}
			}
			if (P->PlacedMachines.IsEmpty())
			{
				for (const FCountySavedMachineRecord& Machine : Rec.Machines)
				{
					ACountyPlacedMachine* Actor = World->SpawnActor<ACountyPlacedMachine>(ACountyPlacedMachine::StaticClass(),
						Machine.WorldLocation, FRotator(0.0, Machine.YawDeg, 0.0), Spawn);
					if (!Actor)
					{
						return false;
					}
					Actor->ConfigureMachine(P->PlotId, Machine.Kind, false, true);
					Actor->RestoreCycle(Machine.MachineId, Machine.bCycleRunning, Machine.CycleProgress, Machine.ReadyBatches);
					P->PlacedMachines.Add(Actor);
				}
			}
		}
	}

	for (ACountyDeliveryTruck* OldTruck : ActiveTrucks)
	{
		if (IsValid(OldTruck))
		{
			OldTruck->Destroy();
		}
	}
	ActiveTrucks.Reset();
	Orders = SaveObj->Orders;
	for (const FCountyDeliveryOrder& Order : Orders)
	{
		if (const FCountyPlotState* Plot = FindPlotById(Order.PlotId))
		{
			SpawnDeliveryTruck(Order, *Plot);
		}
	}
	Blueprints.RemoveAll([](const FCountyBuildingTemplate& Blueprint) { return Blueprint.TemplateId.StartsWith(TEXT("custom_")); });
	Blueprints.Append(SaveObj->CustomBlueprints);

	// Restore employees cleanly
	for (FCountyEmployeeRecord& Old : HiredEmployees)
	{
		if (Old.WorldActor.IsValid()) Old.WorldActor->Destroy();
	}
	HiredEmployees.Reset();
	for (const FCountySavedEmployeeRecord& ER : SaveObj->Employees)
	{
		FCountyEmployeeRecord R;
		R.EmployeeId = ER.EmployeeId;
		R.FullName = ER.FullName;
		R.Role = ER.Role;
		R.Rank = ER.Rank;
		R.AssignedPlotId = ER.AssignedPlotId;
		R.HourlyWageCents = ER.HourlyWageCents;
		R.ExpectedWageCents = ER.ExpectedWageCents;
		R.Skill = ER.Skill;
		R.Happiness = ER.Happiness;
		R.bIsManager = ER.bIsManager;
		R.MoodBanner = R.bIsManager ? TEXT("Site Manager") : TEXT("Restored");
		if (BusinessOperations && !bHasBusinessSnapshot)
		{
			const auto Role = R.bIsManager ? county::sim::CompanyRole::Manager : county::sim::CompanyRole::Employee;
			(void)BusinessOperations->hire(DomainIdForKey(TEXT("business.worker.") + R.EmployeeId),
				PlayerOwnerId, PlayerWalletId, DomainIdForKey(TEXT("business.site.") + R.AssignedPlotId), Role);
		}
		HiredEmployees.Add(R);
	}

	SyncNpcTownFirmsWithPlayerOwnership();
	if (UCountyQuestSubsystem* Quests = GetWorld() ? GetWorld()->GetSubsystem<UCountyQuestSubsystem>() : nullptr)
	{
		Quests->ImportPersistenceState(SaveObj->QuestMainStep, SaveObj->QuestUnderworldStep,
			SaveObj->QuestTracked, SaveObj->QuestSideProgress,
			SaveObj->CampaignChapterProgress, SaveObj->CampaignChoices);
		Quests->RestoreStartupMentorStage(SaveObj->StartupMentorStage);
	}

	PostBanner(TEXT("Loaded County world & business state."));
	return true;
}
