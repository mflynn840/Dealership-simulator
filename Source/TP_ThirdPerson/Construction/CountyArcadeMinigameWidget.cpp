// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyArcadeMinigameWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Construction/CountyConstructionSubsystem.h"
#include "Engine/World.h"
#include "Styling/CoreStyle.h"

void UCountyArcadeMinigameWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	GridCells.Init(0, NumCols * NumRows);
	BuildUI();
}

void UCountyArcadeMinigameWidget::StartSession(const FString& InPlotId, const int32 InPreviousHighScore)
{
	PlotId = InPlotId;
	HighScore = InPreviousHighScore;
	Score = 0;
	Lives = 3;
	PlayerLane = 2;
	SessionTimeLeft = 20.0f;
	TickAccum = 0.0f;
	bSessionEnded = false;
	GridCells.Init(0, NumCols * NumRows);
	RefreshGridVisuals();
}

void UCountyArcadeMinigameWidget::BuildUI()
{
	if (!WidgetTree) return;
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("ArcadeRoot"));
	WidgetTree->RootWidget = Root;

	UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Frame->SetBrushColor(FLinearColor(0.05f, 0.04f, 0.14f, 0.96f));
	Frame->SetPadding(FMargin(18.0f));
	UCanvasPanelSlot* FrameSlot = Root->AddChildToCanvas(Frame);
	FrameSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	FrameSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	FrameSlot->SetSize(FVector2D(460.0f, 520.0f));

	UVerticalBox* VBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Frame->SetContent(VBox);

	HeaderText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	HeaderText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 14));
	HeaderText->SetColorAndOpacity(FSlateColor(FLinearColor(0.25f, 0.92f, 1.0f)));
	HeaderText->SetJustification(ETextJustify::Center);
	HeaderText->SetText(FText::FromString(TEXT("ENTERPRISE ARCADE · COUNTY DASH")));
	VBox->AddChildToVerticalBox(HeaderText);

	StatusText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	StatusText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 11));
	StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.85f, 0.35f)));
	StatusText->SetJustification(ETextJustify::Center);
	if (UVerticalBoxSlot* SS = VBox->AddChildToVerticalBox(StatusText))
	{
		SS->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 10.0f));
	}

	UUniformGridPanel* Grid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass());
	Grid->SetSlotPadding(FMargin(3.0f));
	if (UVerticalBoxSlot* GS = VBox->AddChildToVerticalBox(Grid))
	{
		GS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	CellBorders.Reset();
	CellLabels.Reset();
	for (int32 r = 0; r < NumRows; ++r)
	{
		for (int32 c = 0; c < NumCols; ++c)
		{
			UBorder* Cell = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			Cell->SetBrushColor(FLinearColor(0.10f, 0.12f, 0.22f, 1.0f));
			Cell->SetHorizontalAlignment(HAlign_Center);
			Cell->SetVerticalAlignment(VAlign_Center);
			UTextBlock* Lbl = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Lbl->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 15));
			Lbl->SetJustification(ETextJustify::Center);
			Cell->SetContent(Lbl);
			Grid->AddChildToUniformGrid(Cell, r, c);
			CellBorders.Add(Cell);
			CellLabels.Add(Lbl);
		}
	}

	UHorizontalBox* Controls = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* CS = VBox->AddChildToVerticalBox(Controls))
	{
		CS->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 0.0f));
	}

	auto MakeCtrlBtn = [&](const FString& Txt, const FLinearColor Col) -> UButton*
	{
		UButton* B = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		B->SetBackgroundColor(Col);
		UTextBlock* T = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		T->SetText(FText::FromString(Txt));
		T->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 12));
		T->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		T->SetJustification(ETextJustify::Center);
		B->AddChild(T);
		if (UHorizontalBoxSlot* HS = Controls->AddChildToHorizontalBox(B))
		{
			HS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			HS->SetPadding(FMargin(4.0f, 0.0f));
		}
		return B;
	};

	UButton* LeftBtn = MakeCtrlBtn(TEXT("< LEFT [A]"), FLinearColor(0.18f, 0.42f, 0.72f));
	LeftBtn->OnClicked.AddDynamic(this, &UCountyArcadeMinigameWidget::OnLeftClicked);

	UButton* RightBtn = MakeCtrlBtn(TEXT("RIGHT [D] >"), FLinearColor(0.18f, 0.42f, 0.72f));
	RightBtn->OnClicked.AddDynamic(this, &UCountyArcadeMinigameWidget::OnRightClicked);

	UButton* ExitBtn = MakeCtrlBtn(TEXT("EXIT"), FLinearColor(0.66f, 0.18f, 0.18f));
	ExitBtn->OnClicked.AddDynamic(this, &UCountyArcadeMinigameWidget::OnCloseClicked);
}

void UCountyArcadeMinigameWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (bSessionEnded) return;

	SessionTimeLeft = FMath::Max(0.0f, SessionTimeLeft - InDeltaTime);
	if (SessionTimeLeft <= 0.0f)
	{
		FinishGame();
		return;
	}

	TickAccum += InDeltaTime;
	if (TickAccum >= 0.45f)
	{
		TickAccum = 0.0f;
		// Shift rows down
		for (int32 r = NumRows - 1; r > 0; --r)
		{
			for (int32 c = 0; c < NumCols; ++c)
			{
				GridCells[r * NumCols + c] = GridCells[(r - 1) * NumCols + c];
			}
		}
		for (int32 c = 0; c < NumCols; ++c)
		{
			const int32 Roll = FMath::RandRange(0, 9);
			GridCells[c] = (Roll == 0 || Roll == 1) ? 1 : ((Roll == 2 || Roll == 3) ? 2 : 0);
		}
		// Check bottom row collision with player
		const int32 BottomCell = GridCells[(NumRows - 1) * NumCols + PlayerLane];
		if (BottomCell == 1)
		{
			Score += 100;
			GridCells[(NumRows - 1) * NumCols + PlayerLane] = 0;
		}
		else if (BottomCell == 2)
		{
			Lives = FMath::Max(0, Lives - 1);
			GridCells[(NumRows - 1) * NumCols + PlayerLane] = 0;
			if (Lives <= 0)
			{
				FinishGame();
				return;
			}
		}
		RefreshGridVisuals();
	}
}

FReply UCountyArcadeMinigameWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::A || Key == EKeys::Left)
	{
		MovePlayerLane(-1);
		return FReply::Handled();
	}
	if (Key == EKeys::D || Key == EKeys::Right)
	{
		MovePlayerLane(1);
		return FReply::Handled();
	}
	if (Key == EKeys::Escape)
	{
		OnCloseClicked();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UCountyArcadeMinigameWidget::MovePlayerLane(const int32 Delta)
{
	if (bSessionEnded) return;
	PlayerLane = FMath::Clamp(PlayerLane + Delta, 0, NumCols - 1);
	RefreshGridVisuals();
}

void UCountyArcadeMinigameWidget::RefreshGridVisuals()
{
	if (StatusText)
	{
		StatusText->SetText(FText::FromString(FString::Printf(
			TEXT("SCORE: %d  ·  HIGH: %d  ·  LIVES: %d  ·  TIME: %.0fs%s"),
			Score, FMath::Max(HighScore, Score), Lives, SessionTimeLeft,
			bSessionEnded ? TEXT("  [GAME OVER]") : TEXT(""))));
	}
	for (int32 r = 0; r < NumRows; ++r)
	{
		for (int32 c = 0; c < NumCols; ++c)
		{
			const int32 Idx = r * NumCols + c;
			if (!CellBorders.IsValidIndex(Idx) || !CellLabels.IsValidIndex(Idx)) continue;
			const bool bIsPlayer = (r == NumRows - 1 && c == PlayerLane);
			const int32 Val = GridCells[Idx];
			if (bIsPlayer)
			{
				CellBorders[Idx]->SetBrushColor(FLinearColor(0.16f, 0.72f, 0.42f, 1.0f));
				CellLabels[Idx]->SetText(FText::FromString(TEXT("P")));
				CellLabels[Idx]->SetColorAndOpacity(FSlateColor(FLinearColor::White));
			}
			else if (Val == 1)
			{
				CellBorders[Idx]->SetBrushColor(FLinearColor(0.45f, 0.38f, 0.10f, 1.0f));
				CellLabels[Idx]->SetText(FText::FromString(TEXT("*")));
				CellLabels[Idx]->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.90f, 0.25f)));
			}
			else if (Val == 2)
			{
				CellBorders[Idx]->SetBrushColor(FLinearColor(0.48f, 0.12f, 0.14f, 1.0f));
				CellLabels[Idx]->SetText(FText::FromString(TEXT("X")));
				CellLabels[Idx]->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.35f, 0.35f)));
			}
			else
			{
				CellBorders[Idx]->SetBrushColor(FLinearColor(0.10f, 0.12f, 0.22f, 1.0f));
				CellLabels[Idx]->SetText(FText::GetEmpty());
			}
		}
	}
}

void UCountyArcadeMinigameWidget::FinishGame()
{
	bSessionEnded = true;
	if (UCountyConstructionSubsystem* Sys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr)
	{
		Sys->RecordArcadeScore(PlotId, Score);
	}
	RefreshGridVisuals();
	OnFinished.Broadcast(Score);
}

void UCountyArcadeMinigameWidget::OnLeftClicked() { MovePlayerLane(-1); }
void UCountyArcadeMinigameWidget::OnRightClicked() { MovePlayerLane(1); }
void UCountyArcadeMinigameWidget::OnCloseClicked()
{
	if (!bSessionEnded) FinishGame();
	RemoveFromParent();
}
