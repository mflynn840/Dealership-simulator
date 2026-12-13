// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.


#include "TP_VehicleAdvPlayerController.h"
#include "TP_VehicleAdvPawn.h"
#include "TP_VehicleAdvUI.h"
#include "TP_ThirdPersonCharacter.h"
#include "Character/CountyCharacterAppearanceComponent.h"
#include "TP_VehicleAdv/Components/VehicleSeatComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Blueprint/UserWidget.h"
#include "InputCoreTypes.h"
#include "TP_VehicleAdv.h"
#include "CountySimUI/GraphicsSettingsWidget.h"
#include "CountySimUI/ControlsMenuWidget.h"
#include "CountySimUI/CharacterCustomizationWidget.h"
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
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> VehicleMouseLookContext(
		TEXT("/Game/VehicleTemplate/Input/IMC_Vehicle_MouseLook.IMC_Vehicle_MouseLook"));
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> VehicleDefaultContext(
		TEXT("/Game/VehicleTemplate/Input/IMC_Vehicle_Default.IMC_Vehicle_Default"));
	if (OnFootDefaultContext.Succeeded())
	{
		OnFootMappingContexts.Add(OnFootDefaultContext.Object);
	}
	if (OnFootMouseContext.Succeeded())
	{
		OnFootMappingContexts.Add(OnFootMouseContext.Object);
	}
	if (VehicleMouseLookContext.Succeeded())
	{
		VehicleMouseLookMappingContext = VehicleMouseLookContext.Object;
	}
	if (VehicleDefaultContext.Succeeded())
	{
		VehicleDefaultMappingContext = VehicleDefaultContext.Object;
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
	InputComponent->BindKey(EKeys::F3, IE_Pressed, this, &ATP_VehicleAdvPlayerController::ToggleCharacterCustomization);
	InputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &ATP_VehicleAdvPlayerController::ToggleControlsMenu);
	InputComponent->BindKey(EKeys::C, IE_Pressed, this, &ATP_VehicleAdvPlayerController::ToggleVehicleCamera);
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ATP_VehicleAdvPlayerController::CloseGraphicsSettings);
	InputComponent->BindKey(EKeys::E, IE_Pressed, this, &ATP_VehicleAdvPlayerController::ToggleVehicleSeat);
	
	// only add IMCs for local player controllers
	if (IsLocalPlayerController())
	{
		SetVehicleMappingsActive(Cast<ATP_VehicleAdvPawn>(GetPawn()) != nullptr);
		SetOnFootMappingsActive(Cast<ATP_ThirdPersonCharacter>(GetPawn()) != nullptr);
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
			// BP_CountyVehicleHUD labels the readout MPH, so keep the numeric
			// conversion aligned with the visible unit label.
			VehicleUI->SetSpeedDisplayMPH(true);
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
			ControlsMenuWidget->OnCharacterCustomizationRequested.AddUniqueDynamic(
				this, &ATP_VehicleAdvPlayerController::ToggleCharacterCustomization);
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

void ATP_VehicleAdvPlayerController::ToggleCharacterCustomization()
{
	if (!IsLocalPlayerController())
	{
		return;
	}
	if (CharacterCustomizationWidget && CharacterCustomizationWidget->IsInViewport())
	{
		CloseMenus();
		return;
	}

	ATP_ThirdPersonCharacter* Character = Cast<ATP_ThirdPersonCharacter>(GetPawn());
	if (!IsValid(Character) || !Character->GetAppearanceComponent())
	{
		UE_LOG(LogTP_VehicleAdv, Warning, TEXT("Character customization is only available while the player is on foot."));
		return;
	}
	if (!CharacterCustomizationWidget)
	{
		CharacterCustomizationWidget = CreateWidget<UCharacterCustomizationWidget>(this, UCharacterCustomizationWidget::StaticClass());
		if (CharacterCustomizationWidget)
		{
			CharacterCustomizationWidget->OnApplyRequested.AddUniqueDynamic(
				this, &ATP_VehicleAdvPlayerController::ApplyCharacterAppearance);
			CharacterCustomizationWidget->OnCloseRequested.AddUniqueDynamic(
				this, &ATP_VehicleAdvPlayerController::CloseCharacterCustomization);
		}
	}
	if (!CharacterCustomizationWidget)
	{
		UE_LOG(LogTP_VehicleAdv, Error, TEXT("Failed to create the character customization widget."));
		return;
	}

	Character->GetCharacterMovement()->StopMovementImmediately();
	CloseMenus();
	CharacterCustomizationWidget->SetSelection(
		Character->GetAppearanceComponent()->GetBodyPresetIndex(),
		Character->GetAppearanceComponent()->GetFacePresetIndex(),
		Character->GetAppearanceComponent()->GetHairStyleIndex(),
		Character->GetAppearanceComponent()->GetShirtStyleIndex(),
		Character->GetAppearanceComponent()->GetPantsStyleIndex(),
		Character->GetAppearanceComponent()->GetShoesStyleIndex(),
		Character->GetAppearanceComponent()->GetHatStyleIndex());
	CharacterCustomizationWidget->AddToViewport(100);
	SetShowMouseCursor(true);
	SetIgnoreMoveInput(true);
	SetIgnoreLookInput(true);
	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(CharacterCustomizationWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
}

void ATP_VehicleAdvPlayerController::CloseCharacterCustomization()
{
	CloseMenus();
}

void ATP_VehicleAdvPlayerController::ApplyCharacterAppearance(const int32 BodyIndex, const int32 FaceIndex, const int32 HairIndex, const int32 ShirtIndex, const int32 PantsIndex, const int32 ShoesIndex, const int32 HatIndex)
{
	ATP_ThirdPersonCharacter* Character = Cast<ATP_ThirdPersonCharacter>(GetPawn());
	UCountyCharacterAppearanceComponent* Appearance = Character ? Character->GetAppearanceComponent() : nullptr;
	if (!Appearance || !CharacterCustomizationWidget)
	{
		return;
	}

	if (Appearance->ApplyCustomizationIndices(BodyIndex, FaceIndex, HairIndex, ShirtIndex, PantsIndex, ShoesIndex, HatIndex, true))
	{
		CharacterCustomizationWidget->SetSelection(
			Appearance->GetBodyPresetIndex(), Appearance->GetFacePresetIndex(), Appearance->GetHairStyleIndex(),
			Appearance->GetShirtStyleIndex(), Appearance->GetPantsStyleIndex(), Appearance->GetShoesStyleIndex(), Appearance->GetHatStyleIndex());
		CharacterCustomizationWidget->SetStatus(FText::FromString(TEXT("Appearance saved.")));
	}
	else
	{
		CharacterCustomizationWidget->SetStatus(
			FText::FromString(TEXT("This model could not be applied. Your current appearance was kept.")), true);
	}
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
	if (CharacterCustomizationWidget && CharacterCustomizationWidget->IsInViewport())
	{
		CharacterCustomizationWidget->RemoveFromParent();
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
		const float VehicleSpeed = FMath::Abs(CurrentVehicle->GetChaosVehicleMovement()->GetForwardSpeed());
		if (bPendingVehicleExit)
		{
			if (VehicleSpeed <= CurrentVehicle->GetDriverSeat()->MaximumSeatTransitionSpeed)
			{
				TryCompleteVehicleExit();
			}
			return;
		}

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

		bPendingVehicleExit = true;
		NextVehicleExitAttemptTime = 0.0f;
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
		NextVehicleExitAttemptTime = 0.0f;
		CurrentVehicle->SecureAfterDriverExit();
		Possess(OnFootPawn);
		return;
	}

	NextVehicleExitAttemptTime = GetWorld()->GetTimeSeconds() + 0.25f;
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

void ATP_VehicleAdvPlayerController::SetVehicleMappingsActive(const bool bActive)
{
	if (bVehicleMappingsActive == bActive || !IsLocalPlayerController())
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

	auto SetContexts = [Subsystem, bActive](const TArray<UInputMappingContext*>& Contexts, const int32 Priority)
	{
		for (UInputMappingContext* Context : Contexts)
		{
			if (!IsValid(Context))
			{
				continue;
			}
			if (bActive)
			{
				Subsystem->AddMappingContext(Context, Priority);
			}
			else
			{
				Subsystem->RemoveMappingContext(Context);
			}
		}
	};

	SetContexts(DefaultMappingContexts, 0);
	if (IsValid(VehicleDefaultMappingContext))
	{
		if (bActive)
		{
			Subsystem->AddMappingContext(VehicleDefaultMappingContext, 0);
		}
		else
		{
			Subsystem->RemoveMappingContext(VehicleDefaultMappingContext);
		}
	}
	if (!ShouldUseTouchControls())
	{
		SetContexts(MobileExcludedMappingContexts, 0);
	}
	if (bUseSteeringWheelControls && IsValid(SteeringWheelInputMappingContext))
	{
		if (bActive)
		{
			Subsystem->AddMappingContext(SteeringWheelInputMappingContext, 0);
		}
		else
		{
			Subsystem->RemoveMappingContext(SteeringWheelInputMappingContext);
		}
	}
	bVehicleMappingsActive = bActive;
}

void ATP_VehicleAdvPlayerController::SetVehicleMouseLookMappingActive(const bool bActive)
{
	if (!IsLocalPlayerController() || !IsValid(VehicleMouseLookMappingContext))
	{
		return;
	}

	UEnhancedInputLocalPlayerSubsystem* Subsystem = GetLocalPlayer()
		? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer())
		: nullptr;
	if (!Subsystem || Subsystem->HasMappingContext(VehicleMouseLookMappingContext) == bActive)
	{
		return;
	}

	if (bActive)
	{
		Subsystem->AddMappingContext(VehicleMouseLookMappingContext, 1);
	}
	else
	{
		Subsystem->RemoveMappingContext(VehicleMouseLookMappingContext);
	}
}

void ATP_VehicleAdvPlayerController::Tick(float Delta)
{
	Super::Tick(Delta);
	if (bPendingVehicleExit)
	{
		ATP_VehicleAdvPawn* CurrentVehicle = Cast<ATP_VehicleAdvPawn>(GetPawn());
		if (CurrentVehicle && CurrentVehicle->GetDriverSeat() && CurrentVehicle->GetChaosVehicleMovement() &&
			FMath::Abs(CurrentVehicle->GetChaosVehicleMovement()->GetForwardSpeed()) <= CurrentVehicle->GetDriverSeat()->MaximumSeatTransitionSpeed &&
			GetWorld() && GetWorld()->GetTimeSeconds() >= NextVehicleExitAttemptTime)
		{
			TryCompleteVehicleExit();
		}
	}

	if (IsValid(VehiclePawn) && IsValid(VehicleUI) && GetPawn() == VehiclePawn)
	{
		if (const UChaosVehicleMovementComponent* Movement = VehiclePawn->GetChaosVehicleMovement())
		{
			VehicleUI->UpdateSpeed(Movement->GetForwardSpeed());
			VehicleUI->UpdateGear(Movement->GetCurrentGear());
		}
	}
}

void ATP_VehicleAdvPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (ATP_VehicleAdvPawn* PossessedVehicle = Cast<ATP_VehicleAdvPawn>(InPawn))
	{
		SetOnFootMappingsActive(false);
		SetVehicleMappingsActive(true);
		SetVehicleMouseLookMappingActive(true);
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
		bPendingVehicleExit = false;
		SetVehicleMouseLookMappingActive(false);
		SetVehicleMappingsActive(false);
		SetOnFootMappingsActive(true);
		// Vehicle camera orbit changes the controller's view independently of the
		// character. Re-align it to the exit-facing direction before foot movement
		// uses control yaw to calculate its forward/right vectors.
		SetControlRotation(FRotator(0.0f, PossessedCharacter->GetActorRotation().Yaw, 0.0f));
		OnFootPawn = PossessedCharacter;
		if (UCountyCharacterAppearanceComponent* Appearance = PossessedCharacter->GetAppearanceComponent())
		{
			Appearance->LoadPlayerAppearance();
		}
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
