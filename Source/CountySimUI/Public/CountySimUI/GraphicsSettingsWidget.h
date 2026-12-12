// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GraphicsSettingsWidget.generated.h"

class UCheckBox;
class UComboBoxString;
class UGameUserSettings;
class USlider;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FGraphicsSettingsCloseRequested);

/** Local presentation-only menu for quality, render scale, frame cap and VSync. */
UCLASS()
class COUNTYSIMUI_API UGraphicsSettingsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Builds this player's runtime settings panel. */
	virtual void NativeConstruct() override;

	/** Supported local frame-rate caps. Zero means unlimited (platform default). */
	static const TArray<float>& GetSupportedFrameRateLimits();

	/** Finds the menu choice nearest to a value stored in GameUserSettings. */
	static int32 FindClosestFrameRateOptionIndex(float CurrentLimit);

	/** Applies the selected local FPS cap and VSync preference to GameUserSettings. */
	static bool SetFramePacingOptions(UGameUserSettings* Settings, int32 FrameRateOptionIndex, bool bEnableVSync);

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

private:
	void BuildMenu();
	void LoadCurrentSettings();

	UPROPERTY(Transient)
	TObjectPtr<UGameUserSettings> UserSettings;

	UPROPERTY(Transient)
	TObjectPtr<UComboBoxString> QualityCombo;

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

	float MinimumRenderScale = 50.0f;
	float MaximumRenderScale = 100.0f;
};
