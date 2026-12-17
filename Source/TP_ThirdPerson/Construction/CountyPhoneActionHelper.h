// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "CountyPhoneActionHelper.generated.h"

/** Lightweight UObject delegate bridge binding UButton::OnClicked to C++ lambdas cleanly. */
UCLASS()
class TP_THIRDPERSON_API UCountyUiClickAction : public UObject
{
	GENERATED_BODY()

public:
	TFunction<void()> OnAction;

	UFUNCTION()
	void Invoke()
	{
		if (OnAction)
		{
			OnAction();
		}
	}
};
