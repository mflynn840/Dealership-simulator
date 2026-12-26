// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CharacterCustomizationWidget.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_EightParams(FCountyCharacterPresetApplyRequested, int32, BodyIndex, int32, FaceIndex, int32, HairIndex, int32, ShirtIndex, int32, PantsIndex, int32, ShoesIndex, int32, HatIndex, int32, OutfitIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FCountyCharacterCustomizationCloseRequested);

class UBorder;
class UButton;
class UCanvasPanelSlot;
class UEditableTextBox;
class UImage;
class USizeBox;
class USlider;
class UTextBlock;
class UTextureRenderTarget2D;
class UVerticalBox;

UENUM()
enum class ECountyCreatorPanelMode : uint8
{
	Main = 0,
	Face = 1,
	Body = 2
};

/** Sims-style AAA character creator with 6 direct presets, Modify Face, Modify Body, wardrobe, and live preview spin. */
UCLASS()
class COUNTYSIMUI_API UCharacterCustomizationWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;

	void SetSelection(int32 BodyIndex, int32 FaceIndex, int32 HairIndex, int32 ShirtIndex, int32 PantsIndex, int32 ShoesIndex, int32 HatIndex, int32 OutfitIndex);
	void SetDetailSelection(int32 SkinIdx, int32 EyeIdx, int32 FacialHairIdx, int32 MakeupIdx, int32 PiercingIdx);
	void SetBodyShapeSelection(float Height01, float BodyFat01, float Muscularity01, float Proportions01, float Chest01, float AgeMature01);
	void SetStatus(const FText& Status, bool bIsError = false);
	void SetChangeMode();
	void SetCreationMode();
	void SetMirrorCreationMode();
	void SetCharacterName(const FString& Name);
	FString GetCharacterName() const;
	void FocusCharacterNameInput();
	void SetPreviewTexture(UTextureRenderTarget2D* Texture);
	void PublishPreviewSelection();
	void ShowPanelMode(ECountyCreatorPanelMode Mode);

	FCountyCharacterPresetApplyRequested OnPreviewSelection;
	FSimpleMulticastDelegate OnPreviewClosed;
	TMulticastDelegate<void(int32)> OnPreviewFocusChanged;
	TMulticastDelegate<void(int32)> OnPresetApplied;
	TMulticastDelegate<void(int32, int32, int32, int32, int32)> OnDetailAppearanceChanged; // Skin, Eye, FacialHair, Makeup, Piercing
	TMulticastDelegate<void(FName, float)> OnFaceMorphChanged; // MorphBaseName, SignedValue (-1..1)
	TMulticastDelegate<void(float, float, float, float, float, float)> OnBodyShapeChanged; // Height, Fat, Muscle, Proportions, Chest, AgeMature
	TMulticastDelegate<void(float)> OnPreviewSpinRequested; // DeltaYawDegrees

	int32 GetSelectedPresetIndex() const { return SelectedPresetIndex; }
	int32 GetSelectedSkinToneIndex() const { return SelectedSkinToneIndex; }
	int32 GetSelectedEyeColorIndex() const { return SelectedEyeColorIndex; }
	int32 GetSelectedFacialHairIndex() const { return SelectedFacialHairIndex; }
	int32 GetSelectedMakeupIndex() const { return SelectedMakeupIndex; }
	int32 GetSelectedPiercingIndex() const { return SelectedPiercingIndex; }
	ECountyCreatorPanelMode GetActivePanelMode() const { return ActivePanelMode; }

	UPROPERTY(BlueprintAssignable, Category="Character")
	FCountyCharacterPresetApplyRequested OnApplyRequested;

	UPROPERTY(BlueprintAssignable, Category="Character")
	FCountyCharacterCustomizationCloseRequested OnCloseRequested;

protected:
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	// Direct 6-preset one-click handlers
	UFUNCTION() void SelectPreset0();
	UFUNCTION() void SelectPreset1();
	UFUNCTION() void SelectPreset2();
	UFUNCTION() void SelectPreset3();
	UFUNCTION() void SelectPreset4();
	UFUNCTION() void SelectPreset5();

	// Navigation / camera / spin
	UFUNCTION() void FocusFullBody();
	UFUNCTION() void FocusFaceZoom();
	UFUNCTION() void OpenFaceEditor();
	UFUNCTION() void OpenBodyEditor();
	UFUNCTION() void OpenMainPanel();
	UFUNCTION() void SpinCharacterLeft();
	UFUNCTION() void SpinCharacterRight();

	// Main wardrobe selectors (NO occupation outfit!)
	UFUNCTION() void SelectPreviousBody();
	UFUNCTION() void SelectNextBody();
	UFUNCTION() void SelectPreviousFace();
	UFUNCTION() void SelectNextFace();
	UFUNCTION() void SelectPreviousHair();
	UFUNCTION() void SelectNextHair();
	UFUNCTION() void SelectPreviousShirt();
	UFUNCTION() void SelectNextShirt();
	UFUNCTION() void SelectPreviousPants();
	UFUNCTION() void SelectNextPants();
	UFUNCTION() void SelectPreviousShoes();
	UFUNCTION() void SelectNextShoes();
	UFUNCTION() void SelectPreviousHat();
	UFUNCTION() void SelectNextHat();

	// Face editor detail selectors
	UFUNCTION() void SelectPreviousSkinTone();
	UFUNCTION() void SelectNextSkinTone();
	UFUNCTION() void SelectPreviousEyeColor();
	UFUNCTION() void SelectNextEyeColor();
	UFUNCTION() void SelectPreviousFacialHair();
	UFUNCTION() void SelectNextFacialHair();
	UFUNCTION() void SelectPreviousMakeup();
	UFUNCTION() void SelectNextMakeup();
	UFUNCTION() void SelectPreviousPiercing();
	UFUNCTION() void SelectNextPiercing();

	// Face sculpt sliders (13 paired morphs)
	UFUNCTION() void HandleEyeSizeChanged(float Value);
	UFUNCTION() void HandleEyeSpacingChanged(float Value);
	UFUNCTION() void HandleEyeTiltChanged(float Value);
	UFUNCTION() void HandleNoseWidthChanged(float Value);
	UFUNCTION() void HandleNoseLengthChanged(float Value);
	UFUNCTION() void HandleNoseHeightChanged(float Value);
	UFUNCTION() void HandleEarSizeChanged(float Value);
	UFUNCTION() void HandleJawWidthChanged(float Value);
	UFUNCTION() void HandleChinChanged(float Value);
	UFUNCTION() void HandleCheekbonesChanged(float Value);
	UFUNCTION() void HandleLipsChanged(float Value);
	UFUNCTION() void HandleMouthWidthChanged(float Value);
	UFUNCTION() void HandleForeheadChanged(float Value);

	// Body shape sliders (6 morph controls)
	UFUNCTION() void HandleHeightChanged(float Value);
	UFUNCTION() void HandleWeightChanged(float Value);
	UFUNCTION() void HandleMuscularityChanged(float Value);
	UFUNCTION() void HandleProportionsChanged(float Value);
	UFUNCTION() void HandleChestSilhouetteChanged(float Value);
	UFUNCTION() void HandleAgeMatureChanged(float Value);

	UFUNCTION() void ApplySelection();
	UFUNCTION() void CloseMenu();
	UFUNCTION() void HandleCharacterNameChanged(const FText& Text);

private:
	void BuildMenu();
	void ApplyPresetIndex(int32 PresetIdx);
	void SyncFaceSlidersFromPreset(int32 FaceIdx);
	void SyncBodySlidersFromState();
	void BroadcastDetailState();
	void BroadcastBodyState();
	void HandleFaceMorphSlider(int32 MorphIdx, float Value);
	void RefreshSelectionLabels();
	void RefreshPresetButtonHighlights();
	void UpdatePanelVisibility();
	static int32 WrapIndex(int32 Value, int32 Count);

	ECountyCreatorPanelMode ActivePanelMode = ECountyCreatorPanelMode::Main;
	bool bSuppressSliderEvents = false;

	int32 SelectedPresetIndex = 0;
	int32 SelectedBodyIndex = 0;
	int32 SelectedFaceIndex = 0;
	int32 SelectedHairIndex = 8;
	int32 SelectedShirtIndex = 15;
	int32 SelectedPantsIndex = 15;
	int32 SelectedShoesIndex = 1;
	int32 SelectedHatIndex = 0;
	int32 SelectedOutfitIndex = 5; // Always defaulted to Custom (no occupation outfit row)

	int32 SelectedSkinToneIndex = 0;
	int32 SelectedEyeColorIndex = 0;
	int32 SelectedFacialHairIndex = 2;
	int32 SelectedMakeupIndex = 0;
	int32 SelectedPiercingIndex = 0;

	float BodyHeight = 0.72f;
	float BodyFat = 0.48f;
	float BodyMuscularity = 0.72f;
	float BodyProportions = 0.45f;
	float BodyChestSilhouette = 0.50f;
	float BodyAgeMature = 0.10f;

	float FaceMorphValues[13] = {};

	TObjectPtr<UCanvasPanelSlot> CardSlot;
	TObjectPtr<USizeBox> CardSize;
	TObjectPtr<UImage> PreviewImage;
	TObjectPtr<UBorder> CreationBackdrop;
	TObjectPtr<UTextBlock> TitleLabel;
	TObjectPtr<UTextBlock> DescriptionLabel;
	TObjectPtr<UTextBlock> CharacterNameLabel;
	TObjectPtr<UEditableTextBox> CharacterNameInput;
	TObjectPtr<UTextBlock> ApplyLabel;
	TObjectPtr<UTextBlock> StatusLabel;

	TObjectPtr<UVerticalBox> MainPanelBox;
	TObjectPtr<UVerticalBox> FacePanelBox;
	TObjectPtr<UVerticalBox> BodyPanelBox;

	TObjectPtr<UButton> PresetButtons[6];

	TObjectPtr<UTextBlock> HairSelectionLabel;
	TObjectPtr<UTextBlock> ShirtSelectionLabel;
	TObjectPtr<UTextBlock> PantsSelectionLabel;
	TObjectPtr<UTextBlock> ShoesSelectionLabel;
	TObjectPtr<UTextBlock> HatSelectionLabel;

	TObjectPtr<UTextBlock> BodyFrameSelectionLabel;
	TObjectPtr<UTextBlock> FaceSculptSelectionLabel;
	TObjectPtr<UTextBlock> SkinToneSelectionLabel;
	TObjectPtr<UTextBlock> EyeColorSelectionLabel;
	TObjectPtr<UTextBlock> FacialHairSelectionLabel;
	TObjectPtr<UTextBlock> MakeupSelectionLabel;
	TObjectPtr<UTextBlock> PiercingSelectionLabel;

	TObjectPtr<USlider> FaceSliders[13];
	TObjectPtr<UTextBlock> FaceSliderLabels[13];

	TObjectPtr<USlider> BodySliders[6];
	TObjectPtr<UTextBlock> BodySliderLabels[6];
};
