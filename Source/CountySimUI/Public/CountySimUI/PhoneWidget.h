// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PhoneWidget.generated.h"

class UButton;
class UTextBlock;
class UVerticalBox;
class UHorizontalBox;
class UWidgetSwitcher;
class UCanvasPanel;
class UImage;
class UUserWidget;
class UScrollBox;
class UWrapBox;
class UProgressBar;
class UEditableTextBox;
class UComboBoxString;
class USlider;
class UCheckBox;
class UCountyPhoneWidget; // Existing phone widget for compatibility

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPhoneClosed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPhoneAppOpened, FName, AppId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPhoneNotificationAdded, FName, NotificationId);

UENUM(BlueprintType)
enum class EPhoneState : uint8
{
	Closed,
	Opening,
	Open,
	Closing
};

UENUM(BlueprintType)
enum class EAppScreen : uint8
{
	Home,
	Contacts,
	Messages,
	Banking,
	Maps,
	Quests,
	Business,
	Settings,
	AppContent // For dynamic app content
};

USTRUCT(BlueprintType)
struct FPhoneAppInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	FName AppId;

	UPROPERTY(BlueprintReadWrite)
	FText DisplayName;

	UPROPERTY(BlueprintReadWrite)
	FSlateBrush Icon;

	UPROPERTY(BlueprintReadWrite)
	EAppScreen Screen = EAppScreen::Home;

	UPROPERTY(BlueprintReadWrite)
	bool bIsSystemApp = true;
};

USTRUCT(BlueprintType)
struct FPhoneNotification
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	FName NotificationId;

	UPROPERTY(BlueprintReadWrite)
	FText Title;

	UPROPERTY(BlueprintReadWrite)
	FText Body;

	UPROPERTY(BlueprintReadWrite)
	FSlateBrush Icon;

	UPROPERTY(BlueprintReadWrite)
	FDateTime TimeReceived;

	UPROPERTY(BlueprintReadWrite)
	bool bRead = false;
};

/**
 * Modern smartphone UI inspired by GTA V's phone.
 * Features: Home screen with app grid, smooth transitions, notifications,
 * clock/status bar, and integrated apps for Contacts, Messages, Banking, Maps, Quests, Business, Settings.
 */
UCLASS()
class COUNTYSIMUI_API UPhoneWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	/** Called when phone is closed */
	UPROPERTY(BlueprintAssignable, Category = "Phone")
	FPhoneClosed OnClosed;

	/** Called when an app is opened */
	UPROPERTY(BlueprintAssignable, Category = "Phone")
	FPhoneAppOpened OnAppOpened;

	/** Called when a notification is added */
	UPROPERTY(BlueprintAssignable, Category = "Phone")
	FPhoneNotificationAdded OnNotificationAdded;

	/** Open the phone with animation */
	void OpenPhone();

	/** Close the phone with animation */
	void ClosePhone();

	/** Toggle phone open/closed */
	void TogglePhone();

	/** Check if phone is open */
	bool IsPhoneOpen() const { return bIsOpen; }

	/** Navigate to home screen */
	void GoHome();

	/** Navigate back to previous screen */
	void GoBack();

	/** Open a specific app by ID */
	void OpenApp(FName AppId);

	/** Add a notification */
	void AddNotification(FName NotificationId, const FText& Title, const FText& Body, const FSlateBrush* Icon = nullptr);

	/** Clear all notifications */
	void ClearNotifications();

	/** Update time display */
	void UpdateTimeDisplay();

	/** Set battery level (0.0 - 1.0) */
	void SetBatteryLevel(float Level);

	/** Set signal strength (0-4 bars) */
	void SetSignalStrength(int32 Bars);

protected:
	/** Phone state */

	/** App screen IDs */

	/** Current phone state */
	UPROPERTY(Transient)
	EPhoneState CurrentState = EPhoneState::Closed;

	/** Current app screen */
	UPROPERTY(Transient)
	EAppScreen CurrentAppScreen = EAppScreen::Home;

	/** Navigation history */
	UPROPERTY(Transient)
	TArray<EAppScreen> NavigationHistory;

	/** Is phone currently open */
	UPROPERTY(Transient)
	bool bIsOpen = false;

	/** Animation progress (0.0 - 1.0) */
	UPROPERTY(Transient)
	float AnimationProgress = 0.0f;

	/** Animation duration */
	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	float OpenAnimationDuration = 0.3f;

	/** Animation duration */
	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	float CloseAnimationDuration = 0.2f;

	/** Phone background */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UImage> PhoneBackground;

	/** Phone container (for slide animation) */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCanvasPanel> PhoneContainer;

	/** Status bar */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCanvasPanel> StatusBar;

	/** Time text */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UTextBlock> TimeText;

	/** Battery indicator */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UProgressBar> BatteryIndicator;

	/** Signal strength indicator */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UImage> SignalIndicator;

	/** Notification indicator */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UImage> NotificationIndicator;

	/** Notification count badge */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UTextBlock> NotificationCountText;

	/** Home screen app grid */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UWrapBox> HomeAppGrid;

	/** App screens container */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UWidgetSwitcher> AppScreenSwitcher;

	/** Home screen */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCanvasPanel> ScreenHome;

	/** Contacts screen */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCanvasPanel> ScreenContacts;

	/** Messages screen */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCanvasPanel> ScreenMessages;

	/** Banking screen */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCanvasPanel> ScreenBanking;

	/** Maps screen */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCanvasPanel> ScreenMaps;

	/** Quests screen */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCanvasPanel> ScreenQuests;

	/** Business screen */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCanvasPanel> ScreenBusiness;

	/** Settings screen */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCanvasPanel> ScreenSettings;

	/** Dynamic app content screen */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCanvasPanel> ScreenAppContent;

	/** Back button */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnBack;

	/** Home button */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UButton> BtnHome;

	/** Notification panel */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UVerticalBox> NotificationPanel;

	/** App data structure */

	/** Notification data structure */

	/** Available apps */
	UPROPERTY(Transient)
	TArray<FPhoneAppInfo> AvailableApps;

	/** Active notifications */
	UPROPERTY(Transient)
	TArray<FPhoneNotification> ActiveNotifications;

	/** Unread notification count */
	UPROPERTY(Transient)
	int32 UnreadNotificationCount = 0;

private:
	/** Initialize default apps */
	void InitializeApps();

	/** Build home screen app grid */
	void BuildHomeScreen();

	/** Create app button widget */
	UWidget* CreateAppButton(const FPhoneAppInfo& AppInfo);

	/** Switch to app screen with animation */
	void SwitchToAppScreen(EAppScreen NewScreen);

	/** Update status bar */
	void UpdateStatusBar();

	/** Build contacts screen */
	void BuildContactsScreen();

	/** Build messages screen */
	void BuildMessagesScreen();

	/** Build banking screen */
	void BuildBankingScreen();

	/** Build maps screen */
	void BuildMapsScreen();

	/** Build quests screen */
	void BuildQuestsScreen();

	/** Build business screen */
	void BuildBusinessScreen();

	/** Build settings screen */
	void BuildSettingsScreen();

	/** Button event handlers */
	UFUNCTION()
	void OnBackClicked();

	UFUNCTION()
	void OnHomeClicked();

	UFUNCTION()
	void OnAppButtonClicked(FName AppId);

	/** Animation */
	void UpdateAnimation(float DeltaTime);

	/** Input navigation */
	void NavigateUp();
	void NavigateDown();
	void NavigateLeft();
	void NavigateRight();
	void NavigateSelect();
	void NavigateBack();

	/** Focus management */
	TArray<TObjectPtr<UWidget>> FocusableWidgets;
	int32 CurrentFocusIndex = 0;
	void UpdateFocusableWidgets();
	void SetFocusToCurrent();
};