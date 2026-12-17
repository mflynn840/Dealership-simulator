// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Construction/CountyConstructionTypes.h"
#include "CountyPhoneWidget.generated.h"

class UCountyUiClickAction;
class UBorder;
class UButton;
class UTextBlock;
class UHorizontalBox;
class UVerticalBox;

DECLARE_MULTICAST_DELEGATE(FCountyPhoneClosed);
DECLARE_MULTICAST_DELEGATE(FCountyPhoneLanRequested);

/**
 * Player Smartphone UI ([P]) housing BuildMart (fake Home Depot delivery app),
 * Real Estate ($10k Buyable Plots + Delivery Bay Upgrades), Blueprints,
 * Dealership (10 Vehicles), Full Product Catalog, Business Manager, Employees HR & LAN Co-op.
 */
UCLASS()
class TP_THIRDPERSON_API UCountyPhoneWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	FCountyPhoneClosed OnClosed;
	FCountyPhoneLanRequested OnLanRequested;
	void RefreshUI();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	enum class EPhoneTab : uint8
	{
		BuildMart,
		Businesses,
		Employees,
		Dealership,
		Catalog,
		Plots,
		Blueprints,
		Orders,
		Quests
	};

	void BuildWidgetTree();
	void RebuildTabContents();

	UFUNCTION() void OnTabBuildMart() { CurrentTab = EPhoneTab::BuildMart; RebuildTabContents(); }
	UFUNCTION() void OnTabBusinesses() { CurrentTab = EPhoneTab::Businesses; RebuildTabContents(); }
	UFUNCTION() void OnTabEmployees() { CurrentTab = EPhoneTab::Employees; RebuildTabContents(); }
	UFUNCTION() void OnTabDealership() { CurrentTab = EPhoneTab::Dealership; RebuildTabContents(); }
	UFUNCTION() void OnTabCatalog() { CurrentTab = EPhoneTab::Catalog; RebuildTabContents(); }
	UFUNCTION() void OnTabPlots() { CurrentTab = EPhoneTab::Plots; RebuildTabContents(); }
	UFUNCTION() void OnTabBlueprints() { CurrentTab = EPhoneTab::Blueprints; RebuildTabContents(); }
	UFUNCTION() void OnTabQuests() { CurrentTab = EPhoneTab::Quests; RebuildTabContents(); }
	UFUNCTION() void OnTabOrders() { CurrentTab = EPhoneTab::Orders; RebuildTabContents(); }
	UFUNCTION() void OnOpenLanClicked() { OnLanRequested.Broadcast(); }
	UFUNCTION() void OnCloseClicked();
	UFUNCTION() void OnPrevPlotClicked();
	UFUNCTION() void OnNextPlotClicked();
	UFUNCTION() void OnPlaceBuildMartOrder();
	UFUNCTION() void OnClearCart();

	// Cart helpers called via dynamic button wrappers or index
	void AdjustMaterialCart(ECountyMaterialType Type, int32 Delta);
	void ToggleMachineCart(ECountyMachineKind Kind);

	UPROPERTY(Transient) TObjectPtr<UHorizontalBox> CartFooter;
	UPROPERTY(Transient) TObjectPtr<UHorizontalBox> PlotSelectorStrip;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> BalanceHeaderText;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> PlotSelectorText;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> CartSummaryText;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> FeedbackText;
	UPROPERTY(Transient) TObjectPtr<UVerticalBox> DynamicListBox;
	UPROPERTY(Transient) TArray<TObjectPtr<UCountyUiClickAction>> ActionRefs;

	EPhoneTab CurrentTab = EPhoneTab::BuildMart;
	int32 SelectedPlotIndex = 0;
	FCountyMaterialCost CartMaterials;
	TArray<ECountyMachineKind> CartMachines;
	bool bCanSkipQuestDialogue = false;
	int32 JournalRevision = INDEX_NONE;
	bool bShowQuestHistory = false;
	float RefreshAccum = 0.0f;
};
