// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MainMenuWidget.generated.h"

class UButton;
class UTextBlock;
class UVerticalBox;
class UHorizontalBox;
class UWidgetSwitcher;
class UComboBoxString;
class USlider;
class UCheckBox;
class UEditableTextBox;
class UCanvasPanel;
class UImage;
class UUserWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMainMenuStartNewGame);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMainMenuContinueGame);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMainMenuLoadGame, const FString&, SaveSlotName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMainMenuHostGame, const FString&, ServerAddress);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMainMenuJoinGame, const FString&, ServerAddress);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMainMenuQuitGame);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMainMenuOpenSettings);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMainMenuCloseSettings);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMainMenuBackToMain);

/**
 * Polished main menu with cinematic county background.
 * Supports Continue, New Game, Load Game, Multiplayer, Settings, Quit.
 * Keyboard, mouse, and controller navigation.
 */
UCLASS()
class COUNTYSIMUI_API UMainMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	virtual void NativeOnInitialized() override;
	virtual bool NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	/** Called when player wants to start a new game */
	UPROPERTY(BlueprintAssignable, Category = "Main Menu")
	FMainMenuStartNewGame OnStartNewGame;

	/** Called when player wants to continue the most recent save */
	UPROPERTY(BlueprintAssignable, Category = "Main Menu")
	FMainMenuContinueGame OnContinueGame;

	/** Called when player selects a save slot to load */
	UPROPERTY(BlueprintAssignable, Category = "Main Menu")
	FMainMenuLoadGame OnLoadGame;

	/** Called when player hosts a multiplayer game */
	UPROPERTY(BlueprintAssignable, Category = "Main Menu")
	FMainMenuHostGame OnHostGame;

	/** Called when player joins a multiplayer game */
	UPROPERTY(BlueprintAssignable, Category = "Main Menu")
	FMainMenuJoinGame OnJoinGame;

	/** Called when player quits the game */
	UPROPERTY(BlueprintAssignable, Category = "Main Menu")
	FMainMenuQuitGame OnQuitGame;

	/** Called when player opens settings */
	UPROPERTY(BlueprintAssignable, Category = "Main Menu")
	FMainMenuOpenSettings OnOpenSettings;

	/** Called when player closes settings */
	UPROPERTY(BlueprintAssignable, Category = "Main Menu")
	FMainMenuCloseSettings OnCloseSettings;

	/** Called when player navigates back to main menu from sub-menus */
	UPROPERTY(BlueprintAssignable, Category = "Main Menu")
	FMainMenuBackToMain OnBackToMain;

	/** Refresh the save slot list in the Load Game menu */
	void RefreshSaveSlotList();

	/** Set the connection status text in multiplayer menu */
	void SetMultiplayerStatus(const FText& StatusText, bool bIsError = false);

	/** Set the currently selected save slot index */
	void SetSelectedSaveSlot(int32 Index);

	/** Get the currently selected save slot index */
	int32 GetSelectedSaveSlot() const { return SelectedSaveSlotIndex; }

	/** Apply current graphics settings to the menu controls */
	void ApplyGraphicsSettingsToControls();

	/** Apply current audio settings to the menu controls */
	void ApplyAudioSettingsToControls();

	/** Apply current control settings to the menu controls */
	void ApplyControlSettingsToControls();

protected:
	/** Main menu screen states */
	enum class EMenuScreen : uint8
	{
		Main,
		LoadGame,
		Multiplayer,
		Settings,
		SettingsGraphics,
		SettingsAudio,
		SettingsControls,
		SettingsGameplay,
		ConfirmQuit
	};

	/** Current active screen */
	UPROPERTY(Transient)
	EMenuScreen CurrentScreen = EMenuScreen::Main;

	/** Navigation history for back button */
	UPROPERTY(Transient)
	TArray<EMenuScreen> ScreenHistory;

	/** Selected save slot for Load Game */
	UPROPERTY(Transient)
	int32 SelectedSaveSlotIndex = 0;

	/** Save slot data structure */
	USTRUCT(BlueprintType)
	struct FSaveSlotInfo
	{
		GENERATED_BODY()

		UPROPERTY(BlueprintReadWrite)
		FString SlotName;

		UPROPERTY(BlueprintReadWrite)
		FDateTime SaveTime;

		UPROPERTY(BlueprintReadWrite)
		FString PlayTime;

		UPROPERTY(BlueprintReadWrite)
		FString Location;

		UPROPERTY(BlueprintReadWrite)
		FString CharacterName;

		UPROPERTY(BlueprintReadWrite)
		int32 Level = 1;

		UPROPERTY(BlueprintReadWrite)
		bool bIsValid = false;
	};

	/** Main menu buttons */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnContinue;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnNewGame;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnLoadGame;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnMultiplayer;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnSettings;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnQuit;

	/** Load Game screen */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UVerticalBox> LoadGameSlotList;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnLoadGameConfirm;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnLoadGameBack;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UTextBlock> LoadGameSelectedInfo;

	/** Multiplayer screen */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UEditableTextBox> MultiplayerAddressInput;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnMultiplayerHost;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnMultiplayerJoin;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnMultiplayerBack;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UTextBlock> MultiplayerStatusText;

	/** Settings screen */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnSettingsGraphics;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnSettingsAudio;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnSettingsControls;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnSettingsGameplay;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnSettingsBack;

	/** Settings sub-screens */
	// Graphics
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UComboBoxString> GraphicsQualityCombo;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UComboBoxString> FrameRateLimitCombo;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCheckBox> VSyncCheckBox;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<USlider> RenderScaleSlider;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UTextBlock> RenderScaleValueText;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnGraphicsApply;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnGraphicsReset;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnGraphicsBack;

	// Audio
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<USlider> MasterVolumeSlider;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UTextBlock> MasterVolumeValueText;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<USlider> MusicVolumeSlider;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UTextBlock> MusicVolumeValueText;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<USlider> SFXVolumeSlider;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UTextBlock> SFXVolumeValueText;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<USlider> VoiceVolumeSlider;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UTextBlock> VoiceVolumeValueText;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnAudioApply;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnAudioReset;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnAudioBack;

	// Controls
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UComboBoxString> ControlSchemeCombo;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<USlider> MouseSensitivitySlider;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UTextBlock> MouseSensitivityValueText;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<USlider> GamepadSensitivitySlider;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UTextBlock> GamepadSensitivityValueText;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCheckBox> InvertYAxisCheckBox;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnControlsApply;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnControlsReset;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnControlsBack;

	// Gameplay
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCheckBox> AutoSaveCheckBox;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UComboBoxString> DifficultyCombo;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCheckBox> ShowHUDCheckBox;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCheckBox> ShowMinimapCheckBox;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCheckBox> EnableTutorialsCheckBox;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnGameplayApply;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnGameplayReset;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnGameplayBack;

	/** Confirm Quit screen */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnConfirmQuitYes;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnConfirmQuitNo;

	/** Widget switcher for screen transitions */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UWidgetSwitcher> ScreenSwitcher;

	/** Screen widgets */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCanvasPanel> ScreenMain;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCanvasPanel> ScreenLoadGame;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCanvasPanel> ScreenMultiplayer;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCanvasPanel> ScreenSettings;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCanvasPanel> ScreenSettingsGraphics;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCanvasPanel> ScreenSettingsAudio;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCanvasPanel> ScreenSettingsControls;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCanvasPanel> ScreenSettingsGameplay;

	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCanvasPanel> ScreenConfirmQuit;

	/** Background image for cinematic view */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UImage> BackgroundImage;

	/** Title text */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UTextBlock> TitleText;

	/** Version text */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UTextBlock> VersionText;

private:
	/** Build the widget tree programmatically if not created in UMG */
	void BuildWidgetTree();

	/** Switch to a specific screen with animation */
	void SwitchToScreen(EMenuScreen NewScreen);

	/** Go back to previous screen */
	void GoBack();

	/** Button event handlers */
	UFUNCTION()
	void OnContinueClicked();

	UFUNCTION()
	void OnNewGameClicked();

	UFUNCTION()
	void OnLoadGameClicked();

	UFUNCTION()
	void OnMultiplayerClicked();

	UFUNCTION()
	void OnSettingsClicked();

	UFUNCTION()
	void OnQuitClicked();

	UFUNCTION()
	void OnLoadGameSlotSelected(int32 SlotIndex);

	UFUNCTION()
	void OnLoadGameConfirmClicked();

	UFUNCTION()
	void OnLoadGameBackClicked();

	UFUNCTION()
	void OnMultiplayerHostClicked();

	UFUNCTION()
	void OnMultiplayerJoinClicked();

	UFUNCTION()
	void OnMultiplayerBackClicked();

	UFUNCTION()
	void OnMultiplayerAddressChanged(const FText& Text);

	UFUNCTION()
	void OnSettingsGraphicsClicked();

	UFUNCTION()
	void OnSettingsAudioClicked();

	UFUNCTION()
	void OnSettingsControlsClicked();

	UFUNCTION()
	void OnSettingsGameplayClicked();

	UFUNCTION()
	void OnSettingsBackClicked();

	UFUNCTION()
	void OnGraphicsApplyClicked();

	UFUNCTION()
	void OnGraphicsResetClicked();

	UFUNCTION()
	void OnGraphicsBackClicked();

	UFUNCTION()
	void OnGraphicsQualityChanged(FString SelectedItem, ESelectInfo::Type SelectionType);

	UFUNCTION()
	void OnFrameRateLimitChanged(FString SelectedItem, ESelectInfo::Type SelectionType);

	UFUNCTION()
	void OnVSyncChanged(bool bChecked);

	UFUNCTION()
	void OnRenderScaleChanged(float Value);

	UFUNCTION()
	void OnAudioApplyClicked();

	UFUNCTION()
	void OnAudioResetClicked();

	UFUNCTION()
	void OnAudioBackClicked();

	UFUNCTION()
	void OnMasterVolumeChanged(float Value);

	UFUNCTION()
	void OnMusicVolumeChanged(float Value);

	UFUNCTION()
	void OnSFXVolumeChanged(float Value);

	UFUNCTION()
	void OnVoiceVolumeChanged(float Value);

	UFUNCTION()
	void OnControlsApplyClicked();

	UFUNCTION()
	void OnControlsResetClicked();

	UFUNCTION()
	void OnControlsBackClicked();

	UFUNCTION()
	void OnControlSchemeChanged(FString SelectedItem, ESelectInfo::Type SelectionType);

	UFUNCTION()
	void OnMouseSensitivityChanged(float Value);

	UFUNCTION()
	void OnGamepadSensitivityChanged(float Value);

	UFUNCTION()
	void OnInvertYAxisChanged(bool bChecked);

	UFUNCTION()
	void OnGameplayApplyClicked();

	UFUNCTION()
	void OnGameplayResetClicked();

	UFUNCTION()
	void OnGameplayBackClicked();

	UFUNCTION()
	void OnConfirmQuitYesClicked();

	UFUNCTION()
	void OnConfirmQuitNoClicked();

	/** Populate save slot list with dummy data (replace with actual save system integration) */
	void PopulateSaveSlotList();

	/** Create a save slot entry widget */
	TObjectPtr<UUserWidget> CreateSaveSlotEntry(const FSaveSlotInfo& SlotInfo, int32 Index);

	/** Save current settings to GameUserSettings */
	void SaveSettings();

	/** Load settings from GameUserSettings */
	void LoadSettings();

	/** Reset settings to defaults */
	void ResetSettingsToDefaults();

	/** Navigation */
	void NavigateUp();
	void NavigateDown();
	void NavigateLeft();
	void NavigateRight();
	void NavigateSelect();
	void NavigateBack();

	/** Focus management for gamepad/keyboard navigation */
	TArray<TObjectPtr<UWidget>> FocusableWidgets;
	int32 CurrentFocusIndex = 0;
	void UpdateFocusableWidgets();
	void SetFocusToCurrent();

	/** Supported frame rate limits */
	static const TArray<float> SupportedFrameRateLimits;
};