// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CountyWeaponWheelWidget.generated.h"

class ACountyFirearm;
class UBorder;
class UButton;
class UCanvasPanel;
class UCountyEquipmentComponent;
class UCountyUiClickAction;
class UScrollBox;
class UTextBlock;
class UVerticalBox;

DECLARE_MULTICAST_DELEGATE(FCountyWeaponWheelClosed);

/** Radial weapon selector opened on Tab. */
UCLASS()
class TP_THIRDPERSON_API UCountyWeaponWheelWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	FCountyWeaponWheelClosed OnClosed;

	void RefreshFromEquipment(UCountyEquipmentComponent* Equipment);
	void ConfirmHoveredAndClose();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	struct FWheelSlotUI
	{
		int32 SlotIndex = INDEX_NONE;
		TObjectPtr<UButton> Button;
		TObjectPtr<UBorder> CardBorder;
		TObjectPtr<UTextBlock> TitleText;
		TObjectPtr<UTextBlock> AmmoText;
		FVector2D CenterOffset = FVector2D::ZeroVector;
	};

	static constexpr int32 MaximumWheelSlots = 6;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> RootCanvas;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CenterTitleText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CenterSubtitleText;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> ArsenalListBox;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> AttachmentSummaryText;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UCountyUiClickAction>> ArsenalClickActions;

	TArray<FWheelSlotUI> SlotWidgets;
	TWeakObjectPtr<UCountyEquipmentComponent> BoundEquipment;
	int32 HoveredSlotIndex = INDEX_NONE;
	int32 EquippedSlotIndex = INDEX_NONE;
	int32 ActiveWeaponCount = 0;

	void BuildWidgetTree();
	void UpdateHoverFromCursor(const FGeometry& MyGeometry);
	void UpdateSlotHighlights();
	void SelectSlotAndClose(int32 SlotIndex);

	UFUNCTION()
	void HandleSlot0Clicked();
	UFUNCTION()
	void HandleSlot1Clicked();
	UFUNCTION()
	void HandleSlot2Clicked();
	UFUNCTION()
	void HandleSlot3Clicked();
	UFUNCTION()
	void HandleSlot4Clicked();
	UFUNCTION()
	void HandleSlot5Clicked();
	UFUNCTION()
	void HandleCycleOpticClicked();
	UFUNCTION()
	void HandleCycleMuzzleClicked();
	UFUNCTION()
	void HandleCycleUnderbarrelClicked();
	UFUNCTION()
	void HandleCycleMagClicked();
	UFUNCTION()
	void HandleSelectFistsClicked();
	UFUNCTION()
	void HandleSelectKnifeClicked();
	UFUNCTION()
	void HandleSelectAxeClicked();
	void HandleCatalogWeaponSelected(FString WeaponIdStr);
	void RefreshArsenalAndAttachments();
};
