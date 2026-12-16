// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.


#include "TP_VehicleAdvPlayerController.h"
#include "TP_VehicleAdvPawn.h"
#include "TP_VehicleAdvUI.h"
#include "TP_ThirdPersonCharacter.h"
#include "Character/CountyCharacterAppearanceComponent.h"
#include "TP_VehicleAdv/Components/VehicleSeatComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/CapsuleComponent.h"
#include "Blueprint/UserWidget.h"
#include "InputCoreTypes.h"
#include "TP_VehicleAdv.h"
#include "CountySimUI/GraphicsSettingsWidget.h"
#include "CountySimUI/ControlsMenuWidget.h"
#include "CountySimUI/CharacterCustomizationWidget.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerStart.h"
#include "CountyGameplayContracts/CountyVehicleInterfaces.h"
#include "Combat/CountyEquipmentComponent.h"
#include "Combat/CountyInteractable.h"
#include "Combat/CountyInteractionComponent.h"
#include "Combat/CountyFirearm.h"
#include "Combat/CountyFirearmDefinition.h"
#include "Combat/CountyCombatHUDWidget.h"
#include "Combat/CountyWeaponWheelWidget.h"
#include "Combat/CountyRadioBroadcastSubsystem.h"
#include "Combat/CountyTrainingRange.h"
#include "Tutorial/TutorialGuide.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/Input/SVirtualJoystick.h"

ATP_VehicleAdvPlayerController::ATP_VehicleAdvPlayerController()
{
	CombatEquipment = CreateDefaultSubobject<UCountyEquipmentComponent>(TEXT("CombatEquipment"));
	WorldInteraction = CreateDefaultSubobject<UCountyInteractionComponent>(TEXT("WorldInteraction"));
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> OnFootDefaultContext(
		TEXT("/Game/Input/IMC_Default.IMC_Default"));
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> OnFootMouseContext(
		TEXT("/Game/Input/IMC_MouseLook.IMC_MouseLook"));
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> VehicleMouseLookContext(
		TEXT("/Game/VehicleTemplate/Input/IMC_Vehicle_MouseLook.IMC_Vehicle_MouseLook"));
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> VehicleDefaultContext(
		TEXT("/Game/VehicleTemplate/Input/IMC_Vehicle_Default.IMC_Vehicle_Default"));
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> CountyCombatContext(
		TEXT("/Game/County/Combat/Input/Contexts/IMC_CountyCombat.IMC_CountyCombat"));
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> CountyInteractionContext(
		TEXT("/Game/County/Combat/Input/Contexts/IMC_CountyInteract.IMC_CountyInteract"));
	if (OnFootDefaultContext.Succeeded())
	{
		OnFootMappingContexts.Add(OnFootDefaultContext.Object);
	}
	if (OnFootMouseContext.Succeeded())
	{
		OnFootMappingContexts.Add(OnFootMouseContext.Object);
	}
	if (CountyCombatContext.Succeeded())
	{
		CombatMappingContext = CountyCombatContext.Object;
		OnFootMappingContexts.Add(CountyCombatContext.Object);
	}
	if (CountyInteractionContext.Succeeded())
	{
		InteractionMappingContext = CountyInteractionContext.Object;
	}
	if (VehicleMouseLookContext.Succeeded())
	{
		VehicleMouseLookMappingContext = VehicleMouseLookContext.Object;
	}
	if (VehicleDefaultContext.Succeeded())
	{
		VehicleDefaultMappingContext = VehicleDefaultContext.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> CountyInteractActionAsset(
		TEXT("/Game/County/Combat/Input/Actions/IA_County_Interact.IA_County_Interact"));
	static ConstructorHelpers::FObjectFinder<UInputAction> CombatFireActionAsset(
		TEXT("/Game/County/Combat/Input/Actions/IA_Combat_Fire.IA_Combat_Fire"));
	static ConstructorHelpers::FObjectFinder<UInputAction> CombatAimActionAsset(
		TEXT("/Game/County/Combat/Input/Actions/IA_Combat_Aim.IA_Combat_Aim"));
	static ConstructorHelpers::FObjectFinder<UInputAction> CombatReloadActionAsset(
		TEXT("/Game/County/Combat/Input/Actions/IA_Combat_Reload.IA_Combat_Reload"));
	static ConstructorHelpers::FObjectFinder<UInputAction> CombatCycleWeaponActionAsset(
		TEXT("/Game/County/Combat/Input/Actions/IA_Combat_CycleWeapon.IA_Combat_CycleWeapon"));
	static ConstructorHelpers::FObjectFinder<UInputAction> CombatDropWeaponActionAsset(
		TEXT("/Game/County/Combat/Input/Actions/IA_Combat_DropWeapon.IA_Combat_DropWeapon"));
	static ConstructorHelpers::FObjectFinder<UInputAction> CombatChangeFireModeActionAsset(
		TEXT("/Game/County/Combat/Input/Actions/IA_Combat_ChangeFireMode.IA_Combat_ChangeFireMode"));
	if (CountyInteractActionAsset.Succeeded()) CountyInteractAction = CountyInteractActionAsset.Object;
	if (CombatFireActionAsset.Succeeded()) CombatFireAction = CombatFireActionAsset.Object;
	if (CombatAimActionAsset.Succeeded()) CombatAimAction = CombatAimActionAsset.Object;
	if (CombatReloadActionAsset.Succeeded()) CombatReloadAction = CombatReloadActionAsset.Object;
	if (CombatCycleWeaponActionAsset.Succeeded()) CombatCycleWeaponAction = CombatCycleWeaponActionAsset.Object;
	if (CombatDropWeaponActionAsset.Succeeded()) CombatDropWeaponAction = CombatDropWeaponActionAsset.Object;
	if (CombatChangeFireModeActionAsset.Succeeded()) CombatChangeFireModeAction = CombatChangeFireModeActionAsset.Object;
	const TCHAR* WeaponSlotActionPaths[] = {
		TEXT("/Game/County/Combat/Input/Actions/IA_Combat_SelectWeapon1.IA_Combat_SelectWeapon1"),
		TEXT("/Game/County/Combat/Input/Actions/IA_Combat_SelectWeapon2.IA_Combat_SelectWeapon2"),
		TEXT("/Game/County/Combat/Input/Actions/IA_Combat_SelectWeapon3.IA_Combat_SelectWeapon3"),
		TEXT("/Game/County/Combat/Input/Actions/IA_Combat_SelectWeapon4.IA_Combat_SelectWeapon4"),
		TEXT("/Game/County/Combat/Input/Actions/IA_Combat_SelectWeapon5.IA_Combat_SelectWeapon5")};
	for (const TCHAR* ActionPath : WeaponSlotActionPaths)
	{
		CombatWeaponSlotActions.Add(LoadObject<UInputAction>(nullptr, ActionPath));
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
	InputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &ATP_VehicleAdvPlayerController::ToggleWeaponWheel);
	InputComponent->BindKey(EKeys::T, IE_Pressed, this, &ATP_VehicleAdvPlayerController::ToggleTutorialTourPause);
	InputComponent->BindKey(EKeys::K, IE_Pressed, this, &ATP_VehicleAdvPlayerController::SkipIntroBroadcast);
	InputComponent->BindKey(EKeys::G, IE_Pressed, this, &ATP_VehicleAdvPlayerController::ToggleIntroAutoCruise);
	InputComponent->BindKey(EKeys::C, IE_Pressed, this, &ATP_VehicleAdvPlayerController::ToggleVehicleCamera);
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ATP_VehicleAdvPlayerController::CloseGraphicsSettings);
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent))
	{
		if (CountyInteractAction)
		{
			EnhancedInputComponent->BindAction(CountyInteractAction, ETriggerEvent::Started, this, &ATP_VehicleAdvPlayerController::ToggleVehicleSeat);
		}
		if (CombatFireAction)
		{
			EnhancedInputComponent->BindAction(CombatFireAction, ETriggerEvent::Started, this, &ATP_VehicleAdvPlayerController::FirePressed);
			EnhancedInputComponent->BindAction(CombatFireAction, ETriggerEvent::Completed, this, &ATP_VehicleAdvPlayerController::FireReleased);
			EnhancedInputComponent->BindAction(CombatFireAction, ETriggerEvent::Canceled, this, &ATP_VehicleAdvPlayerController::FireReleased);
		}
		if (CombatAimAction)
		{
			EnhancedInputComponent->BindAction(CombatAimAction, ETriggerEvent::Started, this, &ATP_VehicleAdvPlayerController::AimPressed);
			EnhancedInputComponent->BindAction(CombatAimAction, ETriggerEvent::Completed, this, &ATP_VehicleAdvPlayerController::AimReleased);
			EnhancedInputComponent->BindAction(CombatAimAction, ETriggerEvent::Canceled, this, &ATP_VehicleAdvPlayerController::AimReleased);
		}
		if (CombatReloadAction) EnhancedInputComponent->BindAction(CombatReloadAction, ETriggerEvent::Started, this, &ATP_VehicleAdvPlayerController::ReloadPressed);
		if (CombatCycleWeaponAction) EnhancedInputComponent->BindAction(CombatCycleWeaponAction, ETriggerEvent::Started, this, &ATP_VehicleAdvPlayerController::CycleWeaponPressed);
		if (CombatDropWeaponAction) EnhancedInputComponent->BindAction(CombatDropWeaponAction, ETriggerEvent::Started, this, &ATP_VehicleAdvPlayerController::DropWeaponPressed);
		if (CombatChangeFireModeAction) EnhancedInputComponent->BindAction(CombatChangeFireModeAction, ETriggerEvent::Started, this, &ATP_VehicleAdvPlayerController::CycleFireModePressed);
		if (CombatWeaponSlotActions.IsValidIndex(0)) EnhancedInputComponent->BindAction(CombatWeaponSlotActions[0], ETriggerEvent::Started, this, &ATP_VehicleAdvPlayerController::SelectWeapon1);
		if (CombatWeaponSlotActions.IsValidIndex(1)) EnhancedInputComponent->BindAction(CombatWeaponSlotActions[1], ETriggerEvent::Started, this, &ATP_VehicleAdvPlayerController::SelectWeapon2);
		if (CombatWeaponSlotActions.IsValidIndex(2)) EnhancedInputComponent->BindAction(CombatWeaponSlotActions[2], ETriggerEvent::Started, this, &ATP_VehicleAdvPlayerController::SelectWeapon3);
		if (CombatWeaponSlotActions.IsValidIndex(3)) EnhancedInputComponent->BindAction(CombatWeaponSlotActions[3], ETriggerEvent::Started, this, &ATP_VehicleAdvPlayerController::SelectWeapon4);
		if (CombatWeaponSlotActions.IsValidIndex(4)) EnhancedInputComponent->BindAction(CombatWeaponSlotActions[4], ETriggerEvent::Started, this, &ATP_VehicleAdvPlayerController::SelectWeapon5);
	}
	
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

		CombatHUD = CreateWidget<UCountyCombatHUDWidget>(this, UCountyCombatHUDWidget::StaticClass());
		if (CombatHUD)
		{
			CombatHUD->AddToPlayerScreen(10);
			CombatHUD->SetVisibility(ESlateVisibility::Visible);
			if (const ATP_ThirdPersonCharacter* CountyCharacter = Cast<ATP_ThirdPersonCharacter>(OnFootPawn))
			{
				CombatHUD->SetHealthSource(CountyCharacter->GetHealthComponent());
			}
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

void ATP_VehicleAdvPlayerController::SkipIntroBroadcast()
{
	if (!IsLocalPlayerController() || !GetWorld())
	{
		return;
	}
	if (UCountyRadioBroadcastSubsystem* Radio = GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>())
	{
		Radio->SkipIntroBroadcast();
	}
}

void ATP_VehicleAdvPlayerController::ToggleIntroAutoCruise()
{
	if (!IsLocalPlayerController() || !GetWorld())
	{
		return;
	}
	if (UCountyRadioBroadcastSubsystem* Radio = GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>())
	{
		Radio->ToggleAutoCruise();
	}
}

void ATP_VehicleAdvPlayerController::ToggleWeaponWheel()
{
	if (!IsLocalPlayerController())
	{
		return;
	}
	if (WeaponWheelWidget && WeaponWheelWidget->IsInViewport())
	{
		WeaponWheelWidget->ConfirmHoveredAndClose();
		return;
	}
	if (!WeaponWheelWidget)
	{
		WeaponWheelWidget = CreateWidget<UCountyWeaponWheelWidget>(this, UCountyWeaponWheelWidget::StaticClass());
		if (WeaponWheelWidget)
		{
			WeaponWheelWidget->OnClosed.AddUObject(this, &ATP_VehicleAdvPlayerController::CloseWeaponWheel);
		}
	}
	if (!WeaponWheelWidget)
	{
		return;
	}

	CloseMenus();
	WeaponWheelWidget->RefreshFromEquipment(CombatEquipment);
	WeaponWheelWidget->AddToViewport(45);
	SetShowMouseCursor(true);
	SetIgnoreLookInput(true);
	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(WeaponWheelWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
}

void ATP_VehicleAdvPlayerController::CloseWeaponWheel()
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

	ATP_ThirdPersonCharacter* OnFootCharacter = Cast<ATP_ThirdPersonCharacter>(GetPawn());
	if (!IsValid(OnFootCharacter) || !OnFootCharacter->GetAppearanceComponent())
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

	OnFootCharacter->GetCharacterMovement()->StopMovementImmediately();
	CloseMenus();
	BeginCustomizationView(OnFootCharacter);
	CharacterCustomizationWidget->SetSelection(
		OnFootCharacter->GetAppearanceComponent()->GetBodyPresetIndex(),
		OnFootCharacter->GetAppearanceComponent()->GetFacePresetIndex(),
		OnFootCharacter->GetAppearanceComponent()->GetHairStyleIndex(),
		OnFootCharacter->GetAppearanceComponent()->GetShirtStyleIndex(),
		OnFootCharacter->GetAppearanceComponent()->GetPantsStyleIndex(),
		OnFootCharacter->GetAppearanceComponent()->GetShoesStyleIndex(),
		OnFootCharacter->GetAppearanceComponent()->GetHatStyleIndex(),
		OnFootCharacter->GetAppearanceComponent()->GetOccupationOutfitIndex());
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

void ATP_VehicleAdvPlayerController::BeginCustomizationView(ATP_ThirdPersonCharacter* OnFootCharacter)
{
	if (!IsValid(OnFootCharacter) || bCustomizationViewStateCaptured)
	{
		return;
	}

	bCustomizationViewStateCaptured = true;
	bCustomizationWasFirstPerson = OnFootCharacter->IsFirstPersonView();
	CustomizationSavedControlRotation = GetControlRotation();
	if (USpringArmComponent* CameraBoom = OnFootCharacter->GetCameraBoom())
	{
		CustomizationSavedCameraTargetOffset = CameraBoom->TargetOffset;
		CustomizationSavedCameraArmLength = CameraBoom->TargetArmLength;
		CameraBoom->TargetOffset = CustomizationSavedCameraTargetOffset + FVector(0.0f, 0.0f, 20.0f);
		CameraBoom->TargetArmLength = 500.0f;
	}

	OnFootCharacter->SetFootCameraMode(false, false);
	SetControlRotation(FRotator(-5.0f, OnFootCharacter->GetActorRotation().Yaw + 150.0f, 0.0f));
}

void ATP_VehicleAdvPlayerController::RestoreCustomizationView()
{
	if (!bCustomizationViewStateCaptured)
	{
		return;
	}

	if (ATP_ThirdPersonCharacter* OnFootCharacter = Cast<ATP_ThirdPersonCharacter>(GetPawn()))
	{
		if (USpringArmComponent* CameraBoom = OnFootCharacter->GetCameraBoom())
		{
			CameraBoom->TargetOffset = CustomizationSavedCameraTargetOffset;
			CameraBoom->TargetArmLength = CustomizationSavedCameraArmLength;
		}
		SetControlRotation(CustomizationSavedControlRotation);
		OnFootCharacter->SetFootCameraMode(bCustomizationWasFirstPerson, false);
	}

	bCustomizationViewStateCaptured = false;
}

void ATP_VehicleAdvPlayerController::ApplyCharacterAppearance(const int32 BodyIndex, const int32 FaceIndex, const int32 HairIndex, const int32 ShirtIndex, const int32 PantsIndex, const int32 ShoesIndex, const int32 HatIndex, const int32 OutfitIndex)
{
	ATP_ThirdPersonCharacter* OnFootCharacter = Cast<ATP_ThirdPersonCharacter>(GetPawn());
	UCountyCharacterAppearanceComponent* Appearance = OnFootCharacter ? OnFootCharacter->GetAppearanceComponent() : nullptr;
	if (!Appearance || !CharacterCustomizationWidget)
	{
		return;
	}

	if (Appearance->ApplyCustomizationIndices(BodyIndex, FaceIndex, HairIndex, ShirtIndex, PantsIndex, ShoesIndex, HatIndex, true, OutfitIndex))
	{
		CharacterCustomizationWidget->SetSelection(
			Appearance->GetBodyPresetIndex(), Appearance->GetFacePresetIndex(), Appearance->GetHairStyleIndex(),
			Appearance->GetShirtStyleIndex(), Appearance->GetPantsStyleIndex(), Appearance->GetShoesStyleIndex(), Appearance->GetHatStyleIndex(), Appearance->GetOccupationOutfitIndex());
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
		RestoreCustomizationView();
	}
	if (WeaponWheelWidget && WeaponWheelWidget->IsInViewport())
	{
		WeaponWheelWidget->RemoveFromParent();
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

	AActor* CurrentVehicle = GetPawn();
	if (IsValid(CurrentVehicle) && CurrentVehicle->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass()))
	{
		VehiclePawn = Cast<ATP_VehicleAdvPawn>(CurrentVehicle);
		const float VehicleSpeed = FMath::Abs(CountyGameplayContracts::Vehicle::GetForwardSpeedCmPerSecond(CurrentVehicle));
		const float TransitionSpeed = CountyGameplayContracts::Vehicle::GetSeatTransitionSpeedCmPerSecond(CurrentVehicle);
		if (bPendingVehicleExit)
		{
			if (VehicleSpeed <= TransitionSpeed)
			{
				TryCompleteVehicleExit();
			}
			return;
		}

		if (VehicleSpeed > TransitionSpeed)
		{
			// Make the safe exit discoverable: one E press brakes the vehicle and
			// completes the exit as soon as the stop threshold is reached.
			bPendingVehicleExit = true;
			CountyGameplayContracts::Vehicle::RequestSafeDriverExitStop(CurrentVehicle);
			return;
		}

		bPendingVehicleExit = true;
		NextVehicleExitAttemptTime = 0.0f;
		TryCompleteVehicleExit();
		return;
	}

	ACharacter* OnFootCharacter = Cast<ACharacter>(GetPawn());
	if (!IsValid(OnFootCharacter) || !OnFootCharacter->GetClass()->ImplementsInterface(UCountyVehicleOccupantInterface::StaticClass()))
	{
		return;
	}
	if (WorldInteraction && WorldInteraction->TryInteract())
	{
		return;
	}

	TArray<AActor*> VehicleActors;
	UGameplayStatics::GetAllActorsWithInterface(GetWorld(), UCountyVehicleInterface::StaticClass(), VehicleActors);
	AActor* NearestFreeVehicle = nullptr;
	float NearestVehicleDistanceSquared = FMath::Square(CountyGameplayContracts::Vehicle::DriverInteractionRangeCm);
	for (AActor* Actor : VehicleActors)
	{
		if (!IsValid(Actor) || !Cast<APawn>(Actor)
			|| !CountyGameplayContracts::Vehicle::CanAcceptDriver(Actor, OnFootCharacter))
		{
			continue;
		}

		const float DistanceSquared = FVector::DistSquared(OnFootCharacter->GetActorLocation(), Actor->GetActorLocation());
		if (DistanceSquared < NearestVehicleDistanceSquared)
		{
			NearestVehicleDistanceSquared = DistanceSquared;
			NearestFreeVehicle = Actor;
		}
	}

	if (IsValid(NearestFreeVehicle) && CountyGameplayContracts::Vehicle::TryEnter(NearestFreeVehicle, OnFootCharacter))
	{
		VehiclePawn = Cast<ATP_VehicleAdvPawn>(NearestFreeVehicle);
		Possess(Cast<APawn>(NearestFreeVehicle));
	}
}

void ATP_VehicleAdvPlayerController::TryCompleteVehicleExit()
{
	AActor* CurrentVehicle = GetPawn();
	if (!bPendingVehicleExit && !IsValid(CurrentVehicle))
	{
		return;
	}
	if (!IsValid(CurrentVehicle))
	{
		CurrentVehicle = VehiclePawn;
	}
	if (!IsValid(CurrentVehicle) || !CurrentVehicle->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass()) || !IsValid(OnFootPawn))
	{
		bPendingVehicleExit = false;
		return;
	}
	if (FMath::Abs(CountyGameplayContracts::Vehicle::GetForwardSpeedCmPerSecond(CurrentVehicle))
		> CountyGameplayContracts::Vehicle::GetSeatTransitionSpeedCmPerSecond(CurrentVehicle))
	{
		return;
	}

	if (CountyGameplayContracts::Vehicle::TryExit(CurrentVehicle, OnFootPawn))
	{
		bPendingVehicleExit = false;
		NextVehicleExitAttemptTime = 0.0f;
		CountyGameplayContracts::Vehicle::SecureAfterDriverExit(CurrentVehicle);
		Possess(OnFootPawn);
		return;
	}

	NextVehicleExitAttemptTime = GetWorld()->GetTimeSeconds() + 0.25f;
}

void ATP_VehicleAdvPlayerController::ToggleVehicleCamera()
{
	if (IsLocalPlayerController())
	{
		AActor* CurrentVehicle = GetPawn();
		if (IsValid(CurrentVehicle) && CurrentVehicle->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass()))
		{
			CountyGameplayContracts::Vehicle::ToggleCamera(CurrentVehicle);
		}
	}
}

void ATP_VehicleAdvPlayerController::FirePressed()
{
	if (CombatEquipment)
	{
		CombatEquipment->StartFire();
	}
}

void ATP_VehicleAdvPlayerController::FireReleased()
{
	if (CombatEquipment)
	{
		CombatEquipment->StopFire();
	}
}

void ATP_VehicleAdvPlayerController::AimPressed()
{
	if (CombatEquipment)
	{
		CombatEquipment->SetAiming(true);
	}
}

void ATP_VehicleAdvPlayerController::AimReleased()
{
	if (CombatEquipment)
	{
		CombatEquipment->SetAiming(false);
	}
}

void ATP_VehicleAdvPlayerController::ReloadPressed()
{
	if (CombatEquipment)
	{
		CombatEquipment->ReloadCurrentWeapon();
	}
}

void ATP_VehicleAdvPlayerController::CycleWeaponPressed()
{
	if (CombatEquipment)
	{
		CombatEquipment->CycleWeapon();
	}
}

void ATP_VehicleAdvPlayerController::DropWeaponPressed()
{
	if (CombatEquipment)
	{
		CombatEquipment->DropCurrentWeapon();
	}
}

void ATP_VehicleAdvPlayerController::CycleFireModePressed()
{
	if (CombatEquipment)
	{
		CombatEquipment->CycleFireMode();
	}
}

void ATP_VehicleAdvPlayerController::SelectWeapon1() { if (CombatEquipment) CombatEquipment->SelectWeaponSlot(0); }
void ATP_VehicleAdvPlayerController::SelectWeapon2() { if (CombatEquipment) CombatEquipment->SelectWeaponSlot(1); }
void ATP_VehicleAdvPlayerController::SelectWeapon3() { if (CombatEquipment) CombatEquipment->SelectWeaponSlot(2); }
void ATP_VehicleAdvPlayerController::SelectWeapon4() { if (CombatEquipment) CombatEquipment->SelectWeaponSlot(3); }
void ATP_VehicleAdvPlayerController::SelectWeapon5() { if (CombatEquipment) CombatEquipment->SelectWeaponSlot(4); }

void ATP_VehicleAdvPlayerController::EnsureTrainingRange(APawn* OnFootCharacter)
{
	if (!HasAuthority() || IsValid(TrainingRange) || !IsValid(OnFootCharacter) || !GetWorld())
	{
		return;
	}
	for (TActorIterator<ACountyTrainingRange> RangeIt(GetWorld()); RangeIt; ++RangeIt)
	{
		if (IsValid(*RangeIt))
		{
			TrainingRange = *RangeIt;
			return;
		}
	}
	const ACharacter* SpawnedCharacter = Cast<ACharacter>(OnFootCharacter);
	const float HalfHeight = SpawnedCharacter && SpawnedCharacter->GetCapsuleComponent()
		? SpawnedCharacter->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()
		: 96.0f;
	const FVector RangeOrigin = OnFootCharacter->GetActorLocation() - FVector::UpVector * HalfHeight;
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	TrainingRange = GetWorld()->SpawnActor<ACountyTrainingRange>(
		ACountyTrainingRange::StaticClass(), RangeOrigin,
		FRotator(0.0f, OnFootCharacter->GetActorRotation().Yaw, 0.0f), SpawnParameters);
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
	if (IsValid(InteractionMappingContext))
	{
		if (bActive && !Subsystem->HasMappingContext(InteractionMappingContext))
		{
			Subsystem->AddMappingContext(InteractionMappingContext, 2);
		}
		else if (!bActive && Subsystem->HasMappingContext(InteractionMappingContext))
		{
			Subsystem->RemoveMappingContext(InteractionMappingContext);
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
	if (IsValid(InteractionMappingContext))
	{
		if (bActive && !Subsystem->HasMappingContext(InteractionMappingContext))
		{
			Subsystem->AddMappingContext(InteractionMappingContext, 2);
		}
		else if (!bActive && Subsystem->HasMappingContext(InteractionMappingContext))
		{
			Subsystem->RemoveMappingContext(InteractionMappingContext);
		}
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
		AActor* CurrentVehicle = GetPawn();
		if (CurrentVehicle && CurrentVehicle->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass()) &&
			FMath::Abs(CountyGameplayContracts::Vehicle::GetForwardSpeedCmPerSecond(CurrentVehicle)) <=
				CountyGameplayContracts::Vehicle::GetSeatTransitionSpeedCmPerSecond(CurrentVehicle) &&
			GetWorld() && GetWorld()->GetTimeSeconds() >= NextVehicleExitAttemptTime)
		{
			TryCompleteVehicleExit();
		}
	}

	if (IsValid(VehiclePawn) && GetPawn() == VehiclePawn)
	{
		if (UCountyRadioBroadcastSubsystem* Radio = GetWorld() ? GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>() : nullptr)
		{
			if (Radio->IsAutoCruiseActive())
			{
				const bool bManualInput =
					IsInputKeyDown(EKeys::W) || IsInputKeyDown(EKeys::S)
					|| IsInputKeyDown(EKeys::A) || IsInputKeyDown(EKeys::D)
					|| IsInputKeyDown(EKeys::Up) || IsInputKeyDown(EKeys::Down)
					|| IsInputKeyDown(EKeys::Left) || IsInputKeyDown(EKeys::Right)
					|| IsInputKeyDown(EKeys::SpaceBar);
				if (bManualInput)
				{
					Radio->NotifyManualDrivingInput();
				}
				else
				{
					float AutoThrottle = 0.0f;
					float AutoSteer = 0.0f;
					float AutoBrake = 0.0f;
					const float FwdSpeed = CountyGameplayContracts::Vehicle::GetForwardSpeedCmPerSecond(VehiclePawn);
					Radio->UpdateAutoCruiseStep(
						VehiclePawn->GetActorLocation(),
						VehiclePawn->GetActorRotation().Yaw,
						FwdSpeed,
						AutoThrottle,
						AutoSteer,
						AutoBrake);
					VehiclePawn->DoSteering(AutoSteer);
					VehiclePawn->DoThrottle(AutoThrottle);
					VehiclePawn->DoBrake(AutoBrake);

					const FRotator DesiredCamRot(-9.0f, VehiclePawn->GetActorRotation().Yaw, 0.0f);
					SetControlRotation(FMath::RInterpTo(GetControlRotation(), DesiredCamRot, Delta, 2.2f));
				}
			}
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

	if (IsValid(InPawn) && InPawn->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass()))
	{
		if (CombatEquipment)
		{
			CombatEquipment->HolsterCurrentWeapon();
		}
		SetOnFootMappingsActive(false);
		SetVehicleMappingsActive(true);
		SetVehicleMouseLookMappingActive(true);
		VehiclePawn = Cast<ATP_VehicleAdvPawn>(InPawn);
		if (VehiclePawn)
		{
			VehiclePawn->OnDestroyed.AddUniqueDynamic(this, &ATP_VehicleAdvPlayerController::OnPawnDestroyed);
		}
		if (VehicleUI)
		{
			VehicleUI->SetVisibility(VehiclePawn ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		}
		if (CombatHUD)
		{
			CombatHUD->SetVisibility(ESlateVisibility::Visible);
				if (const ATP_ThirdPersonCharacter* CountyCharacter = Cast<ATP_ThirdPersonCharacter>(OnFootPawn))
			{
					CombatHUD->SetHealthSource(CountyCharacter->GetHealthComponent());
			}
		}

		// Start outside the single GameMode-spawned vehicle. Keep and reuse this character for
		// every later seat transition instead of spawning replacement copies.
		if (!IsValid(OnFootPawn) && OnFootPawnClass)
		{
			ATP_ThirdPersonCharacter* ExistingOnFoot = nullptr;
			if (GetWorld())
			{
				for (TActorIterator<ATP_ThirdPersonCharacter> CharIt(GetWorld()); CharIt; ++CharIt)
				{
					ATP_ThirdPersonCharacter* Candidate = *CharIt;
					if (IsValid(Candidate) && Candidate->GetClass() == OnFootPawnClass && !Candidate->IsPlayerControlled() &&
						FVector::DistSquared(Candidate->GetActorLocation(), InPawn->GetActorLocation()) <= FMath::Square(1000.0f))
					{
						if (Candidate->GetController())
						{
							Candidate->DetachFromControllerPendingDestroy();
						}
						ExistingOnFoot = Candidate;
						break;
					}
				}
			}
			if (ExistingOnFoot)
			{
				OnFootPawn = ExistingOnFoot;
			}
			else
			{
				const FVector CharacterLocation = InPawn->GetActorLocation()
					- InPawn->GetActorRightVector() * 260.0f
					+ FVector::UpVector * 96.0f;
				const FRotator CharacterRotation(0.0f, InPawn->GetActorRotation().Yaw + 90.0f, 0.0f);
				FActorSpawnParameters SpawnParameters;
				SpawnParameters.Owner = this;
				SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
				OnFootPawn = GetWorld()->SpawnActor<ATP_ThirdPersonCharacter>(
					OnFootPawnClass,
					CharacterLocation,
					CharacterRotation,
					SpawnParameters);
			}

			UCountyRadioBroadcastSubsystem* Radio = GetWorld() ? GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>() : nullptr;
			if (!GIsAutomationTesting && Radio && Radio->ShouldStartDriveInIntro() && VehiclePawn)
			{
				if (ATP_ThirdPersonCharacter* CustomizableCharacter = Cast<ATP_ThirdPersonCharacter>(OnFootPawn))
				{
					if (UCountyCharacterAppearanceComponent* Appearance = CustomizableCharacter->GetAppearanceComponent())
					{
						Appearance->LoadPlayerAppearance();
					}
				}
				if (OnFootPawn && !CountyGameplayContracts::Vehicle::TryEnter(VehiclePawn, OnFootPawn))
				{
					OnFootPawn->SetActorHiddenInGame(true);
					OnFootPawn->SetActorEnableCollision(false);
				}
				EnsureTrainingRange(OnFootPawn ? OnFootPawn.Get() : InPawn);
				Radio->BeginDriveInIntro(VehiclePawn);
				SetControlRotation(FRotator(-9.0f, 180.0f, 0.0f));
			}
			else if (OnFootPawn)
			{
				SetControlRotation(OnFootPawn->GetActorRotation());
				Possess(OnFootPawn);
			}
		}
		return;
	}
	else if (ACharacter* PossessedCharacter = Cast<ACharacter>(InPawn);
		PossessedCharacter && PossessedCharacter->GetClass()->ImplementsInterface(UCountyVehicleOccupantInterface::StaticClass()))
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
		EnsureTrainingRange(PossessedCharacter);
		if (ATP_ThirdPersonCharacter* CustomizableCharacter = Cast<ATP_ThirdPersonCharacter>(PossessedCharacter))
		{
			if (UCountyCharacterAppearanceComponent* Appearance = CustomizableCharacter->GetAppearanceComponent())
			{
				Appearance->LoadPlayerAppearance();
			}
		}
		if (VehicleUI)
		{
			VehicleUI->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (CombatHUD)
		{
			CombatHUD->SetVisibility(ESlateVisibility::Visible);
			if (const ATP_ThirdPersonCharacter* CountyCharacter = Cast<ATP_ThirdPersonCharacter>(PossessedCharacter))
			{
				CombatHUD->SetHealthSource(CountyCharacter->GetHealthComponent());
			}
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

void ATP_VehicleAdvPlayerController::ToggleTutorialTourPause()
{
	TArray<AActor*> Guides;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ATutorialGuideCharacter::StaticClass(), Guides);
	if (Guides.Num() == 0)
	{
		return;
	}
	ATutorialGuideCharacter* Guide = Cast<ATutorialGuideCharacter>(Guides[0]);
	if (Guide)
	{
		Guide->RegisterTourPause(!Guide->IsTourPaused());
	}
}
