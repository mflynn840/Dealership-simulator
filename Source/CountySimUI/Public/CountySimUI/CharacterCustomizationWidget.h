// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CharacterCustomizationWidget.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_EightParams(FCountyCharacterPresetApplyRequested, int32, BodyIndex, int32, FaceIndex, int32, HairIndex, int32, ShirtIndex, int32, PantsIndex, int32, ShoesIndex, int32, HatIndex, int32, OutfitIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FCountyCharacterCustomizationCloseRequested);

/** Local body, face and hair selection; the appearance component owns and saves the profile. */
UCLASS()
class COUNTYSIMUI_API UCharacterCustomizationWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;

	void SetSelection(int32 BodyIndex, int32 FaceIndex, int32 HairIndex, int32 ShirtIndex, int32 PantsIndex, int32 ShoesIndex, int32 HatIndex, int32 OutfitIndex);
	void SetStatus(const FText& Status, bool bIsError = false);

	UPROPERTY(BlueprintAssignable, Category="Character")
	FCountyCharacterPresetApplyRequested OnApplyRequested;

	UPROPERTY(BlueprintAssignable, Category="Character")
	FCountyCharacterCustomizationCloseRequested OnCloseRequested;

protected:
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

private:
	void BuildMenu();
	void RefreshSelectionLabels();
	static int32 WrapIndex(int32 Value, int32 Count);

	int32 SelectedBodyIndex = 1;
	int32 SelectedFaceIndex = 0;
	int32 SelectedHairIndex = 7;
	int32 SelectedShirtIndex = 0;
	int32 SelectedPantsIndex = 0;
	int32 SelectedShoesIndex = 0;
	int32 SelectedHatIndex = 0;
	int32 SelectedOutfitIndex = 0;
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

