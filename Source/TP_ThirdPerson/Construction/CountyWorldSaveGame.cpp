// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyWorldSaveGame.h"
#include "Quests/CountyQuestSubsystem.h"

bool UCountyWorldSaveGame::IsCompatible() const
{
	if (SchemaVersion < 1 || SchemaVersion > CurrentSchemaVersion || PlayerBalanceCents < 0
		|| !FMath::IsFinite(PlaytimeSeconds) || PlaytimeSeconds < 0.0
		|| !FMath::IsFinite(SimulationSeconds) || SimulationSeconds < 0.0 || SimulationSeconds > 1.0e12
		|| PopulationCheckpoint.Num() > 2 * 1024 * 1024
		|| QuestMainStep < 0 || QuestUnderworldStep < 0
		|| !UCountyQuestSubsystem::IsValidStartupMentorStage(StartupMentorStage)
		|| (bOpeningAppearanceConfirmed && !bHasPlayerSnapshot)
		|| (bOpeningFilmPending && !bOpeningAppearanceConfirmed)
		|| (!BusinessCheckpoint.IsEmpty() && BankLedger.IsEmpty()))
	{
		return false;
	}
	if (bHasPlayerSnapshot && (PlayerHealth <= 0 || PlayerPosition.ContainsNaN()
		|| PlayerRotation.ContainsNaN() || ControlRotation.ContainsNaN()
		|| Equipment.Weapons.Num() > 5 || Equipment.Reserves.Num() > 64
		|| (Equipment.EquippedSlot != INDEX_NONE && !Equipment.Weapons.IsValidIndex(Equipment.EquippedSlot))
		|| Appearance.Version < 1 || Appearance.Version > FCountyCharacterAppearance::CurrentVersion))
	{
		return false;
	}

	TSet<FString> PlotIds;
	TSet<FString> ModuleIds;
	TSet<FGuid> MachineIds;
	for (const FCountySavedPlotRecord& Plot : Plots)
	{
		if (Plot.PlotId.IsEmpty() || PlotIds.Contains(Plot.PlotId) || !FMath::IsFinite(Plot.PriceMultiplier))
		{
			return false;
		}
		PlotIds.Add(Plot.PlotId);
		for (const FCountySavedModuleRecord& Module : Plot.Modules)
		{
			if (Module.Kind > ECountyBuildPieceKind::Fence || Module.Finish > ECountyBuildFinishStyle::SageStorefront
				|| Module.FloorLevel < 0 || Module.FloorLevel > 64
				|| (!Module.ModuleId.IsEmpty() && ModuleIds.Contains(Module.ModuleId)))
			{
				return false;
			}
			if (!Module.ModuleId.IsEmpty())
			{
				ModuleIds.Add(Module.ModuleId);
			}
		}
		for (const FCountySavedMachineRecord& Machine : Plot.Machines)
		{
			if (Machine.Kind > ECountyMachineKind::WarehouseRack || Machine.WorldLocation.ContainsNaN()
				|| !FMath::IsFinite(Machine.YawDeg) || !FMath::IsFinite(Machine.CycleProgress)
				|| Machine.CycleProgress < 0.0f || Machine.CycleProgress > 1.0f || Machine.ReadyBatches < 0
				|| (Machine.MachineId.IsValid() && MachineIds.Contains(Machine.MachineId)))
			{
				return false;
			}
			if (Machine.MachineId.IsValid())
			{
				MachineIds.Add(Machine.MachineId);
			}
		}
	}
	TSet<FString> OrderIds;
	for (const FCountyDeliveryOrder& Order : Orders)
	{
		if (Order.OrderId.IsEmpty() || OrderIds.Contains(Order.OrderId) || !PlotIds.Contains(Order.PlotId)
			|| Order.TotalCostCents < 0 || !FMath::IsFinite(Order.ProgressAlpha)
			|| Order.ProgressAlpha < 0.0f || Order.ProgressAlpha > 1.0f)
		{
			return false;
		}
		OrderIds.Add(Order.OrderId);
	}
	for (const auto& [CheckoutId, Purchase] : MarketplaceOrderHistory)
	{
		if (!CheckoutId.IsValid() || Purchase.TotalCents <= 0 || Purchase.Title.IsEmpty()
			|| Purchase.Request.Kind > ECountyMarketplaceListingKind::CatalogItem
			|| Purchase.Request.ListingId.IsEmpty() || Purchase.Request.Quantity <= 0
			|| (!Purchase.DeliveryOrderId.IsEmpty() && !OrderIds.Contains(Purchase.DeliveryOrderId)))
		{
			return false;
		}
	}
	TSet<FString> EmployeeIds;
	for (const FCountySavedEmployeeRecord& Employee : Employees)
	{
		if (Employee.EmployeeId.IsEmpty() || EmployeeIds.Contains(Employee.EmployeeId)
			|| Employee.HourlyWageCents < 0 || !PlotIds.Contains(Employee.AssignedPlotId))
		{
			return false;
		}
		EmployeeIds.Add(Employee.EmployeeId);
	}
	return true;
}

bool UCountyWorldSaveGame::MigrateToCurrentVersion()
{
	if (!IsCompatible())
	{
		return false;
	}
	// Version 1 stores world and quests. Its missing player snapshot leaves the fresh pawn intact.
	SchemaVersion = CurrentSchemaVersion;
	return true;
}
