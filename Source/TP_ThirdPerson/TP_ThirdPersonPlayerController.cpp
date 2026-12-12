// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.


#include "TP_ThirdPersonPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "Blueprint/UserWidget.h"
#include "InputCoreTypes.h"
#include "TP_ThirdPerson.h"
#include "CountySimUI/GraphicsSettingsWidget.h"
#include "Widgets/Input/SVirtualJoystick.h"

ATP_ThirdPersonPlayerController::ATP_ThirdPersonPlayerController()
{
}

void ATP_ThirdPersonPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// only spawn touch controls on local player controllers
	if (IsLocalPlayerController() && ShouldUseTouchControls())
	{
		// spawn the mobile controls widget
		MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);

		if (MobileControlsWidget)
		{
			// add the controls to the player screen
			MobileControlsWidget->AddToPlayerScreen(0);

		} else {

			UE_LOG(LogTP_ThirdPerson, Error, TEXT("Could not spawn mobile controls widget."));

		}

	}
}

void ATP_ThirdPersonPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	InputComponent->BindKey(EKeys::F1, IE_Pressed, this, &ATP_ThirdPersonPlayerController::ToggleGraphicsSettings);
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ATP_ThirdPersonPlayerController::CloseGraphicsSettings);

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
		}
	}
}

void ATP_ThirdPersonPlayerController::ToggleGraphicsSettings()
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
			GraphicsSettingsWidget->OnCloseRequested.AddUniqueDynamic(this, &ATP_ThirdPersonPlayerController::CloseGraphicsSettings);
		}
	}

	if (!GraphicsSettingsWidget)
	{
		UE_LOG(LogTP_ThirdPerson, Error, TEXT("Failed to create the graphics settings widget."));
		return;
	}

	GraphicsSettingsWidget->AddToViewport(100);
	SetShowMouseCursor(true);
	SetIgnoreMoveInput(true);
	SetIgnoreLookInput(true);

	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(GraphicsSettingsWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
}

void ATP_ThirdPersonPlayerController::CloseGraphicsSettings()
{
	if (GraphicsSettingsWidget && GraphicsSettingsWidget->IsInViewport())
	{
		GraphicsSettingsWidget->RemoveFromParent();
	}

	SetShowMouseCursor(false);
	SetIgnoreMoveInput(false);
	SetIgnoreLookInput(false);
	FInputModeGameOnly InputMode;
	SetInputMode(InputMode);
}

bool ATP_ThirdPersonPlayerController::ShouldUseTouchControls() const
{
	// are we on a mobile platform? Should we force touch?
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}
