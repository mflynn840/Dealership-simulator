// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CountyLanMultiplayerWidget.generated.h"

class UEditableTextBox;
class UTextBlock;

DECLARE_MULTICAST_DELEGATE(FCountyLanMenuClosed);

/**
 * Full LAN Multiplayer Session Manager ([F4] or Phone -> LAN Co-op):
 * Displays auto-detected local IPv4 address, step-by-step LAN setup instructions,
 * Host LAN Listen Server, and Direct IP Join buttons.
 */
UCLASS()
class TP_THIRDPERSON_API UCountyLanMultiplayerWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	FCountyLanMenuClosed OnClosed;

	static FString DetectLocalLanIPv4();
	void RefreshNetworkInfo();

protected:
	virtual void NativeOnInitialized() override;

private:
	void BuildWidgetTree();

	UFUNCTION() void OnHostLanClicked();
	UFUNCTION() void OnJoinLanClicked();
	UFUNCTION() void OnCopyIpHintClicked();
	UFUNCTION() void OnCloseClicked();

	UPROPERTY(Transient) TObjectPtr<UTextBlock> LocalIpText;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> StatusBannerText;
	UPROPERTY(Transient) TObjectPtr<UEditableTextBox> JoinIpInput;
};
