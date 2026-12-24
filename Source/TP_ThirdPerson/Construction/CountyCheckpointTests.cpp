// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Construction/CountyCheckpointFiles.h"
#include "Construction/CountyBusinessCheckpoint.h"
#include "Construction/CountyLedgerCheckpoint.h"
#include "Construction/CountyWorldSaveGame.h"
#include "CountySimCore/Bank.h"
#include "CountySimCore/BusinessOperations.h"
#include "CountySimCore/CountyDomains.h"
#include "HAL/PlatformFileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCountyCheckpointStorageTest, "EnterpriseCounty.Persistence.Checkpoints.FourSlotsAndRecovery",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyCheckpointStorageTest::RunTest(const FString& Parameters)
{
	using namespace CountyCheckpointFiles;
	const FString Directory = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),
		TEXT("Automation"), TEXT("CountyCheckpoint"), FGuid::NewGuid().ToString(EGuidFormats::Digits)));
	const FString Manual1 = FPaths::Combine(Directory, TEXT("Manual1.checkpoint"));
	const FString Manual2 = FPaths::Combine(Directory, TEXT("Manual2.checkpoint"));
	const FString Manual3 = FPaths::Combine(Directory, TEXT("Manual3.checkpoint"));
	const FString Autosave = FPaths::Combine(Directory, TEXT("Autosave.checkpoint"));
	const TArray<uint8> First {1, 2, 3};
	const TArray<uint8> Second {4, 5, 6};
	const TArray<uint8> Third {7, 8, 9};
	const TArray<uint8> Updated {10, 11, 12};
	TArray<uint8> ReadBack;

	TestTrue(TEXT("An absent checkpoint is empty"), Read(Manual1, ReadBack) == EReadResult::MissingOrCorrupt);
	TestTrue(TEXT("Write manual 1"), Write(Manual1, First));
	TestTrue(TEXT("Write manual 2"), Write(Manual2, Second));
	TestTrue(TEXT("Write manual 3"), Write(Manual3, Third));
	TestTrue(TEXT("Write only to the autosave path"), Write(Autosave, Updated));
	TestTrue(TEXT("Load manual 1"), Read(Manual1, ReadBack) == EReadResult::Primary && ReadBack == First);
	TestTrue(TEXT("Load manual 2"), Read(Manual2, ReadBack) == EReadResult::Primary && ReadBack == Second);
	TestTrue(TEXT("Load manual 3"), Read(Manual3, ReadBack) == EReadResult::Primary && ReadBack == Third);
	TestTrue(TEXT("Load autosave"), Read(Autosave, ReadBack) == EReadResult::Primary && ReadBack == Updated);
	TestTrue(TEXT("Overwrite manual 2"), Write(Manual2, Updated));
	TestTrue(TEXT("Read overwritten primary"), Read(Manual2, ReadBack) == EReadResult::Primary && ReadBack == Updated);

	TArray<uint8> Corrupt;
	if (TestTrue(TEXT("Read checkpoint bytes to inject corruption"), FFileHelper::LoadFileToArray(Corrupt, *Manual2)) && !Corrupt.IsEmpty())
	{
		Corrupt.Last() ^= 0x80;
		TestTrue(TEXT("Inject a same-length payload corruption"), FFileHelper::SaveArrayToFile(Corrupt, *Manual2));
	}
	TestTrue(TEXT("Recover previous manual 2 without touching other slots"), Read(Manual2, ReadBack) == EReadResult::Backup && ReadBack == Second);
	TestTrue(TEXT("Replace corrupted primary while preserving its valid recovery"), Write(Manual2, Third));
	TestTrue(TEXT("Original recovery is retained"), ReadRecovery(Manual2, ReadBack) && ReadBack == Second);
	TestTrue(TEXT("Delete a manual save and its recovery"), Delete(Manual2));
	TestTrue(TEXT("Deleted checkpoint stays empty"), Read(Manual2, ReadBack) == EReadResult::MissingOrCorrupt);
	TestTrue(TEXT("Autosave remains intact"), Read(Autosave, ReadBack) == EReadResult::Primary && ReadBack == Updated);
	FPlatformFileManager::Get().GetPlatformFile().DeleteDirectoryRecursively(*Directory);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCountyCheckpointPayloadTest, "EnterpriseCounty.Persistence.Checkpoints.PayloadRoundTripAndMigration",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyCheckpointPayloadTest::RunTest(const FString& Parameters)
{
	UCountyWorldSaveGame* Save = NewObject<UCountyWorldSaveGame>();
	TestTrue(TEXT("Legacy world-only payload migrates"), Save->MigrateToCurrentVersion());
	TestEqual(TEXT("Schema upgraded"), Save->SchemaVersion, UCountyWorldSaveGame::CurrentSchemaVersion);
	TestFalse(TEXT("Migration preserves absence of player snapshot"), Save->bHasPlayerSnapshot);
	TestFalse(TEXT("Legacy checkpoint bypasses the new opening"), Save->bOpeningAppearanceConfirmed);
	TestFalse(TEXT("Legacy checkpoint has no opening film queued"), Save->bOpeningFilmPending);
	TestEqual(TEXT("Legacy checkpoint keeps its original balance default"), Save->PlayerBalanceCents, 100'000'000LL);

	Save->bHasPlayerSnapshot = true;
	Save->PlayerPosition = FVector(200.0, 300.0, 450.0);
	Save->PlayerRotation = FRotator(0.0, 75.0, 0.0);
	Save->ControlRotation = FRotator(4.0, 75.0, 0.0);
	Save->PlayerHealth = 60;
	Save->CharacterName = TEXT("Morgan Reed");
	Save->PlayerBalanceCents = 25'000'000;
	Save->bOpeningAppearanceConfirmed = true;
	Save->bOpeningFilmPending = true;
	Save->StartupMentorStage = 1;
	Save->Appearance.FacePresetId = TEXT("county.face.classic");
	Save->Equipment.Reserves.Add(TEXT("training.pistol"), 37);
	Save->Equipment.Weapons.Add({TEXT("training.compact"), 4, ECountyFireMode::SemiAutomatic, {}});
	Save->Equipment.EquippedSlot = 0;
	Save->QuestMainStep = 2;
	Save->QuestSideProgress.Add(TEXT("first_contact"), 3);
	Save->CampaignChoices.Add(TEXT("gas_station_1"), 2);
	Save->bResidentRegistered = true;
	FCountySavedPlotRecord& Plot = Save->Plots.AddDefaulted_GetRef();
	Plot.PlotId = TEXT("Plot_LakefrontEstate");
	Plot.bOwned = true;
	Plot.FuelTankStockMl = 180000;
	FCountySavedModuleRecord& Module = Plot.Modules.AddDefaulted_GetRef();
	Module.ModuleId = TEXT("MOD-0015");
	FCountySavedMachineRecord& Machine = Plot.Machines.AddDefaulted_GetRef();
	Machine.MachineId = FGuid::NewGuid();
	Machine.bCycleRunning = true;
	Machine.CycleProgress = 0.4f;
	FCountyDeliveryOrder& Order = Save->Orders.AddDefaulted_GetRef();
	Order.OrderId = TEXT("ORD-0016");
	Order.PlotId = Plot.PlotId;
	Order.ProgressAlpha = 1.0f / 3.0f;
	Save->DeceasedNpcIds.Add(TEXT("contact.fixture"));

	TArray<uint8> Bytes;
	TestTrue(TEXT("Valid managed save"), Save->IsCompatible());
	TestTrue(TEXT("Serialize SaveGame on the game thread"), UGameplayStatics::SaveGameToMemory(Save, Bytes));
	UCountyWorldSaveGame* Loaded = Cast<UCountyWorldSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
	if (!TestNotNull(TEXT("Read serialized save"), Loaded))
	{
		return false;
	}
	TestTrue(TEXT("Player transform restores as a value"), Loaded->PlayerPosition.Equals(Save->PlayerPosition)
		&& Loaded->PlayerRotation.Equals(Save->PlayerRotation) && Loaded->ControlRotation.Equals(Save->ControlRotation));
	TestEqual(TEXT("Player health"), Loaded->PlayerHealth, 60);
	TestEqual(TEXT("Player name survives checkpoint loading"), Loaded->CharacterName, Save->CharacterName);
	TestEqual(TEXT("Player money"), Loaded->PlayerBalanceCents, 25'000'000LL);
	TestTrue(TEXT("Character creation confirmation is part of the checkpoint"), Loaded->bOpeningAppearanceConfirmed);
	TestTrue(TEXT("A checkpoint at confirmation queues the opening film"), Loaded->bOpeningFilmPending);
	TestEqual(TEXT("The selected face survives checkpoint loading"), Loaded->Appearance.FacePresetId, Save->Appearance.FacePresetId);
	TestEqual(TEXT("Loading at the airport preserves the awaiting taxi stage"), Loaded->StartupMentorStage, static_cast<uint8>(1));
	TestEqual(TEXT("Reserve ammunition"), Loaded->Equipment.Reserves.FindRef(TEXT("training.pistol")), 37);
	TestTrue(TEXT("Loaded magazine and equipment slot"),
		Loaded->Equipment.Weapons.Num() == 1 && Loaded->Equipment.Weapons[0].LoadedRounds == 4 && Loaded->Equipment.EquippedSlot == 0);
	TestEqual(TEXT("Main mission progress"), Loaded->QuestMainStep, 2);
	TestEqual(TEXT("Side mission progress"), Loaded->QuestSideProgress.FindRef(TEXT("first_contact")), 3);
	TestEqual(TEXT("Campaign choices"), Loaded->CampaignChoices.FindRef(TEXT("gas_station_1")), 2);
	TestTrue(TEXT("Tutorial registration"), Loaded->bResidentRegistered);
	TestTrue(TEXT("Owned plot and business stock"), Loaded->Plots.Num() == 1
		&& Loaded->Plots[0].bOwned && Loaded->Plots[0].FuelTankStockMl == 180000);
	TestTrue(TEXT("Stable structural and machine IDs and running cycle progress"), Loaded->Plots.Num() == 1
		&& Loaded->Plots[0].Modules.Num() == 1 && Loaded->Plots[0].Modules[0].ModuleId == Module.ModuleId
		&& Loaded->Plots[0].Machines.Num() == 1 && Loaded->Plots[0].Machines[0].MachineId == Machine.MachineId
		&& Loaded->Plots[0].Machines[0].bCycleRunning && FMath::IsNearlyEqual(Loaded->Plots[0].Machines[0].CycleProgress, 0.4f));
	TestTrue(TEXT("Outstanding delivery progress restores"), Loaded->Orders.Num() == 1
		&& Loaded->Orders[0].OrderId == Order.OrderId && FMath::IsNearlyEqual(Loaded->Orders[0].ProgressAlpha, Order.ProgressAlpha));
	TestTrue(TEXT("Persistent NPC death stored by stable record ID"), Loaded->DeceasedNpcIds.Contains(TEXT("contact.fixture")));

	Loaded->PlayerHealth = 0;
	TestFalse(TEXT("Dead player snapshot is rejected"), Loaded->IsCompatible());
	Loaded->PlayerHealth = 60;
	Loaded->bOpeningAppearanceConfirmed = false;
	TestFalse(TEXT("A pending film requires a confirmed appearance"), Loaded->IsCompatible());
	Loaded->bOpeningAppearanceConfirmed = true;
	Loaded->bOpeningFilmPending = false;
	TestTrue(TEXT("A completed film leaves a valid checkpoint"), Loaded->IsCompatible());
	Loaded->StartupMentorStage = 5;
	TestFalse(TEXT("An unknown mentor stage is rejected"), Loaded->IsCompatible());
	Loaded->StartupMentorStage = 1;
	Loaded->SchemaVersion = UCountyWorldSaveGame::CurrentSchemaVersion + 1;
	TestFalse(TEXT("An unsupported future schema is rejected"), Loaded->MigrateToCurrentVersion());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCountyCheckpointLedgerTest, "EnterpriseCounty.Persistence.Checkpoints.LedgerAndCommandReceipts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyCheckpointLedgerTest::RunTest(const FString& Parameters)
{
	using namespace county::sim;
	const EntityId Owner = *EntityId::parse("240ace50-c312-4b45-8723-80d02745a609");
	const EntityId Personal = *EntityId::parse("15745031-34e6-415c-8d8b-137dfcfe2738");
	const EntityId Company = *EntityId::parse("574cd429-31fd-48b7-8ae1-abd87075bea8");
	const EntityId Capital = *EntityId::parse("0b79a04a-1e24-4283-ad9c-cb551d85a4ad");
	const EntityId Deposit = *EntityId::parse("a7975e70-a65c-478d-9bcf-cb36b068f25a");
	Bank Original;
	TestTrue(TEXT("Open resident wallet"), Original.open_wallet(Personal, Owner, "personal"));
	TestTrue(TEXT("Open company wallet"), Original.open_wallet(Company, Owner, "company"));
	TestTrue(TEXT("Fund resident"), Original.opening_balance(Capital, Owner, Personal, 1000, "Seed", SimTime{}).error == BankError::None);
	const TransferResult Committed = Original.transfer(Deposit, Owner, Personal, Company, 250, "Deposit", SimTime{});
	TestTrue(TEXT("Deposit committed"), Committed.error == BankError::None);

	TArray<uint8> Bytes;
	TestTrue(TEXT("Capture authoritative ledger"), CountyLedgerCheckpoint::Capture(Original, 12, Bytes));
	Bank Restored;
	uint64 Counter = 0;
	TestTrue(TEXT("Restore and reconcile complete ledger"), CountyLedgerCheckpoint::Restore(Bytes, Restored, Counter));
	TestEqual(TEXT("Allocator counter survives"), Counter, static_cast<uint64>(12));
	TestTrue(TEXT("Resident wallet restored"), Restored.wallet(Personal) && Restored.wallet(Personal)->balance_minor_units == 750);
	TestTrue(TEXT("Company wallet restored"), Restored.wallet(Company) && Restored.wallet(Company)->balance_minor_units == 250);
	const TransferResult Replay = Restored.transfer(Deposit, Owner, Personal, Company, 250, "Deposit", SimTime{});
	TestTrue(TEXT("Replayed deposit returns its committed sequence"),
		Replay.error == BankError::None && Replay.committed_sequence == Committed.committed_sequence);
	TestTrue(TEXT("Original transaction ID is preserved in the restored journal"),
		Restored.journal().size() == 2 && Restored.journal().back().tx_id == Committed.tx_id);
	TestTrue(TEXT("Replayed deposit did not change the balance or journal"), Restored.wallet(Personal)
		&& Restored.wallet(Personal)->balance_minor_units == 750 && Restored.journal().size() == 2);
	if (!Bytes.IsEmpty())
	{
		Bytes.Pop();
		TestFalse(TEXT("Truncated ledger is rejected"), CountyLedgerCheckpoint::Restore(Bytes, Restored, Counter));
		TestTrue(TEXT("Failed restore leaves the existing ledger intact"), Restored.wallet(Company)
			&& Restored.wallet(Company)->balance_minor_units == 250);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCountyCheckpointBusinessStateTest, "EnterpriseCounty.Persistence.Checkpoints.ActiveBusinessAndServiceState",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyCheckpointBusinessStateTest::RunTest(const FString& Parameters)
{
	using namespace county::sim;
	const EntityId Site = *EntityId::parse("022c983b-dd4a-40e4-a480-d152d0981567");
	const EntityId Loan = *EntityId::parse("be1f0221-1198-4fd1-a700-84d23253b161");
	const EntityId Case = *EntityId::parse("31de3166-3d47-44c3-ae22-0adbab42bd5f");
	BusinessSnapshot Businesses;
	BusinessSite& Production = Businesses.sites[Site];
	Production.activity = BusinessActivity::Factory;
	Production.next_action = BusinessAction::Finish;
	Production.ready_at = *SimTime::make(500);
	Production.inputs = 2;
	Production.revision = 4;

	CountyDomainsSnapshot Domains;
	Domains.fuel_stations[Site].station_id = Site;
	Domains.fuel_stations[Site].stock_ml = 180000;
	Domains.warehouses[Site].bins.emplace("county.stock.source", 50);
	Domains.loans[Loan].loan_id = Loan;
	Domains.loans[Loan].remaining_cents = 42'000;
	Domains.agency_cases[Case].case_id = Case;
	Domains.agency_cases[Case].status = CaseStatus::Submitted;

	TArray<uint8> Bytes;
	TestTrue(TEXT("Capture active authoritative owners"), CountyBusinessCheckpoint::Capture(Businesses, Domains, Bytes));
	BusinessSnapshot LoadedBusinesses;
	CountyDomainsSnapshot LoadedDomains;
	if (!TestTrue(TEXT("Restore active economy and service tables"),
		CountyBusinessCheckpoint::Restore(Bytes, LoadedBusinesses, LoadedDomains)))
	{
		return false;
	}
	TestTrue(TEXT("Production remains in progress at the same authoritative deadline"), LoadedBusinesses.sites.contains(Site)
		&& LoadedBusinesses.sites.at(Site).next_action == BusinessAction::Finish
		&& LoadedBusinesses.sites.at(Site).ready_at.seconds() == 500
		&& LoadedBusinesses.sites.at(Site).revision == 4);
	TestTrue(TEXT("Usable fuel stock and warehouse inventory"), LoadedDomains.fuel_stations.contains(Site)
		&& LoadedDomains.fuel_stations.at(Site).stock_ml == 180000 && LoadedDomains.warehouses.contains(Site)
		&& LoadedDomains.warehouses.at(Site).bins.contains("county.stock.source")
		&& LoadedDomains.warehouses.at(Site).bins.at("county.stock.source") == 50);
	TestTrue(TEXT("Outstanding loan balance preserved"), LoadedDomains.loans.contains(Loan) && LoadedDomains.loans.at(Loan).remaining_cents == 42'000);
	TestTrue(TEXT("Public service case status preserved"), LoadedDomains.agency_cases.contains(Case)
		&& LoadedDomains.agency_cases.at(Case).status == CaseStatus::Submitted);
	if (!Bytes.IsEmpty())
	{
		Bytes.Pop();
		TestFalse(TEXT("Truncated domain state is rejected"), CountyBusinessCheckpoint::Restore(Bytes, LoadedBusinesses, LoadedDomains));
	}
	return true;
}

#endif
