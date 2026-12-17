// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "CountySimUI/MainMenuWidget.h"
#include "CountyActionButton.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/HorizontalBox.h"
#include "Components/WidgetSwitcher.h"
#include "Components/ComboBoxString.h"
#include "Components/Slider.h"
#include "Components/CheckBox.h"
#include "Components/EditableTextBox.h"
#include "Components/CanvasPanel.h"
#include "Components/Image.h"
#include "Blueprint/UserWidget.h"
#include "Components/SizeBox.h"
#include "Components/Overlay.h"
#include "Components/Border.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/Engine.h"
#include "TimerManager.h"

const TArray<float> UMainMenuWidget::SupportedFrameRateLimits = { 0.0f, 30.0f, 60.0f, 75.0f, 90.0f, 120.0f, 144.0f, 165.0f, 180.0f, 200.0f, 240.0f };

void UMainMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// Bind button events
	if (BtnContinue) BtnContinue->OnClicked.AddDynamic(this, &UMainMenuWidget::OnContinueClicked);
	if (BtnNewGame) BtnNewGame->OnClicked.AddDynamic(this, &UMainMenuWidget::OnNewGameClicked);
	if (BtnLoadGame) BtnLoadGame->OnClicked.AddDynamic(this, &UMainMenuWidget::OnLoadGameClicked);
	if (BtnMultiplayer) BtnMultiplayer->OnClicked.AddDynamic(this, &UMainMenuWidget::OnMultiplayerClicked);
	if (BtnSettings) BtnSettings->OnClicked.AddDynamic(this, &UMainMenuWidget::OnSettingsClicked);
	if (BtnQuit) BtnQuit->OnClicked.AddDynamic(this, &UMainMenuWidget::OnQuitClicked);

	if (BtnLoadGameConfirm) BtnLoadGameConfirm->OnClicked.AddDynamic(this, &UMainMenuWidget::OnLoadGameConfirmClicked);
	if (BtnLoadGameBack) BtnLoadGameBack->OnClicked.AddDynamic(this, &UMainMenuWidget::OnLoadGameBackClicked);

	if (BtnMultiplayerHost) BtnMultiplayerHost->OnClicked.AddDynamic(this, &UMainMenuWidget::OnMultiplayerHostClicked);
	if (BtnMultiplayerJoin) BtnMultiplayerJoin->OnClicked.AddDynamic(this, &UMainMenuWidget::OnMultiplayerJoinClicked);
	if (BtnMultiplayerBack) BtnMultiplayerBack->OnClicked.AddDynamic(this, &UMainMenuWidget::OnMultiplayerBackClicked);
	if (MultiplayerAddressInput) MultiplayerAddressInput->OnTextChanged.AddDynamic(this, &UMainMenuWidget::OnMultiplayerAddressChanged);

	if (BtnSettingsGraphics) BtnSettingsGraphics->OnClicked.AddDynamic(this, &UMainMenuWidget::OnSettingsGraphicsClicked);
	if (BtnSettingsAudio) BtnSettingsAudio->OnClicked.AddDynamic(this, &UMainMenuWidget::OnSettingsAudioClicked);
	if (BtnSettingsControls) BtnSettingsControls->OnClicked.AddDynamic(this, &UMainMenuWidget::OnSettingsControlsClicked);
	if (BtnSettingsGameplay) BtnSettingsGameplay->OnClicked.AddDynamic(this, &UMainMenuWidget::OnSettingsGameplayClicked);
	if (BtnSettingsBack) BtnSettingsBack->OnClicked.AddDynamic(this, &UMainMenuWidget::OnSettingsBackClicked);

	if (BtnGraphicsApply) BtnGraphicsApply->OnClicked.AddDynamic(this, &UMainMenuWidget::OnGraphicsApplyClicked);
	if (BtnGraphicsReset) BtnGraphicsReset->OnClicked.AddDynamic(this, &UMainMenuWidget::OnGraphicsResetClicked);
	if (BtnGraphicsBack) BtnGraphicsBack->OnClicked.AddDynamic(this, &UMainMenuWidget::OnGraphicsBackClicked);
	if (GraphicsQualityCombo) GraphicsQualityCombo->OnSelectionChanged.AddDynamic(this, &UMainMenuWidget::OnGraphicsQualityChanged);
	if (FrameRateLimitCombo) FrameRateLimitCombo->OnSelectionChanged.AddDynamic(this, &UMainMenuWidget::OnFrameRateLimitChanged);
	if (VSyncCheckBox) VSyncCheckBox->OnCheckStateChanged.AddDynamic(this, &UMainMenuWidget::OnVSyncChanged);
	if (RenderScaleSlider) RenderScaleSlider->OnValueChanged.AddDynamic(this, &UMainMenuWidget::OnRenderScaleChanged);

	if (BtnAudioApply) BtnAudioApply->OnClicked.AddDynamic(this, &UMainMenuWidget::OnAudioApplyClicked);
	if (BtnAudioReset) BtnAudioReset->OnClicked.AddDynamic(this, &UMainMenuWidget::OnAudioResetClicked);
	if (BtnAudioBack) BtnAudioBack->OnClicked.AddDynamic(this, &UMainMenuWidget::OnAudioBackClicked);
	if (MasterVolumeSlider) MasterVolumeSlider->OnValueChanged.AddDynamic(this, &UMainMenuWidget::OnMasterVolumeChanged);
	if (MusicVolumeSlider) MusicVolumeSlider->OnValueChanged.AddDynamic(this, &UMainMenuWidget::OnMusicVolumeChanged);
	if (SFXVolumeSlider) SFXVolumeSlider->OnValueChanged.AddDynamic(this, &UMainMenuWidget::OnSFXVolumeChanged);
	if (VoiceVolumeSlider) VoiceVolumeSlider->OnValueChanged.AddDynamic(this, &UMainMenuWidget::OnVoiceVolumeChanged);

	if (BtnControlsApply) BtnControlsApply->OnClicked.AddDynamic(this, &UMainMenuWidget::OnControlsApplyClicked);
	if (BtnControlsReset) BtnControlsReset->OnClicked.AddDynamic(this, &UMainMenuWidget::OnControlsResetClicked);
	if (BtnControlsBack) BtnControlsBack->OnClicked.AddDynamic(this, &UMainMenuWidget::OnControlsBackClicked);
	if (ControlSchemeCombo) ControlSchemeCombo->OnSelectionChanged.AddDynamic(this, &UMainMenuWidget::OnControlSchemeChanged);
	if (MouseSensitivitySlider) MouseSensitivitySlider->OnValueChanged.AddDynamic(this, &UMainMenuWidget::OnMouseSensitivityChanged);
	if (GamepadSensitivitySlider) GamepadSensitivitySlider->OnValueChanged.AddDynamic(this, &UMainMenuWidget::OnGamepadSensitivityChanged);
	if (InvertYAxisCheckBox) InvertYAxisCheckBox->OnCheckStateChanged.AddDynamic(this, &UMainMenuWidget::OnInvertYAxisChanged);

	if (BtnGameplayApply) BtnGameplayApply->OnClicked.AddDynamic(this, &UMainMenuWidget::OnGameplayApplyClicked);
	if (BtnGameplayReset) BtnGameplayReset->OnClicked.AddDynamic(this, &UMainMenuWidget::OnGameplayResetClicked);
	if (BtnGameplayBack) BtnGameplayBack->OnClicked.AddDynamic(this, &UMainMenuWidget::OnGameplayBackClicked);

	if (BtnConfirmQuitYes) BtnConfirmQuitYes->OnClicked.AddDynamic(this, &UMainMenuWidget::OnConfirmQuitYesClicked);
	if (BtnConfirmQuitNo) BtnConfirmQuitNo->OnClicked.AddDynamic(this, &UMainMenuWidget::OnConfirmQuitNoClicked);
}

void UMainMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// Load saved settings
	LoadSettings();

	// Populate combo boxes
	if (GraphicsQualityCombo)
	{
		GraphicsQualityCombo->ClearOptions();
		GraphicsQualityCombo->AddOption(TEXT("Low"));
		GraphicsQualityCombo->AddOption(TEXT("Medium"));
		GraphicsQualityCombo->AddOption(TEXT("High"));
		GraphicsQualityCombo->AddOption(TEXT("Epic"));
		GraphicsQualityCombo->AddOption(TEXT("Cinematic"));
	}

	if (FrameRateLimitCombo)
	{
		FrameRateLimitCombo->ClearOptions();
		for (float Limit : SupportedFrameRateLimits)
		{
			if (Limit == 0.0f)
				FrameRateLimitCombo->AddOption(TEXT("Unlimited"));
			else
				FrameRateLimitCombo->AddOption(FString::Printf(TEXT("%.0f FPS"), Limit));
		}
	}

	if (ControlSchemeCombo)
	{
		ControlSchemeCombo->ClearOptions();
		ControlSchemeCombo->AddOption(TEXT("Keyboard & Mouse"));
		ControlSchemeCombo->AddOption(TEXT("Gamepad"));
		ControlSchemeCombo->AddOption(TEXT("Touch"));
	}

	if (DifficultyCombo)
	{
		DifficultyCombo->ClearOptions();
		DifficultyCombo->AddOption(TEXT("Easy"));
		DifficultyCombo->AddOption(TEXT("Normal"));
		DifficultyCombo->AddOption(TEXT("Hard"));
		DifficultyCombo->AddOption(TEXT("Expert"));
	}

	// Set slider ranges
	if (RenderScaleSlider)
	{
		RenderScaleSlider->SetMinValue(50.0f);
		RenderScaleSlider->SetMaxValue(100.0f);
	}

	if (MasterVolumeSlider)
	{
		MasterVolumeSlider->SetMinValue(0.0f);
		MasterVolumeSlider->SetMaxValue(1.0f);
	}
	if (MusicVolumeSlider)
	{
		MusicVolumeSlider->SetMinValue(0.0f);
		MusicVolumeSlider->SetMaxValue(1.0f);
	}
	if (SFXVolumeSlider)
	{
		SFXVolumeSlider->SetMinValue(0.0f);
		SFXVolumeSlider->SetMaxValue(1.0f);
	}
	if (VoiceVolumeSlider)
	{
		VoiceVolumeSlider->SetMinValue(0.0f);
		VoiceVolumeSlider->SetMaxValue(1.0f);
	}
	if (MouseSensitivitySlider)
	{
		MouseSensitivitySlider->SetMinValue(0.1f);
		MouseSensitivitySlider->SetMaxValue(3.0f);
	}
	if (GamepadSensitivitySlider)
	{
		GamepadSensitivitySlider->SetMinValue(0.1f);
		GamepadSensitivitySlider->SetMaxValue(3.0f);
	}

	// Apply current settings to controls
	ApplyGraphicsSettingsToControls();
	ApplyAudioSettingsToControls();
	ApplyControlSettingsToControls();

	// Populate save slot list
	PopulateSaveSlotList();

	// Set initial screen
	SwitchToScreen(EMenuScreen::Main);

	// Update version text
	if (VersionText)
	{
		VersionText->SetText(FText::FromString(TEXT("Enterprise County v0.3.0")));
	}

	// Set focus to first button for gamepad navigation
	UpdateFocusableWidgets();
	SetFocusToCurrent();
}

FReply UMainMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();

	if (Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up)
	{
		NavigateUp();
		return FReply::Handled();
	}
	else if (Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down)
	{
		NavigateDown();
		return FReply::Handled();
	}
	else if (Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left)
	{
		NavigateLeft();
		return FReply::Handled();
	}
	else if (Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right)
	{
		NavigateRight();
		return FReply::Handled();
	}
	else if (Key == EKeys::Enter || Key == EKeys::Gamepad_FaceButton_Bottom || Key == EKeys::Virtual_Accept)
	{
		NavigateSelect();
		return FReply::Handled();
	}
	else if (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right || Key == EKeys::Virtual_Back)
	{
		NavigateBack();
		return FReply::Handled();
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UMainMenuWidget::SwitchToScreen(EMenuScreen NewScreen)
{
	// Add current screen to history if not going back
	if (NewScreen != EMenuScreen::Main && CurrentScreen != NewScreen)
	{
		ScreenHistory.Add(CurrentScreen);
	}

	CurrentScreen = NewScreen;

	// Update widget switcher
	if (ScreenSwitcher)
	{
		switch (NewScreen)
		{
		case EMenuScreen::Main:
			ScreenSwitcher->SetActiveWidget(ScreenMain);
			break;
		case EMenuScreen::LoadGame:
			ScreenSwitcher->SetActiveWidget(ScreenLoadGame);
			break;
		case EMenuScreen::Multiplayer:
			ScreenSwitcher->SetActiveWidget(ScreenMultiplayer);
			break;
		case EMenuScreen::Settings:
			ScreenSwitcher->SetActiveWidget(ScreenSettings);
			break;
		case EMenuScreen::SettingsGraphics:
			ScreenSwitcher->SetActiveWidget(ScreenSettingsGraphics);
			break;
		case EMenuScreen::SettingsAudio:
			ScreenSwitcher->SetActiveWidget(ScreenSettingsAudio);
			break;
		case EMenuScreen::SettingsControls:
			ScreenSwitcher->SetActiveWidget(ScreenSettingsControls);
			break;
		case EMenuScreen::SettingsGameplay:
			ScreenSwitcher->SetActiveWidget(ScreenSettingsGameplay);
			break;
		case EMenuScreen::ConfirmQuit:
			ScreenSwitcher->SetActiveWidget(ScreenConfirmQuit);
			break;
		}
	}

	// Update focusable widgets for new screen
	UpdateFocusableWidgets();
	SetFocusToCurrent();
}

void UMainMenuWidget::GoBack()
{
	if (ScreenHistory.Num() > 0)
	{
		EMenuScreen PreviousScreen = ScreenHistory.Pop();
		SwitchToScreen(PreviousScreen);
	}
	else
	{
		SwitchToScreen(EMenuScreen::Main);
	}
}

void UMainMenuWidget::UpdateFocusableWidgets()
{
	FocusableWidgets.Empty();
	CurrentFocusIndex = 0;

	switch (CurrentScreen)
	{
	case EMenuScreen::Main:
		if (BtnContinue) FocusableWidgets.Add(BtnContinue);
		if (BtnNewGame) FocusableWidgets.Add(BtnNewGame);
		if (BtnLoadGame) FocusableWidgets.Add(BtnLoadGame);
		if (BtnMultiplayer) FocusableWidgets.Add(BtnMultiplayer);
		if (BtnSettings) FocusableWidgets.Add(BtnSettings);
		if (BtnQuit) FocusableWidgets.Add(BtnQuit);
		break;

	case EMenuScreen::LoadGame:
		// Focusable widgets are the save slot entries (added in PopulateSaveSlotList)
		if (BtnLoadGameConfirm) FocusableWidgets.Add(BtnLoadGameConfirm);
		if (BtnLoadGameBack) FocusableWidgets.Add(BtnLoadGameBack);
		break;

	case EMenuScreen::Multiplayer:
		if (MultiplayerAddressInput) FocusableWidgets.Add(MultiplayerAddressInput);
		if (BtnMultiplayerHost) FocusableWidgets.Add(BtnMultiplayerHost);
		if (BtnMultiplayerJoin) FocusableWidgets.Add(BtnMultiplayerJoin);
		if (BtnMultiplayerBack) FocusableWidgets.Add(BtnMultiplayerBack);
		break;

	case EMenuScreen::Settings:
		if (BtnSettingsGraphics) FocusableWidgets.Add(BtnSettingsGraphics);
		if (BtnSettingsAudio) FocusableWidgets.Add(BtnSettingsAudio);
		if (BtnSettingsControls) FocusableWidgets.Add(BtnSettingsControls);
		if (BtnSettingsGameplay) FocusableWidgets.Add(BtnSettingsGameplay);
		if (BtnSettingsBack) FocusableWidgets.Add(BtnSettingsBack);
		break;

	case EMenuScreen::SettingsGraphics:
		if (GraphicsQualityCombo) FocusableWidgets.Add(GraphicsQualityCombo);
		if (FrameRateLimitCombo) FocusableWidgets.Add(FrameRateLimitCombo);
		if (VSyncCheckBox) FocusableWidgets.Add(VSyncCheckBox);
		if (RenderScaleSlider) FocusableWidgets.Add(RenderScaleSlider);
		if (BtnGraphicsApply) FocusableWidgets.Add(BtnGraphicsApply);
		if (BtnGraphicsReset) FocusableWidgets.Add(BtnGraphicsReset);
		if (BtnGraphicsBack) FocusableWidgets.Add(BtnGraphicsBack);
		break;

	case EMenuScreen::SettingsAudio:
		if (MasterVolumeSlider) FocusableWidgets.Add(MasterVolumeSlider);
		if (MusicVolumeSlider) FocusableWidgets.Add(MusicVolumeSlider);
		if (SFXVolumeSlider) FocusableWidgets.Add(SFXVolumeSlider);
		if (VoiceVolumeSlider) FocusableWidgets.Add(VoiceVolumeSlider);
		if (BtnAudioApply) FocusableWidgets.Add(BtnAudioApply);
		if (BtnAudioReset) FocusableWidgets.Add(BtnAudioReset);
		if (BtnAudioBack) FocusableWidgets.Add(BtnAudioBack);
		break;

	case EMenuScreen::SettingsControls:
		if (ControlSchemeCombo) FocusableWidgets.Add(ControlSchemeCombo);
		if (MouseSensitivitySlider) FocusableWidgets.Add(MouseSensitivitySlider);
		if (GamepadSensitivitySlider) FocusableWidgets.Add(GamepadSensitivitySlider);
		if (InvertYAxisCheckBox) FocusableWidgets.Add(InvertYAxisCheckBox);
		if (BtnControlsApply) FocusableWidgets.Add(BtnControlsApply);
		if (BtnControlsReset) FocusableWidgets.Add(BtnControlsReset);
		if (BtnControlsBack) FocusableWidgets.Add(BtnControlsBack);
		break;

	case EMenuScreen::SettingsGameplay:
		if (AutoSaveCheckBox) FocusableWidgets.Add(AutoSaveCheckBox);
		if (DifficultyCombo) FocusableWidgets.Add(DifficultyCombo);
		if (ShowHUDCheckBox) FocusableWidgets.Add(ShowHUDCheckBox);
		if (ShowMinimapCheckBox) FocusableWidgets.Add(ShowMinimapCheckBox);
		if (EnableTutorialsCheckBox) FocusableWidgets.Add(EnableTutorialsCheckBox);
		if (BtnGameplayApply) FocusableWidgets.Add(BtnGameplayApply);
		if (BtnGameplayReset) FocusableWidgets.Add(BtnGameplayReset);
		if (BtnGameplayBack) FocusableWidgets.Add(BtnGameplayBack);
		break;

	case EMenuScreen::ConfirmQuit:
		if (BtnConfirmQuitYes) FocusableWidgets.Add(BtnConfirmQuitYes);
		if (BtnConfirmQuitNo) FocusableWidgets.Add(BtnConfirmQuitNo);
		break;
	}
}

void UMainMenuWidget::SetFocusToCurrent()
{
	if (FocusableWidgets.IsValidIndex(CurrentFocusIndex))
	{
		FocusableWidgets[CurrentFocusIndex]->SetFocus();
	}
}

void UMainMenuWidget::NavigateUp()
{
	if (FocusableWidgets.Num() == 0) return;

	CurrentFocusIndex = (CurrentFocusIndex - 1 + FocusableWidgets.Num()) % FocusableWidgets.Num();
	SetFocusToCurrent();
}

void UMainMenuWidget::NavigateDown()
{
	if (FocusableWidgets.Num() == 0) return;

	CurrentFocusIndex = (CurrentFocusIndex + 1) % FocusableWidgets.Num();
	SetFocusToCurrent();
}

void UMainMenuWidget::NavigateLeft()
{
	// For sliders, decrease value
	if (FocusableWidgets.IsValidIndex(CurrentFocusIndex))
	{
		UWidget* Widget = FocusableWidgets[CurrentFocusIndex];
		if (USlider* Slider = Cast<USlider>(Widget))
		{
			Slider->SetValue(FMath::Clamp(Slider->GetValue() - 0.1f, Slider->GetMinValue(), Slider->GetMaxValue()));
		}
	}
}

void UMainMenuWidget::NavigateRight()
{
	// For sliders, increase value
	if (FocusableWidgets.IsValidIndex(CurrentFocusIndex))
	{
		UWidget* Widget = FocusableWidgets[CurrentFocusIndex];
		if (USlider* Slider = Cast<USlider>(Widget))
		{
			Slider->SetValue(FMath::Clamp(Slider->GetValue() + 0.1f, Slider->GetMinValue(), Slider->GetMaxValue()));
		}
	}
}

void UMainMenuWidget::NavigateSelect()
{
	if (FocusableWidgets.IsValidIndex(CurrentFocusIndex))
	{
		UWidget* Widget = FocusableWidgets[CurrentFocusIndex];
		if (UButton* Button = Cast<UButton>(Widget))
		{
			Button->OnClicked.Broadcast();
		}
		else if (UCheckBox* CheckBox = Cast<UCheckBox>(Widget))
		{
			CheckBox->SetIsChecked(!CheckBox->IsChecked());
		}
		else if (UComboBoxString* Combo = Cast<UComboBoxString>(Widget))
		{
			const int32 Count = Combo->GetOptionCount();
			if (Count > 0) Combo->SetSelectedIndex((Combo->GetSelectedIndex()+1) % Count);
		}
		else if (UEditableTextBox* TextBox = Cast<UEditableTextBox>(Widget))
		{
			TextBox->SetKeyboardFocus();
		}
	}
}

void UMainMenuWidget::NavigateBack()
{
	if (CurrentScreen == EMenuScreen::Main)
	{
		SwitchToScreen(EMenuScreen::ConfirmQuit);
	}
	else
	{
		GoBack();
	}
}

// Button event handlers
void UMainMenuWidget::OnContinueClicked()
{
	OnContinueGame.Broadcast();
}

void UMainMenuWidget::OnNewGameClicked()
{
	OnStartNewGame.Broadcast();
}

void UMainMenuWidget::OnLoadGameClicked()
{
	RefreshSaveSlotList();
	SwitchToScreen(EMenuScreen::LoadGame);
}

void UMainMenuWidget::OnMultiplayerClicked()
{
	SwitchToScreen(EMenuScreen::Multiplayer);
}

void UMainMenuWidget::OnSettingsClicked()
{
	SwitchToScreen(EMenuScreen::Settings);
}

void UMainMenuWidget::OnQuitClicked()
{
	SwitchToScreen(EMenuScreen::ConfirmQuit);
}

void UMainMenuWidget::OnLoadGameSlotSelected(int32 SlotIndex)
{
	SelectedSaveSlotIndex = SlotIndex;

	// Update selection visual (would need actual slot widgets)
	if (LoadGameSelectedInfo)
	{
		LoadGameSelectedInfo->SetText(FText::FromString(FString::Printf(TEXT("Slot %d selected"), SlotIndex + 1)));
	}
}

void UMainMenuWidget::OnLoadGameConfirmClicked()
{
	if (SelectedSaveSlotIndex >= 0)
	{
		FString SlotName = FString::Printf(TEXT("SaveSlot_%d"), SelectedSaveSlotIndex);
		OnLoadGame.Broadcast(SlotName);
	}
}

void UMainMenuWidget::OnLoadGameBackClicked()
{
	GoBack();
}

void UMainMenuWidget::OnMultiplayerHostClicked()
{
	FString Address = MultiplayerAddressInput ? MultiplayerAddressInput->GetText().ToString() : TEXT("");
	if (Address.IsEmpty())
	{
		Address = TEXT("7777"); // Default port
	}
	OnHostGame.Broadcast(Address);
	SetMultiplayerStatus(FText::FromString(TEXT("Hosting...")), false);
}

void UMainMenuWidget::OnMultiplayerJoinClicked()
{
	FString Address = MultiplayerAddressInput ? MultiplayerAddressInput->GetText().ToString() : TEXT("");
	if (Address.IsEmpty())
	{
		SetMultiplayerStatus(FText::FromString(TEXT("Enter a server address")), true);
		return;
	}
	OnJoinGame.Broadcast(Address);
	SetMultiplayerStatus(FText::FromString(TEXT("Connecting...")), false);
}

void UMainMenuWidget::OnMultiplayerBackClicked()
{
	GoBack();
}

void UMainMenuWidget::OnMultiplayerAddressChanged(const FText& Text)
{
	// Clear status when user types
	if (MultiplayerStatusText)
	{
		MultiplayerStatusText->SetText(FText::GetEmpty());
	}
}

void UMainMenuWidget::OnSettingsGraphicsClicked()
{
	SwitchToScreen(EMenuScreen::SettingsGraphics);
}

void UMainMenuWidget::OnSettingsAudioClicked()
{
	SwitchToScreen(EMenuScreen::SettingsAudio);
}

void UMainMenuWidget::OnSettingsControlsClicked()
{
	SwitchToScreen(EMenuScreen::SettingsControls);
}

void UMainMenuWidget::OnSettingsGameplayClicked()
{
	SwitchToScreen(EMenuScreen::SettingsGameplay);
}

void UMainMenuWidget::OnSettingsBackClicked()
{
	GoBack();
}

void UMainMenuWidget::OnGraphicsApplyClicked()
{
	SaveSettings();
	SetMultiplayerStatus(FText::FromString(TEXT("Graphics settings applied")), false);
}

void UMainMenuWidget::OnGraphicsResetClicked()
{
	ResetSettingsToDefaults();
	ApplyGraphicsSettingsToControls();
}

void UMainMenuWidget::OnGraphicsBackClicked()
{
	GoBack();
}

void UMainMenuWidget::OnGraphicsQualityChanged(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	// Quality change handled on Apply
}

void UMainMenuWidget::OnFrameRateLimitChanged(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	// Frame rate change handled on Apply
}

void UMainMenuWidget::OnVSyncChanged(bool bChecked)
{
	// VSync change handled on Apply
}

void UMainMenuWidget::OnRenderScaleChanged(float Value)
{
	if (RenderScaleValueText)
	{
		RenderScaleValueText->SetText(FText::FromString(FString::Printf(TEXT("%.0f%%"), Value)));
	}
}

void UMainMenuWidget::OnAudioApplyClicked()
{
	SaveSettings();
	SetMultiplayerStatus(FText::FromString(TEXT("Audio settings applied")), false);
}

void UMainMenuWidget::OnAudioResetClicked()
{
	ResetSettingsToDefaults();
	ApplyAudioSettingsToControls();
}

void UMainMenuWidget::OnAudioBackClicked()
{
	GoBack();
}

void UMainMenuWidget::OnMasterVolumeChanged(float Value)
{
	if (MasterVolumeValueText)
	{
		MasterVolumeValueText->SetText(FText::FromString(FString::Printf(TEXT("%.0f%%"), Value * 100.0f)));
	}
}

void UMainMenuWidget::OnMusicVolumeChanged(float Value)
{
	if (MusicVolumeValueText)
	{
		MusicVolumeValueText->SetText(FText::FromString(FString::Printf(TEXT("%.0f%%"), Value * 100.0f)));
	}
}

void UMainMenuWidget::OnSFXVolumeChanged(float Value)
{
	if (SFXVolumeValueText)
	{
		SFXVolumeValueText->SetText(FText::FromString(FString::Printf(TEXT("%.0f%%"), Value * 100.0f)));
	}
}

void UMainMenuWidget::OnVoiceVolumeChanged(float Value)
{
	if (VoiceVolumeValueText)
	{
		VoiceVolumeValueText->SetText(FText::FromString(FString::Printf(TEXT("%.0f%%"), Value * 100.0f)));
	}
}

void UMainMenuWidget::OnControlsApplyClicked()
{
	SaveSettings();
	SetMultiplayerStatus(FText::FromString(TEXT("Control settings applied")), false);
}

void UMainMenuWidget::OnControlsResetClicked()
{
	ResetSettingsToDefaults();
	ApplyControlSettingsToControls();
}

void UMainMenuWidget::OnControlsBackClicked()
{
	GoBack();
}

void UMainMenuWidget::OnControlSchemeChanged(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	// Control scheme change handled on Apply
}

void UMainMenuWidget::OnMouseSensitivityChanged(float Value)
{
	if (MouseSensitivityValueText)
	{
		MouseSensitivityValueText->SetText(FText::FromString(FString::Printf(TEXT("%.1f"), Value)));
	}
}

void UMainMenuWidget::OnGamepadSensitivityChanged(float Value)
{
	if (GamepadSensitivityValueText)
	{
		GamepadSensitivityValueText->SetText(FText::FromString(FString::Printf(TEXT("%.1f"), Value)));
	}
}

void UMainMenuWidget::OnInvertYAxisChanged(bool bChecked)
{
	// Invert Y change handled on Apply
}

void UMainMenuWidget::OnGameplayApplyClicked()
{
	SaveSettings();
	SetMultiplayerStatus(FText::FromString(TEXT("Gameplay settings applied")), false);
}

void UMainMenuWidget::OnGameplayResetClicked()
{
	ResetSettingsToDefaults();
	ApplyControlSettingsToControls(); // Gameplay settings don't have separate controls yet
}

void UMainMenuWidget::OnGameplayBackClicked()
{
	GoBack();
}

void UMainMenuWidget::OnConfirmQuitYesClicked()
{
	OnQuitGame.Broadcast();
}

void UMainMenuWidget::OnConfirmQuitNoClicked()
{
	GoBack();
}

void UMainMenuWidget::PopulateSaveSlotList()
{
	if (!LoadGameSlotList) return;

	LoadGameSlotList->ClearChildren();

	// Create dummy save slots for demonstration
	// In production, this would query the actual save system
	for (int32 i = 0; i < 5; ++i)
	{
		FSaveSlotInfo SlotInfo;
		SlotInfo.SlotName = FString::Printf(TEXT("SaveSlot_%d"), i);
		SlotInfo.SaveTime = FDateTime::Now() - FTimespan::FromDays(i + 1);
		SlotInfo.PlayTime = FString::Printf(TEXT("%dh %dm"), 10 + i * 2, 30 + i * 15);
		SlotInfo.Location = FString::Printf(TEXT("Enterprise County - Sector %d"), i + 1);
		SlotInfo.CharacterName = FString::Printf(TEXT("Player %d"), i + 1);
		SlotInfo.Level = 1 + i;
		SlotInfo.bIsValid = (i < 3); // First 3 slots have valid saves

		// Create a simple button for each slot
		UCountyActionButton* SlotButton = NewObject<UCountyActionButton>(this);
		if (SlotButton)
		{
			SlotButton->SetVisibility(ESlateVisibility::Visible);
			
			// Create text for the slot
			UTextBlock* SlotText = NewObject<UTextBlock>(SlotButton);
			if (SlotText)
			{
				FString DisplayText = SlotInfo.bIsValid 
					? FString::Printf(TEXT("%s\n%s | %s | Lv.%d"), *SlotInfo.SlotName, *SlotInfo.PlayTime, *SlotInfo.Location, SlotInfo.Level)
					: FString::Printf(TEXT("%s\n[Empty]"), *SlotInfo.SlotName);
				SlotText->SetText(FText::FromString(DisplayText));
				SlotText->SetJustification(ETextJustify::Center);
				SlotButton->AddChild(SlotText);
			}

			SlotButton->SetAction([this, i]() { OnLoadGameSlotSelected(i); });
			
			LoadGameSlotList->AddChild(SlotButton);
			
			// Add to focusable widgets
			FocusableWidgets.Add(SlotButton);
		}
	}
}

void UMainMenuWidget::RefreshSaveSlotList()
{
	PopulateSaveSlotList();
}

void UMainMenuWidget::SetMultiplayerStatus(const FText& StatusText, bool bIsError)
{
	if (MultiplayerStatusText)
	{
		MultiplayerStatusText->SetText(StatusText);
		if (bIsError)
		{
			MultiplayerStatusText->SetColorAndOpacity(FSlateColor(FLinearColor::Red));
		}
		else
		{
			MultiplayerStatusText->SetColorAndOpacity(FSlateColor(FLinearColor::Green));
		}
	}
}

void UMainMenuWidget::ApplyGraphicsSettingsToControls()
{
	UGameUserSettings* UserSettings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!UserSettings) return;

	// Quality
	if (GraphicsQualityCombo)
	{
		int32 QualityIndex = UserSettings->GetOverallScalabilityLevel();
		GraphicsQualityCombo->SetSelectedIndex(QualityIndex);
	}

	// Frame rate limit
	if (FrameRateLimitCombo)
	{
		float FrameRateLimit = UserSettings->GetFrameRateLimit();
		int32 ClosestIndex = 0;
		float MinDiff = FLT_MAX;
		for (int32 i = 0; i < SupportedFrameRateLimits.Num(); ++i)
		{
			float Diff = FMath::Abs(SupportedFrameRateLimits[i] - FrameRateLimit);
			if (Diff < MinDiff)
			{
				MinDiff = Diff;
				ClosestIndex = i;
			}
		}
		FrameRateLimitCombo->SetSelectedIndex(ClosestIndex);
	}

	// VSync
	if (VSyncCheckBox)
	{
		VSyncCheckBox->SetIsChecked(UserSettings->IsVSyncEnabled());
	}

	// Render scale
	if (RenderScaleSlider)
	{
		float RenderScale = UserSettings->GetScreenResolution().X > 0
			? UserSettings->GetScreenResolution().X / 1920.0f * 100.0f
			: 100.0f;
		RenderScale = FMath::Clamp(RenderScale, 50.0f, 100.0f);
		RenderScaleSlider->SetValue(RenderScale);
		if (RenderScaleValueText)
		{
			RenderScaleValueText->SetText(FText::FromString(FString::Printf(TEXT("%.0f%%"), RenderScale)));
		}
	}
}

void UMainMenuWidget::ApplyAudioSettingsToControls()
{
	// Audio settings would be loaded from a config file or GameUserSettings
	// For now, set defaults
	if (MasterVolumeSlider) { MasterVolumeSlider->SetValue(1.0f); OnMasterVolumeChanged(1.0f); }
	if (MusicVolumeSlider) { MusicVolumeSlider->SetValue(0.8f); OnMusicVolumeChanged(0.8f); }
	if (SFXVolumeSlider) { SFXVolumeSlider->SetValue(1.0f); OnSFXVolumeChanged(1.0f); }
	if (VoiceVolumeSlider) { VoiceVolumeSlider->SetValue(0.7f); OnVoiceVolumeChanged(0.7f); }
}

void UMainMenuWidget::ApplyControlSettingsToControls()
{
	// Control settings defaults
	if (ControlSchemeCombo) ControlSchemeCombo->SetSelectedIndex(0);
	if (MouseSensitivitySlider) { MouseSensitivitySlider->SetValue(1.0f); OnMouseSensitivityChanged(1.0f); }
	if (GamepadSensitivitySlider) { GamepadSensitivitySlider->SetValue(1.0f); OnGamepadSensitivityChanged(1.0f); }
	if (InvertYAxisCheckBox) InvertYAxisCheckBox->SetIsChecked(false);
}

void UMainMenuWidget::SaveSettings()
{
	UGameUserSettings* UserSettings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!UserSettings) return;

	// Graphics
	if (GraphicsQualityCombo)
	{
		UserSettings->SetOverallScalabilityLevel(GraphicsQualityCombo->GetSelectedIndex());
	}
	if (FrameRateLimitCombo && FrameRateLimitCombo->GetSelectedIndex() < SupportedFrameRateLimits.Num())
	{
		UserSettings->SetFrameRateLimit(SupportedFrameRateLimits[FrameRateLimitCombo->GetSelectedIndex()]);
	}
	if (VSyncCheckBox)
	{
		UserSettings->SetVSyncEnabled(VSyncCheckBox->IsChecked());
	}
	// Render scale would require screen resolution change

	UserSettings->ApplySettings(true);
}

void UMainMenuWidget::LoadSettings()
{
	ApplyGraphicsSettingsToControls();
	ApplyAudioSettingsToControls();
	ApplyControlSettingsToControls();
}

void UMainMenuWidget::ResetSettingsToDefaults()
{
	UGameUserSettings* UserSettings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!UserSettings) return;

	UserSettings->SetOverallScalabilityLevel(3); // High
	UserSettings->SetFrameRateLimit(0.0f); // Unlimited
	UserSettings->SetVSyncEnabled(false);
	UserSettings->ApplySettings(true);

	ApplyGraphicsSettingsToControls();
	ApplyAudioSettingsToControls();
	ApplyControlSettingsToControls();
}