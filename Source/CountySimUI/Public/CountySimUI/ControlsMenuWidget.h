// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ControlsMenuWidget.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FControlsMenuCloseRequested);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FControlsMenuCharacterCustomizationRequested);

/** Read-only keyboard reference shown in-game with F2. */
UCLASS()
class COUNTYSIMUI_API UControlsMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;

	UPROPERTY(BlueprintAssignable, Category="Controls")
	FControlsMenuCloseRequested OnCloseRequested;

	UPROPERTY(BlueprintAssignable, Category="Controls")
	FControlsMenuCharacterCustomizationRequested OnCharacterCustomizationRequested;

protected:
	UFUNCTION()
	void CloseMenu();

	UFUNCTION()
	void RequestCharacterCustomization();

private:
	void BuildMenu();
};
