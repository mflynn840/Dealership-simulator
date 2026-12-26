// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement.

#include "CountySimUI/CharacterCustomizationWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/TextureRenderTarget2D.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"

namespace CharacterCustomizationUI
{
	const FLinearColor PanelColor(0.025f, 0.035f, 0.055f, 0.96f);
	const FLinearColor AccentColor(0.19f, 0.62f, 0.95f, 1.0f);
	const FLinearColor PresetSelectedColor(0.16f, 0.50f, 0.80f, 1.0f);
	const FLinearColor PresetIdleColor(0.08f, 0.14f, 0.22f, 1.0f);
	const FLinearColor SubModeBtnColor(0.12f, 0.24f, 0.36f, 1.0f);
	const FLinearColor ButtonColor(0.10f, 0.20f, 0.31f, 1.0f);
	const FLinearColor PrimaryTextColor(0.93f, 0.96f, 1.0f, 1.0f);
	const FLinearColor SecondaryTextColor(0.60f, 0.68f, 0.78f, 1.0f);
	const FLinearColor SectionHeaderColor(0.78f, 0.88f, 0.98f, 1.0f);
	const FLinearColor ErrorColor(1.0f, 0.42f, 0.34f, 1.0f);

	const TCHAR* BodyNames[] = {TEXT("Male"), TEXT("Female")};
	const TCHAR* FaceNames[] = {
		TEXT("Classic"), TEXT("Broad"), TEXT("Soft"), TEXT("Angular"), TEXT("Round"),
		TEXT("Sharp"), TEXT("Wide eyes"), TEXT("Narrow features"), TEXT("High cheekbones"), TEXT("Button nose")
	};

	// Exact 6 AAA reference-sheet presets (Docs/artstyle/players/)
	struct FPresetEntry
	{
		const TCHAR* Name;
		int32 Body;
		int32 Face;
		int32 Hair;
		int32 Shirt;
		int32 Pants;
		int32 Shoes;
		int32 Hat;
		int32 SkinTone;
		int32 EyeColor;
		int32 FacialHair;
		int32 Makeup;
		int32 Piercing;
		float Height;
		float BodyFat;
		float Muscularity;
		float Proportions;
		float Chest;
		float AgeMature;
	};

	const FPresetEntry PresetEntries[] = {
		{TEXT("Marcus \u00B7 Logistics"), 0, 0, 8, 15, 15, 1, 0, 0, 0, 2, 0, 0, 0.72f, 0.48f, 0.72f, 0.45f, 0.50f, 0.10f},
		{TEXT("Liam \u00B7 Foreman"),     0, 5, 9, 16, 16, 1, 0, 1, 3, 1, 0, 0, 0.66f, 0.44f, 0.58f, 0.48f, 0.50f, 0.12f},
		{TEXT("Kenji \u00B7 Planner"),    0, 7, 7, 17, 17, 0, 0, 2, 0, 0, 0, 0, 0.54f, 0.38f, 0.52f, 0.50f, 0.50f, 0.05f},
		{TEXT("Maya \u00B7 Energy"),      1, 6, 4, 18, 18, 1, 0, 3, 0, 0, 1, 0, 0.46f, 0.42f, 0.46f, 0.50f, 0.52f, 0.02f},
		{TEXT("Hannah \u00B7 Mfg"),       1, 2, 6, 19, 19, 3, 0, 4, 4, 0, 1, 0, 0.44f, 0.40f, 0.42f, 0.48f, 0.50f, 0.04f},
		{TEXT("Lin \u00B7 Transit"),      1, 8, 3, 20, 20, 3, 0, 5, 0, 0, 2, 0, 0.40f, 0.36f, 0.40f, 0.46f, 0.48f, 0.02f},
	};
	constexpr int32 PresetCount = UE_ARRAY_COUNT(PresetEntries);
	static_assert(PresetCount == 6);

	const TCHAR* HairNames[] = {
		TEXT("Bald / no hair"), TEXT("Afro"), TEXT("Bob 1"), TEXT("Bob 2"), TEXT("Braids"),
		TEXT("Long"), TEXT("Ponytail"), TEXT("Short 1"), TEXT("Short 2 / Buzz"), TEXT("Short 3 / Crop"), TEXT("Short 4"),
		TEXT("Wavy Auburn Long"), TEXT("Platinum Sleek Bob"), TEXT("Espresso Ponytail"), TEXT("Golden Bob"),
		TEXT("Midnight Braids"), TEXT("Silver Short Crop"), TEXT("Chestnut Textured"), TEXT("Copper Afro"),
		TEXT("Sandy Side Part"), TEXT("Jet Black Undercut")
	};
	const TCHAR* ShirtNames[] = {
		TEXT("T-shirt"), TEXT("Button-up"), TEXT("Hoodie"), TEXT("Jacket"), TEXT("Polo"),
		TEXT("Flannel Button-Up"), TEXT("Denim Jacket"), TEXT("Leather Biker Jacket"), TEXT("Varsity Jacket"),
		TEXT("Crewneck Sweatshirt"), TEXT("Vintage Graphic Tee"), TEXT("Ribbed Turtleneck"),
		TEXT("Tailored Navy Blazer"), TEXT("Olive Utility Shirt"), TEXT("Striped Rugby Polo"),
		TEXT("Marcus Utility Jacket"), TEXT("Liam Foreman Jacket"), TEXT("Kenji Planner Blazer"),
		TEXT("Maya Field Vest"), TEXT("Hannah Shop Jacket"), TEXT("Lin Transit Blazer")
	};
	const TCHAR* PantsNames[] = {
		TEXT("Jeans"), TEXT("Shorts"), TEXT("Cargo pants"), TEXT("Wool trousers"), TEXT("Harem pants"),
		TEXT("Dark Indigo Jeans"), TEXT("Stonewash Jeans"), TEXT("Khaki Chinos"), TEXT("Olive Cargo Pants"),
		TEXT("Black Slim Trousers"), TEXT("Charcoal Slacks"), TEXT("Woodland Camo Pants"),
		TEXT("Athletic Joggers"), TEXT("Rust Corduroy Pants"), TEXT("Cream Linen Trousers"),
		TEXT("Marcus Cargo Pants"), TEXT("Liam Cargo Pants"), TEXT("Kenji Pleated Trousers"),
		TEXT("Maya Field Cargo"), TEXT("Hannah Work Cargo"), TEXT("Lin Transit Trousers")
	};
	const TCHAR* ShoesNames[] = {TEXT("Shoes"), TEXT("Boots"), TEXT("T-bar shoes"), TEXT("Ankle boots"), TEXT("Hero boots")};
	const TCHAR* HatNames[] = {TEXT("None"), TEXT("Cloche hat"), TEXT("Wide-brim hat"), TEXT("Knit cap"), TEXT("Newsboy cap"), TEXT("Baseball cap")};

	const TCHAR* SkinToneNames[] = {
		TEXT("Marcus (Deep)"), TEXT("Liam (Fair Warm)"), TEXT("Kenji (Light Tan)"),
		TEXT("Maya (Warm Brown)"), TEXT("Hannah (Fair Cool)"), TEXT("Lin (Light Olive)")
	};
	const TCHAR* EyeColorNames[] = {
		TEXT("Dark Brown"), TEXT("Hazel"), TEXT("Amber"), TEXT("Blue"), TEXT("Blue-Grey"), TEXT("Green"), TEXT("Light Grey")
	};
	const TCHAR* FacialHairNames[] = {
		TEXT("None"), TEXT("Stubble"), TEXT("Trimmed"), TEXT("Full"), TEXT("Goatee")
	};
	const TCHAR* MakeupNames[] = {
		TEXT("None"), TEXT("Natural"), TEXT("Soft Rose"), TEXT("Winged Liner"),
		TEXT("Smokey Eye"), TEXT("Bold Red"), TEXT("Glamour")
	};
	const TCHAR* PiercingNames[] = {
		TEXT("None"), TEXT("Stud Earrings"), TEXT("Hoop Earrings"), TEXT("Nose Stud"),
		TEXT("Nose Ring"), TEXT("Septum"), TEXT("Eyebrow Ring"), TEXT("Lip Ring"), TEXT("Full Set")
	};

	// Matches CountyCharacterAppearanceComponent::FacialMorphBaseNames order!
	const TCHAR* FacialMorphNames[13] = {
		TEXT("face_nose_width"), TEXT("face_nose_length"), TEXT("face_nose_height"),
		TEXT("face_jaw_width"), TEXT("face_chin"), TEXT("face_cheekbones"),
		TEXT("face_eye_size"), TEXT("face_eye_spacing"), TEXT("face_eye_tilt"),
		TEXT("face_lips"), TEXT("face_mouth_width"), TEXT("face_ear_size"),
		TEXT("face_forehead")
	};

	const float FacePresetMorphs[10][13] = {
		{ 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f},
		{ 0.35f,-0.05f, 0.00f, 0.55f, 0.12f, 0.25f,-0.08f,-0.08f, 0.00f,-0.10f, 0.20f, 0.00f, 0.00f},
		{-0.05f, 0.05f,-0.03f,-0.30f, 0.20f,-0.15f, 0.10f, 0.06f, 0.04f, 0.20f,-0.05f, 0.00f, 0.06f},
		{ 0.08f, 0.02f, 0.03f, 0.42f,-0.12f, 0.44f,-0.02f, 0.00f,-0.04f,-0.06f, 0.02f, 0.00f,-0.08f},
		{-0.12f,-0.06f,-0.04f,-0.28f, 0.30f,-0.25f, 0.15f, 0.04f, 0.00f, 0.15f, 0.12f, 0.08f, 0.10f},
		{ 0.10f, 0.15f, 0.08f, 0.26f,-0.30f, 0.22f,-0.12f,-0.04f, 0.08f,-0.16f,-0.08f,-0.06f,-0.10f},
		{ 0.00f, 0.00f, 0.00f,-0.08f, 0.00f, 0.05f, 0.32f, 0.16f, 0.10f, 0.08f, 0.00f, 0.00f, 0.00f},
		{ 0.16f, 0.08f, 0.02f,-0.06f,-0.06f, 0.00f,-0.18f,-0.15f,-0.08f,-0.05f,-0.08f,-0.08f, 0.04f},
		{-0.04f,-0.02f, 0.00f, 0.04f,-0.06f, 0.58f, 0.02f, 0.00f, 0.03f, 0.02f, 0.00f, 0.00f,-0.02f},
		{-0.42f,-0.18f,-0.12f,-0.04f, 0.08f, 0.02f, 0.06f, 0.00f, 0.00f, 0.12f,-0.04f, 0.00f, 0.00f}
	};

	constexpr int32 BodyCount = UE_ARRAY_COUNT(BodyNames);
	constexpr int32 FaceCount = UE_ARRAY_COUNT(FaceNames);
	constexpr int32 HairCount = UE_ARRAY_COUNT(HairNames);
	constexpr int32 ShirtCount = UE_ARRAY_COUNT(ShirtNames);
	constexpr int32 PantsCount = UE_ARRAY_COUNT(PantsNames);
	constexpr int32 ShoesCount = UE_ARRAY_COUNT(ShoesNames);
	constexpr int32 HatCount = UE_ARRAY_COUNT(HatNames);
	constexpr int32 SkinToneCount = UE_ARRAY_COUNT(SkinToneNames);
	constexpr int32 EyeColorCount = UE_ARRAY_COUNT(EyeColorNames);
	constexpr int32 FacialHairCount = UE_ARRAY_COUNT(FacialHairNames);
	constexpr int32 MakeupCount = UE_ARRAY_COUNT(MakeupNames);
	constexpr int32 PiercingCount = UE_ARRAY_COUNT(PiercingNames);
	constexpr int32 CustomOutfitIndex = 5;
	constexpr float SpinStepDegrees = 30.0f;

	FText FormatSigned(const float Value)
	{
		return FText::FromString(FString::Printf(TEXT("%+.0f%%"), Value * 100.0f));
	}

	FText FormatPercent(const float Value)
	{
		return FText::FromString(FString::Printf(TEXT("%.0f%%"), Value * 100.0f));
	}
}

void UCharacterCustomizationWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	BuildMenu();
	SyncFaceSlidersFromPreset(SelectedFaceIndex);
	SyncBodySlidersFromState();
	RefreshSelectionLabels();
	UpdatePanelVisibility();
}

void UCharacterCustomizationWidget::NativeDestruct()
{
	OnPreviewClosed.Broadcast();
	SetPreviewTexture(nullptr);
	Super::NativeDestruct();
}

FReply UCharacterCustomizationWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape || InKeyEvent.GetKey() == EKeys::Gamepad_FaceButton_Right)
	{
		if (ActivePanelMode != ECountyCreatorPanelMode::Main)
		{
			OpenMainPanel();
		}
		else
		{
			CloseMenu();
		}
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UCharacterCustomizationWidget::SetCreationMode()
{
	if (!CardSlot || !CardSize || !CreationBackdrop || !TitleLabel || !DescriptionLabel || !ApplyLabel)
	{
		return;
	}

	CreationBackdrop->SetVisibility(ESlateVisibility::HitTestInvisible);
	CardSize->ClearWidthOverride();
	CardSize->ClearHeightOverride();
	CardSlot->SetAnchors(FAnchors(0.035f, 0.045f, 0.54f, 0.955f));
	CardSlot->SetAlignment(FVector2D::ZeroVector);
	CardSlot->SetOffsets(FMargin(0.0f));
	TitleLabel->SetText(NSLOCTEXT("CountyCharacterCustomization", "CreationTitle", "Create Character"));
	DescriptionLabel->SetText(NSLOCTEXT("CountyCharacterCustomization", "CreationDescription", "Pick a preset or sculpt face, body, and wardrobe."));
	if (CharacterNameLabel) CharacterNameLabel->SetVisibility(ESlateVisibility::Visible);
	if (CharacterNameInput) CharacterNameInput->SetVisibility(ESlateVisibility::Visible);
	ApplyLabel->SetText(NSLOCTEXT("CountyCharacterCustomization", "CreationApply", "Start New Game"));
}

void UCharacterCustomizationWidget::SetChangeMode()
{
	if (CreationBackdrop) CreationBackdrop->SetVisibility(ESlateVisibility::Collapsed);
	if (CardSize)
	{
		CardSize->SetWidthOverride(680.0f);
		CardSize->SetHeightOverride(720.0f);
	}
	if (CardSlot)
	{
		CardSlot->SetAnchors(FAnchors(0.0f, 0.5f));
		CardSlot->SetAlignment(FVector2D(0.0f, 0.5f));
		CardSlot->SetPosition(FVector2D(32.0f, 0.0f));
		CardSlot->SetSize(FVector2D(680.0f, 720.0f));
	}
	if (TitleLabel) TitleLabel->SetText(NSLOCTEXT("CountyCharacterCustomization", "ChangeTitle", "Change Character"));
	if (DescriptionLabel) DescriptionLabel->SetText(NSLOCTEXT("CountyCharacterCustomization", "ChangeDescription", "Pick a preset or customize face, body, and wardrobe."));
	if (ApplyLabel) ApplyLabel->SetText(NSLOCTEXT("CountyCharacterCustomization", "ChangeApply", "Apply and Save"));
	if (CharacterNameLabel) CharacterNameLabel->SetVisibility(ESlateVisibility::Collapsed);
	if (CharacterNameInput) CharacterNameInput->SetVisibility(ESlateVisibility::Collapsed);
}

void UCharacterCustomizationWidget::SetMirrorCreationMode()
{
	SetCreationMode();
	if (!CreationBackdrop || !TitleLabel || !DescriptionLabel || !ApplyLabel)
	{
		return;
	}
	CreationBackdrop->SetBrushColor(FLinearColor(0.017f, 0.023f, 0.027f, 0.76f));
	TitleLabel->SetText(NSLOCTEXT("CountyCharacterCustomization", "MirrorTitle", "Getting Ready at Home"));
	DescriptionLabel->SetText(NSLOCTEXT("CountyCharacterCustomization", "MirrorDescription", "Choose the appearance you will keep for this save."));
	ApplyLabel->SetText(NSLOCTEXT("CountyCharacterCustomization", "MirrorApply", "Confirm and Save"));
}

void UCharacterCustomizationWidget::SetCharacterName(const FString& Name)
{
	if (!CharacterNameInput)
	{
		return;
	}
	FString NormalizedName = Name;
	NormalizedName.TrimStartAndEndInline();
	CharacterNameInput->SetText(FText::FromString(NormalizedName.Left(32)));
}

FString UCharacterCustomizationWidget::GetCharacterName() const
{
	if (!CharacterNameInput)
	{
		return FString();
	}
	FString Name = CharacterNameInput->GetText().ToString();
	Name.TrimStartAndEndInline();
	return Name.Left(32);
}

void UCharacterCustomizationWidget::HandleCharacterNameChanged(const FText& Text)
{
	const FString Name = Text.ToString();
	if (CharacterNameInput && Name.Len() > 32)
	{
		CharacterNameInput->SetText(FText::FromString(Name.Left(32)));
	}
}

void UCharacterCustomizationWidget::FocusCharacterNameInput()
{
	if (CharacterNameInput && CharacterNameInput->GetVisibility() == ESlateVisibility::Visible)
	{
		CharacterNameInput->SetKeyboardFocus();
	}
}

void UCharacterCustomizationWidget::SetPreviewTexture(UTextureRenderTarget2D* Texture)
{
	if (!PreviewImage)
	{
		return;
	}
	if (Texture)
	{
		FSlateBrush Brush;
		Brush.SetResourceObject(Texture);
		Brush.ImageSize = FVector2D(Texture->SizeX, Texture->SizeY);
		PreviewImage->SetBrush(Brush);
		PreviewImage->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	else
	{
		PreviewImage->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UCharacterCustomizationWidget::PublishPreviewSelection()
{
	OnPreviewSelection.Broadcast(
		SelectedBodyIndex, SelectedFaceIndex, SelectedHairIndex,
		SelectedShirtIndex, SelectedPantsIndex, SelectedShoesIndex, SelectedHatIndex, SelectedOutfitIndex);
}

void UCharacterCustomizationWidget::ShowPanelMode(const ECountyCreatorPanelMode Mode)
{
	ActivePanelMode = Mode;
	UpdatePanelVisibility();
	if (Mode == ECountyCreatorPanelMode::Face)
	{
		OnPreviewFocusChanged.Broadcast(1); // Tight face zoom
	}
	else
	{
		OnPreviewFocusChanged.Broadcast(0); // Full body
	}
}

int32 UCharacterCustomizationWidget::WrapIndex(const int32 Value, const int32 Count)
{
	return Count > 0 ? ((Value % Count) + Count) % Count : 0;
}

void UCharacterCustomizationWidget::SetSelection(
	const int32 BodyIndex,
	const int32 FaceIndex,
	const int32 HairIndex,
	const int32 ShirtIndex,
	const int32 PantsIndex,
	const int32 ShoesIndex,
	const int32 HatIndex,
	const int32 OutfitIndex)
{
	SelectedBodyIndex = WrapIndex(BodyIndex, CharacterCustomizationUI::BodyCount);
	SelectedFaceIndex = WrapIndex(FaceIndex, CharacterCustomizationUI::FaceCount);
	SelectedHairIndex = WrapIndex(HairIndex, CharacterCustomizationUI::HairCount);
	SelectedShirtIndex = WrapIndex(ShirtIndex, CharacterCustomizationUI::ShirtCount);
	SelectedPantsIndex = WrapIndex(PantsIndex, CharacterCustomizationUI::PantsCount);
	SelectedShoesIndex = WrapIndex(ShoesIndex, CharacterCustomizationUI::ShoesCount);
	SelectedHatIndex = WrapIndex(HatIndex, CharacterCustomizationUI::HatCount);
	SelectedOutfitIndex = (OutfitIndex >= 0 && OutfitIndex <= CharacterCustomizationUI::CustomOutfitIndex)
		? OutfitIndex
		: CharacterCustomizationUI::CustomOutfitIndex;
	SyncFaceSlidersFromPreset(SelectedFaceIndex);
	RefreshSelectionLabels();
}

void UCharacterCustomizationWidget::SetDetailSelection(
	const int32 SkinIdx,
	const int32 EyeIdx,
	const int32 FacialHairIdx,
	const int32 MakeupIdx,
	const int32 PiercingIdx)
{
	SelectedSkinToneIndex = WrapIndex(SkinIdx, CharacterCustomizationUI::SkinToneCount);
	SelectedEyeColorIndex = WrapIndex(EyeIdx, CharacterCustomizationUI::EyeColorCount);
	SelectedFacialHairIndex = WrapIndex(FacialHairIdx, CharacterCustomizationUI::FacialHairCount);
	SelectedMakeupIndex = WrapIndex(MakeupIdx, CharacterCustomizationUI::MakeupCount);
	SelectedPiercingIndex = WrapIndex(PiercingIdx, CharacterCustomizationUI::PiercingCount);
	RefreshSelectionLabels();
}

void UCharacterCustomizationWidget::SetBodyShapeSelection(
	const float Height01,
	const float BodyFat01,
	const float Muscularity01,
	const float Proportions01,
	const float Chest01,
	const float AgeMature01)
{
	BodyHeight = FMath::Clamp(Height01, 0.0f, 1.0f);
	BodyFat = FMath::Clamp(BodyFat01, 0.0f, 1.0f);
	BodyMuscularity = FMath::Clamp(Muscularity01, 0.0f, 1.0f);
	BodyProportions = FMath::Clamp(Proportions01, 0.0f, 1.0f);
	BodyChestSilhouette = FMath::Clamp(Chest01, 0.0f, 1.0f);
	BodyAgeMature = FMath::Clamp(AgeMature01, 0.0f, 1.0f);
	SyncBodySlidersFromState();
}

void UCharacterCustomizationWidget::SetStatus(const FText& Status, const bool bIsError)
{
	if (StatusLabel)
	{
		StatusLabel->SetText(Status);
		StatusLabel->SetColorAndOpacity(FSlateColor(bIsError
			? CharacterCustomizationUI::ErrorColor
			: CharacterCustomizationUI::AccentColor));
	}
}

void UCharacterCustomizationWidget::BuildMenu()
{
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("CharacterCustomizationRoot"));
	WidgetTree->RootWidget = Root;

	UBorder* Backdrop = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("CharacterCreationBackdrop"));
	Backdrop->SetBrushColor(FLinearColor(0.017f, 0.023f, 0.027f));
	Backdrop->SetVisibility(ESlateVisibility::Collapsed);
	CreationBackdrop = Backdrop;
	UCanvasPanelSlot* BackdropSlot = Root->AddChildToCanvas(Backdrop);
	BackdropSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	BackdropSlot->SetOffsets(FMargin(0.0f));

	UScaleBox* PreviewScale = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(), TEXT("CharacterPreviewScale"));
	PreviewScale->SetStretch(EStretch::ScaleToFit);
	PreviewScale->SetVisibility(ESlateVisibility::HitTestInvisible);
	UCanvasPanelSlot* PreviewSlot = Root->AddChildToCanvas(PreviewScale);
	PreviewSlot->SetAnchors(FAnchors(0.555f, 0.055f, 0.96f, 0.945f));
	PreviewSlot->SetOffsets(FMargin(0.0f));
	PreviewImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("CharacterPreviewImage"));
	PreviewImage->SetVisibility(ESlateVisibility::Collapsed);
	PreviewScale->SetContent(PreviewImage);

	CardSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("CharacterCustomizationCardSize"));
	CardSize->SetWidthOverride(680.0f);
	CardSize->SetHeightOverride(720.0f);
	CardSlot = Root->AddChildToCanvas(CardSize);
	CardSlot->SetAnchors(FAnchors(0.0f, 0.5f));
	CardSlot->SetAlignment(FVector2D(0.0f, 0.5f));
	CardSlot->SetPosition(FVector2D(32.0f, 0.0f));
	CardSlot->SetSize(FVector2D(680.0f, 720.0f));

	UBorder* Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("CharacterCustomizationCard"));
	Card->SetBrushColor(CharacterCustomizationUI::PanelColor);
	Card->SetPadding(FMargin(26.0f, 20.0f));
	CardSize->SetContent(Card);

	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("CharacterCustomizationScroll"));
	Card->SetContent(Scroll);
	UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("CharacterCustomizationContent"));
	Scroll->AddChild(Content);

	auto MakeText = [this](const FName Name, const FText& Value, const int32 Size, const FLinearColor Color)
	{
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
		Text->SetText(Value);
		Text->SetColorAndOpacity(FSlateColor(Color));
		Text->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), Size));
		return Text;
	};

	auto MakeStyledButton = [this, &MakeText](const FName Name, const FText& Label, const FLinearColor Color, const int32 FontSize)
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
		Button->SetBackgroundColor(Color);
		UTextBlock* Txt = MakeText(*FString::Printf(TEXT("%sTxt"), *Name.ToString()), Label, FontSize, CharacterCustomizationUI::PrimaryTextColor);
		Txt->SetJustification(ETextJustify::Center);
		Button->SetContent(Txt);
		return Button;
	};

	auto AddSelectorRow = [this, &MakeText](UVerticalBox* ParentBox, const FName Name, const FText& Category)
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), Name);
		UVerticalBoxSlot* RowSlot = ParentBox->AddChildToVerticalBox(Row);
		RowSlot->SetPadding(FMargin(0.0f, 3.0f, 0.0f, 3.0f));

		UTextBlock* CategoryText = MakeText(*FString::Printf(TEXT("%sCategory"), *Name.ToString()), Category, 14,
			CharacterCustomizationUI::SecondaryTextColor);
		UHorizontalBoxSlot* CategorySlot = Row->AddChildToHorizontalBox(CategoryText);
		CategorySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		CategorySlot->SetVerticalAlignment(VAlign_Center);

		auto AddArrow = [this, Row, &MakeText, &Name](const TCHAR* Suffix, const TCHAR* Caption)
		{
			const FName ButtonName(*FString::Printf(TEXT("%s%sButton"), *Name.ToString(), Suffix));
			UButton* Btn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), ButtonName);
			Btn->SetBackgroundColor(CharacterCustomizationUI::ButtonColor);
			UTextBlock* Lbl = MakeText(*FString::Printf(TEXT("%sText"), *ButtonName.ToString()), FText::FromString(Caption), 16,
				CharacterCustomizationUI::PrimaryTextColor);
			Lbl->SetJustification(ETextJustify::Center);
			Btn->SetContent(Lbl);
			UHorizontalBoxSlot* BtnSlot = Row->AddChildToHorizontalBox(Btn);
			BtnSlot->SetPadding(FMargin(4.0f, 0.0f));
			BtnSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
			return Btn;
		};

		UButton* PrevBtn = AddArrow(TEXT("Previous"), TEXT("\u2039"));
		UTextBlock* ValueText = MakeText(*FString::Printf(TEXT("%sSelection"), *Name.ToString()), FText::GetEmpty(), 15,
			CharacterCustomizationUI::AccentColor);
		ValueText->SetMinDesiredWidth(205.0f);
		ValueText->SetJustification(ETextJustify::Center);
		UHorizontalBoxSlot* ValueSlot = Row->AddChildToHorizontalBox(ValueText);
		ValueSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		ValueSlot->SetVerticalAlignment(VAlign_Center);
		UButton* NextBtn = AddArrow(TEXT("Next"), TEXT("\u203A"));
		return TPair<TPair<UButton*, UButton*>, UTextBlock*>(TPair<UButton*, UButton*>(PrevBtn, NextBtn), ValueText);
	};

	auto AddSliderRow = [this, &MakeText](UVerticalBox* ParentBox, const FName Name, const FText& Label, const float MinVal, const float MaxVal, const float InitialVal, TObjectPtr<UTextBlock>& OutValueLabel)
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), Name);
		UVerticalBoxSlot* RowSlot = ParentBox->AddChildToVerticalBox(Row);
		RowSlot->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 2.0f));

		UTextBlock* Lbl = MakeText(*FString::Printf(TEXT("%sLabel"), *Name.ToString()), Label, 13, CharacterCustomizationUI::SecondaryTextColor);
		Lbl->SetMinDesiredWidth(155.0f);
		UHorizontalBoxSlot* LblSlot = Row->AddChildToHorizontalBox(Lbl);
		LblSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
		LblSlot->SetVerticalAlignment(VAlign_Center);

		USlider* Slider = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass(), *FString::Printf(TEXT("%sSlider"), *Name.ToString()));
		Slider->SetMinValue(MinVal);
		Slider->SetMaxValue(MaxVal);
		Slider->SetValue(InitialVal);
		Slider->SetSliderBarColor(FLinearColor(0.18f, 0.28f, 0.40f, 1.0f));
		Slider->SetSliderHandleColor(CharacterCustomizationUI::AccentColor);
		UHorizontalBoxSlot* SliderSlot = Row->AddChildToHorizontalBox(Slider);
		SliderSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		SliderSlot->SetPadding(FMargin(8.0f, 0.0f));
		SliderSlot->SetVerticalAlignment(VAlign_Center);

		OutValueLabel = MakeText(*FString::Printf(TEXT("%sVal"), *Name.ToString()), FText::GetEmpty(), 12, CharacterCustomizationUI::PrimaryTextColor);
		OutValueLabel->SetMinDesiredWidth(52.0f);
		OutValueLabel->SetJustification(ETextJustify::Right);
		UHorizontalBoxSlot* ValSlot = Row->AddChildToHorizontalBox(OutValueLabel);
		ValSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
		ValSlot->SetVerticalAlignment(VAlign_Center);
		return Slider;
	};

	auto AddSectionHeading = [this, &MakeText](UVerticalBox* ParentBox, const FName Name, const TCHAR* Heading)
	{
		UTextBlock* Hdr = MakeText(Name, FText::FromString(Heading), 13, CharacterCustomizationUI::SectionHeaderColor);
		UVerticalBoxSlot* HdrSlot = ParentBox->AddChildToVerticalBox(Hdr);
		HdrSlot->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 3.0f));
	};

	// Header
	TitleLabel = MakeText(TEXT("CharacterCustomizationTitle"), FText::FromString(TEXT("Create Character")), 26,
		CharacterCustomizationUI::PrimaryTextColor);
	Content->AddChildToVerticalBox(TitleLabel)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 3.0f));

	DescriptionLabel = MakeText(TEXT("CharacterCustomizationDescription"),
		FText::FromString(TEXT("Pick a preset or customize face, body, and wardrobe.")), 13,
		CharacterCustomizationUI::SecondaryTextColor);
	DescriptionLabel->SetAutoWrapText(true);
	Content->AddChildToVerticalBox(DescriptionLabel)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));

	CharacterNameLabel = MakeText(TEXT("CharacterNameLabel"),
		NSLOCTEXT("CountyCharacterCustomization", "CharacterNameLabel", "Your name"), 13,
		CharacterCustomizationUI::SecondaryTextColor);
	CharacterNameLabel->SetVisibility(ESlateVisibility::Collapsed);
	Content->AddChildToVerticalBox(CharacterNameLabel)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 3.0f));

	CharacterNameInput = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), TEXT("CharacterNameInput"));
	CharacterNameInput->SetHintText(NSLOCTEXT("CountyCharacterCustomization", "CharacterNameHint", "Enter your name"));
	CharacterNameInput->OnTextChanged.AddDynamic(this, &UCharacterCustomizationWidget::HandleCharacterNameChanged);
	CharacterNameInput->SetVisibility(ESlateVisibility::Collapsed);
	Content->AddChildToVerticalBox(CharacterNameInput)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));

	// Shared Spin + Mode bar (always visible so player can rotate from any tab!)
	UHorizontalBox* ToolbarRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("CreatorToolbarRow"));
	Content->AddChildToVerticalBox(ToolbarRow)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));
	auto AddToolbarBtn = [ToolbarRow, &MakeStyledButton](const FName Name, const TCHAR* Label, const FLinearColor Color)
	{
		UButton* Btn = MakeStyledButton(Name, FText::FromString(Label), Color, 13);
		UHorizontalBoxSlot* BtnSlot = ToolbarRow->AddChildToHorizontalBox(Btn);
		BtnSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		BtnSlot->SetPadding(FMargin(3.0f, 0.0f));
		return Btn;
	};
	AddToolbarBtn(TEXT("SpinLeftBtn"), TEXT("\u2039 Spin L"), CharacterCustomizationUI::ButtonColor)->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SpinCharacterLeft);
	AddToolbarBtn(TEXT("SpinRightBtn"), TEXT("Spin R \u203A"), CharacterCustomizationUI::ButtonColor)->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SpinCharacterRight);
	AddToolbarBtn(TEXT("ModeWardrobeBtn"), TEXT("Wardrobe"), CharacterCustomizationUI::SubModeBtnColor)->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::OpenMainPanel);
	AddToolbarBtn(TEXT("ModeFaceBtn"), TEXT("Modify Face"), CharacterCustomizationUI::AccentColor)->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::OpenFaceEditor);
	AddToolbarBtn(TEXT("ModeBodyBtn"), TEXT("Modify Body"), CharacterCustomizationUI::SubModeBtnColor)->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::OpenBodyEditor);

	// ============================ MAIN PANEL ============================
	MainPanelBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("CreatorMainPanel"));
	Content->AddChildToVerticalBox(MainPanelBox);

	AddSectionHeading(MainPanelBox, TEXT("PresetsHeading"), TEXT("PRESETS (ONE-CLICK)"));
	for (int32 RowIdx = 0; RowIdx < 2; ++RowIdx)
	{
		UHorizontalBox* PresetRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), *FString::Printf(TEXT("PresetGridRow%d"), RowIdx));
		MainPanelBox->AddChildToVerticalBox(PresetRow)->SetPadding(FMargin(0.0f, 3.0f));
		for (int32 ColIdx = 0; ColIdx < 3; ++ColIdx)
		{
			const int32 Idx = RowIdx * 3 + ColIdx;
			UButton* PBtn = MakeStyledButton(*FString::Printf(TEXT("PresetDirectBtn%d"), Idx),
				FText::FromString(CharacterCustomizationUI::PresetEntries[Idx].Name),
				CharacterCustomizationUI::PresetIdleColor, 13);
			UHorizontalBoxSlot* PSlot = PresetRow->AddChildToHorizontalBox(PBtn);
			PSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			PSlot->SetPadding(FMargin(3.0f, 0.0f));
			PresetButtons[Idx] = PBtn;
		}
	}
	PresetButtons[0]->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreset0);
	PresetButtons[1]->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreset1);
	PresetButtons[2]->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreset2);
	PresetButtons[3]->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreset3);
	PresetButtons[4]->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreset4);
	PresetButtons[5]->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreset5);

	// Quick camera buttons inside Main panel
	AddSectionHeading(MainPanelBox, TEXT("WardrobeHeading"), TEXT("WARDROBE"));
	// Strictly Hair, Shirt, Pants, Shoes, Hat — NO Occupation Outfit row!
	const auto HairRow = AddSelectorRow(MainPanelBox, TEXT("HairSelector"), FText::FromString(TEXT("Hair")));
	HairSelectionLabel = HairRow.Value;
	HairRow.Key.Key->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreviousHair);
	HairRow.Key.Value->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectNextHair);

	const auto ShirtRow = AddSelectorRow(MainPanelBox, TEXT("ShirtSelector"), FText::FromString(TEXT("Shirt")));
	ShirtSelectionLabel = ShirtRow.Value;
	ShirtRow.Key.Key->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreviousShirt);
	ShirtRow.Key.Value->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectNextShirt);

	const auto PantsRow = AddSelectorRow(MainPanelBox, TEXT("PantsSelector"), FText::FromString(TEXT("Pants")));
	PantsSelectionLabel = PantsRow.Value;
	PantsRow.Key.Key->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreviousPants);
	PantsRow.Key.Value->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectNextPants);

	const auto ShoesRow = AddSelectorRow(MainPanelBox, TEXT("ShoesSelector"), FText::FromString(TEXT("Shoes")));
	ShoesSelectionLabel = ShoesRow.Value;
	ShoesRow.Key.Key->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreviousShoes);
	ShoesRow.Key.Value->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectNextShoes);

	const auto HatRow = AddSelectorRow(MainPanelBox, TEXT("HatSelector"), FText::FromString(TEXT("Hat")));
	HatSelectionLabel = HatRow.Value;
	HatRow.Key.Key->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreviousHat);
	HatRow.Key.Value->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectNextHat);

	// Quick focus / zoom links at bottom of wardrobe
	UHorizontalBox* QuickZoomRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("MainQuickZoomRow"));
	MainPanelBox->AddChildToVerticalBox(QuickZoomRow)->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 0.0f));
	UButton* ZoomFullBtn = MakeStyledButton(TEXT("ZoomFullBodyBtn"), FText::FromString(TEXT("Full Body View")), CharacterCustomizationUI::PresetIdleColor, 12);
	UButton* ZoomFaceBtn = MakeStyledButton(TEXT("ZoomFaceOnlyBtn"), FText::FromString(TEXT("Zoom Face")), CharacterCustomizationUI::PresetIdleColor, 12);
	QuickZoomRow->AddChildToHorizontalBox(ZoomFullBtn)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	QuickZoomRow->AddChildToHorizontalBox(ZoomFaceBtn)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	ZoomFullBtn->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::FocusFullBody);
	ZoomFaceBtn->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::FocusFaceZoom);

	// ============================ FACE EDITOR PANEL ============================
	FacePanelBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("CreatorFacePanel"));
	Content->AddChildToVerticalBox(FacePanelBox);

	AddSectionHeading(FacePanelBox, TEXT("FaceDetailsHeading"), TEXT("SKIN, EYES, MAKEUP & PIERCINGS"));
	const auto FaceRow = AddSelectorRow(FacePanelBox, TEXT("FaceSculptSelector"), FText::FromString(TEXT("Face Sculpt")));
	FaceSculptSelectionLabel = FaceRow.Value;
	FaceRow.Key.Key->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreviousFace);
	FaceRow.Key.Value->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectNextFace);

	const auto SkinRow = AddSelectorRow(FacePanelBox, TEXT("SkinToneSelector"), FText::FromString(TEXT("Skin Tone")));
	SkinToneSelectionLabel = SkinRow.Value;
	SkinRow.Key.Key->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreviousSkinTone);
	SkinRow.Key.Value->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectNextSkinTone);

	const auto EyeColorRow = AddSelectorRow(FacePanelBox, TEXT("EyeColorSelector"), FText::FromString(TEXT("Eye Color")));
	EyeColorSelectionLabel = EyeColorRow.Value;
	EyeColorRow.Key.Key->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreviousEyeColor);
	EyeColorRow.Key.Value->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectNextEyeColor);

	const auto FacialHairRow = AddSelectorRow(FacePanelBox, TEXT("FacialHairSelector"), FText::FromString(TEXT("Facial Hair")));
	FacialHairSelectionLabel = FacialHairRow.Value;
	FacialHairRow.Key.Key->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreviousFacialHair);
	FacialHairRow.Key.Value->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectNextFacialHair);

	const auto MakeupRow = AddSelectorRow(FacePanelBox, TEXT("MakeupSelector"), FText::FromString(TEXT("Makeup")));
	MakeupSelectionLabel = MakeupRow.Value;
	MakeupRow.Key.Key->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreviousMakeup);
	MakeupRow.Key.Value->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectNextMakeup);

	const auto PiercingRow = AddSelectorRow(FacePanelBox, TEXT("PiercingSelector"), FText::FromString(TEXT("Piercings")));
	PiercingSelectionLabel = PiercingRow.Value;
	PiercingRow.Key.Key->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreviousPiercing);
	PiercingRow.Key.Value->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectNextPiercing);

	// 13 Face Sculpt Sliders grouped: Eyes, Nose, Ears, Face Shape
	AddSectionHeading(FacePanelBox, TEXT("FaceEyesHeading"), TEXT("EYES"));
	FaceSliders[6] = AddSliderRow(FacePanelBox, TEXT("EyeSize"), FText::FromString(TEXT("Eye Size")), -1.0f, 1.0f, 0.0f, FaceSliderLabels[6]);
	FaceSliders[7] = AddSliderRow(FacePanelBox, TEXT("EyeSpacing"), FText::FromString(TEXT("Eye Spacing")), -1.0f, 1.0f, 0.0f, FaceSliderLabels[7]);
	FaceSliders[8] = AddSliderRow(FacePanelBox, TEXT("EyeTilt"), FText::FromString(TEXT("Eye Tilt")), -1.0f, 1.0f, 0.0f, FaceSliderLabels[8]);

	AddSectionHeading(FacePanelBox, TEXT("FaceNoseHeading"), TEXT("NOSE"));
	FaceSliders[0] = AddSliderRow(FacePanelBox, TEXT("NoseWidth"), FText::FromString(TEXT("Nose Width")), -1.0f, 1.0f, 0.0f, FaceSliderLabels[0]);
	FaceSliders[1] = AddSliderRow(FacePanelBox, TEXT("NoseLength"), FText::FromString(TEXT("Nose Length")), -1.0f, 1.0f, 0.0f, FaceSliderLabels[1]);
	FaceSliders[2] = AddSliderRow(FacePanelBox, TEXT("NoseHeight"), FText::FromString(TEXT("Nose Height")), -1.0f, 1.0f, 0.0f, FaceSliderLabels[2]);

	AddSectionHeading(FacePanelBox, TEXT("FaceEarsHeading"), TEXT("EARS"));
	FaceSliders[11] = AddSliderRow(FacePanelBox, TEXT("EarSize"), FText::FromString(TEXT("Ear Size")), -1.0f, 1.0f, 0.0f, FaceSliderLabels[11]);

	AddSectionHeading(FacePanelBox, TEXT("FaceShapeHeading"), TEXT("FACE SHAPE"));
	FaceSliders[3] = AddSliderRow(FacePanelBox, TEXT("JawWidth"), FText::FromString(TEXT("Jaw Width")), -1.0f, 1.0f, 0.0f, FaceSliderLabels[3]);
	FaceSliders[4] = AddSliderRow(FacePanelBox, TEXT("Chin"), FText::FromString(TEXT("Chin")), -1.0f, 1.0f, 0.0f, FaceSliderLabels[4]);
	FaceSliders[5] = AddSliderRow(FacePanelBox, TEXT("Cheekbones"), FText::FromString(TEXT("Cheekbones")), -1.0f, 1.0f, 0.0f, FaceSliderLabels[5]);
	FaceSliders[9] = AddSliderRow(FacePanelBox, TEXT("Lips"), FText::FromString(TEXT("Lips")), -1.0f, 1.0f, 0.0f, FaceSliderLabels[9]);
	FaceSliders[10] = AddSliderRow(FacePanelBox, TEXT("MouthWidth"), FText::FromString(TEXT("Mouth Width")), -1.0f, 1.0f, 0.0f, FaceSliderLabels[10]);
	FaceSliders[12] = AddSliderRow(FacePanelBox, TEXT("Forehead"), FText::FromString(TEXT("Forehead")), -1.0f, 1.0f, 0.0f, FaceSliderLabels[12]);

	FaceSliders[0]->OnValueChanged.AddDynamic(this, &UCharacterCustomizationWidget::HandleNoseWidthChanged);
	FaceSliders[1]->OnValueChanged.AddDynamic(this, &UCharacterCustomizationWidget::HandleNoseLengthChanged);
	FaceSliders[2]->OnValueChanged.AddDynamic(this, &UCharacterCustomizationWidget::HandleNoseHeightChanged);
	FaceSliders[3]->OnValueChanged.AddDynamic(this, &UCharacterCustomizationWidget::HandleJawWidthChanged);
	FaceSliders[4]->OnValueChanged.AddDynamic(this, &UCharacterCustomizationWidget::HandleChinChanged);
	FaceSliders[5]->OnValueChanged.AddDynamic(this, &UCharacterCustomizationWidget::HandleCheekbonesChanged);
	FaceSliders[6]->OnValueChanged.AddDynamic(this, &UCharacterCustomizationWidget::HandleEyeSizeChanged);
	FaceSliders[7]->OnValueChanged.AddDynamic(this, &UCharacterCustomizationWidget::HandleEyeSpacingChanged);
	FaceSliders[8]->OnValueChanged.AddDynamic(this, &UCharacterCustomizationWidget::HandleEyeTiltChanged);
	FaceSliders[9]->OnValueChanged.AddDynamic(this, &UCharacterCustomizationWidget::HandleLipsChanged);
	FaceSliders[10]->OnValueChanged.AddDynamic(this, &UCharacterCustomizationWidget::HandleMouthWidthChanged);
	FaceSliders[11]->OnValueChanged.AddDynamic(this, &UCharacterCustomizationWidget::HandleEarSizeChanged);
	FaceSliders[12]->OnValueChanged.AddDynamic(this, &UCharacterCustomizationWidget::HandleForeheadChanged);

	// ============================ BODY EDITOR PANEL ============================
	BodyPanelBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("CreatorBodyPanel"));
	Content->AddChildToVerticalBox(BodyPanelBox);

	AddSectionHeading(BodyPanelBox, TEXT("BodyFrameHeading"), TEXT("BODY FRAME & SHAPE"));
	const auto BodyRow = AddSelectorRow(BodyPanelBox, TEXT("BodyFrameSelector"), FText::FromString(TEXT("Frame")));
	BodyFrameSelectionLabel = BodyRow.Value;
	BodyRow.Key.Key->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreviousBody);
	BodyRow.Key.Value->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectNextBody);

	BodySliders[0] = AddSliderRow(BodyPanelBox, TEXT("BodyHeight"), FText::FromString(TEXT("Height")), 0.0f, 1.0f, BodyHeight, BodySliderLabels[0]);
	BodySliders[1] = AddSliderRow(BodyPanelBox, TEXT("BodyWeight"), FText::FromString(TEXT("Weight / Build")), 0.0f, 1.0f, BodyFat, BodySliderLabels[1]);
	BodySliders[2] = AddSliderRow(BodyPanelBox, TEXT("BodyMuscle"), FText::FromString(TEXT("Muscularity")), 0.0f, 1.0f, BodyMuscularity, BodySliderLabels[2]);
	BodySliders[3] = AddSliderRow(BodyPanelBox, TEXT("BodyProportions"), FText::FromString(TEXT("Proportions")), 0.0f, 1.0f, BodyProportions, BodySliderLabels[3]);
	BodySliders[4] = AddSliderRow(BodyPanelBox, TEXT("BodyChest"), FText::FromString(TEXT("Chest / Silhouette")), 0.0f, 1.0f, BodyChestSilhouette, BodySliderLabels[4]);
	BodySliders[5] = AddSliderRow(BodyPanelBox, TEXT("BodyAge"), FText::FromString(TEXT("Age Mature")), 0.0f, 1.0f, BodyAgeMature, BodySliderLabels[5]);

	BodySliders[0]->OnValueChanged.AddDynamic(this, &UCharacterCustomizationWidget::HandleHeightChanged);
	BodySliders[1]->OnValueChanged.AddDynamic(this, &UCharacterCustomizationWidget::HandleWeightChanged);
	BodySliders[2]->OnValueChanged.AddDynamic(this, &UCharacterCustomizationWidget::HandleMuscularityChanged);
	BodySliders[3]->OnValueChanged.AddDynamic(this, &UCharacterCustomizationWidget::HandleProportionsChanged);
	BodySliders[4]->OnValueChanged.AddDynamic(this, &UCharacterCustomizationWidget::HandleChestSilhouetteChanged);
	BodySliders[5]->OnValueChanged.AddDynamic(this, &UCharacterCustomizationWidget::HandleAgeMatureChanged);

	// Status & Footer Actions
	StatusLabel = MakeText(TEXT("CharacterCustomizationStatus"), FText::GetEmpty(), 13, CharacterCustomizationUI::SecondaryTextColor);
	Content->AddChildToVerticalBox(StatusLabel)->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 8.0f));

	UHorizontalBox* Actions = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("CharacterCustomizationActions"));
	Content->AddChildToVerticalBox(Actions);
	UButton* ApplyButton = MakeStyledButton(TEXT("ApplyCharacterPresetButton"), FText::FromString(TEXT("Apply and Save")), CharacterCustomizationUI::AccentColor, 15);
	ApplyLabel = Cast<UTextBlock>(ApplyButton->GetContent());
	UHorizontalBoxSlot* ApplySlot = Actions->AddChildToHorizontalBox(ApplyButton);
	ApplySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	ApplySlot->SetPadding(FMargin(3.0f, 0.0f));
	ApplyButton->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::ApplySelection);

	UButton* CloseButton = MakeStyledButton(TEXT("CloseCharacterCustomizationButton"), FText::FromString(TEXT("Close  [Esc]")),
		FLinearColor(0.12f, 0.16f, 0.22f, 1.0f), 15);
	UHorizontalBoxSlot* CloseSlot = Actions->AddChildToHorizontalBox(CloseButton);
	CloseSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	CloseSlot->SetPadding(FMargin(3.0f, 0.0f));
	CloseButton->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::CloseMenu);
}

void UCharacterCustomizationWidget::UpdatePanelVisibility()
{
	if (MainPanelBox)
	{
		MainPanelBox->SetVisibility(ActivePanelMode == ECountyCreatorPanelMode::Main ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (FacePanelBox)
	{
		FacePanelBox->SetVisibility(ActivePanelMode == ECountyCreatorPanelMode::Face ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (BodyPanelBox)
	{
		BodyPanelBox->SetVisibility(ActivePanelMode == ECountyCreatorPanelMode::Body ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

void UCharacterCustomizationWidget::RefreshPresetButtonHighlights()
{
	for (int32 Idx = 0; Idx < 6; ++Idx)
	{
		if (PresetButtons[Idx])
		{
			PresetButtons[Idx]->SetBackgroundColor(Idx == SelectedPresetIndex
				? CharacterCustomizationUI::PresetSelectedColor
				: CharacterCustomizationUI::PresetIdleColor);
		}
	}
}

void UCharacterCustomizationWidget::RefreshSelectionLabels()
{
	RefreshPresetButtonHighlights();
	if (HairSelectionLabel) HairSelectionLabel->SetText(FText::FromString(CharacterCustomizationUI::HairNames[SelectedHairIndex]));
	if (ShirtSelectionLabel) ShirtSelectionLabel->SetText(FText::FromString(CharacterCustomizationUI::ShirtNames[SelectedShirtIndex]));
	if (PantsSelectionLabel) PantsSelectionLabel->SetText(FText::FromString(CharacterCustomizationUI::PantsNames[SelectedPantsIndex]));
	if (ShoesSelectionLabel) ShoesSelectionLabel->SetText(FText::FromString(CharacterCustomizationUI::ShoesNames[SelectedShoesIndex]));
	if (HatSelectionLabel) HatSelectionLabel->SetText(FText::FromString(CharacterCustomizationUI::HatNames[SelectedHatIndex]));

	if (BodyFrameSelectionLabel) BodyFrameSelectionLabel->SetText(FText::FromString(CharacterCustomizationUI::BodyNames[SelectedBodyIndex]));
	if (FaceSculptSelectionLabel) FaceSculptSelectionLabel->SetText(FText::FromString(CharacterCustomizationUI::FaceNames[SelectedFaceIndex]));
	if (SkinToneSelectionLabel) SkinToneSelectionLabel->SetText(FText::FromString(CharacterCustomizationUI::SkinToneNames[SelectedSkinToneIndex]));
	if (EyeColorSelectionLabel) EyeColorSelectionLabel->SetText(FText::FromString(CharacterCustomizationUI::EyeColorNames[SelectedEyeColorIndex]));
	if (FacialHairSelectionLabel) FacialHairSelectionLabel->SetText(FText::FromString(CharacterCustomizationUI::FacialHairNames[SelectedFacialHairIndex]));
	if (MakeupSelectionLabel) MakeupSelectionLabel->SetText(FText::FromString(CharacterCustomizationUI::MakeupNames[SelectedMakeupIndex]));
	if (PiercingSelectionLabel) PiercingSelectionLabel->SetText(FText::FromString(CharacterCustomizationUI::PiercingNames[SelectedPiercingIndex]));

	PublishPreviewSelection();
}

void UCharacterCustomizationWidget::SyncFaceSlidersFromPreset(const int32 FaceIdx)
{
	const int32 SafeFace = WrapIndex(FaceIdx, CharacterCustomizationUI::FaceCount);
	bSuppressSliderEvents = true;
	for (int32 Idx = 0; Idx < 13; ++Idx)
	{
		FaceMorphValues[Idx] = CharacterCustomizationUI::FacePresetMorphs[SafeFace][Idx];
		if (FaceSliders[Idx]) FaceSliders[Idx]->SetValue(FaceMorphValues[Idx]);
		if (FaceSliderLabels[Idx]) FaceSliderLabels[Idx]->SetText(CharacterCustomizationUI::FormatSigned(FaceMorphValues[Idx]));
	}
	bSuppressSliderEvents = false;
}

void UCharacterCustomizationWidget::SyncBodySlidersFromState()
{
	bSuppressSliderEvents = true;
	const float Vals[6] = {BodyHeight, BodyFat, BodyMuscularity, BodyProportions, BodyChestSilhouette, BodyAgeMature};
	for (int32 Idx = 0; Idx < 6; ++Idx)
	{
		if (BodySliders[Idx]) BodySliders[Idx]->SetValue(Vals[Idx]);
		if (BodySliderLabels[Idx]) BodySliderLabels[Idx]->SetText(CharacterCustomizationUI::FormatPercent(Vals[Idx]));
	}
	bSuppressSliderEvents = false;
}

void UCharacterCustomizationWidget::BroadcastDetailState()
{
	OnDetailAppearanceChanged.Broadcast(SelectedSkinToneIndex, SelectedEyeColorIndex, SelectedFacialHairIndex, SelectedMakeupIndex, SelectedPiercingIndex);
}

void UCharacterCustomizationWidget::BroadcastBodyState()
{
	OnBodyShapeChanged.Broadcast(BodyHeight, BodyFat, BodyMuscularity, BodyProportions, BodyChestSilhouette, BodyAgeMature);
}

void UCharacterCustomizationWidget::HandleFaceMorphSlider(const int32 MorphIdx, const float Value)
{
	if (bSuppressSliderEvents || MorphIdx < 0 || MorphIdx >= 13)
	{
		return;
	}
	const float Clamped = FMath::Clamp(Value, -1.0f, 1.0f);
	FaceMorphValues[MorphIdx] = Clamped;
	if (FaceSliderLabels[MorphIdx])
	{
		FaceSliderLabels[MorphIdx]->SetText(CharacterCustomizationUI::FormatSigned(Clamped));
	}
	OnFaceMorphChanged.Broadcast(FName(CharacterCustomizationUI::FacialMorphNames[MorphIdx]), Clamped);
}

void UCharacterCustomizationWidget::ApplyPresetIndex(const int32 PresetIdx)
{
	SelectedPresetIndex = WrapIndex(PresetIdx, CharacterCustomizationUI::PresetCount);
	const auto& P = CharacterCustomizationUI::PresetEntries[SelectedPresetIndex];
	SelectedBodyIndex = P.Body;
	SelectedFaceIndex = P.Face;
	SelectedHairIndex = P.Hair;
	SelectedShirtIndex = P.Shirt;
	SelectedPantsIndex = P.Pants;
	SelectedShoesIndex = P.Shoes;
	SelectedHatIndex = P.Hat;
	SelectedOutfitIndex = CharacterCustomizationUI::CustomOutfitIndex;
	SelectedSkinToneIndex = P.SkinTone;
	SelectedEyeColorIndex = P.EyeColor;
	SelectedFacialHairIndex = P.FacialHair;
	SelectedMakeupIndex = P.Makeup;
	SelectedPiercingIndex = P.Piercing;
	BodyHeight = P.Height;
	BodyFat = P.BodyFat;
	BodyMuscularity = P.Muscularity;
	BodyProportions = P.Proportions;
	BodyChestSilhouette = P.Chest;
	BodyAgeMature = P.AgeMature;

	SyncFaceSlidersFromPreset(SelectedFaceIndex);
	SyncBodySlidersFromState();
	OnPresetApplied.Broadcast(SelectedPresetIndex);
	OnPreviewFocusChanged.Broadcast(0);
	RefreshSelectionLabels();
	BroadcastDetailState();
	BroadcastBodyState();
	SetStatus(FText::GetEmpty());
}

void UCharacterCustomizationWidget::SelectPreset0() { ApplyPresetIndex(0); }
void UCharacterCustomizationWidget::SelectPreset1() { ApplyPresetIndex(1); }
void UCharacterCustomizationWidget::SelectPreset2() { ApplyPresetIndex(2); }
void UCharacterCustomizationWidget::SelectPreset3() { ApplyPresetIndex(3); }
void UCharacterCustomizationWidget::SelectPreset4() { ApplyPresetIndex(4); }
void UCharacterCustomizationWidget::SelectPreset5() { ApplyPresetIndex(5); }

void UCharacterCustomizationWidget::FocusFullBody() { OnPreviewFocusChanged.Broadcast(0); }
void UCharacterCustomizationWidget::FocusFaceZoom() { OnPreviewFocusChanged.Broadcast(1); }
void UCharacterCustomizationWidget::OpenFaceEditor() { ShowPanelMode(ECountyCreatorPanelMode::Face); }
void UCharacterCustomizationWidget::OpenBodyEditor() { ShowPanelMode(ECountyCreatorPanelMode::Body); }
void UCharacterCustomizationWidget::OpenMainPanel() { ShowPanelMode(ECountyCreatorPanelMode::Main); }
void UCharacterCustomizationWidget::SpinCharacterLeft() { OnPreviewSpinRequested.Broadcast(-CharacterCustomizationUI::SpinStepDegrees); }
void UCharacterCustomizationWidget::SpinCharacterRight() { OnPreviewSpinRequested.Broadcast(CharacterCustomizationUI::SpinStepDegrees); }

void UCharacterCustomizationWidget::SelectPreviousBody() { SelectedBodyIndex = WrapIndex(SelectedBodyIndex - 1, CharacterCustomizationUI::BodyCount); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectNextBody() { SelectedBodyIndex = WrapIndex(SelectedBodyIndex + 1, CharacterCustomizationUI::BodyCount); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectPreviousFace() { SelectedFaceIndex = WrapIndex(SelectedFaceIndex - 1, CharacterCustomizationUI::FaceCount); SyncFaceSlidersFromPreset(SelectedFaceIndex); OnPreviewFocusChanged.Broadcast(1); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectNextFace() { SelectedFaceIndex = WrapIndex(SelectedFaceIndex + 1, CharacterCustomizationUI::FaceCount); SyncFaceSlidersFromPreset(SelectedFaceIndex); OnPreviewFocusChanged.Broadcast(1); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectPreviousHair() { SelectedHairIndex = WrapIndex(SelectedHairIndex - 1, CharacterCustomizationUI::HairCount); OnPreviewFocusChanged.Broadcast(1); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectNextHair() { SelectedHairIndex = WrapIndex(SelectedHairIndex + 1, CharacterCustomizationUI::HairCount); OnPreviewFocusChanged.Broadcast(1); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectPreviousShirt() { SelectedShirtIndex = WrapIndex(SelectedShirtIndex - 1, CharacterCustomizationUI::ShirtCount); SelectedOutfitIndex = CharacterCustomizationUI::CustomOutfitIndex; OnPreviewFocusChanged.Broadcast(2); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectNextShirt() { SelectedShirtIndex = WrapIndex(SelectedShirtIndex + 1, CharacterCustomizationUI::ShirtCount); SelectedOutfitIndex = CharacterCustomizationUI::CustomOutfitIndex; OnPreviewFocusChanged.Broadcast(2); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectPreviousPants() { SelectedPantsIndex = WrapIndex(SelectedPantsIndex - 1, CharacterCustomizationUI::PantsCount); SelectedOutfitIndex = CharacterCustomizationUI::CustomOutfitIndex; OnPreviewFocusChanged.Broadcast(3); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectNextPants() { SelectedPantsIndex = WrapIndex(SelectedPantsIndex + 1, CharacterCustomizationUI::PantsCount); SelectedOutfitIndex = CharacterCustomizationUI::CustomOutfitIndex; OnPreviewFocusChanged.Broadcast(3); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectPreviousShoes() { SelectedShoesIndex = WrapIndex(SelectedShoesIndex - 1, CharacterCustomizationUI::ShoesCount); SelectedOutfitIndex = CharacterCustomizationUI::CustomOutfitIndex; OnPreviewFocusChanged.Broadcast(3); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectNextShoes() { SelectedShoesIndex = WrapIndex(SelectedShoesIndex + 1, CharacterCustomizationUI::ShoesCount); SelectedOutfitIndex = CharacterCustomizationUI::CustomOutfitIndex; OnPreviewFocusChanged.Broadcast(3); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectPreviousHat() { SelectedHatIndex = WrapIndex(SelectedHatIndex - 1, CharacterCustomizationUI::HatCount); SelectedOutfitIndex = CharacterCustomizationUI::CustomOutfitIndex; OnPreviewFocusChanged.Broadcast(1); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectNextHat() { SelectedHatIndex = WrapIndex(SelectedHatIndex + 1, CharacterCustomizationUI::HatCount); SelectedOutfitIndex = CharacterCustomizationUI::CustomOutfitIndex; OnPreviewFocusChanged.Broadcast(1); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }

void UCharacterCustomizationWidget::SelectPreviousSkinTone() { SelectedSkinToneIndex = WrapIndex(SelectedSkinToneIndex - 1, CharacterCustomizationUI::SkinToneCount); RefreshSelectionLabels(); BroadcastDetailState(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectNextSkinTone() { SelectedSkinToneIndex = WrapIndex(SelectedSkinToneIndex + 1, CharacterCustomizationUI::SkinToneCount); RefreshSelectionLabels(); BroadcastDetailState(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectPreviousEyeColor() { SelectedEyeColorIndex = WrapIndex(SelectedEyeColorIndex - 1, CharacterCustomizationUI::EyeColorCount); RefreshSelectionLabels(); BroadcastDetailState(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectNextEyeColor() { SelectedEyeColorIndex = WrapIndex(SelectedEyeColorIndex + 1, CharacterCustomizationUI::EyeColorCount); RefreshSelectionLabels(); BroadcastDetailState(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectPreviousFacialHair() { SelectedFacialHairIndex = WrapIndex(SelectedFacialHairIndex - 1, CharacterCustomizationUI::FacialHairCount); RefreshSelectionLabels(); BroadcastDetailState(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectNextFacialHair() { SelectedFacialHairIndex = WrapIndex(SelectedFacialHairIndex + 1, CharacterCustomizationUI::FacialHairCount); RefreshSelectionLabels(); BroadcastDetailState(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectPreviousMakeup() { SelectedMakeupIndex = WrapIndex(SelectedMakeupIndex - 1, CharacterCustomizationUI::MakeupCount); RefreshSelectionLabels(); BroadcastDetailState(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectNextMakeup() { SelectedMakeupIndex = WrapIndex(SelectedMakeupIndex + 1, CharacterCustomizationUI::MakeupCount); RefreshSelectionLabels(); BroadcastDetailState(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectPreviousPiercing() { SelectedPiercingIndex = WrapIndex(SelectedPiercingIndex - 1, CharacterCustomizationUI::PiercingCount); RefreshSelectionLabels(); BroadcastDetailState(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectNextPiercing() { SelectedPiercingIndex = WrapIndex(SelectedPiercingIndex + 1, CharacterCustomizationUI::PiercingCount); RefreshSelectionLabels(); BroadcastDetailState(); SetStatus(FText::GetEmpty()); }

void UCharacterCustomizationWidget::HandleNoseWidthChanged(float Value) { HandleFaceMorphSlider(0, Value); }
void UCharacterCustomizationWidget::HandleNoseLengthChanged(float Value) { HandleFaceMorphSlider(1, Value); }
void UCharacterCustomizationWidget::HandleNoseHeightChanged(float Value) { HandleFaceMorphSlider(2, Value); }
void UCharacterCustomizationWidget::HandleJawWidthChanged(float Value) { HandleFaceMorphSlider(3, Value); }
void UCharacterCustomizationWidget::HandleChinChanged(float Value) { HandleFaceMorphSlider(4, Value); }
void UCharacterCustomizationWidget::HandleCheekbonesChanged(float Value) { HandleFaceMorphSlider(5, Value); }
void UCharacterCustomizationWidget::HandleEyeSizeChanged(float Value) { HandleFaceMorphSlider(6, Value); }
void UCharacterCustomizationWidget::HandleEyeSpacingChanged(float Value) { HandleFaceMorphSlider(7, Value); }
void UCharacterCustomizationWidget::HandleEyeTiltChanged(float Value) { HandleFaceMorphSlider(8, Value); }
void UCharacterCustomizationWidget::HandleLipsChanged(float Value) { HandleFaceMorphSlider(9, Value); }
void UCharacterCustomizationWidget::HandleMouthWidthChanged(float Value) { HandleFaceMorphSlider(10, Value); }
void UCharacterCustomizationWidget::HandleEarSizeChanged(float Value) { HandleFaceMorphSlider(11, Value); }
void UCharacterCustomizationWidget::HandleForeheadChanged(float Value) { HandleFaceMorphSlider(12, Value); }

void UCharacterCustomizationWidget::HandleHeightChanged(float Value)
{
	if (bSuppressSliderEvents) return;
	BodyHeight = FMath::Clamp(Value, 0.0f, 1.0f);
	if (BodySliderLabels[0]) BodySliderLabels[0]->SetText(CharacterCustomizationUI::FormatPercent(BodyHeight));
	BroadcastBodyState();
}

void UCharacterCustomizationWidget::HandleWeightChanged(float Value)
{
	if (bSuppressSliderEvents) return;
	BodyFat = FMath::Clamp(Value, 0.0f, 1.0f);
	if (BodySliderLabels[1]) BodySliderLabels[1]->SetText(CharacterCustomizationUI::FormatPercent(BodyFat));
	BroadcastBodyState();
}

void UCharacterCustomizationWidget::HandleMuscularityChanged(float Value)
{
	if (bSuppressSliderEvents) return;
	BodyMuscularity = FMath::Clamp(Value, 0.0f, 1.0f);
	if (BodySliderLabels[2]) BodySliderLabels[2]->SetText(CharacterCustomizationUI::FormatPercent(BodyMuscularity));
	BroadcastBodyState();
}

void UCharacterCustomizationWidget::HandleProportionsChanged(float Value)
{
	if (bSuppressSliderEvents) return;
	BodyProportions = FMath::Clamp(Value, 0.0f, 1.0f);
	if (BodySliderLabels[3]) BodySliderLabels[3]->SetText(CharacterCustomizationUI::FormatPercent(BodyProportions));
	BroadcastBodyState();
}

void UCharacterCustomizationWidget::HandleChestSilhouetteChanged(float Value)
{
	if (bSuppressSliderEvents) return;
	BodyChestSilhouette = FMath::Clamp(Value, 0.0f, 1.0f);
	if (BodySliderLabels[4]) BodySliderLabels[4]->SetText(CharacterCustomizationUI::FormatPercent(BodyChestSilhouette));
	BroadcastBodyState();
}

void UCharacterCustomizationWidget::HandleAgeMatureChanged(float Value)
{
	if (bSuppressSliderEvents) return;
	BodyAgeMature = FMath::Clamp(Value, 0.0f, 1.0f);
	if (BodySliderLabels[5]) BodySliderLabels[5]->SetText(CharacterCustomizationUI::FormatPercent(BodyAgeMature));
	BroadcastBodyState();
}

void UCharacterCustomizationWidget::ApplySelection()
{
	OnApplyRequested.Broadcast(
		SelectedBodyIndex, SelectedFaceIndex, SelectedHairIndex,
		SelectedShirtIndex, SelectedPantsIndex, SelectedShoesIndex, SelectedHatIndex, SelectedOutfitIndex);
}

void UCharacterCustomizationWidget::CloseMenu()
{
	OnCloseRequested.Broadcast();
}
