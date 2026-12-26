// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyPhoneWidget.h"
#include "Quests/CountyQuestSubsystem.h"

#include "Algo/Count.h"
#include "Algo/Find.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateNoResource.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/WrapBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Construction/CountyBuildActors.h"
#include "Construction/CountyConstructionSubsystem.h"
#include "Construction/CountyMarketplaceTypes.h"
#include "Construction/CountyPhoneActionHelper.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Lifecycle/CountyPlayerProgressionAndNeeds.h"
#include "Misc/PackageName.h"
#include "Styling/CoreStyle.h"

namespace
{
	const FLinearColor PhoneInk(0.89f, 0.94f, 0.97f);
	const FLinearColor PhoneMuted(0.49f, 0.61f, 0.70f);
	const FLinearColor PhonePanel(0.016f, 0.026f, 0.045f);
	const FLinearColor PhoneButton(0.065f, 0.110f, 0.170f);
	const FLinearColor PhoneCardBg(0.036f, 0.056f, 0.088f);
	const FLinearColor PhoneCardLockedBg(0.030f, 0.034f, 0.044f);
	const FLinearColor PhoneWarnAmber(0.98f, 0.74f, 0.28f);
	const FLinearColor PhoneErrRed(0.98f, 0.42f, 0.36f);
	const FLinearColor PhoneOkGreen(0.32f, 0.86f, 0.56f);
	constexpr float DeviceWidth = 396.0f;
	constexpr float DeviceHeight = 736.0f;

	UTextBlock* MakePhoneText(UWidgetTree& Tree, const FText& Text, int32 Size, const FLinearColor& Color, bool bBold = false)
	{
		UTextBlock* Label = Tree.ConstructWidget<UTextBlock>();
		Label->SetText(Text);
		Label->SetFont(FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size));
		Label->SetColorAndOpacity(Color);
		Label->SetAutoWrapText(true);
		return Label;
	}

	void StylePhoneButton(UButton& Button, const FLinearColor& Color, const FMargin& Padding)
	{
		const FLinearColor Hover = FMath::Lerp(Color, FLinearColor::White, 0.17f);
		FButtonStyle Style;
		Style.SetNormal(FSlateRoundedBoxBrush(Color, 9.0f));
		Style.SetHovered(FSlateRoundedBoxBrush(Hover, 9.0f, FLinearColor(0.42f, 0.61f, 0.72f), 1.0f));
		Style.SetPressed(FSlateRoundedBoxBrush(FLinearColor(Color.R * 0.70f, Color.G * 0.70f, Color.B * 0.70f), 9.0f));
		Style.SetDisabled(FSlateRoundedBoxBrush(FLinearColor(0.055f, 0.068f, 0.088f), 9.0f, FLinearColor(0.18f, 0.22f, 0.27f), 1.0f));
		Style.SetNormalPadding(Padding).SetPressedPadding(Padding);
		Button.SetStyle(Style);
	}

	UBorder* MakePhoneCard(UWidgetTree& Tree, const FLinearColor& Bg, const FLinearColor& BorderCol, const FMargin& Padding = FMargin(8.0f, 6.0f))
	{
		UBorder* Card = Tree.ConstructWidget<UBorder>();
		Card->SetBrush(FSlateRoundedBoxBrush(Bg, 10.0f, BorderCol, 1.0f));
		Card->SetPadding(Padding);
		return Card;
	}

	UBorder* MakeRequirementBadge(UWidgetTree& Tree, const FString& Text, bool bIsError)
	{
		const FLinearColor Tone = bIsError ? PhoneErrRed : PhoneWarnAmber;
		const FLinearColor Bg(Tone.R * 0.14f, Tone.G * 0.12f, Tone.B * 0.10f, 0.95f);
		UBorder* Badge = Tree.ConstructWidget<UBorder>();
		Badge->SetBrush(FSlateRoundedBoxBrush(Bg, 6.0f, FLinearColor(Tone.R, Tone.G, Tone.B, 0.70f), 1.0f));
		Badge->SetPadding(FMargin(6.0f, 2.0f));
		UTextBlock* Label = MakePhoneText(Tree, FText::FromString(Text), 10, Tone, true);
		Badge->SetContent(Label);
		return Badge;
	}

	FString FormatUsd(const int64 Cents)
	{
		return FText::AsCurrencyBase(Cents, TEXT("USD")).ToString();
	}

	FString MaterialThumbKey(const ECountyMaterialType Type)
	{
		switch (Type)
		{
		case ECountyMaterialType::Concrete: return TEXT("mat_concrete");
		case ECountyMaterialType::Lumber: return TEXT("mat_lumber");
		case ECountyMaterialType::Steel: return TEXT("mat_steel");
		case ECountyMaterialType::Fasteners: return TEXT("mat_fasteners");
		case ECountyMaterialType::Glass: return TEXT("mat_glass");
		case ECountyMaterialType::Cladding: return TEXT("mat_cladding");
		default: return TEXT("mat_concrete");
		}
	}

	FString MachineThumbKey(const ECountyMachineKind Kind)
	{
		switch (Kind)
		{
		case ECountyMachineKind::UtilityPanel: return TEXT("mach_utility_panel");
		case ECountyMachineKind::WaterNode: return TEXT("mach_water_node");
		case ECountyMachineKind::StorageRack: return TEXT("mach_storage_rack");
		case ECountyMachineKind::PosTerminal: return TEXT("mach_pos_terminal");
		case ECountyMachineKind::Workbench: return TEXT("mach_workbench");
		case ECountyMachineKind::LumberCutter: return TEXT("mach_lumber_cutter");
		case ECountyMachineKind::GoodsPacker: return TEXT("mach_goods_packer");
		case ECountyMachineKind::KitchenStation: return TEXT("mach_kitchen_station");
		case ECountyMachineKind::BotanicalPlanter: return TEXT("mach_botanical_planter");
		case ECountyMachineKind::SynthesisStation: return TEXT("mach_synthesis_station");
		case ECountyMachineKind::CuringRack: return TEXT("mach_curing_rack");
		case ECountyMachineKind::AirScrubber: return TEXT("mach_air_scrubber");
		case ECountyMachineKind::FuelPump: return TEXT("mach_fuel_pump");
		case ECountyMachineKind::RepairLift: return TEXT("mach_repair_lift");
		case ECountyMachineKind::WasherDryer: return TEXT("mach_washer_dryer");
		case ECountyMachineKind::ArcadeCabinet: return TEXT("mach_arcade_cabinet");
		case ECountyMachineKind::ClinicExamBed: return TEXT("mach_clinic_exam_bed");
		case ECountyMachineKind::WarehouseRack: return TEXT("mach_warehouse_rack");
		default: return TEXT("mach_workbench");
		}
	}

	FString ItemThumbKey(const FString& ItemId)
	{
		return ItemId.Replace(TEXT("."), TEXT("_"));
	}

	FString PlotThumbKey(const FString& PlotId)
	{
		return PlotId.ToLower();
	}

	FString ThumbAssetPath(const FString& Key)
	{
		return FString::Printf(TEXT("/Game/County/Phone/Thumbs/T_Thumb_%s.T_Thumb_%s"), *Key, *Key);
	}

	FString IconAssetPath(const TCHAR* Name)
	{
		return FString::Printf(TEXT("/Game/County/Phone/Icons/T_Icon_%s.T_Icon_%s"), Name, Name);
	}

	bool PlayerOwnsBusinessType(const UCountyConstructionSubsystem& Sys, const ECountyBusinessType Type)
	{
		for (const FCountyPlotState& Plot : Sys.GetPlots())
		{
			if (Plot.bOwned && Plot.Business.BusinessType == Type)
			{
				return true;
			}
		}
		return false;
	}

	bool PlayerOwnsAnyPlot(const UCountyConstructionSubsystem& Sys)
	{
		for (const FCountyPlotState& Plot : Sys.GetPlots())
		{
			if (Plot.bOwned)
			{
				return true;
			}
		}
		return false;
	}

	bool GetMachineLockReason(const UCountyConstructionSubsystem& Sys, const FCountyPlotState& ActivePlot,
		const ECountyMachineKind Kind, FString& OutReason, bool& bOutIsPolicyOrBusiness)
	{
		bOutIsPolicyOrBusiness = false;
		if (!ActivePlot.bOwned)
		{
			OutReason = FString::Printf(TEXT("Locked: Requires owned plot (%s)"), *ActivePlot.DisplayName);
			bOutIsPolicyOrBusiness = true;
			return true;
		}
		switch (Kind)
		{
		case ECountyMachineKind::SynthesisStation:
		case ECountyMachineKind::CuringRack:
			if (!Sys.GetWorldPolicy().bAllowRestrictedLab)
			{
				OutReason = TEXT("Locked: Restricted Lab policy disabled");
				bOutIsPolicyOrBusiness = true;
				return true;
			}
			if (!PlayerOwnsBusinessType(Sys, ECountyBusinessType::SynthesisLab))
			{
				OutReason = TEXT("Locked: Requires Synthesis Lab business");
				bOutIsPolicyOrBusiness = true;
				return true;
			}
			break;
		case ECountyMachineKind::BotanicalPlanter:
			if (!PlayerOwnsBusinessType(Sys, ECountyBusinessType::BotanicalCoop) && !PlayerOwnsBusinessType(Sys, ECountyBusinessType::Farm))
			{
				OutReason = TEXT("Locked: Requires Farm or Botanical Co-op");
				bOutIsPolicyOrBusiness = true;
				return true;
			}
			break;
		case ECountyMachineKind::FuelPump:
			if (!PlayerOwnsBusinessType(Sys, ECountyBusinessType::GasStation))
			{
				OutReason = TEXT("Locked: Requires Gas Station business");
				bOutIsPolicyOrBusiness = true;
				return true;
			}
			break;
		case ECountyMachineKind::RepairLift:
			if (!PlayerOwnsBusinessType(Sys, ECountyBusinessType::CarDealership))
			{
				OutReason = TEXT("Locked: Requires Car Dealership");
				bOutIsPolicyOrBusiness = true;
				return true;
			}
			break;
		case ECountyMachineKind::KitchenStation:
			if (!PlayerOwnsBusinessType(Sys, ECountyBusinessType::Restaurant))
			{
				OutReason = TEXT("Locked: Requires Restaurant / Diner");
				bOutIsPolicyOrBusiness = true;
				return true;
			}
			break;
		case ECountyMachineKind::WasherDryer:
			if (!PlayerOwnsBusinessType(Sys, ECountyBusinessType::Laundromat))
			{
				OutReason = TEXT("Locked: Requires Laundromat");
				bOutIsPolicyOrBusiness = true;
				return true;
			}
			break;
		case ECountyMachineKind::ArcadeCabinet:
			if (!PlayerOwnsBusinessType(Sys, ECountyBusinessType::Arcade))
			{
				OutReason = TEXT("Locked: Requires Arcade business");
				bOutIsPolicyOrBusiness = true;
				return true;
			}
			break;
		case ECountyMachineKind::ClinicExamBed:
			if (!PlayerOwnsBusinessType(Sys, ECountyBusinessType::DoctorsOffice))
			{
				OutReason = TEXT("Locked: Requires Doctor's Office");
				bOutIsPolicyOrBusiness = true;
				return true;
			}
			break;
		case ECountyMachineKind::WarehouseRack:
			if (!PlayerOwnsBusinessType(Sys, ECountyBusinessType::Factory) && !PlayerOwnsBusinessType(Sys, ECountyBusinessType::ContractorBuilder))
			{
				OutReason = TEXT("Locked: Requires Factory or Contractor");
				bOutIsPolicyOrBusiness = true;
				return true;
			}
			break;
		default:
			break;
		}
		return false;
	}

	bool GetCatalogItemLockReason(const UCountyConstructionSubsystem& Sys, const FCountyCatalogItemSpec& Item,
		FString& OutReason, bool& bOutHardLock)
	{
		bOutHardLock = true;
		if (Item.ItemId == TEXT("item.water_supply") || Item.ItemId == TEXT("item.fuel"))
		{
			OutReason = TEXT("Locked: Order from Utility / Fuel Supplier");
			return true;
		}
		if (Item.ItemId == TEXT("item.crop_output"))
		{
			OutReason = TEXT("Locked: Requires Botanical Co-op license");
			return true;
		}
		if (Item.ItemId.StartsWith(TEXT("item.contraband_")))
		{
			if (!Sys.GetWorldPolicy().bAllowRestrictedLab)
			{
				OutReason = TEXT("Locked: Restricted Lab policy disabled");
			}
			else if (!PlayerOwnsBusinessType(Sys, ECountyBusinessType::SynthesisLab))
			{
				OutReason = TEXT("Locked: Requires Synthesis Lab business");
			}
			else
			{
				OutReason = TEXT("Locked: Not sold through public retail");
			}
			return true;
		}
		if (Item.ItemId == TEXT("item.medical_supply") && !PlayerOwnsBusinessType(Sys, ECountyBusinessType::DoctorsOffice))
		{
			OutReason = TEXT("Locked: Requires Doctor's Office");
			return true;
		}
		if (Item.ItemId == TEXT("item.arcade_part") && !PlayerOwnsBusinessType(Sys, ECountyBusinessType::Arcade))
		{
			OutReason = TEXT("Locked: Requires Arcade business");
			return true;
		}
		if (Item.ItemId == TEXT("item.detergent") && !PlayerOwnsBusinessType(Sys, ECountyBusinessType::Laundromat))
		{
			OutReason = TEXT("Locked: Requires Laundromat");
			return true;
		}
		if (Item.ItemId == TEXT("item.seed_food") && !PlayerOwnsBusinessType(Sys, ECountyBusinessType::Farm) && !PlayerOwnsBusinessType(Sys, ECountyBusinessType::BotanicalCoop))
		{
			OutReason = TEXT("Locked: Requires Farm or Botanical Co-op");
			return true;
		}
		bOutHardLock = false;
		return false;
	}

	bool GetVehicleLockReason(const UCountyConstructionSubsystem& Sys, const UCountyPlayerProgressionSubsystem* Prog,
		const FCountyDealershipCarSpec& Car, FString& OutReason, bool& bOutIsError)
	{
		bOutIsError = false;
		if (Car.bSpecialOrder)
		{
			if (!PlayerOwnsAnyPlot(Sys))
			{
				OutReason = TEXT("Locked: Fleet orders require an owned Business Plot");
				bOutIsError = true;
				return true;
			}
			if (Prog && Prog->GetSkillLevel(ECountySkillType::Driving) < 3)
			{
				OutReason = FString::Printf(TEXT("Locked: Requires Driving Lv 3 (currently Lv %d)"), Prog->GetSkillLevel(ECountySkillType::Driving));
				bOutIsError = true;
				return true;
			}
		}
		if (Sys.GetPlayerBalanceCents() < Car.PriceCents)
		{
			OutReason = FString::Printf(TEXT("Requires %s (have %s)"), *FormatUsd(Car.PriceCents), *FormatUsd(Sys.GetPlayerBalanceCents()));
			return true;
		}
		return false;
	}

	FLinearColor GetSkillColor(const ECountySkillType Skill)
	{
		switch (Skill)
		{
		case ECountySkillType::Driving: return FLinearColor(0.24f, 0.64f, 0.98f);
		case ECountySkillType::Wrenching: return FLinearColor(0.95f, 0.56f, 0.22f);
		case ECountySkillType::Sales: return FLinearColor(0.24f, 0.80f, 0.52f);
		case ECountySkillType::Culinary: return FLinearColor(0.96f, 0.42f, 0.34f);
		case ECountySkillType::Hospitality: return FLinearColor(0.88f, 0.44f, 0.78f);
		case ECountySkillType::Farming: return FLinearColor(0.46f, 0.84f, 0.34f);
		case ECountySkillType::Law: return FLinearColor(0.48f, 0.58f, 0.94f);
		case ECountySkillType::Rhetoric: return FLinearColor(0.98f, 0.74f, 0.28f);
		case ECountySkillType::Athletics: return FLinearColor(0.96f, 0.34f, 0.48f);
		case ECountySkillType::Finance: return FLinearColor(0.24f, 0.82f, 0.84f);
		default: return FLinearColor(0.42f, 0.68f, 0.96f);
		}
	}

	const TCHAR* GetSkillMonogram(const ECountySkillType Skill)
	{
		switch (Skill)
		{
		case ECountySkillType::Driving: return TEXT("DR");
		case ECountySkillType::Wrenching: return TEXT("WR");
		case ECountySkillType::Sales: return TEXT("SL");
		case ECountySkillType::Culinary: return TEXT("CU");
		case ECountySkillType::Hospitality: return TEXT("HS");
		case ECountySkillType::Farming: return TEXT("FM");
		case ECountySkillType::Law: return TEXT("LW");
		case ECountySkillType::Rhetoric: return TEXT("RH");
		case ECountySkillType::Athletics: return TEXT("AT");
		case ECountySkillType::Finance: return TEXT("FN");
		default: return TEXT("SK");
		}
	}

	const TCHAR* GetMasteryLabel(const ECountySkillMasteryRank Rank)
	{
		switch (Rank)
		{
		case ECountySkillMasteryRank::Novice: return TEXT("Novice");
		case ECountySkillMasteryRank::Apprentice: return TEXT("Apprentice");
		case ECountySkillMasteryRank::Journeyman: return TEXT("Journeyman");
		case ECountySkillMasteryRank::Expert: return TEXT("Expert");
		case ECountySkillMasteryRank::Master: return TEXT("Master");
		case ECountySkillMasteryRank::Grandmaster: return TEXT("Grandmaster");
		default: return TEXT("Novice");
		}
	}

	const TCHAR* GetRpgStatLabel(const ECountyNeedRpgStat Stat)
	{
		switch (Stat)
		{
		case ECountyNeedRpgStat::Strength: return TEXT("STR");
		case ECountyNeedRpgStat::Intelligence: return TEXT("INT");
		case ECountyNeedRpgStat::Charm: return TEXT("CHM");
		case ECountyNeedRpgStat::Luck: return TEXT("LCK");
		case ECountyNeedRpgStat::Dexterity: return TEXT("DEX");
		case ECountyNeedRpgStat::Endurance: return TEXT("END");
		default: return TEXT("STAT");
		}
	}
}

void UCountyPhoneWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	BuildWidgetTree();
	RefreshUI();
}

void UCountyPhoneWidget::NativeConstruct()
{
	Super::NativeConstruct();
	bClosing = false;
	RaiseProgress = bDeviceScreenMode ? 1.0f : 0.0f;
	SetIsEnabled(true);
	if (PhoneBezel)
	{
		PhoneBezel->SetRenderTranslation(FVector2D(0.0f, bDeviceScreenMode ? 0.0f : 96.0f));
		PhoneBezel->SetRenderOpacity(RaiseProgress);
	}
	RebuildTabContents();
}

void UCountyPhoneWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	RefreshShell(MyGeometry, InDeltaTime);
	if (bClosing)
	{
		return;
	}
	RefreshAccum += InDeltaTime;
	if (RefreshAccum >= 0.35f)
	{
		RefreshAccum = 0.0f;
		RefreshUI();
		if (CurrentTab == EPhoneTab::Quests && GetWorld())
		{
			const UCountyQuestSubsystem* Quests = GetWorld()->GetSubsystem<UCountyQuestSubsystem>();
			if (Quests && (Quests->GetRevision() != JournalRevision
				|| Quests->CanSkipDialogue(GetOwningPlayer()) != bCanSkipQuestDialogue))
			{
				RebuildTabContents();
			}
		}
	}
}

void UCountyPhoneWidget::RefreshShell(const FGeometry& Geometry, float DeltaSeconds)
{
	if (bDeviceScreenMode || !PhoneBezel || !BezelSlot)
	{
		return;
	}
	const FVector2D Available = Geometry.GetLocalSize();
	if (Available.X > 0.0 && Available.Y > 0.0)
	{
		const FVector2D DesiredSize(FMath::Min<double>(DeviceWidth, Available.X - 44.0),
			FMath::Min<double>(DeviceHeight, Available.Y - 36.0));
		if (DesiredSize.X > 0.0 && DesiredSize.Y > 0.0 && !DesiredSize.Equals(BezelSlot->GetSize(), .1))
		{
			BezelSlot->SetSize(DesiredSize);
		}
	}
	const float Target = bClosing ? 0.0f : 1.0f;
	if (!FMath::IsNearlyEqual(RaiseProgress, Target))
	{
		RaiseProgress = FMath::FInterpConstantTo(RaiseProgress, Target, DeltaSeconds, bClosing ? 7.5f : 5.5f);
		const float Ease = 1.0f - FMath::Square(1.0f - RaiseProgress);
		PhoneBezel->SetRenderTranslation(FVector2D(0.0f, (1.0f - Ease) * 96.0f));
		PhoneBezel->SetRenderOpacity(Ease);
	}
	if (bClosing && RaiseProgress <= KINDA_SMALL_NUMBER)
	{
		bClosing = false;
		OnClosed.Broadcast();
	}
}

void UCountyPhoneWidget::RequestClose()
{
	if (bDeviceScreenMode)
	{
		OnClosed.Broadcast();
		return;
	}
	bClosing = true;
}

void UCountyPhoneWidget::SetDeviceScreenMode(bool bEnabled)
{
	if (bDeviceScreenMode != bEnabled)
	{
		bDeviceScreenMode = bEnabled;
		ApplyDeviceScreenMode();
	}
}

void UCountyPhoneWidget::ApplyDeviceScreenMode()
{
	if (!PhoneBezel || !DeviceSurface || !BezelSlot)
	{
		return;
	}
	if (bDeviceScreenMode)
	{
		PhoneBezel->SetBrush(FSlateNoResource());
		PhoneBezel->SetPadding(FMargin(0.0f));
		PhoneBezel->SetRenderTranslation(FVector2D::ZeroVector);
		PhoneBezel->SetRenderOpacity(1.0f);
		DeviceSurface->SetBrush(FSlateColorBrush(PhonePanel));
		BezelSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		BezelSlot->SetAlignment(FVector2D::ZeroVector);
		BezelSlot->SetOffsets(FMargin(0.0f));
	}
	else
	{
		PhoneBezel->SetBrush(FSlateRoundedBoxBrush(FLinearColor(0.009f, 0.011f, 0.017f), 36.0f,
			FLinearColor(0.25f, 0.32f, 0.37f), 2.0f));
		PhoneBezel->SetPadding(FMargin(10.0f));
		DeviceSurface->SetBrush(FSlateRoundedBoxBrush(PhonePanel, 28.0f));
		BezelSlot->SetAnchors(FAnchors(1.0f, 1.0f));
		BezelSlot->SetAlignment(FVector2D(1.0f, 1.0f));
		BezelSlot->SetPosition(FVector2D(-26.0f, -18.0f));
		BezelSlot->SetSize(FVector2D(DeviceWidth, DeviceHeight));
	}
}

FReply UCountyPhoneWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (Event.GetKey() == EKeys::Escape || Event.GetKey() == EKeys::Gamepad_FaceButton_Right)
	{
		if (PendingCheckout)
		{
			CancelConfirmation();
		}
		else if (CurrentTab == EPhoneTab::Home)
		{
			RequestClose();
		}
		else
		{
			OnHomeClicked();
		}
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(Geometry, Event);
}

void UCountyPhoneWidget::OnHomeClicked()
{
	if (PendingCheckout)
	{
		CancelConfirmation();
		return;
	}
	OpenApp(EPhoneTab::Home);
}

bool UCountyPhoneWidget::IsSearchable() const
{
	return CurrentTab == EPhoneTab::Catalog || CurrentTab == EPhoneTab::Dealership || CurrentTab == EPhoneTab::Plots;
}

bool UCountyPhoneWidget::MatchesSearch(const FString& Text) const
{
	const FString* Search = SearchByApp.Find(CurrentTab);
	return !Search || Search->IsEmpty() || Text.Contains(*Search, ESearchCase::IgnoreCase);
}

void UCountyPhoneWidget::OnSearchChanged(const FText& Text)
{
	if (bSwitchingApp || !IsSearchable())
	{
		return;
	}
	SearchByApp.FindOrAdd(CurrentTab) = Text.ToString().TrimStartAndEnd().Left(96);
	RebuildTabContents();
	if (ContentScroll)
	{
		ContentScroll->ScrollToStart();
	}
}

void UCountyPhoneWidget::OpenApp(EPhoneTab App)
{
	if (bClosing || CurrentTab == App)
	{
		return;
	}
	if (ContentScroll)
	{
		ScrollByApp.FindOrAdd(CurrentTab) = ContentScroll->GetScrollOffset();
	}
	PendingCheckout = nullptr;
	SetFeedback(FText::GetEmpty(), true);
	CurrentTab = App;
	{
		TGuardValue<bool> SwitchingApp(bSwitchingApp, true);
		if (SearchBox)
		{
			SearchBox->SetText(FText::FromString(SearchByApp.FindRef(CurrentTab)));
		}
	}
	RebuildTabContents();
	if (ContentScroll)
	{
		ContentScroll->SetScrollOffset(ScrollByApp.FindRef(CurrentTab));
	}
	if (HomeButton && CurrentTab != EPhoneTab::Home && GetOwningPlayer())
	{
		HomeButton->SetUserFocus(GetOwningPlayer());
	}
	else if (GetOwningPlayer())
	{
		SetUserFocus(GetOwningPlayer());
	}
}

void UCountyPhoneWidget::OnPrevPlotClicked()
{
	if (const UCountyConstructionSubsystem* Sys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr)
	{
		const int32 N = Sys->GetPlots().Num();
		if (N > 0) SelectedPlotIndex = (SelectedPlotIndex - 1 + N) % N;
		RebuildTabContents();
	}
}

void UCountyPhoneWidget::OnNextPlotClicked()
{
	if (const UCountyConstructionSubsystem* Sys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr)
	{
		const int32 N = Sys->GetPlots().Num();
		if (N > 0) SelectedPlotIndex = (SelectedPlotIndex + 1) % N;
		RebuildTabContents();
	}
}

void UCountyPhoneWidget::AdjustMaterialCart(const ECountyMaterialType Type, const int32 Delta)
{
	const int32 Cur = CartMaterials.GetByType(Type);
	const int32 Next = FMath::Max(0, Cur + Delta);
	CartMaterials.AddByType(Type, Next - Cur);
	RebuildTabContents();
}

void UCountyPhoneWidget::ToggleMachineCart(const ECountyMachineKind Kind)
{
	CartMachines.Add(Kind);
	RebuildTabContents();
}

void UCountyPhoneWidget::OnClearCart()
{
	CartMaterials = FCountyMaterialCost();
	CartMachines.Reset();
	RebuildTabContents();
}

int64 UCountyPhoneWidget::CalculateCartTotal() const
{
	int64 CartCents = 0;
	for (int32 Index = 0; Index < static_cast<int32>(ECountyMaterialType::Count); ++Index)
	{
		const ECountyMaterialType Material = static_cast<ECountyMaterialType>(Index);
		CartCents += static_cast<int64>(CartMaterials.GetByType(Material)) * UCountyConstructionSubsystem::GetMaterialUnitPriceCents(Material);
	}
	for (const ECountyMachineKind Machine : CartMachines)
	{
		CartCents += ACountyPlacedMachine::GetMachinePriceCents(Machine);
	}
	return CartCents;
}

void UCountyPhoneWidget::SetFeedback(const FText& Message, bool bSuccess)
{
	if (FeedbackText)
	{
		FeedbackText->SetColorAndOpacity(bSuccess ? PhoneInk : FLinearColor(0.99f, 0.49f, 0.39f));
		FeedbackText->SetText(Message);
	}
}

void UCountyPhoneWidget::BeginConfirmation(const FText& Title, const FText& Details, TFunction<bool(FText&)> Commit)
{
	if (PendingCheckout || bClosing)
	{
		return;
	}
	ScrollByApp.FindOrAdd(CurrentTab) = ContentScroll->GetScrollOffset();
	CheckoutTitle = Title;
	CheckoutDetails = Details;
	PendingCheckout = MoveTemp(Commit);
	RebuildTabContents();
	ContentScroll->ScrollToStart();
}

void UCountyPhoneWidget::CancelConfirmation()
{
	PendingCheckout = nullptr;
	RebuildTabContents();
	ContentScroll->SetScrollOffset(ScrollByApp.FindRef(CurrentTab));
}

void UCountyPhoneWidget::CommitConfirmation()
{
	if (!PendingCheckout || bClosing)
	{
		return;
	}
	TFunction<bool(FText&)> Commit = MoveTemp(PendingCheckout);
	PendingCheckout = nullptr;
	FText Message;
	const bool bPurchased = Commit(Message);
	SetFeedback(Message, bPurchased);
	RebuildTabContents();
	ContentScroll->SetScrollOffset(ScrollByApp.FindRef(CurrentTab));
}

void UCountyPhoneWidget::ReviewMarketplacePurchase(FCountyMarketplaceRequest Request)
{
	const UCountyConstructionSubsystem* Construction = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr;
	if (!Construction)
	{
		return;
	}
	const FCountyMarketplaceQuote Quote = Construction->QuoteMarketplacePurchase(GetOwningPlayer(), Request);
	if (!Quote.bAvailable)
	{
		SetFeedback(FText::FromString(Quote.Error), false);
		return;
	}
	BeginConfirmation(FText::FromString(Quote.Title),
		FText::Format(NSLOCTEXT("CountyPhone", "CheckoutQuote", "Quantity {0}\n{1}\nTotal {2}"),
			FText::AsNumber(Quote.Quantity), FText::FromString(Quote.DestinationLabel),
			FText::AsCurrencyBase(Quote.TotalCents, TEXT("USD"))),
		[this, Request = MoveTemp(Request), Expected = Quote.TotalCents, CheckoutId = FGuid::NewGuid()](FText& Message)
		{
			UCountyConstructionSubsystem* Sys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr;
			if (!Sys)
			{
				Message = NSLOCTEXT("CountyPhone", "CheckoutUnavailable", "Checkout is unavailable here.");
				return false;
			}
			const FCountyMarketplaceReceipt Receipt = Sys->CheckoutMarketplacePurchase(GetOwningPlayer(), Request, Expected, CheckoutId);
			Message = FText::FromString(Receipt.Message);
			return Receipt.bCommitted;
		});
}

void UCountyPhoneWidget::OnPlaceBuildMartOrder()
{
	const UCountyConstructionSubsystem* Construction = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr;
	if (!Construction || Construction->GetPlots().IsEmpty())
	{
		return;
	}

	if (CartMaterials.TotalUnits() == 0 && CartMachines.IsEmpty())
	{
		SetFeedback(NSLOCTEXT("CountyPhone", "EmptyCart", "Add materials or equipment to your cart first."), false);
		return;
	}

	const FCountyPlotState& Plot = Construction->GetPlots()[SelectedPlotIndex % Construction->GetPlots().Num()];
	const FString PlotId = Plot.PlotId;
	const FString DisplayName = Plot.DisplayName;
	BeginConfirmation(NSLOCTEXT("CountyPhone", "BuildMartCheckout", "Review BuildMart order"),
		FText::Format(NSLOCTEXT("CountyPhone", "DeliveryQuote", "{0} material units and {1} machines\nDeliver to {2}\nTotal {3}"),
			FText::AsNumber(CartMaterials.TotalUnits()), FText::AsNumber(CartMachines.Num()), FText::FromString(DisplayName),
			FText::AsCurrencyBase(CalculateCartTotal(), TEXT("USD"))),
		[this, PlotId, DisplayName](FText& Message)
		{
			UCountyConstructionSubsystem* Sys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr;
			if (!Sys)
			{
				Message = NSLOCTEXT("CountyPhone", "DeliveryUnavailable", "Deliveries are unavailable here.");
				return false;
			}
			if (!Sys->OrderMaterialsAndEquipment(PlotId, CartMaterials, CartMachines))
			{
				Message = FText::FromString(Sys->GetLastStatusBanner());
				return false;
			}
			CartMaterials = FCountyMaterialCost();
			CartMachines.Reset();
			Message = FText::Format(NSLOCTEXT("CountyPhone", "OrderDispatched", "Order dispatched to {0}."), FText::FromString(DisplayName));
			return true;
		});
}

void UCountyPhoneWidget::RefreshUI()
{
	const UWorld* World = GetWorld();
	const UCountyConstructionSubsystem* Sys = World ? World->GetSubsystem<UCountyConstructionSubsystem>() : nullptr;
	if (AnswerMentorButton)
	{
		const UCountyQuestSubsystem* Quests = World ? World->GetSubsystem<UCountyQuestSubsystem>() : nullptr;
		AnswerMentorButton->SetVisibility(Quests && Quests->HasIncomingMentorCall(GetOwningPlayer())
			? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (StatusBarText)
	{
		// County simulation advances ten seconds per real second at its default rate.
		const double Seconds = Sys ? Sys->GetSimulationSeconds() * 10.0 : 0.0;
		const int64 Minutes = FMath::Max<int64>(0, FMath::TruncToInt64(Seconds / 60.0));
		StatusBarText->SetText(FText::FromString(FString::Printf(TEXT("%02lld:%02lld   ·   Day %lld   ·   %s"),
			(Minutes / 60) % 24, Minutes % 60, Minutes / (60 * 24) + 1,
			World && World->GetNetMode() != NM_Standalone ? TEXT("LAN") : TEXT("Local"))));
	}
	if (!Sys)
	{
		return;
	}

	if (BalanceHeaderText)
	{
		BalanceHeaderText->SetText(FText::Format(NSLOCTEXT("CountyPhone", "WalletAmount", "Cash {0}"),
			FText::FromString(Sys->GetFormattedBalance())));
	}
	if (OrdersBadge)
	{
		const int32 Pending = Algo::CountIf(Sys->GetActiveAndRecentOrders(), [](const FCountyDeliveryOrder& Order)
		{
			return !Order.bCompleted;
		});
		OrdersBadge->SetText(Pending == 0 ? FText::GetEmpty() :
			FText::Format(NSLOCTEXT("CountyPhone", "DeliveriesBadge", "{0} active"), FText::AsNumber(Pending)));
		OrdersBadge->SetVisibility(Pending == 0 ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	if (DeliveryStatusText)
	{
		TArray<FString> Rows;
		for (const FCountyDeliveryOrder& Order : Sys->GetActiveAndRecentOrders())
		{
			const FString Progress = Order.bCompleted ? FString() :
				FString::Printf(TEXT("  ·  %d%%"), FMath::Clamp(FMath::RoundToInt(Order.ProgressAlpha * 100.0f), 0, 100));
			Rows.Add(FString::Printf(TEXT("%s  ·  %s\n%s%s"), *Order.OrderId, *Order.PlotDisplayName,
				*Order.StatusLabel, *Progress));
		}
		DeliveryStatusText->SetText(Rows.IsEmpty()
			? NSLOCTEXT("CountyPhone", "NoDeliveries", "No deliveries yet.")
			: FText::FromString(FString::Join(Rows, TEXT("\n\n"))));
	}
	if (!Sys->GetPlots().IsEmpty() && PlotSelectorText)
	{
		const FCountyPlotState& Plot = Sys->GetPlots()[SelectedPlotIndex % Sys->GetPlots().Num()];
		PlotSelectorText->SetText(FText::FromString(FString::Printf(TEXT("%s\n%s"),
			*Plot.DisplayName, Plot.bOwned ? TEXT("Owned") : *FText::AsCurrencyBase(Plot.PriceCents, TEXT("USD")).ToString())));
	}
}

void UCountyPhoneWidget::BuildWidgetTree()
{
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("PhoneRoot"));
	Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WidgetTree->RootWidget = Root;

	PhoneBezel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PhoneBezel"));
	BezelSlot = Root->AddChildToCanvas(PhoneBezel);

	DeviceSurface = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PhoneScreen"));
	DeviceSurface->SetPadding(FMargin(16.0f, 12.0f));
	PhoneBezel->SetContent(DeviceSurface);
	ApplyDeviceScreenMode();

	UVerticalBox* Shell = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PhoneShell"));
	DeviceSurface->SetContent(Shell);

	auto MakeButton = [this](const FText& Label, const FLinearColor& Color) -> UButton*
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>();
		StylePhoneButton(*Button, Color, FMargin(10.0f, 6.0f));
		UTextBlock* ButtonLabel = MakePhoneText(*WidgetTree, Label, 12, PhoneInk, true);
		ButtonLabel->SetJustification(ETextJustify::Center);
		Button->AddChild(ButtonLabel);
		return Button;
	};

	UHorizontalBox* StatusBar = WidgetTree->ConstructWidget<UHorizontalBox>();
	Shell->AddChildToVerticalBox(StatusBar)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));
	StatusBarText = MakePhoneText(*WidgetTree, FText::GetEmpty(), 11, PhoneMuted, true);
	UHorizontalBoxSlot* StatusTextSlot = StatusBar->AddChildToHorizontalBox(StatusBarText);
	StatusTextSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	StatusTextSlot->SetVerticalAlignment(VAlign_Center);
	UButton* CloseButton = MakeButton(NSLOCTEXT("CountyPhone", "Close", "Close"), PhoneButton);
	CloseButton->OnClicked.AddDynamic(this, &UCountyPhoneWidget::OnCloseClicked);
	StatusBar->AddChildToHorizontalBox(CloseButton);

	AnswerMentorButton = MakeButton(NSLOCTEXT("CountyPhone", "MentorCall", "Incoming call · Mara\nAnswer"),
		FLinearColor(0.08f, 0.29f, 0.19f));
	AnswerMentorButton->SetVisibility(ESlateVisibility::Collapsed);
	AnswerMentorButton->OnClicked.AddDynamic(this, &UCountyPhoneWidget::OnAnswerMentorCall);
	Shell->AddChildToVerticalBox(AnswerMentorButton)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 11.0f));

	ScreenTitleText = MakePhoneText(*WidgetTree, FText::GetEmpty(), 27, PhoneInk, true);
	Shell->AddChildToVerticalBox(ScreenTitleText)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 3.0f));
	BalanceHeaderText = MakePhoneText(*WidgetTree, FText::GetEmpty(), 13, PhoneMuted);
	Shell->AddChildToVerticalBox(BalanceHeaderText)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 11.0f));

	SearchBox = WidgetTree->ConstructWidget<UEditableTextBox>();
	SearchBox->SetHintText(NSLOCTEXT("CountyPhone", "SearchHint", "Search listings"));
	SearchBox->OnTextChanged.AddDynamic(this, &UCountyPhoneWidget::OnSearchChanged);
	Shell->AddChildToVerticalBox(SearchBox)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));

	PlotSelectorStrip = WidgetTree->ConstructWidget<UHorizontalBox>();
	Shell->AddChildToVerticalBox(PlotSelectorStrip)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
	UButton* PrevButton = MakeButton(NSLOCTEXT("CountyPhone", "PreviousPlot", "‹"), PhoneButton);
	PrevButton->OnClicked.AddDynamic(this, &UCountyPhoneWidget::OnPrevPlotClicked);
	PlotSelectorStrip->AddChildToHorizontalBox(PrevButton);
	PlotSelectorText = MakePhoneText(*WidgetTree, FText::GetEmpty(), 12, PhoneInk, true);
	PlotSelectorText->SetJustification(ETextJustify::Center);
	UHorizontalBoxSlot* PlotLabelSlot = PlotSelectorStrip->AddChildToHorizontalBox(PlotSelectorText);
	PlotLabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	PlotLabelSlot->SetVerticalAlignment(VAlign_Center);
	UButton* NextButton = MakeButton(NSLOCTEXT("CountyPhone", "NextPlot", "›"), PhoneButton);
	NextButton->OnClicked.AddDynamic(this, &UCountyPhoneWidget::OnNextPlotClicked);
	PlotSelectorStrip->AddChildToHorizontalBox(NextButton);

	FeedbackText = MakePhoneText(*WidgetTree, FText::GetEmpty(), 12, PhoneMuted);
	Shell->AddChildToVerticalBox(FeedbackText)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));

	ContentScroll = WidgetTree->ConstructWidget<UScrollBox>();
	ContentScroll->SetConsumeMouseWheel(EConsumeMouseWheel::WhenScrollingPossible);
	ContentScroll->SetScrollWhenFocusChanges(EScrollWhenFocusChanges::InstantScroll);
	ContentScroll->SetAllowOverscroll(false);
	Shell->AddChildToVerticalBox(ContentScroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	DynamicListBox = WidgetTree->ConstructWidget<UVerticalBox>();
	ContentScroll->AddChild(DynamicListBox);

	CartPanel = WidgetTree->ConstructWidget<UVerticalBox>();
	Shell->AddChildToVerticalBox(CartPanel)->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));
	CartSummaryText = MakePhoneText(*WidgetTree, FText::GetEmpty(), 12, FLinearColor(0.91f, 0.71f, 0.40f), true);
	CartPanel->AddChildToVerticalBox(CartSummaryText)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));
	CartFooter = WidgetTree->ConstructWidget<UHorizontalBox>();
	CartPanel->AddChildToVerticalBox(CartFooter);
	UButton* ClearButton = MakeButton(NSLOCTEXT("CountyPhone", "ClearCart", "Clear cart"), PhoneButton);
	ClearButton->OnClicked.AddDynamic(this, &UCountyPhoneWidget::OnClearCart);
	CartFooter->AddChildToHorizontalBox(ClearButton)->SetPadding(FMargin(0.0f, 0.0f, 6.0f, 0.0f));
	UButton* OrderButton = MakeButton(NSLOCTEXT("CountyPhone", "ReviewOrder", "Review order"), FLinearColor(0.23f, 0.12f, 0.05f));
	OrderButton->OnClicked.AddDynamic(this, &UCountyPhoneWidget::OnPlaceBuildMartOrder);
	CartFooter->AddChildToHorizontalBox(OrderButton)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	HomeButton = MakeButton(NSLOCTEXT("CountyPhone", "Home", "Home"), PhoneButton);
	HomeButton->OnClicked.AddDynamic(this, &UCountyPhoneWidget::OnHomeClicked);
	Shell->AddChildToVerticalBox(HomeButton)->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));
}

void UCountyPhoneWidget::OnAnswerMentorCall()
{
	UCountyQuestSubsystem* Quests = GetWorld() ? GetWorld()->GetSubsystem<UCountyQuestSubsystem>() : nullptr;
	if (Quests && Quests->AnswerMentorCall(GetOwningPlayer()))
	{
		OpenApp(EPhoneTab::Quests);
	}
}

UTexture2D* UCountyPhoneWidget::LoadPhoneTexture(const FString& AssetPath)
{
	if (AssetPath.IsEmpty())
	{
		return nullptr;
	}
	if (const TObjectPtr<UTexture2D>* Cached = TextureCache.Find(AssetPath))
	{
		return Cached->Get();
	}
	UTexture2D* Loaded = nullptr;
	const FString PackageName = FPackageName::ObjectPathToPackageName(AssetPath);
	if (FPackageName::DoesPackageExist(PackageName))
	{
		Loaded = LoadObject<UTexture2D>(nullptr, *AssetPath);
	}
	TextureCache.Add(AssetPath, Loaded);
	return Loaded;
}

UWidget* UCountyPhoneWidget::MakeVisualBadge(const FString& AssetPath, const FString& FallbackMark,
	const FLinearColor& FallbackColor, const float Width, const float Height, const float CornerRadius)
{
	USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>();
	Box->SetWidthOverride(Width);
	Box->SetHeightOverride(Height);
	if (UTexture2D* Tex = LoadPhoneTexture(AssetPath))
	{
		UImage* Img = WidgetTree->ConstructWidget<UImage>();
		Img->SetBrushFromTexture(Tex, false);
		Img->SetDesiredSizeOverride(FVector2D(Width, Height));
		Box->AddChild(Img);
		return Box;
	}
	UBorder* Swatch = WidgetTree->ConstructWidget<UBorder>();
	Swatch->SetBrush(FSlateRoundedBoxBrush(FallbackColor, CornerRadius, FLinearColor(1.0f, 1.0f, 1.0f, 0.16f), 1.0f));
	Swatch->SetHorizontalAlignment(HAlign_Center);
	Swatch->SetVerticalAlignment(VAlign_Center);
	UTextBlock* Label = MakePhoneText(*WidgetTree, FText::FromString(FallbackMark), Height >= 46.0f ? 13 : 11, PhoneInk, true);
	Label->SetJustification(ETextJustify::Center);
	Swatch->SetContent(Label);
	Box->AddChild(Swatch);
	return Box;
}

void UCountyPhoneWidget::RebuildTabContents()
{
	if (!DynamicListBox || !WidgetTree)
	{
		return;
	}
	DynamicListBox->ClearChildren();
	ActionRefs.Reset();
	OrdersBadge = nullptr;
	DeliveryStatusText = nullptr;

	struct FPhoneApp
	{
		EPhoneTab App;
		FText Name;
		FText Subtitle;
		const TCHAR* IconName;
		const TCHAR* Mark;
		FLinearColor Color;
	};
	const FPhoneApp Apps[] = {
		{ EPhoneTab::BuildMart,  NSLOCTEXT("CountyPhone", "AppBuildMart", "BuildMart"),       NSLOCTEXT("CountyPhone", "SubBuildMart", "Materials & gear"),      TEXT("BuildMart"),   TEXT("BM"), FLinearColor(0.28f, 0.14f, 0.055f) },
		{ EPhoneTab::Plots,      NSLOCTEXT("CountyPhone", "AppRealty", "County Realty"),      NSLOCTEXT("CountyPhone", "SubRealty", "Buy lots & bays"),          TEXT("Realty"),      TEXT("CR"), FLinearColor(0.055f, 0.20f, 0.14f) },
		{ EPhoneTab::Dealership, NSLOCTEXT("CountyPhone", "AppAuto", "AutoMarket"),           NSLOCTEXT("CountyPhone", "SubAuto", "Cars & fleet trucks"),        TEXT("AutoMarket"),  TEXT("AM"), FLinearColor(0.065f, 0.16f, 0.26f) },
		{ EPhoneTab::Catalog,    NSLOCTEXT("CountyPhone", "AppMarket", "Marketplace"),        NSLOCTEXT("CountyPhone", "SubMarket", "Goods & supplies"),         TEXT("Marketplace"), TEXT("MK"), FLinearColor(0.22f, 0.095f, 0.21f) },
		{ EPhoneTab::Businesses, NSLOCTEXT("CountyPhone", "AppBusiness", "Businesses"),       NSLOCTEXT("CountyPhone", "SubBusiness", "Run & expand shops"),     TEXT("Businesses"),  TEXT("BS"), FLinearColor(0.045f, 0.16f, 0.21f) },
		{ EPhoneTab::Employees,  NSLOCTEXT("CountyPhone", "AppStaff", "Staff"),               NSLOCTEXT("CountyPhone", "SubStaff", "Hire, pay & morale"),        TEXT("Staff"),       TEXT("HR"), FLinearColor(0.15f, 0.095f, 0.26f) },
		{ EPhoneTab::Blueprints, NSLOCTEXT("CountyPhone", "AppBlueprints", "Blueprints"),     NSLOCTEXT("CountyPhone", "SubBlueprints", "Templates & builds"),   TEXT("Blueprints"),  TEXT("BP"), FLinearColor(0.09f, 0.16f, 0.32f) },
		{ EPhoneTab::Orders,     NSLOCTEXT("CountyPhone", "AppOrders", "Orders & Ledger"),    NSLOCTEXT("CountyPhone", "SubOrders", "Deliveries & cash"),        TEXT("Orders"),      TEXT("OR"), FLinearColor(0.24f, 0.16f, 0.065f) },
		{ EPhoneTab::Quests,     NSLOCTEXT("CountyPhone", "AppMissions", "Missions"),         NSLOCTEXT("CountyPhone", "SubMissions", "Quests & stories"),       TEXT("Quests"),      TEXT("MS"), FLinearColor(0.25f, 0.09f, 0.11f) },
		{ EPhoneTab::Skills,     NSLOCTEXT("CountyPhone", "AppSkills", "Skills"),             NSLOCTEXT("CountyPhone", "SubSkills", "10 skills & perk tree"),    TEXT("Skills"),      TEXT("SK"), FLinearColor(0.11f, 0.14f, 0.30f) }
	};

	const bool bHome = CurrentTab == EPhoneTab::Home;
	const bool bReviewing = static_cast<bool>(PendingCheckout);
	const bool bShowPlot = !bReviewing && (CurrentTab == EPhoneTab::BuildMart || CurrentTab == EPhoneTab::Businesses ||
		CurrentTab == EPhoneTab::Employees || CurrentTab == EPhoneTab::Blueprints || CurrentTab == EPhoneTab::Catalog);
	const FPhoneApp* ActiveApp = Algo::FindByPredicate(Apps, [this](const FPhoneApp& App) { return App.App == CurrentTab; });
	ScreenTitleText->SetText(ActiveApp ? ActiveApp->Name : NSLOCTEXT("CountyPhone", "LauncherTitle", "County Phone"));
	ScreenTitleText->SetColorAndOpacity(ActiveApp ? FMath::Lerp(ActiveApp->Color, PhoneInk, 0.82f) : PhoneInk);
	CartPanel->SetVisibility(CurrentTab == EPhoneTab::BuildMart && !bReviewing ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	PlotSelectorStrip->SetVisibility(bShowPlot ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	SearchBox->SetVisibility(!bReviewing && IsSearchable() ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	FeedbackText->SetVisibility(bHome ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	HomeButton->SetVisibility(bHome ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);

	auto Bind = [this](UButton& Button, TFunction<void()> Action)
	{
		UCountyUiClickAction* Link = NewObject<UCountyUiClickAction>(this);
		Link->OnAction = MoveTemp(Action);
		ActionRefs.Add(Link);
		Button.OnClicked.AddDynamic(Link, &UCountyUiClickAction::Invoke);
	};
	auto MakeDynamicButton = [&](const FString& Label, const FLinearColor Bg, TFunction<void()> Action) -> UButton*
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>();
		StylePhoneButton(*Button, FMath::Lerp(PhoneButton, Bg, 0.35f), FMargin(9.0f, 5.0f));
		UTextBlock* Text = MakePhoneText(*WidgetTree, FText::FromString(Label), 12, PhoneInk, true);
		Button->AddChild(Text);
		Bind(*Button, MoveTemp(Action));
		return Button;
	};
	auto AddRowHeader = [&](const FString& Title, const FLinearColor Color)
	{
		UTextBlock* Label = MakePhoneText(*WidgetTree, FText::FromString(Title), 14, Color, true);
		DynamicListBox->AddChildToVerticalBox(Label)->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 6.0f));
	};

	if (bHome)
	{
		UUniformGridPanel* Launcher = WidgetTree->ConstructWidget<UUniformGridPanel>();
		Launcher->SetSlotPadding(FMargin(4.0f));
		DynamicListBox->AddChildToVerticalBox(Launcher);
		const auto AddTile = [&](int32 Index, const FText& Label, const FText& Subtitle,
			const TCHAR* IconName, const TCHAR* Mark, const FLinearColor& Tone, TFunction<void()> Action)
		{
			UButton* Tile = WidgetTree->ConstructWidget<UButton>();
			StylePhoneButton(*Tile, Tone, FMargin(9.0f, 9.0f));
			Bind(*Tile, MoveTemp(Action));
			UVerticalBox* TileContent = WidgetTree->ConstructWidget<UVerticalBox>();
			Tile->AddChild(TileContent);

			UWidget* LogoWidget = MakeVisualBadge(IconAssetPath(IconName), Mark, FMath::Lerp(Tone, FLinearColor::White, 0.16f), 46.0f, 46.0f, 11.0f);
			if (UVerticalBoxSlot* IconSlot = TileContent->AddChildToVerticalBox(LogoWidget))
			{
				IconSlot->SetHorizontalAlignment(HAlign_Center);
				IconSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));
			}
			UTextBlock* TitleLabel = MakePhoneText(*WidgetTree, Label, 12, PhoneInk, true);
			TitleLabel->SetJustification(ETextJustify::Center);
			TileContent->AddChildToVerticalBox(TitleLabel)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 2.0f));

			UTextBlock* SubLabel = MakePhoneText(*WidgetTree, Subtitle, 9, FLinearColor(0.76f, 0.84f, 0.92f));
			SubLabel->SetJustification(ETextJustify::Center);
			TileContent->AddChildToVerticalBox(SubLabel);

			Launcher->AddChildToUniformGrid(Tile, Index / 2, Index % 2)->SetHorizontalAlignment(HAlign_Fill);
			return TileContent;
		};

		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Apps); ++Index)
		{
			const FPhoneApp& App = Apps[Index];
			UVerticalBox* Tile = AddTile(Index, App.Name, App.Subtitle, App.IconName, App.Mark, App.Color,
				[this, Id = App.App]() { OpenApp(Id); });
			if (App.App == EPhoneTab::Orders)
			{
				OrdersBadge = MakePhoneText(*WidgetTree, FText::GetEmpty(), 9, PhoneWarnAmber, true);
				OrdersBadge->SetJustification(ETextJustify::Center);
				Tile->AddChildToVerticalBox(OrdersBadge)->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 0.0f));
			}
		}
		AddTile(UE_ARRAY_COUNT(Apps), NSLOCTEXT("CountyPhone", "AppLAN", "Play LAN"),
			NSLOCTEXT("CountyPhone", "SubLAN", "Host or join friends"), TEXT("LAN"), TEXT("LN"), PhoneButton,
			[this]() { OnLanRequested.Broadcast(); });
		RefreshUI();
		return;
	}

	RefreshUI();
	if (bReviewing)
	{
		DynamicListBox->AddChildToVerticalBox(MakePhoneText(*WidgetTree, CheckoutTitle, 20, PhoneInk, true))
			->SetPadding(FMargin(0.0f, 6.0f));
		DynamicListBox->AddChildToVerticalBox(MakePhoneText(*WidgetTree, CheckoutDetails, 14, PhoneMuted))
			->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 14.0f));
		UButton* Cancel = MakeDynamicButton(TEXT("Cancel"), PhoneButton, [this]() { CancelConfirmation(); });
		DynamicListBox->AddChildToVerticalBox(Cancel)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 7.0f));
		DynamicListBox->AddChildToVerticalBox(MakeDynamicButton(TEXT("Confirm purchase"),
			FLinearColor(0.17f, 0.45f, 0.28f), [this]() { CommitConfirmation(); }));
		if (GetOwningPlayer())
		{
			Cancel->SetUserFocus(GetOwningPlayer());
		}
		return;
	}

	UCountyConstructionSubsystem* Sys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr;
	UCountyPlayerProgressionSubsystem* Prog = GetGameInstance() ? GetGameInstance()->GetSubsystem<UCountyPlayerProgressionSubsystem>() : nullptr;
	if (Prog)
	{
		Prog->EnsureInitialized();
	}
	const bool bHasPlot = Sys && !Sys->GetPlots().IsEmpty();
	if (!bHasPlot && CurrentTab != EPhoneTab::Quests && CurrentTab != EPhoneTab::Skills)
	{
		DynamicListBox->AddChildToVerticalBox(MakePhoneText(*WidgetTree,
			NSLOCTEXT("CountyPhone", "AppUnavailable", "This app is unavailable in this world."), 14, PhoneMuted));
		return;
	}
	const FCountyPlotState EmptyPlot;
	const FCountyPlotState& ActivePlot = bHasPlot ? Sys->GetPlots()[SelectedPlotIndex % Sys->GetPlots().Num()] : EmptyPlot;
	const auto ReviewButton = [&](const FString& Label, FCountyMarketplaceRequest Request, const bool bForceDisabled = false, const FString& ForcedReason = FString()) -> UButton*
	{
		const FCountyMarketplaceQuote Quote = Sys->QuoteMarketplacePurchase(GetOwningPlayer(), Request);
		const bool bEnabled = !bForceDisabled && Quote.bAvailable;
		UButton* Button = MakeDynamicButton(Label, bEnabled ? FLinearColor(0.17f, 0.45f, 0.28f) : FLinearColor(0.14f, 0.16f, 0.20f),
			[this, Request = MoveTemp(Request)]() { ReviewMarketplacePurchase(Request); });
		Button->SetIsEnabled(bEnabled);
		const FString TipText = bForceDisabled && !ForcedReason.IsEmpty()
			? ForcedReason
			: (Quote.bAvailable ? FormatUsd(Quote.TotalCents) : Quote.Error);
		Button->SetToolTipText(FText::FromString(TipText));
		return Button;
	};
	int32 MatchingListings = 0;

	if (CurrentTab == EPhoneTab::Quests)
	{
		UCountyQuestSubsystem* Quests = GetWorld()->GetSubsystem<UCountyQuestSubsystem>();
		const FLinearColor Gold(0.99f, 0.79f, 0.43f);
		const FLinearColor ButtonColor(0.24f, 0.34f, 0.47f);
		auto AddDescription = [&](const FString& Description)
		{
			UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Text->SetText(FText::FromString(Description));
			Text->SetAutoWrapText(true);
			Text->SetColorAndOpacity(FSlateColor(FLinearColor(0.84f, 0.89f, 0.95f)));
			DynamicListBox->AddChildToVerticalBox(Text)->SetPadding(FMargin(8, 2, 8, 7));
		};
		const TArray<FCountyQuestEntry> Journal = Quests ? Quests->GetJournal() : TArray<FCountyQuestEntry>();
		JournalRevision = Quests ? Quests->GetRevision() : INDEX_NONE;
		if (Journal.IsEmpty())
		{
			AddDescription(TEXT("Quests are available in the solo County Driving Sandbox."));
			return;
		}
		bCanSkipQuestDialogue = Quests->CanSkipDialogue(GetOwningPlayer());
		if (bCanSkipQuestDialogue)
		{
			DynamicListBox->AddChildToVerticalBox(MakeDynamicButton(TEXT("Skip dialogue"), ButtonColor,
				[this, Quests]() { Quests->SkipDialogue(GetOwningPlayer()); RebuildTabContents(); }));
		}

		DynamicListBox->AddChildToVerticalBox(MakeDynamicButton(
			bShowQuestHistory ? TEXT("Show objectives") : TEXT("Show completed quests and conversations"),
			ButtonColor, [this]() { bShowQuestHistory = !bShowQuestHistory; RebuildTabContents(); }));
		if (bShowQuestHistory)
		{
			AddRowHeader(TEXT("Completed quests"), Gold);
			for (const FCountyQuestEntry& Entry : Journal)
			{
				if (Entry.bComplete)
				{
					AddDescription(Entry.Title);
				}
			}
			AddRowHeader(TEXT("Conversation log"), Gold);
			const TArray<FString>& Conversation = Quests->GetConversationLog();
			for (int32 Index = Conversation.Num() - 1; Index >= 0; --Index)
			{
				AddDescription(Conversation[Index]);
			}
			return;
		}
		auto ShowCategory = [&](ECountyQuestJournalCategory Category, const TCHAR* Label)
		{
			bool bHasHeading = false;
			for (const FCountyQuestEntry& Entry : Journal)
			{
				if (Entry.Category != Category || Entry.bComplete)
				{
					continue;
				}
				if (!bHasHeading)
				{
					AddRowHeader(Label, Gold);
					bHasHeading = true;
				}
				const bool bTracked = Quests->GetTracked() == Entry.Id;
				DynamicListBox->AddChildToVerticalBox(MakeDynamicButton(
					FString::Printf(TEXT("%s  %s"), bTracked ? TEXT("Untrack") : TEXT("Track"), *Entry.Title),
					ButtonColor, [this, Quests, Id = Entry.Id]() { Quests->ToggleTracking(Id); RebuildTabContents(); }));
				AddDescription(Entry.Objective);
			}
		};
		ShowCategory(ECountyQuestJournalCategory::MainStory, TEXT("Main story"));
		ShowCategory(ECountyQuestJournalCategory::Business, TEXT("Business"));
		ShowCategory(ECountyQuestJournalCategory::SideQuest, TEXT("Side quests · ? on the map"));
		ShowCategory(ECountyQuestJournalCategory::Underworld, TEXT("Underworld"));

		AddRowHeader(TEXT("COUNTY CAMPAIGNS (27 INDUSTRIES & SERVICES)"), Gold);
		for (const FCountyCampaignEntry& Camp : Quests->GetCampaignEntries())
		{
			AddDescription(Camp.CampaignTitle);
			for (const FCountyCampaignChapterEntry& Chapter : Camp.Chapters)
			{
				const FName CId = Camp.CampaignId;
				const FName ChapterId = Chapter.ChapterId;
				const TCHAR* Status = Chapter.bCompleted ? TEXT("Complete")
					: Chapter.bCurrent ? TEXT("Current mission") : TEXT("Upcoming mission");
				AddDescription(FString::Printf(TEXT("%d/%d · %s · %s\nContact: %s\nObjective: %s"),
					Chapter.ChapterIndex, Camp.TotalChapters, Status, *Chapter.ChapterTitle,
					*Chapter.ContactName, *Chapter.Objective));
				if (Chapter.Dialogue.IsEmpty())
				{
					AddDescription(TEXT("Dialogue recording is not available for this mission."));
					continue;
				}
				const bool bDialoguePlaying = Quests->CanSkipDialogue(GetOwningPlayer());
				const TCHAR* ButtonLabel = bDialoguePlaying ? TEXT("Mission dialogue playing")
					: Chapter.bCurrent ? TEXT("Play mission dialogue")
					: Chapter.bCompleted ? TEXT("Replay mission dialogue") : TEXT("Preview mission dialogue");
				UButton* PlayButton = MakeDynamicButton(
					ButtonLabel,
					ButtonColor,
					[this, Quests, CId, ChapterId]()
					{
						Quests->PlayCampaignDialogue(CId, ChapterId, GetOwningPlayer());
						RebuildTabContents();
					});
				PlayButton->SetIsEnabled(!bDialoguePlaying);
			}
			if (!Camp.bCompleted && Camp.bDomainReady)
			{
				const FName CId = Camp.CampaignId;
				UWrapBox* ChoiceRow = WidgetTree->ConstructWidget<UWrapBox>();
			ChoiceRow->SetInnerSlotPadding(FVector2D(4.0f, 4.0f));
				DynamicListBox->AddChildToVerticalBox(ChoiceRow);
				ChoiceRow->AddChildToWrapBox(MakeDynamicButton(
					FString::Printf(TEXT("A: %s"), *Camp.ChoiceA), FLinearColor(0.18f, 0.56f, 0.42f, 1.0f),
					[this, Quests, CId, ChapterId = Camp.ActiveChapterId]() { Quests->TryAdvanceCampaign(CId, ChapterId, 1); RebuildTabContents(); }));
				ChoiceRow->AddChildToWrapBox(MakeDynamicButton(
					FString::Printf(TEXT("B: %s"), *Camp.ChoiceB), FLinearColor(0.26f, 0.44f, 0.70f, 1.0f),
					[this, Quests, CId, ChapterId = Camp.ActiveChapterId]() { Quests->TryAdvanceCampaign(CId, ChapterId, 2); RebuildTabContents(); }));
			}
		}
	}
	else if (CurrentTab == EPhoneTab::BuildMart)
	{
		const int64 CashCents = Sys->GetPlayerBalanceCents();
		const int64 CartCents = CalculateCartTotal();
		AddRowHeader(TEXT("BUILDMART HARDWARE · BUILDING MATERIALS"), FLinearColor(0.98f, 0.54f, 0.16f, 1.0f));
		for (int32 i = 0; i < static_cast<int32>(ECountyMaterialType::Count); ++i)
		{
			const ECountyMaterialType T = static_cast<ECountyMaterialType>(i);
			const int64 UnitCents = UCountyConstructionSubsystem::GetMaterialUnitPriceCents(T);
			const int64 Price = UnitCents / 100;
			const int32 InCart = CartMaterials.GetByType(T);
			const int32 OnPlot = ActivePlot.MaterialStock.GetByType(T);
			const bool bPlotLocked = !ActivePlot.bOwned;
			const bool bCanAdd5 = !bPlotLocked && (CartCents + UnitCents * 5 <= CashCents);
			const bool bCanAdd20 = !bPlotLocked && (CartCents + UnitCents * 20 <= CashCents);
			const bool bDimCard = bPlotLocked || (!bCanAdd5 && InCart == 0);

			UBorder* Card = MakePhoneCard(*WidgetTree,
				bDimCard ? PhoneCardLockedBg : PhoneCardBg,
				bDimCard ? FLinearColor(0.32f, 0.24f, 0.18f, 0.65f) : FLinearColor(0.24f, 0.34f, 0.44f, 0.55f));
			Card->SetRenderOpacity(bDimCard ? 0.58f : 1.0f);
			DynamicListBox->AddChildToVerticalBox(Card)->SetPadding(FMargin(0.0f, 3.0f));

			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
			Card->SetContent(Row);
			Row->AddChildToHorizontalBox(MakeVisualBadge(
				ThumbAssetPath(MaterialThumbKey(T)), TEXT("MAT"), FLinearColor(0.32f, 0.20f, 0.10f), 68.0f, 44.0f, 7.0f))
				->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));

			UVerticalBox* InfoCol = WidgetTree->ConstructWidget<UVerticalBox>();
			if (UHorizontalBoxSlot* IS = Row->AddChildToHorizontalBox(InfoCol))
			{
				IS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				IS->SetVerticalAlignment(VAlign_Center);
			}
			InfoCol->AddChildToVerticalBox(MakePhoneText(*WidgetTree,
				FText::FromString(FString::Printf(TEXT("%s ($%lld)"), *UCountyConstructionSubsystem::GetMaterialDisplayName(T), Price)),
				12, PhoneInk, true));
			InfoCol->AddChildToVerticalBox(MakePhoneText(*WidgetTree,
				FText::FromString(FString::Printf(TEXT("Plot Stock: %d  ·  Cart: %d"), OnPlot, InCart)),
				10, PhoneMuted));

			if (bPlotLocked)
			{
				InfoCol->AddChildToVerticalBox(MakeRequirementBadge(*WidgetTree,
					FString::Printf(TEXT("Locked: Buy plot %s first"), *ActivePlot.DisplayName), true))
					->SetPadding(FMargin(0.0f, 3.0f, 0.0f, 0.0f));
			}
			else if (!bCanAdd5 && InCart == 0)
			{
				InfoCol->AddChildToVerticalBox(MakeRequirementBadge(*WidgetTree,
					FString::Printf(TEXT("Requires %s for +5"), *FormatUsd(UnitCents * 5)), false))
					->SetPadding(FMargin(0.0f, 3.0f, 0.0f, 0.0f));
			}

			UWrapBox* Btns = WidgetTree->ConstructWidget<UWrapBox>();
			Btns->SetInnerSlotPadding(FVector2D(3.0f, 3.0f));
			InfoCol->AddChildToVerticalBox(Btns)->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 0.0f));
			UButton* B5 = MakeDynamicButton(TEXT("+5"), FLinearColor(0.24f, 0.45f, 0.28f, 1.0f), [this, T]() { AdjustMaterialCart(T, 5); });
			B5->SetIsEnabled(bCanAdd5);
			Btns->AddChildToWrapBox(B5);
			UButton* B20 = MakeDynamicButton(TEXT("+20"), FLinearColor(0.90f, 0.42f, 0.08f, 1.0f), [this, T]() { AdjustMaterialCart(T, 20); });
			B20->SetIsEnabled(bCanAdd20);
			Btns->AddChildToWrapBox(B20);
			UButton* BM5 = MakeDynamicButton(TEXT("-5"), FLinearColor(0.40f, 0.22f, 0.22f, 1.0f), [this, T]() { AdjustMaterialCart(T, -5); });
			BM5->SetIsEnabled(InCart > 0);
			Btns->AddChildToWrapBox(BM5);
		}

		AddRowHeader(TEXT("BUILDMART · MACHINES, UTILITIES & SPECIAL OPS"), FLinearColor(0.32f, 0.85f, 0.98f, 1.0f));
		for (int32 m = 0; m <= static_cast<int32>(ECountyMachineKind::WarehouseRack); ++m)
		{
			const ECountyMachineKind MK = static_cast<ECountyMachineKind>(m);
			const int64 PriceCents = ACountyPlacedMachine::GetMachinePriceCents(MK);
			const int64 Price = PriceCents / 100;
			int32 InCart = 0;
			for (const ECountyMachineKind CM : CartMachines) if (CM == MK) ++InCart;
			const int32* OnPlotPtr = ActivePlot.MachineStock.Find(MK);
			const int32 OnPlot = OnPlotPtr ? *OnPlotPtr : 0;

			FString LockReason;
			bool bHardLock = false;
			bool bLocked = GetMachineLockReason(*Sys, ActivePlot, MK, LockReason, bHardLock);
			if (!bLocked && CartCents + PriceCents > CashCents)
			{
				bLocked = true;
				LockReason = FString::Printf(TEXT("Requires %s (have %s)"), *FormatUsd(PriceCents), *FormatUsd(CashCents));
			}

			UBorder* Card = MakePhoneCard(*WidgetTree,
				bLocked ? PhoneCardLockedBg : PhoneCardBg,
				bLocked ? FLinearColor(0.38f, 0.22f, 0.18f, 0.65f) : (MK >= ECountyMachineKind::BotanicalPlanter
					? FLinearColor(0.56f, 0.28f, 0.66f, 0.55f) : FLinearColor(0.22f, 0.36f, 0.48f, 0.55f)));
			Card->SetRenderOpacity(bLocked ? 0.56f : 1.0f);
			DynamicListBox->AddChildToVerticalBox(Card)->SetPadding(FMargin(0.0f, 3.0f));

			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
			Card->SetContent(Row);
			Row->AddChildToHorizontalBox(MakeVisualBadge(
				ThumbAssetPath(MachineThumbKey(MK)), TEXT("EQ"), FLinearColor(0.14f, 0.24f, 0.38f), 68.0f, 44.0f, 7.0f))
				->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));

			UVerticalBox* InfoCol = WidgetTree->ConstructWidget<UVerticalBox>();
			if (UHorizontalBoxSlot* IS = Row->AddChildToHorizontalBox(InfoCol))
			{
				IS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				IS->SetVerticalAlignment(VAlign_Center);
			}
			InfoCol->AddChildToVerticalBox(MakePhoneText(*WidgetTree,
				FText::FromString(FString::Printf(TEXT("%s ($%lld)"), *ACountyPlacedMachine::GetMachineDisplayName(MK), Price)),
				11, MK >= ECountyMachineKind::BotanicalPlanter ? FLinearColor(0.95f, 0.68f, 0.98f) : PhoneInk, true));
			InfoCol->AddChildToVerticalBox(MakePhoneText(*WidgetTree,
				FText::FromString(FString::Printf(TEXT("Plot Credit: %d  ·  Cart: %d"), OnPlot, InCart)),
				10, PhoneMuted));
			if (bLocked)
			{
				InfoCol->AddChildToVerticalBox(MakeRequirementBadge(*WidgetTree, LockReason, bHardLock))
					->SetPadding(FMargin(0.0f, 3.0f, 0.0f, 0.0f));
			}

			UButton* AddBtn = MakeDynamicButton(bLocked ? TEXT("Locked") : TEXT("+ Add"),
				bLocked ? FLinearColor(0.16f, 0.18f, 0.22f) : FLinearColor(0.18f, 0.48f, 0.72f, 1.0f),
				[this, MK]() { ToggleMachineCart(MK); });
			AddBtn->SetIsEnabled(!bLocked);
			if (UHorizontalBoxSlot* BS = Row->AddChildToHorizontalBox(AddBtn))
			{
				BS->SetVerticalAlignment(VAlign_Center);
				BS->SetPadding(FMargin(6.0f, 0.0f, 0.0f, 0.0f));
			}
		}
	}
	else if (CurrentTab == EPhoneTab::Businesses)
	{
		const FString PlotId = ActivePlot.PlotId;
		const ECountyBusinessType CurType = ActivePlot.bOwned ? ActivePlot.Business.BusinessType : ActivePlot.PendingBusinessType;

		AddRowHeader(FString::Printf(TEXT("BUSINESS MANAGER · %s"), *ActivePlot.DisplayName),
			FLinearColor(0.30f, 0.85f, 1.0f, 1.0f));

		if (!ActivePlot.bOwned)
		{
			UTextBlock* BuyMsg = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			BuyMsg->SetText(FText::FromString(FString::Printf(
				TEXT("Available at %s\nSelected business: %s"),
				*FText::AsCurrencyBase(ActivePlot.PriceCents, TEXT("USD")).ToString(), *UCountyConstructionSubsystem::GetBusinessDisplayName(CurType))));
			BuyMsg->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 12));
			BuyMsg->SetAutoWrapText(true);
			BuyMsg->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.85f, 0.40f)));
			DynamicListBox->AddChildToVerticalBox(BuyMsg);

			FCountyMarketplaceRequest Request;
			Request.Kind = ECountyMarketplaceListingKind::DevelopmentPlot;
			Request.ListingId = PlotId;
			Request.BusinessType = CurType;
			DynamicListBox->AddChildToVerticalBox(ReviewButton(TEXT("Review plot purchase"), MoveTemp(Request)));
		}
		else
		{
			int64 StepCost = 0, StepReward = 0;
			const FString StepStr = UCountyConstructionSubsystem::GetBusinessLoopStepLabel(
				ActivePlot.Business.BusinessType, ActivePlot.Business.LoopStepIndex, StepCost, StepReward);
			const int64 NetProfit = (ActivePlot.Business.TotalRevenueCents - ActivePlot.Business.TotalPayrollCents - ActivePlot.Business.OperatingExpensesCents) / 100;
			const int32 SynergyPct = Sys->GetPlotMachineSynergyBonusPercent(PlotId);

			UTextBlock* Stats = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Stats->SetText(FText::FromString(FString::Printf(
				TEXT("%s [Tier %d · %s]\nRev: $%lld · Payroll: $%lld · OpEx: $%lld · Net: $%lld\nLoops: %d · Rep: %d · Quality: %d%% · Synergy: +%d%% · Promo: %d ticks · Price: %.2fx\n%s\nNext Loop Action: %s"),
				*ActivePlot.Business.CompanyName,
				ActivePlot.Business.UpgradeTier,
				ActivePlot.Business.bIsOpen ? TEXT("OPEN FOR CUSTOMERS") : TEXT("CLOSED"),
				ActivePlot.Business.TotalRevenueCents / 100,
				ActivePlot.Business.TotalPayrollCents / 100,
				ActivePlot.Business.OperatingExpensesCents / 100,
				NetProfit,
				ActivePlot.Business.LoopsCompleted,
				ActivePlot.Business.Reputation,
				ActivePlot.Business.QualityRating,
				SynergyPct,
				ActivePlot.Business.MarketingBoostTicks,
				ActivePlot.Business.PriceMultiplier,
				*UCountyConstructionSubsystem::GetBusinessSignatureDetails(ActivePlot.Business.BusinessType),
				*StepStr)));
			if (const FString Order = Sys->GetBusinessOrderSummary(PlotId); !Order.IsEmpty())
			{
				Stats->SetText(FText::FromString(Stats->GetText().ToString() + TEXT("\n") + Order));
			}
			Stats->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 12));
			Stats->SetAutoWrapText(true);
			Stats->SetColorAndOpacity(FSlateColor(FLinearColor(0.88f, 0.96f, 1.0f)));
			DynamicListBox->AddChildToVerticalBox(Stats);

			UWrapBox* Actions = WidgetTree->ConstructWidget<UWrapBox>();
			Actions->SetInnerSlotPadding(FVector2D(4.0f, 4.0f));
			DynamicListBox->AddChildToVerticalBox(Actions);
			Actions->AddChildToWrapBox(MakeDynamicButton(
				ActivePlot.Business.bIsOpen ? TEXT("CLOSE SHOP") : TEXT("OPEN BUSINESS"),
				ActivePlot.Business.bIsOpen ? FLinearColor(0.75f, 0.25f, 0.20f, 1.0f) : FLinearColor(0.16f, 0.65f, 0.34f, 1.0f),
				[this, Sys, PlotId]() { Sys->ToggleBusinessOpen(PlotId); RebuildTabContents(); }));
			Actions->AddChildToWrapBox(MakeDynamicButton(
				TEXT("RUN LOOP STEP"), FLinearColor(0.92f, 0.45f, 0.08f, 1.0f),
				[this, Sys, PlotId]() { Sys->AdvanceBusinessLoopStep(PlotId, true); RebuildTabContents(); }));
			Actions->AddChildToWrapBox(MakeDynamicButton(
				TEXT("SUMMON MENTOR"), FLinearColor(0.16f, 0.56f, 0.62f, 1.0f),
				[this, Sys, PlotId]() {
					Sys->SummonBusinessMentor(PlotId, true);
					if (FeedbackText) FeedbackText->SetText(FText::FromString(TEXT("Coach Jordan is walking you through the plot! Follow & listen!")));
				}));

			UWrapBox* UpgradeRow = WidgetTree->ConstructWidget<UWrapBox>();
			UpgradeRow->SetInnerSlotPadding(FVector2D(4.0f, 4.0f));
			DynamicListBox->AddChildToVerticalBox(UpgradeRow);
			UpgradeRow->AddChildToWrapBox(MakeDynamicButton(
				ActivePlot.Business.UpgradeTier >= 3 ? TEXT("MAX TIER (3)")
					: FString::Printf(TEXT("Upgrade Tier %d ($%s)"), ActivePlot.Business.UpgradeTier + 1, ActivePlot.Business.UpgradeTier == 1 ? TEXT("2,500") : TEXT("5,000")),
				FLinearColor(0.18f, 0.46f, 0.84f, 1.0f),
				[this, Sys, PlotId]() { Sys->UpgradeBusinessTier(PlotId); RebuildTabContents(); }));
			UpgradeRow->AddChildToWrapBox(MakeDynamicButton(
				TEXT("EC 98.7 FM Ad ($500)"), FLinearColor(0.68f, 0.34f, 0.82f, 1.0f),
				[this, Sys, PlotId]() { Sys->RunBusinessMarketingCampaign(PlotId); RebuildTabContents(); }));
			UpgradeRow->AddChildToWrapBox(MakeDynamicButton(
				ActivePlot.Business.bAutoRestock ? TEXT("Auto-Restock: ON") : TEXT("Auto-Restock: OFF"),
				FLinearColor(0.28f, 0.44f, 0.34f, 1.0f),
				[this, Sys, PlotId]() { Sys->ToggleBusinessAutoRestock(PlotId); RebuildTabContents(); }));

			UWrapBox* PriceRow = WidgetTree->ConstructWidget<UWrapBox>();
			PriceRow->SetInnerSlotPadding(FVector2D(4.0f, 4.0f));
			DynamicListBox->AddChildToVerticalBox(PriceRow);
			PriceRow->AddChildToWrapBox(MakeDynamicButton(TEXT("Price -10%"), FLinearColor(0.28f, 0.30f, 0.36f, 1.0f),
				[this, Sys, PlotId]() { Sys->AdjustBusinessPriceMultiplier(PlotId, -0.10f); RebuildTabContents(); }));
			PriceRow->AddChildToWrapBox(MakeDynamicButton(TEXT("Price +10%"), FLinearColor(0.28f, 0.30f, 0.36f, 1.0f),
				[this, Sys, PlotId]() { Sys->AdjustBusinessPriceMultiplier(PlotId, 0.10f); RebuildTabContents(); }));
			PriceRow->AddChildToWrapBox(MakeDynamicButton(
				FString::Printf(TEXT("Co. Wallet $%lld (+1k)"), ActivePlot.Business.CompanyWalletCents / 100),
				FLinearColor(0.18f, 0.50f, 0.42f, 1.0f),
				[this, Sys, PlotId]() { Sys->DepositToCompanyWallet(PlotId, 100000); RebuildTabContents(); }));
			PriceRow->AddChildToWrapBox(MakeDynamicButton(TEXT("Draw -$1k"), FLinearColor(0.45f, 0.34f, 0.22f, 1.0f),
				[this, Sys, PlotId]() { Sys->WithdrawFromCompanyWallet(PlotId, 100000, true); RebuildTabContents(); }));

			// Specialized industry actions
			UWrapBox* SpecRow = WidgetTree->ConstructWidget<UWrapBox>();
			SpecRow->SetInnerSlotPadding(FVector2D(4.0f, 4.0f));
			DynamicListBox->AddChildToVerticalBox(SpecRow);
			switch (ActivePlot.Business.BusinessType)
			{
			case ECountyBusinessType::GasStation:
				SpecRow->AddChildToWrapBox(MakeDynamicButton(TEXT("Tanker +200L"), FLinearColor(0.84f, 0.36f, 0.12f, 1.0f),
					[this, Sys, PlotId]() { Sys->DeliverFuelTanker(PlotId, 200); RebuildTabContents(); }));
				SpecRow->AddChildToWrapBox(MakeDynamicButton(TEXT("Pump 40L"), FLinearColor(0.20f, 0.56f, 0.36f, 1.0f),
					[this, Sys, PlotId]() { Sys->DispenseFuelToVehicle(PlotId, 40, false); RebuildTabContents(); }));
				break;
			case ECountyBusinessType::CarDealership:
				SpecRow->AddChildToWrapBox(MakeDynamicButton(TEXT("Bay Repair / Warranty ($220)"), FLinearColor(0.20f, 0.48f, 0.72f, 1.0f),
					[this, Sys, PlotId]() { Sys->CreateAndCompleteVehicleRepair(PlotId, TEXT("Brake & Safety Inspection"), true); RebuildTabContents(); }));
				break;
			case ECountyBusinessType::Landlord:
				SpecRow->AddChildToWrapBox(MakeDynamicButton(TEXT("Sign Lease"), FLinearColor(0.18f, 0.56f, 0.36f, 1.0f),
					[this, Sys, PlotId]() { Sys->SignRentalLease(PlotId, TEXT("Cedar Household"), 52000, 52000); RebuildTabContents(); }));
				SpecRow->AddChildToWrapBox(MakeDynamicButton(TEXT("Collect Rent"), FLinearColor(0.22f, 0.48f, 0.72f, 1.0f),
					[this, Sys, PlotId, Per = ActivePlot.Business.RentPeriodsCollected + 1]() { Sys->CollectScheduledRent(PlotId, Per); RebuildTabContents(); }));
				break;
			case ECountyBusinessType::RealEstateBrokerage:
				SpecRow->AddChildToWrapBox(MakeDynamicButton(TEXT("List Property"), FLinearColor(0.18f, 0.56f, 0.36f, 1.0f),
					[this, Sys, PlotId]() { Sys->ListPropertyOnBrokerage(PlotId, 2900000, 500); RebuildTabContents(); }));
				SpecRow->AddChildToWrapBox(MakeDynamicButton(TEXT("Close Escrow"), FLinearColor(0.22f, 0.48f, 0.72f, 1.0f),
					[this, Sys, PlotId]() { Sys->ClosePropertyBrokerageSale(PlotId, TEXT("County Buyer")); RebuildTabContents(); }));
				break;
			case ECountyBusinessType::ContractorBuilder:
				SpecRow->AddChildToWrapBox(MakeDynamicButton(TEXT("Accept Bid"), FLinearColor(0.75f, 0.45f, 0.14f, 1.0f),
					[this, Sys, PlotId]() { Sys->AcceptConstructionBid(PlotId, TEXT("TPL_RetailStore"), 120000); RebuildTabContents(); }));
				SpecRow->AddChildToWrapBox(MakeDynamicButton(TEXT("Pass Inspection"), FLinearColor(0.20f, 0.58f, 0.36f, 1.0f),
					[this, Sys, PlotId]() { Sys->RunContractorCodeInspection(PlotId, true); RebuildTabContents(); }));
				break;
			case ECountyBusinessType::DoctorsOffice:
				SpecRow->AddChildToWrapBox(MakeDynamicButton(TEXT("Treat Patient (Consent +30 HP)"), FLinearColor(0.18f, 0.60f, 0.52f, 1.0f),
					[this, Sys, PlotId]() { Sys->CompleteClinicVisit(PlotId, GetOwningPlayerPawn(), true, true); RebuildTabContents(); }));
				break;
			case ECountyBusinessType::Arcade:
				SpecRow->AddChildToWrapBox(MakeDynamicButton(
					FString::Printf(TEXT("Play Arcade Cabinet (Hi:%d)"), ActivePlot.Business.ArcadeHighScore),
					FLinearColor(0.46f, 0.22f, 0.76f, 1.0f),
					[this, Sys, PlotId]() { Sys->OpenArcadeCabinetGame(PlotId, GetOwningPlayer()); }));
				break;
			default:
				break;
			}
		}

		AddRowHeader(TEXT("COUNTY SUPPORT OPERATORS · BANK, WAREHOUSE, CIVIC & POLICY"), FLinearColor(0.86f, 0.72f, 1.0f, 1.0f));
		UWrapBox* SupportRow = WidgetTree->ConstructWidget<UWrapBox>();
		SupportRow->SetInnerSlotPadding(FVector2D(4.0f, 4.0f));
		DynamicListBox->AddChildToVerticalBox(SupportRow);
		SupportRow->AddChildToWrapBox(MakeDynamicButton(TEXT("Bank Loan $5k"), FLinearColor(0.18f, 0.50f, 0.32f, 1.0f),
			[this, Sys]() { Sys->OriginateBusinessLoan(500000, 500); RebuildTabContents(); }));
		SupportRow->AddChildToWrapBox(MakeDynamicButton(TEXT("WH Receive +10"), FLinearColor(0.24f, 0.44f, 0.68f, 1.0f),
			[this, Sys]() { Sys->ReceiveWarehouseStock(TEXT("item.lumber"), 10); RebuildTabContents(); }));
		SupportRow->AddChildToWrapBox(MakeDynamicButton(TEXT("WH Dispatch"), FLinearColor(0.75f, 0.42f, 0.14f, 1.0f),
			[this, Sys, PlotId]() { Sys->DispatchWarehouseManifest(PlotId, TEXT("item.lumber"), 5); RebuildTabContents(); }));

		UWrapBox* CivicRow = WidgetTree->ConstructWidget<UWrapBox>();
		CivicRow->SetInnerSlotPadding(FVector2D(4.0f, 4.0f));
		DynamicListBox->AddChildToVerticalBox(CivicRow);
		CivicRow->AddChildToWrapBox(MakeDynamicButton(TEXT("Police Case"), FLinearColor(0.14f, 0.32f, 0.62f, 1.0f),
			[this, Sys, PlotId]() { Sys->RunPublicServiceAction(TEXT("Police"), PlotId, true); RebuildTabContents(); }));
		CivicRow->AddChildToWrapBox(MakeDynamicButton(TEXT("FBI Referral"), FLinearColor(0.18f, 0.24f, 0.52f, 1.0f),
			[this, Sys, PlotId]() { Sys->RunPublicServiceAction(TEXT("FBI"), PlotId, true); RebuildTabContents(); }));
		CivicRow->AddChildToWrapBox(MakeDynamicButton(TEXT("IRS Audit"), FLinearColor(0.32f, 0.34f, 0.48f, 1.0f),
			[this, Sys, PlotId]() { Sys->RunPublicServiceAction(TEXT("IRS"), PlotId, true); RebuildTabContents(); }));
		CivicRow->AddChildToWrapBox(MakeDynamicButton(
			Sys->GetWorldPolicy().bAllowRestrictedLab ? TEXT("Lab Policy: ON") : TEXT("Lab Policy: LAWFUL"),
			Sys->GetWorldPolicy().bAllowRestrictedLab ? FLinearColor(0.68f, 0.22f, 0.52f, 1.0f) : FLinearColor(0.28f, 0.32f, 0.36f, 1.0f),
			[this, Sys]() {
				FCountyWorldPolicyState P = Sys->GetWorldPolicy();
				P.bAllowRestrictedLab = !P.bAllowRestrictedLab;
				Sys->SetWorldPolicy(P);
				RebuildTabContents();
			}));

		AddRowHeader(TEXT("TOWN ECONOMY · NPC-RUN FIRMS (ACTIVE WHEN UNOWNED)"), FLinearColor(0.42f, 0.92f, 0.65f, 1.0f));
		for (const FCountyNpcTownFirm& Firm : Sys->GetNpcTownFirms())
		{
			const FString FirmId = Firm.FirmId;
			const ECountyBusinessType FirmType = Firm.BusinessType;
			UHorizontalBox* FRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			if (UVerticalBoxSlot* FS = DynamicListBox->AddChildToVerticalBox(FRow))
			{
				FS->SetPadding(FMargin(0.0f, 2.0f));
			}
			UTextBlock* FT = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			FT->SetText(FText::FromString(FString::Printf(
				TEXT("%s [%s] · Owner: %s · %s\nStaff: %d · Served: %d · Town Rev: $%lld · %s"),
				*Firm.FirmName,
				*UCountyConstructionSubsystem::GetBusinessDisplayName(FirmType),
				*Firm.OwnerNpcName,
				Firm.bNpcActivelyRunning ? TEXT("NPC ACTIVE") : TEXT("PLAYER OWNED SECTOR"),
				Firm.NpcStaffCount,
				Firm.DailyCustomersServed,
				Firm.DailyRevenueCents / 100,
				*Firm.SpecialtySummary)));
			FT->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 12));
			FT->SetAutoWrapText(true);
			FT->SetColorAndOpacity(FSlateColor(Firm.bNpcActivelyRunning ? FLinearColor(0.84f, 0.96f, 0.88f) : FLinearColor(0.55f, 0.78f, 1.0f)));
			if (UHorizontalBoxSlot* TS = FRow->AddChildToHorizontalBox(FT))
			{
				TS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				TS->SetVerticalAlignment(VAlign_Center);
			}
			const FString SupplyPrompt = Sys->GetNpcFirmSupplyPrompt(Firm);
			if (!SupplyPrompt.IsEmpty())
			{
				FRow->AddChildToHorizontalBox(MakeDynamicButton(
					SupplyPrompt,
					FLinearColor(0.18f, 0.54f, 0.42f, 1.0f),
					[this, Sys, FirmId]() { Sys->FulfillNpcFirmSupplyContract(FirmId); RebuildTabContents(); }));
			}
		}

		AddRowHeader(TEXT("CHOOSE / CONVERT BUSINESS TYPE (14 DOC TYPES)"), FLinearColor(0.98f, 0.78f, 0.28f, 1.0f));
		for (int32 b = 0; b < static_cast<int32>(ECountyBusinessType::Count); ++b)
		{
			const ECountyBusinessType BT = static_cast<ECountyBusinessType>(b);
			const bool bSelected = (CurType == BT);
			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			if (UVerticalBoxSlot* RS = DynamicListBox->AddChildToVerticalBox(Row))
			{
				RS->SetPadding(FMargin(0.0f, 2.0f));
			}
			UTextBlock* T = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			T->SetText(FText::FromString(FString::Printf(
				TEXT("%s [%s]"),
				*UCountyConstructionSubsystem::GetBusinessDisplayName(BT),
				*UCountyConstructionSubsystem::GetBusinessCategoryName(BT))));
			T->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 12));
			T->SetAutoWrapText(true);
			T->SetColorAndOpacity(FSlateColor(bSelected ? FLinearColor(0.35f, 1.0f, 0.55f) : FLinearColor::White));
			if (UHorizontalBoxSlot* TS = Row->AddChildToHorizontalBox(T))
			{
				TS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				TS->SetVerticalAlignment(VAlign_Center);
			}
			Row->AddChildToHorizontalBox(MakeDynamicButton(
				bSelected ? TEXT("SELECTED") : (ActivePlot.bOwned ? TEXT("Convert") : TEXT("Select")),
				bSelected ? FLinearColor(0.18f, 0.62f, 0.35f, 1.0f) : FLinearColor(0.20f, 0.36f, 0.56f, 1.0f),
				[this, Sys, PlotId, BT, bOwnedPlot = ActivePlot.bOwned]() {
					if (bOwnedPlot) Sys->SetPlotBusinessType(PlotId, BT);
					else Sys->SetPlotPendingBusinessType(PlotId, BT);
					RebuildTabContents();
				}));
		}
	}
	else if (CurrentTab == EPhoneTab::Employees)
	{
		const FString PlotId = ActivePlot.PlotId;
		AddRowHeader(FString::Printf(TEXT("ACTIVE STAFF ROSTER (%d HIRED · MORALE & PAY)"), Sys->GetHiredEmployees().Num()),
			FLinearColor(0.86f, 0.56f, 1.0f, 1.0f));

		if (Sys->GetHiredEmployees().Num() == 0)
		{
			UTextBlock* EmptyMsg = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			EmptyMsg->SetText(FText::FromString(TEXT("No employees hired yet. Buy a Plot ($10k) and hire any of the 24 roles below!")));
			EmptyMsg->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 12));
			EmptyMsg->SetAutoWrapText(true);
			EmptyMsg->SetColorAndOpacity(FSlateColor(FLinearColor(0.80f, 0.85f, 0.90f)));
			DynamicListBox->AddChildToVerticalBox(EmptyMsg);
		}
		else
		{
			DynamicListBox->AddChildToVerticalBox(MakeDynamicButton(
				TEXT("Run Payroll & Morale Check (+1 Sim Hour)"), FLinearColor(0.26f, 0.34f, 0.52f, 1.0f),
				[this, Sys]() { Sys->StepEmployeeMoraleAndPayroll(1.0f); RebuildTabContents(); }));
		}

		for (const FCountyEmployeeRecord& Emp : Sys->GetHiredEmployees())
		{
			const FString EmpId = Emp.EmployeeId;
			UTextBlock* Info = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Info->SetText(FText::FromString(FString::Printf(
				TEXT("%s · %s %s · Site: %s\nPay: $%lld/hr (Fair: $%lld/hr) · Skill: %d · Mood: %d%% [%s]"),
				*Emp.FullName,
				*UCountyConstructionSubsystem::GetEmployeeRankDisplayName(Emp.Rank),
				*UCountyConstructionSubsystem::GetEmployeeRoleDisplayName(Emp.Role),
				*Emp.AssignedPlotId,
				Emp.HourlyWageCents / 100,
				Emp.ExpectedWageCents / 100,
				Emp.Skill,
				Emp.Happiness,
				*Emp.MoodBanner)));
			Info->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 12));
			Info->SetAutoWrapText(true);
			Info->SetColorAndOpacity(FSlateColor(
				Emp.Happiness <= 25 ? FLinearColor(1.0f, 0.32f, 0.28f)
				: (Emp.Happiness >= 70 ? FLinearColor(0.45f, 0.96f, 0.55f) : FLinearColor(1.0f, 0.84f, 0.35f))));
			DynamicListBox->AddChildToVerticalBox(Info);

			UWrapBox* Controls = WidgetTree->ConstructWidget<UWrapBox>();
			Controls->SetInnerSlotPadding(FVector2D(4.0f, 4.0f));
			if (UVerticalBoxSlot* CS = DynamicListBox->AddChildToVerticalBox(Controls))
			{
				CS->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 8.0f));
			}
			Controls->AddChildToWrapBox(MakeDynamicButton(TEXT("Praise"), FLinearColor(0.20f, 0.62f, 0.34f, 1.0f),
				[this, Sys, EmpId]() { Sys->PraiseEmployee(EmpId); RebuildTabContents(); }));
			Controls->AddChildToWrapBox(MakeDynamicButton(TEXT("Promote"), FLinearColor(0.18f, 0.48f, 0.82f, 1.0f),
				[this, Sys, EmpId]() { Sys->PromoteEmployee(EmpId); RebuildTabContents(); }));
			Controls->AddChildToWrapBox(MakeDynamicButton(TEXT("Demote"), FLinearColor(0.66f, 0.38f, 0.14f, 1.0f),
				[this, Sys, EmpId]() { Sys->DemoteEmployee(EmpId); RebuildTabContents(); }));
			Controls->AddChildToWrapBox(MakeDynamicButton(TEXT("-$2/h"), FLinearColor(0.44f, 0.26f, 0.26f, 1.0f),
				[this, Sys, EmpId]() { Sys->AdjustEmployeeWage(EmpId, -200); RebuildTabContents(); }));
			Controls->AddChildToWrapBox(MakeDynamicButton(TEXT("+$2/h"), FLinearColor(0.24f, 0.48f, 0.28f, 1.0f),
				[this, Sys, EmpId]() { Sys->AdjustEmployeeWage(EmpId, 200); RebuildTabContents(); }));
			Controls->AddChildToWrapBox(MakeDynamicButton(TEXT("Fair Pay"), FLinearColor(0.28f, 0.44f, 0.56f, 1.0f),
				[this, Sys, EmpId]() { Sys->MatchEmployeeFairWage(EmpId); RebuildTabContents(); }));
			Controls->AddChildToWrapBox(MakeDynamicButton(TEXT("Mgr"), FLinearColor(0.42f, 0.32f, 0.68f, 1.0f),
				[this, Sys, EmpId]() { Sys->PromoteEmployeeToManager(EmpId); RebuildTabContents(); }));
			Controls->AddChildToWrapBox(MakeDynamicButton(TEXT("Fire"), FLinearColor(0.75f, 0.16f, 0.16f, 1.0f),
				[this, Sys, EmpId]() { Sys->FireEmployee(EmpId); RebuildTabContents(); }));
		}

		AddRowHeader(TEXT("CANDIDATE POOL · ALL 24 DESIGN-DOC EMPLOYEE TYPES"), FLinearColor(0.45f, 0.90f, 1.0f, 1.0f));
		for (const FCountyEmployeeRecord& Cand : Sys->GetCandidatePool())
		{
			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			if (UVerticalBoxSlot* RS = DynamicListBox->AddChildToVerticalBox(Row))
			{
				RS->SetPadding(FMargin(0.0f, 2.0f));
			}
			UTextBlock* Txt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Txt->SetText(FText::FromString(FString::Printf(
				TEXT("%s · %s (Skill %d · Expects $%lld/hr)"),
				*Cand.FullName,
				*UCountyConstructionSubsystem::GetEmployeeRoleDisplayName(Cand.Role),
				Cand.Skill,
				Cand.ExpectedWageCents / 100)));
			Txt->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 12));
			Txt->SetAutoWrapText(true);
			Txt->SetColorAndOpacity(FSlateColor(FLinearColor::White));
			if (UHorizontalBoxSlot* TS = Row->AddChildToHorizontalBox(Txt))
			{
				TS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				TS->SetVerticalAlignment(VAlign_Center);
			}
			const FString CandId = Cand.EmployeeId;
			Row->AddChildToHorizontalBox(MakeDynamicButton(
				TEXT("Hire -> Plot"),
				ActivePlot.bOwned ? FLinearColor(0.56f, 0.24f, 0.76f, 1.0f) : FLinearColor(0.32f, 0.32f, 0.36f, 1.0f),
				[this, Sys, CandId, PlotId]() { Sys->HireEmployee(CandId, PlotId); RebuildTabContents(); }));
		}
	}
	else if (CurrentTab == EPhoneTab::Dealership)
	{
		AddRowHeader(TEXT("Available vehicles"), FLinearColor(0.48f, 0.81f, 0.96f));
		for (const FCountyDealershipCarSpec& Car : Sys->GetDealershipCatalog())
		{
			if (!MatchesSearch(Car.DisplayName + TEXT(" ") + Car.Category))
			{
				continue;
			}
			++MatchingListings;
			const bool bOwned = Sys->GetOwnedVehicleIds().Contains(Car.CarId);
			FString LockReason;
			bool bIsErr = false;
			const bool bLocked = GetVehicleLockReason(*Sys, Prog, Car, LockReason, bIsErr);

			UBorder* Card = MakePhoneCard(*WidgetTree,
				bLocked ? PhoneCardLockedBg : PhoneCardBg,
				bOwned ? FLinearColor(0.24f, 0.72f, 0.44f, 0.70f)
					: (bLocked ? FLinearColor(0.42f, 0.24f, 0.18f, 0.65f) : FLinearColor(0.22f, 0.42f, 0.62f, 0.60f)));
			Card->SetRenderOpacity(bLocked ? 0.56f : 1.0f);
			DynamicListBox->AddChildToVerticalBox(Card)->SetPadding(FMargin(0.0f, 4.0f));

			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
			Card->SetContent(Row);
			Row->AddChildToHorizontalBox(MakeVisualBadge(
				ThumbAssetPath(Car.CarId), TEXT("CAR"), FLinearColor(0.12f, 0.22f, 0.36f), 88.0f, 56.0f, 8.0f))
				->SetPadding(FMargin(0.0f, 0.0f, 9.0f, 0.0f));

			UVerticalBox* InfoCol = WidgetTree->ConstructWidget<UVerticalBox>();
			if (UHorizontalBoxSlot* IS = Row->AddChildToHorizontalBox(InfoCol))
			{
				IS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				IS->SetVerticalAlignment(VAlign_Center);
			}
			InfoCol->AddChildToVerticalBox(MakePhoneText(*WidgetTree, FText::FromString(Car.DisplayName), 13, PhoneInk, true));
			InfoCol->AddChildToVerticalBox(MakePhoneText(*WidgetTree, FText::Format(
				NSLOCTEXT("CountyPhone", "VehicleListing", "{0} · {1} hp · {2}{3}{4}"), FText::FromString(Car.Category),
				FText::AsNumber(Car.Horsepower), FText::AsCurrencyBase(Car.PriceCents, TEXT("USD")),
				bOwned ? NSLOCTEXT("CountyPhone", "VehicleOwned", " · Owned") : FText::GetEmpty(),
				Car.bSpecialOrder ? NSLOCTEXT("CountyPhone", "VehicleSpecialOrder", " · Fleet") : FText::GetEmpty()), 10, PhoneMuted));
			if (bLocked)
			{
				InfoCol->AddChildToVerticalBox(MakeRequirementBadge(*WidgetTree, LockReason, bIsErr))
					->SetPadding(FMargin(0.0f, 3.0f, 0.0f, 0.0f));
			}

			FCountyMarketplaceRequest Request;
			Request.Kind = ECountyMarketplaceListingKind::Vehicle;
			Request.ListingId = Car.CarId;
			InfoCol->AddChildToVerticalBox(ReviewButton(bLocked ? TEXT("Locked") : TEXT("Review purchase"), MoveTemp(Request), bLocked, LockReason))
				->SetPadding(FMargin(0.0f, 5.0f, 0.0f, 0.0f));
		}
	}
	else if (CurrentTab == EPhoneTab::Catalog)
	{
		AddRowHeader(TEXT("County goods"), FLinearColor(0.91f, 0.71f, 0.84f));
		for (const FCountyCatalogItemSpec& Item : Sys->GetFullProductCatalog())
		{
			if (!MatchesSearch(Item.DisplayName + TEXT(" ") + Item.Category + TEXT(" ") + Item.Tags))
			{
				continue;
			}
			++MatchingListings;
			const int32 OwnedQuantity = Sys->GetOwnedCatalogInventory().FindRef(Item.ItemId);
			FString LockReason;
			bool bHardLock = false;
			bool bLocked = GetCatalogItemLockReason(*Sys, Item, LockReason, bHardLock);
			if (!bLocked && Sys->GetPlayerBalanceCents() < Item.UnitPriceCents)
			{
				bLocked = true;
				LockReason = FString::Printf(TEXT("Requires %s (have %s)"), *FormatUsd(Item.UnitPriceCents), *FormatUsd(Sys->GetPlayerBalanceCents()));
			}

			UBorder* Card = MakePhoneCard(*WidgetTree,
				bLocked ? PhoneCardLockedBg : PhoneCardBg,
				bLocked ? FLinearColor(0.42f, 0.22f, 0.24f, 0.65f) : FLinearColor(0.40f, 0.26f, 0.42f, 0.55f));
			Card->SetRenderOpacity(bLocked ? 0.55f : 1.0f);
			DynamicListBox->AddChildToVerticalBox(Card)->SetPadding(FMargin(0.0f, 4.0f));

			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
			Card->SetContent(Row);
			Row->AddChildToHorizontalBox(MakeVisualBadge(
				ThumbAssetPath(ItemThumbKey(Item.ItemId)), TEXT("ITEM"), FLinearColor(0.24f, 0.14f, 0.28f), 74.0f, 48.0f, 7.0f))
				->SetPadding(FMargin(0.0f, 0.0f, 9.0f, 0.0f));

			UVerticalBox* InfoCol = WidgetTree->ConstructWidget<UVerticalBox>();
			if (UHorizontalBoxSlot* IS = Row->AddChildToHorizontalBox(InfoCol))
			{
				IS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				IS->SetVerticalAlignment(VAlign_Center);
			}
			InfoCol->AddChildToVerticalBox(MakePhoneText(*WidgetTree, FText::FromString(Item.DisplayName), 13, PhoneInk, true));
			InfoCol->AddChildToVerticalBox(MakePhoneText(*WidgetTree, FText::Format(
				NSLOCTEXT("CountyPhone", "CatalogListing", "{0} · {1} / {2} · Owned {3}\n{4}"), FText::FromString(Item.Category),
				FText::AsCurrencyBase(Item.UnitPriceCents, TEXT("USD")), FText::FromString(Item.TradeUnit),
				FText::AsNumber(OwnedQuantity), FText::FromString(Item.Tags)), 10, PhoneMuted));
			if (bLocked)
			{
				InfoCol->AddChildToVerticalBox(MakeRequirementBadge(*WidgetTree, LockReason, bHardLock))
					->SetPadding(FMargin(0.0f, 3.0f, 0.0f, 0.0f));
			}

			FCountyMarketplaceRequest Request;
			Request.Kind = ECountyMarketplaceListingKind::CatalogItem;
			Request.ListingId = Item.ItemId;
			UWrapBox* PurchaseOptions = WidgetTree->ConstructWidget<UWrapBox>();
			PurchaseOptions->SetInnerSlotPadding(FVector2D(4.0f));
			InfoCol->AddChildToVerticalBox(PurchaseOptions)->SetPadding(FMargin(0.0f, 5.0f, 0.0f, 0.0f));
			PurchaseOptions->AddChildToWrapBox(ReviewButton(bLocked ? TEXT("Locked") : TEXT("Review ×1"), Request, bLocked, LockReason));
			Request.Quantity = 10;
			const bool bLock10 = bLocked || Sys->GetPlayerBalanceCents() < Item.UnitPriceCents * 10;
			const FString Reason10 = bLocked ? LockReason : FString::Printf(TEXT("Requires %s"), *FormatUsd(Item.UnitPriceCents * 10));
			PurchaseOptions->AddChildToWrapBox(ReviewButton(TEXT("Review ×10"), Request, bLock10, Reason10));
			if (ActivePlot.bOwned && UCountyConstructionSubsystem::IsMarketplaceDeliveryMaterial(Item.ItemId))
			{
				Request.DestinationPlotId = ActivePlot.PlotId;
				PurchaseOptions->AddChildToWrapBox(ReviewButton(TEXT("Deliver ×10"), MoveTemp(Request), bLock10, Reason10));
			}
		}
	}
	else if (CurrentTab == EPhoneTab::Plots)
	{
		AddRowHeader(TEXT("County development plots"), FLinearColor(0.48f, 0.88f, 0.65f));
		for (int32 Index = 0; Index < Sys->GetPlots().Num(); ++Index)
		{
			const FCountyPlotState& Plot = Sys->GetPlots()[Index];
			const ECountyBusinessType Business = Plot.bOwned ? Plot.Business.BusinessType : Plot.PendingBusinessType;
			const FString BusinessName = UCountyConstructionSubsystem::GetBusinessDisplayName(Business);
			if (!MatchesSearch(Plot.DisplayName + TEXT(" ") + Plot.ZoneType + TEXT(" ") + BusinessName))
			{
				continue;
			}
			++MatchingListings;

			FString PlotLockReason;
			bool bPlotHardLock = false;
			bool bPlotLocked = false;
			if (!Plot.bOwned)
			{
				if (Business == ECountyBusinessType::SynthesisLab && !Sys->GetWorldPolicy().bAllowRestrictedLab)
				{
					bPlotLocked = true;
					bPlotHardLock = true;
					PlotLockReason = TEXT("Locked: Restricted Lab policy disabled");
				}
				else if (Sys->GetPlayerBalanceCents() < Plot.PriceCents)
				{
					bPlotLocked = true;
					PlotLockReason = FString::Printf(TEXT("Requires %s (have %s)"), *FormatUsd(Plot.PriceCents), *FormatUsd(Sys->GetPlayerBalanceCents()));
				}
			}

			UBorder* Card = MakePhoneCard(*WidgetTree,
				bPlotLocked ? PhoneCardLockedBg : PhoneCardBg,
				Plot.bOwned ? FLinearColor(0.24f, 0.72f, 0.44f, 0.72f)
					: (bPlotLocked ? FLinearColor(0.42f, 0.24f, 0.18f, 0.65f) : FLinearColor(0.20f, 0.46f, 0.36f, 0.60f)));
			Card->SetRenderOpacity(bPlotLocked ? 0.58f : 1.0f);
			DynamicListBox->AddChildToVerticalBox(Card)->SetPadding(FMargin(0.0f, 4.0f));

			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
			Card->SetContent(Row);
			Row->AddChildToHorizontalBox(MakeVisualBadge(
				ThumbAssetPath(PlotThumbKey(Plot.PlotId)), TEXT("LOT"), FLinearColor(0.10f, 0.26f, 0.20f), 88.0f, 56.0f, 8.0f))
				->SetPadding(FMargin(0.0f, 0.0f, 9.0f, 0.0f));

			UVerticalBox* InfoCol = WidgetTree->ConstructWidget<UVerticalBox>();
			if (UHorizontalBoxSlot* IS = Row->AddChildToHorizontalBox(InfoCol))
			{
				IS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				IS->SetVerticalAlignment(VAlign_Center);
			}
			InfoCol->AddChildToVerticalBox(MakePhoneText(*WidgetTree, FText::FromString(Plot.DisplayName), 13, PhoneInk, true));
			const FText PriceOrStatus = Plot.bOwned
				? (Plot.bDeliveryBayUpgraded ? NSLOCTEXT("CountyPhone", "CoveredBay", "Owned · Covered bay")
					: NSLOCTEXT("CountyPhone", "BasicBay", "Owned · Basic pad"))
				: FText::AsCurrencyBase(Plot.PriceCents, TEXT("USD"));
			InfoCol->AddChildToVerticalBox(MakePhoneText(*WidgetTree, FText::Format(
				NSLOCTEXT("CountyPhone", "PlotListing", "{0} · {1}m×{2}m · {3}\n{4} · Stored {5}"),
				FText::FromString(Plot.ZoneType), FText::AsNumber(FMath::RoundToInt(Plot.SizeCm.X / 100.0)),
				FText::AsNumber(FMath::RoundToInt(Plot.SizeCm.Y / 100.0)), FText::FromString(BusinessName),
				PriceOrStatus, FText::AsNumber(Plot.MaterialStock.TotalUnits())), 10, PhoneMuted));
			if (bPlotLocked)
			{
				InfoCol->AddChildToVerticalBox(MakeRequirementBadge(*WidgetTree, PlotLockReason, bPlotHardLock))
					->SetPadding(FMargin(0.0f, 3.0f, 0.0f, 0.0f));
			}

			UWrapBox* PlotActions = WidgetTree->ConstructWidget<UWrapBox>();
			PlotActions->SetInnerSlotPadding(FVector2D(4.0f));
			InfoCol->AddChildToVerticalBox(PlotActions)->SetPadding(FMargin(0.0f, 5.0f, 0.0f, 0.0f));

			const FString PlotId = Plot.PlotId;
			if (!Plot.bOwned)
			{
				PlotActions->AddChildToWrapBox(MakeDynamicButton(TEXT("Change business"), PhoneButton, [this, Sys, PlotId, Business, Index]()
				{
					SelectedPlotIndex = Index;
					const int32 Next = (static_cast<int32>(Business) + 1) % static_cast<int32>(ECountyBusinessType::Count);
					Sys->SetPlotPendingBusinessType(PlotId, static_cast<ECountyBusinessType>(Next));
					RebuildTabContents();
				}));
				FCountyMarketplaceRequest Request;
				Request.Kind = ECountyMarketplaceListingKind::DevelopmentPlot;
				Request.ListingId = PlotId;
				Request.BusinessType = Business;
				PlotActions->AddChildToWrapBox(ReviewButton(bPlotLocked ? TEXT("Locked") : TEXT("Review purchase"), MoveTemp(Request), bPlotLocked, PlotLockReason));
			}
			else if (!Plot.bDeliveryBayUpgraded)
			{
				const bool bCanUpgradeBay = Sys->GetPlayerBalanceCents() >= 500000;
				if (!bCanUpgradeBay)
				{
					InfoCol->AddChildToVerticalBox(MakeRequirementBadge(*WidgetTree,
						FString::Printf(TEXT("Bay upgrade requires $5,000 (have %s)"), *FormatUsd(Sys->GetPlayerBalanceCents())), false))
						->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 0.0f));
				}
				UButton* UpgBtn = MakeDynamicButton(TEXT("Upgrade bay · $5,000"), FLinearColor(0.88f, 0.45f, 0.10f, 1.0f),
					[this, Sys, PlotId, Index]()
					{
						SelectedPlotIndex = Index;
						const bool bUpdated = Sys->UpgradeDeliveryBay(PlotId);
						SetFeedback(FText::FromString(Sys->GetLastStatusBanner()), bUpdated);
						RebuildTabContents();
					});
				UpgBtn->SetIsEnabled(bCanUpgradeBay);
				PlotActions->AddChildToWrapBox(UpgBtn);
			}
		}
	}
	else if (CurrentTab == EPhoneTab::Blueprints)
	{
		AddRowHeader(TEXT("BUILDING BLUEPRINTS (CON-04)"), FLinearColor(0.42f, 0.78f, 1.0f, 1.0f));
		const FString PlotId = ActivePlot.PlotId;
		UButton* SaveBtn = MakeDynamicButton(
			FString::Printf(TEXT("+ Save Current Structure on %s as Blueprint"), *ActivePlot.DisplayName),
			FLinearColor(0.22f, 0.50f, 0.80f, 1.0f),
			[this, Sys, PlotId]() {
				Sys->SavePlotAsBlueprint(PlotId, FString());
				RebuildTabContents();
			});
		SaveBtn->SetIsEnabled(ActivePlot.bOwned);
		DynamicListBox->AddChildToVerticalBox(SaveBtn)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));

		for (const FCountyBuildingTemplate& BP : Sys->GetBlueprints())
		{
			const FCountyMaterialCost BOM = UCountyConstructionSubsystem::ComputeTemplateMaterialCost(BP);
			bool bHasMaterials = ActivePlot.bOwned;
			if (bHasMaterials)
			{
				for (int32 mi = 0; mi < static_cast<int32>(ECountyMaterialType::Count); ++mi)
				{
					const ECountyMaterialType MT = static_cast<ECountyMaterialType>(mi);
					if (ActivePlot.MaterialStock.GetByType(MT) < BOM.GetByType(MT))
					{
						bHasMaterials = false;
						break;
					}
				}
			}

			UBorder* Card = MakePhoneCard(*WidgetTree,
				bHasMaterials ? PhoneCardBg : PhoneCardLockedBg,
				bHasMaterials ? FLinearColor(0.28f, 0.52f, 0.82f, 0.65f) : FLinearColor(0.32f, 0.28f, 0.36f, 0.55f));
			DynamicListBox->AddChildToVerticalBox(Card)->SetPadding(FMargin(0.0f, 4.0f));

			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
			Card->SetContent(Row);
			Row->AddChildToHorizontalBox(MakeVisualBadge(
				ThumbAssetPath(TEXT("blueprint_default")), TEXT("BP"), FLinearColor(0.10f, 0.20f, 0.42f), 74.0f, 48.0f, 7.0f))
				->SetPadding(FMargin(0.0f, 0.0f, 9.0f, 0.0f));

			UVerticalBox* InfoCol = WidgetTree->ConstructWidget<UVerticalBox>();
			if (UHorizontalBoxSlot* IS = Row->AddChildToHorizontalBox(InfoCol))
			{
				IS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				IS->SetVerticalAlignment(VAlign_Center);
			}
			InfoCol->AddChildToVerticalBox(MakePhoneText(*WidgetTree,
				FText::FromString(FString::Printf(TEXT("%s (%s)"), *BP.DisplayName, *BP.Category)), 12, PhoneInk, true));
			InfoCol->AddChildToVerticalBox(MakePhoneText(*WidgetTree,
				FText::FromString(FString::Printf(TEXT("%d mod · %d mach | C%d L%d F%d G%d Cl%d"),
					BP.Modules.Num(), BP.Machines.Num(),
					BOM.Concrete, BOM.Lumber, BOM.Fasteners, BOM.Glass, BOM.Cladding)), 10, PhoneMuted));
			if (!ActivePlot.bOwned)
			{
				InfoCol->AddChildToVerticalBox(MakeRequirementBadge(*WidgetTree, TEXT("Locked: Requires owned plot"), true))
					->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 0.0f));
			}
			else if (!bHasMaterials)
			{
				InfoCol->AddChildToVerticalBox(MakeRequirementBadge(*WidgetTree, TEXT("Missing materials — tap Order BOM"), false))
					->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 0.0f));
			}

			UWrapBox* BpBtns = WidgetTree->ConstructWidget<UWrapBox>();
			BpBtns->SetInnerSlotPadding(FVector2D(4.0f));
			InfoCol->AddChildToVerticalBox(BpBtns)->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 0.0f));
			const FString TId = BP.TemplateId;
			BpBtns->AddChildToWrapBox(MakeDynamicButton(TEXT("Order BOM"), FLinearColor(0.90f, 0.42f, 0.08f, 1.0f), [this, BOM, BP]() {
				CartMaterials = BOM;
				CartMachines.Reset();
				for (const FCountyTemplateMachineSpec& M : BP.Machines) CartMachines.Add(M.MachineKind);
				OpenApp(EPhoneTab::BuildMart);
				SetFeedback(NSLOCTEXT("CountyPhone", "BlueprintCart", "Blueprint materials added to your BuildMart cart."), true);
			}));
			UButton* BuildBtn = MakeDynamicButton(TEXT("Build Now"), FLinearColor(0.18f, 0.62f, 0.34f, 1.0f), [this, Sys, PlotId, TId]() {
				FString Reason;
				const bool bOk = Sys->ApplyBlueprintToPlot(PlotId, TId, Reason);
				SetFeedback(FText::FromString(Reason), bOk);
				RebuildTabContents();
			});
			BuildBtn->SetIsEnabled(bHasMaterials);
			BpBtns->AddChildToWrapBox(BuildBtn);
		}
	}
	else if (CurrentTab == EPhoneTab::Skills)
	{
		if (!Prog)
		{
			DynamicListBox->AddChildToVerticalBox(MakePhoneText(*WidgetTree,
				NSLOCTEXT("CountyPhone", "NoProgression", "Player progression system is unavailable in this world."), 13, PhoneMuted));
			return;
		}

		// Summary card: Perk points, total levels, wellness & respec
		const int32 AvailPts = Prog->GetAvailablePerkPoints();
		const int32 SpentPts = Prog->GetSpentPerkPoints();
		const int32 TotalLv = Prog->GetTotalSkillLevels();
		const float Wellness = Prog->GetOverallWellnessScore();
		UBorder* SummaryCard = MakePhoneCard(*WidgetTree, FLinearColor(0.06f, 0.10f, 0.18f), FLinearColor(0.32f, 0.56f, 0.92f, 0.72f), FMargin(10.0f, 8.0f));
		DynamicListBox->AddChildToVerticalBox(SummaryCard)->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 8.0f));
		UVerticalBox* SumBox = WidgetTree->ConstructWidget<UVerticalBox>();
		SummaryCard->SetContent(SumBox);
		SumBox->AddChildToVerticalBox(MakePhoneText(*WidgetTree,
			FText::FromString(FString::Printf(TEXT("Skill Points: %d available  ·  %d spent"), AvailPts, SpentPts)),
			14, PhoneWarnAmber, true));
		SumBox->AddChildToVerticalBox(MakePhoneText(*WidgetTree,
			FText::FromString(FString::Printf(TEXT("Total Skill Levels: %d / 200  ·  Wellness: %d%%"),
				TotalLv, FMath::RoundToInt(Wellness))), 11, PhoneInk));

		if (SpentPts > 0)
		{
			const int64 RespecFee = Prog->ComputeRespecFeeCents(false);
			FString RespecErr;
			const bool bCanRespec = Prog->CanRespecPerks(RespecErr) && (!Sys || Sys->GetPlayerBalanceCents() >= RespecFee);
			if (!bCanRespec && RespecErr.IsEmpty() && Sys)
			{
				RespecErr = FString::Printf(TEXT("Respec requires %s"), *FormatUsd(RespecFee));
			}
			UButton* RespecBtn = MakeDynamicButton(
				FString::Printf(TEXT("Respec All Perks (%s)"), *FormatUsd(RespecFee)),
				FLinearColor(0.46f, 0.24f, 0.20f),
				[this, Prog, Sys, RespecFee]()
				{
					const int64 Cash = Sys ? Sys->GetPlayerBalanceCents() : 0;
					const FCountyPerkRespecResult Result = Prog->RespecAllPerks(Cash, false);
					if (Result.bSuccess && Sys && Result.FeeCents > 0)
					{
						Sys->DebitPlayer(Result.FeeCents, TEXT("Perk Respec"));
					}
					SetFeedback(Result.bSuccess
						? FText::FromString(FString::Printf(TEXT("Refunded %d perk points (%d perks reset)."), Result.PerkPointsRefunded, Result.PerksRemoved))
						: FText::FromString(Result.FailureReason), Result.bSuccess);
					RebuildTabContents();
				});
			RespecBtn->SetIsEnabled(bCanRespec);
			if (!bCanRespec && !RespecErr.IsEmpty())
			{
				SumBox->AddChildToVerticalBox(MakeRequirementBadge(*WidgetTree, RespecErr, false))
					->SetPadding(FMargin(0.0f, 3.0f, 0.0f, 0.0f));
			}
			SumBox->AddChildToVerticalBox(RespecBtn)->SetPadding(FMargin(0.0f, 5.0f, 0.0f, 0.0f));
		}

		// Filter strip
		AddRowHeader(TEXT("10 CORE SKILLS (LEVEL 1–20)"), FLinearColor(0.48f, 0.82f, 1.0f));
		UWrapBox* FilterRow = WidgetTree->ConstructWidget<UWrapBox>();
		FilterRow->SetInnerSlotPadding(FVector2D(4.0f, 4.0f));
		DynamicListBox->AddChildToVerticalBox(FilterRow)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));
		UButton* AllBtn = MakeDynamicButton(SelectedSkillFilter == INDEX_NONE ? TEXT("[All Skills]") : TEXT("All Skills"),
			SelectedSkillFilter == INDEX_NONE ? FLinearColor(0.24f, 0.56f, 0.86f) : PhoneButton,
			[this]() { SelectedSkillFilter = INDEX_NONE; RebuildTabContents(); });
		FilterRow->AddChildToWrapBox(AllBtn);

		const TArray<FCountySkillDefinition> SkillDefs = Prog->GetAllSkillDefinitions();
		for (int32 s = 0; s < SkillDefs.Num(); ++s)
		{
			const FCountySkillDefinition& Def = SkillDefs[s];
			const FCountySkillProgress Progress = Prog->GetSkillProgress(Def.Skill);
			const int64 XpReq = UCountyPlayerProgressionSubsystem::GetXpRequiredForNextLevel(Progress.Level);
			const float XpAlpha = XpReq > 0 ? FMath::Clamp(static_cast<float>(Progress.CurrentLevelXp) / static_cast<float>(XpReq), 0.0f, 1.0f) : 1.0f;
			const FLinearColor Accent = GetSkillColor(Def.Skill);
			const bool bFocused = (SelectedSkillFilter == static_cast<int32>(Def.Skill));
			const int32 SpeedBonusPct = FMath::RoundToInt((1.0f - Prog->GetSkillWorkDurationMultiplier(Def.Skill)) * 100.0f);

			UBorder* SkillCard = MakePhoneCard(*WidgetTree,
				bFocused ? FLinearColor(0.06f, 0.12f, 0.22f) : PhoneCardBg,
				bFocused ? Accent : FLinearColor(Accent.R * 0.45f, Accent.G * 0.45f, Accent.B * 0.45f, 0.65f));
			DynamicListBox->AddChildToVerticalBox(SkillCard)->SetPadding(FMargin(0.0f, 3.0f));

			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
			SkillCard->SetContent(Row);
			Row->AddChildToHorizontalBox(MakeVisualBadge(
				FString(), GetSkillMonogram(Def.Skill), Accent * 0.65f, 38.0f, 38.0f, 9.0f))
				->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));

			UVerticalBox* InfoCol = WidgetTree->ConstructWidget<UVerticalBox>();
			if (UHorizontalBoxSlot* IS = Row->AddChildToHorizontalBox(InfoCol))
			{
				IS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				IS->SetVerticalAlignment(VAlign_Center);
			}
			InfoCol->AddChildToVerticalBox(MakePhoneText(*WidgetTree,
				FText::FromString(FString::Printf(TEXT("%s  ·  Lv %d / 20  [%s]"),
					*Def.DisplayName.ToString(), Progress.Level, GetMasteryLabel(Progress.MasteryRank))),
				12, PhoneInk, true));

			UProgressBar* XpBar = WidgetTree->ConstructWidget<UProgressBar>();
			XpBar->SetPercent(XpAlpha);
			XpBar->SetFillColorAndOpacity(Accent);
			FProgressBarStyle BarStyle;
			BarStyle.SetBackgroundImage(FSlateRoundedBoxBrush(FLinearColor(0.04f, 0.06f, 0.10f), 4.0f));
			BarStyle.SetFillImage(FSlateRoundedBoxBrush(FLinearColor::White, 4.0f));
			XpBar->SetWidgetStyle(BarStyle);
			USizeBox* BarSize = WidgetTree->ConstructWidget<USizeBox>();
			BarSize->SetHeightOverride(8.0f);
			BarSize->AddChild(XpBar);
			InfoCol->AddChildToVerticalBox(BarSize)->SetPadding(FMargin(0.0f, 3.0f, 0.0f, 2.0f));

			const FString XpText = XpReq > 0
				? FString::Printf(TEXT("%lld / %lld XP  ·  %s/%s  ·  -%d%% time"),
					Progress.CurrentLevelXp, XpReq, GetRpgStatLabel(Def.PrimaryStat), GetRpgStatLabel(Def.SecondaryStat), SpeedBonusPct)
				: FString::Printf(TEXT("MAX LEVEL  ·  %s/%s  ·  -%d%% time"),
					GetRpgStatLabel(Def.PrimaryStat), GetRpgStatLabel(Def.SecondaryStat), SpeedBonusPct);
			InfoCol->AddChildToVerticalBox(MakePhoneText(*WidgetTree, FText::FromString(XpText), 9, PhoneMuted));

			const int32 SkillIdx = static_cast<int32>(Def.Skill);
			UButton* FocusBtn = MakeDynamicButton(bFocused ? TEXT("Shown") : TEXT("Tree"),
				bFocused ? Accent * 0.65f : PhoneButton,
				[this, SkillIdx, bFocused]() { SelectedSkillFilter = bFocused ? INDEX_NONE : SkillIdx; RebuildTabContents(); });
			if (UHorizontalBoxSlot* BS = Row->AddChildToHorizontalBox(FocusBtn))
			{
				BS->SetVerticalAlignment(VAlign_Center);
				BS->SetPadding(FMargin(6.0f, 0.0f, 0.0f, 0.0f));
			}
		}

		// Interactive Perk / Skill Tree
		AddRowHeader(TEXT("SKILL TREE & UNLOCKABLE PERKS"), FLinearColor(0.56f, 0.94f, 0.72f));
		for (const FCountySkillDefinition& Def : SkillDefs)
		{
			if (SelectedSkillFilter != INDEX_NONE && SelectedSkillFilter != static_cast<int32>(Def.Skill))
			{
				continue;
			}
			TArray<FCountyPerkDefinition> Perks = Prog->GetPerksForSkill(Def.Skill);
			if (Perks.IsEmpty())
			{
				continue;
			}
			Perks.Sort([](const FCountyPerkDefinition& A, const FCountyPerkDefinition& B)
			{
				return A.Tier != B.Tier ? A.Tier < B.Tier : A.RequiredSkillLevel < B.RequiredSkillLevel;
			});

			const FLinearColor Accent = GetSkillColor(Def.Skill);
			DynamicListBox->AddChildToVerticalBox(MakePhoneText(*WidgetTree,
				FText::FromString(FString::Printf(TEXT("%s Branch (Lv %d)"), *Def.DisplayName.ToString(), Prog->GetSkillLevel(Def.Skill))),
				12, Accent, true))->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 3.0f));

			for (const FCountyPerkDefinition& Perk : Perks)
			{
				const bool bUnlocked = Prog->IsPerkUnlocked(Perk.PerkId);
				FString LockReason;
				const bool bCanUnlock = !bUnlocked && Prog->CanUnlockPerk(Perk.PerkId, LockReason);

				const FLinearColor BorderColor = bUnlocked
					? FLinearColor(0.24f, 0.82f, 0.50f, 0.85f)
					: (bCanUnlock ? FLinearColor(0.32f, 0.68f, 0.98f, 0.85f) : FLinearColor(0.32f, 0.24f, 0.24f, 0.55f));
				UBorder* PerkCard = MakePhoneCard(*WidgetTree,
					bUnlocked ? FLinearColor(0.04f, 0.14f, 0.09f) : (bCanUnlock ? FLinearColor(0.05f, 0.10f, 0.19f) : PhoneCardLockedBg),
					BorderColor, FMargin(8.0f, 6.0f));
				PerkCard->SetRenderOpacity((bUnlocked || bCanUnlock) ? 1.0f : 0.58f);
				DynamicListBox->AddChildToVerticalBox(PerkCard)->SetPadding(FMargin(FMath::Max(0, Perk.Tier - 1) * 10.0f, 2.0f, 0.0f, 2.0f));

				UHorizontalBox* PRow = WidgetTree->ConstructWidget<UHorizontalBox>();
				PerkCard->SetContent(PRow);
				UVerticalBox* PInfo = WidgetTree->ConstructWidget<UVerticalBox>();
				if (UHorizontalBoxSlot* PIS = PRow->AddChildToHorizontalBox(PInfo))
				{
					PIS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
					PIS->SetVerticalAlignment(VAlign_Center);
				}

				const FString TierPrefix = FString::Printf(TEXT("T%d · %s"), Perk.Tier, *Perk.DisplayName.ToString());
				PInfo->AddChildToVerticalBox(MakePhoneText(*WidgetTree, FText::FromString(TierPrefix), 11,
					bUnlocked ? PhoneOkGreen : PhoneInk, true));
				PInfo->AddChildToVerticalBox(MakePhoneText(*WidgetTree, Perk.Description, 10, PhoneMuted));

				FString PrereqLine = FString::Printf(TEXT("Req: %s Lv %d · %d pt"),
					*Def.DisplayName.ToString(), Perk.RequiredSkillLevel, Perk.PerkPointCost);
				if (!Perk.PrerequisitePerkId.IsNone())
				{
					FCountyPerkDefinition PrereqDef;
					if (Prog->GetPerkDefinition(Perk.PrerequisitePerkId, PrereqDef))
					{
						PrereqLine += FString::Printf(TEXT(" · Prereq: %s"), *PrereqDef.DisplayName.ToString());
					}
				}
				if (bUnlocked)
				{
					PInfo->AddChildToVerticalBox(MakePhoneText(*WidgetTree, FText::FromString(TEXT("UNLOCKED")), 9, PhoneOkGreen, true))
						->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 0.0f));
				}
				else if (!bCanUnlock)
				{
					PInfo->AddChildToVerticalBox(MakeRequirementBadge(*WidgetTree,
						LockReason.IsEmpty() ? PrereqLine : LockReason, true))
						->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 0.0f));
				}
				else
				{
					PInfo->AddChildToVerticalBox(MakePhoneText(*WidgetTree, FText::FromString(PrereqLine), 9, FLinearColor(0.56f, 0.80f, 1.0f)));
				}

				if (!bUnlocked)
				{
					const FName PerkId = Perk.PerkId;
					const FString PerkTitle = Perk.DisplayName.ToString();
					UButton* UnlockBtn = MakeDynamicButton(
						bCanUnlock ? FString::Printf(TEXT("Unlock\n(%d pt)"), Perk.PerkPointCost) : TEXT("Locked"),
						bCanUnlock ? FLinearColor(0.18f, 0.56f, 0.88f) : FLinearColor(0.15f, 0.17f, 0.21f),
						[this, Prog, PerkId, PerkTitle]()
						{
							FString Err;
							const bool bOk = Prog->UnlockPerk(PerkId, Err);
							SetFeedback(bOk
								? FText::FromString(FString::Printf(TEXT("Unlocked perk: %s"), *PerkTitle))
								: FText::FromString(Err), bOk);
							RebuildTabContents();
						});
					UnlockBtn->SetIsEnabled(bCanUnlock);
					if (UHorizontalBoxSlot* PBS = PRow->AddChildToHorizontalBox(UnlockBtn))
					{
						PBS->SetVerticalAlignment(VAlign_Center);
						PBS->SetPadding(FMargin(6.0f, 0.0f, 0.0f, 0.0f));
					}
				}
			}
		}
	}
	else // Orders & Wallet Ledger
	{
		AddRowHeader(TEXT("Deliveries"), FLinearColor(0.98f, 0.72f, 0.25f, 1.0f));
		DeliveryStatusText = MakePhoneText(*WidgetTree, FText::GetEmpty(), 12, PhoneInk);
		DynamicListBox->AddChildToVerticalBox(DeliveryStatusText);
		RefreshUI();

		AddRowHeader(TEXT("Marketplace orders"), FLinearColor(0.98f, 0.72f, 0.25f, 1.0f));
		TArray<FText> ConfirmedOrders;
		for (const TPair<FGuid, FCountyMarketplaceCompletedOrder>& Entry : Sys->GetMarketplaceOrderHistory())
		{
			const FCountyMarketplaceCompletedOrder& Order = Entry.Value;
			if (Order.TotalCents > 0)
			{
				ConfirmedOrders.Add(FText::Format(NSLOCTEXT("CountyPhone", "OrderHistory", "{0} ×{1}  ·  {2}\n{3}"),
					FText::FromString(Order.Title), FText::AsNumber(Order.Request.Quantity),
					FText::AsCurrencyBase(Order.TotalCents, TEXT("USD")), FText::FromString(Order.DestinationLabel)));
			}
		}
		ConfirmedOrders.Sort([](const FText& Left, const FText& Right) { return Left.CompareTo(Right) < 0; });
		for (const FText& OrderText : ConfirmedOrders)
		{
			DynamicListBox->AddChildToVerticalBox(MakePhoneText(*WidgetTree, OrderText, 12, PhoneInk))
				->SetPadding(FMargin(0.0f, 3.0f));
		}
		if (ConfirmedOrders.IsEmpty())
		{
			DynamicListBox->AddChildToVerticalBox(MakePhoneText(*WidgetTree,
				NSLOCTEXT("CountyPhone", "NoOrders", "No marketplace purchases yet."), 12, PhoneMuted));
		}
		AddRowHeader(TEXT("Transaction ledger"), FLinearColor(0.65f, 0.88f, 1.0f, 1.0f));
		for (const FString& Entry : Sys->GetTransactionLog())
		{
			UTextBlock* T = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			T->SetText(FText::FromString(Entry));
			T->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 12));
			T->SetAutoWrapText(true);
			T->SetColorAndOpacity(FSlateColor(FLinearColor(0.85f, 0.90f, 0.95f)));
			DynamicListBox->AddChildToVerticalBox(T);
		}
	}

	if (IsSearchable() && MatchingListings == 0)
	{
		DynamicListBox->AddChildToVerticalBox(MakePhoneText(*WidgetTree,
			NSLOCTEXT("CountyPhone", "NoResults", "No matching listings."), 14, PhoneMuted));
	}
	if (CartSummaryText)
	{
		CartSummaryText->SetText(FText::Format(NSLOCTEXT("CountyPhone", "CartSummary", "{0} units  ·  {1} machines  ·  {2}"),
			FText::AsNumber(CartMaterials.TotalUnits()), FText::AsNumber(CartMachines.Num()),
			FText::AsCurrencyBase(CalculateCartTotal(), TEXT("USD"))));
	}
}
