// Copyright Epic Games, Inc. All Rights Reserved.

#include "TP_VehicleAdvPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "Combat/CountyCombatHUDWidget.h"
#include "Combat/CountyCombatLifeComponent.h"
#include "Combat/CountyEquipmentComponent.h"
#include "Combat/CountyHealthComponent.h"
#include "Combat/CountyWeaponWheelWidget.h"
#include "Construction/CountyConstructionSubsystem.h"
#include "Construction/CountyLanMultiplayerWidget.h"
#include "Construction/CountyPhoneWidget.h"
#include "Construction/CountySaveSubsystem.h"
#include "CountySimUI/CharacterCustomizationWidget.h"
#include "CountySimUI/ControlsMenuWidget.h"
#include "CountySimUI/GraphicsSettingsWidget.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Lifecycle/CountyGameMenu.h"
#include "Lifecycle/CountyLanSessionSubsystem.h"
#include "TP_ThirdPersonCharacter.h"
#include "TP_VehicleAdvGameMode.h"
#include "TP_VehicleAdvPawn.h"

void ATP_VehicleAdvPlayerController::AcknowledgePossession(APawn* InPawn)
{
	Super::AcknowledgePossession(InPawn);
	if (GetNetMode() != NM_Client)
	{
		return;
	}
	const ATP_ThirdPersonCharacter* PlayerCharacter = Cast<ATP_ThirdPersonCharacter>(InPawn);
	VehiclePawn = Cast<ATP_VehicleAdvPawn>(InPawn);
	SetOnFootMappingsActive(PlayerCharacter != nullptr);
	SetVehicleMappingsActive(VehiclePawn != nullptr);
	SetVehicleMouseLookMappingActive(VehiclePawn != nullptr);
	if (CombatHUD)
	{
		CombatHUD->SetHealthSource(PlayerCharacter ? PlayerCharacter->GetHealthComponent() : nullptr);
	}
}

void ATP_VehicleAdvPlayerController::SprintPressed()
{
	if (CombatEquipment)
	{
		CombatEquipment->SetSprintingRequested(true);
	}
}

void ATP_VehicleAdvPlayerController::SprintReleased()
{
	if (CombatEquipment && !IsInputKeyDown(EKeys::LeftShift) && !IsInputKeyDown(EKeys::RightShift))
	{
		CombatEquipment->SetSprintingRequested(false);
	}
}

void ATP_VehicleAdvPlayerController::HandleMenuEscape()
{
	if (!IsLocalController() || !GetPawn() || bCountyLobbyOpen || ObservedDeadPawn.IsValid())
	{
		return;
	}
	if ((GraphicsSettingsWidget && GraphicsSettingsWidget->IsInViewport()) ||
		(ControlsMenuWidget && ControlsMenuWidget->IsInViewport()) ||
		(CharacterCustomizationWidget && CharacterCustomizationWidget->IsInViewport()) ||
		(WeaponWheelWidget && WeaponWheelWidget->IsInViewport()) ||
		(PhoneWidget && PhoneWidget->IsInViewport()) ||
		(LanWidget && LanWidget->IsInViewport()))
	{
		CloseMenus();
		return;
	}
	if (CombatHUD && CombatHUD->IsFullMapOpen())
	{
		CombatHUD->ToggleFullMap();
		return;
	}
	if (CountyGameMenu && CountyGameMenu->IsInViewport())
	{
		DismissCountyMenu();
		return;
	}
	ShowCountyMenu(ECountyMenuContext::Pause);
}

void ATP_VehicleAdvPlayerController::ShowCountyMenu(ECountyMenuContext Context)
{
	if (!IsLocalController())
	{
		return;
	}
	if (!CountyGameMenu)
	{
		CountyGameMenu = CreateWidget<UCountyGameMenu>(this, UCountyGameMenu::StaticClass());
	}
	if (!CountyGameMenu)
	{
		return;
	}
	CloseMenus();
	if (CombatEquipment)
	{
		CombatEquipment->SetSprintingRequested(false);
		CombatEquipment->StopFire();
		CombatEquipment->SetAiming(false);
	}
	if (Context == ECountyMenuContext::Pause && GetNetMode() == NM_Standalone && !IsPaused())
	{
		bPausedForCountyMenu = SetPause(true);
	}
	if (!CountyGameMenu->IsInViewport())
	{
		CountyGameMenu->AddToViewport(105);
	}
	CountyGameMenu->OnCommand.BindUObject(this, &ATP_VehicleAdvPlayerController::HandleCountyMenuCommand);
	CountyGameMenu->Show(Context);
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(CountyGameMenu->TakeWidget());
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Mode);
	FlushPressedKeys();
	SetShowMouseCursor(true);
}

void ATP_VehicleAdvPlayerController::DismissCountyMenu()
{
	if (CountyGameMenu)
	{
		CountyGameMenu->ShowHome();
		CountyGameMenu->RemoveFromParent();
	}
	if (bPausedForCountyMenu)
	{
		SetPause(false);
		bPausedForCountyMenu = false;
	}
	FlushPressedKeys();
	CloseMenus();
}

void ATP_VehicleAdvPlayerController::HandleCountyMenuCommand(ECountyMenuCommand Command)
{
	switch (Command)
	{
	case ECountyMenuCommand::Resume:
		DismissCountyMenu();
		break;
	case ECountyMenuCommand::OpenLan:
		ToggleLanMenu();
		if (LanWidget)
		{
			FInputModeUIOnly Mode;
			Mode.SetWidgetToFocus(LanWidget->TakeWidget());
			SetInputMode(Mode);
		}
		break;
	case ECountyMenuCommand::StartLobby:
		if (ATP_VehicleAdvGameMode* Mode = GetWorld()->GetAuthGameMode<ATP_VehicleAdvGameMode>())
		{
			Mode->StartCountyLobby(this);
		}
		break;
	case ECountyMenuCommand::ReturnToTitle:
		if (UCountyLanSessionSubsystem* LAN = GetGameInstance()->GetSubsystem<UCountyLanSessionSubsystem>())
		{
			LAN->LeaveSession();
		}
		if (UCountySaveSubsystem* Saves = GetGameInstance()->GetSubsystem<UCountySaveSubsystem>())
		{
			Saves->CancelPendingTravel();
		}
		DismissCountyMenu();
		UGameplayStatics::OpenLevel(this, UCountyGameMenu::GetCountyMap(), true, TEXT("CountyTitle=1"));
		break;
	case ECountyMenuCommand::Quit:
		UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
		break;
	}
}

void ATP_VehicleAdvPlayerController::ClientSetCountyLobby_Implementation(bool bInLobby)
{
	if (bInLobby)
	{
		bCountyLobbyOpen = true;
		ShowCountyMenu(ECountyMenuContext::Lobby);
	}
	else if (bCountyLobbyOpen)
	{
		bCountyLobbyOpen = false;
		DismissCountyMenu();
	}
}

void ATP_VehicleAdvPlayerController::UpdateCountyGameOver()
{
	if (!IsLocalController() || GIsAutomationTesting)
	{
		return;
	}
	ATP_ThirdPersonCharacter* PlayerCharacter = Cast<ATP_ThirdPersonCharacter>(GetPawn());
	const UCountyHealthComponent* Health = PlayerCharacter ? PlayerCharacter->GetHealthComponent() : nullptr;
	if (!Health || !Health->IsDead())
	{
		ObservedDeadPawn.Reset();
		GameOverAt = 0.0;
		return;
	}
	if (ObservedDeadPawn != PlayerCharacter)
	{
		ObservedDeadPawn = PlayerCharacter;
		GameOverAt = GetWorld()->GetRealTimeSeconds() + 1.4;
		CloseMenus();
		PlayerCharacter->SetFirstPersonOnFootView_Implementation(false, true);
	}
	if (GameOverAt > 0.0 && GetWorld()->GetRealTimeSeconds() >= GameOverAt)
	{
		GameOverAt = 0.0;
		ShowCountyMenu(ECountyMenuContext::GameOver);
	}
}
