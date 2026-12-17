#include "CountySimUI/LocalSettingsWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/CheckBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "CountySimUI/LocalPresentationPreferences.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "CountyLocalSettings"

void ULocalSettingsWidget::NativeConstruct()
{
	Super::NativeConstruct();
	PreferenceSource = ULocalPresentationPreferences::Get(GetWorld());
	if (!CameraFov)
	{
		BuildPanel();
	}
	if (PreferenceSource)
	{
		const FCountyLocalPreferences& Preferences = PreferenceSource->GetPreferences();
		CameraFov->SetValue(Preferences.FieldOfViewDegrees);
		MouseSensitivity->SetValue(Preferences.MouseSensitivity);
		MasterVolume->SetValue(Preferences.MasterVolume);
		InvertMouseY->SetIsChecked(Preferences.bInvertMouseY);
		UpdateNumbers(0.0f);
	}
	SetIsFocusable(true);
}

FReply ULocalSettingsWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		ClosePanel();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void ULocalSettingsWidget::BuildPanel()
{
	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;
	UBorder* Card = WidgetTree->ConstructWidget<UBorder>();
	Card->SetBrushColor(FLinearColor(0.025f, 0.035f, 0.055f, 0.97f));
	Card->SetPadding(FMargin(28.0f));
	UCanvasPanelSlot* CardSlot = Canvas->AddChildToCanvas(Card);
	CardSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	CardSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	CardSlot->SetSize(FVector2D(600.0f, 370.0f));
	CardSlot->SetPosition(FVector2D::ZeroVector);
	UVerticalBox* Rows = WidgetTree->ConstructWidget<UVerticalBox>();
	Card->SetContent(Rows);

	auto MakeText = [this](const FText& Text, const int32 Size)
	{
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>();
		Label->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), Size));
		Label->SetText(Text);
		return Label;
	};
	Rows->AddChildToVerticalBox(MakeText(LOCTEXT("CameraAndAudio", "Camera and audio"), 30))->SetPadding(FMargin(0, 0, 0, 14));
	auto MakeRow = [this, Rows, &MakeText](const FText& Label)
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
		Rows->AddChildToVerticalBox(Row)->SetPadding(FMargin(0, 7));
		USizeBox* LabelWidth = WidgetTree->ConstructWidget<USizeBox>();
		LabelWidth->SetWidthOverride(205.0f);
		LabelWidth->SetContent(MakeText(Label, 16));
		Row->AddChildToHorizontalBox(LabelWidth);
		return Row;
	};
	auto MakeSlider = [this, &MakeRow, &MakeText](const FText& Label, float Min, float Max, float Step,
		TObjectPtr<USlider>& Slider, TObjectPtr<UTextBlock>& Number)
	{
		UHorizontalBox* Row = MakeRow(Label);
		Slider = WidgetTree->ConstructWidget<USlider>();
		Slider->SetMinValue(Min);
		Slider->SetMaxValue(Max);
		Slider->SetStepSize(Step);
		Slider->OnValueChanged.AddDynamic(this, &ULocalSettingsWidget::UpdateNumbers);
		Row->AddChildToHorizontalBox(Slider)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		USizeBox* NumberWidth = WidgetTree->ConstructWidget<USizeBox>();
		NumberWidth->SetWidthOverride(72.0f);
		Number = MakeText(FText::GetEmpty(), 15);
		NumberWidth->SetContent(Number);
		Row->AddChildToHorizontalBox(NumberWidth)->SetPadding(FMargin(10, 0, 0, 0));
	};
	MakeSlider(LOCTEXT("FOV", "On-foot field of view"), 70.0f, 110.0f, 1.0f, CameraFov, CameraValue);
	MakeSlider(LOCTEXT("MouseSensitivity", "Mouse sensitivity"), 0.1f, 3.0f, 0.05f, MouseSensitivity, SensitivityValue);
	MakeSlider(LOCTEXT("MasterVolume", "Master volume"), 0.0f, 1.0f, 0.01f, MasterVolume, VolumeValue);
	InvertMouseY = WidgetTree->ConstructWidget<UCheckBox>();
	MakeRow(LOCTEXT("InvertVertical", "Invert vertical mouse look"))->AddChildToHorizontalBox(InvertMouseY);

	StatusText = MakeText(FText::GetEmpty(), 14);
	Rows->AddChildToVerticalBox(StatusText)->SetPadding(FMargin(0, 12, 0, 8));
	UHorizontalBox* Buttons = WidgetTree->ConstructWidget<UHorizontalBox>();
	Rows->AddChildToVerticalBox(Buttons);
	UButton* Apply = WidgetTree->ConstructWidget<UButton>();
	Apply->SetBackgroundColor(FLinearColor(0.13f, 0.48f, 0.78f, 1.0f));
	Apply->SetContent(MakeText(LOCTEXT("Apply", "Apply"), 16));
	Apply->SetIsEnabled(PreferenceSource != nullptr);
	Apply->OnClicked.AddDynamic(this, &ULocalSettingsWidget::ApplyPreferences);
	Buttons->AddChildToHorizontalBox(Apply)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	UButton* Close = WidgetTree->ConstructWidget<UButton>();
	Close->SetContent(MakeText(LOCTEXT("Close", "Close"), 16));
	Close->OnClicked.AddDynamic(this, &ULocalSettingsWidget::ClosePanel);
	UHorizontalBoxSlot* CloseSlot = Buttons->AddChildToHorizontalBox(Close);
	CloseSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	CloseSlot->SetPadding(FMargin(8, 0, 0, 0));
}

void ULocalSettingsWidget::UpdateNumbers(float ChangedValue)
{
	CameraValue->SetText(FText::Format(LOCTEXT("FovValue", "{0}°"), FText::AsNumber(FMath::RoundToInt(CameraFov->GetValue()))));
	SensitivityValue->SetText(FText::Format(LOCTEXT("SensitivityValue", "{0}x"), FText::AsNumber(MouseSensitivity->GetValue())));
	VolumeValue->SetText(FText::AsPercent(MasterVolume->GetValue()));
}

void ULocalSettingsWidget::ApplyPreferences()
{
	if (PreferenceSource)
	{
		FCountyLocalPreferences Preferences;
		Preferences.FieldOfViewDegrees = CameraFov->GetValue();
		Preferences.MouseSensitivity = MouseSensitivity->GetValue();
		Preferences.MasterVolume = MasterVolume->GetValue();
		Preferences.bInvertMouseY = InvertMouseY->IsChecked();
		PreferenceSource->ApplyAndSave(Preferences);
		StatusText->SetText(LOCTEXT("SettingsSaved", "Settings applied and saved."));
	}
}

void ULocalSettingsWidget::ClosePanel()
{
	OnCloseRequested.Broadcast();
}

#undef LOCTEXT_NAMESPACE
