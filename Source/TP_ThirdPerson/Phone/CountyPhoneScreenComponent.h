// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Components/WidgetComponent.h"
#include "CountyPhoneScreenComponent.generated.h"

/** The local first-person phone display, using the same UMG screen as third person. */
UCLASS()
class TP_THIRDPERSON_API UCountyPhoneScreenComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	UCountyPhoneScreenComponent();
	static FTransform GetDisplayTransform(const class ATP_ThirdPersonCharacter& PlayerCharacter);
};
