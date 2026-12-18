// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyConstructionSubsystem.h"

#include "Algo/Count.h"
#include "Combat/CountyHealthComponent.h"
#include "Construction/CountyBuildActors.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace
{
	constexpr int32 MaxMaterialsPerDelivery = 2000;
	constexpr int32 MaxMachinesPerDelivery = 128;

	TOptional<ECountyMaterialType> FindDeliveryMaterial(const FString& ItemId)
	{
		if (ItemId == TEXT("item.concrete")) return ECountyMaterialType::Concrete;
		if (ItemId == TEXT("item.lumber")) return ECountyMaterialType::Lumber;
		if (ItemId == TEXT("item.steel")) return ECountyMaterialType::Steel;
		if (ItemId == TEXT("item.fasteners")) return ECountyMaterialType::Fasteners;
		if (ItemId == TEXT("item.glass")) return ECountyMaterialType::Glass;
		return {};
	}
}

bool UCountyConstructionSubsystem::IsMarketplaceDeliveryMaterial(const FString& ItemId)
{
	return FindDeliveryMaterial(ItemId).IsSet();
}

bool UCountyConstructionSubsystem::CanUseMarketplace(const APlayerController* Requester) const
{
	if (!GetWorld() || !Requester || !Requester->HasAuthority() || !Requester->IsLocalController()
		|| Requester->GetWorld() != GetWorld() || !IsValid(Requester->GetPawn()))
	{
		return false;
	}

	const UCountyHealthComponent* Health = Requester->GetPawn()->FindComponentByClass<UCountyHealthComponent>();
	return !Health || !Health->IsDead();
}

bool UCountyConstructionSubsystem::ValidateCatalogStockPurchase(const FCountyCatalogItemSpec& Item, const int32 Quantity, FString& OutError) const
{
	if (Quantity <= 0 || Item.StackLimit <= 0 || Quantity > Item.StackLimit)
	{
		OutError = TEXT("Choose a quantity within the product’s order limit.");
		return false;
	}
	if (Item.UnitPriceCents <= 0 || Item.UnitPriceCents > MAX_int64 / Quantity)
	{
		OutError = TEXT("The current price is unavailable.");
		return false;
	}
	if (PlayerCatalogStock.FindRef(Item.ItemId) > MAX_int32 - Quantity)
	{
		OutError = TEXT("There is no room for this quantity in inventory.");
		return false;
	}
	return true;
}

bool UCountyConstructionSubsystem::ValidateBuildMartOrder(const FString& PlotId, const FCountyMaterialCost& Materials,
	const TArray<ECountyMachineKind>& Machines, int64& OutTotal, FString& OutError) const
{
	OutTotal = 0;
	const FCountyPlotState* Plot = FindPlotById(PlotId);
	if (!Plot || !Plot->bOwned)
	{
		OutError = TEXT("Choose an owned plot for this delivery.");
		return false;
	}
	if (Machines.Num() > MaxMachinesPerDelivery)
	{
		OutError = TEXT("This order has too many machines for one delivery.");
		return false;
	}

	for (int32 Index = 0; Index < static_cast<int32>(ECountyMaterialType::Count); ++Index)
	{
		const ECountyMaterialType Material = static_cast<ECountyMaterialType>(Index);
		const int32 Quantity = Materials.GetByType(Material);
		if (Quantity < 0 || Quantity > MaxMaterialsPerDelivery)
		{
			OutError = TEXT("This order contains an invalid material quantity.");
			return false;
		}

		int64 FinalQuantity = static_cast<int64>(Plot->MaterialStock.GetByType(Material)) + Quantity;
		for (const FCountyDeliveryOrder& Order : Orders)
		{
			if (!Order.bCompleted && Order.PlotId == PlotId)
			{
				FinalQuantity += Order.Materials.GetByType(Material);
			}
		}
		if (FinalQuantity > MAX_int32)
		{
			OutError = TEXT("The destination has no room for this material.");
			return false;
		}
		OutTotal += static_cast<int64>(Quantity) * GetMaterialUnitPriceCents(Material);
	}

	TMap<ECountyMachineKind, int64> OrderedMachines;
	for (const ECountyMachineKind Machine : Machines)
	{
		if (static_cast<uint8>(Machine) > static_cast<uint8>(ECountyMachineKind::WarehouseRack))
		{
			OutError = TEXT("This order contains an unavailable machine.");
			return false;
		}
		if (Machine == ECountyMachineKind::SynthesisStation && !WorldPolicy.bAllowRestrictedLab)
		{
			OutError = TEXT("This machine is unavailable under the current world rules.");
			return false;
		}
		++OrderedMachines.FindOrAdd(Machine);
		OutTotal += ACountyPlacedMachine::GetMachinePriceCents(Machine);
	}
	for (auto& [Machine, Quantity] : OrderedMachines)
	{
		Quantity += Plot->MachineStock.FindRef(Machine);
		for (const FCountyDeliveryOrder& Order : Orders)
		{
			if (!Order.bCompleted && Order.PlotId == PlotId)
			{
				Quantity += Algo::Count(Order.OrderedMachines, Machine);
			}
		}
		if (Quantity > MAX_int32)
		{
			OutError = TEXT("The destination has no room for this equipment.");
			return false;
		}
	}
	if (OutTotal == 0)
	{
		OutError = TEXT("Add supplies or equipment before checkout.");
		return false;
	}
	return true;
}

FCountyMarketplaceQuote UCountyConstructionSubsystem::QuoteMarketplacePurchase(
	const APlayerController* Requester, const FCountyMarketplaceRequest& Request) const
{
	FCountyMarketplaceQuote Quote;
	Quote.Quantity = Request.Quantity;
	if (!CanUseMarketplace(Requester))
	{
		Quote.Error = TEXT("Only the active local world owner can place this order.");
		return Quote;
	}
	if (Request.Quantity <= 0 || Request.ListingId.IsEmpty())
	{
		Quote.Error = TEXT("Choose an available listing and quantity.");
		return Quote;
	}

	switch (Request.Kind)
	{
	case ECountyMarketplaceListingKind::DevelopmentPlot:
	{
		const FCountyPlotState* Plot = FindPlotById(Request.ListingId);
		if (!Plot || Plot->bOwned || Request.Quantity != 1 || !Request.DestinationPlotId.IsEmpty())
		{
			Quote.Error = TEXT("This development lot is no longer available.");
			return Quote;
		}
		if (Request.BusinessType >= ECountyBusinessType::Count ||
			(Request.BusinessType == ECountyBusinessType::SynthesisLab && !WorldPolicy.bAllowRestrictedLab))
		{
			Quote.Error = TEXT("This business type is unavailable under the current world rules.");
			return Quote;
		}
		Quote.Title = Plot->DisplayName;
		Quote.DestinationLabel = GetBusinessDisplayName(Request.BusinessType);
		Quote.TotalCents = Plot->PriceCents;
		break;
	}
	case ECountyMarketplaceListingKind::Vehicle:
	{
		const FCountyDealershipCarSpec* Car = DealershipCars.FindByPredicate([&Request](const FCountyDealershipCarSpec& Spec)
			{ return Spec.CarId == Request.ListingId; });
		if (!Car || Request.Quantity != 1 || !Request.DestinationPlotId.IsEmpty())
		{
			Quote.Error = TEXT("Choose an available vehicle for dealership pickup.");
			return Quote;
		}
		Quote.Title = Car->DisplayName;
		Quote.DestinationLabel = TEXT("Dealership pickup pad");
		Quote.TotalCents = Car->PriceCents;
		break;
	}
	case ECountyMarketplaceListingKind::CatalogItem:
	{
		const FCountyCatalogItemSpec* Item = ProductCatalog.FindByPredicate([&Request](const FCountyCatalogItemSpec& Spec)
			{ return Spec.ItemId == Request.ListingId; });
		if (!Item)
		{
			Quote.Error = TEXT("This product is no longer listed.");
			return Quote;
		}
		if (Item->ItemId == TEXT("item.water_supply") || Item->ItemId == TEXT("item.fuel"))
		{
			Quote.Error = TEXT("Use the utility or fuel supplier to purchase this product.");
			return Quote;
		}
		if (Item->ItemId == TEXT("item.crop_output") || Item->ItemId.StartsWith(TEXT("item.contraband_")))
		{
			Quote.Error = TEXT("This product is not available through public retail.");
			return Quote;
		}
		Quote.Title = Item->DisplayName;
		if (Request.DestinationPlotId.IsEmpty())
		{
			if (!ValidateCatalogStockPurchase(*Item, Request.Quantity, Quote.Error))
			{
				return Quote;
			}
			Quote.DestinationLabel = TEXT("Personal inventory");
			Quote.TotalCents = Item->UnitPriceCents * Request.Quantity;
		}
		else
		{
			const TOptional<ECountyMaterialType> Material = FindDeliveryMaterial(Item->ItemId);
			if (!Material || Request.Quantity > Item->StackLimit)
			{
				Quote.Error = TEXT("This quantity or item is not available for plot delivery.");
				return Quote;
			}
			FCountyMaterialCost Materials;
			Materials.AddByType(*Material, Request.Quantity);
			if (!ValidateBuildMartOrder(Request.DestinationPlotId, Materials, {}, Quote.TotalCents, Quote.Error))
			{
				return Quote;
			}
			Quote.DestinationLabel = FindPlotById(Request.DestinationPlotId)->DisplayName;
		}
		break;
	}
	default:
		Quote.Error = TEXT("This storefront is unavailable.");
		return Quote;
	}

	if (Quote.TotalCents <= 0)
	{
		Quote.Error = TEXT("The current price is unavailable.");
	}
	else if (GetPlayerBalanceCents() < Quote.TotalCents)
	{
		Quote.Error = TEXT("Your account has insufficient funds.");
	}
	else
	{
		Quote.bAvailable = true;
	}
	return Quote;
}

FCountyMarketplaceReceipt UCountyConstructionSubsystem::CheckoutMarketplacePurchase(APlayerController* Requester,
	const FCountyMarketplaceRequest& Request, const int64 ExpectedTotalCents, const FGuid CheckoutId)
{
	if (!CanUseMarketplace(Requester) || !CheckoutId.IsValid() || ExpectedTotalCents <= 0)
	{
		return {false, false, TEXT("This checkout is not authorized.")};
	}
	if (const FCountyMarketplaceCompletedOrder* Previous = MarketplaceOrders.Find(CheckoutId))
	{
		return Previous->TotalCents == ExpectedTotalCents && Previous->Request == Request
			? FCountyMarketplaceReceipt{true, true, TEXT("This order was already placed.")}
			: FCountyMarketplaceReceipt{false, false, TEXT("This checkout was already used for a different order.")};
	}

	const FCountyMarketplaceQuote Quote = QuoteMarketplacePurchase(Requester, Request);
	if (!Quote.bAvailable)
	{
		return {false, false, Quote.Error};
	}
	if (Quote.TotalCents != ExpectedTotalCents)
	{
		return {false, false, TEXT("The price changed. Review the new quote and try again.")};
	}

	// Reserve the replay key before calling an existing owner. On synchronous reentry
	// the incomplete request cannot be accepted a second time.
	FCountyMarketplaceCompletedOrder PendingOrder;
	PendingOrder.Request = Request;
	MarketplaceOrders.Add(CheckoutId, PendingOrder);

	bool bCommitted = false;
	FString DeliveryOrderId;
	switch (Request.Kind)
	{
	case ECountyMarketplaceListingKind::DevelopmentPlot:
		bCommitted = PurchasePlotAsBusiness(Request.ListingId, Request.BusinessType);
		break;
	case ECountyMarketplaceListingKind::Vehicle:
		bCommitted = PurchaseDealershipVehicle(Request.ListingId);
		break;
	case ECountyMarketplaceListingKind::CatalogItem:
		if (Request.DestinationPlotId.IsEmpty())
		{
			bCommitted = PurchaseCatalogItem(Request.ListingId, Request.Quantity);
		}
		else
		{
			const TOptional<ECountyMaterialType> Material = FindDeliveryMaterial(Request.ListingId);
			if (Material)
			{
				FCountyMaterialCost Materials;
				Materials.AddByType(*Material, Request.Quantity);
				bCommitted = OrderMaterialsAndEquipment(Request.DestinationPlotId, Materials, {});
				if (bCommitted && !Orders.IsEmpty())
				{
					DeliveryOrderId = Orders[0].OrderId;
				}
			}
		}
		break;
	}
	if (!bCommitted)
	{
		MarketplaceOrders.Remove(CheckoutId);
		return {false, false, TEXT("The order was rejected. No purchase was confirmed.")};
	}

	FCountyMarketplaceCompletedOrder& Order = MarketplaceOrders.FindChecked(CheckoutId);
	Order.TotalCents = Quote.TotalCents;
	Order.Title = Quote.Title;
	Order.DestinationLabel = Quote.DestinationLabel;
	Order.DeliveryOrderId = MoveTemp(DeliveryOrderId);
	return {true, false, FString::Printf(TEXT("Order confirmed for %s."), *Quote.Title)};
}
