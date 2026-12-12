// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "CountySimUI/GraphicsSettingsWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/CheckBox.h"
#include "Components/ComboBoxString.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/GameUserSettings.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SBoxPanel.h"

namespace GraphicsSettingsUI
{
	const FLinearColor PanelColor(0.025f, 0.035f, 0.055f, 0.97f);
	const FLinearColor AccentColor(0.13f, 0.48f, 0.78f, 1.0f);
	const FLinearColor PrimaryTextColor(0.93f, 0.96f, 1.0f, 1.0f);
	const FLinearColor SecondaryTextColor(0.58f, 0.66f, 0.75f, 1.0f);
}

const TArray<float>& UGraphicsSettingsWidget::GetSupportedFrameRateLimits()
{
	static const TArray<float> FrameRateLimits = {
		0.0f, 30.0f, 60.0f, 75.0f, 90.0f, 120.0f, 144.0f, 165.0f, 180.0f, 200.0f, 240.0f
	};
	return FrameRateLimits;
}

int32 UGraphicsSettingsWidget::FindClosestFrameRateOptionIndex(const float CurrentLimit)
{
	const TArray<float>& Options = GetSupportedFrameRateLimits();
	int32 BestIndex = 0;
	float SmallestDifference = TNumericLimits<float>::Max();
	for (int32 Index = 0; Index < Options.Num(); ++Index)
	{
		const float Difference = FMath::Abs(CurrentLimit - Options[Index]);
		if (Difference < SmallestDifference)
		{
			SmallestDifference = Difference;
			BestIndex = Index;
		}
	}
	return BestIndex;
}

bool UGraphicsSettingsWidget::SetFramePacingOptions(
	UGameUserSettings* Settings,
	const int32 FrameRateOptionIndex,
	const bool bEnableVSync)
{
	const TArray<float>& Options = GetSupportedFrameRateLimits();
	if (!Settings || !Options.IsValidIndex(FrameRateOptionIndex))
	{
		return false;
	}

	Settings->SetFrameRateLimit(Options[FrameRateOptionIndex]);
	Settings->SetVSyncEnabled(bEnableVSync);
	return true;
}

void UGraphicsSettingsWidget::NativeConstruct()
{
	Super::NativeConstruct();

	UserSettings = UGameUserSettings::GetGameUserSettings();
	BuildMenu();
	LoadCurrentSettings();
	SetIsFocusable(true);
}

void UGraphicsSettingsWidget::BuildMenu()
{
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
	WidgetTree->RootWidget = RootCanvas;

	USizeBox* CardSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("SettingsCardSize"));
	CardSize->SetWidthOverride(560.0f);
	CardSize->SetHeightOverride(540.0f);
	UCanvasPanelSlot* CardCanvasSlot = RootCanvas->AddChildToCanvas(CardSize);
	CardCanvasSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	CardCanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	CardCanvasSlot->SetPosition(FVector2D::ZeroVector);
	CardCanvasSlot->SetAutoSize(false);
	CardCanvasSlot->SetSize(FVector2D(560.0f, 540.0f));

	UBorder* Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("SettingsCard"));
	Card->SetBrushColor(GraphicsSettingsUI::PanelColor);
	Card->SetPadding(FMargin(30.0f, 26.0f));
	CardSize->SetContent(Card);

	UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("SettingsContent"));
	Card->SetContent(Content);

	auto MakeText = [this](const FName WidgetName, const FText& Text, const int32 FontSize, const FLinearColor Color)
	{
		UTextBlock* TextWidget = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), WidgetName);
		TextWidget->SetText(Text);
		TextWidget->SetColorAndOpacity(FSlateColor(Color));
		TextWidget->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), FontSize));
		return TextWidget;
	};

	UVerticalBoxSlot* TitleSlot = Content->AddChildToVerticalBox(
		MakeText(TEXT("SettingsTitle"), FText::FromString(TEXT("Graphics")), 30, GraphicsSettingsUI::PrimaryTextColor));
	TitleSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 3.0f));

	UVerticalBoxSlot* DescriptionSlot = Content->AddChildToVerticalBox(
		MakeText(TEXT("SettingsDescription"), FText::FromString(TEXT("Tune image quality and performance for this device.")), 14, GraphicsSettingsUI::SecondaryTextColor));
	DescriptionSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 20.0f));

	auto AddComboRow = [this, Content, &MakeText](const FName RowName, const FText& Label)
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), *FString::Printf(TEXT("%sRow"), *RowName.ToString()));
		UVerticalBoxSlot* RowSlot = Content->AddChildToVerticalBox(Row);
		RowSlot->SetPadding(FMargin(0.0f, 5.0f));

		USizeBox* LabelSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), *FString::Printf(TEXT("%sLabelSize"), *RowName.ToString()));
		LabelSize->SetWidthOverride(185.0f);
		LabelSize->SetContent(MakeText(*FString::Printf(TEXT("%sLabel"), *RowName.ToString()), Label, 16, GraphicsSettingsUI::PrimaryTextColor));
		Row->AddChildToHorizontalBox(LabelSize);

		UComboBoxString* Combo = WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(), *FString::Printf(TEXT("%sCombo"), *RowName.ToString()));
		UHorizontalBoxSlot* ComboSlot = Row->AddChildToHorizontalBox(Combo);
		ComboSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		return Combo;
	};

	QualityCombo = AddComboRow(TEXT("Quality"), FText::FromString(TEXT("Quality preset")));
	QualityCombo->AddOption(TEXT("Low"));
	QualityCombo->AddOption(TEXT("Medium"));
	QualityCombo->AddOption(TEXT("High"));
	QualityCombo->AddOption(TEXT("Epic"));
	QualityCombo->AddOption(TEXT("Cinematic"));
	QualityCombo->AddOption(TEXT("Custom"));

	FrameRateCombo = AddComboRow(TEXT("FrameRate"), FText::FromString(TEXT("Frame rate limit")));
	for (const float FrameRateLimit : GetSupportedFrameRateLimits())
	{
		const FString OptionLabel = FrameRateLimit <= 0.0f
			? TEXT("Unlimited")
			: FString::Printf(TEXT("%.0f FPS"), FrameRateLimit);
		FrameRateCombo->AddOption(OptionLabel);
	}

	UHorizontalBox* ScaleRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("RenderScaleRow"));
	UVerticalBoxSlot* ScaleRowSlot = Content->AddChildToVerticalBox(ScaleRow);
	ScaleRowSlot->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 8.0f));

	USizeBox* ScaleLabelSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("RenderScaleLabelSize"));
	ScaleLabelSize->SetWidthOverride(185.0f);
	ScaleLabelSize->SetContent(MakeText(TEXT("RenderScaleLabel"), FText::FromString(TEXT("Render scale")), 16, GraphicsSettingsUI::PrimaryTextColor));
	ScaleRow->AddChildToHorizontalBox(ScaleLabelSize);

	RenderScaleSlider = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass(), TEXT("RenderScaleSlider"));
	RenderScaleSlider->SetMinValue(0.0f);
	RenderScaleSlider->SetMaxValue(1.0f);
	RenderScaleSlider->SetStepSize(0.01f);
	RenderScaleSlider->OnValueChanged.AddDynamic(this, &UGraphicsSettingsWidget::HandleRenderScaleChanged);
	UHorizontalBoxSlot* SliderSlot = ScaleRow->AddChildToHorizontalBox(RenderScaleSlider);
	SliderSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	RenderScaleValueText = MakeText(TEXT("RenderScaleValue"), FText::FromString(TEXT("100%")), 15, GraphicsSettingsUI::SecondaryTextColor);
	USizeBox* ScaleValueSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("RenderScaleValueSize"));
	ScaleValueSize->SetWidthOverride(55.0f);
	ScaleValueSize->SetContent(RenderScaleValueText);
	ScaleRow->AddChildToHorizontalBox(ScaleValueSize);

	UHorizontalBox* VSyncRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("VSyncRow"));
	UVerticalBoxSlot* VSyncRowSlot = Content->AddChildToVerticalBox(VSyncRow);
	VSyncRowSlot->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 8.0f));
	USizeBox* VSyncLabelSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("VSyncLabelSize"));
	VSyncLabelSize->SetWidthOverride(185.0f);
	VSyncLabelSize->SetContent(MakeText(TEXT("VSyncLabel"), FText::FromString(TEXT("Vertical sync")), 16, GraphicsSettingsUI::PrimaryTextColor));
	VSyncRow->AddChildToHorizontalBox(VSyncLabelSize);
	VSyncCheckBox = WidgetTree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass(), TEXT("VSyncCheckBox"));
	VSyncRow->AddChildToHorizontalBox(VSyncCheckBox);

	UTextBlock* PerformanceHint = MakeText(
		TEXT("PerformanceHint"),
		FText::FromString(TEXT("VSync may limit FPS to your display refresh rate. The selected cap is saved on Apply.")),
		13,
		GraphicsSettingsUI::SecondaryTextColor);
	UVerticalBoxSlot* HintSlot = Content->AddChildToVerticalBox(PerformanceHint);
	HintSlot->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 16.0f));

	StatusText = MakeText(TEXT("GraphicsStatus"), FText::GetEmpty(), 13, GraphicsSettingsUI::AccentColor);
	UVerticalBoxSlot* StatusSlot = Content->AddChildToVerticalBox(StatusText);
	StatusSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));

	UHorizontalBox* Buttons = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("SettingsButtons"));
	Content->AddChildToVerticalBox(Buttons);

	auto AddButton = [this, Buttons, &MakeText](const FName Name, const FText& Text, const FLinearColor Color)
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
		Button->SetBackgroundColor(Color);
		Button->SetContent(MakeText(*FString::Printf(TEXT("%sText"), *Name.ToString()), Text, 15, GraphicsSettingsUI::PrimaryTextColor));
		UHorizontalBoxSlot* ButtonSlot = Buttons->AddChildToHorizontalBox(Button);
		ButtonSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		ButtonSlot->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
		return Button;
	};

	UButton* ApplyButton = AddButton(TEXT("ApplyButton"), FText::FromString(TEXT("Apply")), GraphicsSettingsUI::AccentColor);
	ApplyButton->OnClicked.AddDynamic(this, &UGraphicsSettingsWidget::ApplyGraphicsSettings);
	UButton* ResetButton = AddButton(TEXT("ResetButton"), FText::FromString(TEXT("Reset")), FLinearColor(0.12f, 0.16f, 0.22f, 1.0f));
	ResetButton->OnClicked.AddDynamic(this, &UGraphicsSettingsWidget::ResetGraphicsSettings);
	UButton* CloseButton = AddButton(TEXT("CloseButton"), FText::FromString(TEXT("Close  [Esc]")), FLinearColor(0.12f, 0.16f, 0.22f, 1.0f));
	CloseButton->OnClicked.AddDynamic(this, &UGraphicsSettingsWidget::CloseGraphicsSettings);
}

void UGraphicsSettingsWidget::LoadCurrentSettings()
{
	if (!UserSettings || !QualityCombo || !FrameRateCombo || !VSyncCheckBox || !RenderScaleSlider)
	{
		return;
	}

	const int32 Quality = UserSettings->GetOverallScalabilityLevel();
	QualityCombo->SetSelectedIndex(Quality >= 0 && Quality <= 4 ? Quality : 5);

	FrameRateCombo->SetSelectedIndex(FindClosestFrameRateOptionIndex(UserSettings->GetFrameRateLimit()));
	VSyncCheckBox->SetIsChecked(UserSettings->IsVSyncEnabled());

	float CurrentNormalized = 1.0f;
	float CurrentValue = 100.0f;
	UserSettings->GetResolutionScaleInformationEx(CurrentNormalized, CurrentValue, MinimumRenderScale, MaximumRenderScale);
	if (MaximumRenderScale <= MinimumRenderScale)
	{
		MinimumRenderScale = 50.0f;
		MaximumRenderScale = 100.0f;
	}
	RenderScaleSlider->SetValue(FMath::Clamp(CurrentNormalized, 0.0f, 1.0f));
	HandleRenderScaleChanged(RenderScaleSlider->GetValue());
}

void UGraphicsSettingsWidget::HandleRenderScaleChanged(const float NewValue)
{
	if (RenderScaleValueText)
	{
		const float RenderScale = FMath::Lerp(MinimumRenderScale, MaximumRenderScale, FMath::Clamp(NewValue, 0.0f, 1.0f));
		RenderScaleValueText->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(RenderScale))));
	}
}

void UGraphicsSettingsWidget::ApplyGraphicsSettings()
{
	if (!UserSettings)
	{
		return;
	}

	const int32 QualityIndex = QualityCombo ? QualityCombo->GetSelectedIndex() : INDEX_NONE;
	if (QualityIndex >= 0 && QualityIndex <= 4)
	{
		UserSettings->SetOverallScalabilityLevel(QualityIndex);
	}

	const int32 FrameRateIndex = FrameRateCombo ? FrameRateCombo->GetSelectedIndex() : INDEX_NONE;
	SetFramePacingOptions(UserSettings, FrameRateIndex, VSyncCheckBox && VSyncCheckBox->IsChecked());
	if (RenderScaleSlider)
	{
		const float Scale = FMath::Lerp(MinimumRenderScale, MaximumRenderScale, RenderScaleSlider->GetValue());
		UserSettings->SetResolutionScaleValueEx(Scale);
	}

	UserSettings->ApplySettings(false);
	LoadCurrentSettings();
	if (StatusText)
	{
		StatusText->SetText(FText::FromString(TEXT("Settings applied and saved.")));
	}
}

void UGraphicsSettingsWidget::ResetGraphicsSettings()
{
	if (!QualityCombo || !FrameRateCombo || !VSyncCheckBox || !RenderScaleSlider)
	{
		return;
	}

	QualityCombo->SetSelectedIndex(2);
	FrameRateCombo->SetSelectedIndex(2);
	VSyncCheckBox->SetIsChecked(false);
	RenderScaleSlider->SetValue(1.0f);
	ApplyGraphicsSettings();
}

void UGraphicsSettingsWidget::CloseGraphicsSettings()
{
	OnCloseRequested.Broadcast();
}
