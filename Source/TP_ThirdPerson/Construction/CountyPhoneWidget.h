// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Construction/CountyConstructionTypes.h"
#include "CountyPhoneWidget.generated.h"

class UCountyUiClickAction;
class UBorder;
class UButton;
class UCanvasPanelSlot;
class UEditableTextBox;
class UScrollBox;
class UTextBlock;
class UTexture2D;
class UWidget;
class UHorizontalBox;
class UVerticalBox;
struct FCountyMarketplaceRequest;

DECLARE_MULTICAST_DELEGATE(FCountyPhoneClosed);
DECLARE_MULTICAST_DELEGATE(FCountyPhoneLanRequested);

/** Local phone launcher and applications. Purchases and other world changes belong to their gameplay owners. */
UCLASS()
class TP_THIRDPERSON_API UCountyPhoneWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	FCountyPhoneClosed OnClosed;
	FCountyPhoneLanRequested OnLanRequested;
	void RefreshUI();
	void RequestClose();
	/** Draw just the app surface when this instance is hosted on the phone's physical screen. */
	void SetDeviceScreenMode(bool bEnabled);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
	enum class EPhoneTab : uint8
	{
		Home,
		BuildMart,
		Businesses,
		Employees,
		Dealership,
		Catalog,
		Plots,
		Blueprints,
		Orders,
		Quests,
		Skills
	};

	void BuildWidgetTree();
	void RebuildTabContents();
	void OpenApp(EPhoneTab App);
	void RefreshShell(const FGeometry& Geometry, float DeltaSeconds);
	void ApplyDeviceScreenMode();
	bool IsSearchable() const;
	bool MatchesSearch(const FString& Text) const;
	UTexture2D* LoadPhoneTexture(const FString& AssetPath);
	UWidget* MakeVisualBadge(const FString& AssetPath, const FString& FallbackMark,
		const FLinearColor& FallbackColor, float Width, float Height, float CornerRadius = 9.0f);
	void ReviewMarketplacePurchase(FCountyMarketplaceRequest Request);
	void BeginConfirmation(const FText& Title, const FText& Details, TFunction<bool(FText&)> Commit);
	void CancelConfirmation();
	void CommitConfirmation();
	int64 CalculateCartTotal() const;
	void SetFeedback(const FText& Message, bool bSuccess);

	UFUNCTION() void OnHomeClicked();
	UFUNCTION() void OnAnswerMentorCall();
	UFUNCTION() void OnSearchChanged(const FText& Text);
	UFUNCTION() void OnCloseClicked() { RequestClose(); }
	UFUNCTION() void OnPrevPlotClicked();
	UFUNCTION() void OnNextPlotClicked();
	UFUNCTION() void OnPlaceBuildMartOrder();
	UFUNCTION() void OnClearCart();

	// Cart helpers called via dynamic button wrappers or index
	void AdjustMaterialCart(ECountyMaterialType Type, int32 Delta);
	void ToggleMachineCart(ECountyMachineKind Kind);

	UPROPERTY(Transient) TObjectPtr<UHorizontalBox> CartFooter;
	UPROPERTY(Transient) TObjectPtr<UVerticalBox> CartPanel;
	UPROPERTY(Transient) TObjectPtr<UHorizontalBox> PlotSelectorStrip;
	UPROPERTY(Transient) TObjectPtr<UBorder> PhoneBezel;
	UPROPERTY(Transient) TObjectPtr<UBorder> DeviceSurface;
	UPROPERTY(Transient) TObjectPtr<UCanvasPanelSlot> BezelSlot;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> StatusBarText;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> ScreenTitleText;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> OrdersBadge;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> DeliveryStatusText;
	UPROPERTY(Transient) TObjectPtr<UButton> HomeButton;
	UPROPERTY(Transient) TObjectPtr<UButton> AnswerMentorButton;
	UPROPERTY(Transient) TObjectPtr<UEditableTextBox> SearchBox;
	UPROPERTY(Transient) TObjectPtr<UScrollBox> ContentScroll;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> BalanceHeaderText;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> PlotSelectorText;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> CartSummaryText;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> FeedbackText;
	UPROPERTY(Transient) TObjectPtr<UVerticalBox> DynamicListBox;
	UPROPERTY(Transient) TArray<TObjectPtr<UCountyUiClickAction>> ActionRefs;
	UPROPERTY(Transient) TMap<FString, TObjectPtr<UTexture2D>> TextureCache;

	EPhoneTab CurrentTab = EPhoneTab::Home;
	TMap<EPhoneTab, FString> SearchByApp;
	TMap<EPhoneTab, float> ScrollByApp;
	TFunction<bool(FText&)> PendingCheckout;
	FText CheckoutTitle;
	FText CheckoutDetails;
	bool bSwitchingApp = false;
	bool bClosing = false;
	bool bDeviceScreenMode = false;
	float RaiseProgress = 0.0f;
	int32 SelectedPlotIndex = 0;
	int32 SelectedSkillFilter = INDEX_NONE;
	FCountyMaterialCost CartMaterials;
	TArray<ECountyMachineKind> CartMachines;
	bool bCanSkipQuestDialogue = false;
	int32 JournalRevision = INDEX_NONE;
	bool bShowQuestHistory = false;
	float RefreshAccum = 0.0f;
};
