// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "CountySimUI/ControlsMenuWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SBoxPanel.h"

namespace ControlsMenuUI
{
	const FLinearColor PanelColor(0.025f, 0.035f, 0.055f, 0.98f);
	const FLinearColor AccentColor(0.19f, 0.62f, 0.95f, 1.0f);
	const FLinearColor PrimaryTextColor(0.93f, 0.96f, 1.0f, 1.0f);
	const FLinearColor SecondaryTextColor(0.58f, 0.66f, 0.75f, 1.0f);
}

void UControlsMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);
	BuildMenu();
}

void UControlsMenuWidget::BuildMenu()
{
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("ControlsRoot"));
	WidgetTree->RootWidget = RootCanvas;

	USizeBox* CardSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("ControlsCardSize"));
	CardSize->SetWidthOverride(680.0f);
	CardSize->SetHeightOverride(700.0f);
	UCanvasPanelSlot* CardSlot = RootCanvas->AddChildToCanvas(CardSize);
	CardSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	CardSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	CardSlot->SetPosition(FVector2D::ZeroVector);
	CardSlot->SetSize(FVector2D(680.0f, 700.0f));

	UBorder* Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ControlsCard"));
	Card->SetBrushColor(ControlsMenuUI::PanelColor);
	Card->SetPadding(FMargin(32.0f, 26.0f));
	CardSize->SetContent(Card);

	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("ControlsScroll"));
	Card->SetContent(Scroll);
	UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("ControlsContent"));
	Scroll->AddChild(Content);

	auto MakeText = [this](const FName Name, const FText& Value, const int32 Size, const FLinearColor Color)
	{
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
		Text->SetText(Value);
		Text->SetColorAndOpacity(FSlateColor(Color));
		Text->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), Size));
		return Text;
	};

	UVerticalBoxSlot* TitleSlot = Content->AddChildToVerticalBox(
		MakeText(TEXT("ControlsTitle"), FText::FromString(TEXT("Controls")), 30, ControlsMenuUI::PrimaryTextColor));
	TitleSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 2.0f));
	UVerticalBoxSlot* SubtitleSlot = Content->AddChildToVerticalBox(
		MakeText(TEXT("ControlsSubtitle"), FText::FromString(TEXT("Keyboard and mouse reference  ·  F2 / Tab toggles  ·  Esc closes")), 14, ControlsMenuUI::SecondaryTextColor));
	SubtitleSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 16.0f));

	auto AddSection = [this, Content, &MakeText](const FString& Name)
	{
		UVerticalBoxSlot* Slot = Content->AddChildToVerticalBox(
			MakeText(*FString::Printf(TEXT("ControlsSection_%s"), *Name), FText::FromString(Name), 17, ControlsMenuUI::AccentColor));
		Slot->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 3.0f));
	};

	auto AddRow = [this, Content, &MakeText](const FString& Action, const FString& Keys)
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), *FString::Printf(TEXT("ControlsRow_%s"), *Action.Replace(TEXT(" "), TEXT(""))));
		UVerticalBoxSlot* RowSlot = Content->AddChildToVerticalBox(Row);
		RowSlot->SetPadding(FMargin(0.0f, 2.0f));

		UTextBlock* ActionText = MakeText(*FString::Printf(TEXT("Action_%s"), *Action.Replace(TEXT(" "), TEXT(""))), FText::FromString(Action), 15, ControlsMenuUI::PrimaryTextColor);
		UHorizontalBoxSlot* ActionSlot = Row->AddChildToHorizontalBox(ActionText);
		ActionSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

		UTextBlock* KeyText = MakeText(*FString::Printf(TEXT("Key_%s"), *Action.Replace(TEXT(" "), TEXT(""))), FText::FromString(Keys), 15, ControlsMenuUI::PrimaryTextColor);
		KeyText->SetJustification(ETextJustify::Right);
		UHorizontalBoxSlot* KeySlot = Row->AddChildToHorizontalBox(KeyText);
		KeySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	};

	AddSection(TEXT("On foot"));
	AddRow(TEXT("Move"), TEXT("W  A  S  D"));
	AddRow(TEXT("Look"), TEXT("Mouse"));
	AddRow(TEXT("Jump"), TEXT("Space"));
	AddRow(TEXT("First / third person"), TEXT("V"));
	AddRow(TEXT("Interact / enter / exit nearby car"), TEXT("E  (context sensitive)"));

	AddSection(TEXT("Combat"));
	AddRow(TEXT("Fire / aim"), TEXT("Left / right mouse"));
	AddRow(TEXT("Reload / fire mode"), TEXT("R / B"));
	AddRow(TEXT("Switch / drop weapon"), TEXT("1–5 or Q / G"));
	AddRow(TEXT("Interact / reset range"), TEXT("E"));

	AddSection(TEXT("Vehicle"));
	AddRow(TEXT("Accelerate"), TEXT("W"));
	AddRow(TEXT("Brake / reverse"), TEXT("S"));
	AddRow(TEXT("Steer"), TEXT("A  /  D"));
	AddRow(TEXT("Handbrake"), TEXT("Space"));
	AddRow(TEXT("Cockpit / chase camera"), TEXT("C"));
	AddRow(TEXT("Orbit vehicle camera"), TEXT("Mouse X"));
	AddRow(TEXT("Reset vehicle"), TEXT("R"));

	AddSection(TEXT("Menus"));
	AddRow(TEXT("Graphics settings"), TEXT("F1"));
	AddRow(TEXT("Controls menu"), TEXT("F2  /  Tab"));
	AddRow(TEXT("Change character"), TEXT("F3  /  button"));
	AddRow(TEXT("Close menu"), TEXT("Esc"));

	UButton* CharacterButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("ChangeCharacterButton"));
	CharacterButton->SetBackgroundColor(FLinearColor(0.10f, 0.24f, 0.34f, 1.0f));
	UTextBlock* CharacterButtonText = MakeText(
		TEXT("ChangeCharacterButtonText"), FText::FromString(TEXT("Change Character")), 16, ControlsMenuUI::PrimaryTextColor);
	CharacterButtonText->SetJustification(ETextJustify::Center);
	CharacterButton->SetContent(CharacterButtonText);
	UVerticalBoxSlot* CharacterButtonSlot = Content->AddChildToVerticalBox(CharacterButton);
	CharacterButtonSlot->SetPadding(FMargin(0.0f, 14.0f, 0.0f, 0.0f));
	CharacterButton->OnClicked.AddDynamic(this, &UControlsMenuWidget::RequestCharacterCustomization);

	UButton* CloseButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("ControlsCloseButton"));
	CloseButton->SetBackgroundColor(FLinearColor(0.10f, 0.20f, 0.31f, 1.0f));
	UTextBlock* CloseText = MakeText(TEXT("ControlsCloseText"), FText::FromString(TEXT("Close  [Esc]")), 15, ControlsMenuUI::PrimaryTextColor);
	CloseText->SetJustification(ETextJustify::Center);
	CloseButton->SetContent(CloseText);
	UVerticalBoxSlot* CloseSlot = Content->AddChildToVerticalBox(CloseButton);
	CloseSlot->SetPadding(FMargin(0.0f, 18.0f, 0.0f, 0.0f));
	CloseButton->OnClicked.AddDynamic(this, &UControlsMenuWidget::CloseMenu);
}

void UControlsMenuWidget::CloseMenu()
{
	OnCloseRequested.Broadcast();
}

void UControlsMenuWidget::RequestCharacterCustomization()
{
	OnCharacterCustomizationRequested.Broadcast();
}
