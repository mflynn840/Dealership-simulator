// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyBuildModeWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Construction/CountyBuildActors.h"
#include "Construction/CountyConstructionSubsystem.h"
#include "Construction/CountyPhoneActionHelper.h"
#include "Engine/World.h"
#include "Styling/CoreStyle.h"

void UCountyBuildModeWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildWidgetTree();
	RefreshState();
}

void UCountyBuildModeWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	Accum += InDeltaTime;
	if (Accum >= 0.12f)
	{
		Accum = 0.0f;
		RefreshState();
	}
}

void UCountyBuildModeWidget::BuildWidgetTree()
{
	if (!WidgetTree) return;
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("BuildRoot"));
	WidgetTree->RootWidget = Root;

	// Ghost validity banner near bottom center
	UBorder* GhostBannerBg = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	GhostBannerBg->SetBrushColor(FLinearColor(0.05f, 0.08f, 0.12f, 0.86f));
	GhostBannerBg->SetPadding(FMargin(14.0f, 8.0f));
	UCanvasPanelSlot* BannerSlot = Root->AddChildToCanvas(GhostBannerBg);
	BannerSlot->SetAnchors(FAnchors(0.5f, 1.0f));
	BannerSlot->SetAlignment(FVector2D(0.5f, 1.0f));
	BannerSlot->SetPosition(FVector2D(0.0f, -150.0f));
	BannerSlot->SetAutoSize(true);

	UVerticalBox* BannerCol = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	GhostBannerBg->SetContent(BannerCol);

	GhostBannerText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	GhostBannerText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 14));
	GhostBannerText->SetJustification(ETextJustify::Center);
	BannerCol->AddChildToVerticalBox(GhostBannerText);

	StockpileText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	StockpileText->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 11));
	StockpileText->SetColorAndOpacity(FSlateColor(FLinearColor(0.85f, 0.92f, 1.0f)));
	StockpileText->SetJustification(ETextJustify::Center);
	BannerCol->AddChildToVerticalBox(StockpileText);

	ControlsHintText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	ControlsHintText->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 10));
	ControlsHintText->SetColorAndOpacity(FSlateColor(FLinearColor(0.75f, 0.82f, 0.90f)));
	ControlsHintText->SetJustification(ETextJustify::Center);
	ControlsHintText->SetText(FText::FromString(
		TEXT("[LMB] Place · [ [ / ] ] Item · [R] Rotate · [Y] Style · [F] Finish Framing · [Q/Z] Floor · [H] Cursor · [X] Salvage · [B] Exit")));
	BannerCol->AddChildToVerticalBox(ControlsHintText);

	// Left Palette Panel (Pieces, Custom Finishes & Machines!)
	UBorder* LeftPanel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	LeftPanel->SetBrushColor(FLinearColor(0.05f, 0.07f, 0.11f, 0.88f));
	LeftPanel->SetPadding(FMargin(8.0f));
	UCanvasPanelSlot* LeftSlot = Root->AddChildToCanvas(LeftPanel);
	LeftSlot->SetAnchors(FAnchors(0.0f, 0.5f));
	LeftSlot->SetAlignment(FVector2D(0.0f, 0.5f));
	LeftSlot->SetPosition(FVector2D(18.0f, 0.0f));
	LeftSlot->SetSize(FVector2D(265.0f, 520.0f));

	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	LeftPanel->SetContent(Scroll);
	PaletteBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Scroll->AddChild(PaletteBox);

	RebuildButtons();
}

void UCountyBuildModeWidget::RebuildButtons()
{
	if (!PaletteBox || !WidgetTree) return;
	PaletteBox->ClearChildren();
	ActionRefs.Reset();
	UCountyConstructionSubsystem* Sys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr;
	if (!Sys) return;

	auto AddBtn = [&](const FString& Label, const FLinearColor Bg, TFunction<void()> Fn)
	{
		UButton* B = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		B->SetBackgroundColor(Bg);
		UTextBlock* T = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		T->SetText(FText::FromString(Label));
		T->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 9));
		T->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		B->AddChild(T);
		UCountyUiClickAction* Action = NewObject<UCountyUiClickAction>(this);
		Action->OnAction = MoveTemp(Fn);
		ActionRefs.Add(Action);
		B->OnClicked.AddDynamic(Action, &UCountyUiClickAction::Invoke);
		PaletteBox->AddChildToVerticalBox(B);
	};

	auto AddHdr = [&](const FString& Title)
	{
		UTextBlock* H = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		H->SetText(FText::FromString(Title));
		H->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 10));
		H->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.72f, 0.24f)));
		PaletteBox->AddChildToVerticalBox(H);
	};

	AddHdr(TEXT("STRUCTURAL PIECES (2m GRID)"));
	for (int32 i = 0; i <= static_cast<int32>(ECountyBuildPieceKind::Fence); ++i)
	{
		const ECountyBuildPieceKind K = static_cast<ECountyBuildPieceKind>(i);
		const bool bSel = !Sys->IsPlacingMachine() && Sys->GetSelectedPieceKind() == K;
		AddBtn(
			UCountyConstructionSubsystem::GetPieceDisplayName(K),
			bSel ? FLinearColor(0.92f, 0.42f, 0.08f, 1.0f) : FLinearColor(0.16f, 0.20f, 0.26f, 1.0f),
			[this, Sys, K]() { Sys->SelectPieceKind(K); RebuildButtons(); RefreshState(); });
	}

	AddHdr(TEXT("MACHINES & DRUG OPS EQUIPMENT"));
	for (int32 m = 0; m <= static_cast<int32>(ECountyMachineKind::AirScrubber); ++m)
	{
		const ECountyMachineKind MK = static_cast<ECountyMachineKind>(m);
		const bool bSel = Sys->IsPlacingMachine() && Sys->GetSelectedMachineKind() == MK;
		AddBtn(
			ACountyPlacedMachine::GetMachineDisplayName(MK),
			bSel ? FLinearColor(0.58f, 0.20f, 0.78f, 1.0f) : FLinearColor(0.16f, 0.22f, 0.28f, 1.0f),
			[this, Sys, MK]() { Sys->SelectMachineKind(MK); RebuildButtons(); RefreshState(); });
	}
}

void UCountyBuildModeWidget::RefreshState()
{
	const UCountyConstructionSubsystem* Sys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr;
	if (!Sys) return;

	if (GhostBannerText)
	{
		GhostBannerText->SetColorAndOpacity(FSlateColor(
			Sys->IsGhostValid() ? FLinearColor(0.28f, 0.98f, 0.45f) : FLinearColor(1.0f, 0.35f, 0.28f)));
		GhostBannerText->SetText(FText::FromString(FString::Printf(
			TEXT("%s   |   Level %d · Rot %d° · Finish: %s"),
			*Sys->GetGhostReason(),
			Sys->GetCurrentFloorLevel(),
			Sys->GetCurrentRotationDeg(),
			*UCountyConstructionSubsystem::GetFinishDisplayName(Sys->GetSelectedFinishStyle()))));
	}
	if (StockpileText)
	{
		const FCountyPlotState* Plot = Sys->FindPlotById(Sys->GetActiveBuildPlotId());
		if (Plot)
		{
			StockpileText->SetText(FText::FromString(FString::Printf(
				TEXT("%s Stock -> Conc:%d  Lum:%d  Steel:%d  Fast:%d  Glass:%d  Clad:%d"),
				*Plot->DisplayName,
				Plot->MaterialStock.Concrete, Plot->MaterialStock.Lumber, Plot->MaterialStock.Steel,
				Plot->MaterialStock.Fasteners, Plot->MaterialStock.Glass, Plot->MaterialStock.Cladding)));
		}
		else
		{
			StockpileText->SetText(FText::FromString(TEXT("Move onto an owned plot or open Phone [P] -> Plots $10k")));
		}
	}
}
