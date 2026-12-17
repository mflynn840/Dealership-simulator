// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyLanMultiplayerWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ComboBoxString.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformApplicationMisc.h"
#include "IPAddress.h"
#include "Kismet/GameplayStatics.h"
#include "Lifecycle/CountyLanSessionSubsystem.h"
#include "Construction/CountySaveSubsystem.h"
#include "SocketSubsystem.h"
#include "Styling/CoreStyle.h"

FString UCountyLanMultiplayerWidget::DetectLocalLanIPv4()
{
	bool bCanBindAll = false;
	if (ISocketSubsystem* SocketSub = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM))
	{
		TSharedRef<FInternetAddr> LocalAddr = SocketSub->GetLocalHostAddr(*GLog, bCanBindAll);
		if (LocalAddr->IsValid())
		{
			return LocalAddr->ToString(false);
		}
	}
	return TEXT("127.0.0.1");
}

void UCountyLanMultiplayerWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildWidgetTree();
	if (UCountyLanSessionSubsystem* Sessions = GetGameInstance()->GetSubsystem<UCountyLanSessionSubsystem>())
	{
		Sessions->OnChanged.AddUObject(this, &UCountyLanMultiplayerWidget::RefreshSessions);
	}
	RefreshNetworkInfo();
}

void UCountyLanMultiplayerWidget::BuildWidgetTree()
{
	if (!WidgetTree) return;
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("LanRoot"));
	WidgetTree->RootWidget = Root;

	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Panel->SetBrushColor(FLinearColor(0.05f, 0.08f, 0.13f, 0.96f));
	Panel->SetPadding(FMargin(24.0f));
	UCanvasPanelSlot* PanelSlot = Root->AddChildToCanvas(Panel);
	PanelSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	PanelSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	PanelSlot->SetSize(FVector2D(720.0f, 560.0f));

	UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Panel->SetContent(Box);

	auto AddText = [&](const FString& Txt, int32 Size, const FLinearColor Col, bool bBold = false, float PadBottom = 6.0f) -> UTextBlock*
	{
		UTextBlock* T = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		T->SetText(FText::FromString(Txt));
		T->SetFont(FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size));
		T->SetColorAndOpacity(FSlateColor(Col));
		T->SetAutoWrapText(true);
		if (UVerticalBoxSlot* S = Box->AddChildToVerticalBox(T))
		{
			S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, PadBottom));
		}
		return T;
	};

	auto MakeBtn = [&](const FString& Label, const FLinearColor Bg) -> UButton*
	{
		UButton* B = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		B->SetBackgroundColor(Bg);
		UTextBlock* T = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		T->SetText(FText::FromString(Label));
		T->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 11));
		T->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		T->SetJustification(ETextJustify::Center);
		B->AddChild(T);
		return B;
	};

	UHorizontalBox* Header = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Box->AddChildToVerticalBox(Header);
	UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Title->SetText(FText::FromString(TEXT("ENTERPRISE COUNTY · LAN MULTIPLAYER & CO-OP")));
	Title->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 16));
	Title->SetColorAndOpacity(FSlateColor(FLinearColor(0.38f, 0.88f, 1.0f)));
	if (UHorizontalBoxSlot* HS = Header->AddChildToHorizontalBox(Title))
	{
		HS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		HS->SetVerticalAlignment(VAlign_Center);
	}
	UButton* CloseBtn = MakeBtn(TEXT(" CLOSE [F4] "), FLinearColor(0.65f, 0.16f, 0.16f, 1.0f));
	CloseBtn->OnClicked.AddDynamic(this, &UCountyLanMultiplayerWidget::OnCloseClicked);
	Header->AddChildToHorizontalBox(CloseBtn);

	LocalIpText = AddText(TEXT("Your LAN IPv4 Address: detecting..."), 13, FLinearColor(0.45f, 0.96f, 0.55f), true, 12.0f);

	AddText(TEXT("Host a game"), 14, FLinearColor::White, true);
	SessionName = WidgetTree->ConstructWidget<UEditableTextBox>();
	SessionName->SetText(FText::FromString(TEXT("Enterprise County")));
	Box->AddChildToVerticalBox(SessionName);
	UHorizontalBox* OptionsRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	Box->AddChildToVerticalBox(OptionsRow)->SetPadding(FMargin(0.f, 6.f));
	PlayerLimit = WidgetTree->ConstructWidget<UComboBoxString>();
	for (const int32 Limit : { 2, 4, 8, 16, 30 })
	{
		PlayerLimit->AddOption(FString::Printf(TEXT("%d players"), Limit));
	}
	PlayerLimit->SetSelectedIndex(2);
	OptionsRow->AddChildToHorizontalBox(PlayerLimit)->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
	HostWorld = WidgetTree->ConstructWidget<UComboBoxString>();
	OptionsRow->AddChildToHorizontalBox(HostWorld)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	// Host + Copy IP Row
	UHorizontalBox* HostRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* HR = Box->AddChildToVerticalBox(HostRow))
	{
		HR->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));
	}
	UButton* HostBtn = MakeBtn(TEXT(" Host Game "), FLinearColor(0.16f, 0.62f, 0.34f, 1.0f));
	HostBtn->OnClicked.AddDynamic(this, &UCountyLanMultiplayerWidget::OnHostLanClicked);
	if (UHorizontalBoxSlot* S1 = HostRow->AddChildToHorizontalBox(HostBtn))
	{
		S1->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		S1->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
	}
	UButton* CopyBtn = MakeBtn(TEXT(" Copy My LAN IP "), FLinearColor(0.22f, 0.44f, 0.68f, 1.0f));
	CopyBtn->OnClicked.AddDynamic(this, &UCountyLanMultiplayerWidget::OnCopyIpHintClicked);
	HostRow->AddChildToHorizontalBox(CopyBtn);

	AddText(TEXT("Find games"), 14, FLinearColor::White, true);
	UHorizontalBox* BrowseRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	Box->AddChildToVerticalBox(BrowseRow)->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));
	UButton* SearchButton = MakeBtn(TEXT(" Find / Refresh "), FLinearColor(0.22f, 0.44f, 0.68f));
	SearchButton->OnClicked.AddDynamic(this, &UCountyLanMultiplayerWidget::OnFindClicked);
	BrowseRow->AddChildToHorizontalBox(SearchButton);
	Results = WidgetTree->ConstructWidget<UComboBoxString>();
	BrowseRow->AddChildToHorizontalBox(Results)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	UButton* SelectButton = MakeBtn(TEXT(" Join Game "), FLinearColor(0.16f, 0.62f, 0.34f));
	SelectButton->OnClicked.AddDynamic(this, &UCountyLanMultiplayerWidget::OnJoinSelectedClicked);
	BrowseRow->AddChildToHorizontalBox(SelectButton);

	AddText(TEXT("Direct IP connection"), 14, FLinearColor::White, true);
	UHorizontalBox* JoinRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* JR = Box->AddChildToVerticalBox(JoinRow))
	{
		JR->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));
	}
	JoinIpInput = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass());
	JoinIpInput->SetHintText(FText::FromString(TEXT("Host IPv4 address")));
	if (UHorizontalBoxSlot* JI = JoinRow->AddChildToHorizontalBox(JoinIpInput))
	{
		JI->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		JI->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
	}
	UButton* JoinBtn = MakeBtn(TEXT(" Connect "), FLinearColor(0.90f, 0.44f, 0.08f, 1.0f));
	JoinBtn->OnClicked.AddDynamic(this, &UCountyLanMultiplayerWidget::OnJoinLanClicked);
	JoinRow->AddChildToHorizontalBox(JoinBtn);

	StatusBannerText = AddText(TEXT("Ready to Host or Join a County LAN session."), 11, FLinearColor(0.85f, 0.90f, 0.95f), false, 0.0f);
}

void UCountyLanMultiplayerWidget::RefreshNetworkInfo()
{
	if (LocalIpText)
	{
		LocalIpText->SetText(FText::FromString(FString::Printf(TEXT("This computer   %s:7777"), *DetectLocalLanIPv4())));
	}
	if (HostWorld)
	{
		HostWorld->ClearOptions();
		HostWorld->AddOption(TEXT("New world (replaces autosave)"));
		if (const UCountySaveSubsystem* Saves = GetGameInstance()->GetSubsystem<UCountySaveSubsystem>())
		{
			for (const FCountySaveSlotInfo& SaveSlot : Saves->GetSlots())
			{
				if (SaveSlot.bValid)
				{
					HostWorld->AddOption(SaveSlot.DisplayName.ToString());
				}
			}
		}
		HostWorld->SetSelectedIndex(0);
	}
	RefreshSessions();
}

void UCountyLanMultiplayerWidget::RefreshSessions()
{
	const UCountyLanSessionSubsystem* Sessions = GetGameInstance()->GetSubsystem<UCountyLanSessionSubsystem>();
	if (Results && StatusBannerText && Sessions)
	{
		Results->ClearOptions();
		for (const FString& Label : Sessions->GetResultLabels())
		{
			Results->AddOption(Label);
		}
		if (Results->GetOptionCount() > 0)
		{
			Results->SetSelectedIndex(0);
		}
		StatusBannerText->SetText(Sessions->GetStatus());
	}
}

void UCountyLanMultiplayerWidget::OnHostLanClicked()
{
	UCountyLanSessionSubsystem* Sessions = GetGameInstance()->GetSubsystem<UCountyLanSessionSubsystem>();
	UCountySaveSubsystem* Saves = GetGameInstance()->GetSubsystem<UCountySaveSubsystem>();
	if (!Sessions || !Saves || Sessions->IsBusy() || !GetWorld() || GetWorld()->GetNetMode() != NM_Standalone)
	{
		return;
	}
	const int32 WorldOption = HostWorld->GetSelectedIndex();
	if (WorldOption == 0)
	{
		Saves->StageNewGame();
	}
	else
	{
		bool bStaged = false;
		for (const FCountySaveSlotInfo& SaveSlot : Saves->GetSlots())
		{
			if (SaveSlot.bValid && SaveSlot.DisplayName.ToString() == HostWorld->GetSelectedOption())
			{
				bStaged = Saves->StageLoad(SaveSlot.Slot);
				break;
			}
		}
		if (!bStaged)
		{
			StatusBannerText->SetText(FText::FromString(TEXT("The selected world could not be loaded.")));
			return;
		}
	}
	if (!Sessions->HostLobby(SessionName->GetText().ToString(), FCString::Atoi(*PlayerLimit->GetSelectedOption())))
	{
		Saves->CancelPendingTravel();
		StatusBannerText->SetText(FText::FromString(TEXT("The LAN lobby could not be opened.")));
	}
}

void UCountyLanMultiplayerWidget::OnJoinLanClicked()
{
	APlayerController* Player = GetOwningPlayer();
	UCountyLanSessionSubsystem* Sessions = GetGameInstance()->GetSubsystem<UCountyLanSessionSubsystem>();
	if (Player && Sessions && JoinIpInput)
	{
		Sessions->JoinDirect(JoinIpInput->GetText().ToString(), *Player);
	}
}

void UCountyLanMultiplayerWidget::OnFindClicked()
{
	if (UCountyLanSessionSubsystem* Sessions = GetGameInstance()->GetSubsystem<UCountyLanSessionSubsystem>())
	{
		Sessions->FindGames();
	}
}

void UCountyLanMultiplayerWidget::OnJoinSelectedClicked()
{
	APlayerController* Player = GetOwningPlayer();
	UCountyLanSessionSubsystem* Sessions = GetGameInstance()->GetSubsystem<UCountyLanSessionSubsystem>();
	if (Player && Sessions && Results)
	{
		Sessions->JoinResult(Results->GetSelectedIndex(), *Player);
	}
}

void UCountyLanMultiplayerWidget::OnCopyIpHintClicked()
{
	const FString Ip = DetectLocalLanIPv4();
	FPlatformApplicationMisc::ClipboardCopy(*Ip);
	if (StatusBannerText)
	{
		StatusBannerText->SetText(FText::FromString(FString::Printf(TEXT("Copied LAN IP '%s' to clipboard!"), *Ip)));
	}
}

void UCountyLanMultiplayerWidget::OnCloseClicked()
{
	OnClosed.Broadcast();
}
