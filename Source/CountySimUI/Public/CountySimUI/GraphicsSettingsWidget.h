// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Containers/Ticker.h"
#include "GenericPlatform/GenericWindow.h"
#include "GraphicsSettingsWidget.generated.h"

class UCheckBox;
class UComboBoxString;
class UGameUserSettings;
class UScrollBox;
class USlider;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FGraphicsSettingsCloseRequested);

/** Local display, graphics quality, and frame pacing settings. */
UCLASS()
class COUNTYSIMUI_API UGraphicsSettingsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Builds this player's runtime settings panel. */
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	/** Supported local frame-rate caps. Zero means unlimited (platform default). */
	static const TArray<float>& GetSupportedFrameRateLimits();

	/** Finds the menu choice nearest to a value stored in GameUserSettings. */
	static int32 FindClosestFrameRateOptionIndex(float CurrentLimit);

	/** Applies the selected local FPS cap and VSync preference to GameUserSettings. */
	static bool SetFramePacingOptions(UGameUserSettings* Settings, int32 FrameRateOptionIndex, bool bEnableVSync);

	/** Stages a valid display configuration in memory. The caller owns applying and confirming it. */
	static bool StageDisplayOptions(UGameUserSettings* Settings, FIntPoint Resolution, EWindowMode::Type Mode);

	UPROPERTY(BlueprintAssignable, Category = "Graphics Settings")
	FGraphicsSettingsCloseRequested OnCloseRequested;

protected:
	UFUNCTION()
	void ApplyGraphicsSettings();

	UFUNCTION()
	void ResetGraphicsSettings();

	UFUNCTION()
	void CloseGraphicsSettings();

	UFUNCTION()
	void HandleRenderScaleChanged(float NewValue);

	UFUNCTION()
	void HandleDisplayModeSelection(FString SelectedItem, ESelectInfo::Type SelectionType);

	UFUNCTION()
	void HandlePresetSelection(FString SelectedItem, ESelectInfo::Type SelectionType);

	UFUNCTION()
	void HandleIndividualQualitySelection(FString SelectedItem, ESelectInfo::Type SelectionType);

private:
	void BuildMenu();
	void LoadCurrentSettings();
	void RefreshResolutionOptions(FIntPoint PreferredResolution);
	void CommitGraphicsSettings();
	void RefreshConfirmationControls();
	void FinishDisplayPreview(bool bKeepChanges);
	bool TickDisplayPreview(float DeltaSeconds);
	EWindowMode::Type GetSelectedDisplayMode() const;

	UPROPERTY(Transient)
	TObjectPtr<UGameUserSettings> UserSettings;

	UPROPERTY(Transient)
	TObjectPtr<UScrollBox> SettingsFields;

	UPROPERTY(Transient)
	TObjectPtr<UComboBoxString> DisplayModeCombo;

	UPROPERTY(Transient)
	TObjectPtr<UComboBoxString> ResolutionCombo;

	UPROPERTY(Transient)
	TObjectPtr<UComboBoxString> QualityCombo;

	UPROPERTY(Transient)
	TObjectPtr<UComboBoxString> TextureCombo;

	UPROPERTY(Transient)
	TObjectPtr<UComboBoxString> ShadowCombo;

	UPROPERTY(Transient)
	TObjectPtr<UComboBoxString> AntiAliasingCombo;

	UPROPERTY(Transient)
	TObjectPtr<UComboBoxString> ViewDistanceCombo;

	UPROPERTY(Transient)
	TObjectPtr<UComboBoxString> FrameRateCombo;

	UPROPERTY(Transient)
	TObjectPtr<UCheckBox> VSyncCheckBox;

	UPROPERTY(Transient)
	TObjectPtr<USlider> RenderScaleSlider;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> RenderScaleValueText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StatusText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ApplyButtonText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ResetButtonText;

	TArray<FIntPoint> ResolutionOptions;
	FTSTicker::FDelegateHandle DisplayPreviewTicker;
	double DisplayPreviewDeadline = 0.0;
	bool bUpdatingControls = false;
	bool bAllowDisplayPreview = false;

	float MinimumRenderScale = 50.0f;
	float MaximumRenderScale = 100.0f;
};
