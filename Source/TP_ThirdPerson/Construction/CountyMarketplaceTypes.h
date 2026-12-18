// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Construction/CountyConstructionTypes.h"
#include "CountyMarketplaceTypes.generated.h"

UENUM()
enum class ECountyMarketplaceListingKind : uint8
{
	DevelopmentPlot,
	Vehicle,
	CatalogItem
};

USTRUCT()
struct TP_THIRDPERSON_API FCountyMarketplaceRequest
{
	GENERATED_BODY()

	UPROPERTY()
	ECountyMarketplaceListingKind Kind = ECountyMarketplaceListingKind::CatalogItem;

	UPROPERTY()
	FString ListingId;

	UPROPERTY()
	int32 Quantity = 1;

	UPROPERTY()
	FString DestinationPlotId;

	UPROPERTY()
	ECountyBusinessType BusinessType = ECountyBusinessType::CarDealership;

	bool operator==(const FCountyMarketplaceRequest& Other) const
	{
		return Kind == Other.Kind && ListingId == Other.ListingId && Quantity == Other.Quantity
			&& DestinationPlotId == Other.DestinationPlotId && BusinessType == Other.BusinessType;
	}
};

struct TP_THIRDPERSON_API FCountyMarketplaceQuote
{
	bool bAvailable = false;
	int32 Quantity = 0;
	int64 TotalCents = 0;
	FString Title;
	FString DestinationLabel;
	FString Error;
};

struct TP_THIRDPERSON_API FCountyMarketplaceReceipt
{
	bool bCommitted = false;
	bool bReplayed = false;
	FString Message;
};

/** Read model and durable replay key for a completed checkout. Money, stock and delivery stay with their original owners. */
USTRUCT()
struct TP_THIRDPERSON_API FCountyMarketplaceCompletedOrder
{
	GENERATED_BODY()

	UPROPERTY()
	FCountyMarketplaceRequest Request;

	UPROPERTY()
	int64 TotalCents = 0;

	UPROPERTY()
	FString Title;

	UPROPERTY()
	FString DestinationLabel;

	UPROPERTY()
	FString DeliveryOrderId;
};
