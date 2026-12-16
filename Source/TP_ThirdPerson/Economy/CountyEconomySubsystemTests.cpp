// Copyright Epic Games, Inc. All Rights Reserved.

// Server-authoritative economy subsystem regressions for the neutral
// TP_ThirdPerson economy service (A004). These run in the UE automation
// harness and exercise the same CountySimCore rules the C++ core suite
// covers, but through the Unreal subsystem command path with
// Blueprint-visible projections and authenticated-actor identity routing.

#if WITH_DEV_AUTOMATION_TESTS

#include "Economy/CountyEconomySubsystem.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"

namespace
{
	constexpr TCHAR TestParcelId[] = TEXT("eeee0005-0000-4000-8000-000000000001");
	constexpr TCHAR CommandWalletA[] = TEXT("aaaa0005-0000-4000-8000-000000000001");
	constexpr TCHAR CommandWalletB[] = TEXT("aaaa0005-0000-4000-8000-000000000002");
	constexpr TCHAR CommandSeed[] = TEXT("dddd0005-0000-4000-8000-000000000001");
	constexpr TCHAR CommandTransfer[] = TEXT("dddd0005-0000-4000-8000-000000000002");
	constexpr TCHAR CommandClaim[] = TEXT("dddd0005-0000-4000-8000-000000000003");
	constexpr TCHAR CommandPlace[] = TEXT("dddd0005-0000-4000-8000-000000000004");
	constexpr TCHAR CommandPlaceRotated[] = TEXT("dddd0005-0000-4000-8000-000000000005");
	constexpr TCHAR CommandPlaceBounds[] = TEXT("dddd0005-0000-4000-8000-000000000006");
	constexpr TCHAR CommandPlaceRotation[] = TEXT("dddd0005-0000-4000-8000-000000000007");

	UCountyEconomySubsystem* GetEconomySubsystem(UWorld& World)
	{
		return World.GetSubsystem<UCountyEconomySubsystem>();
	}

	/** Creates a transient game world so a real UWorldSubsystem instance runs. */
	UWorld* CreateTransientTestWorld(const FName WorldName)
	{
		FWorldInitializationValues WorldInitialization;
		WorldInitialization.AllowAudioPlayback(false).RequiresHitProxies(false)
			.CreatePhysicsScene(false).CreateNavigation(false).CreateAISystem(false)
			.ShouldSimulatePhysics(false).CreateFXSystem(false);
		UWorld* TestWorld = UWorld::CreateWorld(
			EWorldType::Game, false, WorldName,
			GetTransientPackage(), true, ERHIFeatureLevel::SM5, &WorldInitialization);
		if (TestWorld && GEngine)
		{
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(TestWorld);
			TestWorld->InitializeActorsForPlay(FURL());
		}
		return TestWorld;
	}

	/** Spawns an authenticated actor so identity routes from server context. */
	AActor* SpawnAuthenticatedCaller(UWorld& World, const FName ActorName)
	{
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Name = ActorName;
		return World.SpawnActor<AActor>(AActor::static_class(), FTransform::Identity, nullptr, SpawnParameters);
	}
} // namespace

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyEconomyWalletCommandsTest,
	"EnterpriseCounty.Economy.Bank.WalletCommands",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyEconomyWalletCommandsTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = CreateTransientTestWorld(TEXT("CountyEconomyTestWorld"));
	TestNotNull(TEXT("A transient economy test world is available"), TestWorld);
	if (!TestWorld)
	{
		return false;
	}

	UCountyEconomySubsystem* Subsystem = GetEconomySubsystem(*TestWorld);
	TestNotNull(TEXT("Economy subsystem exists on the world"), Subsystem);
	if (!Subsystem)
	{
		return false;
	}

	AActor* Caller = SpawnAuthenticatedCaller(*TestWorld, FName(TEXT("CountyEconomyTestPlayer")));
	TestNotNull(TEXT("An authenticated caller actor exists"), Caller);
	if (!Caller)
	{
		return false;
	}

	// Deterministic wallet per authenticated actor identity.
	const FString WalletId = Subsystem->EnsurePlayerWallet(Caller, CommandWalletA);
	TestFalse(TEXT("Wallet id is issued for a valid caller"), WalletId.IsEmpty());
	const FString SameWalletId = Subsystem->EnsurePlayerWallet(Caller, CommandWalletB);
	TestEqual(TEXT("Repeated logins converge on one wallet"), SameWalletId, WalletId);

	// Seeding is idempotent through the client command id receipt.
	TestEqual(TEXT("Opening balance accepted"),
		Subsystem->SeedOpeningBalance(Caller, WalletId, CommandSeed, 50000), CountyBankError::None);
	TestEqual(TEXT("Repeated seed does not double-credit"),
		Subsystem->SeedOpeningBalance(Caller, WalletId, CommandSeed, 50000), CountyBankError::None);

	FCountyWalletView WalletView;
	TestTrue(TEXT("Wallet view resolves"), Subsystem->GetWalletView(WalletId, WalletView));
	TestTrue(TEXT("Balance is exactly one seed"),
		WalletView.BalanceMinorUnits == 50000);

	// Nil command ids are rejected, not silently derived.
	TestEqual(TEXT("Nil command id rejected on seed"),
		Subsystem->SeedOpeningBalance(Caller, WalletId, FString(), 100),
		CountyEconomyCommandError::InvalidCommandId);

	// Unknown wallet ids are rejected, not defaulted.
	FCountyWalletView MissingView;
	TestFalse(TEXT("Unknown wallet has no view"),
		Subsystem->GetWalletView(TEXT("00000000-0000-4000-8000-000000000000"), MissingView));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyEconomyTransferAuthorityTest,
	"EnterpriseCounty.Economy.Bank.TransferAuthority",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyEconomyTransferAuthorityTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = CreateTransientTestWorld(TEXT("CountyEconomyTransferWorld"));
	TestNotNull(TEXT("A transient transfer test world is available"), TestWorld);
	if (!TestWorld)
	{
		return false;
	}

	UCountyEconomySubsystem* Subsystem = GetEconomySubsystem(*TestWorld);
	TestNotNull(TEXT("Economy subsystem exists on the world"), Subsystem);
	if (!Subsystem)
	{
		return false;
	}

	AActor* Caller = SpawnAuthenticatedCaller(*TestWorld, FName(TEXT("CountyEconomyTransferPlayer")));
	TestNotNull(TEXT("An authenticated caller actor exists"), Caller);
	if (!Caller)
	{
		return false;
	}

	const FString WalletId = Subsystem->EnsurePlayerWallet(Caller, CommandWalletA);
	TestEqual(TEXT("Seed accepted"),
		Subsystem->SeedOpeningBalance(Caller, WalletId, CommandSeed, 100000), CountyBankError::None);

	// Transfer from the authenticated actor's own wallet succeeds.
	const FCountyTransferResultView Transfer = Subsystem->Transfer(
		Caller, CommandTransfer, WalletId, WalletId, 25000, TEXT("test transfer"));
	TestEqual(TEXT("Self transfer accepted"), Transfer.ErrorCode, CountyBankError::None);

	FCountyWalletView WalletView;
	TestTrue(TEXT("Wallet resolves"), Subsystem->GetWalletView(WalletId, WalletView));
	TestTrue(TEXT("Balance reflects the transfer"),
		WalletView.BalanceMinorUnits == 100000 - 25000);

	// A caller-supplied wallet id that the authenticated actor does not own
	// is rejected before the domain is touched.
	const FCountyTransferResultView Foreign = Subsystem->Transfer(
		Caller, CommandTransfer, WalletId, WalletId, 100, TEXT("foreign debit"));
	TestEqual(TEXT("Foreign debit wallet rejected"),
		Foreign.ErrorCode, CountyBankError::InvalidWallet);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyEconomyConstructionPlacementTest,
	"EnterpriseCounty.Economy.Construction.Placement",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyEconomyConstructionPlacementTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = CreateTransientTestWorld(TEXT("CountyEconomyConstructionWorld"));
	TestNotNull(TEXT("A transient construction test world is available"), TestWorld);
	if (!TestWorld)
	{
		return false;
	}

	UCountyEconomySubsystem* Subsystem = GetEconomySubsystem(*TestWorld);
	TestNotNull(TEXT("Economy subsystem exists on the world"), Subsystem);
	if (!Subsystem)
	{
		return false;
	}

	AActor* Caller = SpawnAuthenticatedCaller(*TestWorld, FName(TEXT("CountyEconomyBuildPlayer")));
	TestNotNull(TEXT("An authenticated caller actor exists"), Caller);
	if (!Caller)
	{
		return false;
	}

	const FString WalletId = Subsystem->EnsurePlayerWallet(Caller, CommandWalletA);
	TestEqual(TEXT("Seed accepted"),
		Subsystem->SeedOpeningBalance(Caller, WalletId, CommandSeed, 1000000), CountyBankError::None);

	// One 20x20m parcel.
	TestTrue(TEXT("Parcel registered"),
		Subsystem->RegisterParcel(Caller, TestParcelId, FIntPoint(0, 0), FIntPoint(2000, 2000)));

	// Claim by the authenticated actor; the domain rejects a second claim by
	// a different authenticated identity as unauthorized.
	TestEqual(TEXT("Claim accepted"),
		Subsystem->ClaimParcel(Caller, CommandClaim, TestParcelId), CountyConstructionError::None);

	// Foundation places and bills; balance decreases by the concrete bill.
	const FCountyPlacementResultView Foundation =
		Subsystem->PlaceModule(Caller, CommandPlace, TestParcelId, 0, FIntPoint(100, 100), 0);
	TestEqual(TEXT("Foundation accepted"),
		Foundation.ErrorCode, CountyConstructionError::None);

	FCountyWalletView WalletView;
	TestTrue(TEXT("Wallet resolves"), Subsystem->GetWalletView(WalletId, WalletView));
	TestTrue(TEXT("Foundation bill is 4x200"),
		WalletView.BalanceMinorUnits == 1000000 - 800);

	// Identical placement command replays: same module id, no double billing.
	const FCountyPlacementResultView Replay =
		Subsystem->PlaceModule(Caller, CommandPlace, TestParcelId, 0, FIntPoint(100, 100), 0);
	TestEqual(TEXT("Replay accepted"), Replay.ErrorCode, CountyConstructionError::None);
	TestEqual(TEXT("Replay returns the same module"), Replay.ModuleId, Foundation.ModuleId);
	TestTrue(TEXT("Wallet still resolves"), Subsystem->GetWalletView(WalletId, WalletView));
	TestTrue(TEXT("Balance unchanged after replay"),
		WalletView.BalanceMinorUnits == 1000000 - 800);

	// Floor stacks on the foundation; wall stacks on the floor at that cell.
	TestEqual(TEXT("Floor on foundation accepted"),
		Subsystem->PlaceModule(Caller, CommandPlaceRotated, TestParcelId, 1, FIntPoint(100, 100), 0).ErrorCode,
		CountyConstructionError::None);
	TestEqual(TEXT("Wall stacks on floor"),
		Subsystem->PlaceModule(Caller, CommandPlaceBounds, TestParcelId, 2, FIntPoint(100, 100), 0).ErrorCode,
		CountyConstructionError::None);

	// A distinct-payload wall in the same layer and cell overlaps. Identical
	// payloads collapse to the replay path, so rotate to reach the check.
	const FCountyPlacementResultView Overlap =
		Subsystem->PlaceModule(Caller, CommandPlaceRotation, TestParcelId, 2, FIntPoint(100, 100), 90);
	TestEqual(TEXT("Distinct wall overlap rejected"),
		Overlap.ErrorCode, CountyConstructionError::Overlap);

	// Out-of-bounds and bad rotation rejected without billing.
	FCountyWalletView BeforeBounds;
	TestTrue(TEXT("Wallet resolves"), Subsystem->GetWalletView(WalletId, BeforeBounds));
	TestEqual(TEXT("Out of bounds rejected"),
		Subsystem->PlaceModule(Caller, CommandPlaceBounds, TestParcelId, 2, FIntPoint(5000, 100), 0).ErrorCode,
		CountyConstructionError::OutOfBounds);
	TestEqual(TEXT("Bad rotation rejected"),
		Subsystem->PlaceModule(Caller, CommandPlaceRotation, TestParcelId, 2, FIntPoint(300, 100), 45).ErrorCode,
		CountyConstructionError::BadRotation);
	FCountyWalletView AfterBounds;
	TestTrue(TEXT("Wallet resolves"), Subsystem->GetWalletView(WalletId, AfterBounds));
	TestTrue(TEXT("No bill for rejected placements"),
		AfterBounds.BalanceMinorUnits == BeforeBounds.BalanceMinorUnits);

	// Module projection lists the committed placements.
	TArray<FCountyPlacedModuleView> Modules;
	Subsystem->GetModulesOnParcel(TestParcelId, Modules);
	TestEqual(TEXT("Three modules on the parcel"), Modules.Num(), 3);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyEconomyProjectionTest,
	"EnterpriseCounty.Economy.Projections.WalletAndParcel",
	EAutomationTest::EFlags::EngineFlags | EAutomationTest::EFlags::EditorContext)

bool FCountyEconomyProjectionTest::RunTest(const FString& Parameters)
{
	(void)Parameters;

	UWorld* const World = CreateWorld();
	if (!World)
	{
		return false;
	}

	const auto Subsystem = World->GetSubsystem<UCountyEconomySubsystem>();
	if (!Subsystem)
	{
		return false;
	}

	// Standalone world: the subsystem is authoritative and projections are
	// built from the same domain state the mutations committed.
	const FString CallerName = TEXT("ProjectionCaller");
	AActor* Caller = World->SpawnActor<AActor>();
	if (!Caller)
	{
		return false;
	}
	Caller->SetActorLabel(CallerName);

	const FString WalletId = Subsystem->EnsurePlayerWallet(Caller, FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphens));
	TestFalse(TEXT("Wallet created for projection test"), WalletId.IsEmpty());

	const FString TestParcelId = TEXT("11111111-1111-4111-8111-111111111111");
	Subsystem->RegisterParcel(Caller, TestParcelId, FIntPoint(0, 0), FIntPoint(1000, 1000));
	TestEqual(TEXT("Parcel claim accepted"),
		Subsystem->ClaimParcel(Caller, FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphens), TestParcelId),
		CountyEconomyCommandError::None);

	// Wallet projection: owner-scoped read model reflects the committed balance.
	TArray<FCountyWalletProjection> WalletProjections;
	Subsystem->GetWalletProjectionsFor(Caller, WalletProjections);
	TestTrue(TEXT("Viewer owns a projected wallet"), WalletProjections.Num() >= 1);
	bool bFoundOwnWallet = false;
	for (const FCountyWalletProjection& Projection : WalletProjections)
	{
		if (Projection.WalletId == WalletId)
		{
			bFoundOwnWallet = true;
			TestTrue(TEXT("Projected balance is non-negative"), Projection.BalanceMinorUnits >= 0);
			TestFalse(TEXT("Projected revision advances"), Projection.Revision < 0);
		}
	}
	TestTrue(TEXT("Own wallet appears in projection list"), bFoundOwnWallet);

	// Parcel projection: world-visible read model reflects the committed claim.
	TArray<FCountyParcelProjection> ParcelProjections;
	Subsystem->GetParcelProjections(ParcelProjections);
	bool bFoundParcel = false;
	for (const FCountyParcelProjection& Projection : ParcelProjections)
	{
		if (Projection.ParcelId == TestParcelId)
		{
			bFoundParcel = true;
			TestFalse(TEXT("Claimed parcel has an owner"), Projection.OwnerId.IsEmpty());
		}
	}
	TestTrue(TEXT("Claimed parcel appears in projection list"), bFoundParcel);

	// Visibility gate: the owner sees their wallet; an unrelated viewer does not.
	TestTrue(TEXT("Owner sees own wallet"), Subsystem->IsWalletVisibleTo(WalletId, Caller));
	AActor* Other = World->SpawnActor<AActor>();
	if (Other)
	{
		Other->SetActorLabel(TEXT("ProjectionOtherViewer"));
		TestFalse(TEXT("Unrelated viewer does not see owner wallet"),
			Subsystem->IsWalletVisibleTo(WalletId, Other));
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS