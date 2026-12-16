// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyWeaponWheelWidget.h"

#include "Blueprint/SlateBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Combat/CountyEquipmentComponent.h"
#include "Combat/CountyFirearm.h"
#include "Combat/CountyFirearmDefinition.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "GameFramework/PlayerController.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"

namespace
{
	const FLinearColor WheelHubBg(0.05f, 0.08f, 0.12f, 0.88f);
	const FLinearColor WheelCardBg(0.07f, 0.11f, 0.16f, 0.90f);
	const FLinearColor WheelCardHoverBg(0.14f, 0.34f, 0.46f, 0.96f);
	const FLinearColor WheelCardEquippedBg(0.10f, 0.23f, 0.31f, 0.94f);
	const FLinearColor WheelCardEmptyBg(0.05f, 0.06f, 0.08f, 0.55f);
	const FLinearColor WheelPrimaryText(0.94f, 0.97f, 1.0f, 1.0f);
	const FLinearColor WheelAccentText(0.32f, 0.82f, 0.96f, 1.0f);
	const FLinearColor WheelMutedText(0.55f, 0.62f, 0.68f, 0.8f);
}

void UCountyWeaponWheelWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	BuildWidgetTree();
}

void UCountyWeaponWheelWidget::BuildWidgetTree()
{
	if (!WidgetTree)
	{
		return;
	}

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("WeaponWheelRoot"));
	WidgetTree->RootWidget = RootCanvas;

	auto MakeText = [this](const FName Name, const int32 Size, const FLinearColor Color)
	{
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
		Text->SetColorAndOpacity(FSlateColor(Color));
		Text->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), Size));
		Text->SetJustification(ETextJustify::Center);
		return Text;
	};

	UBorder* CenterHub = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("CenterHub"));
	CenterHub->SetBrushColor(WheelHubBg);
	CenterHub->SetPadding(FMargin(16.0f, 14.0f));
	UCanvasPanelSlot* HubSlot = RootCanvas->AddChildToCanvas(CenterHub);
	HubSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	HubSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	HubSlot->SetPosition(FVector2D::ZeroVector);
	HubSlot->SetSize(FVector2D(250.0f, 110.0f));

	UVerticalBox* HubBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("HubBox"));
	CenterHub->SetContent(HubBox);
	CenterTitleText = MakeText(TEXT("CenterTitle"), 17, WheelAccentText);
	CenterSubtitleText = MakeText(TEXT("CenterSubtitle"), 13, WheelPrimaryText);
	HubBox->AddChild(CenterTitleText);
	HubBox->AddChild(CenterSubtitleText);

	SlotWidgets.Reset();
	constexpr float WheelRadiusPx = 215.0f;
	for (int32 Index = 0; Index < MaximumWheelSlots; ++Index)
	{
		const float AngleRad = FMath::DegreesToRadians(-90.0f + Index * (360.0f / MaximumWheelSlots));
		const FVector2D Offset(FMath::Cos(AngleRad) * WheelRadiusPx, FMath::Sin(AngleRad) * WheelRadiusPx);

		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), *FString::Printf(TEXT("WheelBtn_%d"), Index));
		Button->SetBackgroundColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
		UCanvasPanelSlot* BtnSlot = RootCanvas->AddChildToCanvas(Button);
		BtnSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		BtnSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		BtnSlot->SetPosition(Offset);
		BtnSlot->SetSize(FVector2D(205.0f, 78.0f));

		UBorder* Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), *FString::Printf(TEXT("WheelCard_%d"), Index));
		Card->SetBrushColor(WheelCardBg);
		Card->SetPadding(FMargin(10.0f, 8.0f));
		Button->SetContent(Card);

		UVerticalBox* CardBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), *FString::Printf(TEXT("WheelBox_%d"), Index));
		Card->SetContent(CardBox);

		UTextBlock* Title = MakeText(*FString::Printf(TEXT("WheelTitle_%d"), Index), 14, WheelPrimaryText);
		UTextBlock* Ammo = MakeText(*FString::Printf(TEXT("WheelAmmo_%d"), Index), 12, WheelAccentText);
		CardBox->AddChild(Title);
		CardBox->AddChild(Ammo);

		switch (Index)
		{
		case 0: Button->OnClicked.AddUniqueDynamic(this, &UCountyWeaponWheelWidget::HandleSlot0Clicked); break;
		case 1: Button->OnClicked.AddUniqueDynamic(this, &UCountyWeaponWheelWidget::HandleSlot1Clicked); break;
		case 2: Button->OnClicked.AddUniqueDynamic(this, &UCountyWeaponWheelWidget::HandleSlot2Clicked); break;
		case 3: Button->OnClicked.AddUniqueDynamic(this, &UCountyWeaponWheelWidget::HandleSlot3Clicked); break;
		case 4: Button->OnClicked.AddUniqueDynamic(this, &UCountyWeaponWheelWidget::HandleSlot4Clicked); break;
		default: Button->OnClicked.AddUniqueDynamic(this, &UCountyWeaponWheelWidget::HandleSlot5Clicked); break;
		}

		FWheelSlotUI Entry;
		Entry.SlotIndex = Index;
		Entry.Button = Button;
		Entry.CardBorder = Card;
		Entry.TitleText = Title;
		Entry.AmmoText = Ammo;
		Entry.CenterOffset = Offset;
		SlotWidgets.Add(Entry);
	}
}

void UCountyWeaponWheelWidget::RefreshFromEquipment(UCountyEquipmentComponent* Equipment)
{
	BoundEquipment = Equipment;
	EquippedSlotIndex = INDEX_NONE;
	ActiveWeaponCount = 0;

	const TArray<TObjectPtr<ACountyFirearm>> Weapons = Equipment
		? Equipment->GetOwnedWeapons()
		: TArray<TObjectPtr<ACountyFirearm>>();
	ACountyFirearm* CurrentWeapon = Equipment ? Equipment->GetCurrentWeapon() : nullptr;

	for (int32 Index = 0; Index < SlotWidgets.Num(); ++Index)
	{
		FWheelSlotUI& SlotUI = SlotWidgets[Index];
		ACountyFirearm* Weapon = Weapons.IsValidIndex(Index) ? Weapons[Index].Get() : nullptr;
		if (Weapon && Weapon->GetDefinition())
		{
			++ActiveWeaponCount;
			if (Weapon == CurrentWeapon)
			{
				EquippedSlotIndex = Index;
			}
			const int32 Reserve = Equipment->GetReserveAmmo(Weapon->GetDefinition()->AmmunitionType);
			SlotUI.TitleText->SetText(FText::FromString(FString::Printf(
				TEXT("[%d] %s"), Index + 1, *Weapon->GetDefinition()->DisplayName.ToString())));
			SlotUI.AmmoText->SetText(FText::FromString(FString::Printf(
				TEXT("%d / %d  (%d res)"),
				Weapon->GetMagazineAmmo(), Weapon->GetDefinition()->MagazineCapacity, Reserve)));
			SlotUI.TitleText->SetColorAndOpacity(FSlateColor(WheelPrimaryText));
			SlotUI.AmmoText->SetColorAndOpacity(FSlateColor(WheelAccentText));
		}
		else
		{
			SlotUI.TitleText->SetText(FText::FromString(FString::Printf(TEXT("[%d] Empty"), Index + 1)));
			SlotUI.AmmoText->SetText(FText::FromString(TEXT("Pick up at range")));
			SlotUI.TitleText->SetColorAndOpacity(FSlateColor(WheelMutedText));
			SlotUI.AmmoText->SetColorAndOpacity(FSlateColor(WheelMutedText));
		}
	}

	HoveredSlotIndex = EquippedSlotIndex != INDEX_NONE ? EquippedSlotIndex : (ActiveWeaponCount > 0 ? 0 : INDEX_NONE);
	UpdateSlotHighlights();
}

void UCountyWeaponWheelWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	UpdateHoverFromCursor(MyGeometry);
}

void UCountyWeaponWheelWidget::UpdateHoverFromCursor(const FGeometry& MyGeometry)
{
	if (ActiveWeaponCount <= 0)
	{
		return;
	}
	const FVector2D ViewportMousePos = UWidgetLayoutLibrary::GetMousePositionOnViewport(this);
	const FVector2D LocalSize = MyGeometry.GetLocalSize();
	if (LocalSize.IsNearlyZero())
	{
		return;
	}
	const FVector2D Center = LocalSize * 0.5f;
	const FVector2D Delta = ViewportMousePos - Center;
	if (Delta.SizeSquared() < 900.0f) // < 30 px deadzone inside center hub
	{
		return;
	}

	int32 BestSlot = INDEX_NONE;
	float BestDot = -2.0f;
	const FVector2D MouseDir = Delta.GetSafeNormal();
	for (int32 Index = 0; Index < SlotWidgets.Num() && Index < ActiveWeaponCount; ++Index)
	{
		const float Dot = FVector2D::DotProduct(MouseDir, SlotWidgets[Index].CenterOffset.GetSafeNormal());
		if (Dot > BestDot)
		{
			BestDot = Dot;
			BestSlot = Index;
		}
	}
	if (BestSlot != INDEX_NONE && BestSlot != HoveredSlotIndex)
	{
		HoveredSlotIndex = BestSlot;
		UpdateSlotHighlights();
	}
}

void UCountyWeaponWheelWidget::UpdateSlotHighlights()
{
	UCountyEquipmentComponent* Equipment = BoundEquipment.Get();
	const int32 OwnedNum = Equipment ? Equipment->GetOwnedWeapons().Num() : 0;
	for (int32 Index = 0; Index < SlotWidgets.Num(); ++Index)
	{
		const bool bHasWeapon = Index < OwnedNum;
		const bool bHovered = Index == HoveredSlotIndex;
		const bool bEquipped = Index == EquippedSlotIndex;
		FLinearColor Color = WheelCardEmptyBg;
		if (bHasWeapon)
		{
			Color = bHovered ? WheelCardHoverBg : (bEquipped ? WheelCardEquippedBg : WheelCardBg);
		}
		if (SlotWidgets[Index].CardBorder)
		{
			SlotWidgets[Index].CardBorder->SetBrushColor(Color);
		}
	}

	if (CenterTitleText && CenterSubtitleText)
	{
		if (Equipment && HoveredSlotIndex >= 0 && HoveredSlotIndex < OwnedNum)
		{
			ACountyFirearm* HoverWeapon = Equipment->GetOwnedWeapons()[HoveredSlotIndex].Get();
			if (HoverWeapon && HoverWeapon->GetDefinition())
			{
				CenterTitleText->SetText(HoverWeapon->GetDefinition()->DisplayName);
				CenterSubtitleText->SetText(FText::FromString(TEXT("Click or release TAB to equip")));
				return;
			}
		}
		CenterTitleText->SetText(FText::FromString(TEXT("WEAPON WHEEL")));
		CenterSubtitleText->SetText(FText::FromString(ActiveWeaponCount > 0
			? TEXT("Move mouse & click slot  ·  TAB closes")
			: TEXT("No weapons carried yet")));
	}
}

FReply UCountyWeaponWheelWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	(void)InGeometry;
	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::Tab)
	{
		ConfirmHoveredAndClose();
		return FReply::Handled();
	}
	if (Key == EKeys::Escape)
	{
		OnClosed.Broadcast();
		return FReply::Handled();
	}
	if (Key == EKeys::One) { SelectSlotAndClose(0); return FReply::Handled(); }
	if (Key == EKeys::Two) { SelectSlotAndClose(1); return FReply::Handled(); }
	if (Key == EKeys::Three) { SelectSlotAndClose(2); return FReply::Handled(); }
	if (Key == EKeys::Four) { SelectSlotAndClose(3); return FReply::Handled(); }
	if (Key == EKeys::Five) { SelectSlotAndClose(4); return FReply::Handled(); }
	if (Key == EKeys::Six) { SelectSlotAndClose(5); return FReply::Handled(); }
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UCountyWeaponWheelWidget::ConfirmHoveredAndClose()
{
	SelectSlotAndClose(HoveredSlotIndex);
}

void UCountyWeaponWheelWidget::SelectSlotAndClose(const int32 SlotIndex)
{
	if (UCountyEquipmentComponent* Equipment = BoundEquipment.Get())
	{
		if (SlotIndex >= 0 && SlotIndex < Equipment->GetOwnedWeapons().Num())
		{
			Equipment->SelectWeaponSlot(SlotIndex);
		}
	}
	OnClosed.Broadcast();
}

void UCountyWeaponWheelWidget::HandleSlot0Clicked() { SelectSlotAndClose(0); }
void UCountyWeaponWheelWidget::HandleSlot1Clicked() { SelectSlotAndClose(1); }
void UCountyWeaponWheelWidget::HandleSlot2Clicked() { SelectSlotAndClose(2); }
void UCountyWeaponWheelWidget::HandleSlot3Clicked() { SelectSlotAndClose(3); }
void UCountyWeaponWheelWidget::HandleSlot4Clicked() { SelectSlotAndClose(4); }
void UCountyWeaponWheelWidget::HandleSlot5Clicked() { SelectSlotAndClose(5); }
