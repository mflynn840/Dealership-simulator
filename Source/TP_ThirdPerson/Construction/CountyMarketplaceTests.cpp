// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Construction/CountyConstructionSubsystem.h"
#include "Construction/CountyWorldSaveGame.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/WorldInitializationValues.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

namespace
{
	struct FMarketplaceTestWorld
	{
		explicit FMarketplaceTestWorld(const FName WorldName)
		{
			FWorldInitializationValues Values;
			Values.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
				.CreateNavigation(false).CreateAISystem(false).CreateFXSystem(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, WorldName, GetTransientPackage(), true,
				ERHIFeatureLevel::SM5, &Values);
			if (World && GEngine)
			{
				GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
				World->InitializeActorsForPlay(FURL());
				World->GetWorldSettings()->NotifyBeginPlay();
				Controller = World->SpawnActor<APlayerController>();
				APawn* Pawn = World->SpawnActor<APawn>();
				if (Controller && Pawn)
				{
					Controller->SetAsLocalPlayerController();
					Controller->Possess(Pawn);
				}
			}
		}

		~FMarketplaceTestWorld()
		{
			if (World && GEngine)
			{
				World->EndPlay(EEndPlayReason::Quit);
				World->DestroyWorld(false);
				GEngine->DestroyWorldContext(World);
			}
		}

		UWorld* World = nullptr;
		APlayerController* Controller = nullptr;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCountyMarketplaceCheckoutTest, "EnterpriseCounty.Marketplace.CheckoutAndFulfillment",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyMarketplaceCheckoutTest::RunTest(const FString& Parameters)
{
	FMarketplaceTestWorld Fixture(TEXT("CountyMarketplaceCheckoutWorld"));
	UCountyConstructionSubsystem* County = Fixture.World ? Fixture.World->GetSubsystem<UCountyConstructionSubsystem>() : nullptr;
	if (!TestNotNull(TEXT("Construction owner"), County) ||
		!TestNotNull(TEXT("Owning player"), Fixture.Controller))
	{
		return false;
	}

	FCountyMarketplaceRequest PlotRequest;
	PlotRequest.Kind = ECountyMarketplaceListingKind::DevelopmentPlot;
	PlotRequest.ListingId = TEXT("Plot_MainStreetShop");
	PlotRequest.BusinessType = ECountyBusinessType::RetailStore;
	const FCountyMarketplaceQuote PlotQuote = County->QuoteMarketplacePurchase(Fixture.Controller, PlotRequest);
	TestTrue(TEXT("Available parcel receives a real quote"), PlotQuote.bAvailable);
	TestFalse(TEXT("A request without an authority controller is rejected"), County->QuoteMarketplacePurchase(nullptr, PlotRequest).bAvailable);
	const int64 OpeningBalance = County->GetPlayerBalanceCents();
	const FGuid PlotCheckout = FGuid::NewGuid();
	TestFalse(TEXT("Stale price rejects checkout"), County->CheckoutMarketplacePurchase(
		Fixture.Controller, PlotRequest, PlotQuote.TotalCents + 1, PlotCheckout).bCommitted);
	TestEqual(TEXT("Rejected checkout leaves funds unchanged"), County->GetPlayerBalanceCents(), OpeningBalance);
	TestTrue(TEXT("Confirmed development purchase"), County->CheckoutMarketplacePurchase(
		Fixture.Controller, PlotRequest, PlotQuote.TotalCents, PlotCheckout).bCommitted);
	const FCountyPlotState* Plot = County->FindPlotById(PlotRequest.ListingId);
	if (!TestNotNull(TEXT("Purchased parcel"), Plot))
	{
		return false;
	}
	TestTrue(TEXT("Deed and business use the existing world state"), Plot->bOwned && Plot->Business.BusinessType == ECountyBusinessType::RetailStore);
	TestTrue(TEXT("Retry sees the original confirmation"), County->CheckoutMarketplacePurchase(
		Fixture.Controller, PlotRequest, PlotQuote.TotalCents, PlotCheckout).bReplayed);
	TestEqual(TEXT("Replay does not debit another deed"), County->GetPlayerBalanceCents(), OpeningBalance - PlotQuote.TotalCents);

	FCountyMarketplaceRequest Materials;
	Materials.ListingId = TEXT("item.lumber");
	Materials.Quantity = 3;
	Materials.DestinationPlotId = PlotRequest.ListingId;
	const FCountyMarketplaceQuote MaterialQuote = County->QuoteMarketplacePurchase(Fixture.Controller, Materials);
	TestTrue(TEXT("Owned plot accepts material delivery"), MaterialQuote.bAvailable);
	const int32 OpeningLumber = Plot->MaterialStock.Lumber;
	const FGuid MaterialCheckout = FGuid::NewGuid();
	TestTrue(TEXT("Purchased material creates an existing delivery order"), County->CheckoutMarketplacePurchase(
		Fixture.Controller, Materials, MaterialQuote.TotalCents, MaterialCheckout).bCommitted);
	const auto* Order = County->GetMarketplaceOrderHistory().Find(MaterialCheckout);
	if (!TestNotNull(TEXT("Durable checkout confirmation"), Order))
	{
		return false;
	}
	const FString DeliveryId = Order->DeliveryOrderId;
	TestFalse(TEXT("Receipt records the linked BuildMart order"), DeliveryId.IsEmpty());
	TestEqual(TEXT("Materials do not arrive before dispatch completes"), Plot->MaterialStock.Lumber, OpeningLumber);
	TestEqual(TEXT("Plot order does not duplicate personal inventory"), County->GetOwnedCatalogInventory().FindRef(Materials.ListingId), 0);
	County->CompleteDeliveryOrder(DeliveryId);
	County->CompleteDeliveryOrder(DeliveryId);
	TestEqual(TEXT("Delivery credits supplies exactly once"), Plot->MaterialStock.Lumber, OpeningLumber + Materials.Quantity);
	FCountyMarketplaceRequest ConflictingRequest = Materials;
	++ConflictingRequest.Quantity;
	TestFalse(TEXT("Same command cannot be reused for a different order"), County->CheckoutMarketplacePurchase(
		Fixture.Controller, ConflictingRequest, MaterialQuote.TotalCents, MaterialCheckout).bCommitted);

	UCountyWorldSaveGame* Save = NewObject<UCountyWorldSaveGame>();
	TArray<uint8> SaveBytes;
	if (!TestTrue(TEXT("Capture and serialize authority checkpoint"),
		County->CaptureCountyWorld(*Save) && UGameplayStatics::SaveGameToMemory(Save, SaveBytes)))
	{
		return false;
	}
	UCountyWorldSaveGame* Reload = Cast<UCountyWorldSaveGame>(UGameplayStatics::LoadGameFromMemory(SaveBytes));
	FMarketplaceTestWorld RestoredFixture(TEXT("CountyMarketplaceRestoredWorld"));
	UCountyConstructionSubsystem* Restored = RestoredFixture.World
		? RestoredFixture.World->GetSubsystem<UCountyConstructionSubsystem>() : nullptr;
	if (!TestTrue(TEXT("Restore checkout into a fresh world"), Reload && Restored && Restored->RestoreCountyWorld(*Reload)))
	{
		return false;
	}
	const FCountyMarketplaceReceipt Replay = Restored->CheckoutMarketplacePurchase(
		RestoredFixture.Controller, Materials, MaterialQuote.TotalCents, MaterialCheckout);
	TestTrue(TEXT("Same command is recognized after world reconstruction"), Replay.bCommitted && Replay.bReplayed);
	TestEqual(TEXT("Checkpoint replay does not charge again"), Restored->GetPlayerBalanceCents(), County->GetPlayerBalanceCents());
	return true;
}

#endif
