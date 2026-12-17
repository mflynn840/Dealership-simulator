#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LocalSettingsWidget.generated.h"

class UCheckBox;
class ULocalPresentationPreferences;
class USlider;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FCountyLocalSettingsCloseRequested);

UCLASS()
class COUNTYSIMUI_API ULocalSettingsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	UPROPERTY(BlueprintAssignable, Category="Local Settings")
	FCountyLocalSettingsCloseRequested OnCloseRequested;

private:
	UPROPERTY(Transient)
	TObjectPtr<ULocalPresentationPreferences> PreferenceSource;

	UPROPERTY(Transient)
	TObjectPtr<USlider> CameraFov;
	UPROPERTY(Transient)
	TObjectPtr<USlider> MouseSensitivity;
	UPROPERTY(Transient)
	TObjectPtr<USlider> MasterVolume;
	UPROPERTY(Transient)
	TObjectPtr<UCheckBox> InvertMouseY;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CameraValue;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SensitivityValue;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> VolumeValue;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StatusText;

	void BuildPanel();

	UFUNCTION()
	void UpdateNumbers(float ChangedValue);
	UFUNCTION()
	void ApplyPreferences();
	UFUNCTION()
	void ClosePanel();
};
