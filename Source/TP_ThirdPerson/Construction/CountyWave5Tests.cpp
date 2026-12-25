// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Construction/CountyDurableStore.h"
#include "Engine/GameInstance.h"
#include "HAL/FileManager.h"
#include "Lifecycle/CountyPlayerLifeSubsystem.h"
#include "Misc/AutomationTest.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave5BranchingPostTownHallTest,
	"EnterpriseCounty.Wave5.BranchingPostTownHall",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave5BranchingPostTownHallTest::RunTest(const FString& Parameters)
{
	const TArray<FString> Businesses = {
		TEXT("None"),
		TEXT("Car Dealership (Lot 01)"),
		TEXT("Sunset Pines Motel"),
		TEXT("Enterprise Diner & Kitchen")
	};

	TSet<FString> Objectives;
	TSet<FString> CallTexts;
	TSet<FString> Speakers;

	for (const FString& Biz : Businesses)
	{
		const FString Obj = UCountyPlayerLifeSubsystem::GetStartingMissionObjectiveForBusiness(Biz);
		const FString Call = UCountyPlayerLifeSubsystem::GetStartingMissionCallTextForBusiness(Biz);
		const FString Speaker = UCountyPlayerLifeSubsystem::GetStartingMissionSpeakerForBusiness(Biz);

		TestFalse(FString::Printf(TEXT("%s objective is non-empty"), *Biz), Obj.IsEmpty());
		TestFalse(FString::Printf(TEXT("%s call text is non-empty"), *Biz), Call.IsEmpty());
		TestFalse(FString::Printf(TEXT("%s speaker is non-empty"), *Biz), Speaker.IsEmpty());

		Objectives.Add(Obj);
		CallTexts.Add(Call);
		Speakers.Add(Speaker);
	}

	TestEqual(TEXT("All 4 business outcomes have distinct objectives"), Objectives.Num(), 4);
	TestEqual(TEXT("All 4 business outcomes have distinct call texts"), CallTexts.Num(), 4);
	TestEqual(TEXT("All 4 business outcomes have distinct speakers"), Speakers.Num(), 4);

	// Sanity check key routing guidance per branch.
	TestTrue(TEXT("Dealership call mentions Lot 01 and Heartland Auto Mall"),
		UCountyPlayerLifeSubsystem::GetStartingMissionCallTextForBusiness(TEXT("Car Dealership (Lot 01)")).Contains(TEXT("Lot 01"))
		&& UCountyPlayerLifeSubsystem::GetStartingMissionCallTextForBusiness(TEXT("Car Dealership (Lot 01)")).Contains(TEXT("Heartland Auto Mall")));
	TestTrue(TEXT("Motel call mentions Sunset Pines Motel and Room 1"),
		UCountyPlayerLifeSubsystem::GetStartingMissionCallTextForBusiness(TEXT("Sunset Pines Motel")).Contains(TEXT("Sunset Pines Motel"))
		&& UCountyPlayerLifeSubsystem::GetStartingMissionCallTextForBusiness(TEXT("Sunset Pines Motel")).Contains(TEXT("Room 1")));
	TestTrue(TEXT("Restaurant call mentions Enterprise Diner & Kitchen and food supplies"),
		UCountyPlayerLifeSubsystem::GetStartingMissionCallTextForBusiness(TEXT("Enterprise Diner & Kitchen")).Contains(TEXT("Enterprise Diner & Kitchen"))
		&& UCountyPlayerLifeSubsystem::GetStartingMissionCallTextForBusiness(TEXT("Enterprise Diner & Kitchen")).Contains(TEXT("food supplies")));
	TestTrue(TEXT("None call recommends Mechanic [J] and starter roles"),
		UCountyPlayerLifeSubsystem::GetStartingMissionCallTextForBusiness(TEXT("None")).Contains(TEXT("Mechanic [J]"))
		&& UCountyPlayerLifeSubsystem::GetStartingMissionCallTextForBusiness(TEXT("None")).Contains(TEXT("Diner Staff"))
		&& UCountyPlayerLifeSubsystem::GetStartingMissionCallTextForBusiness(TEXT("None")).Contains(TEXT("$6,500")));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave5LawyerRollIncludesAllBusinessesTest,
	"EnterpriseCounty.Wave5.LawyerRollIncludesAllBusinesses",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave5LawyerRollIncludesAllBusinessesTest::RunTest(const FString& Parameters)
{
	UCountyPlayerLifeSubsystem* Life = NewObject<UCountyPlayerLifeSubsystem>();
	if (!TestNotNull(TEXT("Created UCountyPlayerLifeSubsystem"), Life))
	{
		return false;
	}

	// Deterministic RNG seeds so all 4 outcomes and stat/cash tiers are reliably sampled every run.
	FMath::SRandInit(133742);
	FMath::RandInit(133742);

	TSet<FString> SeenBusinesses;
	bool bSawJackpot = false;
	bool bSawProsperous = false;
	bool bSawModestOrScrabble = false;

	for (int32 i = 0; i < 250; ++i)
	{
		FCountyDynastyRecord Reset = Life->GetDynasty();
		Reset.RollsRemaining = 1;
		Life->SetDynastyForTesting(Reset);

		TestTrue(TEXT("Roll succeeds when RollsRemaining == 1"), Life->RollInheritance());
		const FCountyDynastyRecord& Rec = Life->GetDynasty();

		TestTrue(TEXT("Strength in [2, 10]"), Rec.Stats.Strength >= 2 && Rec.Stats.Strength <= 10);
		TestTrue(TEXT("Intelligence in [2, 10]"), Rec.Stats.Intelligence >= 2 && Rec.Stats.Intelligence <= 10);
		TestTrue(TEXT("Charm in [2, 10]"), Rec.Stats.Charm >= 2 && Rec.Stats.Charm <= 10);
		TestTrue(TEXT("Luck in [2, 10]"), Rec.Stats.Luck >= 2 && Rec.Stats.Luck <= 10);
		TestTrue(TEXT("Dexterity in [2, 10]"), Rec.Stats.Dexterity >= 2 && Rec.Stats.Dexterity <= 10);
		TestTrue(TEXT("Endurance in [2, 10]"), Rec.Stats.Endurance >= 2 && Rec.Stats.Endurance <= 10);

		TestTrue(TEXT("InheritanceCents within valid cash tier range [$10k..$500k]"),
			Rec.InheritanceCents >= static_cast<int64>(1000000) && Rec.InheritanceCents <= static_cast<int64>(50000000));

		SeenBusinesses.Add(Rec.InheritedBusiness);
		const FString Label = UCountyPlayerLifeSubsystem::ComputeRarityLabel(Rec.InheritanceCents, Rec.InheritedBusiness);
		if (Label == TEXT("DYNASTY JACKPOT")) bSawJackpot = true;
		else if (Label == TEXT("PROSPEROUS ESTATE")) bSawProsperous = true;
		else if (Label == TEXT("MODEST LEGACY") || Label == TEXT("HARD SCRABBLE")) bSawModestOrScrabble = true;
	}

	TestTrue(TEXT("Sampling includes None"), SeenBusinesses.Contains(TEXT("None")));
	TestTrue(TEXT("Sampling includes Car Dealership (Lot 01)"), SeenBusinesses.Contains(TEXT("Car Dealership (Lot 01)")));
	TestTrue(TEXT("Sampling includes Sunset Pines Motel"), SeenBusinesses.Contains(TEXT("Sunset Pines Motel")));
	TestTrue(TEXT("Sampling includes Enterprise Diner & Kitchen"), SeenBusinesses.Contains(TEXT("Enterprise Diner & Kitchen")));
	TestEqual(TEXT("Only the 4 expected business outcomes are possible"), SeenBusinesses.Num(), 4);

	TestTrue(TEXT("Observed DYNASTY JACKPOT rarity label"), bSawJackpot);
	TestTrue(TEXT("Observed PROSPEROUS ESTATE rarity label"), bSawProsperous);
	TestTrue(TEXT("Observed MODEST LEGACY / HARD SCRABBLE rarity label"), bSawModestOrScrabble);

	// Explicitly check ComputeRarityLabel for all 3 inherited businesses.
	TestEqual(TEXT("Dealership jackpot label"),
		UCountyPlayerLifeSubsystem::ComputeRarityLabel(static_cast<int64>(25000000), TEXT("Car Dealership (Lot 01)")), FString(TEXT("DYNASTY JACKPOT")));
	TestEqual(TEXT("Motel jackpot label"),
		UCountyPlayerLifeSubsystem::ComputeRarityLabel(static_cast<int64>(25000000), TEXT("Sunset Pines Motel")), FString(TEXT("DYNASTY JACKPOT")));
	TestEqual(TEXT("Restaurant jackpot label"),
		UCountyPlayerLifeSubsystem::ComputeRarityLabel(static_cast<int64>(25000000), TEXT("Enterprise Diner & Kitchen")), FString(TEXT("DYNASTY JACKPOT")));
	TestEqual(TEXT("None hard scrabble label"),
		UCountyPlayerLifeSubsystem::ComputeRarityLabel(static_cast<int64>(2000000), TEXT("None")), FString(TEXT("HARD SCRABBLE")));

	// Verify strict 3-roll cap.
	FCountyDynastyRecord CapRec = Life->GetDynasty();
	CapRec.RollsRemaining = 3;
	Life->SetDynastyForTesting(CapRec);
	TestTrue(TEXT("Roll 1 of 3 succeeds"), Life->RollInheritance());
	TestEqual(TEXT("2 rolls remain after roll 1"), Life->GetDynasty().RollsRemaining, 2);
	TestTrue(TEXT("Roll 2 of 3 succeeds"), Life->RollInheritance());
	TestEqual(TEXT("1 roll remains after roll 2"), Life->GetDynasty().RollsRemaining, 1);
	TestTrue(TEXT("Roll 3 of 3 succeeds"), Life->RollInheritance());
	TestEqual(TEXT("0 rolls remain after roll 3"), Life->GetDynasty().RollsRemaining, 0);
	TestFalse(TEXT("Roll 4 is strictly rejected"), Life->RollInheritance());
	TestEqual(TEXT("RollsRemaining stays at 0"), Life->GetDynasty().RollsRemaining, 0);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave5DurableStoreSQLiteWALTest,
	"EnterpriseCounty.Wave5.DurableStoreSQLiteWAL",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave5DurableStoreSQLiteWALTest::RunTest(const FString& Parameters)
{
	const FString TempDir = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("CountyDatabase"), TEXT("Wave5Tests"));
	IFileManager::Get().MakeDirectory(*TempDir, true);
	const FString DbPath = FPaths::Combine(TempDir, FString::Printf(TEXT("wave5_%s.db"), *FGuid::NewGuid().ToString(EGuidFormats::Digits)));

	UGameInstance* TempGI = NewObject<UGameInstance>(GetTransientPackage());
	UCountyDurableStore* Store = NewObject<UCountyDurableStore>(TempGI);
	if (!TestNotNull(TEXT("Created UCountyDurableStore"), Store))
	{
		return false;
	}
	if (!TestTrue(TEXT("Temp SQLite DB opened"), Store->OpenAtPath(DbPath)))
	{
		return false;
	}

	// Verify durable SQLite journal mode (UE 5.9 SQLiteCore custom VFS SQLITE_OS_OTHER=1 omits shm, so it uses rollback "delete" journal).
	const FString JournalMode = Store->GetJournalMode().ToLower();
	TestTrue(TEXT("SQLite journal_mode is wal or delete"), JournalMode == TEXT("wal") || JournalMode == TEXT("delete"));

	// Verify monotonic revisions and idempotent economy receipts.
	const int64 Rev0 = Store->GetCurrentRevision();
	TestTrue(TEXT("First receipt succeeds"), Store->RecordEconomyReceipt(TEXT("wave5_r1"), TEXT("Sale"), 125000, TEXT("First sale")));
	const int64 Rev1 = Store->GetCurrentRevision();
	TestTrue(TEXT("Revision increments after first receipt"), Rev1 > Rev0);
	TestFalse(TEXT("Duplicate receipt is rejected"), Store->RecordEconomyReceipt(TEXT("wave5_r1"), TEXT("Sale"), 125000, TEXT("Duplicate sale")));
	TestTrue(TEXT("Second unique receipt succeeds"), Store->RecordEconomyReceipt(TEXT("wave5_r2"), TEXT("Expense"), -25000, TEXT("Supplies")));
	const int64 Rev2 = Store->GetCurrentRevision();
	TestTrue(TEXT("Revision increments after second receipt"), Rev2 > Rev1);

	TestTrue(TEXT("HasReceipt finds committed key"), Store->HasReceipt(TEXT("wave5_r1")));
	TestFalse(TEXT("HasReceipt misses unknown key"), Store->HasReceipt(TEXT("wave5_missing")));
	TestEqual(TEXT("Economy receipt count equals 2"), Store->GetEconomyReceiptCount(), static_cast<int64>(2));
	TestEqual(TEXT("Total economy delta cents equals 100000"), Store->GetTotalEconomyDeltaCents(), static_cast<int64>(100000));

	// Verify player_dynasty round-trip.
	FCountyDynastyRecord DynIn;
	DynIn.Generation = 3;
	DynIn.InheritanceCents = static_cast<int64>(31000000);
	DynIn.InheritedBusiness = TEXT("Enterprise Diner & Kitchen");
	DynIn.RollsRemaining = 1;
	DynIn.bEstateConfirmed = true;
	DynIn.DeathCount = 2;
	DynIn.Stats.Strength = 7;
	DynIn.Stats.Intelligence = 9;
	DynIn.Stats.Charm = 8;
	DynIn.Stats.Luck = 6;
	DynIn.Stats.Dexterity = 5;
	DynIn.Stats.Endurance = 10;
	TestTrue(TEXT("SaveDynasty succeeds"), Store->SaveDynasty(DynIn));
	const int64 Rev3 = Store->GetCurrentRevision();
	TestTrue(TEXT("Revision increments after SaveDynasty"), Rev3 > Rev2);

	FCountyDynastyRecord DynOut;
	TestTrue(TEXT("LoadDynasty succeeds"), Store->LoadDynasty(DynOut));
	TestEqual(TEXT("Dynasty Generation matches"), DynOut.Generation, DynIn.Generation);
	TestEqual(TEXT("Dynasty InheritanceCents matches"), DynOut.InheritanceCents, DynIn.InheritanceCents);
	TestEqual(TEXT("Dynasty InheritedBusiness matches"), DynOut.InheritedBusiness, DynIn.InheritedBusiness);
	TestEqual(TEXT("Dynasty RollsRemaining matches"), DynOut.RollsRemaining, DynIn.RollsRemaining);
	TestEqual(TEXT("Dynasty bEstateConfirmed matches"), DynOut.bEstateConfirmed, DynIn.bEstateConfirmed);
	TestEqual(TEXT("Dynasty DeathCount matches"), DynOut.DeathCount, DynIn.DeathCount);
	TestEqual(TEXT("Dynasty Intelligence matches"), DynOut.Stats.Intelligence, DynIn.Stats.Intelligence);
	TestEqual(TEXT("Dynasty Endurance matches"), DynOut.Stats.Endurance, DynIn.Stats.Endurance);

	// Verify motel_rooms round-trip.
	FCountyMotelRoomRecord RoomIn;
	RoomIn.RoomNumber = 4;
	RoomIn.Theme = TEXT("NeonSuite");
	RoomIn.bOccupied = true;
	RoomIn.bDirty = true;
	RoomIn.bLuggagePending = false;
	RoomIn.NightlyRateCents = 14900;
	TestTrue(TEXT("SaveMotelRoom succeeds"), Store->SaveMotelRoom(RoomIn));
	const TArray<FCountyMotelRoomRecord> RoomsOut = Store->LoadMotelRooms();
	TestEqual(TEXT("LoadMotelRooms returned 1 room"), RoomsOut.Num(), 1);
	if (RoomsOut.Num() == 1)
	{
		TestEqual(TEXT("RoomNumber matches"), RoomsOut[0].RoomNumber, 4);
		TestEqual(TEXT("Theme matches"), RoomsOut[0].Theme, FString(TEXT("NeonSuite")));
		TestTrue(TEXT("bOccupied matches"), RoomsOut[0].bOccupied);
		TestTrue(TEXT("bDirty matches"), RoomsOut[0].bDirty);
		TestFalse(TEXT("bLuggagePending matches"), RoomsOut[0].bLuggagePending);
		TestEqual(TEXT("NightlyRateCents matches"), RoomsOut[0].NightlyRateCents, 14900);
	}

	// Verify restaurant_tables round-trip.
	FCountyRestaurantTableDBRecord TableIn;
	TableIn.TableNumber = 7;
	TableIn.MenuTier = TEXT("Steakhouse");
	TableIn.bOccupied = true;
	TableIn.bOrderTaken = true;
	TableIn.bFoodReady = true;
	TableIn.bDirty = false;
	TableIn.PriceCents = 6400;
	TestTrue(TEXT("SaveRestaurantTable succeeds"), Store->SaveRestaurantTable(TableIn));
	const TArray<FCountyRestaurantTableDBRecord> TablesOut = Store->LoadRestaurantTables();
	TestEqual(TEXT("LoadRestaurantTables returned 1 table"), TablesOut.Num(), 1);
	if (TablesOut.Num() == 1)
	{
		TestEqual(TEXT("TableNumber matches"), TablesOut[0].TableNumber, 7);
		TestEqual(TEXT("MenuTier matches"), TablesOut[0].MenuTier, FString(TEXT("Steakhouse")));
		TestTrue(TEXT("bOccupied matches"), TablesOut[0].bOccupied);
		TestTrue(TEXT("bOrderTaken matches"), TablesOut[0].bOrderTaken);
		TestTrue(TEXT("bFoodReady matches"), TablesOut[0].bFoodReady);
		TestFalse(TEXT("bDirty matches"), TablesOut[0].bDirty);
		TestEqual(TEXT("PriceCents matches"), TablesOut[0].PriceCents, 6400);
	}

	// Verify integrity check.
	TestTrue(TEXT("SQLite PRAGMA integrity_check returns ok"), Store->RunIntegrityCheck());

	Store->CloseDatabase();
	IFileManager::Get().Delete(*DbPath, false, true, true);
	IFileManager::Get().Delete(*(DbPath + TEXT("-wal")), false, true, true);
	IFileManager::Get().Delete(*(DbPath + TEXT("-shm")), false, true, true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave5ParamedicReviveOddsTest,
	"EnterpriseCounty.Wave5.ParamedicReviveOdds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave5ParamedicReviveOddsTest::RunTest(const FString& Parameters)
{
	UCountyPlayerLifeSubsystem* Life = NewObject<UCountyPlayerLifeSubsystem>();
	if (!TestNotNull(TEXT("Created UCountyPlayerLifeSubsystem"), Life))
	{
		return false;
	}

	auto SetStats = [Life](const int32 End, const int32 Lck)
	{
		FCountyDynastyRecord Rec = Life->GetDynasty();
		Rec.Stats.Endurance = End;
		Rec.Stats.Luck = Lck;
		Life->SetDynastyForTesting(Rec);
		return Life->GetParamedicReviveChance();
	};

	const float LowClamp = SetStats(-20, -20);
	const float LowNormal = SetStats(2, 2);
	const float MidNormal = SetStats(5, 5);
	const float HighNormal = SetStats(10, 10);
	const float HighClamp = SetStats(99, 99);

	TestTrue(TEXT("Low extreme clamps to >= 0.15"), LowClamp >= 0.15f && LowClamp <= 0.85f);
	TestTrue(TEXT("High extreme clamps to <= 0.85"), HighClamp >= 0.15f && HighClamp <= 0.85f);
	TestTrue(TEXT("Low extreme hits exact 0.15 floor"), FMath::IsNearlyEqual(LowClamp, 0.15f, 0.0001f));
	TestTrue(TEXT("High extreme hits exact 0.85 ceiling"), FMath::IsNearlyEqual(HighClamp, 0.85f, 0.0001f));

	TestTrue(TEXT("Normal low odds within [0.15, 0.85]"), LowNormal >= 0.15f && LowNormal <= 0.85f);
	TestTrue(TEXT("Normal mid odds within [0.15, 0.85]"), MidNormal >= 0.15f && MidNormal <= 0.85f);
	TestTrue(TEXT("Normal high odds within [0.15, 0.85]"), HighNormal >= 0.15f && HighNormal <= 0.85f);

	TestTrue(TEXT("Revive odds scale monotonically from low -> mid -> high"),
		LowNormal < MidNormal && MidNormal < HighNormal);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
