// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "CountySimUI/PhoneWidget.h"
#include "CountyActionButton.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/HorizontalBox.h"
#include "Components/WidgetSwitcher.h"
#include "Components/CanvasPanel.h"
#include "Components/Image.h"
#include "Blueprint/UserWidget.h"
#include "Components/WrapBox.h"
#include "Components/ProgressBar.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/Border.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"

void UPhoneWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	InitializeApps();

	// Bind button events
	if (BtnBack) BtnBack->OnClicked.AddDynamic(this, &UPhoneWidget::OnBackClicked);
	if (BtnHome) BtnHome->OnClicked.AddDynamic(this, &UPhoneWidget::OnHomeClicked);

	// Initially hidden
	if (PhoneContainer)
	{
		PhoneContainer->SetRenderTranslation(FVector2D(0.0f, 1200.0f)); // Start off-screen
	}
}

void UPhoneWidget::NativeConstruct()
{
	Super::NativeConstruct();

	BuildHomeScreen();
	BuildContactsScreen();
	BuildMessagesScreen();
	BuildBankingScreen();
	BuildMapsScreen();
	BuildQuestsScreen();
	BuildBusinessScreen();
	BuildSettingsScreen();

	UpdateStatusBar();
	UpdateTimeDisplay();
}

void UPhoneWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	UpdateAnimation(InDeltaTime);

	// Update time every second
	static float TimeAccumulator = 0.0f;
	TimeAccumulator += InDeltaTime;
	if (TimeAccumulator >= 1.0f)
	{
		UpdateTimeDisplay();
		TimeAccumulator = 0.0f;
	}
}

FReply UPhoneWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();

	if (Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up)
	{
		NavigateUp();
		return FReply::Handled();
	}
	else if (Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down)
	{
		NavigateDown();
		return FReply::Handled();
	}
	else if (Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left)
	{
		NavigateLeft();
		return FReply::Handled();
	}
	else if (Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right)
	{
		NavigateRight();
		return FReply::Handled();
	}
	else if (Key == EKeys::Enter || Key == EKeys::Gamepad_FaceButton_Bottom || Key == EKeys::Virtual_Accept)
	{
		NavigateSelect();
		return FReply::Handled();
	}
	else if (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right || Key == EKeys::Virtual_Back)
	{
		NavigateBack();
		return FReply::Handled();
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UPhoneWidget::InitializeApps()
{
	AvailableApps.Empty();

	// System apps
	AvailableApps.Add({ FName("Contacts"), FText::FromString(TEXT("Contacts")), FSlateBrush(), EAppScreen::Contacts, true });
	AvailableApps.Add({ FName("Messages"), FText::FromString(TEXT("Messages")), FSlateBrush(), EAppScreen::Messages, true });
	AvailableApps.Add({ FName("Banking"), FText::FromString(TEXT("Banking")), FSlateBrush(), EAppScreen::Banking, true });
	AvailableApps.Add({ FName("Maps"), FText::FromString(TEXT("Maps")), FSlateBrush(), EAppScreen::Maps, true });
	AvailableApps.Add({ FName("Quests"), FText::FromString(TEXT("Quests")), FSlateBrush(), EAppScreen::Quests, true });
	AvailableApps.Add({ FName("Business"), FText::FromString(TEXT("Business")), FSlateBrush(), EAppScreen::Business, true });
	AvailableApps.Add({ FName("Settings"), FText::FromString(TEXT("Settings")), FSlateBrush(), EAppScreen::Settings, true });
}

void UPhoneWidget::OpenPhone()
{
	if (bIsOpen || CurrentState == EPhoneState::Opening) return;

	CurrentState = EPhoneState::Opening;
	AnimationProgress = 0.0f;
	bIsOpen = true;

	// Set input mode to UI only
	APlayerController* PC = GetOwningPlayer();
	if (PC)
	{
		PC->SetShowMouseCursor(true);
		PC->SetInputMode(FInputModeUIOnly());
	}

	OnAppOpened.Broadcast(FName("Home"));
}

void UPhoneWidget::ClosePhone()
{
	if (!bIsOpen || CurrentState == EPhoneState::Closing) return;

	CurrentState = EPhoneState::Closing;
	AnimationProgress = 1.0f;

	// Restore input mode
	APlayerController* PC = GetOwningPlayer();
	if (PC)
	{
		PC->SetShowMouseCursor(false);
		PC->SetInputMode(FInputModeGameOnly());
	}
}

void UPhoneWidget::TogglePhone()
{
	if (bIsOpen)
	{
		ClosePhone();
	}
	else
	{
		OpenPhone();
	}
}

void UPhoneWidget::GoHome()
{
	SwitchToAppScreen(EAppScreen::Home);
	NavigationHistory.Empty();
}

void UPhoneWidget::GoBack()
{
	if (NavigationHistory.Num() > 0)
	{
		EAppScreen PreviousScreen = NavigationHistory.Pop();
		SwitchToAppScreen(PreviousScreen);
	}
	else
	{
		GoHome();
	}
}

void UPhoneWidget::OpenApp(FName AppId)
{
	for (const FPhoneAppInfo& App : AvailableApps)
	{
		if (App.AppId == AppId)
		{
			NavigationHistory.Add(CurrentAppScreen);
			SwitchToAppScreen(App.Screen);
			OnAppOpened.Broadcast(AppId);
			return;
		}
	}
}

void UPhoneWidget::AddNotification(FName NotificationId, const FText& Title, const FText& Body, const FSlateBrush* Icon)
{
	FPhoneNotification Notification;
	Notification.NotificationId = NotificationId;
	Notification.Title = Title;
	Notification.Body = Body;
	if (Icon) Notification.Icon = *Icon;
	Notification.TimeReceived = FDateTime::Now();
	Notification.bRead = false;

	ActiveNotifications.Add(Notification);
	UnreadNotificationCount++;

	// Update notification indicator
	if (NotificationCountText)
	{
		NotificationCountText->SetText(FText::FromString(FString::FromInt(UnreadNotificationCount)));
		NotificationCountText->SetVisibility(UnreadNotificationCount > 0 ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}

	OnNotificationAdded.Broadcast(NotificationId);
}

void UPhoneWidget::ClearNotifications()
{
	ActiveNotifications.Empty();
	UnreadNotificationCount = 0;

	if (NotificationCountText)
	{
		NotificationCountText->SetText(FText::GetEmpty());
		NotificationCountText->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UPhoneWidget::UpdateTimeDisplay()
{
	if (TimeText)
	{
		FDateTime Now = FDateTime::Now();
		FString TimeString = Now.ToString(TEXT("%H:%M"));
		TimeText->SetText(FText::FromString(TimeString));
	}
}

void UPhoneWidget::SetBatteryLevel(float Level)
{
	Level = FMath::Clamp(Level, 0.0f, 1.0f);
	if (BatteryIndicator)
	{
		BatteryIndicator->SetPercent(Level);
	}
}

void UPhoneWidget::SetSignalStrength(int32 Bars)
{
	Bars = FMath::Clamp(Bars, 0, 4);
	// Update signal indicator visual (would need different icons for each bar count)
}

void UPhoneWidget::BuildHomeScreen()
{
	if (!HomeAppGrid) return;

	HomeAppGrid->ClearChildren();

	for (const FPhoneAppInfo& App : AvailableApps)
	{
		UWidget* AppButton = CreateAppButton(App);
		if (AppButton)
		{
			HomeAppGrid->AddChild(AppButton);
		}
	}
}

UWidget* UPhoneWidget::CreateAppButton(const FPhoneAppInfo& AppInfo)
{
	UCountyActionButton* Button = NewObject<UCountyActionButton>(this);
	if (!Button) return nullptr;

	Button->SetVisibility(ESlateVisibility::Visible);

	UVerticalBox* Box = NewObject<UVerticalBox>(Button);
	if (Box)
	{
		// App icon
		UImage* Icon = NewObject<UImage>(Box);
		if (Icon)
		{
			// Use a placeholder - in real implementation, set actual icon brush
			Icon->SetDesiredSizeOverride(FVector2D(64.0f, 64.0f));
			Box->AddChildToVerticalBox(Icon);
		}

		// App name
		UTextBlock* NameText = NewObject<UTextBlock>(Box);
		if (NameText)
		{
			NameText->SetText(AppInfo.DisplayName);
			NameText->SetJustification(ETextJustify::Center);
			NameText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFontStyle("Regular", 12)));
			Box->AddChildToVerticalBox(NameText);
		}

		Button->AddChild(Box);
	}

	// Bind click event with app ID
	FName CapturedAppId = AppInfo.AppId;
	Button->SetAction([this, CapturedAppId]()
	{
		OnAppButtonClicked(CapturedAppId);
	});

	// Add to focusable widgets for home screen
	FocusableWidgets.Add(Button);

	return Button;
}

void UPhoneWidget::SwitchToAppScreen(EAppScreen NewScreen)
{
	if (CurrentAppScreen == NewScreen) return;

	CurrentAppScreen = NewScreen;

	if (AppScreenSwitcher)
	{
		switch (NewScreen)
		{
		case EAppScreen::Home:
			AppScreenSwitcher->SetActiveWidget(ScreenHome);
			break;
		case EAppScreen::Contacts:
			AppScreenSwitcher->SetActiveWidget(ScreenContacts);
			break;
		case EAppScreen::Messages:
			AppScreenSwitcher->SetActiveWidget(ScreenMessages);
			break;
		case EAppScreen::Banking:
			AppScreenSwitcher->SetActiveWidget(ScreenBanking);
			break;
		case EAppScreen::Maps:
			AppScreenSwitcher->SetActiveWidget(ScreenMaps);
			break;
		case EAppScreen::Quests:
			AppScreenSwitcher->SetActiveWidget(ScreenQuests);
			break;
		case EAppScreen::Business:
			AppScreenSwitcher->SetActiveWidget(ScreenBusiness);
			break;
		case EAppScreen::Settings:
			AppScreenSwitcher->SetActiveWidget(ScreenSettings);
			break;
		case EAppScreen::AppContent:
			AppScreenSwitcher->SetActiveWidget(ScreenAppContent);
			break;
		}
	}

	UpdateFocusableWidgets();
	SetFocusToCurrent();
}

void UPhoneWidget::UpdateStatusBar()
{
	// Status bar updates handled in NativeTick
}

void UPhoneWidget::BuildContactsScreen()
{
	if (!ScreenContacts) return;

	UVerticalBox* ContactsList = NewObject<UVerticalBox>(ScreenContacts);
	if (ContactsList)
	{
		// Placeholder contacts
		TArray<FString> Contacts = { TEXT("Alex Morgan"), TEXT("Jordan Reyes"), TEXT("Sam Chen"), TEXT("Taylor Kim"), TEXT("Morgan Davis") };
		
		for (const FString& Contact : Contacts)
		{
			UButton* ContactButton = NewObject<UButton>(ContactsList);
			if (ContactButton)
			{
				UTextBlock* ContactText = NewObject<UTextBlock>(ContactButton);
				if (ContactText)
				{
					ContactText->SetText(FText::FromString(Contact));
					ContactText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFontStyle("Regular", 16)));
					ContactButton->AddChild(ContactText);
				}
				ContactsList->AddChild(ContactButton);
			}
		}

		ScreenContacts->AddChild(ContactsList);
	}
}

void UPhoneWidget::BuildMessagesScreen()
{
	if (!ScreenMessages) return;

	UVerticalBox* MessagesList = NewObject<UVerticalBox>(ScreenMessages);
	if (MessagesList)
	{
		// Placeholder messages
		TArray<FString> Messages = { 
			TEXT("Alex: Meet at the dealership at 2pm"),
			TEXT("Jordan: Vehicle delivery scheduled"),
			TEXT("Bank: Payment of $5,000 received"),
			TEXT("System: Quest updated - New Business Opportunity")
		};
		
		for (const FString& Message : Messages)
		{
			UButton* MessageButton = NewObject<UButton>(MessagesList);
			if (MessageButton)
			{
				UTextBlock* MessageText = NewObject<UTextBlock>(MessageButton);
				if (MessageText)
				{
					MessageText->SetText(FText::FromString(Message));
					MessageText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFontStyle("Regular", 14)));
					MessageText->SetWrapTextAt(300.0f);
					MessageButton->AddChild(MessageText);
				}
				MessagesList->AddChild(MessageButton);
			}
		}

		ScreenMessages->AddChild(MessagesList);
	}
}

void UPhoneWidget::BuildBankingScreen()
{
	if (!ScreenBanking) return;

	UVerticalBox* BankingPanel = NewObject<UVerticalBox>(ScreenBanking);
	if (BankingPanel)
	{
		// Balance display
		UTextBlock* BalanceLabel = NewObject<UTextBlock>(BankingPanel);
		if (BalanceLabel)
		{
			BalanceLabel->SetText(FText::FromString(TEXT("Account Balance")));
			BalanceLabel->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFontStyle("Bold", 24)));
			BalanceLabel->SetJustification(ETextJustify::Center);
			BankingPanel->AddChild(BalanceLabel);
		}

		UTextBlock* BalanceAmount = NewObject<UTextBlock>(BankingPanel);
		if (BalanceAmount)
		{
			BalanceAmount->SetText(FText::FromString(TEXT("$1,250,000.00")));
			BalanceAmount->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFontStyle("Bold", 48)));
			BalanceAmount->SetJustification(ETextJustify::Center);
			BalanceAmount->SetColorAndOpacity(FLinearColor::Green);
			BankingPanel->AddChild(BalanceAmount);
		}

		// Action buttons
		UHorizontalBox* ActionButtons = NewObject<UHorizontalBox>(BankingPanel);
		if (ActionButtons)
		{
			TArray<FString> Actions = { TEXT("Transfer"), TEXT("Deposit"), TEXT("Withdraw"), TEXT("History") };
			for (const FString& Action : Actions)
			{
				UButton* ActionButton = NewObject<UButton>(ActionButtons);
				if (ActionButton)
				{
					UTextBlock* ActionText = NewObject<UTextBlock>(ActionButton);
					if (ActionText)
					{
						ActionText->SetText(FText::FromString(Action));
						ActionText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFontStyle("Regular", 14)));
						ActionButton->AddChild(ActionText);
					}
					ActionButtons->AddChild(ActionButton);
				}
			}
			BankingPanel->AddChild(ActionButtons);
		}

		ScreenBanking->AddChild(BankingPanel);
	}
}

void UPhoneWidget::BuildMapsScreen()
{
	if (!ScreenMaps) return;

	UVerticalBox* MapsPanel = NewObject<UVerticalBox>(ScreenMaps);
	if (MapsPanel)
	{
		UTextBlock* MapsTitle = NewObject<UTextBlock>(MapsPanel);
		if (MapsTitle)
		{
			MapsTitle->SetText(FText::FromString(TEXT("Enterprise County Map")));
			MapsTitle->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFontStyle("Bold", 24)));
			MapsTitle->SetJustification(ETextJustify::Center);
			MapsPanel->AddChild(MapsTitle);
		}

		// Placeholder map image
		UImage* MapImage = NewObject<UImage>(MapsPanel);
		if (MapImage)
		{
			MapImage->SetDesiredSizeOverride(FVector2D(400.0f, 300.0f));
			MapsPanel->AddChild(MapImage);
		}

		// Location buttons
		UVerticalBox* LocationsList = NewObject<UVerticalBox>(MapsPanel);
		if (LocationsList)
		{
			TArray<FString> Locations = { 
				TEXT("Dealership"), TEXT("Town Hall"), TEXT("Gas Station"), 
				TEXT("Hospital"), TEXT("Police Station"), TEXT("Your Property") 
			};
			
			for (const FString& Location : Locations)
			{
				UButton* LocButton = NewObject<UButton>(LocationsList);
				if (LocButton)
				{
					UTextBlock* LocText = NewObject<UTextBlock>(LocButton);
					if (LocText)
					{
						LocText->SetText(FText::FromString(TEXT("Navigate to ") + Location));
						LocText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFontStyle("Regular", 14)));
						LocButton->AddChild(LocText);
					}
					LocationsList->AddChild(LocButton);
				}
			}
		}
		MapsPanel->AddChild(LocationsList);

		ScreenMaps->AddChild(MapsPanel);
	}
}

void UPhoneWidget::BuildQuestsScreen()
{
	if (!ScreenQuests) return;

	UVerticalBox* QuestsList = NewObject<UVerticalBox>(ScreenQuests);
	if (QuestsList)
	{
		UTextBlock* QuestsTitle = NewObject<UTextBlock>(QuestsList);
		if (QuestsTitle)
		{
			QuestsTitle->SetText(FText::FromString(TEXT("Active Quests")));
			QuestsTitle->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFontStyle("Bold", 24)));
			QuestsTitle->SetJustification(ETextJustify::Center);
			QuestsList->AddChild(QuestsTitle);
		}

		// Placeholder quests
		TArray<FString> Quests = { 
			TEXT("Welcome to Enterprise County - Meet Alex at Town Hall"),
			TEXT("First Vehicle Purchase - Visit the Dealership"),
			TEXT("Establish Business - Purchase a Plot"),
			TEXT("Complete Tutorial Tour")
		};
		
		for (const FString& Quest : Quests)
		{
			UButton* QuestButton = NewObject<UButton>(QuestsList);
			if (QuestButton)
			{
				UTextBlock* QuestText = NewObject<UTextBlock>(QuestButton);
				if (QuestText)
				{
					QuestText->SetText(FText::FromString(Quest));
					QuestText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFontStyle("Regular", 14)));
					QuestText->SetWrapTextAt(350.0f);
					QuestButton->AddChild(QuestText);
				}
				QuestsList->AddChild(QuestButton);
			}
		}

		ScreenQuests->AddChild(QuestsList);
	}
}

void UPhoneWidget::BuildBusinessScreen()
{
	if (!ScreenBusiness) return;

	UVerticalBox* BusinessPanel = NewObject<UVerticalBox>(ScreenBusiness);
	if (BusinessPanel)
	{
		UTextBlock* BusinessTitle = NewObject<UTextBlock>(BusinessPanel);
		if (BusinessTitle)
		{
			BusinessTitle->SetText(FText::FromString(TEXT("Business Management")));
			BusinessTitle->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFontStyle("Bold", 24)));
			BusinessTitle->SetJustification(ETextJustify::Center);
			BusinessPanel->AddChild(BusinessTitle);
		}

		// Business list placeholder
		TArray<FString> Businesses = { 
			TEXT("Main Dealership - $125,000/mo revenue"),
			TEXT("Downtown Retail - $45,000/mo revenue"),
			TEXT("Industrial Warehouse - $80,000/mo revenue")
		};
		
		for (const FString& Biz : Businesses)
		{
			UButton* BizButton = NewObject<UButton>(BusinessPanel);
			if (BizButton)
			{
				UTextBlock* BizText = NewObject<UTextBlock>(BizButton);
				if (BizText)
				{
					BizText->SetText(FText::FromString(Biz));
					BizText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFontStyle("Regular", 14)));
					BizButton->AddChild(BizText);
				}
				BusinessPanel->AddChild(BizButton);
			}
		}

		// New business button
		UButton* NewBizButton = NewObject<UButton>(BusinessPanel);
		if (NewBizButton)
		{
			UTextBlock* NewBizText = NewObject<UTextBlock>(NewBizButton);
			if (NewBizText)
			{
				NewBizText->SetText(FText::FromString(TEXT("+ Start New Business")));
				NewBizText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFontStyle("Bold", 16)));
				NewBizText->SetColorAndOpacity(FLinearColor::Green);
				NewBizButton->AddChild(NewBizText);
			}
			BusinessPanel->AddChild(NewBizButton);
		}

		ScreenBusiness->AddChild(BusinessPanel);
	}
}

void UPhoneWidget::BuildSettingsScreen()
{
	if (!ScreenSettings) return;

	UVerticalBox* SettingsList = NewObject<UVerticalBox>(ScreenSettings);
	if (SettingsList)
	{
		UTextBlock* SettingsTitle = NewObject<UTextBlock>(SettingsList);
		if (SettingsTitle)
		{
			SettingsTitle->SetText(FText::FromString(TEXT("Phone Settings")));
			SettingsTitle->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFontStyle("Bold", 24)));
			SettingsTitle->SetJustification(ETextJustify::Center);
			SettingsList->AddChild(SettingsTitle);
		}

		// Settings options
		TArray<FString> Settings = { 
			TEXT("Notifications"), TEXT("Display"), TEXT("Sounds"), 
			TEXT("Privacy"), TEXT("Accounts"), TEXT("About") 
		};
		
		for (const FString& Setting : Settings)
		{
			UButton* SettingButton = NewObject<UButton>(SettingsList);
			if (SettingButton)
			{
				UTextBlock* SettingText = NewObject<UTextBlock>(SettingButton);
				if (SettingText)
				{
					SettingText->SetText(FText::FromString(Setting));
					SettingText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFontStyle("Regular", 16)));
					SettingButton->AddChild(SettingText);
				}
				SettingsList->AddChild(SettingButton);
			}
		}

		ScreenSettings->AddChild(SettingsList);
	}
}

void UPhoneWidget::OnBackClicked()
{
	GoBack();
}

void UPhoneWidget::OnHomeClicked()
{
	GoHome();
}

void UPhoneWidget::OnAppButtonClicked(FName AppId)
{
	OpenApp(AppId);
}

void UPhoneWidget::UpdateAnimation(float DeltaTime)
{
	if (CurrentState == EPhoneState::Opening)
	{
		AnimationProgress += DeltaTime / OpenAnimationDuration;
		if (AnimationProgress >= 1.0f)
		{
			AnimationProgress = 1.0f;
			CurrentState = EPhoneState::Open;
		}
	}
	else if (CurrentState == EPhoneState::Closing)
	{
		AnimationProgress -= DeltaTime / CloseAnimationDuration;
		if (AnimationProgress <= 0.0f)
		{
			AnimationProgress = 0.0f;
			CurrentState = EPhoneState::Closed;
			bIsOpen = false;
			OnClosed.Broadcast();
		}
	}

	// Apply slide animation to phone container
	if (PhoneContainer)
	{
		float TargetY = FMath::Lerp(1200.0f, 0.0f, AnimationProgress);
		PhoneContainer->SetRenderTranslation(FVector2D(0.0f, TargetY));
	}
}

void UPhoneWidget::UpdateFocusableWidgets()
{
	FocusableWidgets.Empty();
	CurrentFocusIndex = 0;

	switch (CurrentAppScreen)
	{
	case EAppScreen::Home:
		// Focusable widgets are the app buttons (added in BuildHomeScreen)
		if (BtnBack) FocusableWidgets.Add(BtnBack);
		if (BtnHome) FocusableWidgets.Add(BtnHome);
		break;

	case EAppScreen::Contacts:
	case EAppScreen::Messages:
	case EAppScreen::Banking:
	case EAppScreen::Maps:
	case EAppScreen::Quests:
	case EAppScreen::Business:
	case EAppScreen::Settings:
		if (BtnBack) FocusableWidgets.Add(BtnBack);
		if (BtnHome) FocusableWidgets.Add(BtnHome);
		// Child widgets of each screen would be added here
		break;
	}
}

void UPhoneWidget::SetFocusToCurrent()
{
	if (FocusableWidgets.IsValidIndex(CurrentFocusIndex))
	{
		FocusableWidgets[CurrentFocusIndex]->SetFocus();
	}
}

void UPhoneWidget::NavigateUp()
{
	if (FocusableWidgets.Num() == 0) return;

	CurrentFocusIndex = (CurrentFocusIndex - 1 + FocusableWidgets.Num()) % FocusableWidgets.Num();
	SetFocusToCurrent();
}

void UPhoneWidget::NavigateDown()
{
	if (FocusableWidgets.Num() == 0) return;

	CurrentFocusIndex = (CurrentFocusIndex + 1) % FocusableWidgets.Num();
	SetFocusToCurrent();
}

void UPhoneWidget::NavigateLeft()
{
	// For home screen grid navigation
	if (CurrentAppScreen == EAppScreen::Home && FocusableWidgets.Num() > 0)
	{
		// Simple left navigation - would need grid-aware logic for proper UX
		CurrentFocusIndex = FMath::Max(0, CurrentFocusIndex - 4); // Approximate row up
		SetFocusToCurrent();
	}
}

void UPhoneWidget::NavigateRight()
{
	if (CurrentAppScreen == EAppScreen::Home && FocusableWidgets.Num() > 0)
	{
		CurrentFocusIndex = FMath::Min(FocusableWidgets.Num() - 1, CurrentFocusIndex + 4); // Approximate row down
		SetFocusToCurrent();
	}
}

void UPhoneWidget::NavigateSelect()
{
	if (FocusableWidgets.IsValidIndex(CurrentFocusIndex))
	{
		UWidget* Widget = FocusableWidgets[CurrentFocusIndex];
		if (UButton* Button = Cast<UButton>(Widget))
		{
			Button->OnClicked.Broadcast();
		}
	}
}

void UPhoneWidget::NavigateBack()
{
	if (CurrentAppScreen == EAppScreen::Home)
	{
		ClosePhone();
	}
	else
	{
		GoBack();
	}
}