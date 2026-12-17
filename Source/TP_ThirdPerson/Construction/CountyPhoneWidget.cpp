// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyPhoneWidget.h"
#include "Quests/CountyQuestSubsystem.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Construction/CountyBuildActors.h"
#include "Construction/CountyConstructionSubsystem.h"
#include "Construction/CountyPhoneActionHelper.h"
#include "Engine/World.h"
#include "Styling/CoreStyle.h"

void UCountyPhoneWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildWidgetTree();
	RefreshUI();
}

void UCountyPhoneWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	RefreshAccum += InDeltaTime;
	if (RefreshAccum >= 0.35f)
	{
		RefreshAccum = 0.0f;
		RefreshUI();
		if (CurrentTab == EPhoneTab::Quests)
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

void UCountyPhoneWidget::OnCloseClicked()
{
	OnClosed.Broadcast();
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

void UCountyPhoneWidget::OnPlaceBuildMartOrder()
{
	UCountyConstructionSubsystem* Sys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr;
	if (!Sys || Sys->GetPlots().Num() == 0) return;

	const FCountyPlotState& Plot = Sys->GetPlots()[SelectedPlotIndex % Sys->GetPlots().Num()];
	if (Sys->OrderMaterialsAndEquipment(Plot.PlotId, CartMaterials, CartMachines))
	{
		if (FeedbackText)
		{
			FeedbackText->SetColorAndOpacity(FSlateColor(FLinearColor(0.25f, 0.95f, 0.45f, 1.0f)));
			FeedbackText->SetText(FText::FromString(FString::Printf(
				TEXT("BuildMart Truck Dispatched to %s!"), *Plot.DisplayName)));
		}
		OnClearCart();
	}
	else if (FeedbackText)
	{
		FeedbackText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.35f, 0.25f, 1.0f)));
		FeedbackText->SetText(FText::FromString(Sys->GetLastStatusBanner()));
	}
}

void UCountyPhoneWidget::RefreshUI()
{
	const UCountyConstructionSubsystem* Sys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr;
	if (!Sys) return;

	if (BalanceHeaderText)
	{
		BalanceHeaderText->SetText(FText::FromString(FString::Printf(
			TEXT("ENTERPRISE OS   ·   CASH: %s"), *Sys->GetFormattedBalance())));
	}

	if (Sys->GetPlots().Num() > 0 && PlotSelectorText)
	{
		const FCountyPlotState& Plot = Sys->GetPlots()[SelectedPlotIndex % Sys->GetPlots().Num()];
		PlotSelectorText->SetText(FText::FromString(FString::Printf(
			TEXT("Active Plot: %s [%s]"),
			*Plot.DisplayName, Plot.bOwned ? TEXT("OWNED") : *FString::Printf(TEXT("FOR SALE $%lld"), Plot.PriceCents / 100))));
	}
}

void UCountyPhoneWidget::BuildWidgetTree()
{
	if (!WidgetTree) return;
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("PhoneRoot"));
	WidgetTree->RootWidget = Root;

	// Centered sleek smartphone chassis (680x790)
	UBorder* Bezel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PhoneBezel"));
	Bezel->SetBrushColor(FLinearColor(0.06f, 0.08f, 0.12f, 0.97f));
	Bezel->SetPadding(FMargin(16.0f));
	UCanvasPanelSlot* BezelSlot = Root->AddChildToCanvas(Bezel);
	BezelSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	BezelSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	BezelSlot->SetSize(FVector2D(680.0f, 790.0f));

	UVerticalBox* Shell = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PhoneShell"));
	Bezel->SetContent(Shell);

	auto MakeBtn = [&](const FString& Label, const FLinearColor BgCol) -> UButton*
	{
		UButton* B = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		B->SetBackgroundColor(BgCol);
		UTextBlock* T = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		T->SetText(FText::FromString(Label));
		T->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 11));
		T->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		T->SetJustification(ETextJustify::Center);
		B->AddChild(T);
		return B;
	};

	// Header bar
	UHorizontalBox* TopBar = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Shell->AddChildToVerticalBox(TopBar);
	BalanceHeaderText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	BalanceHeaderText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 13));
	BalanceHeaderText->SetColorAndOpacity(FSlateColor(FLinearColor(0.32f, 0.95f, 0.50f, 1.0f)));
	if (UHorizontalBoxSlot* S = TopBar->AddChildToHorizontalBox(BalanceHeaderText))
	{
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		S->SetVerticalAlignment(VAlign_Center);
	}
	UButton* CloseBtn = MakeBtn(TEXT(" X "), FLinearColor(0.68f, 0.16f, 0.16f, 1.0f));
	CloseBtn->OnClicked.AddDynamic(this, &UCountyPhoneWidget::OnCloseClicked);
	TopBar->AddChildToHorizontalBox(CloseBtn);

	// Tab Navigation Grid (2 sleek app rows)
	UHorizontalBox* Tabs = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* TS = Shell->AddChildToVerticalBox(Tabs))
	{
		TS->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 3.0f));
	}
	UHorizontalBox* Tabs2 = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* TS2 = Shell->AddChildToVerticalBox(Tabs2))
	{
		TS2->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));
	}
	auto AddTabToRow = [&](UHorizontalBox* Row, UButton* B)
	{
		if (UHorizontalBoxSlot* S = Row->AddChildToHorizontalBox(B))
		{
			S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			S->SetPadding(FMargin(2.0f, 0.0f));
		}
	};

	UButton* TabQuests = MakeBtn(TEXT("Quests"), FLinearColor(0.57f, 0.36f, 0.16f, 1.0f));
	TabQuests->OnClicked.AddDynamic(this, &UCountyPhoneWidget::OnTabQuests);
	AddTabToRow(Tabs, TabQuests);

	UButton* TabBM = MakeBtn(TEXT("BuildMart"), FLinearColor(0.92f, 0.42f, 0.05f, 1.0f));
	TabBM->OnClicked.AddDynamic(this, &UCountyPhoneWidget::OnTabBuildMart);
	AddTabToRow(Tabs, TabBM);

	UButton* TabBiz = MakeBtn(TEXT("Businesses"), FLinearColor(0.14f, 0.56f, 0.78f, 1.0f));
	TabBiz->OnClicked.AddDynamic(this, &UCountyPhoneWidget::OnTabBusinesses);
	AddTabToRow(Tabs, TabBiz);

	UButton* TabEmp = MakeBtn(TEXT("Employees (HR)"), FLinearColor(0.56f, 0.24f, 0.76f, 1.0f));
	TabEmp->OnClicked.AddDynamic(this, &UCountyPhoneWidget::OnTabEmployees);
	AddTabToRow(Tabs, TabEmp);

	UButton* TabDl = MakeBtn(TEXT("Dealership (10)"), FLinearColor(0.12f, 0.62f, 0.38f, 1.0f));
	TabDl->OnClicked.AddDynamic(this, &UCountyPhoneWidget::OnTabDealership);
	AddTabToRow(Tabs, TabDl);

	UButton* TabCat = MakeBtn(TEXT("Catalog (24)"), FLinearColor(0.75f, 0.52f, 0.12f, 1.0f));
	TabCat->OnClicked.AddDynamic(this, &UCountyPhoneWidget::OnTabCatalog);
	AddTabToRow(Tabs2, TabCat);

	UButton* TabPl = MakeBtn(TEXT("Plots $10k"), FLinearColor(0.16f, 0.55f, 0.34f, 1.0f));
	TabPl->OnClicked.AddDynamic(this, &UCountyPhoneWidget::OnTabPlots);
	AddTabToRow(Tabs2, TabPl);

	UButton* TabBp = MakeBtn(TEXT("Blueprints"), FLinearColor(0.24f, 0.42f, 0.68f, 1.0f));
	TabBp->OnClicked.AddDynamic(this, &UCountyPhoneWidget::OnTabBlueprints);
	AddTabToRow(Tabs2, TabBp);

	UButton* TabLan = MakeBtn(TEXT("LAN Co-op [F4]"), FLinearColor(0.15f, 0.46f, 0.68f, 1.0f));
	TabLan->OnClicked.AddDynamic(this, &UCountyPhoneWidget::OnOpenLanClicked);
	AddTabToRow(Tabs2, TabLan);

	UButton* TabOr = MakeBtn(TEXT("Ledger"), FLinearColor(0.32f, 0.34f, 0.42f, 1.0f));
	TabOr->OnClicked.AddDynamic(this, &UCountyPhoneWidget::OnTabOrders);
	AddTabToRow(Tabs2, TabOr);

	// Plot selector strip
	UHorizontalBox* PlotStrip = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Shell->AddChildToVerticalBox(PlotStrip);
	UButton* PrevBtn = MakeBtn(TEXT(" < "), FLinearColor(0.20f, 0.24f, 0.30f, 1.0f));
	PrevBtn->OnClicked.AddDynamic(this, &UCountyPhoneWidget::OnPrevPlotClicked);
	PlotStrip->AddChildToHorizontalBox(PrevBtn);

	PlotSelectorText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	PlotSelectorText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 11));
	PlotSelectorText->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.90f, 0.65f, 1.0f)));
	PlotSelectorText->SetJustification(ETextJustify::Center);
	if (UHorizontalBoxSlot* PS = PlotStrip->AddChildToHorizontalBox(PlotSelectorText))
	{
		PS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		PS->SetVerticalAlignment(VAlign_Center);
	}
	UButton* NextBtn = MakeBtn(TEXT(" > "), FLinearColor(0.20f, 0.24f, 0.30f, 1.0f));
	NextBtn->OnClicked.AddDynamic(this, &UCountyPhoneWidget::OnNextPlotClicked);
	PlotStrip->AddChildToHorizontalBox(NextBtn);

	// Feedback / Toast strip
	FeedbackText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	FeedbackText->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 11));
	FeedbackText->SetColorAndOpacity(FSlateColor(FLinearColor(0.75f, 0.88f, 1.0f, 1.0f)));
	FeedbackText->SetText(FText::FromString(TEXT("Select a plot to buy land or order BuildMart truck deliveries.")));
	if (UVerticalBoxSlot* FS = Shell->AddChildToVerticalBox(FeedbackText))
	{
		FS->SetPadding(FMargin(0.0f, 6.0f));
	}

	// Scrollable Dynamic List
	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	if (UVerticalBoxSlot* SS = Shell->AddChildToVerticalBox(Scroll))
	{
		SS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	DynamicListBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Scroll->AddChild(DynamicListBox);

	// Cart Footer (visible in BuildMart)
	UHorizontalBox* Footer = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* FTS = Shell->AddChildToVerticalBox(Footer))
	{
		FTS->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));
	}
	CartSummaryText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	CartSummaryText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 11));
	CartSummaryText->SetColorAndOpacity(FSlateColor(FLinearColor(0.98f, 0.80f, 0.35f, 1.0f)));
	if (UHorizontalBoxSlot* CS = Footer->AddChildToHorizontalBox(CartSummaryText))
	{
		CS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		CS->SetVerticalAlignment(VAlign_Center);
	}
	UButton* ClearBtn = MakeBtn(TEXT("Clear"), FLinearColor(0.32f, 0.20f, 0.20f, 1.0f));
	ClearBtn->OnClicked.AddDynamic(this, &UCountyPhoneWidget::OnClearCart);
	Footer->AddChildToHorizontalBox(ClearBtn);

	UButton* OrderBtn = MakeBtn(TEXT(" DISPATCH TRUCK "), FLinearColor(0.92f, 0.42f, 0.05f, 1.0f));
	OrderBtn->OnClicked.AddDynamic(this, &UCountyPhoneWidget::OnPlaceBuildMartOrder);
	if (UHorizontalBoxSlot* OS = Footer->AddChildToHorizontalBox(OrderBtn))
	{
		OS->SetPadding(FMargin(6.0f, 0.0f, 0.0f, 0.0f));
	}

	CartFooter = Footer;
	PlotSelectorStrip = PlotStrip;
	RebuildTabContents();
}

void UCountyPhoneWidget::RebuildTabContents()
{
	const ESlateVisibility AppChrome = CurrentTab == EPhoneTab::Quests ? ESlateVisibility::Collapsed : ESlateVisibility::Visible;
	if (CartFooter) CartFooter->SetVisibility(AppChrome);
	if (PlotSelectorStrip) PlotSelectorStrip->SetVisibility(AppChrome);
	if (FeedbackText) FeedbackText->SetVisibility(AppChrome);
	RefreshUI();
	if (!DynamicListBox || !WidgetTree) return;
	DynamicListBox->ClearChildren();
	ActionRefs.Reset();

	UCountyConstructionSubsystem* Sys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr;
	if (!Sys || Sys->GetPlots().Num() == 0) return;

	const FCountyPlotState& ActivePlot = Sys->GetPlots()[SelectedPlotIndex % Sys->GetPlots().Num()];

	auto MakeDynamicButton = [&](const FString& Text, const FLinearColor Bg, TFunction<void()> Fn) -> UButton*
	{
		UButton* B = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		B->SetBackgroundColor(Bg);
		UTextBlock* T = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		T->SetText(FText::FromString(Text));
		T->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 10));
		T->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		B->AddChild(T);
		UCountyUiClickAction* Action = NewObject<UCountyUiClickAction>(this);
		Action->OnAction = MoveTemp(Fn);
		ActionRefs.Add(Action);
		B->OnClicked.AddDynamic(Action, &UCountyUiClickAction::Invoke);
		return B;
	};

	auto AddRowHeader = [&](const FString& Title, const FLinearColor Col)
	{
		UTextBlock* H = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		H->SetText(FText::FromString(Title));
		H->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 12));
		H->SetColorAndOpacity(FSlateColor(Col));
		if (UVerticalBoxSlot* S = DynamicListBox->AddChildToVerticalBox(H))
		{
			S->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 4.0f));
		}
	};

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

		AddRowHeader(TEXT("WORLD PERSISTENCE"), Gold);
		UHorizontalBox* SaveRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		DynamicListBox->AddChildToVerticalBox(SaveRow);
		SaveRow->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Save World State"), FLinearColor(0.18f, 0.56f, 0.34f, 1.0f),
			[this, Sys]() { Sys->SaveCountyWorld(); RebuildTabContents(); }));
		SaveRow->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Load World State"), FLinearColor(0.24f, 0.44f, 0.72f, 1.0f),
			[this, Sys]() { Sys->LoadCountyWorld(); RebuildTabContents(); }));

		AddRowHeader(TEXT("COUNTY CAMPAIGNS (27 INDUSTRIES & SERVICES)"), Gold);
		for (const FCountyCampaignEntry& Camp : Quests->GetCampaignEntries())
		{
			AddDescription(FString::Printf(TEXT("%s [%d/%d] · %s (%s)\nObjective: %s"),
				*Camp.CampaignTitle, Camp.ChapterIndex, Camp.TotalChapters,
				*Camp.ChapterTitle, *Camp.ContactName, *Camp.Objective));
			if (!Camp.bCompleted && Camp.bDomainReady)
			{
				const FName CId = Camp.CampaignId;
				UHorizontalBox* ChoiceRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
				DynamicListBox->AddChildToVerticalBox(ChoiceRow);
				ChoiceRow->AddChildToHorizontalBox(MakeDynamicButton(
					FString::Printf(TEXT("A: %s"), *Camp.ChoiceA), FLinearColor(0.18f, 0.56f, 0.42f, 1.0f),
					[this, Quests, CId]() { Quests->TryAdvanceCampaign(CId, 1); RebuildTabContents(); }));
				ChoiceRow->AddChildToHorizontalBox(MakeDynamicButton(
					FString::Printf(TEXT("B: %s"), *Camp.ChoiceB), FLinearColor(0.26f, 0.44f, 0.70f, 1.0f),
					[this, Quests, CId]() { Quests->TryAdvanceCampaign(CId, 2); RebuildTabContents(); }));
			}
		}
	}
	else if (CurrentTab == EPhoneTab::BuildMart)
	{
		AddRowHeader(TEXT("BUILDMART HARDWARE · BUILDING MATERIALS"), FLinearColor(0.98f, 0.54f, 0.16f, 1.0f));
		for (int32 i = 0; i < static_cast<int32>(ECountyMaterialType::Count); ++i)
		{
			const ECountyMaterialType T = static_cast<ECountyMaterialType>(i);
			const int64 Price = UCountyConstructionSubsystem::GetMaterialUnitPriceCents(T) / 100;
			const int32 InCart = CartMaterials.GetByType(T);
			const int32 OnPlot = ActivePlot.MaterialStock.GetByType(T);

			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			if (UVerticalBoxSlot* RS = DynamicListBox->AddChildToVerticalBox(Row))
			{
				RS->SetPadding(FMargin(0.0f, 3.0f));
			}
			UTextBlock* Txt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Txt->SetText(FText::FromString(FString::Printf(
				TEXT("%s ($%lld)  ·  Plot Stock: %d   [Cart: %d]"),
				*UCountyConstructionSubsystem::GetMaterialDisplayName(T), Price, OnPlot, InCart)));
			Txt->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 10));
			Txt->SetColorAndOpacity(FSlateColor(FLinearColor::White));
			if (UHorizontalBoxSlot* TS = Row->AddChildToHorizontalBox(Txt))
			{
				TS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				TS->SetVerticalAlignment(VAlign_Center);
			}
			Row->AddChildToHorizontalBox(MakeDynamicButton(TEXT("+5"), FLinearColor(0.24f, 0.45f, 0.28f, 1.0f), [this, T]() { AdjustMaterialCart(T, 5); }));
			Row->AddChildToHorizontalBox(MakeDynamicButton(TEXT("+20"), FLinearColor(0.90f, 0.42f, 0.08f, 1.0f), [this, T]() { AdjustMaterialCart(T, 20); }));
			Row->AddChildToHorizontalBox(MakeDynamicButton(TEXT("-5"), FLinearColor(0.40f, 0.22f, 0.22f, 1.0f), [this, T]() { AdjustMaterialCart(T, -5); }));
		}

		AddRowHeader(TEXT("BUILDMART · MACHINES, UTILITIES & SPECIAL OPS EQUIPMENT"), FLinearColor(0.32f, 0.85f, 0.98f, 1.0f));
		for (int32 m = 0; m <= static_cast<int32>(ECountyMachineKind::WarehouseRack); ++m)
		{
			const ECountyMachineKind MK = static_cast<ECountyMachineKind>(m);
			const int64 Price = ACountyPlacedMachine::GetMachinePriceCents(MK) / 100;
			int32 InCart = 0;
			for (const ECountyMachineKind CM : CartMachines) if (CM == MK) ++InCart;
			const int32* OnPlotPtr = ActivePlot.MachineStock.Find(MK);
			const int32 OnPlot = OnPlotPtr ? *OnPlotPtr : 0;

			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			if (UVerticalBoxSlot* RS = DynamicListBox->AddChildToVerticalBox(Row))
			{
				RS->SetPadding(FMargin(0.0f, 2.0f));
			}
			UTextBlock* Txt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Txt->SetText(FText::FromString(FString::Printf(
				TEXT("%s ($%lld)  ·  Plot Credit:%d  [Cart:%d]"),
				*ACountyPlacedMachine::GetMachineDisplayName(MK), Price, OnPlot, InCart)));
			Txt->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 10));
			Txt->SetColorAndOpacity(FSlateColor(MK >= ECountyMachineKind::BotanicalPlanter
				? FLinearColor(0.95f, 0.65f, 0.98f, 1.0f)
				: FLinearColor(0.90f, 0.95f, 1.0f, 1.0f)));
			if (UHorizontalBoxSlot* TS = Row->AddChildToHorizontalBox(Txt))
			{
				TS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				TS->SetVerticalAlignment(VAlign_Center);
			}
			Row->AddChildToHorizontalBox(MakeDynamicButton(TEXT("+ Add"), FLinearColor(0.18f, 0.48f, 0.72f, 1.0f), [this, MK]() { ToggleMachineCart(MK); }));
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
				TEXT("Unowned Plot ($10,000) · Selected Business Type: %s\nPick a Business Type below, then Buy Plot to launch!"),
				*UCountyConstructionSubsystem::GetBusinessDisplayName(CurType))));
			BuyMsg->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 10));
			BuyMsg->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.85f, 0.40f)));
			DynamicListBox->AddChildToVerticalBox(BuyMsg);

			DynamicListBox->AddChildToVerticalBox(MakeDynamicButton(
				FString::Printf(TEXT("BUY PLOT FOR $10,000 AS %s"), *UCountyConstructionSubsystem::GetBusinessDisplayName(CurType)),
				FLinearColor(0.16f, 0.65f, 0.32f, 1.0f),
				[this, Sys, PlotId, CurType]() {
					Sys->PurchasePlotAsBusiness(PlotId, CurType);
					RebuildTabContents();
				}));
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
			Stats->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 10));
			Stats->SetColorAndOpacity(FSlateColor(FLinearColor(0.88f, 0.96f, 1.0f)));
			DynamicListBox->AddChildToVerticalBox(Stats);

			UHorizontalBox* Actions = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			DynamicListBox->AddChildToVerticalBox(Actions);
			Actions->AddChildToHorizontalBox(MakeDynamicButton(
				ActivePlot.Business.bIsOpen ? TEXT("CLOSE SHOP") : TEXT("OPEN BUSINESS"),
				ActivePlot.Business.bIsOpen ? FLinearColor(0.75f, 0.25f, 0.20f, 1.0f) : FLinearColor(0.16f, 0.65f, 0.34f, 1.0f),
				[this, Sys, PlotId]() { Sys->ToggleBusinessOpen(PlotId); RebuildTabContents(); }));
			Actions->AddChildToHorizontalBox(MakeDynamicButton(
				TEXT("RUN LOOP STEP"), FLinearColor(0.92f, 0.45f, 0.08f, 1.0f),
				[this, Sys, PlotId]() { Sys->AdvanceBusinessLoopStep(PlotId, true); RebuildTabContents(); }));
			Actions->AddChildToHorizontalBox(MakeDynamicButton(
				TEXT("SUMMON MENTOR"), FLinearColor(0.16f, 0.56f, 0.62f, 1.0f),
				[this, Sys, PlotId]() {
					Sys->SummonBusinessMentor(PlotId, true);
					if (FeedbackText) FeedbackText->SetText(FText::FromString(TEXT("Coach Jordan is walking you through the plot! Follow & listen!")));
				}));

			UHorizontalBox* UpgradeRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			DynamicListBox->AddChildToVerticalBox(UpgradeRow);
			UpgradeRow->AddChildToHorizontalBox(MakeDynamicButton(
				ActivePlot.Business.UpgradeTier >= 3 ? TEXT("MAX TIER (3)")
					: FString::Printf(TEXT("Upgrade Tier %d ($%s)"), ActivePlot.Business.UpgradeTier + 1, ActivePlot.Business.UpgradeTier == 1 ? TEXT("2,500") : TEXT("5,000")),
				FLinearColor(0.18f, 0.46f, 0.84f, 1.0f),
				[this, Sys, PlotId]() { Sys->UpgradeBusinessTier(PlotId); RebuildTabContents(); }));
			UpgradeRow->AddChildToHorizontalBox(MakeDynamicButton(
				TEXT("EC 98.7 FM Ad ($500)"), FLinearColor(0.68f, 0.34f, 0.82f, 1.0f),
				[this, Sys, PlotId]() { Sys->RunBusinessMarketingCampaign(PlotId); RebuildTabContents(); }));
			UpgradeRow->AddChildToHorizontalBox(MakeDynamicButton(
				ActivePlot.Business.bAutoRestock ? TEXT("Auto-Restock: ON") : TEXT("Auto-Restock: OFF"),
				FLinearColor(0.28f, 0.44f, 0.34f, 1.0f),
				[this, Sys, PlotId]() { Sys->ToggleBusinessAutoRestock(PlotId); RebuildTabContents(); }));

			UHorizontalBox* PriceRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			DynamicListBox->AddChildToVerticalBox(PriceRow);
			PriceRow->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Price -10%"), FLinearColor(0.28f, 0.30f, 0.36f, 1.0f),
				[this, Sys, PlotId]() { Sys->AdjustBusinessPriceMultiplier(PlotId, -0.10f); RebuildTabContents(); }));
			PriceRow->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Price +10%"), FLinearColor(0.28f, 0.30f, 0.36f, 1.0f),
				[this, Sys, PlotId]() { Sys->AdjustBusinessPriceMultiplier(PlotId, 0.10f); RebuildTabContents(); }));
			PriceRow->AddChildToHorizontalBox(MakeDynamicButton(
				FString::Printf(TEXT("Co. Wallet $%lld (+1k)"), ActivePlot.Business.CompanyWalletCents / 100),
				FLinearColor(0.18f, 0.50f, 0.42f, 1.0f),
				[this, Sys, PlotId]() { Sys->DepositToCompanyWallet(PlotId, 100000); RebuildTabContents(); }));
			PriceRow->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Draw -$1k"), FLinearColor(0.45f, 0.34f, 0.22f, 1.0f),
				[this, Sys, PlotId]() { Sys->WithdrawFromCompanyWallet(PlotId, 100000, true); RebuildTabContents(); }));

			// Specialized industry actions
			UHorizontalBox* SpecRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			DynamicListBox->AddChildToVerticalBox(SpecRow);
			switch (ActivePlot.Business.BusinessType)
			{
			case ECountyBusinessType::GasStation:
				SpecRow->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Tanker +200L"), FLinearColor(0.84f, 0.36f, 0.12f, 1.0f),
					[this, Sys, PlotId]() { Sys->DeliverFuelTanker(PlotId, 200); RebuildTabContents(); }));
				SpecRow->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Pump 40L"), FLinearColor(0.20f, 0.56f, 0.36f, 1.0f),
					[this, Sys, PlotId]() { Sys->DispenseFuelToVehicle(PlotId, 40, false); RebuildTabContents(); }));
				break;
			case ECountyBusinessType::CarDealership:
				SpecRow->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Bay Repair / Warranty ($220)"), FLinearColor(0.20f, 0.48f, 0.72f, 1.0f),
					[this, Sys, PlotId]() { Sys->CreateAndCompleteVehicleRepair(PlotId, TEXT("Brake & Safety Inspection"), true); RebuildTabContents(); }));
				break;
			case ECountyBusinessType::Landlord:
				SpecRow->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Sign Lease"), FLinearColor(0.18f, 0.56f, 0.36f, 1.0f),
					[this, Sys, PlotId]() { Sys->SignRentalLease(PlotId, TEXT("Cedar Household"), 52000, 52000); RebuildTabContents(); }));
				SpecRow->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Collect Rent"), FLinearColor(0.22f, 0.48f, 0.72f, 1.0f),
					[this, Sys, PlotId, Per = ActivePlot.Business.RentPeriodsCollected + 1]() { Sys->CollectScheduledRent(PlotId, Per); RebuildTabContents(); }));
				break;
			case ECountyBusinessType::RealEstateBrokerage:
				SpecRow->AddChildToHorizontalBox(MakeDynamicButton(TEXT("List Property"), FLinearColor(0.18f, 0.56f, 0.36f, 1.0f),
					[this, Sys, PlotId]() { Sys->ListPropertyOnBrokerage(PlotId, 2900000, 500); RebuildTabContents(); }));
				SpecRow->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Close Escrow"), FLinearColor(0.22f, 0.48f, 0.72f, 1.0f),
					[this, Sys, PlotId]() { Sys->ClosePropertyBrokerageSale(PlotId, TEXT("County Buyer")); RebuildTabContents(); }));
				break;
			case ECountyBusinessType::ContractorBuilder:
				SpecRow->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Accept Bid"), FLinearColor(0.75f, 0.45f, 0.14f, 1.0f),
					[this, Sys, PlotId]() { Sys->AcceptConstructionBid(PlotId, TEXT("TPL_RetailStore"), 120000); RebuildTabContents(); }));
				SpecRow->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Pass Inspection"), FLinearColor(0.20f, 0.58f, 0.36f, 1.0f),
					[this, Sys, PlotId]() { Sys->RunContractorCodeInspection(PlotId, true); RebuildTabContents(); }));
				break;
			case ECountyBusinessType::DoctorsOffice:
				SpecRow->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Treat Patient (Consent +30 HP)"), FLinearColor(0.18f, 0.60f, 0.52f, 1.0f),
					[this, Sys, PlotId]() { Sys->CompleteClinicVisit(PlotId, GetOwningPlayerPawn(), true, true); RebuildTabContents(); }));
				break;
			case ECountyBusinessType::Arcade:
				SpecRow->AddChildToHorizontalBox(MakeDynamicButton(
					FString::Printf(TEXT("Play Arcade Cabinet (Hi:%d)"), ActivePlot.Business.ArcadeHighScore),
					FLinearColor(0.46f, 0.22f, 0.76f, 1.0f),
					[this, Sys, PlotId]() { Sys->OpenArcadeCabinetGame(PlotId, GetOwningPlayer()); }));
				break;
			default:
				break;
			}
		}

		AddRowHeader(TEXT("COUNTY SUPPORT OPERATORS · BANK, WAREHOUSE, CIVIC & POLICY"), FLinearColor(0.86f, 0.72f, 1.0f, 1.0f));
		UHorizontalBox* SupportRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		DynamicListBox->AddChildToVerticalBox(SupportRow);
		SupportRow->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Bank Loan $5k"), FLinearColor(0.18f, 0.50f, 0.32f, 1.0f),
			[this, Sys]() { Sys->OriginateBusinessLoan(500000, 500); RebuildTabContents(); }));
		SupportRow->AddChildToHorizontalBox(MakeDynamicButton(TEXT("WH Receive +10"), FLinearColor(0.24f, 0.44f, 0.68f, 1.0f),
			[this, Sys]() { Sys->ReceiveWarehouseStock(TEXT("item.lumber"), 10); RebuildTabContents(); }));
		SupportRow->AddChildToHorizontalBox(MakeDynamicButton(TEXT("WH Dispatch"), FLinearColor(0.75f, 0.42f, 0.14f, 1.0f),
			[this, Sys, PlotId]() { Sys->DispatchWarehouseManifest(PlotId, TEXT("item.lumber"), 5); RebuildTabContents(); }));

		UHorizontalBox* CivicRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		DynamicListBox->AddChildToVerticalBox(CivicRow);
		CivicRow->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Police Case"), FLinearColor(0.14f, 0.32f, 0.62f, 1.0f),
			[this, Sys, PlotId]() { Sys->RunPublicServiceAction(TEXT("Police"), PlotId, true); RebuildTabContents(); }));
		CivicRow->AddChildToHorizontalBox(MakeDynamicButton(TEXT("FBI Referral"), FLinearColor(0.18f, 0.24f, 0.52f, 1.0f),
			[this, Sys, PlotId]() { Sys->RunPublicServiceAction(TEXT("FBI"), PlotId, true); RebuildTabContents(); }));
		CivicRow->AddChildToHorizontalBox(MakeDynamicButton(TEXT("IRS Audit"), FLinearColor(0.32f, 0.34f, 0.48f, 1.0f),
			[this, Sys, PlotId]() { Sys->RunPublicServiceAction(TEXT("IRS"), PlotId, true); RebuildTabContents(); }));
		CivicRow->AddChildToHorizontalBox(MakeDynamicButton(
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
			FT->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 9));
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
			T->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 10));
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
			EmptyMsg->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 10));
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
			Info->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 10));
			Info->SetColorAndOpacity(FSlateColor(
				Emp.Happiness <= 25 ? FLinearColor(1.0f, 0.32f, 0.28f)
				: (Emp.Happiness >= 70 ? FLinearColor(0.45f, 0.96f, 0.55f) : FLinearColor(1.0f, 0.84f, 0.35f))));
			DynamicListBox->AddChildToVerticalBox(Info);

			UHorizontalBox* Controls = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			if (UVerticalBoxSlot* CS = DynamicListBox->AddChildToVerticalBox(Controls))
			{
				CS->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 8.0f));
			}
			Controls->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Praise"), FLinearColor(0.20f, 0.62f, 0.34f, 1.0f),
				[this, Sys, EmpId]() { Sys->PraiseEmployee(EmpId); RebuildTabContents(); }));
			Controls->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Promote"), FLinearColor(0.18f, 0.48f, 0.82f, 1.0f),
				[this, Sys, EmpId]() { Sys->PromoteEmployee(EmpId); RebuildTabContents(); }));
			Controls->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Demote"), FLinearColor(0.66f, 0.38f, 0.14f, 1.0f),
				[this, Sys, EmpId]() { Sys->DemoteEmployee(EmpId); RebuildTabContents(); }));
			Controls->AddChildToHorizontalBox(MakeDynamicButton(TEXT("-$2/h"), FLinearColor(0.44f, 0.26f, 0.26f, 1.0f),
				[this, Sys, EmpId]() { Sys->AdjustEmployeeWage(EmpId, -200); RebuildTabContents(); }));
			Controls->AddChildToHorizontalBox(MakeDynamicButton(TEXT("+$2/h"), FLinearColor(0.24f, 0.48f, 0.28f, 1.0f),
				[this, Sys, EmpId]() { Sys->AdjustEmployeeWage(EmpId, 200); RebuildTabContents(); }));
			Controls->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Fair Pay"), FLinearColor(0.28f, 0.44f, 0.56f, 1.0f),
				[this, Sys, EmpId]() { Sys->MatchEmployeeFairWage(EmpId); RebuildTabContents(); }));
			Controls->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Mgr"), FLinearColor(0.42f, 0.32f, 0.68f, 1.0f),
				[this, Sys, EmpId]() { Sys->PromoteEmployeeToManager(EmpId); RebuildTabContents(); }));
			Controls->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Fire"), FLinearColor(0.75f, 0.16f, 0.16f, 1.0f),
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
			Txt->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 10));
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
		AddRowHeader(FString::Printf(TEXT("ENTERPRISE AUTO DEALERSHIP · %d MODELS (DELIVERED TO LOT PAD)"), Sys->GetDealershipCatalog().Num()),
			FLinearColor(0.35f, 0.96f, 0.60f, 1.0f));
		for (const FCountyDealershipCarSpec& Car : Sys->GetDealershipCatalog())
		{
			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			if (UVerticalBoxSlot* RS = DynamicListBox->AddChildToVerticalBox(Row))
			{
				RS->SetPadding(FMargin(0.0f, 3.0f));
			}
			const bool bOwned = Sys->GetOwnedVehicleIds().Contains(Car.CarId);
			UTextBlock* T = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			T->SetText(FText::FromString(FString::Printf(
				TEXT("%s (%s · %d HP)  ·  $%lld %s"),
				*Car.DisplayName, *Car.Category, Car.Horsepower, Car.PriceCents / 100,
				bOwned ? TEXT("[OWNED]") : TEXT(""))));
			T->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 10));
			T->SetColorAndOpacity(FSlateColor(bOwned ? FLinearColor(0.55f, 0.96f, 0.65f) : FLinearColor::White));
			if (UHorizontalBoxSlot* TS = Row->AddChildToHorizontalBox(T))
			{
				TS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				TS->SetVerticalAlignment(VAlign_Center);
			}
			const FString CarId = Car.CarId;
			Row->AddChildToHorizontalBox(MakeDynamicButton(
				FString::Printf(TEXT("Buy $%lld"), Car.PriceCents / 100),
				FLinearColor(0.14f, 0.62f, 0.36f, 1.0f),
				[this, Sys, CarId]() {
					Sys->PurchaseDealershipVehicle(CarId);
					if (FeedbackText) FeedbackText->SetText(FText::FromString(Sys->GetLastStatusBanner()));
					RebuildTabContents();
				}));
		}
	}
	else if (CurrentTab == EPhoneTab::Catalog)
	{
		const FString PlotId = ActivePlot.PlotId;
		AddRowHeader(TEXT("FULL COUNTY PRODUCT CATALOG (ITEM_CATALOG.md · ALL 24 ITEMS)"), FLinearColor(1.0f, 0.78f, 0.25f, 1.0f));
		for (const FCountyCatalogItemSpec& Item : Sys->GetFullProductCatalog())
		{
			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			if (UVerticalBoxSlot* RS = DynamicListBox->AddChildToVerticalBox(Row))
			{
				RS->SetPadding(FMargin(0.0f, 2.0f));
			}
			const int32* OwnedPtr = Sys->GetOwnedCatalogInventory().Find(Item.ItemId);
			const int32 OwnedQty = OwnedPtr ? *OwnedPtr : 0;
			UTextBlock* T = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			T->SetText(FText::FromString(FString::Printf(
				TEXT("%s [%s · $%lld/%s] · Stock: %d\n%s"),
				*Item.DisplayName, *Item.Category, Item.UnitPriceCents / 100, *Item.TradeUnit, OwnedQty, *Item.Tags)));
			T->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 9));
			T->SetColorAndOpacity(FSlateColor(FLinearColor::White));
			if (UHorizontalBoxSlot* TS = Row->AddChildToHorizontalBox(T))
			{
				TS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				TS->SetVerticalAlignment(VAlign_Center);
			}
			const FString IId = Item.ItemId;
			Row->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Buy x1"), FLinearColor(0.24f, 0.48f, 0.28f, 1.0f),
				[this, Sys, IId, PlotId]() { Sys->PurchaseCatalogItem(IId, 1, PlotId); RebuildTabContents(); }));
			Row->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Buy x10"), FLinearColor(0.88f, 0.44f, 0.08f, 1.0f),
				[this, Sys, IId, PlotId]() { Sys->PurchaseCatalogItem(IId, 10, PlotId); RebuildTabContents(); }));
		}
	}
	else if (CurrentTab == EPhoneTab::Plots)
	{
		AddRowHeader(TEXT("COUNTY REAL ESTATE & DELIVERY BAY UPGRADES"), FLinearColor(0.32f, 0.92f, 0.50f, 1.0f));
		for (int32 i = 0; i < Sys->GetPlots().Num(); ++i)
		{
			const FCountyPlotState& P = Sys->GetPlots()[i];
			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			if (UVerticalBoxSlot* RS = DynamicListBox->AddChildToVerticalBox(Row))
			{
				RS->SetPadding(FMargin(0.0f, 4.0f));
			}
			UTextBlock* Info = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			const FString BizName = UCountyConstructionSubsystem::GetBusinessDisplayName(
				P.bOwned ? P.Business.BusinessType : P.PendingBusinessType);
			Info->SetText(FText::FromString(FString::Printf(
				TEXT("%s (%s · %.0fx%.0fm)\nType: %s · %s · Stock:%d"),
				*P.DisplayName, *P.ZoneType, P.SizeCm.X / 100.0f, P.SizeCm.Y / 100.0f,
				*BizName,
				P.bOwned ? (P.bDeliveryBayUpgraded ? TEXT("Covered Bay") : TEXT("Basic Pad")) : *FString::Printf(TEXT("FOR SALE ($%lld)"), P.PriceCents / 100),
				P.MaterialStock.TotalUnits())));
			Info->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 10));
			Info->SetColorAndOpacity(FSlateColor(FLinearColor::White));
			if (UHorizontalBoxSlot* TS = Row->AddChildToHorizontalBox(Info))
			{
				TS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			}
			const FString PId = P.PlotId;
			if (!P.bOwned)
			{
				const ECountyBusinessType CurPending = P.PendingBusinessType;
				Row->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Type >"), FLinearColor(0.22f, 0.42f, 0.68f, 1.0f), [this, Sys, PId, CurPending, i]() {
					SelectedPlotIndex = i;
					const int32 NextB = (static_cast<int32>(CurPending) + 1) % static_cast<int32>(ECountyBusinessType::Count);
					Sys->SetPlotPendingBusinessType(PId, static_cast<ECountyBusinessType>(NextB));
					RebuildTabContents();
				}));
				Row->AddChildToHorizontalBox(MakeDynamicButton(
					FString::Printf(TEXT("Buy $%lldk"), P.PriceCents / 100000), FLinearColor(0.16f, 0.62f, 0.30f, 1.0f), [this, Sys, PId, CurPending, i]() {
					SelectedPlotIndex = i;
					Sys->PurchasePlotAsBusiness(PId, CurPending);
					RebuildTabContents();
				}));
			}
			else if (!P.bDeliveryBayUpgraded)
			{
				Row->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Bay $5,000"), FLinearColor(0.88f, 0.45f, 0.10f, 1.0f), [this, Sys, PId, i]() {
					SelectedPlotIndex = i;
					Sys->UpgradeDeliveryBay(PId);
					RebuildTabContents();
				}));
			}
		}
	}
	else if (CurrentTab == EPhoneTab::Blueprints)
	{
		AddRowHeader(TEXT("BUILDING BLUEPRINTS (CON-04)"), FLinearColor(0.42f, 0.78f, 1.0f, 1.0f));
		const FString PlotId = ActivePlot.PlotId;
		DynamicListBox->AddChildToVerticalBox(MakeDynamicButton(
			FString::Printf(TEXT("+ Save Current Structure on %s as Blueprint"), *ActivePlot.DisplayName),
			FLinearColor(0.22f, 0.50f, 0.80f, 1.0f),
			[this, Sys, PlotId]() {
				Sys->SavePlotAsBlueprint(PlotId, FString());
				RebuildTabContents();
			}));

		for (const FCountyBuildingTemplate& BP : Sys->GetBlueprints())
		{
			const FCountyMaterialCost BOM = UCountyConstructionSubsystem::ComputeTemplateMaterialCost(BP);
			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			if (UVerticalBoxSlot* RS = DynamicListBox->AddChildToVerticalBox(Row))
			{
				RS->SetPadding(FMargin(0.0f, 5.0f));
			}
			UTextBlock* Txt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Txt->SetText(FText::FromString(FString::Printf(
				TEXT("%s (%s · %d modules, %d machines)\nBOM: Conc %d · Lum %d · Fast %d · Glass %d · Clad %d"),
				*BP.DisplayName, *BP.Category, BP.Modules.Num(), BP.Machines.Num(),
				BOM.Concrete, BOM.Lumber, BOM.Fasteners, BOM.Glass, BOM.Cladding)));
			Txt->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 10));
			Txt->SetColorAndOpacity(FSlateColor(FLinearColor::White));
			if (UHorizontalBoxSlot* TS = Row->AddChildToHorizontalBox(Txt))
			{
				TS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			}
			const FString TId = BP.TemplateId;
			Row->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Order BOM"), FLinearColor(0.90f, 0.42f, 0.08f, 1.0f), [this, BOM, BP]() {
				CartMaterials = BOM;
				CartMachines.Reset();
				for (const FCountyTemplateMachineSpec& M : BP.Machines) CartMachines.Add(M.MachineKind);
				CurrentTab = EPhoneTab::BuildMart;
				if (FeedbackText) FeedbackText->SetText(FText::FromString(TEXT("Loaded Blueprint BOM into BuildMart cart! Click DISPATCH TRUCK below.")));
				RebuildTabContents();
			}));
			Row->AddChildToHorizontalBox(MakeDynamicButton(TEXT("Build Now"), FLinearColor(0.18f, 0.62f, 0.34f, 1.0f), [this, Sys, PlotId, TId]() {
				FString Reason;
				Sys->ApplyBlueprintToPlot(PlotId, TId, Reason);
				if (FeedbackText) FeedbackText->SetText(FText::FromString(Reason));
				RebuildTabContents();
			}));
		}
	}
	else // Orders & Wallet Ledger
	{
		AddRowHeader(TEXT("ACTIVE DELIVERIES & TRUCK DISPATCH TRACKER"), FLinearColor(0.98f, 0.72f, 0.25f, 1.0f));
		for (const FCountyDeliveryOrder& O : Sys->GetActiveAndRecentOrders())
		{
			UTextBlock* T = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			T->SetText(FText::FromString(FString::Printf(
				TEXT("%s · %s · $%lld · [%s]"), *O.OrderId, *O.PlotDisplayName, O.TotalCostCents / 100, *O.StatusLabel)));
			T->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 10));
			T->SetColorAndOpacity(FSlateColor(O.bCompleted ? FLinearColor(0.45f, 0.95f, 0.55f) : FLinearColor(1.0f, 0.80f, 0.25f)));
			DynamicListBox->AddChildToVerticalBox(T);
		}
		AddRowHeader(TEXT("BANK LEDGER"), FLinearColor(0.65f, 0.88f, 1.0f, 1.0f));
		for (const FString& Entry : Sys->GetTransactionLog())
		{
			UTextBlock* T = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			T->SetText(FText::FromString(Entry));
			T->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 10));
			T->SetColorAndOpacity(FSlateColor(FLinearColor(0.85f, 0.90f, 0.95f)));
			DynamicListBox->AddChildToVerticalBox(T);
		}
	}

	// Update Cart Footer
	if (CartSummaryText)
	{
		int64 CartCents = 0;
		for (int32 i = 0; i < static_cast<int32>(ECountyMaterialType::Count); ++i)
		{
			const ECountyMaterialType T = static_cast<ECountyMaterialType>(i);
			CartCents += static_cast<int64>(CartMaterials.GetByType(T)) * UCountyConstructionSubsystem::GetMaterialUnitPriceCents(T);
		}
		for (const ECountyMachineKind M : CartMachines) CartCents += ACountyPlacedMachine::GetMachinePriceCents(M);
		CartSummaryText->SetText(FText::FromString(FString::Printf(
			TEXT("Cart: %d mats, %d machines  ·  Total: $%lld"),
			CartMaterials.TotalUnits(), CartMachines.Num(), CartCents / 100)));
	}
}
