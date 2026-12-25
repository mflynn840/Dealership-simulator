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
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/TextureRenderTarget2D.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"

namespace CharacterCustomizationUI
{
	const FLinearColor PanelColor(0.025f, 0.035f, 0.055f, 0.98f);
	const FLinearColor AccentColor(0.19f, 0.62f, 0.95f, 1.0f);
	const FLinearColor PrimaryTextColor(0.93f, 0.96f, 1.0f, 1.0f);
	const FLinearColor SecondaryTextColor(0.58f, 0.66f, 0.75f, 1.0f);
	const FLinearColor ErrorColor(1.0f, 0.42f, 0.34f, 1.0f);
	const TCHAR* BodyNames[] = {TEXT("Male body"), TEXT("Female body")};
	const TCHAR* FaceNames[] = {
		TEXT("Classic"), TEXT("Broad"), TEXT("Soft"), TEXT("Angular"), TEXT("Round"),
		TEXT("Sharp"), TEXT("Wide eyes"), TEXT("Narrow features"), TEXT("High cheekbones"), TEXT("Button nose")
	};
	struct FPresetEntry { const TCHAR* Name; int32 Body; int32 Face; int32 Hair; int32 Shirt; int32 Pants; int32 Shoes; int32 Hat; };
	const FPresetEntry PresetEntries[] = {
		{TEXT("Marcus (Man)"),  0, 0, 7,  7,  5, 1, 0},
		{TEXT("Liam (Man)"),    0, 5, 17, 5,  7, 1, 0},
		{TEXT("Mateo (Man)"),   0, 1, 19, 14, 9, 0, 0},
		{TEXT("Kenji (Man)"),   0, 7, 20, 9,  8, 3, 0},
		{TEXT("Devon (Man)"),   0, 4, 18, 8, 12, 4, 0},
		{TEXT("Elena (Woman)"), 1, 8, 11, 12, 9, 3, 0},
		{TEXT("Maya (Woman)"),  1, 6, 15, 9,  5, 1, 0},
		{TEXT("Hannah (Woman)"),1, 2, 14, 11, 10, 2, 0},
		{TEXT("Chloe (Woman)"), 1, 9, 13, 6,  1, 0, 0},
		{TEXT("Nadia (Woman)"), 1, 3, 12, 13, 8, 1, 0},
	};
	constexpr int32 PresetCount = UE_ARRAY_COUNT(PresetEntries);
	const TCHAR* HairNames[] = {
		TEXT("Bald / no hair"), TEXT("Afro"), TEXT("Bob 1"), TEXT("Bob 2"), TEXT("Braids"),
		TEXT("Long"), TEXT("Ponytail"), TEXT("Buzz cut"), TEXT("Short 1"), TEXT("Short crop"), TEXT("Short 2"),
		TEXT("Wavy Auburn Long"), TEXT("Platinum Sleek Bob"), TEXT("Espresso Ponytail"), TEXT("Golden Bob"),
		TEXT("Midnight Braids"), TEXT("Silver Short Crop"), TEXT("Chestnut Textured"), TEXT("Copper Afro"),
		TEXT("Sandy Side Part"), TEXT("Jet Black Undercut")
	};
	const TCHAR* ShirtNames[] = {
		TEXT("T-shirt"), TEXT("Button-up"), TEXT("Hoodie"), TEXT("Jacket"), TEXT("Polo"),
		TEXT("Flannel Button-Up"), TEXT("Denim Jacket"), TEXT("Leather Biker Jacket"), TEXT("Varsity Jacket"),
		TEXT("Crewneck Sweatshirt"), TEXT("Vintage Graphic Tee"), TEXT("Ribbed Turtleneck"),
		TEXT("Tailored Navy Blazer"), TEXT("Olive Utility Shirt"), TEXT("Striped Rugby Polo")
	};
	const TCHAR* PantsNames[] = {
		TEXT("Jeans"), TEXT("Shorts"), TEXT("Cargo pants"), TEXT("Wool trousers"), TEXT("Harem pants"),
		TEXT("Dark Indigo Jeans"), TEXT("Stonewash Jeans"), TEXT("Khaki Chinos"), TEXT("Olive Cargo Pants"),
		TEXT("Black Slim Trousers"), TEXT("Charcoal Slacks"), TEXT("Woodland Camo Pants"),
		TEXT("Athletic Joggers"), TEXT("Rust Corduroy Pants"), TEXT("Cream Linen Trousers")
	};
	const TCHAR* ShoesNames[] = {TEXT("Shoes"), TEXT("Boots"), TEXT("T-bar shoes"), TEXT("Ankle boots"), TEXT("Hero boots")};
	const TCHAR* HatNames[] = {TEXT("None"), TEXT("Cloche hat"), TEXT("Wide-brim hat"), TEXT("Knit cap"), TEXT("Newsboy cap"), TEXT("Baseball cap")};
	const TCHAR* OutfitNames[] = {TEXT("Everyday"), TEXT("Police officer"), TEXT("Paramedic"), TEXT("Judge"), TEXT("Criminal"), TEXT("Custom")};
	const FLinearColor ButtonColor(0.10f, 0.20f, 0.31f, 1.0f);
	constexpr int32 BodyCount = UE_ARRAY_COUNT(BodyNames);
	constexpr int32 FaceCount = UE_ARRAY_COUNT(FaceNames);
	constexpr int32 HairCount = UE_ARRAY_COUNT(HairNames);
	constexpr int32 ShirtCount = UE_ARRAY_COUNT(ShirtNames);
	constexpr int32 PantsCount = UE_ARRAY_COUNT(PantsNames);
	constexpr int32 ShoesCount = UE_ARRAY_COUNT(ShoesNames);
	constexpr int32 HatCount = UE_ARRAY_COUNT(HatNames);
	constexpr int32 OutfitCount = UE_ARRAY_COUNT(OutfitNames);
}

void UCharacterCustomizationWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	BuildMenu();
	RefreshSelectionLabels();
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
		CloseMenu();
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
	CardSlot->SetAnchors(FAnchors(0.045f, 0.065f, 0.54f, 0.935f));
	CardSlot->SetAlignment(FVector2D::ZeroVector);
	CardSlot->SetOffsets(FMargin(0.0f));
	TitleLabel->SetText(NSLOCTEXT("CountyCharacterCustomization", "CreationTitle", "Create Character"));
	DescriptionLabel->SetText(NSLOCTEXT("CountyCharacterCustomization", "CreationDescription", "Choose your appearance before arriving in Enterprise County."));
	if (CharacterNameLabel) CharacterNameLabel->SetVisibility(ESlateVisibility::Visible);
	if (CharacterNameInput) CharacterNameInput->SetVisibility(ESlateVisibility::Visible);
	ApplyLabel->SetText(NSLOCTEXT("CountyCharacterCustomization", "CreationApply", "Start New Game"));
}

void UCharacterCustomizationWidget::SetChangeMode()
{
	if (CreationBackdrop) CreationBackdrop->SetVisibility(ESlateVisibility::Collapsed);
	if (CardSize)
	{
		CardSize->SetWidthOverride(660.0f);
		CardSize->SetHeightOverride(660.0f);
	}
	if (CardSlot)
	{
		CardSlot->SetAnchors(FAnchors(0.0f, 0.5f));
		CardSlot->SetAlignment(FVector2D(0.0f, 0.5f));
		CardSlot->SetPosition(FVector2D(36.0f, 0.0f));
		CardSlot->SetSize(FVector2D(660.0f, 660.0f));
	}
	if (TitleLabel) TitleLabel->SetText(NSLOCTEXT("CountyCharacterCustomization", "ChangeTitle", "Change Character"));
	if (DescriptionLabel) DescriptionLabel->SetText(NSLOCTEXT("CountyCharacterCustomization", "ChangeDescription", "Choose your look; edits save to this profile."));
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
	CreationBackdrop->SetBrushColor(FLinearColor(0.017f, 0.023f, 0.027f, .76f));
	TitleLabel->SetText(NSLOCTEXT("CountyCharacterCustomization", "MirrorTitle", "Getting Ready at Home"));
	DescriptionLabel->SetText(NSLOCTEXT("CountyCharacterCustomization", "MirrorDescription", "Choose the appearance you’ll keep for this save."));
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
	PreviewImage->SetBrushResourceObject(Texture);
	if (Texture)
	{
		PreviewImage->SetDesiredSizeOverride(FVector2D(Texture->SizeX, Texture->SizeY));
	}
	PreviewImage->SetVisibility(Texture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UCharacterCustomizationWidget::PublishPreviewSelection()
{
	OnPreviewSelection.Broadcast(SelectedBodyIndex, SelectedFaceIndex, SelectedHairIndex,
		SelectedShirtIndex, SelectedPantsIndex, SelectedShoesIndex, SelectedHatIndex, SelectedOutfitIndex);
}

int32 UCharacterCustomizationWidget::WrapIndex(const int32 Value, const int32 Count)
{
	return Count > 0 ? ((Value % Count) + Count) % Count : 0;
}

void UCharacterCustomizationWidget::SetSelection(const int32 BodyIndex, const int32 FaceIndex, const int32 HairIndex, const int32 ShirtIndex, const int32 PantsIndex, const int32 ShoesIndex, const int32 HatIndex, const int32 OutfitIndex)
{
	SelectedBodyIndex = WrapIndex(BodyIndex, CharacterCustomizationUI::BodyCount);
	SelectedFaceIndex = WrapIndex(FaceIndex, CharacterCustomizationUI::FaceCount);
	SelectedHairIndex = WrapIndex(HairIndex, CharacterCustomizationUI::HairCount);
	SelectedShirtIndex = WrapIndex(ShirtIndex, CharacterCustomizationUI::ShirtCount);
	SelectedPantsIndex = WrapIndex(PantsIndex, CharacterCustomizationUI::PantsCount);
	SelectedShoesIndex = WrapIndex(ShoesIndex, CharacterCustomizationUI::ShoesCount);
	SelectedHatIndex = WrapIndex(HatIndex, CharacterCustomizationUI::HatCount);
	SelectedOutfitIndex = WrapIndex(OutfitIndex, CharacterCustomizationUI::OutfitCount);
	RefreshSelectionLabels();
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
	PreviewSlot->SetAnchors(FAnchors(0.555f, 0.065f, 0.955f, 0.935f));
	PreviewSlot->SetOffsets(FMargin(0.0f));
	PreviewImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("CharacterPreviewImage"));
	PreviewImage->SetVisibility(ESlateVisibility::Collapsed);
	PreviewScale->SetContent(PreviewImage);

	CardSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("CharacterCustomizationCardSize"));
	CardSize->SetWidthOverride(660.0f);
	CardSize->SetHeightOverride(660.0f);
	CardSlot = Root->AddChildToCanvas(CardSize);
	CardSlot->SetAnchors(FAnchors(0.0f, 0.5f));
	CardSlot->SetAlignment(FVector2D(0.0f, 0.5f));
	CardSlot->SetPosition(FVector2D(36.0f, 0.0f));
	CardSlot->SetSize(FVector2D(660.0f, 660.0f));

	UBorder* Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("CharacterCustomizationCard"));
	Card->SetBrushColor(CharacterCustomizationUI::PanelColor);
	Card->SetPadding(FMargin(30.0f, 26.0f));
	CardSize->SetContent(Card);
	UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("CharacterCustomizationContent"));
	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("CharacterCustomizationScroll"));
	Card->SetContent(Scroll);
	Scroll->AddChild(Content);

	auto MakeText = [this](const FName Name, const FText& Value, const int32 Size, const FLinearColor Color)
	{
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
		Text->SetText(Value);
		Text->SetColorAndOpacity(FSlateColor(Color));
		Text->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), Size));
		return Text;
	};

	TitleLabel = MakeText(
		TEXT("CharacterCustomizationTitle"), FText::FromString(TEXT("Change Character")), 28,
		CharacterCustomizationUI::PrimaryTextColor);
	UVerticalBoxSlot* TitleSlot = Content->AddChildToVerticalBox(TitleLabel);
	TitleSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 5.0f));
	DescriptionLabel = MakeText(
		TEXT("CharacterCustomizationDescription"),
		FText::FromString(TEXT("Choose your look; edits save to this profile.")),
		14, CharacterCustomizationUI::SecondaryTextColor);
	DescriptionLabel->SetAutoWrapText(true);
	UVerticalBoxSlot* DescriptionSlot = Content->AddChildToVerticalBox(DescriptionLabel);
	DescriptionSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 20.0f));

	CharacterNameLabel = MakeText(TEXT("CharacterNameLabel"),
		NSLOCTEXT("CountyCharacterCustomization", "CharacterNameLabel", "Your name"), 15,
		CharacterCustomizationUI::SecondaryTextColor);
	UVerticalBoxSlot* CharacterNameLabelSlot = Content->AddChildToVerticalBox(CharacterNameLabel);
	CharacterNameLabelSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 5.0f));
	CharacterNameInput = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), TEXT("CharacterNameInput"));
	CharacterNameInput->SetHintText(NSLOCTEXT("CountyCharacterCustomization", "CharacterNameHint", "Enter your name"));
	CharacterNameInput->OnTextChanged.AddDynamic(this, &UCharacterCustomizationWidget::HandleCharacterNameChanged);
	CharacterNameInput->SetVisibility(ESlateVisibility::Collapsed);
	CharacterNameLabel->SetVisibility(ESlateVisibility::Collapsed);
	UVerticalBoxSlot* CharacterNameInputSlot = Content->AddChildToVerticalBox(CharacterNameInput);
	CharacterNameInputSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 14.0f));

	auto AddSelectorRow = [this, Content, &MakeText](const FName Name, const FText& Category)
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), Name);
		UVerticalBoxSlot* RowSlot = Content->AddChildToVerticalBox(Row);
		RowSlot->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 4.0f));

		UTextBlock* CategoryText = MakeText(*FString::Printf(TEXT("%sCategory"), *Name.ToString()), Category, 15,
			CharacterCustomizationUI::SecondaryTextColor);
		UHorizontalBoxSlot* CategorySlot = Row->AddChildToHorizontalBox(CategoryText);
		CategorySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		CategorySlot->SetVerticalAlignment(VAlign_Center);

		auto AddArrowButton = [this, Row, &MakeText, &Name](const TCHAR* Suffix, const TCHAR* Caption)
		{
			const FName ButtonName(*FString::Printf(TEXT("%s%sButton"), *Name.ToString(), Suffix));
			UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), ButtonName);
			Button->SetBackgroundColor(CharacterCustomizationUI::ButtonColor);
			UTextBlock* Label = MakeText(*FString::Printf(TEXT("%sText"), *ButtonName.ToString()), FText::FromString(Caption), 16,
				CharacterCustomizationUI::PrimaryTextColor);
			Label->SetJustification(ETextJustify::Center);
			Button->SetContent(Label);
			UHorizontalBoxSlot* ButtonSlot = Row->AddChildToHorizontalBox(Button);
			ButtonSlot->SetPadding(FMargin(4.0f, 0.0f));
			ButtonSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
			return Button;
		};
		UButton* PreviousButton = AddArrowButton(TEXT("Previous"), TEXT("‹"));
		UTextBlock* SelectionLabel = MakeText(*FString::Printf(TEXT("%sSelection"), *Name.ToString()), FText::GetEmpty(), 17,
			CharacterCustomizationUI::AccentColor);
		SelectionLabel->SetMinDesiredWidth(210.0f);
		SelectionLabel->SetJustification(ETextJustify::Center);
		UHorizontalBoxSlot* SelectionSlot = Row->AddChildToHorizontalBox(SelectionLabel);
		SelectionSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		UButton* NextButton = AddArrowButton(TEXT("Next"), TEXT("›"));
		return TPair<TPair<UButton*, UButton*>, UTextBlock*>(
			TPair<UButton*, UButton*>(PreviousButton, NextButton), SelectionLabel);
	};

	// Quick camera zoom buttons so players can closely inspect face/clothing details
	UHorizontalBox* ZoomRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("CameraZoomRow"));
	UVerticalBoxSlot* ZoomSlot = Content->AddChildToVerticalBox(ZoomRow);
	ZoomSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
	auto AddZoomBtn = [this, ZoomRow, &MakeText](const FName Name, const TCHAR* Label)
	{
		UButton* Btn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
		Btn->SetBackgroundColor(FLinearColor(0.08f, 0.16f, 0.25f, 1.0f));
		UTextBlock* Txt = MakeText(*FString::Printf(TEXT("%sTxt"), *Name.ToString()), FText::FromString(Label), 13, CharacterCustomizationUI::PrimaryTextColor);
		Txt->SetJustification(ETextJustify::Center);
		Btn->SetContent(Txt);
		UHorizontalBoxSlot* S = ZoomRow->AddChildToHorizontalBox(Btn);
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		S->SetPadding(FMargin(3.0f, 0.0f));
		return Btn;
	};
	AddZoomBtn(TEXT("ZoomFullBtn"), TEXT("Full Body"))->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::FocusFullBody);
	AddZoomBtn(TEXT("ZoomFaceBtn"), TEXT("Zoom Face"))->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::FocusFaceZoom);
	AddZoomBtn(TEXT("ZoomTopBtn"), TEXT("Upper Body"))->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::FocusUpperBody);
	AddZoomBtn(TEXT("ZoomBottomBtn"), TEXT("Lower Body"))->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::FocusLowerBody);

	const auto PresetRow = AddSelectorRow(TEXT("PresetSelector"), FText::FromString(TEXT("Preset")));
	PresetSelectionLabel = PresetRow.Value;
	PresetRow.Key.Key->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreviousPreset);
	PresetRow.Key.Value->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectNextPreset);

	const auto BodyRow = AddSelectorRow(TEXT("BodySelector"), FText::FromString(TEXT("Body")));
	BodySelectionLabel = BodyRow.Value;
	const TPair<UButton*, UButton*>& BodyButtons = BodyRow.Key;
	BodyButtons.Key->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreviousBody);
	BodyButtons.Value->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectNextBody);
	const auto FaceRow = AddSelectorRow(TEXT("FaceSelector"), FText::FromString(TEXT("Face")));
	FaceSelectionLabel = FaceRow.Value;
	const TPair<UButton*, UButton*>& FaceButtons = FaceRow.Key;
	FaceButtons.Key->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreviousFace);
	FaceButtons.Value->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectNextFace);
	const auto HairRow = AddSelectorRow(TEXT("HairSelector"), FText::FromString(TEXT("Hair")));
	HairSelectionLabel = HairRow.Value;
	const TPair<UButton*, UButton*>& HairButtons = HairRow.Key;
	HairButtons.Key->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreviousHair);
	HairButtons.Value->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectNextHair);
	const auto ShirtRow = AddSelectorRow(TEXT("ShirtSelector"), FText::FromString(TEXT("Shirt")));
	ShirtSelectionLabel = ShirtRow.Value;
	ShirtRow.Key.Key->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreviousShirt);
	ShirtRow.Key.Value->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectNextShirt);
	const auto PantsRow = AddSelectorRow(TEXT("PantsSelector"), FText::FromString(TEXT("Pants")));
	PantsSelectionLabel = PantsRow.Value;
	PantsRow.Key.Key->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreviousPants);
	PantsRow.Key.Value->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectNextPants);
	const auto ShoesRow = AddSelectorRow(TEXT("ShoesSelector"), FText::FromString(TEXT("Shoes")));
	ShoesSelectionLabel = ShoesRow.Value;
	ShoesRow.Key.Key->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreviousShoes);
	ShoesRow.Key.Value->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectNextShoes);
	const auto HatRow = AddSelectorRow(TEXT("HatSelector"), FText::FromString(TEXT("Hat")));
	HatSelectionLabel = HatRow.Value;
	HatRow.Key.Key->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreviousHat);
	HatRow.Key.Value->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectNextHat);
	const auto OutfitRow = AddSelectorRow(TEXT("OutfitSelector"), FText::FromString(TEXT("Occupation outfit")));
	OutfitSelectionLabel = OutfitRow.Value;
	OutfitRow.Key.Key->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectPreviousOutfit);
	OutfitRow.Key.Value->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::SelectNextOutfit);

	StatusLabel = MakeText(TEXT("CharacterCustomizationStatus"), FText::GetEmpty(), 14,
		CharacterCustomizationUI::SecondaryTextColor);
	UVerticalBoxSlot* StatusSlot = Content->AddChildToVerticalBox(StatusLabel);
	StatusSlot->SetPadding(FMargin(0.0f, 18.0f, 0.0f, 12.0f));

	UHorizontalBox* Actions = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("CharacterCustomizationActions"));
	Content->AddChildToVerticalBox(Actions);
	auto AddActionButton = [this, Actions, &MakeText](const FName Name, const FText& Label, const FLinearColor Color)
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
		Button->SetBackgroundColor(Color);
		UTextBlock* ButtonText = MakeText(*FString::Printf(TEXT("%sText"), *Name.ToString()), Label, 16,
			CharacterCustomizationUI::PrimaryTextColor);
		ButtonText->SetJustification(ETextJustify::Center);
		Button->SetContent(ButtonText);
		UHorizontalBoxSlot* ButtonSlot = Actions->AddChildToHorizontalBox(Button);
		ButtonSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		ButtonSlot->SetPadding(FMargin(4.0f, 0.0f));
		return Button;
	};

	UButton* ApplyButton = AddActionButton(TEXT("ApplyCharacterPresetButton"),
		FText::FromString(TEXT("Apply and Save")), CharacterCustomizationUI::AccentColor);
	ApplyLabel = Cast<UTextBlock>(ApplyButton->GetContent());
	ApplyButton->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::ApplySelection);
	AddActionButton(TEXT("CloseCharacterCustomizationButton"), FText::FromString(TEXT("Close  [Esc]")),
		FLinearColor(0.12f, 0.16f, 0.22f, 1.0f))->OnClicked.AddDynamic(this, &UCharacterCustomizationWidget::CloseMenu);
}

void UCharacterCustomizationWidget::RefreshSelectionLabels()
{
	if (PresetSelectionLabel)
	{
		PresetSelectionLabel->SetText(FText::FromString(CharacterCustomizationUI::PresetEntries[SelectedPresetIndex].Name));
	}
	if (BodySelectionLabel)
	{
		BodySelectionLabel->SetText(FText::FromString(CharacterCustomizationUI::BodyNames[SelectedBodyIndex]));
	}
	if (FaceSelectionLabel)
	{
		FaceSelectionLabel->SetText(FText::FromString(CharacterCustomizationUI::FaceNames[SelectedFaceIndex]));
	}
	if (HairSelectionLabel)
	{
		HairSelectionLabel->SetText(FText::FromString(CharacterCustomizationUI::HairNames[SelectedHairIndex]));
	}
	if (ShirtSelectionLabel)
	{
		const TCHAR* TopLabels[] = {
			CharacterCustomizationUI::ShirtNames[SelectedShirtIndex],
			TEXT("Police uniform shirt"), TEXT("Paramedic polo"), TEXT("Court robe"), TEXT("Streetwear hoodie")
		};
		const int32 TopLabelIndex = SelectedOutfitIndex >= 1 && SelectedOutfitIndex <= 4 ? SelectedOutfitIndex : 0;
		ShirtSelectionLabel->SetText(FText::FromString(TopLabels[TopLabelIndex]));
	}
	if (PantsSelectionLabel) PantsSelectionLabel->SetText(FText::FromString(CharacterCustomizationUI::PantsNames[SelectedPantsIndex]));
	if (ShoesSelectionLabel) ShoesSelectionLabel->SetText(FText::FromString(CharacterCustomizationUI::ShoesNames[SelectedShoesIndex]));
	if (HatSelectionLabel) HatSelectionLabel->SetText(FText::FromString(CharacterCustomizationUI::HatNames[SelectedHatIndex]));
	if (OutfitSelectionLabel) OutfitSelectionLabel->SetText(FText::FromString(CharacterCustomizationUI::OutfitNames[SelectedOutfitIndex]));
	PublishPreviewSelection();
}

void UCharacterCustomizationWidget::FocusFullBody() { OnPreviewFocusChanged.Broadcast(0); }
void UCharacterCustomizationWidget::FocusFaceZoom() { OnPreviewFocusChanged.Broadcast(1); }
void UCharacterCustomizationWidget::FocusUpperBody() { OnPreviewFocusChanged.Broadcast(2); }
void UCharacterCustomizationWidget::FocusLowerBody() { OnPreviewFocusChanged.Broadcast(3); }
void UCharacterCustomizationWidget::SelectPreviousPreset()
{
	SelectedPresetIndex = WrapIndex(SelectedPresetIndex - 1, CharacterCustomizationUI::PresetCount);
	const auto& P = CharacterCustomizationUI::PresetEntries[SelectedPresetIndex];
	SelectedBodyIndex = P.Body; SelectedFaceIndex = P.Face; SelectedHairIndex = P.Hair;
	SelectedShirtIndex = P.Shirt; SelectedPantsIndex = P.Pants; SelectedShoesIndex = P.Shoes; SelectedHatIndex = P.Hat;
	SelectedOutfitIndex = CharacterCustomizationUI::OutfitCount - 1;
	OnPresetApplied.Broadcast(SelectedPresetIndex);
	OnPreviewFocusChanged.Broadcast(0);
	RefreshSelectionLabels(); SetStatus(FText::GetEmpty());
}
void UCharacterCustomizationWidget::SelectNextPreset()
{
	SelectedPresetIndex = WrapIndex(SelectedPresetIndex + 1, CharacterCustomizationUI::PresetCount);
	const auto& P = CharacterCustomizationUI::PresetEntries[SelectedPresetIndex];
	SelectedBodyIndex = P.Body; SelectedFaceIndex = P.Face; SelectedHairIndex = P.Hair;
	SelectedShirtIndex = P.Shirt; SelectedPantsIndex = P.Pants; SelectedShoesIndex = P.Shoes; SelectedHatIndex = P.Hat;
	SelectedOutfitIndex = CharacterCustomizationUI::OutfitCount - 1;
	OnPresetApplied.Broadcast(SelectedPresetIndex);
	OnPreviewFocusChanged.Broadcast(0);
	RefreshSelectionLabels(); SetStatus(FText::GetEmpty());
}
void UCharacterCustomizationWidget::SelectPreviousBody() { SelectedBodyIndex = WrapIndex(SelectedBodyIndex - 1, CharacterCustomizationUI::BodyCount); OnPreviewFocusChanged.Broadcast(0); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectNextBody() { SelectedBodyIndex = WrapIndex(SelectedBodyIndex + 1, CharacterCustomizationUI::BodyCount); OnPreviewFocusChanged.Broadcast(0); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectPreviousFace() { SelectedFaceIndex = WrapIndex(SelectedFaceIndex - 1, CharacterCustomizationUI::FaceCount); OnPreviewFocusChanged.Broadcast(1); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectNextFace() { SelectedFaceIndex = WrapIndex(SelectedFaceIndex + 1, CharacterCustomizationUI::FaceCount); OnPreviewFocusChanged.Broadcast(1); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectPreviousHair() { SelectedHairIndex = WrapIndex(SelectedHairIndex - 1, CharacterCustomizationUI::HairCount); OnPreviewFocusChanged.Broadcast(1); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectNextHair() { SelectedHairIndex = WrapIndex(SelectedHairIndex + 1, CharacterCustomizationUI::HairCount); OnPreviewFocusChanged.Broadcast(1); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectPreviousShirt() { SelectedShirtIndex = WrapIndex(SelectedShirtIndex - 1, CharacterCustomizationUI::ShirtCount); SelectedOutfitIndex = CharacterCustomizationUI::OutfitCount - 1; OnPreviewFocusChanged.Broadcast(2); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectNextShirt() { SelectedShirtIndex = WrapIndex(SelectedShirtIndex + 1, CharacterCustomizationUI::ShirtCount); SelectedOutfitIndex = CharacterCustomizationUI::OutfitCount - 1; OnPreviewFocusChanged.Broadcast(2); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectPreviousPants() { SelectedPantsIndex = WrapIndex(SelectedPantsIndex - 1, CharacterCustomizationUI::PantsCount); SelectedOutfitIndex = CharacterCustomizationUI::OutfitCount - 1; OnPreviewFocusChanged.Broadcast(3); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectNextPants() { SelectedPantsIndex = WrapIndex(SelectedPantsIndex + 1, CharacterCustomizationUI::PantsCount); SelectedOutfitIndex = CharacterCustomizationUI::OutfitCount - 1; OnPreviewFocusChanged.Broadcast(3); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectPreviousShoes() { SelectedShoesIndex = WrapIndex(SelectedShoesIndex - 1, CharacterCustomizationUI::ShoesCount); SelectedOutfitIndex = CharacterCustomizationUI::OutfitCount - 1; OnPreviewFocusChanged.Broadcast(3); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectNextShoes() { SelectedShoesIndex = WrapIndex(SelectedShoesIndex + 1, CharacterCustomizationUI::ShoesCount); SelectedOutfitIndex = CharacterCustomizationUI::OutfitCount - 1; OnPreviewFocusChanged.Broadcast(3); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectPreviousHat() { SelectedHatIndex = WrapIndex(SelectedHatIndex - 1, CharacterCustomizationUI::HatCount); SelectedOutfitIndex = CharacterCustomizationUI::OutfitCount - 1; OnPreviewFocusChanged.Broadcast(1); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }
void UCharacterCustomizationWidget::SelectNextHat() { SelectedHatIndex = WrapIndex(SelectedHatIndex + 1, CharacterCustomizationUI::HatCount); SelectedOutfitIndex = CharacterCustomizationUI::OutfitCount - 1; OnPreviewFocusChanged.Broadcast(1); RefreshSelectionLabels(); SetStatus(FText::GetEmpty()); }

void UCharacterCustomizationWidget::SelectPreviousOutfit()
{
	SelectedOutfitIndex = WrapIndex(SelectedOutfitIndex - 1, CharacterCustomizationUI::OutfitCount);
	if (SelectedOutfitIndex < 5)
	{
		static constexpr int32 OutfitGarments[5][4] = {{0, 0, 0, 0}, {1, 2, 1, 5}, {4, 2, 1, 5}, {1, 3, 0, 0}, {2, 0, 1, 3}};
		SelectedShirtIndex = OutfitGarments[SelectedOutfitIndex][0];
		SelectedPantsIndex = OutfitGarments[SelectedOutfitIndex][1];
		SelectedShoesIndex = OutfitGarments[SelectedOutfitIndex][2];
		SelectedHatIndex = OutfitGarments[SelectedOutfitIndex][3];
	}
	RefreshSelectionLabels(); SetStatus(FText::GetEmpty());
}

void UCharacterCustomizationWidget::SelectNextOutfit()
{
	SelectedOutfitIndex = WrapIndex(SelectedOutfitIndex + 1, CharacterCustomizationUI::OutfitCount);
	if (SelectedOutfitIndex < 5)
	{
		static constexpr int32 OutfitGarments[5][4] = {{0, 0, 0, 0}, {1, 2, 1, 5}, {4, 2, 1, 5}, {1, 3, 0, 0}, {2, 0, 1, 3}};
		SelectedShirtIndex = OutfitGarments[SelectedOutfitIndex][0];
		SelectedPantsIndex = OutfitGarments[SelectedOutfitIndex][1];
		SelectedShoesIndex = OutfitGarments[SelectedOutfitIndex][2];
		SelectedHatIndex = OutfitGarments[SelectedOutfitIndex][3];
	}
	RefreshSelectionLabels(); SetStatus(FText::GetEmpty());
}

void UCharacterCustomizationWidget::ApplySelection() { OnApplyRequested.Broadcast(SelectedBodyIndex, SelectedFaceIndex, SelectedHairIndex, SelectedShirtIndex, SelectedPantsIndex, SelectedShoesIndex, SelectedHatIndex, SelectedOutfitIndex); }
void UCharacterCustomizationWidget::CloseMenu() { OnCloseRequested.Broadcast(); }

