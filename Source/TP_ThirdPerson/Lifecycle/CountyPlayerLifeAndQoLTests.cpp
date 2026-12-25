// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Construction/CountyInventoryAndCrafting.h"
#include "Lifecycle/CountyPlayerProgressionAndNeeds.h"
#include "Lifecycle/CountyQoLDirectorSubsystem.h"

#include "Engine/GameInstance.h"
#include "Misc/AutomationTest.h"
#include "UObject/Package.h"

namespace
{
	UCountyPlayerProgressionSubsystem* MakeProgression()
	{
		UGameInstance* GI = NewObject<UGameInstance>(GetTransientPackage());
		UCountyPlayerProgressionSubsystem* Sub = NewObject<UCountyPlayerProgressionSubsystem>(GI);
		Sub->EnsureInitialized();
		return Sub;
	}

	UCountyInventoryAndCraftingSubsystem* MakeInventory()
	{
		UGameInstance* GI = NewObject<UGameInstance>(GetTransientPackage());
		UCountyInventoryAndCraftingSubsystem* Sub = NewObject<UCountyInventoryAndCraftingSubsystem>(GI);
		Sub->EnsureInitialized();
		return Sub;
	}

	UCountyQoLDirectorSubsystem* MakeQoL()
	{
		UGameInstance* GI = NewObject<UGameInstance>(GetTransientPackage());
		UCountyQoLDirectorSubsystem* Sub = NewObject<UCountyQoLDirectorSubsystem>(GI);
		Sub->EnsureInitialized();
		return Sub;
	}
}

// =============================================================================
// Life: Personal Needs, Sleep, Status Effects & Checkup
// =============================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6NeedsDecayAndRecoveryTest,
	"EnterpriseCounty.Wave6.Life.NeedsDecayAndRecovery",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6NeedsDecayAndRecoveryTest::RunTest(const FString& Parameters)
{
	UCountyPlayerProgressionSubsystem* Sub = MakeProgression();

	const float StartEnergy = Sub->GetNeedValue(ECountyNeedType::Energy);
	const float StartHunger = Sub->GetNeedValue(ECountyNeedType::Hunger);
	const float StartStress = Sub->GetNeedValue(ECountyNeedType::Stress);

	Sub->SetCurrentActivity(ECountyNeedActivity::Sprinting);
	Sub->TickNeeds(3600.0f); // 1 simulated hour of sprinting

	TestTrue(TEXT("Sprinting drains Energy"), Sub->GetNeedValue(ECountyNeedType::Energy) < StartEnergy);
	TestTrue(TEXT("Sprinting drains Hunger"), Sub->GetNeedValue(ECountyNeedType::Hunger) < StartHunger);
	TestTrue(TEXT("Sprinting increases Stress"), Sub->GetNeedValue(ECountyNeedType::Stress) > StartStress);

	// Drain further and test sleep full-cycle recovery.
	Sub->SetNeedValue(ECountyNeedType::Energy, 20.0f);
	Sub->SetNeedValue(ECountyNeedType::Stress, 65.0f);
	Sub->SetWellnessHealth(70.0f);
	const FCountyNeedSleepReport Sleep = Sub->SimulateSleep(8.0f, 4);

	TestTrue(TEXT("8h sleep counts as full cycle"), Sleep.bWasFullCycle);
	TestTrue(TEXT("Sleep recovered energy significantly"), Sleep.EnergyRecovered > 50.0f);
	TestTrue(TEXT("Sleep reduced stress"), Sleep.StressReduced > 30.0f);
	TestTrue(TEXT("Sleep granted WellRested buff"), Sleep.bGrantedWellRested && Sub->HasStatusEffect(ECountyNeedStatusEffect::WellRested));

	// Consumable coffee + meal.
	Sub->SetNeedValue(ECountyNeedType::Hunger, 30.0f);
	Sub->SetNeedValue(ECountyNeedType::Thirst, 40.0f);
	TestTrue(TEXT("Meal consumable registered"), Sub->ApplyConsumableEffectById(TEXT("consume.meal")));
	TestTrue(TEXT("Coffee consumable registered"), Sub->ApplyConsumableEffectById(TEXT("consume.coffee")));
	TestTrue(TEXT("Coffee granted Caffeinated"), Sub->HasStatusEffect(ECountyNeedStatusEffect::Caffeinated));
	TestTrue(TEXT("Hunger increased after meal"), Sub->GetNeedValue(ECountyNeedType::Hunger) > 70.0f);

	// Medical checkup resets Injured & restores health.
	Sub->SetWellnessHealth(35.0f);
	TestTrue(TEXT("Low health triggers Injured status"), Sub->HasStatusEffect(ECountyNeedStatusEffect::Injured));
	const FCountyNeedMedicalReceipt FailReceipt = Sub->PerformMedicalCheckup(1000, false);
	TestFalse(TEXT("Checkup rejects insufficient cash"), FailReceipt.bSuccess);

	const FCountyNeedMedicalReceipt OkReceipt = Sub->PerformMedicalCheckup(10000, false);
	TestTrue(TEXT("Checkup succeeds with cash"), OkReceipt.bSuccess);
	TestEqual(TEXT("Checkup fee is EC 50 (5000 cents)"), OkReceipt.FeeCents, int64(5000));
	TestTrue(TEXT("Checkup cleared Injured"), OkReceipt.bClearedInjured && !Sub->HasStatusEffect(ECountyNeedStatusEffect::Injured));
	TestEqual(TEXT("Checkup restored health to 100"), Sub->GetNeedState().WellnessHealth, 100.0f);

	// Ambient warmth equilibrium check.
	Sub->SetEnvironmentState(-10.0f, 0.0f, false);
	Sub->TickNeeds(7200.0f);
	TestTrue(TEXT("Cold uninsulated outdoor exposure triggers Cold"), Sub->HasStatusEffect(ECountyNeedStatusEffect::Cold));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6StatusEffectsAndConflictsTest,
	"EnterpriseCounty.Wave6.Life.StatusEffectsAndBuffs",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6StatusEffectsAndConflictsTest::RunTest(const FString& Parameters)
{
	UCountyPlayerProgressionSubsystem* Sub = MakeProgression();

	Sub->ApplyTimedStatusEffect(ECountyNeedStatusEffect::Cold, 600.0f, TEXT("test.cold"));
	TestTrue(TEXT("Cold active"), Sub->HasStatusEffect(ECountyNeedStatusEffect::Cold));

	Sub->ApplyTimedStatusEffect(ECountyNeedStatusEffect::Overheated, 600.0f, TEXT("test.heat"));
	TestFalse(TEXT("Overheated cleared conflicting Cold"), Sub->HasStatusEffect(ECountyNeedStatusEffect::Cold));
	TestTrue(TEXT("Overheated active"), Sub->HasStatusEffect(ECountyNeedStatusEffect::Overheated));

	// Timed buff expiration.
	Sub->ApplyTimedStatusEffect(ECountyNeedStatusEffect::Focused, 120.0f, TEXT("test.tea"), 2);
	TestTrue(TEXT("Focused active"), Sub->HasStatusEffect(ECountyNeedStatusEffect::Focused));
	const FCountyNeedStatusModifiers Mods = Sub->GetAggregatedStatusModifiers();
	TestTrue(TEXT("Focused increases XP gain multiplier"), Mods.XpGainMultiplier > 1.05f);

	Sub->TickNeeds(200.0f);
	TestFalse(TEXT("Timed Focused buff expired after 200s"), Sub->HasStatusEffect(ECountyNeedStatusEffect::Focused));

	// Exhausted disables sprint.
	Sub->SetNeedValue(ECountyNeedType::Energy, 5.0f);
	TestTrue(TEXT("Low energy triggers Exhausted"), Sub->HasStatusEffect(ECountyNeedStatusEffect::Exhausted));
	TestFalse(TEXT("Exhausted disables sprinting"), Sub->GetAggregatedStatusModifiers().bCanSprint);

	return true;
}

// =============================================================================
// Life: Skills, RPG Synergies, Perks, Respec & Achievements
// =============================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6SkillsXpAndSynergyTest,
	"EnterpriseCounty.Wave6.Life.SkillsXPCurveAndSynergy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6SkillsXpAndSynergyTest::RunTest(const FString& Parameters)
{
	UCountyPlayerProgressionSubsystem* Sub = MakeProgression();

	TestEqual(TEXT("10 skills registered"), Sub->GetAllSkillDefinitions().Num(), 10);
	TestEqual(TEXT("Starter Driving level is 1"), Sub->GetSkillLevel(ECountySkillType::Driving), 1);

	// Duplicate action key protection.
	const int64 FirstGrant = Sub->AddSkillXp(ECountySkillType::Driving, 150, TEXT("job.delivery.1"), false);
	const int64 DupGrant = Sub->AddSkillXp(ECountySkillType::Driving, 150, TEXT("job.delivery.1"), false);
	TestEqual(TEXT("First XP grant applied"), FirstGrant, int64(150));
	TestEqual(TEXT("Duplicate XP action ignored"), DupGrant, int64(0));
	TestEqual(TEXT("Driving leveled up to 2"), Sub->GetSkillLevel(ECountySkillType::Driving), 2);

	// RPG stat synergy check.
	FCountyPlayerStatsRecord Stats;
	Stats.Intelligence = 12;
	Stats.Dexterity = 10;
	Sub->SetRpgStats(Stats);
	TestTrue(TEXT("High Int/Dex boosts Wrenching synergy > 1.25"), Sub->GetSkillSynergyMultiplier(ECountySkillType::Wrenching) > 1.25f);

	// Level to cap 20 and confirm work duration reduction cap at 20%.
	Sub->AddSkillXp(ECountySkillType::Wrenching, UCountyPlayerProgressionSubsystem::GetCumulativeXpForLevel(20), NAME_None, false);
	TestEqual(TEXT("Wrenching reaches level 20"), Sub->GetSkillLevel(ECountySkillType::Wrenching), 20);
	TestEqual(TEXT("Level 20 is Grandmaster rank"), Sub->GetSkillProgress(ECountySkillType::Wrenching).MasteryRank, ECountySkillMasteryRank::Grandmaster);
	TestTrue(TEXT("Work duration multiplier >= 0.80 (20% cap)"), Sub->GetSkillWorkDurationMultiplier(ECountySkillType::Wrenching) >= 0.80f - KINDA_SMALL_NUMBER);
	TestTrue(TEXT("Grandmaster Wrenching unlocked achievement"), Sub->IsAchievementUnlocked(TEXT("ach.career.master_wrench")));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6PerksAndRespecTest,
	"EnterpriseCounty.Wave6.Life.PerksUnlockModifiersAndRespec",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6PerksAndRespecTest::RunTest(const FString& Parameters)
{
	UCountyPlayerProgressionSubsystem* Sub = MakeProgression();

	TestTrue(TEXT("At least 40 perks registered"), Sub->GetAllPerkDefinitions().Num() >= 40);
	TestTrue(TEXT("At least 30 achievements registered"), Sub->GetAllAchievementDefinitions().Num() >= 30);

	// Attempt unlock without required skill level.
	FString Reason;
	TestFalse(TEXT("Cannot unlock Eco Throttle at Driving level 1"), Sub->UnlockPerk(TEXT("perk.drv.eco_throttle"), Reason));

	Sub->AddSkillXp(ECountySkillType::Driving, UCountyPlayerProgressionSubsystem::GetCumulativeXpForLevel(7), NAME_None, false);
	// Prerequisite blocked.
	TestFalse(TEXT("Cannot skip prerequisite to Route Reader"), Sub->UnlockPerk(TEXT("perk.drv.route_reader"), Reason));

	TestTrue(TEXT("Unlock Eco Throttle"), Sub->UnlockPerk(TEXT("perk.drv.eco_throttle"), Reason));
	TestTrue(TEXT("Unlock Route Reader"), Sub->UnlockPerk(TEXT("perk.drv.route_reader"), Reason));
	TestTrue(TEXT("Fuel efficiency modifier stacked"), Sub->GetAggregatedPerkModifiers().FuelEfficiencyBps == 900);

	// Insufficient funds respec fails cleanly.
	const FCountyPerkRespecResult PoorRespec = Sub->RespecAllPerks(100, true);
	TestFalse(TEXT("Respec fails without cash"), PoorRespec.bSuccess);

	const int64 Fee = Sub->ComputeRespecFeeCents(false);
	const int32 PointsBefore = Sub->GetAvailablePerkPoints();
	const FCountyPerkRespecResult OkRespec = Sub->RespecAllPerks(Fee + 5000, true);
	TestTrue(TEXT("Respec succeeds"), OkRespec.bSuccess);
	TestEqual(TEXT("Two perks removed"), OkRespec.PerksRemoved, 2);
	TestEqual(TEXT("Two perk points refunded"), OkRespec.PerkPointsRefunded, 2);
	TestEqual(TEXT("Available points restored"), Sub->GetAvailablePerkPoints(), PointsBefore + 2);
	TestEqual(TEXT("Cached fuel modifier reset to 0"), Sub->GetAggregatedPerkModifiers().FuelEfficiencyBps, 0);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6AchievementsTest,
	"EnterpriseCounty.Wave6.Life.AchievementsMilestones",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6AchievementsTest::RunTest(const FString& Parameters)
{
	UCountyPlayerProgressionSubsystem* Sub = MakeProgression();

	const int32 StartPts = Sub->GetTotalAchievementPointsEarned();
	TestFalse(TEXT("Partial progress does not unlock"), Sub->AdvanceAchievement(TEXT("ach.drive.first_mile"), 5));
	TestTrue(TEXT("Reaching target unlocks achievement"), Sub->AdvanceAchievement(TEXT("ach.drive.first_mile"), 5));
	TestFalse(TEXT("Second advance does not double-unlock"), Sub->AdvanceAchievement(TEXT("ach.drive.first_mile"), 5));
	TestTrue(TEXT("Total achievement points increased"), Sub->GetTotalAchievementPointsEarned() > StartPts);
	TestTrue(TEXT("Driving category completion > 0"), Sub->GetCategoryCompletionFraction(ECountyAchievementCategory::Driving) > 0.0f);

	return true;
}

// =============================================================================
// Life: Inventory Catalog, Atomic Transfer, Safe Lock, Spoilage & Crafting
// =============================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6InventoryCatalogAndEncumbranceTest,
	"EnterpriseCounty.Wave6.Life.InventoryCatalogAndEncumbrance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6InventoryCatalogAndEncumbranceTest::RunTest(const FString& Parameters)
{
	UCountyInventoryAndCraftingSubsystem* Inv = MakeInventory();

	TestTrue(TEXT("At least 65 items cataloged"), Inv->GetItemCatalogCount() >= 65);
	TestTrue(TEXT("At least 35 recipes cataloged"), Inv->GetRecipeCount() >= 35);

	// Tank-only bulk fuel rejected by backpack.
	int64 InstId = 0;
	FString Err;
	TestFalse(TEXT("Tank-only fuel rejected in backpack"), Inv->AddItem(TEXT("player.backpack"), TEXT("item.fuel_bulk"), 5, 5000, InstId, Err));

	// Add lumber to backpack and verify encumbrance ratio.
	TestTrue(TEXT("Add 8 lumber (24kg / 48L exceeds 40L -> expect fail)"), !Inv->AddItem(TEXT("player.backpack"), TEXT("item.lumber"), 8, 5000, InstId, Err));
	TestTrue(TEXT("Add 6 lumber (18kg / 36L fits 30kg/40L)"), Inv->AddItem(TEXT("player.backpack"), TEXT("item.lumber"), 6, 5000, InstId, Err));

	const FCountyContainerEncumbranceReport Report = Inv->GetEncumbranceReport(TEXT("player.backpack"));
	TestEqual(TEXT("Used mass is 18000g"), Report.UsedMassGrams, 18000);
	TestEqual(TEXT("Used volume is 36000ml"), Report.UsedVolumeMl, 36000);
	TestEqual(TEXT("Encumbrance state is Heavy"), Report.State, ECountyEncumbranceState::Heavy);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6AtomicTransferAndSafeLockTest,
	"EnterpriseCounty.Wave6.Life.AtomicTransferSplitMergeAndSafeLock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6AtomicTransferAndSafeLockTest::RunTest(const FString& Parameters)
{
	UCountyInventoryAndCraftingSubsystem* Inv = MakeInventory();

	int64 CoinId = 0;
	FString Err;
	TestTrue(TEXT("Add 10 vintage coins to backpack"), Inv->AddItem(TEXT("player.backpack"), TEXT("item.vintage_coin"), 10, 8000, CoinId, Err));

	// Split and merge.
	int64 SplitId = 0;
	TestTrue(TEXT("Split stack 10 -> 6 + 4"), Inv->SplitStack(TEXT("player.backpack"), CoinId, 4, SplitId, Err));
	TestTrue(TEXT("Merge split stack back"), Inv->MergeStacks(TEXT("player.backpack"), SplitId, CoinId, Err));
	TestEqual(TEXT("Total coins preserved after split/merge"), Inv->GetItemCount(TEXT("player.backpack"), TEXT("item.vintage_coin")), 10);

	// Safe locked transfer rejected.
	const FCountyContainerTransferResult LockedTx = Inv->TransferItemAtomic(TEXT("player.backpack"), CoinId, TEXT("home.safe"), 4);
	TestFalse(TEXT("Transfer into locked safe fails"), LockedTx.bSuccess);
	TestEqual(TEXT("Coins remain untouched after failed atomic transfer"), Inv->GetItemCount(TEXT("player.backpack"), TEXT("item.vintage_coin")), 10);

	TestFalse(TEXT("Wrong PIN fails"), Inv->UnlockContainer(TEXT("home.safe"), TEXT("0000")));
	TestTrue(TEXT("Correct PIN unlocks safe"), Inv->UnlockContainer(TEXT("home.safe"), TEXT("4821")));

	const FCountyContainerTransferResult OkTx = Inv->TransferItemAtomic(TEXT("player.backpack"), CoinId, TEXT("home.safe"), 4);
	TestTrue(TEXT("Transfer into unlocked safe succeeds"), OkTx.bSuccess);
	TestEqual(TEXT("Backpack now holds 6"), Inv->GetItemCount(TEXT("player.backpack"), TEXT("item.vintage_coin")), 6);
	TestEqual(TEXT("Safe now holds 4"), Inv->GetItemCount(TEXT("home.safe"), TEXT("item.vintage_coin")), 4);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6FridgeSpoilageAndReservationTest,
	"EnterpriseCounty.Wave6.Life.FridgeSpoilageAndReservedStock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6FridgeSpoilageAndReservationTest::RunTest(const FString& Parameters)
{
	UCountyInventoryAndCraftingSubsystem* Inv = MakeInventory();

	int64 PackMealId = 0;
	int64 FridgeMealId = 0;
	FString Err;
	TestTrue(TEXT("Add meal to backpack"), Inv->AddItem(TEXT("player.backpack"), TEXT("item.meal"), 2, 5000, PackMealId, Err));
	TestTrue(TEXT("Add meal to fridge"), Inv->AddItem(TEXT("home.fridge"), TEXT("item.meal"), 2, 5000, FridgeMealId, Err));

	// Reserve 1 meal in backpack to verify reserved stock is never silently deleted on expiry.
	TestTrue(TEXT("Reserve 1 meal"), Inv->ReserveItems(TEXT("player.backpack"), TEXT("item.meal"), 1, TEXT("order.test"), Err));

	// Advance 25 simulated hours (meal shelf life = 24h).
	const TArray<FCountyItemSpoilageEvent> Events = Inv->TickSpoilage(90000);
	TestTrue(TEXT("Backpack meal expired"), Events.Num() >= 1);
	TestEqual(TEXT("Fridge meal survived due to 0.25x cold storage"), Inv->GetItemCount(TEXT("home.fridge"), TEXT("item.meal")), 2);
	TestEqual(TEXT("Reserved backpack meal flagged instead of silently deleted"), Inv->GetItemCount(TEXT("player.backpack"), TEXT("item.meal")), 1);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6EquipmentDurabilityAndRepairTest,
	"EnterpriseCounty.Wave6.Life.EquipmentDurabilityAndRepair",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6EquipmentDurabilityAndRepairTest::RunTest(const FString& Parameters)
{
	UCountyInventoryAndCraftingSubsystem* Inv = MakeInventory();

	int64 WrenchId = 0;
	int64 KitId = 0;
	FString Err;
	TestTrue(TEXT("Add damaged wrench"), Inv->AddItem(TEXT("player.backpack"), TEXT("item.wrench_set"), 1, 6000, WrenchId, Err, 4000));
	TestTrue(TEXT("Add repair kit"), Inv->AddItem(TEXT("player.backpack"), TEXT("item.repair_kit"), 1, 5000, KitId, Err));

	const FCountyItemRepairResult Rep = Inv->RepairItemInContainer(TEXT("player.backpack"), WrenchId, true, 10, 500);
	TestTrue(TEXT("Repair succeeded with kit"), Rep.bSuccess);
	TestTrue(TEXT("Durability increased"), Rep.DurabilityAfterBps > Rep.DurabilityBeforeBps);
	TestEqual(TEXT("Repair kit consumed"), Inv->GetItemCount(TEXT("player.backpack"), TEXT("item.repair_kit")), 0);

	TestTrue(TEXT("Equip repaired wrench"), Inv->EquipItemFromContainer(TEXT("player.backpack"), WrenchId, Err));
	TestTrue(TEXT("Damage equipped wrench"), Inv->DamageEquippedDurability(ECountyItemEquipSlot::Tool, 1000));
	FCountyItemInstance Equipped;
	TestTrue(TEXT("Equipped wrench query succeeds"), Inv->GetEquippedItem(ECountyItemEquipSlot::Tool, Equipped));
	TestEqual(TEXT("Durability decremented by 1000"), Equipped.DurabilityBps, Rep.DurabilityAfterBps - 1000);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6CraftingBatchAndCancelRefundTest,
	"EnterpriseCounty.Wave6.Life.CraftingBatchQualityAndCancelRefund",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6CraftingBatchAndCancelRefundTest::RunTest(const FString& Parameters)
{
	UCountyInventoryAndCraftingSubsystem* Inv = MakeInventory();

	int64 OutId = 0;
	FString Err;
	TestTrue(TEXT("Add raw food"), Inv->AddItem(TEXT("business.storage"), TEXT("item.raw_food"), 10, 5000, OutId, Err));
	TestTrue(TEXT("Add chef knife"), Inv->AddItem(TEXT("business.storage"), TEXT("item.chef_knife"), 1, 7000, OutId, Err));

	// Queue batch of 3 meals.
	int64 JobId = 0;
	TestTrue(TEXT("Queue batch of 3 diner meals"), Inv->QueueBatchCraft(TEXT("recipe.kit.meal"), 3, TEXT("business.storage"), TEXT("home.fridge"), 12, 2, 300, JobId, Err));
	TestEqual(TEXT("All 3 raw food units reserved"), Inv->GetItemCount(TEXT("business.storage"), TEXT("item.raw_food"), true), 7);

	// Tick enough time to finish 1 meal (unit duration <= 40s).
	Inv->TickCraftingQueue(42.0f);
	TestEqual(TEXT("1 crafted meal deposited in fridge"), Inv->GetItemCount(TEXT("home.fridge"), TEXT("item.meal")), 1);

	// Cancel remaining 2 units early -> both refunded.
	const FCountyCraftingCancelReceipt Cancel = Inv->CancelCraftJob(JobId);
	TestTrue(TEXT("Cancel job succeeded"), Cancel.bSuccess);
	TestEqual(TEXT("2 remaining units refunded"), Cancel.UnitsRefunded, 2);
	TestEqual(TEXT("Unreserved raw food restored to 9"), Inv->GetItemCount(TEXT("business.storage"), TEXT("item.raw_food"), true), 9);

	// Quality scaling check.
	const int32 LowQ = UCountyInventoryAndCraftingSubsystem::ComputeCraftedQualityBps(1, 1, 0);
	const int32 HighQ = UCountyInventoryAndCraftingSubsystem::ComputeCraftedQualityBps(18, 3, 500);
	TestTrue(TEXT("Higher skill/station/perks yields higher quality"), HighQ > LowQ);

	return true;
}

// =============================================================================
// QoL: GPS, Toasts, Input Hints, Accessibility, Photo Mode & Save Slots
// =============================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6GPSBearingAndAutoClearTest,
	"EnterpriseCounty.Wave6.QoL.GPSBearingETAAutoClearAndFavorites",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6GPSBearingAndAutoClearTest::RunTest(const FString& Parameters)
{
	UCountyQoLDirectorSubsystem* QoL = MakeQoL();

	FCountyWaypoint W;
	W.WaypointId = TEXT("wp.north_test");
	W.Label = FText::FromString(TEXT("North Dock"));
	W.Type = ECountyWaypointType::Mission;
	W.WorldLocation = FVector(0.0, 10000.0, 0.0); // 100m North (+Y)
	W.ArrivalRadiusMeters = 10.0f;
	W.bAutoClearOnArrival = true;

	TestTrue(TEXT("Add north waypoint"), QoL->AddOrUpdateWaypoint(W, true));
	const FCountyWaypointNavReadout Nav = QoL->ComputeActiveNavReadout(FVector::ZeroVector, 90.0f, 10.0f);
	TestTrue(TEXT("Has active waypoint"), Nav.bHasActiveWaypoint);
	TestTrue(TEXT("Distance is ~100m"), FMath::IsNearlyEqual(Nav.DistanceMeters, 100.0f, 0.5f));
	TestEqual(TEXT("Cardinal is North"), Nav.CardinalDirection, FString(TEXT("N")));
	TestTrue(TEXT("ETA at 10 m/s is ~10s"), FMath::IsNearlyEqual(Nav.EtaSeconds, 10.0f, 0.2f));

	// Move inside arrival radius -> auto-clear.
	const TArray<FName> Arrived = QoL->UpdateViewerPositionForArrival(FVector(0.0, 9500.0, 0.0));
	TestEqual(TEXT("Arrived at 1 waypoint"), Arrived.Num(), 1);
	TestEqual(TEXT("Waypoint auto-cleared"), QoL->GetActiveWaypointId(), FName(NAME_None));

	// Pin favorite location.
	TestTrue(TEXT("Pin favorite town hall"), QoL->PinFavoriteAsWaypoint(TEXT("fav.town_hall"), true));
	TestFalse(TEXT("Active waypoint set from favorite"), QoL->GetActiveWaypointId().IsNone());

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6ToastDedupeMuteAndHistoryTest,
	"EnterpriseCounty.Wave6.QoL.ToastPriorityDedupeMuteAndHistory",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6ToastDedupeMuteAndHistoryTest::RunTest(const FString& Parameters)
{
	UCountyQoLDirectorSubsystem* QoL = MakeQoL();

	const int64 T1 = QoL->PushToast(ECountyToastCategory::Money, ECountyToastPriority::Normal, FText::FromString(TEXT("Sale")), FText::FromString(TEXT("+EC 50")), TEXT("dedupe.sale"), 4.0f);
	const int64 T2 = QoL->PushToast(ECountyToastCategory::Money, ECountyToastPriority::Normal, FText::FromString(TEXT("Sale")), FText::FromString(TEXT("+EC 100")), TEXT("dedupe.sale"), 4.0f);
	TestEqual(TEXT("Duplicate toast merged into same ID"), T1, T2);
	TestEqual(TEXT("Repeat count incremented to 2"), QoL->GetActiveToasts()[0].RepeatCount, 2);

	// Priority sorting puts Critical first.
	QoL->PushToast(ECountyToastCategory::Police, ECountyToastPriority::Critical, FText::FromString(TEXT("Alert")), FText::FromString(TEXT("Dispatch")), NAME_None, 8.0f);
	TestEqual(TEXT("Critical toast sorted first"), QoL->GetActiveToasts()[0].Priority, ECountyToastPriority::Critical);

	// Mute suppresses Normal but allows Critical.
	QoL->SetCategoryMuted(ECountyToastCategory::Info, true);
	TestEqual(TEXT("Muted Info normal toast suppressed"), QoL->PushToast(ECountyToastCategory::Info, ECountyToastPriority::Normal, FText::FromString(TEXT("Tip")), FText::FromString(TEXT("Muted"))), int64(0));
	TestTrue(TEXT("Muted Info Critical toast bypasses mute"), QoL->PushToast(ECountyToastCategory::Info, ECountyToastPriority::Critical, FText::FromString(TEXT("Urgent")), FText::FromString(TEXT("Bypass"))) > 0);
	TestTrue(TEXT("History recorded posted toasts"), QoL->GetToastHistory().Num() >= 3);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6InputHintsAndAccessibilityTest,
	"EnterpriseCounty.Wave6.QoL.AccessibilityPresetsAndColorblind",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6InputHintsAndAccessibilityTest::RunTest(const FString& Parameters)
{
	UCountyQoLDirectorSubsystem* QoL = MakeQoL();

	// Input hints context & device switch.
	QoL->SetInputContext(ECountyInputContext::Driving);
	const TArray<FCountyInputHintDescriptor> Hints = QoL->GetActiveHints();
	TestTrue(TEXT("Driving hints populated"), Hints.Num() >= 4);
	TestTrue(TEXT("Driving hints sorted descending by priority"), Hints[0].Priority >= Hints.Last().Priority);

	QoL->SetActiveInputDevice(ECountyInputDevice::Gamepad);
	const FString GpPrompt = QoL->FormatHintPrompt(Hints[0]);
	TestTrue(TEXT("Gamepad prompt contains RT/LT"), GpPrompt.Contains(TEXT("RT/LT")));

	// Accessibility presets & UX-03 clamping.
	QoL->ApplyAccessibilityPreset(ECountyQoLAccessibilityPreset::MotionSensitive);
	TestTrue(TEXT("MotionSensitive disables camera shake"), FMath::IsNearlyZero(QoL->GetAccessibilitySettings().CameraShakeScale));
	TestTrue(TEXT("MotionSensitive keeps head bob at 0"), FMath::IsNearlyZero(QoL->GetAccessibilitySettings().HeadBobScale));

	FCountyQoLAccessibilitySettings Bad;
	Bad.UiScale = 3.0f; // above 1.50 cap
	QoL->SetAccessibilitySettings(Bad);
	TestTrue(TEXT("UI scale clamped to 1.50"), FMath::IsNearlyEqual(QoL->GetAccessibilitySettings().UiScale, 1.50f, 0.001f));

	// Colorblind transform changes pure red under Protanopia.
	const FLinearColor PureRed(1.0f, 0.0f, 0.0f, 1.0f);
	const FLinearColor Transformed = UCountyQoLDirectorSubsystem::SimulateColorblindColor(PureRed, ECountyQoLColorblindMode::Protanopia, 1.0f);
	TestTrue(TEXT("Protanopia shifts pure red R channel"), Transformed.R < 0.7f);

	// WCAG contrast check.
	const float Contrast = UCountyQoLDirectorSubsystem::ComputeContrastRatio(FLinearColor::White, FLinearColor::Black);
	TestTrue(TEXT("Black/White contrast ratio is 21:1"), FMath::IsNearlyEqual(Contrast, 21.0f, 0.1f));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWave6PhotoModeAndSaveSlotsTest,
	"EnterpriseCounty.Wave6.QoL.PhotoModeBoundsAndFilters",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWave6PhotoModeAndSaveSlotsTest::RunTest(const FString& Parameters)
{
	UCountyQoLDirectorSubsystem* QoL = MakeQoL();

	TestEqual(TEXT("8 color grading filters registered"), QoL->GetAllPhotoModeFilters().Num(), 8);

	FCountyPhotoModeState State;
	State.bActive = true;
	State.FocalLengthMm = 500.0f; // over 200 cap
	State.ApertureFStop = 0.5f;   // under 1.4 cap
	State.ExposureEv = 9.0f;      // over +4 cap
	State.RollDegrees = -90.0f;   // under -45 cap
	State.CameraOffsetCm = FVector(5000.0, 0.0, 0.0); // over 1800cm cap
	QoL->UpdatePhotoModeState(State);

	const FCountyPhotoModeState& Clamped = QoL->GetPhotoModeState();
	TestEqual(TEXT("Focal length clamped to 200mm"), Clamped.FocalLengthMm, 200.0f);
	TestEqual(TEXT("Aperture clamped to f/1.4"), Clamped.ApertureFStop, 1.4f);
	TestEqual(TEXT("Exposure clamped to +4 EV"), Clamped.ExposureEv, 4.0f);
	TestEqual(TEXT("Roll clamped to -45 deg"), Clamped.RollDegrees, -45.0f);
	TestTrue(TEXT("Camera offset clamped to max orbit radius"), FMath::IsNearlyEqual(static_cast<float>(Clamped.CameraOffsetCm.Size()), UCountyQoLDirectorSubsystem::MaxPhotoOrbitRadiusCm, 1.0f));
	TestTrue(TEXT("200mm lens produces narrow telephoto FOV"), Clamped.GetHorizontalFovDegrees() < 15.0f);

	QoL->SetPhotoModeFilter(ECountyPhotoModeFilter::Noir, 1.0f);
	TestEqual(TEXT("Noir filter has 0 saturation"), QoL->GetPhotoModeFilterParams(ECountyPhotoModeFilter::Noir).Saturation, 0.0f);

	// Save slot autosave rotation (keep newest 3).
	for (int32 i = 1; i <= 5; ++i)
	{
		FCountyQoLSaveSlotMetadata Meta;
		Meta.SlotId = FString::Printf(TEXT("auto_%d"), i);
		Meta.PlaytimeSeconds = 3600 * i;
		Meta.SavedAtUnixSeconds = 1700000000 + i * 100;
		Meta.WalletBalanceCents = 250000 * i;
		QoL->RegisterAutosaveAndRotate(Meta, 3);
	}
	const TArray<FCountyQoLSaveSlotMetadata> Slots = QoL->GetSortedSaveSlots();
	TestEqual(TEXT("Autosave rotation kept newest 3"), Slots.Num(), 3);
	TestEqual(TEXT("Newest slot is auto_5"), Slots[0].SlotId, FString(TEXT("auto_5")));
	TestEqual(TEXT("Playtime formatter works"), UCountyQoLDirectorSubsystem::FormatPlaytimeHHMMSS(3661), FString(TEXT("01:01:01")));
	TestEqual(TEXT("Currency formatter works"), UCountyQoLDirectorSubsystem::FormatCurrencyEC(12550), FString(TEXT("EC 125.50")));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
