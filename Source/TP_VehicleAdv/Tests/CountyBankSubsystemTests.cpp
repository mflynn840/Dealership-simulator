// Copyright Epic Games, Inc. All Rights Reserved.

// Server-authoritative bank and construction subsystem regressions. These
// run in the UE automation harness and exercise the same CountySimCore rules
// the C++ core suite covers, but through the Unreal subsystem command path
// with Blueprint-visible projections.

#if WITH_DEV_AUTOMATION_TESTS

#include "Economy/CountyBankSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"

namespace
{
	constexpr TCHAR TestPlayerId[] = TEXT("bbbb0005-0000-4000-8000-000000000001");
	constexpr TCHAR TestStrangerId[] = TEXT("bbbb0005-0000-4000-8000-000000000002");
	constexpr TCHAR TestParcelId[] = TEXT("eeee0005-0000-4000-8000-000000000001");

	UCountyBankSubsystem* GetBankSubsystem(UWorld& World)
	{
		return World.GetSubsystem<UCountyBankSubsystem>();
	}

	/** Creates a transient game world so a real UWorldSubsystem instance runs. */
	UWorld* CreateTransientTestWorld(const FName WorldName)
	{
		FWorldInitializationValues WorldInitialization;
		WorldInitialization.AllowAudioPlayback(false).RequiresHitProxies(false)
			.CreatePhysicsScene(false).CreateNavigation(false).CreateAISystem(false)
			.ShouldSimulatePhysics(false).CreateFXSystem(false);
		const ERHIFeatureLevel::Type ActiveFeatureLevel =
			(GEngine && GEngine->GetWorldContexts().Num() > 0 && GEngine->GetWorldContexts()[0].World())
			? GEngine->GetWorldContexts()[0].World()->GetFeatureLevel()
			: ERHIFeatureLevel::SM5;
		UWorld* TestWorld = UWorld::CreateWorld(
			EWorldType::Game, false, WorldName,
			GetTransientPackage(), true, ActiveFeatureLevel, &WorldInitialization);
		if (TestWorld && GEngine)
		{
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(TestWorld);
			TestWorld->InitializeActorsForPlay(FURL());
		}
		return TestWorld;
	}
} // namespace

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyBankWalletCommandsTest,
	"EnterpriseCounty.Economy.Bank.WalletCommands",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyBankWalletCommandsTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = CreateTransientTestWorld(TEXT("CountyBankTestWorld"));
	TestNotNull(TEXT("A transient bank test world is available"), TestWorld);
	if (!TestWorld)
	{
		return false;
	}

	UCountyBankSubsystem* Subsystem = GetBankSubsystem(*TestWorld);
	TestNotNull(TEXT("Bank subsystem exists on the world"), Subsystem);
	if (!Subsystem)
	{
		return false;
	}

	// Deterministic wallet per player id.
	const FString WalletId = Subsystem->EnsurePlayerWallet(TestPlayerId);
	TestFalse(TEXT("Wallet id is issued for a valid player"), WalletId.IsEmpty());
	const FString SameWalletId = Subsystem->EnsurePlayerWallet(TestPlayerId);
	TestEqual(TEXT("Repeated logins converge on one wallet"), SameWalletId, WalletId);

	// Seeding is idempotent through the derived opening command id.
	TestEqual(TEXT("Opening balance accepted"),
		Subsystem->SeedOpeningBalance(WalletId, 50000), CountyBankError::None);
	TestEqual(TEXT("Repeated seed does not double-credit"),
		Subsystem->SeedOpeningBalance(WalletId, 50000), CountyBankError::None);

	FCountyWalletView WalletView;
	TestTrue(TEXT("Wallet view resolves"), Subsystem->GetWalletView(WalletId, WalletView));
	TestTrue(TEXT("Balance is exactly one seed"),
		WalletView.BalanceMinorUnits == 50000);

	// Unknown wallet ids are rejected, not defaulted.
	FCountyWalletView MissingView;
	TestFalse(TEXT("Unknown wallet has no view"),
		Subsystem->GetWalletView(TEXT("00000000-0000-4000-8000-000000000000"), MissingView));

	TestWorld->EndPlay(EEndPlayReason::Quit);
	TestWorld->DestroyWorld(false);
	if (GEngine)
	{
		GEngine->DestroyWorldContext(TestWorld);
	}
	TestWorld->RemoveFromRoot();

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyConstructionPlacementTest,
	"EnterpriseCounty.Economy.Construction.Placement",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyConstructionPlacementTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = CreateTransientTestWorld(TEXT("CountyConstructionTestWorld"));
	TestNotNull(TEXT("A transient construction test world is available"), TestWorld);
	if (!TestWorld)
	{
		return false;
	}

	UCountyBankSubsystem* Subsystem = GetBankSubsystem(*TestWorld);
	TestNotNull(TEXT("Bank subsystem exists on the world"), Subsystem);
	if (!Subsystem)
	{
		return false;
	}

	const FString WalletId = Subsystem->EnsurePlayerWallet(TestPlayerId);
	TestEqual(TEXT("Seed accepted"),
		Subsystem->SeedOpeningBalance(WalletId, 1000000), CountyBankError::None);

	// One 20x20m parcel.
	TestTrue(TEXT("Parcel registered"),
		Subsystem->RegisterParcel(TestParcelId, FIntPoint(0, 0), FIntPoint(2000, 2000)));

	// Claim by the player; a second claim by a stranger is unauthorized.
	TestEqual(TEXT("Claim accepted"),
		Subsystem->ClaimParcel(TestParcelId, TestPlayerId), CountyConstructionError::None);
	TestEqual(TEXT("Stranger claim denied"),
		Subsystem->ClaimParcel(TestParcelId, TestStrangerId),
		CountyConstructionError::Unauthorized);

	// Foundation places and bills; balance decreases by the concrete bill.
	const FCountyPlacementResultView Foundation =
		Subsystem->PlaceModule(TestParcelId, 0, FIntPoint(100, 100), 0, TestPlayerId);
	TestEqual(TEXT("Foundation accepted"),
		Foundation.ErrorCode, CountyConstructionError::None);

	FCountyWalletView WalletView;
	TestTrue(TEXT("Wallet resolves"), Subsystem->GetWalletView(WalletId, WalletView));
	TestTrue(TEXT("Foundation bill is 4x200"),
		WalletView.BalanceMinorUnits == 1000000 - 800);

	// Identical placement replays: same module id, no double billing.
	const FCountyPlacementResultView Replay =
		Subsystem->PlaceModule(TestParcelId, 0, FIntPoint(100, 100), 0, TestPlayerId);
	TestEqual(TEXT("Replay accepted"), Replay.ErrorCode, CountyConstructionError::None);
	TestEqual(TEXT("Replay returns the same module"), Replay.ModuleId, Foundation.ModuleId);
	TestTrue(TEXT("Wallet still resolves"), Subsystem->GetWalletView(WalletId, WalletView));
	TestTrue(TEXT("Balance unchanged after replay"),
		WalletView.BalanceMinorUnits == 1000000 - 800);

	// Floor stacks on the foundation; wall stacks on the floor at that cell.
	TestEqual(TEXT("Floor on foundation accepted"),
		Subsystem->PlaceModule(TestParcelId, 1, FIntPoint(100, 100), 0, TestPlayerId).ErrorCode,
		CountyConstructionError::None);
	TestEqual(TEXT("Wall stacks on floor"),
		Subsystem->PlaceModule(TestParcelId, 2, FIntPoint(100, 100), 0, TestPlayerId).ErrorCode,
		CountyConstructionError::None);

	// A distinct-payload wall in the same layer and cell overlaps. Identical
	// payloads collapse to the replay path, so rotate to reach the check.
	const FCountyPlacementResultView Overlap =
		Subsystem->PlaceModule(TestParcelId, 2, FIntPoint(100, 100), 90, TestPlayerId);
	TestEqual(TEXT("Distinct wall overlap rejected"),
		Overlap.ErrorCode, CountyConstructionError::Overlap);

	// Out-of-bounds and bad rotation rejected without billing.
	FCountyWalletView BeforeBounds;
	TestTrue(TEXT("Wallet resolves"), Subsystem->GetWalletView(WalletId, BeforeBounds));
	TestEqual(TEXT("Out of bounds rejected"),
		Subsystem->PlaceModule(TestParcelId, 2, FIntPoint(5000, 100), 0, TestPlayerId).ErrorCode,
		CountyConstructionError::OutOfBounds);
	TestEqual(TEXT("Bad rotation rejected"),
		Subsystem->PlaceModule(TestParcelId, 2, FIntPoint(300, 100), 45, TestPlayerId).ErrorCode,
		CountyConstructionError::BadRotation);
	FCountyWalletView AfterBounds;
	TestTrue(TEXT("Wallet resolves"), Subsystem->GetWalletView(WalletId, AfterBounds));
	TestTrue(TEXT("No bill for rejected placements"),
		AfterBounds.BalanceMinorUnits == BeforeBounds.BalanceMinorUnits);

	// Module projection lists the committed placements.
	TArray<FCountyPlacedModuleView> Modules;
	Subsystem->GetModulesOnParcel(TestParcelId, Modules);
	TestEqual(TEXT("Three modules on the parcel"), Modules.Num(), 3);

	TestWorld->EndPlay(EEndPlayReason::Quit);
	TestWorld->DestroyWorld(false);
	if (GEngine)
	{
		GEngine->DestroyWorldContext(TestWorld);
	}
	TestWorld->RemoveFromRoot();

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
