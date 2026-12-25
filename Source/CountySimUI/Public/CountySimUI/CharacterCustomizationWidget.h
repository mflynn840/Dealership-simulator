// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CharacterCustomizationWidget.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_EightParams(FCountyCharacterPresetApplyRequested, int32, BodyIndex, int32, FaceIndex, int32, HairIndex, int32, ShirtIndex, int32, PantsIndex, int32, ShoesIndex, int32, HatIndex, int32, OutfitIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FCountyCharacterCustomizationCloseRequested);

class UCanvasPanelSlot;
class UImage;
class UEditableTextBox;
class USizeBox;
class UTextBlock;
class UTextureRenderTarget2D;

/** Local body, face and hair selection; the appearance component owns and saves the profile. */
UCLASS()
class COUNTYSIMUI_API UCharacterCustomizationWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;

	void SetSelection(int32 BodyIndex, int32 FaceIndex, int32 HairIndex, int32 ShirtIndex, int32 PantsIndex, int32 ShoesIndex, int32 HatIndex, int32 OutfitIndex);
	void SetStatus(const FText& Status, bool bIsError = false);
	void SetChangeMode();
	void SetCreationMode();
	void SetMirrorCreationMode();
	void SetCharacterName(const FString& Name);
	FString GetCharacterName() const;
	void FocusCharacterNameInput();
	void SetPreviewTexture(UTextureRenderTarget2D* Texture);
	void PublishPreviewSelection();

	FCountyCharacterPresetApplyRequested OnPreviewSelection;
	FSimpleMulticastDelegate OnPreviewClosed;
	TMulticastDelegate<void(int32)> OnPreviewFocusChanged;
	TMulticastDelegate<void(int32)> OnPresetApplied;
	int32 GetSelectedPresetIndex() const { return SelectedPresetIndex; }

	UPROPERTY(BlueprintAssignable, Category="Character")
	FCountyCharacterPresetApplyRequested OnApplyRequested;

	UPROPERTY(BlueprintAssignable, Category="Character")
	FCountyCharacterCustomizationCloseRequested OnCloseRequested;

protected:
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	UFUNCTION() void SelectPreviousPreset();
	UFUNCTION() void SelectNextPreset();
	UFUNCTION() void FocusFullBody();
	UFUNCTION() void FocusFaceZoom();
	UFUNCTION() void FocusUpperBody();
	UFUNCTION() void FocusLowerBody();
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
	UFUNCTION() void SelectPreviousOutfit();
	UFUNCTION() void SelectNextOutfit();
	UFUNCTION() void ApplySelection();
	UFUNCTION() void CloseMenu();
	UFUNCTION() void HandleCharacterNameChanged(const FText& Text);

private:
	void BuildMenu();
	void RefreshSelectionLabels();
	static int32 WrapIndex(int32 Value, int32 Count);

	int32 SelectedPresetIndex = 0;
	int32 SelectedBodyIndex = 1;
	int32 SelectedFaceIndex = 0;
	int32 SelectedHairIndex = 7;
	int32 SelectedShirtIndex = 0;
	int32 SelectedPantsIndex = 0;
	int32 SelectedShoesIndex = 0;
	int32 SelectedHatIndex = 0;
	int32 SelectedOutfitIndex = 0;
	TObjectPtr<UCanvasPanelSlot> CardSlot;
	TObjectPtr<USizeBox> CardSize;
	TObjectPtr<UImage> PreviewImage;
	TObjectPtr<class UBorder> CreationBackdrop;
	TObjectPtr<UTextBlock> TitleLabel;
	TObjectPtr<UTextBlock> DescriptionLabel;
	TObjectPtr<UTextBlock> CharacterNameLabel;
	TObjectPtr<UEditableTextBox> CharacterNameInput;
	TObjectPtr<UTextBlock> ApplyLabel;
	TObjectPtr<class UTextBlock> PresetSelectionLabel;
	TObjectPtr<class UTextBlock> BodySelectionLabel;
	TObjectPtr<class UTextBlock> FaceSelectionLabel;
	TObjectPtr<class UTextBlock> HairSelectionLabel;
	TObjectPtr<class UTextBlock> ShirtSelectionLabel;
	TObjectPtr<class UTextBlock> PantsSelectionLabel;
	TObjectPtr<class UTextBlock> ShoesSelectionLabel;
	TObjectPtr<class UTextBlock> HatSelectionLabel;
	TObjectPtr<class UTextBlock> OutfitSelectionLabel;
	TObjectPtr<class UTextBlock> StatusLabel;
};

