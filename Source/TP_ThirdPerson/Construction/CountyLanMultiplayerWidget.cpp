// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyLanMultiplayerWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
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

	AddText(TEXT("HOW TO SET UP LAN MULTIPLAYER (STEP-BY-STEP INSTRUCTIONS):"), 12, FLinearColor(1.0f, 0.80f, 0.25f), true, 6.0f);
	AddText(
		TEXT("1. SAME NETWORK OR VIRTUAL LAN: Connect all PCs to the same Wi-Fi/Ethernet router (or Tailscale / ZeroTier / Radmin VPN).\n")
		TEXT("2. ALLOW UDP PORT 7777 IN FIREWALL (Run on Host PC if friends cannot connect):\n")
		TEXT("   · Windows PowerShell (Admin): netsh advfirewall firewall add rule name=\"EnterpriseCounty_LAN\" dir=in action=allow protocol=UDP localport=7777\n")
		TEXT("   · Ubuntu Linux: sudo ufw allow 7777/udp\n")
		TEXT("3. HOST PLAYER: Click 'HOST LAN MATCH' below. The game restarts as a Listen Server on port 7777. Share your LAN IPv4 above.\n")
		TEXT("4. JOINING PLAYERS: Launch the game, press [F4], type the Host's IPv4 (or 127.0.0.1 for local dual-window test), and click 'JOIN LAN MATCH'."),
		10, FLinearColor(0.88f, 0.93f, 0.98f), false, 14.0f);

	// Host + Copy IP Row
	UHorizontalBox* HostRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* HR = Box->AddChildToVerticalBox(HostRow))
	{
		HR->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));
	}
	UButton* HostBtn = MakeBtn(TEXT(" HOST LAN MATCH (?listen on Port 7777) "), FLinearColor(0.16f, 0.62f, 0.34f, 1.0f));
	HostBtn->OnClicked.AddDynamic(this, &UCountyLanMultiplayerWidget::OnHostLanClicked);
	if (UHorizontalBoxSlot* S1 = HostRow->AddChildToHorizontalBox(HostBtn))
	{
		S1->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		S1->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
	}
	UButton* CopyBtn = MakeBtn(TEXT(" Copy My LAN IP "), FLinearColor(0.22f, 0.44f, 0.68f, 1.0f));
	CopyBtn->OnClicked.AddDynamic(this, &UCountyLanMultiplayerWidget::OnCopyIpHintClicked);
	HostRow->AddChildToHorizontalBox(CopyBtn);

	// Join Row
	AddText(TEXT("JOIN AN EXISTING LAN SESSION:"), 11, FLinearColor(0.45f, 0.85f, 1.0f), true, 4.0f);
	UHorizontalBox* JoinRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* JR = Box->AddChildToVerticalBox(JoinRow))
	{
		JR->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));
	}
	JoinIpInput = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass());
	JoinIpInput->SetText(FText::FromString(TEXT("127.0.0.1")));
	if (UHorizontalBoxSlot* JI = JoinRow->AddChildToHorizontalBox(JoinIpInput))
	{
		JI->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		JI->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
	}
	UButton* JoinBtn = MakeBtn(TEXT(" JOIN LAN MATCH "), FLinearColor(0.90f, 0.44f, 0.08f, 1.0f));
	JoinBtn->OnClicked.AddDynamic(this, &UCountyLanMultiplayerWidget::OnJoinLanClicked);
	JoinRow->AddChildToHorizontalBox(JoinBtn);

	StatusBannerText = AddText(TEXT("Ready to Host or Join a County LAN session."), 11, FLinearColor(0.85f, 0.90f, 0.95f), false, 0.0f);
}

void UCountyLanMultiplayerWidget::RefreshNetworkInfo()
{
	if (LocalIpText)
	{
		const FString Ip = DetectLocalLanIPv4();
		LocalIpText->SetText(FText::FromString(FString::Printf(
			TEXT("Your LAN IPv4 Address: %s   (Listen Port: 7777)"), *Ip)));
	}
}

void UCountyLanMultiplayerWidget::OnHostLanClicked()
{
	UWorld* World = GetWorld();
	if (!World) return;

	if (StatusBannerText)
	{
		StatusBannerText->SetText(FText::FromString(FString::Printf(
			TEXT("Starting LAN Listen Server at %s:7777..."), *DetectLocalLanIPv4())));
	}
	if (!GIsAutomationTesting)
	{
		const FString LevelName = TEXT("/Game/County/Maps/Lvl_CountyDrivingSandbox");
		UGameplayStatics::OpenLevel(World, FName(*LevelName), true, TEXT("listen"));
	}
}

void UCountyLanMultiplayerWidget::OnJoinLanClicked()
{
	APlayerController* PC = GetOwningPlayer();
	if (!PC || !JoinIpInput) return;
	const FString TargetIp = JoinIpInput->GetText().ToString().TrimStartAndEnd();
	if (TargetIp.IsEmpty())
	{
		if (StatusBannerText) StatusBannerText->SetText(FText::FromString(TEXT("Enter a valid Host IPv4 address first.")));
		return;
	}
	const FString TravelAddr = TargetIp.Contains(TEXT(":")) ? TargetIp : FString::Printf(TEXT("%s:7777"), *TargetIp);
	if (StatusBannerText)
	{
		StatusBannerText->SetText(FText::FromString(FString::Printf(TEXT("Connecting to %s..."), *TravelAddr)));
	}
	if (!GIsAutomationTesting)
	{
		PC->ClientTravel(TravelAddr, TRAVEL_Absolute);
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
