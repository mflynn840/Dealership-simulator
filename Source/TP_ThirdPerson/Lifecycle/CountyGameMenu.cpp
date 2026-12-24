// Copyright Epic Games, Inc. All Rights Reserved.

#include "Lifecycle/CountyGameMenu.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ScrollBox.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "CountySimUI/ControlsMenuWidget.h"
#include "CountySimUI/GraphicsSettingsWidget.h"
#include "CountySimUI/LocalSettingsWidget.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Lifecycle/CountyLanSessionSubsystem.h"
#include "Sound/SoundBase.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "CountyGameMenu"

namespace
{
	const FLinearColor Paper(0.94f, 0.93f, 0.88f);
	const FLinearColor Muted(0.69f, 0.73f, 0.70f);
	const FLinearColor Amber(0.89f, 0.69f, 0.35f);
	const FLinearColor DarkInk(0.024f, 0.030f, 0.021f);
}

void UCountyMenuButton::SetAction(FSimpleDelegate InAction)
{
	Action = MoveTemp(InAction);
	OnClicked.AddUniqueDynamic(this, &UCountyMenuButton::Invoke);
}

void UCountyMenuButton::Invoke()
{
	FSimpleDelegate Copy = Action;
	Copy.ExecuteIfBound();
}

FName UCountyGameMenu::GetCountyMap()
{
	return TEXT("/Game/County/Maps/Lvl_CountyDrivingSandbox");
}

void UCountyGameMenu::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Root;

	Backdrop = WidgetTree->ConstructWidget<UBorder>();
	UCanvasPanelSlot* BackdropSlot = Root->AddChildToCanvas(Backdrop);
	BackdropSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
	BackdropSlot->SetOffsets(FMargin(0.f));

	Panel = WidgetTree->ConstructWidget<UBorder>();
	PanelSlot = Root->AddChildToCanvas(Panel);
	PanelSlot->SetOffsets(FMargin(0.f));

	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
	Panel->SetContent(Scroll);
	ContentBox = WidgetTree->ConstructWidget<UVerticalBox>();
	Scroll->AddChild(ContentBox);
	MenuHoverSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/County/Audio/SFX/SFX_PhoneClick.SFX_PhoneClick"));
	MenuConfirmSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/County/Audio/SFX/SFX_UI_Confirm.SFX_UI_Confirm"));
	MenuBackSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/County/Audio/SFX/SFX_UI_Cancel.SFX_UI_Cancel"));
	if (UCountySaveSubsystem* Saves = GetSaves())
	{
		Saves->OnSaveFinished.AddUObject(this, &UCountyGameMenu::OnSaveFinished);
	}
}

UCountySaveSubsystem* UCountyGameMenu::GetSaves() const
{
	return GetGameInstance() ? GetGameInstance()->GetSubsystem<UCountySaveSubsystem>() : nullptr;
}

bool UCountyGameMenu::IsSolo() const
{
	return GetWorld() && GetWorld()->GetNetMode() == NM_Standalone;
}

void UCountyGameMenu::Show(ECountyMenuContext NewContext)
{
	Context = NewContext;
	const bool bTitle = Context == ECountyMenuContext::Title;
	Backdrop->SetBrush(FSlateColorBrush(FLinearColor(0.014f, 0.021f, 0.019f, bTitle ? 0.14f : 0.96f)));
	Panel->SetBrush(FSlateRoundedBoxBrush(FLinearColor(0.022f, 0.033f, 0.029f, bTitle ? 0.94f : 1.f),
		12.f, FLinearColor(0.22f, 0.28f, 0.24f, 0.72f), 1.f));
	Panel->SetPadding(bTitle ? FMargin(30.f, 25.f) : FMargin(36.f, 26.f));
	PanelSlot->SetAnchors(bTitle ? FAnchors(0.055f, 0.095f, 0.39f, 0.905f) : FAnchors(0.24f, 0.08f, 0.76f, 0.92f));
	LobbyPlayerNames.Reset();
	bTravelRequested = false;
	StatusMessage = FText::GetEmpty();
	ShowHome();
}

void UCountyGameMenu::ShowHome()
{
	CloseChild();
	Page = ECountyMenuPage::Home;
	Render();
}

void UCountyGameMenu::SetStatus(const FText& Text)
{
	StatusMessage = Text;
	if (StatusText)
	{
		StatusText->SetText(Text);
	}
}

void UCountyGameMenu::AddLabel(const FText& Label, int32 FontSize, const FLinearColor& Color)
{
	UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>();
	Text->SetText(Label);
	Text->SetColorAndOpacity(Color);
	Text->SetFont(FCoreStyle::GetDefaultFontStyle(FontSize >= 22 ? "Bold" : "Regular", FontSize));
	Text->SetAutoWrapText(true);
	ContentBox->AddChildToVerticalBox(Text)->SetPadding(FMargin(0.f, 0.f, 0.f, 9.f));
}

void UCountyGameMenu::AddTitleWordmark()
{
	UScaleBox* Fit = WidgetTree->ConstructWidget<UScaleBox>();
	Fit->SetStretch(EStretch::ScaleToFitX);
	Fit->SetStretchDirection(EStretchDirection::DownOnly);
	ContentBox->AddChildToVerticalBox(Fit)->SetPadding(FMargin(0.f, 0.f, 0.f, 23.f));
	UVerticalBox* Wordmark = WidgetTree->ConstructWidget<UVerticalBox>();
	CastChecked<UScaleBoxSlot>(Fit->AddChild(Wordmark))->SetHorizontalAlignment(HAlign_Left);

	const auto AddWord = [this, Wordmark](const FText& Word, float Size, int32 Tracking, const FLinearColor& Color)
	{
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>();
		FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", Size);
		Font.LetterSpacing = Tracking;
		Text->SetFont(Font);
		Text->SetText(Word);
		Text->SetColorAndOpacity(Color);
		Wordmark->AddChildToVerticalBox(Text);
	};
	AddWord(LOCTEXT("TitleEnterprise", "ENTERPRISE"), 35.f, 105, Paper);
	AddWord(LOCTEXT("TitleCounty", "COUNTY"), 60.f, 45, Amber);
}

void UCountyGameMenu::AddAction(const FText& Label, FSimpleDelegate Action, bool bEnabled, bool bPrimary)
{
	UCountyMenuButton* Button = WidgetTree->ConstructWidget<UCountyMenuButton>();
	Button->SetAction(MoveTemp(Action));
	Button->SetIsEnabled(bEnabled && !bTravelRequested);
	const FLinearColor Base = bPrimary ? Amber : FLinearColor(0.046f, 0.066f, 0.056f);
	const FLinearColor Stroke(0.19f, 0.26f, 0.21f);
	FSlateSound Hover;
	Hover.SetResourceObject(MenuHoverSound);
	FSlateSound Pressed;
	Pressed.SetResourceObject(MenuConfirmSound);
	FButtonStyle Style;
	Style.SetNormal(FSlateRoundedBoxBrush(Base, 6.f, Stroke, 1.f));
	Style.SetHovered(FSlateRoundedBoxBrush(FMath::Lerp(Base, Paper, 0.14f), 6.f, Amber, 1.f));
	Style.SetPressed(FSlateRoundedBoxBrush(Base * 0.74f, 6.f, Amber, 1.f));
	Style.SetDisabled(FSlateRoundedBoxBrush(FLinearColor(0.035f, 0.046f, 0.039f), 6.f));
	Style.SetNormalPadding(FMargin(0.f)).SetPressedPadding(FMargin(0.f));
	Style.SetHoveredSound(Hover).SetPressedSound(Pressed);
	Button->SetStyle(Style);

	UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>();
	Text->SetText(Label);
	Text->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 14));
	Text->SetColorAndOpacity(!bEnabled ? Muted : (bPrimary ? DarkInk : Paper));
	UButtonSlot* TextSlot = CastChecked<UButtonSlot>(Button->AddChild(Text));
	TextSlot->SetHorizontalAlignment(HAlign_Left);
	TextSlot->SetPadding(FMargin(14.f, 8.f));
	ContentBox->AddChildToVerticalBox(Button)->SetPadding(FMargin(0.f, 0.f, 0.f, 5.f));
}

void UCountyGameMenu::Render()
{
	if (!ContentBox)
	{
		return;
	}
	ContentBox->ClearChildren();
	StatusText = nullptr;
	if (Context != ECountyMenuContext::Title || Page != ECountyMenuPage::Home)
	{
		AddLabel(LOCTEXT("Brand", "ENTERPRISE COUNTY"), 13, Amber);
	}

	const auto Route = [this](ECountyMenuPage Target)
	{
		return FSimpleDelegate::CreateWeakLambda(this, [this, Target] { Page = Target; Render(); });
	};
	const auto Action = [this](auto Method)
	{
		return FSimpleDelegate::CreateUObject(this, Method);
	};
	const auto Command = [this](ECountyMenuCommand Value)
	{
		return FSimpleDelegate::CreateWeakLambda(this, [this, Value] { OnCommand.ExecuteIfBound(Value); });
	};

	UCountySaveSubsystem* Saves = GetSaves();
	ECountySaveSlot Latest;
	const bool bHasCheckpoint = IsSolo() && Saves && Saves->FindLatestValidSlot(Latest);
	switch (Page)
	{
	case ECountyMenuPage::Home:
		switch (Context)
		{
		case ECountyMenuContext::Title:
			AddTitleWordmark();
			AddAction(LOCTEXT("Continue", "Continue"), Action(&UCountyGameMenu::LoadLatest), bHasCheckpoint, bHasCheckpoint);
			AddAction(LOCTEXT("New", "New Game"), Action(&UCountyGameMenu::BeginNewGame), true, !bHasCheckpoint);
			AddAction(LOCTEXT("Load", "Load Game"), Route(ECountyMenuPage::Load));
			AddAction(LOCTEXT("LAN", "Play LAN"), Command(ECountyMenuCommand::OpenLan));
			AddAction(LOCTEXT("Settings", "Settings"), Route(ECountyMenuPage::Settings));
			AddAction(LOCTEXT("Credits", "Credits"), Route(ECountyMenuPage::Credits));
			break;
		case ECountyMenuContext::Pause:
			AddLabel(LOCTEXT("Paused", "Game Menu"), 34, Paper);
			AddAction(LOCTEXT("Resume", "Resume Game"), Command(ECountyMenuCommand::Resume));
			AddAction(LOCTEXT("Save", "Save Game"), Route(ECountyMenuPage::Save),
				Saves && Saves->CanSave(GetOwningPlayer()));
			AddAction(LOCTEXT("Load", "Load Game"), Route(ECountyMenuPage::Load), IsSolo());
			AddAction(LOCTEXT("Settings", "Settings"), Route(ECountyMenuPage::Settings));
			AddAction(IsSolo() ? LOCTEXT("Return", "Return to Main Menu") : LOCTEXT("Disconnect", "Disconnect"),
				Action(&UCountyGameMenu::ReturnToTitle));
			break;
		case ECountyMenuContext::GameOver:
			AddLabel(LOCTEXT("GameOver", "Game Over"), 40, Paper);
			if (IsSolo())
			{
				AddLabel(bHasCheckpoint ? LOCTEXT("Recover", "Resume from a saved checkpoint.") :
					LOCTEXT("NoCheckpoint", "No valid checkpoint is available."), 15, Muted);
			}
			else
			{
				AddLabel(LOCTEXT("LANDeath", "The LAN session is still running."), 15, Muted);
			}
			AddAction(LOCTEXT("Restart", "Restart from Last Save"), Action(&UCountyGameMenu::LoadLatest), bHasCheckpoint);
			AddAction(LOCTEXT("Load", "Load Game"), Route(ECountyMenuPage::Load), IsSolo());
			AddAction(LOCTEXT("Return", "Return to Main Menu"), Action(&UCountyGameMenu::ReturnToTitle));
			break;
		case ECountyMenuContext::Lobby:
			AddLabel(LOCTEXT("Lobby", "LAN Lobby"), 34, Paper);
			if (const AGameStateBase* State = GetWorld()->GetGameState())
			{
				LobbyPlayerNames.Reset();
				for (const APlayerState* Player : State->PlayerArray)
				{
					if (Player)
					{
						AddLabel(FText::FromString(Player->GetPlayerName()), 15, Muted);
						LobbyPlayerNames.Add(Player->GetPlayerName());
					}
				}
			}
			AddAction(LOCTEXT("StartGame", "Start Game"), Command(ECountyMenuCommand::StartLobby),
				GetWorld()->GetNetMode() == NM_ListenServer);
			AddAction(LOCTEXT("Disconnect", "Disconnect"), Action(&UCountyGameMenu::ReturnToTitle));
			if (const UCountyLanSessionSubsystem* Sessions = GetGameInstance()->GetSubsystem<UCountyLanSessionSubsystem>();
				Sessions && GetWorld()->GetNetMode() == NM_ListenServer)
			{
				AddLabel(Sessions->GetStatus(), 13, Muted);
			}
			break;
		}
		if (Context != ECountyMenuContext::Lobby)
		{
			AddAction(LOCTEXT("Quit", "Quit Game"), Action(&UCountyGameMenu::Quit));
		}
		break;
	case ECountyMenuPage::Load:
		AddLabel(LOCTEXT("Load", "Load Game"), 32, Paper);
		AddSlotActions(false);
		break;
	case ECountyMenuPage::Save:
		AddLabel(LOCTEXT("Save", "Save Game"), 32, Paper);
		AddSlotActions(true);
		break;
	case ECountyMenuPage::Settings:
	{
		AddLabel(LOCTEXT("Settings", "Settings"), 32, Paper);
		AddAction(LOCTEXT("Display", "Display and Graphics"), FSimpleDelegate::CreateWeakLambda(this, [this]
		{
			if (UGraphicsSettingsWidget* Graphics = CreateWidget<UGraphicsSettingsWidget>(GetOwningPlayer()))
			{
				ChildMenu = Graphics;
				Graphics->OnCloseRequested.AddUniqueDynamic(this, &UCountyGameMenu::CloseChild);
				SetVisibility(ESlateVisibility::Collapsed);
				Graphics->AddToViewport(120);
				Graphics->SetUserFocus(GetOwningPlayer());
			}
		}));
		AddAction(LOCTEXT("LocalSettings", "Camera and Audio"), FSimpleDelegate::CreateWeakLambda(this, [this]
		{
			if (ULocalSettingsWidget* Settings = CreateWidget<ULocalSettingsWidget>(GetOwningPlayer()))
			{
				ChildMenu = Settings;
				Settings->OnCloseRequested.AddUniqueDynamic(this, &UCountyGameMenu::CloseChild);
				SetVisibility(ESlateVisibility::Collapsed);
				Settings->AddToViewport(120);
				Settings->SetUserFocus(GetOwningPlayer());
			}
		}));
		break;
	}
	case ECountyMenuPage::Credits:
		AddLabel(LOCTEXT("Credits", "Credits"), 32, Paper);
		AddLabel(LOCTEXT("CreditsText", "Enterprise County\nBuilt with Unreal Engine.\nThird-party content credits and licenses are included with the game."), 18, Muted);
		break;
	case ECountyMenuPage::Confirm:
		AddLabel(ConfirmationMessage, 23, Paper);
		AddAction(LOCTEXT("Cancel", "Cancel"), Action(&UCountyGameMenu::Back));
		AddAction(LOCTEXT("Confirm", "Confirm"), FSimpleDelegate::CreateWeakLambda(this, [this]
		{
			FSimpleDelegate Confirmed = MoveTemp(PendingConfirmation);
			Page = ConfirmReturn;
			Confirmed.ExecuteIfBound();
			Render();
		}));
		break;
	case ECountyMenuPage::NewGame:
		AddLabel(LOCTEXT("New", "New Game"), 32, Paper);
		AddLabel(LOCTEXT("CountySelection", "County   Enterprise County"), 16, Muted);
		AddAction(LOCTEXT("StartOpening", "Start New Game"), Action(&UCountyGameMenu::TravelToNewGame));
		break;
	}

	if (Page != ECountyMenuPage::Home && Page != ECountyMenuPage::Confirm)
	{
		AddAction(LOCTEXT("Back", "Back"), Action(&UCountyGameMenu::Back));
	}
	StatusText = WidgetTree->ConstructWidget<UTextBlock>();
	StatusText->SetAutoWrapText(true);
	StatusText->SetColorAndOpacity(Amber);
	StatusText->SetText(StatusMessage);
	ContentBox->AddChildToVerticalBox(StatusText)->SetPadding(FMargin(0.f, 8.f, 0.f, 0.f));
}

void UCountyGameMenu::AddSlotActions(bool bWrite)
{
	UCountySaveSubsystem* Saves = GetSaves();
	if (!Saves)
	{
		return;
	}
	for (const FCountySaveSlotInfo& Info : Saves->GetSlots())
	{
		const ECountySaveSlot SaveSlot = Info.Slot;
		const bool bManual = SaveSlot != ECountySaveSlot::Autosave;
		AddLabel(Info.DisplayName, 17, Paper);
		if (Info.bValid)
		{
			const FTimespan Duration = FTimespan::FromSeconds(Info.PlaytimeSeconds);
			AddLabel(FText::Format(LOCTEXT("Metadata", "{0} · {1} · {2}\n{3} UTC · {4}h {5}m"),
				FText::FromString(Info.CharacterName), FText::FromString(Info.Location),
				FText::FromString(Info.Mission), FText::FromString(Info.SavedAtUtc.ToString(TEXT("%Y-%m-%d %H:%M"))),
				FText::AsNumber(FMath::FloorToInt(Duration.GetTotalHours())), FText::AsNumber(Duration.GetMinutes())), 13, Muted);
		}
		else
		{
			AddLabel(LOCTEXT("EmptySlot", "Empty"), 13, Muted);
		}
		if (bWrite && bManual)
		{
			AddAction(Info.bValid ? LOCTEXT("Overwrite", "Overwrite") : LOCTEXT("SaveHere", "Save Here"),
				FSimpleDelegate::CreateWeakLambda(this, [this, SaveSlot, bExisting = Info.bValid]
				{
					const FSimpleDelegate Write = FSimpleDelegate::CreateWeakLambda(this, [this, SaveSlot]
					{
						const bool bAccepted = GetSaves()->RequestManualSave(GetOwningPlayer(), SaveSlot);
						SetStatus(bAccepted ? LOCTEXT("Saving", "Saving…") : LOCTEXT("SaveRejected", "Saving is unavailable right now."));
					});
					if (bExisting)
					{
						Confirm(LOCTEXT("ConfirmOverwrite", "Replace this manual save?"), Write);
					}
					else
					{
						Write.ExecuteIfBound();
					}
				}), Saves->CanSave(GetOwningPlayer()) && !Saves->IsSaving());
		}
		if (!bWrite && Info.bValid)
		{
			AddAction(LOCTEXT("LoadSlot", "Load"), FSimpleDelegate::CreateWeakLambda(this, [this, SaveSlot]
			{
				if (Context == ECountyMenuContext::Pause)
				{
					Confirm(LOCTEXT("ConfirmLoad", "Load this checkpoint and leave the current game?"),
						FSimpleDelegate::CreateUObject(this, &UCountyGameMenu::TravelToSlot, SaveSlot));
				}
				else
				{
					TravelToSlot(SaveSlot);
				}
			}), IsSolo());
		}
		if (bManual && Info.bValid)
		{
			AddAction(LOCTEXT("DeleteSlot", "Delete Save"), FSimpleDelegate::CreateWeakLambda(this, [this, SaveSlot]
			{
				Confirm(LOCTEXT("ConfirmDelete", "Permanently delete this manual save?"),
					FSimpleDelegate::CreateWeakLambda(this, [this, SaveSlot]
					{
						const bool bDeleted = GetSaves()->DeleteManualSave(SaveSlot);
						SetStatus(bDeleted ? LOCTEXT("Deleted", "Save deleted.") : LOCTEXT("DeleteFailed", "The save could not be deleted."));
					}));
			}), IsSolo() && !Saves->IsSaving());
		}
	}
}

void UCountyGameMenu::Confirm(const FText& Message, FSimpleDelegate Action)
{
	ConfirmationMessage = Message;
	PendingConfirmation = MoveTemp(Action);
	ConfirmReturn = Page;
	Page = ECountyMenuPage::Confirm;
	Render();
}

void UCountyGameMenu::BeginNewGame()
{
	UCountySaveSubsystem* Saves = GetSaves();
	if (Saves)
	{
		for (const FCountySaveSlotInfo& Info : Saves->GetSlots())
		{
			if (Info.Slot == ECountySaveSlot::Autosave && Info.bValid)
			{
				Confirm(LOCTEXT("ConfirmNew", "Starting a new game replaces the current autosave."), FSimpleDelegate::CreateWeakLambda(this, [this]
				{
					Page = ECountyMenuPage::NewGame;
				}));
				return;
			}
		}
	}
	Page = ECountyMenuPage::NewGame;
	Render();
}

void UCountyGameMenu::TravelToNewGame()
{
	if (bTravelRequested || !GetSaves())
	{
		return;
	}
	GetSaves()->StageNewGame(true);
	bTravelRequested = true;
	SetStatus(LOCTEXT("Loading", "Loading Enterprise County…"));
	Render();
	UGameplayStatics::OpenLevel(this, GetCountyMap(), true);
}

void UCountyGameMenu::TravelToSlot(ECountySaveSlot SaveSlot)
{
	if (bTravelRequested || !IsSolo() || !GetSaves() || !GetSaves()->StageLoad(SaveSlot))
	{
		const UCountySaveSubsystem* Saves = GetSaves();
		SetStatus(Saves && !Saves->GetLastError().IsEmpty() ? Saves->GetLastError() :
			LOCTEXT("LoadFailed", "This checkpoint could not be loaded."));
		return;
	}
	bTravelRequested = true;
	SetStatus(LOCTEXT("Loading", "Loading Enterprise County…"));
	Render();
	UGameplayStatics::SetGamePaused(this, false);
	UGameplayStatics::OpenLevel(this, GetCountyMap(), true);
}

void UCountyGameMenu::LoadLatest()
{
	ECountySaveSlot SaveSlot;
	if (GetSaves() && GetSaves()->FindLatestValidSlot(SaveSlot))
	{
		TravelToSlot(SaveSlot);
	}
	else
	{
		SetStatus(LOCTEXT("NoCheckpoint", "No valid checkpoint is available."));
	}
}

void UCountyGameMenu::ReturnToTitle()
{
	Confirm(IsSolo() ? LOCTEXT("ConfirmReturn", "Return to the main menu? Unsaved progress will be lost.") :
		LOCTEXT("ConfirmDisconnect", "Leave the LAN session? Unsaved progress may be lost."),
		FSimpleDelegate::CreateWeakLambda(this, [this] { OnCommand.ExecuteIfBound(ECountyMenuCommand::ReturnToTitle); }));
}

void UCountyGameMenu::Quit()
{
	Confirm(Context == ECountyMenuContext::Title ? LOCTEXT("ConfirmQuitTitle", "Quit Enterprise County?") :
		LOCTEXT("ConfirmQuit", "Quit Enterprise County? Unsaved progress may be lost."),
		FSimpleDelegate::CreateWeakLambda(this, [this] { OnCommand.ExecuteIfBound(ECountyMenuCommand::Quit); }));
}

void UCountyGameMenu::CloseChild()
{
	if (ChildMenu)
	{
		ChildMenu->RemoveFromParent();
		ChildMenu = nullptr;
		SetVisibility(ESlateVisibility::Visible);
		SetUserFocus(GetOwningPlayer());
	}
}

void UCountyGameMenu::Back()
{
	if (Page == ECountyMenuPage::Confirm)
	{
		Page = ConfirmReturn;
		PendingConfirmation.Unbind();
		Render();
	}
	else if (Page != ECountyMenuPage::Home)
	{
		ShowHome();
	}
	else if (Context == ECountyMenuContext::Pause)
	{
		OnCommand.ExecuteIfBound(ECountyMenuCommand::Resume);
	}
}

void UCountyGameMenu::NativeTick(const FGeometry& Geometry, float DeltaSeconds)
{
	Super::NativeTick(Geometry, DeltaSeconds);
	if (Context == ECountyMenuContext::Lobby && Page == ECountyMenuPage::Home)
	{
		if (const AGameStateBase* State = GetWorld()->GetGameState();
			State && State->PlayerArray.Num() != LobbyPlayerNames.Num())
		{
			Render();
		}
	}
}

void UCountyGameMenu::OnSaveFinished(ECountySaveSlot SaveSlot, bool bSuccess)
{
	if (!IsInViewport() || Page != ECountyMenuPage::Save || SaveSlot == ECountySaveSlot::Autosave)
	{
		return;
	}
	const UCountySaveSubsystem* Saves = GetSaves();
	SetStatus(bSuccess ? LOCTEXT("Saved", "Checkpoint saved.") :
		(Saves ? Saves->GetLastError() : LOCTEXT("SaveFailed", "The checkpoint could not be saved.")));
	Render();
}

FReply UCountyGameMenu::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (Event.GetKey() == EKeys::Escape && !bTravelRequested)
	{
		if (MenuBackSound && (Page != ECountyMenuPage::Home || Context == ECountyMenuContext::Pause))
		{
			UGameplayStatics::PlaySound2D(this, MenuBackSound);
		}
		Back();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(Geometry, Event);
}

#undef LOCTEXT_NAMESPACE
