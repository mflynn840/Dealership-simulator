// Copyright Epic Games, Inc. All Rights Reserved.

#include "TP_VehicleAdvPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "Combat/CountyCombatHUDWidget.h"
#include "Combat/CountyCombatLifeComponent.h"
#include "Combat/CountyEquipmentComponent.h"
#include "Combat/CountyHealthComponent.h"
#include "Combat/CountyRadioBroadcastSubsystem.h"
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
#include "Opening/CountyOpeningSequence.h"
#include "Phone/CountyPhoneScreenComponent.h"
#include "TP_ThirdPersonCharacter.h"
#include "TP_VehicleAdvGameMode.h"
#include "TP_VehicleAdvPawn.h"
#include "TP_VehicleAdvUI.h"
#include "TP_VehicleAdv.h"
#include "Tutorial/CountyArrivalAttendant.h"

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
	if (IsPhoneOpen())
	{
		CloseMenus();
	}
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
	if (OpeningStep == EOpeningStep::Film && OpeningSequence.IsValid())
	{
		OpeningSequence->FinishFilm();
		return;
	}
	if (!IsLocalController() || !GetPawn() || bCountyLobbyOpen || ObservedDeadPawn.IsValid() || IsOpeningOverlayBlockingPlay())
	{
		return;
	}
	if ((GraphicsSettingsWidget && GraphicsSettingsWidget->IsInViewport()) ||
		(ControlsMenuWidget && ControlsMenuWidget->IsInViewport()) ||
		(CharacterCustomizationWidget && CharacterCustomizationWidget->IsInViewport()) ||
		(WeaponWheelWidget && WeaponWheelWidget->IsInViewport()) ||
		(IsPhoneOpen()) ||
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
	if (Context == ECountyMenuContext::Title || Context == ECountyMenuContext::Lobby)
	{
		if (CombatHUD)
		{
			CombatHUD->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (VehicleUI)
		{
			VehicleUI->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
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

bool ATP_VehicleAdvPlayerController::StageCountyArrival(APawn* Visitor, ATP_VehicleAdvPawn* Car)
{
	if (!Visitor || !Car || !HasAuthority())
	{
		return false;
	}
	const FTransform RouteStart = UCountyRadioBroadcastSubsystem::GetDriveInStartTransform();
	const FVector Stop = RouteStart.TransformPosition(FVector(0.f, -275.f, 0.f));
	const FVector AttendantBase = RouteStart.TransformPosition(FVector(-110.f, -665.f, 0.f));
	const FVector VisitorBase = RouteStart.TransformPosition(FVector(-540.f, -665.f, 0.f));

	FCollisionQueryParams Query(SCENE_QUERY_STAT(CountyArrivalGround), false);
	Query.AddIgnoredActor(Car);
	Query.AddIgnoredActor(Visitor);
	const auto FloorPosition = [this, &Query](const FVector& Position, float CapsuleHeight)
	{
		FHitResult Ground;
		const FVector Up(0.f, 0.f, 950.f);
		const bool bGround = GetWorld()->LineTraceSingleByChannel(Ground, Position + Up, Position - Up, ECC_WorldStatic, Query);
		FVector Result = Position;
		Result.Z = (bGround ? Ground.ImpactPoint.Z : Position.Z - 23.f) + CapsuleHeight;
		return Result;
	};

	const FVector AttendantPosition = FloorPosition(AttendantBase, 98.f);
	const FVector VisitorPosition = FloorPosition(VisitorBase, 98.f);
	const FRotator AttendantFacing = (VisitorPosition - AttendantPosition).GetSafeNormal2D().Rotation();
	FActorSpawnParameters Spawn;
	Spawn.Owner = this;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	ACountyArrivalAttendant* Attendant = GetWorld()->SpawnActor<ACountyArrivalAttendant>(AttendantPosition, AttendantFacing, Spawn);
	if (!Attendant)
	{
		return false;
	}
	ArrivalAttendant = Attendant;
	ArrivalCar = Car;
	Attendant->AssignVisitor(Visitor);
	Car->SetActorLocationAndRotation(FloorPosition(Stop, 34.f), RouteStart.Rotator(), false, nullptr, ETeleportType::TeleportPhysics);
	ParkVehicleSafely(Car);
	const FRotator VisitorFacing = (AttendantPosition - VisitorPosition).GetSafeNormal2D().Rotation();
	Visitor->SetActorLocationAndRotation(VisitorPosition, VisitorFacing, false, nullptr, ETeleportType::TeleportPhysics);
	if (UCountyRadioBroadcastSubsystem* Radio = GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>())
	{
		Radio->SetArrivalDocumentState(true, false);
	}
	UE_LOG(LogTP_VehicleAdv, Display, TEXT("County arrival: staged attendant, visitor on foot, and parked car."));
	return true;
}

bool ATP_VehicleAdvPlayerController::CanEnterArrivalVehicle(AActor* Vehicle) const
{
	const ACountyArrivalAttendant* Attendant = ArrivalAttendant.Get();
	return !Attendant || (Attendant->HasIssuedDocument() && Vehicle == ArrivalCar.Get());
}

void ATP_VehicleAdvPlayerController::StartArrivalDriveIfReady(ATP_VehicleAdvPawn* Car)
{
	const ACountyArrivalAttendant* Attendant = ArrivalAttendant.Get();
	if (!Car || Car != ArrivalCar.Get() || !Attendant || !Attendant->HasIssuedDocument())
	{
		return;
	}
	ArrivalAttendant.Reset();
	ArrivalCar.Reset();
	if (UCountyRadioBroadcastSubsystem* Radio = GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>())
	{
		Radio->BeginPlayerDrivenIntro(Car);
	}
	UE_LOG(LogTP_VehicleAdv, Display, TEXT("County arrival: player entered the parked car and started the drive."));
}

bool ATP_VehicleAdvPlayerController::IsPhoneOpen() const
{
	return PhoneWidget && (PhoneWidget->IsInViewport() || IsValid(PhoneScreen));
}

void ATP_VehicleAdvPlayerController::SetPhoneSurface(bool bPhysicalScreen)
{
	if (!PhoneWidget)
	{
		return;
	}
	ClosePhoneSurface();
	PhoneWidget->SetDeviceScreenMode(bPhysicalScreen);
	if (bPhysicalScreen)
	{
		if (ATP_ThirdPersonCharacter* PlayerCharacter = Cast<ATP_ThirdPersonCharacter>(GetPawn()))
		{
			PhoneScreen = NewObject<UCountyPhoneScreenComponent>(PlayerCharacter, TEXT("LocalPhoneDisplay"));
			PhoneScreen->SetWorldTransform(UCountyPhoneScreenComponent::GetDisplayTransform(*PlayerCharacter));
			PhoneScreen->SetWidget(PhoneWidget);
			PhoneScreen->RegisterComponent();
		}
	}
	if (!PhoneScreen)
	{
		PhoneWidget->SetDeviceScreenMode(false);
		PhoneWidget->AddToViewport(55);
	}
	FInputModeGameAndUI Mode;
	if (!PhoneScreen)
	{
		Mode.SetWidgetToFocus(PhoneWidget->TakeWidget());
	}
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	Mode.SetHideCursorDuringCapture(false);
	SetInputMode(Mode);
}

void ATP_VehicleAdvPlayerController::UpdatePhoneSurface()
{
	if (!IsLocalController() || !IsPhoneOpen())
	{
		return;
	}
	const ATP_ThirdPersonCharacter* PlayerCharacter = Cast<ATP_ThirdPersonCharacter>(GetPawn());
	const bool bPhysicalScreen = PlayerCharacter && PlayerCharacter->IsFirstPersonView();
	if (bPhysicalScreen != IsValid(PhoneScreen))
	{
		SetPhoneSurface(bPhysicalScreen);
	}
	else if (PhoneScreen && PlayerCharacter)
	{
		PhoneScreen->SetWorldTransform(UCountyPhoneScreenComponent::GetDisplayTransform(*PlayerCharacter));
	}
}

void ATP_VehicleAdvPlayerController::ClosePhoneSurface()
{
	if (PhoneScreen)
	{
		PhoneScreen->SetWidget(nullptr);
		PhoneScreen->DestroyComponent();
		PhoneScreen = nullptr;
	}
	if (PhoneWidget && PhoneWidget->IsInViewport())
	{
		PhoneWidget->RemoveFromParent();
	}
}
