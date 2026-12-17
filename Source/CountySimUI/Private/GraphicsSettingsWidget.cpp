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
#include "Components/ScrollBox.h"
#include "Components/Slider.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "CountyGraphicsSettings"

namespace GraphicsSettingsUI
{
	constexpr double DisplayPreviewSeconds = 12.0;
	constexpr EWindowMode::Type DisplayModes[] = {EWindowMode::Windowed, EWindowMode::WindowedFullscreen, EWindowMode::Fullscreen};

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

bool UGraphicsSettingsWidget::StageDisplayOptions(UGameUserSettings* Settings, const FIntPoint Resolution, const EWindowMode::Type Mode)
{
	if (!Settings || Resolution.X <= 0 || Resolution.Y <= 0
		|| (Mode != EWindowMode::Windowed && Mode != EWindowMode::WindowedFullscreen && Mode != EWindowMode::Fullscreen))
	{
		return false;
	}
	Settings->SetFullscreenMode(Mode);
	Settings->SetScreenResolution(Resolution);
	return true;
}

void UGraphicsSettingsWidget::NativeConstruct()
{
	Super::NativeConstruct();

	UserSettings = UGameUserSettings::GetGameUserSettings();
#if WITH_EDITOR
	bAllowDisplayPreview = GetWorld() && GetWorld()->WorldType != EWorldType::PIE;
#else
	bAllowDisplayPreview = true;
#endif
	if (!SettingsFields)
	{
		BuildMenu();
	}
	LoadCurrentSettings();
	SetIsFocusable(true);
	if (!bAllowDisplayPreview && StatusText)
	{
		StatusText->SetText(LOCTEXT("PIEDisplayPreview", "Display mode changes are available in a standalone game."));
	}
}

void UGraphicsSettingsWidget::NativeDestruct()
{
	FinishDisplayPreview(false);
	Super::NativeDestruct();
}

FReply UGraphicsSettingsWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		if (DisplayPreviewDeadline > 0.0)
		{
			FinishDisplayPreview(false);
		}
		else
		{
			CloseGraphicsSettings();
		}
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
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
	CardSize->SetWidthOverride(600.0f);
	UCanvasPanelSlot* CardCanvasSlot = RootCanvas->AddChildToCanvas(CardSize);
	CardCanvasSlot->SetAnchors(FAnchors(0.5f, 0.10f, 0.5f, 0.90f));
	CardCanvasSlot->SetAlignment(FVector2D(0.5f, 0.0f));
	CardCanvasSlot->SetOffsets(FMargin(0.0f, 0.0f, 600.0f, 0.0f));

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
		MakeText(TEXT("SettingsTitle"), LOCTEXT("Graphics", "Display and graphics"), 30, GraphicsSettingsUI::PrimaryTextColor));
	TitleSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 3.0f));

	SettingsFields = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("SettingsFields"));
	UVerticalBoxSlot* SettingsFieldsSlot = Content->AddChildToVerticalBox(SettingsFields);
	SettingsFieldsSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	SettingsFieldsSlot->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 12.0f));

	UVerticalBox* Fields = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("SettingsRows"));
	SettingsFields->AddChild(Fields);
	auto AddComboRow = [this, Fields, &MakeText](const FName RowName, const FText& Label)
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), *FString::Printf(TEXT("%sRow"), *RowName.ToString()));
		UVerticalBoxSlot* RowSlot = Fields->AddChildToVerticalBox(Row);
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

	DisplayModeCombo = AddComboRow(TEXT("DisplayMode"), LOCTEXT("DisplayMode", "Display mode"));
	DisplayModeCombo->AddOption(LOCTEXT("Windowed", "Windowed").ToString());
	DisplayModeCombo->AddOption(LOCTEXT("Borderless", "Borderless").ToString());
	DisplayModeCombo->AddOption(LOCTEXT("Fullscreen", "Fullscreen").ToString());
	DisplayModeCombo->SetIsEnabled(bAllowDisplayPreview);
	DisplayModeCombo->OnSelectionChanged.AddDynamic(this, &UGraphicsSettingsWidget::HandleDisplayModeSelection);
	ResolutionCombo = AddComboRow(TEXT("Resolution"), LOCTEXT("Resolution", "Resolution"));

	const TArray<FText> QualityNames = {LOCTEXT("Low", "Low"), LOCTEXT("Medium", "Medium"), LOCTEXT("High", "High"),
		LOCTEXT("Epic", "Epic"), LOCTEXT("Cinematic", "Cinematic")};
	QualityCombo = AddComboRow(TEXT("Quality"), LOCTEXT("QualityPreset", "Quality preset"));
	TextureCombo = AddComboRow(TEXT("Texture"), LOCTEXT("TextureQuality", "Textures"));
	ShadowCombo = AddComboRow(TEXT("Shadow"), LOCTEXT("ShadowQuality", "Shadows"));
	AntiAliasingCombo = AddComboRow(TEXT("AntiAliasing"), LOCTEXT("AntiAliasingQuality", "Anti-aliasing"));
	ViewDistanceCombo = AddComboRow(TEXT("ViewDistance"), LOCTEXT("ViewDistanceQuality", "View distance"));
	for (UComboBoxString* Combo : {QualityCombo.Get(), TextureCombo.Get(), ShadowCombo.Get(), AntiAliasingCombo.Get(), ViewDistanceCombo.Get()})
	{
		for (const FText& Name : QualityNames)
		{
			Combo->AddOption(Name.ToString());
		}
		if (Combo != QualityCombo)
		{
			Combo->OnSelectionChanged.AddDynamic(this, &UGraphicsSettingsWidget::HandleIndividualQualitySelection);
		}
	}
	QualityCombo->AddOption(LOCTEXT("Custom", "Custom").ToString());
	QualityCombo->OnSelectionChanged.AddDynamic(this, &UGraphicsSettingsWidget::HandlePresetSelection);

	FrameRateCombo = AddComboRow(TEXT("FrameRate"), FText::FromString(TEXT("Frame rate limit")));
	for (const float FrameRateLimit : GetSupportedFrameRateLimits())
	{
		const FString OptionLabel = FrameRateLimit <= 0.0f
			? TEXT("Unlimited")
			: FString::Printf(TEXT("%.0f FPS"), FrameRateLimit);
		FrameRateCombo->AddOption(OptionLabel);
	}

	UHorizontalBox* ScaleRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("RenderScaleRow"));
	UVerticalBoxSlot* ScaleRowSlot = Fields->AddChildToVerticalBox(ScaleRow);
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
	UVerticalBoxSlot* VSyncRowSlot = Fields->AddChildToVerticalBox(VSyncRow);
	VSyncRowSlot->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 8.0f));
	USizeBox* VSyncLabelSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("VSyncLabelSize"));
	VSyncLabelSize->SetWidthOverride(185.0f);
	VSyncLabelSize->SetContent(MakeText(TEXT("VSyncLabel"), FText::FromString(TEXT("Vertical sync")), 16, GraphicsSettingsUI::PrimaryTextColor));
	VSyncRow->AddChildToHorizontalBox(VSyncLabelSize);
	VSyncCheckBox = WidgetTree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass(), TEXT("VSyncCheckBox"));
	VSyncRow->AddChildToHorizontalBox(VSyncCheckBox);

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

	UButton* ApplyButton = AddButton(TEXT("ApplyButton"), LOCTEXT("Apply", "Apply"), GraphicsSettingsUI::AccentColor);
	ApplyButtonText = Cast<UTextBlock>(ApplyButton->GetContent());
	ApplyButton->OnClicked.AddDynamic(this, &UGraphicsSettingsWidget::ApplyGraphicsSettings);
	UButton* ResetButton = AddButton(TEXT("ResetButton"), LOCTEXT("Reset", "Reset"), FLinearColor(0.12f, 0.16f, 0.22f, 1.0f));
	ResetButtonText = Cast<UTextBlock>(ResetButton->GetContent());
	ResetButton->OnClicked.AddDynamic(this, &UGraphicsSettingsWidget::ResetGraphicsSettings);
	UButton* CloseButton = AddButton(TEXT("CloseButton"), LOCTEXT("Close", "Close"), FLinearColor(0.12f, 0.16f, 0.22f, 1.0f));
	CloseButton->OnClicked.AddDynamic(this, &UGraphicsSettingsWidget::CloseGraphicsSettings);
}

void UGraphicsSettingsWidget::LoadCurrentSettings()
{
	if (!UserSettings || !QualityCombo || !FrameRateCombo || !VSyncCheckBox || !RenderScaleSlider)
	{
		return;
	}

	TGuardValue<bool> UpdatingControls(bUpdatingControls, true);
	const int32 Quality = UserSettings->GetOverallScalabilityLevel();
	QualityCombo->SetSelectedIndex(Quality >= 0 && Quality <= 4 ? Quality : 5);
	TextureCombo->SetSelectedIndex(FMath::Clamp(UserSettings->GetTextureQuality(), 0, 4));
	ShadowCombo->SetSelectedIndex(FMath::Clamp(UserSettings->GetShadowQuality(), 0, 4));
	AntiAliasingCombo->SetSelectedIndex(FMath::Clamp(UserSettings->GetAntiAliasingQuality(), 0, 4));
	ViewDistanceCombo->SetSelectedIndex(FMath::Clamp(UserSettings->GetViewDistanceQuality(), 0, 4));
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(GraphicsSettingsUI::DisplayModes); ++Index)
	{
		if (GraphicsSettingsUI::DisplayModes[Index] == UserSettings->GetFullscreenMode())
		{
			DisplayModeCombo->SetSelectedIndex(Index);
			break;
		}
	}
	RefreshResolutionOptions(UserSettings->GetScreenResolution());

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

EWindowMode::Type UGraphicsSettingsWidget::GetSelectedDisplayMode() const
{
	const int32 Index = DisplayModeCombo ? DisplayModeCombo->GetSelectedIndex() : 0;
	return GraphicsSettingsUI::DisplayModes[FMath::Clamp(Index, 0, 2)];
}

void UGraphicsSettingsWidget::RefreshResolutionOptions(FIntPoint PreferredResolution)
{
	ResolutionOptions.Reset();
	ResolutionCombo->ClearOptions();
	const EWindowMode::Type Mode = GetSelectedDisplayMode();
	if (Mode == EWindowMode::WindowedFullscreen)
	{
		const FIntPoint Desktop = UserSettings->GetDesktopResolution();
		ResolutionOptions.Add(Desktop.X > 0 && Desktop.Y > 0 ? Desktop : UserSettings->GetScreenResolution());
		PreferredResolution = ResolutionOptions[0];
	}
	else if (Mode == EWindowMode::Fullscreen)
	{
		UKismetSystemLibrary::GetSupportedFullscreenResolutions(ResolutionOptions);
	}
	else
	{
		UKismetSystemLibrary::GetConvenientWindowedResolutions(ResolutionOptions);
	}

	const FIntPoint Current = UserSettings->GetScreenResolution();
	if (Mode == UserSettings->GetFullscreenMode() && Current.X > 0 && Current.Y > 0)
	{
		ResolutionOptions.AddUnique(Current);
	}
	ResolutionOptions.RemoveAll([](const FIntPoint Resolution) { return Resolution.X <= 0 || Resolution.Y <= 0; });
	ResolutionOptions.Sort([](const FIntPoint A, const FIntPoint B) { return A.X == B.X ? A.Y < B.Y : A.X < B.X; });

	for (const FIntPoint Resolution : ResolutionOptions)
	{
		ResolutionCombo->AddOption(FString::Printf(TEXT("%d x %d"), Resolution.X, Resolution.Y));
	}
	const int32 PreferredIndex = ResolutionOptions.IndexOfByKey(PreferredResolution);
	if (!ResolutionOptions.IsEmpty())
	{
		ResolutionCombo->SetSelectedIndex(PreferredIndex != INDEX_NONE ? PreferredIndex : ResolutionOptions.Num() - 1);
	}
	ResolutionCombo->SetIsEnabled(bAllowDisplayPreview && Mode != EWindowMode::WindowedFullscreen && !ResolutionOptions.IsEmpty());
}

void UGraphicsSettingsWidget::HandleDisplayModeSelection(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	if (!bUpdatingControls && UserSettings)
	{
		const int32 CurrentIndex = ResolutionCombo->GetSelectedIndex();
		const FIntPoint PreferredResolution = ResolutionOptions.IsValidIndex(CurrentIndex)
			? ResolutionOptions[CurrentIndex] : UserSettings->GetScreenResolution();
		RefreshResolutionOptions(PreferredResolution);
	}
}

void UGraphicsSettingsWidget::HandlePresetSelection(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	const int32 Preset = QualityCombo->GetSelectedIndex();
	if (!bUpdatingControls && Preset >= 0 && Preset <= 4)
	{
		TGuardValue<bool> UpdatingControls(bUpdatingControls, true);
		for (UComboBoxString* Combo : {TextureCombo.Get(), ShadowCombo.Get(), AntiAliasingCombo.Get(), ViewDistanceCombo.Get()})
		{
			Combo->SetSelectedIndex(Preset);
		}
	}
}

void UGraphicsSettingsWidget::HandleIndividualQualitySelection(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	if (!bUpdatingControls)
	{
		QualityCombo->SetSelectedIndex(5);
	}
}

void UGraphicsSettingsWidget::ApplyGraphicsSettings()
{
	if (!UserSettings)
	{
		return;
	}
	if (DisplayPreviewDeadline > 0.0)
	{
		FinishDisplayPreview(true);
		return;
	}

	const int32 ResolutionIndex = ResolutionCombo->GetSelectedIndex();
	const EWindowMode::Type Mode = GetSelectedDisplayMode();
	const FIntPoint CurrentResolution = UserSettings->GetScreenResolution();
	if (bAllowDisplayPreview && ResolutionOptions.IsValidIndex(ResolutionIndex)
		&& (UserSettings->GetFullscreenMode() != Mode || CurrentResolution != ResolutionOptions[ResolutionIndex]))
	{
		UserSettings->ConfirmVideoMode();
		if (StageDisplayOptions(UserSettings, ResolutionOptions[ResolutionIndex], Mode))
		{
			UserSettings->ApplyResolutionSettings(false);
			DisplayPreviewDeadline = FPlatformTime::Seconds() + GraphicsSettingsUI::DisplayPreviewSeconds;
			DisplayPreviewTicker = FTSTicker::GetCoreTicker().AddTicker(
				FTickerDelegate::CreateUObject(this, &UGraphicsSettingsWidget::TickDisplayPreview), 0.25f);
			RefreshConfirmationControls();
			TickDisplayPreview(0.0f);
			return;
		}
	}
	if (bAllowDisplayPreview && UserSettings->GetFullscreenMode() != Mode)
	{
		StatusText->SetText(LOCTEXT("UnsupportedDisplayMode", "No compatible resolution was found for this display mode."));
		return;
	}
	CommitGraphicsSettings();
}

void UGraphicsSettingsWidget::CommitGraphicsSettings()
{
	const int32 QualityIndex = QualityCombo->GetSelectedIndex();
	if (QualityIndex >= 0 && QualityIndex <= 4)
	{
		UserSettings->SetOverallScalabilityLevel(QualityIndex);
	}
	UserSettings->SetTextureQuality(TextureCombo->GetSelectedIndex());
	UserSettings->SetShadowQuality(ShadowCombo->GetSelectedIndex());
	UserSettings->SetAntiAliasingQuality(AntiAliasingCombo->GetSelectedIndex());
	UserSettings->SetViewDistanceQuality(ViewDistanceCombo->GetSelectedIndex());
	SetFramePacingOptions(UserSettings, FrameRateCombo->GetSelectedIndex(), VSyncCheckBox->IsChecked());
	UserSettings->SetResolutionScaleNormalized(RenderScaleSlider->GetValue());
	UserSettings->ApplyNonResolutionSettings();
	UserSettings->SaveSettings();
	LoadCurrentSettings();
	StatusText->SetText(LOCTEXT("SettingsSaved", "Settings applied and saved."));
}

void UGraphicsSettingsWidget::RefreshConfirmationControls()
{
	const bool bPreviewing = DisplayPreviewDeadline > 0.0;
	SettingsFields->SetIsEnabled(!bPreviewing);
	ApplyButtonText->SetText(bPreviewing ? LOCTEXT("KeepDisplayMode", "Keep display mode") : LOCTEXT("Apply", "Apply"));
	ResetButtonText->SetText(bPreviewing ? LOCTEXT("RevertDisplayMode", "Revert") : LOCTEXT("Reset", "Reset"));
}

void UGraphicsSettingsWidget::FinishDisplayPreview(const bool bKeepChanges)
{
	if (DisplayPreviewDeadline <= 0.0)
	{
		return;
	}

	DisplayPreviewDeadline = 0.0;
	if (DisplayPreviewTicker.IsValid())
	{
		FTSTicker::RemoveTicker(DisplayPreviewTicker);
		DisplayPreviewTicker.Reset();
	}
	RefreshConfirmationControls();
	if (bKeepChanges)
	{
		UserSettings->ConfirmVideoMode();
		CommitGraphicsSettings();
	}
	else
	{
		UserSettings->RevertVideoMode();
		UserSettings->ApplyResolutionSettings(false);
		LoadCurrentSettings();
		StatusText->SetText(LOCTEXT("DisplayModeRestored", "Previous display mode restored."));
	}
}

bool UGraphicsSettingsWidget::TickDisplayPreview(float DeltaSeconds)
{
	const double Remaining = DisplayPreviewDeadline - FPlatformTime::Seconds();
	if (Remaining <= 0.0)
	{
		DisplayPreviewTicker.Reset();
		FinishDisplayPreview(false);
		return false;
	}
	StatusText->SetText(FText::Format(LOCTEXT("DisplayModeCountdown", "Keep this display mode? Reverting in {0} seconds."),
		FText::AsNumber(FMath::CeilToInt(Remaining))));
	return true;
}

void UGraphicsSettingsWidget::ResetGraphicsSettings()
{
	if (DisplayPreviewDeadline > 0.0)
	{
		FinishDisplayPreview(false);
		return;
	}
	if (!UserSettings)
	{
		return;
	}

	LoadCurrentSettings();
	QualityCombo->SetSelectedIndex(2);
	FrameRateCombo->SetSelectedIndex(2);
	VSyncCheckBox->SetIsChecked(false);
	RenderScaleSlider->SetValue(1.0f);
	CommitGraphicsSettings();
}

void UGraphicsSettingsWidget::CloseGraphicsSettings()
{
	FinishDisplayPreview(false);
	OnCloseRequested.Broadcast();
}

#undef LOCTEXT_NAMESPACE
