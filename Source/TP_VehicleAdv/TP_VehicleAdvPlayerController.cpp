// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.


#include "TP_VehicleAdvPlayerController.h"
#include "TP_VehicleAdvPawn.h"
#include "TP_VehicleAdvUI.h"
#include "TP_ThirdPersonCharacter.h"
#include "TP_VehicleAdv/Components/VehicleSeatComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Blueprint/UserWidget.h"
#include "InputCoreTypes.h"
#include "TP_VehicleAdv.h"
#include "CountySimUI/GraphicsSettingsWidget.h"
#include "CountySimUI/ControlsMenuWidget.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerStart.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/Input/SVirtualJoystick.h"

ATP_VehicleAdvPlayerController::ATP_VehicleAdvPlayerController()
{
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> OnFootDefaultContext(
		TEXT("/Game/Input/IMC_Default.IMC_Default"));
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> OnFootMouseContext(
		TEXT("/Game/Input/IMC_MouseLook.IMC_MouseLook"));
	if (OnFootDefaultContext.Succeeded())
	{
		OnFootMappingContexts.Add(OnFootDefaultContext.Object);
	}
	if (OnFootMouseContext.Succeeded())
	{
		OnFootMappingContexts.Add(OnFootMouseContext.Object);
	}

	static ConstructorHelpers::FClassFinder<ATP_ThirdPersonCharacter> OnFootCharacterBP(
		TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));
	if (OnFootCharacterBP.Succeeded())
	{
		OnFootPawnClass = OnFootCharacterBP.Class;
	}
}

void ATP_VehicleAdvPlayerController::BeginPlay()
{
	Super::BeginPlay();
	
	// ensure we're attached to the vehicle pawn so that World Partition streaming works correctly
	bAttachToPawn = true;
}

void ATP_VehicleAdvPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	InputComponent->BindKey(EKeys::F1, IE_Pressed, this, &ATP_VehicleAdvPlayerController::ToggleGraphicsSettings);
	InputComponent->BindKey(EKeys::F2, IE_Pressed, this, &ATP_VehicleAdvPlayerController::ToggleControlsMenu);
	InputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &ATP_VehicleAdvPlayerController::ToggleControlsMenu);
	InputComponent->BindKey(EKeys::C, IE_Pressed, this, &ATP_VehicleAdvPlayerController::ToggleVehicleCamera);
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ATP_VehicleAdvPlayerController::CloseGraphicsSettings);
	InputComponent->BindKey(EKeys::E, IE_Pressed, this, &ATP_VehicleAdvPlayerController::ToggleVehicleSeat);
	
	// only add IMCs for local player controllers
	if (IsLocalPlayerController())
	{
		// Add Input Mapping Contexts
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
			{
				Subsystem->AddMappingContext(CurrentContext, 0);
			}

			// only add these IMCs if we're not using mobile touch input
			if (!ShouldUseTouchControls())
			{
				for (UInputMappingContext* CurrentContext : MobileExcludedMappingContexts)
				{
					Subsystem->AddMappingContext(CurrentContext, 0);
				}
			}

			if (bUseSteeringWheelControls)
			{
				Subsystem->AddMappingContext(SteeringWheelInputMappingContext, 0);
			}
		}
	}

	// only spawn UI on local player controllers
	if (IsLocalPlayerController())
	{
		if (ShouldUseTouchControls())
		{
			// spawn the mobile controls widget
			MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);

			if (MobileControlsWidget)
			{
				// add the controls to the player screen
				MobileControlsWidget->AddToPlayerScreen(0);

			} else {

				UE_LOG(LogTP_VehicleAdv, Error, TEXT("Could not spawn mobile controls widget."));

			}
		}
		

		// spawn the UI widget and add it to the viewport
		VehicleUI = CreateWidget<UTP_VehicleAdvUI>(this, VehicleUIClass);

		if (VehicleUI)
		{
			VehicleUI->AddToPlayerScreen(0);
			VehicleUI->SetVisibility(GetPawn() == VehiclePawn ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

		} else {

			UE_LOG(LogTP_VehicleAdv, Error, TEXT("Could not spawn vehicle UI widget."));

		}
	}
}

void ATP_VehicleAdvPlayerController::ToggleGraphicsSettings()
{
	if (!IsLocalPlayerController())
	{
		return;
	}

	if (GraphicsSettingsWidget && GraphicsSettingsWidget->IsInViewport())
	{
		CloseGraphicsSettings();
		return;
	}

	if (!GraphicsSettingsWidget)
	{
		GraphicsSettingsWidget = CreateWidget<UGraphicsSettingsWidget>(this, UGraphicsSettingsWidget::StaticClass());
		if (GraphicsSettingsWidget)
		{
			GraphicsSettingsWidget->OnCloseRequested.AddUniqueDynamic(this, &ATP_VehicleAdvPlayerController::CloseGraphicsSettings);
		}
	}

	if (!GraphicsSettingsWidget)
	{
		UE_LOG(LogTP_VehicleAdv, Error, TEXT("Failed to create the graphics settings widget."));
		return;
	}

	CloseMenus();
	GraphicsSettingsWidget->AddToViewport(100);
	SetShowMouseCursor(true);
	SetIgnoreMoveInput(true);
	SetIgnoreLookInput(true);

	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(GraphicsSettingsWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
}

void ATP_VehicleAdvPlayerController::CloseGraphicsSettings()
{
	CloseMenus();
}

void ATP_VehicleAdvPlayerController::ToggleControlsMenu()
{
	if (!IsLocalPlayerController())
	{
		return;
	}

	if (ControlsMenuWidget && ControlsMenuWidget->IsInViewport())
	{
		CloseMenus();
		return;
	}

	if (!ControlsMenuWidget)
	{
		ControlsMenuWidget = CreateWidget<UControlsMenuWidget>(this, UControlsMenuWidget::StaticClass());
		if (ControlsMenuWidget)
		{
			ControlsMenuWidget->OnCloseRequested.AddUniqueDynamic(this, &ATP_VehicleAdvPlayerController::CloseControlsMenu);
		}
	}

	if (!ControlsMenuWidget)
	{
		UE_LOG(LogTP_VehicleAdv, Error, TEXT("Failed to create the controls menu widget."));
		return;
	}

	CloseMenus();
	ControlsMenuWidget->AddToViewport(100);
	SetShowMouseCursor(true);
	SetIgnoreMoveInput(true);
	SetIgnoreLookInput(true);

	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(ControlsMenuWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
}

void ATP_VehicleAdvPlayerController::CloseControlsMenu()
{
	CloseMenus();
}

void ATP_VehicleAdvPlayerController::CloseMenus()
{
	if (GraphicsSettingsWidget && GraphicsSettingsWidget->IsInViewport())
	{
		GraphicsSettingsWidget->RemoveFromParent();
	}
	if (ControlsMenuWidget && ControlsMenuWidget->IsInViewport())
	{
		ControlsMenuWidget->RemoveFromParent();
	}

	SetShowMouseCursor(false);
	SetIgnoreMoveInput(false);
	SetIgnoreLookInput(false);
	FInputModeGameOnly InputMode;
	SetInputMode(InputMode);
}

void ATP_VehicleAdvPlayerController::ToggleVehicleSeat()
{
	if (!IsLocalPlayerController())
	{
		return;
	}

	ATP_VehicleAdvPawn* CurrentVehicle = Cast<ATP_VehicleAdvPawn>(GetPawn());
	if (IsValid(CurrentVehicle))
	{
		if (!CurrentVehicle->GetDriverSeat() || !CurrentVehicle->GetChaosVehicleMovement())
		{
			return;
		}
		VehiclePawn = CurrentVehicle;
		if (bPendingVehicleExit)
		{
			bPendingVehicleExit = false;
			CurrentVehicle->DoBrakeStop();
			return;
		}

		const float VehicleSpeed = FMath::Abs(CurrentVehicle->GetChaosVehicleMovement()->GetForwardSpeed());
		if (VehicleSpeed > CurrentVehicle->GetDriverSeat()->MaximumSeatTransitionSpeed)
		{
			// Make the safe exit discoverable: one E press brakes the vehicle and
			// completes the exit as soon as the stop threshold is reached.
			bPendingVehicleExit = true;
			CurrentVehicle->DoThrottle(0.0f);
			CurrentVehicle->DoBrake(1.0f);
			CurrentVehicle->DoBrakeStart();
			return;
		}

		TryCompleteVehicleExit();
		return;
	}

	ATP_ThirdPersonCharacter* OnFootCharacter = Cast<ATP_ThirdPersonCharacter>(GetPawn());
	if (!IsValid(OnFootCharacter))
	{
		return;
	}

	TArray<AActor*> VehicleActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ATP_VehicleAdvPawn::StaticClass(), VehicleActors);
	ATP_VehicleAdvPawn* NearestFreeVehicle = nullptr;
	float NearestVehicleDistanceSquared = FMath::Square(650.0f);
	for (AActor* Actor : VehicleActors)
	{
		ATP_VehicleAdvPawn* Candidate = Cast<ATP_VehicleAdvPawn>(Actor);
		if (!IsValid(Candidate) || !Candidate->GetDriverSeat() || !Candidate->GetChaosVehicleMovement() || Candidate->GetDriverSeat()->GetOccupant())
		{
			continue;
		}

		const float DistanceSquared = FVector::DistSquared(OnFootCharacter->GetActorLocation(), Candidate->GetActorLocation());
		if (DistanceSquared < NearestVehicleDistanceSquared)
		{
			NearestVehicleDistanceSquared = DistanceSquared;
			NearestFreeVehicle = Candidate;
		}
	}

	if (IsValid(NearestFreeVehicle) && NearestFreeVehicle->GetDriverSeat()->TryEnter(OnFootCharacter))
	{
		VehiclePawn = NearestFreeVehicle;
		Possess(NearestFreeVehicle);
	}
}

void ATP_VehicleAdvPlayerController::TryCompleteVehicleExit()
{
	ATP_VehicleAdvPawn* CurrentVehicle = Cast<ATP_VehicleAdvPawn>(GetPawn());
	if (!bPendingVehicleExit && !IsValid(CurrentVehicle))
	{
		return;
	}
	if (!IsValid(CurrentVehicle))
	{
		CurrentVehicle = VehiclePawn;
	}
	if (!IsValid(CurrentVehicle) || !IsValid(OnFootPawn) || !CurrentVehicle->GetDriverSeat() || !CurrentVehicle->GetChaosVehicleMovement())
	{
		bPendingVehicleExit = false;
		return;
	}
	if (FMath::Abs(CurrentVehicle->GetChaosVehicleMovement()->GetForwardSpeed()) > CurrentVehicle->GetDriverSeat()->MaximumSeatTransitionSpeed)
	{
		return;
	}

	if (CurrentVehicle->GetDriverSeat()->TryExit(OnFootPawn))
	{
		bPendingVehicleExit = false;
		CurrentVehicle->DoBrakeStop();
		Possess(OnFootPawn);
	}
}

void ATP_VehicleAdvPlayerController::ToggleVehicleCamera()
{
	if (IsLocalPlayerController())
	{
		if (ATP_VehicleAdvPawn* CurrentVehicle = Cast<ATP_VehicleAdvPawn>(GetPawn()))
		{
			CurrentVehicle->DoToggleCamera();
		}
	}
}

void ATP_VehicleAdvPlayerController::SetOnFootMappingsActive(const bool bActive)
{
	if (bOnFootMappingsActive == bActive || !IsLocalPlayerController())
	{
		return;
	}

	UEnhancedInputLocalPlayerSubsystem* Subsystem = GetLocalPlayer()
		? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer())
		: nullptr;
	if (!Subsystem)
	{
		return;
	}

	for (UInputMappingContext* Context : OnFootMappingContexts)
	{
		if (!IsValid(Context))
		{
			continue;
		}

		if (bActive)
		{
			Subsystem->AddMappingContext(Context, 1);
		}
		else
		{
			Subsystem->RemoveMappingContext(Context);
		}
	}

	bOnFootMappingsActive = bActive;
}

void ATP_VehicleAdvPlayerController::Tick(float Delta)
{
	Super::Tick(Delta);
	if (bPendingVehicleExit)
	{
		TryCompleteVehicleExit();
	}

	if (IsValid(VehiclePawn) && IsValid(VehicleUI) && GetPawn() == VehiclePawn)
	{
		VehicleUI->UpdateSpeed(VehiclePawn->GetChaosVehicleMovement()->GetForwardSpeed());
		VehicleUI->UpdateGear(VehiclePawn->GetChaosVehicleMovement()->GetCurrentGear());
	}
}

void ATP_VehicleAdvPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (ATP_VehicleAdvPawn* PossessedVehicle = Cast<ATP_VehicleAdvPawn>(InPawn))
	{
		SetOnFootMappingsActive(false);
		VehiclePawn = PossessedVehicle;
		VehiclePawn->OnDestroyed.AddUniqueDynamic(this, &ATP_VehicleAdvPlayerController::OnPawnDestroyed);
		if (VehicleUI)
		{
			VehicleUI->SetVisibility(ESlateVisibility::Visible);
		}

		// Start outside the single GameMode-spawned vehicle. Keep and reuse this character for
		// every later seat transition instead of spawning replacement copies.
		if (!IsValid(OnFootPawn) && OnFootPawnClass)
		{
			const FVector CharacterLocation = VehiclePawn->GetActorLocation()
				- VehiclePawn->GetActorRightVector() * 260.0f
				+ FVector::UpVector * 96.0f;
			const FRotator CharacterRotation(0.0f, VehiclePawn->GetActorRotation().Yaw + 90.0f, 0.0f);
			FActorSpawnParameters SpawnParameters;
			SpawnParameters.Owner = this;
			SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			OnFootPawn = GetWorld()->SpawnActor<ATP_ThirdPersonCharacter>(
				OnFootPawnClass,
				CharacterLocation,
				CharacterRotation,
				SpawnParameters);
			if (OnFootPawn)
			{
				SetControlRotation(CharacterRotation);
				Possess(OnFootPawn);
			}
		}
	}
	else if (ATP_ThirdPersonCharacter* PossessedCharacter = Cast<ATP_ThirdPersonCharacter>(InPawn))
	{
		SetOnFootMappingsActive(true);
		OnFootPawn = PossessedCharacter;
		if (VehicleUI)
		{
			VehicleUI->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void ATP_VehicleAdvPlayerController::OnPawnDestroyed(AActor* DestroyedPawn)
{
	const bool bWasPossessedVehicle = GetPawn() == DestroyedPawn;
	ATP_VehicleAdvPawn* DestroyedVehicle = Cast<ATP_VehicleAdvPawn>(DestroyedPawn);
	const FTransform PreviousVehicleTransform = IsValid(DestroyedVehicle) ? DestroyedVehicle->GetActorTransform() : FTransform::Identity;
	TSubclassOf<ATP_VehicleAdvPawn> PreviousVehicleClass = VehiclePawnClass;
	if (IsValid(DestroyedVehicle))
	{
		PreviousVehicleClass = DestroyedVehicle->GetClass();
	}
	if (DestroyedPawn == VehiclePawn)
	{
		VehiclePawn = nullptr;
	}
	if (!IsValid(OnFootPawn))
	{
		OnFootPawn = nullptr;
	}

	if (PreviousVehicleClass)
	{
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		if (ATP_VehicleAdvPawn* RespawnedVehicle = GetWorld()->SpawnActor<ATP_VehicleAdvPawn>(PreviousVehicleClass, PreviousVehicleTransform, SpawnParameters))
		{
			VehiclePawn = RespawnedVehicle;
			if (bWasPossessedVehicle)
			{
				Possess(RespawnedVehicle);
			}
		}
	}
}

bool ATP_VehicleAdvPlayerController::ShouldUseTouchControls() const
{
	// are we on a mobile platform? Should we force touch?
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}
