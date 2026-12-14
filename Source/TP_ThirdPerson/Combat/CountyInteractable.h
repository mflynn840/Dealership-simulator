// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "CountyInteractable.generated.h"

UINTERFACE(BlueprintType)
class TP_THIRDPERSON_API UCountyInteractable : public UInterface
{
	GENERATED_BODY()
};

/** Narrow contract used by the county player's existing E interaction binding. */
class TP_THIRDPERSON_API ICountyInteractable
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Interaction")
	FText GetInteractionPrompt(AActor* Interactor) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Interaction")
	bool Interact(AActor* Interactor);
};

