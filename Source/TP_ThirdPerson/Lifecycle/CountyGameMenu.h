// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "Construction/CountySaveSubsystem.h"
#include "CountyGameMenu.generated.h"

class UTextBlock;
class UVerticalBox;
class UBorder;
class UCanvasPanelSlot;
class USoundBase;

enum class ECountyMenuContext : uint8 { Title, Pause, GameOver, Lobby };
enum class ECountyMenuPage : uint8 { Home, Load, Save, Settings, Credits, Confirm, NewGame };
enum class ECountyMenuCommand : uint8 { Resume, OpenLan, StartLobby, ReturnToTitle, Quit };

DECLARE_DELEGATE_OneParam(FCountyMenuCommand, ECountyMenuCommand);

UCLASS()
class UCountyMenuButton : public UButton
{
	GENERATED_BODY()
public:
	void SetAction(FSimpleDelegate InAction);

private:
	UFUNCTION()
	void Invoke();
	FSimpleDelegate Action;
};

/** One local navigation surface used by the title, pause, lobby and death flows. */
UCLASS()
class TP_THIRDPERSON_API UCountyGameMenu : public UUserWidget
{
	GENERATED_BODY()
public:
	void Show(ECountyMenuContext NewContext);
	void ShowHome();
	void SetStatus(const FText& Text);
	FCountyMenuCommand OnCommand;
	static FName GetCountyMap();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& Geometry, float DeltaSeconds) override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
	void Render();
	void AddAction(const FText& Label, FSimpleDelegate Action, bool bEnabled = true, bool bPrimary = false);
	void AddTitleWordmark();
	void AddLabel(const FText& Label, int32 FontSize, const FLinearColor& Color);
	void AddSlotActions(bool bWrite);
	void Confirm(const FText& Message, FSimpleDelegate Action);
	void BeginNewGame();
	void TravelToNewGame();
	void TravelToSlot(ECountySaveSlot Slot);
	void LoadLatest();
	void ReturnToTitle();
	void Quit();
	void Back();
	void OnSaveFinished(ECountySaveSlot SaveSlot, bool bSuccess);
	bool IsSolo() const;

	UFUNCTION()
	void CloseChild();

	UCountySaveSubsystem* GetSaves() const;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> ContentBox;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StatusText;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> ChildMenu;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Backdrop;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Panel;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanelSlot> PanelSlot;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> MenuHoverSound;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> MenuConfirmSound;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> MenuBackSound;

	ECountyMenuContext Context = ECountyMenuContext::Title;
	ECountyMenuPage Page = ECountyMenuPage::Home;
	ECountyMenuPage ConfirmReturn = ECountyMenuPage::Home;
	FSimpleDelegate PendingConfirmation;
	FText ConfirmationMessage;
	FText StatusMessage;
	TArray<FString> LobbyPlayerNames;
	bool bTravelRequested = false;
};
