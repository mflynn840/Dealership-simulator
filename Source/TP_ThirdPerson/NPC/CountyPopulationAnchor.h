// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CountyPopulationAnchor.generated.h"

/** Authored population capacity and a ground-level approach point for a real county address. */
UCLASS()
class TP_THIRDPERSON_API ACountyPopulationAnchor : public AActor
{
	GENERATED_BODY()

public:
	ACountyPopulationAnchor();

	UPROPERTY(EditInstanceOnly, Category="Population")
	FName StableSiteId;

	UPROPERTY(EditInstanceOnly, Category="Population", meta=(ClampMin="0", ClampMax="64"))
	int32 HomeCapacity = 0;

	UPROPERTY(EditInstanceOnly, Category="Population", meta=(ClampMin="0", ClampMax="64"))
	int32 WorkPositions = 0;

	UPROPERTY(EditInstanceOnly, Category="Population", meta=(ClampMin="0", ClampMax="1439"))
	int32 ShiftStartMinute = 480;

	UPROPERTY(EditInstanceOnly, Category="Population", meta=(ClampMin="15", ClampMax="1440"))
	int32 ShiftLengthMinutes = 480;

	UPROPERTY(EditInstanceOnly, Category="Population")
	bool bShoppingDestination = false;
};
