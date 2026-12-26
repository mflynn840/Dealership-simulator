// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.


#include "TP_VehicleAdvPlayerController.h"
#include "Lifecycle/CountyPlayerLifeSubsystem.h"
#include "Lifecycle/CountyGraphicsDirectorSubsystem.h"
#include "Construction/CountyConstructionSubsystem.h"
#include "Opening/CountyOpeningSequence.h"
#include "TP_VehicleAdvGameMode.h"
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
#include "Components/AudioComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Sound/SoundWave.h"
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
#include "Construction/CountyBuildModeWidget.h"
#include "Construction/CountyConstructionSubsystem.h"
#include "Construction/CountyLanMultiplayerWidget.h"
#include "Construction/CountySaveSubsystem.h"
#include "Construction/CountyPhoneWidget.h"
#include "Lifecycle/CountyGameMenu.h"
#include "Lifecycle/CountyCharacterPreview.h"
#include "County/CountyCargoVanPawn.h"
#include "County/CountyDealershipVehiclePawn.h"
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
	if (const ATP_VehicleAdvGameMode* Mode = GetWorld()->GetAuthGameMode<ATP_VehicleAdvGameMode>();
		IsLocalPlayerController() && Mode && Mode->IsCountyTitle())
	{
		ShowCountyMenu(ECountyMenuContext::Title);
		return;
	}
	
	// ensure we're attached to the vehicle pawn so that World Partition streaming works correctly
	bAttachToPawn = true;

	if (IsLocalPlayerController() && !GIsAutomationTesting && !IsRunningDedicatedServer() && GetWorld())
	{
		if (USoundWave* BirdsWave = LoadObject<USoundWave>(nullptr, TEXT("/Game/County/Audio/SFX/SFX_AmbientCountyBirds.SFX_AmbientCountyBirds")))
		{
			BirdsAmbienceAudio = UGameplayStatics::SpawnSound2D(GetWorld(), BirdsWave, 0.22f, 1.0f, 0.0f, nullptr, false, false);
		}
	}
	if (IsLocalPlayerController() && GetWorld())
	{
		if (UCountyConstructionSubsystem* ConSys = GetWorld()->GetSubsystem<UCountyConstructionSubsystem>())
		{
			ConSys->OnVehiclePurchaseSpawnRequested.AddUObject(this, &ATP_VehicleAdvPlayerController::HandleDealershipVehiclePurchase);
		}
	}
}

void ATP_VehicleAdvPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	InputComponent->BindKey(EKeys::F1, IE_Pressed, this, &ATP_VehicleAdvPlayerController::ToggleGraphicsSettings);
	InputComponent->BindKey(EKeys::F2, IE_Pressed, this, &ATP_VehicleAdvPlayerController::ToggleControlsMenu);
	InputComponent->BindKey(EKeys::F3, IE_Pressed, this, &ATP_VehicleAdvPlayerController::ToggleCharacterCustomization);
	InputComponent->BindKey(EKeys::F4, IE_Pressed, this, &ATP_VehicleAdvPlayerController::ToggleLanMenu);
	InputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &ATP_VehicleAdvPlayerController::ToggleWeaponWheel);
	InputComponent->BindKey(EKeys::T, IE_Pressed, this, &ATP_VehicleAdvPlayerController::ToggleTutorialTourPause);
	InputComponent->BindKey(EKeys::K, IE_Pressed, this, &ATP_VehicleAdvPlayerController::SkipIntroBroadcast);
	InputComponent->BindKey(EKeys::X, IE_Pressed, this, &ATP_VehicleAdvPlayerController::SkipIntroBroadcast);
	InputComponent->BindKey(EKeys::One, IE_Pressed, this, &ATP_VehicleAdvPlayerController::EquipFistsPressed);
	InputComponent->BindKey(EKeys::Two, IE_Pressed, this, &ATP_VehicleAdvPlayerController::EquipKnifePressed);
	InputComponent->BindKey(EKeys::Three, IE_Pressed, this, &ATP_VehicleAdvPlayerController::EquipAxePressed);
	InputComponent->BindKey(EKeys::F6, IE_Pressed, this, &ATP_VehicleAdvPlayerController::OpenEstateRollPressed);
	InputComponent->BindKey(EKeys::J, IE_Pressed, this, &ATP_VehicleAdvPlayerController::WorkMechanicShiftPressed);
	InputComponent->BindKey(EKeys::F7, IE_Pressed, this, &ATP_VehicleAdvPlayerController::CycleGraphicsTierPressed);
	InputComponent->BindKey(EKeys::F8, IE_Pressed, this, &ATP_VehicleAdvPlayerController::CycleWeatherPressed);
	InputComponent->BindKey(EKeys::G, IE_Pressed, this, &ATP_VehicleAdvPlayerController::ToggleIntroAutoCruise);
	InputComponent->BindKey(EKeys::C, IE_Pressed, this, &ATP_VehicleAdvPlayerController::ToggleVehicleCamera);
	InputComponent->BindKey(EKeys::P, IE_Pressed, this, &ATP_VehicleAdvPlayerController::TogglePhone);
	InputComponent->BindKey(EKeys::Up, IE_Pressed, this, &ATP_VehicleAdvPlayerController::TogglePhone);
	InputComponent->BindKey(EKeys::B, IE_Pressed, this, &ATP_VehicleAdvPlayerController::ToggleBuildMode);
	InputComponent->BindKey(EKeys::M, IE_Pressed, this, &ATP_VehicleAdvPlayerController::ToggleFullMap);
	{
		FInputKeyBinding Lmb(EKeys::LeftMouseButton, IE_Pressed);
		Lmb.bConsumeInput = false;
		Lmb.KeyDelegate.BindDelegate(this, &ATP_VehicleAdvPlayerController::BuildPlacePressed);
		InputComponent->KeyBindings.Add(MoveTemp(Lmb));
	}
	{
		FInputKeyBinding Rot(EKeys::R, IE_Pressed);
		Rot.bConsumeInput = false;
		Rot.KeyDelegate.BindDelegate(this, &ATP_VehicleAdvPlayerController::BuildRotatePressed);
		InputComponent->KeyBindings.Add(MoveTemp(Rot));
	}
	{
		FInputKeyBinding FlUp(EKeys::Q, IE_Pressed);
		FlUp.bConsumeInput = false;
		FlUp.KeyDelegate.BindDelegate(this, &ATP_VehicleAdvPlayerController::BuildFloorUpPressed);
		InputComponent->KeyBindings.Add(MoveTemp(FlUp));
	}
	{
		FInputKeyBinding FlDn(EKeys::Z, IE_Pressed);
		FlDn.bConsumeInput = false;
		FlDn.KeyDelegate.BindDelegate(this, &ATP_VehicleAdvPlayerController::BuildFloorDownPressed);
		InputComponent->KeyBindings.Add(MoveTemp(FlDn));
	}
	{
		FInputKeyBinding Upg(EKeys::F, IE_Pressed);
		Upg.bConsumeInput = false;
		Upg.KeyDelegate.BindDelegate(this, &ATP_VehicleAdvPlayerController::BuildUpgradeFinishPressed);
		InputComponent->KeyBindings.Add(MoveTemp(Upg));
	}
	{
		FInputKeyBinding Sty(EKeys::Y, IE_Pressed);
		Sty.bConsumeInput = false;
		Sty.KeyDelegate.BindDelegate(this, &ATP_VehicleAdvPlayerController::BuildCycleStylePressed);
		InputComponent->KeyBindings.Add(MoveTemp(Sty));
	}
	{
		FInputKeyBinding Dem(EKeys::X, IE_Pressed);
		Dem.bConsumeInput = false;
		Dem.KeyDelegate.BindDelegate(this, &ATP_VehicleAdvPlayerController::BuildDemolishPressed);
		InputComponent->KeyBindings.Add(MoveTemp(Dem));
	}
	{
		FInputKeyBinding Cur(EKeys::H, IE_Pressed);
		Cur.bConsumeInput = false;
		Cur.KeyDelegate.BindDelegate(this, &ATP_VehicleAdvPlayerController::ToggleBuildCursorPressed);
		InputComponent->KeyBindings.Add(MoveTemp(Cur));
	}
	{
		FInputKeyBinding PrevIt(EKeys::LeftBracket, IE_Pressed);
		PrevIt.bConsumeInput = false;
		PrevIt.KeyDelegate.BindDelegate(this, &ATP_VehicleAdvPlayerController::BuildPrevItemPressed);
		InputComponent->KeyBindings.Add(MoveTemp(PrevIt));
	}
	{
		FInputKeyBinding NextIt(EKeys::RightBracket, IE_Pressed);
		NextIt.bConsumeInput = false;
		NextIt.KeyDelegate.BindDelegate(this, &ATP_VehicleAdvPlayerController::BuildNextItemPressed);
		InputComponent->KeyBindings.Add(MoveTemp(NextIt));
	}
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ATP_VehicleAdvPlayerController::HandleMenuEscape).bExecuteWhenPaused = true;
	for (const FKey& Shift : { EKeys::LeftShift, EKeys::RightShift })
	{
		InputComponent->BindKey(Shift, IE_Pressed, this, &ATP_VehicleAdvPlayerController::SprintPressed);
		InputComponent->BindKey(Shift, IE_Released, this, &ATP_VehicleAdvPlayerController::SprintReleased);
	}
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
	if (ACountyOpeningSequence* Sequence = OpeningSequence.Get())
	{
		Sequence->SetSkipAudioVisible(false);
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
		if (!GIsAutomationTesting && Radio->OwnsDrivingControls())
		{
			return;
		}
		Radio->ToggleAutoCruise();
	}
}

void ATP_VehicleAdvPlayerController::ToggleWeaponWheel()
{
	if (!IsLocalPlayerController())
	{
		return;
	}
	if (!GIsAutomationTesting && GetWorld())
	{
		if (const UCountyRadioBroadcastSubsystem* Radio = GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>())
		{
			if (Radio->IsCinematicIntroActive())
			{
				return;
			}
		}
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

void ATP_VehicleAdvPlayerController::TogglePhone()
{
	if (!IsLocalPlayerController() || !GetWorld()) return;
	if (!GIsAutomationTesting)
	{
		if (const UCountyRadioBroadcastSubsystem* Radio = GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>())
		{
			if (Radio->IsCinematicIntroActive()) return;
		}
	}
	if (IsPhoneOpen())
	{
		PhoneWidget->RequestClose();
		return;
	}
	if (!GetPawn())
	{
		return;
	}
	if (!PhoneWidget)
	{
		PhoneWidget = CreateWidget<UCountyPhoneWidget>(this, UCountyPhoneWidget::StaticClass());
		if (PhoneWidget)
		{
			PhoneWidget->OnClosed.AddUObject(this, &ATP_VehicleAdvPlayerController::ClosePhone);
			PhoneWidget->OnLanRequested.AddUObject(this, &ATP_VehicleAdvPlayerController::ToggleLanMenu);
		}
	}
	if (!PhoneWidget) return;

	CloseMenus();
	if (ATP_ThirdPersonCharacter* PlayerCharacter = Cast<ATP_ThirdPersonCharacter>(GetPawn()))
	{
		PlayerCharacter->SetPhoneRequested(true);
	}
	PhoneWidget->RefreshUI();
	SetPhoneSurface(false);
	SetShowMouseCursor(true);
	SetIgnoreLookInput(true);
}

void ATP_VehicleAdvPlayerController::ClosePhone()
{
	CloseMenus();
}

void ATP_VehicleAdvPlayerController::ToggleLanMenu()
{
	if (!IsLocalPlayerController() || !GetWorld()) return;
	if (LanWidget && LanWidget->IsInViewport())
	{
		CloseMenus();
		return;
	}
	if (!LanWidget)
	{
		LanWidget = CreateWidget<UCountyLanMultiplayerWidget>(this, UCountyLanMultiplayerWidget::StaticClass());
		if (LanWidget)
		{
			LanWidget->OnClosed.AddUObject(this, &ATP_VehicleAdvPlayerController::CloseLanMenu);
		}
	}
	if (!LanWidget) return;

	CloseMenus();
	LanWidget->RefreshNetworkInfo();
	LanWidget->AddToViewport(110);
	SetShowMouseCursor(true);
	SetIgnoreMoveInput(true);
	SetIgnoreLookInput(true);
	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(LanWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
}

void ATP_VehicleAdvPlayerController::CloseLanMenu()
{
	CloseMenus();
	if (CountyGameMenu && CountyGameMenu->IsInViewport())
	{
		FInputModeUIOnly Mode;
		Mode.SetWidgetToFocus(CountyGameMenu->TakeWidget());
		SetInputMode(Mode);
		SetShowMouseCursor(true);
	}
}

void ATP_VehicleAdvPlayerController::HandleDealershipVehiclePurchase(
	const FCountyDealershipCarSpec& Spec, const FVector& SpawnLoc, const FRotator& SpawnRot)
{
	UWorld* World = GetWorld();
	if (!World || !World->GetPhysicsScene() || !HasAuthority())
	{
		return;
	}
	UCountyConstructionSubsystem* Construction = World->GetSubsystem<UCountyConstructionSubsystem>();
	const county::sim::DealerVehicle* Vehicle = Construction ? Construction->FindPurchasedVehicle(Spec.VehicleInstanceId) : nullptr;
	if (!Vehicle || Vehicle->status != county::sim::DealerStockStatus::Ordered)
	{
		return;
	}

	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = Spec.bLotInventory
		? ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding
		: ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	UClass* VehicleClass = ACountyDealershipVehiclePawn::StaticClass();
	if (Spec.ChassisHint == TEXT("OffroadBuggy"))
	{
		if (UClass* StarterClass = LoadClass<ATP_VehicleAdvPawn>(nullptr, TEXT("/Game/County/Vehicles/BP_CountyStarterCar.BP_CountyStarterCar_C")))
		{
			VehicleClass = StarterClass;
		}
	}
	else if (Spec.CarId == TEXT("car_cargo_van"))
	{
		VehicleClass = ACountyCargoVanPawn::StaticClass();
	}

	if (ATP_VehicleAdvPawn* PurchasedPawn = World->SpawnActor<ATP_VehicleAdvPawn>(VehicleClass, SpawnLoc, SpawnRot, SP))
	{
		PurchasedPawn->VehicleInstanceId = Spec.VehicleInstanceId;
		if (ACountyDealershipVehiclePawn* DealerPawn = Cast<ACountyDealershipVehiclePawn>(PurchasedPawn))
		{
			DealerPawn->ConfigureModelVariant(Spec.DisplayName, Spec.ChassisHint, Spec.PaintColor, Spec.Horsepower);
		}
		if (!Construction->ConfirmPurchasedVehicleDelivery(Spec.VehicleInstanceId, PurchasedPawn))
		{
			PurchasedPawn->Destroy();
		}
	}
}

void ATP_VehicleAdvPlayerController::ToggleBuildMode()
{
	if (!IsLocalPlayerController() || !GetWorld()) return;
	if (!GIsAutomationTesting)
	{
		if (const UCountyRadioBroadcastSubsystem* Radio = GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>())
		{
			if (Radio->IsCinematicIntroActive()) return;
		}
	}
	UCountyConstructionSubsystem* ConSys = GetWorld()->GetSubsystem<UCountyConstructionSubsystem>();
	if (!ConSys) return;

	ConSys->ToggleBuildMode(this);
	const bool bActive = ConSys->IsBuildModeActive();
	if (bActive)
	{
		CloseMenus();
		if (CombatEquipment)
		{
			CombatEquipment->HolsterCurrentWeapon();
		}
		if (!BuildModeWidget)
		{
			BuildModeWidget = CreateWidget<UCountyBuildModeWidget>(this, UCountyBuildModeWidget::StaticClass());
		}
		if (BuildModeWidget && !BuildModeWidget->IsInViewport())
		{
			BuildModeWidget->AddToViewport(35);
		}
		SetShowMouseCursor(false);
		SetIgnoreMoveInput(false);
		SetIgnoreLookInput(false);
		SetInputMode(FInputModeGameOnly());
	}
	else
	{
		if (BuildModeWidget && BuildModeWidget->IsInViewport())
		{
			BuildModeWidget->RemoveFromParent();
		}
		SetShowMouseCursor(false);
		SetIgnoreMoveInput(false);
		SetIgnoreLookInput(false);
		SetInputMode(FInputModeGameOnly());
	}
}

void ATP_VehicleAdvPlayerController::ToggleFullMap()
{
	if (!IsLocalPlayerController()) return;
	if (!GIsAutomationTesting && GetWorld())
	{
		if (const UCountyRadioBroadcastSubsystem* Radio = GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>())
		{
			if (Radio->IsCinematicIntroActive()) return;
		}
	}
	if (CombatHUD)
	{
		CombatHUD->ToggleFullMap();
	}
}

void ATP_VehicleAdvPlayerController::BuildPlacePressed()
{
	if (UCountyConstructionSubsystem* ConSys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr)
	{
		if (ConSys->IsBuildModeActive() && !(IsPhoneOpen()))
		{
			ConSys->TryPlaceAtGhost(this);
		}
	}
}

void ATP_VehicleAdvPlayerController::BuildRotatePressed()
{
	if (UCountyConstructionSubsystem* ConSys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr)
	{
		if (ConSys->IsBuildModeActive()) ConSys->RotateGhost(1);
	}
}

void ATP_VehicleAdvPlayerController::BuildFloorUpPressed()
{
	if (UCountyConstructionSubsystem* ConSys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr)
	{
		if (ConSys->IsBuildModeActive()) ConSys->StepFloorLevel(1);
	}
}

void ATP_VehicleAdvPlayerController::BuildFloorDownPressed()
{
	if (UCountyConstructionSubsystem* ConSys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr)
	{
		if (ConSys->IsBuildModeActive()) ConSys->StepFloorLevel(-1);
	}
}

void ATP_VehicleAdvPlayerController::BuildUpgradeFinishPressed()
{
	if (UCountyConstructionSubsystem* ConSys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr)
	{
		if (ConSys->IsBuildModeActive()) ConSys->TryUpgradeAimedModule(this);
	}
}

void ATP_VehicleAdvPlayerController::BuildCycleStylePressed()
{
	if (UCountyConstructionSubsystem* ConSys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr)
	{
		if (ConSys->IsBuildModeActive()) ConSys->CycleFinishStyle();
	}
}

void ATP_VehicleAdvPlayerController::BuildDemolishPressed()
{
	if (UCountyConstructionSubsystem* ConSys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr)
	{
		if (ConSys->IsBuildModeActive()) ConSys->TryDemolishAimedModule(this);
	}
}

void ATP_VehicleAdvPlayerController::ToggleBuildCursorPressed()
{
	if (const UCountyConstructionSubsystem* ConSys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr)
	{
		if (!ConSys->IsBuildModeActive() || (IsPhoneOpen()))
		{
			return;
		}
		const bool bShow = !ShouldShowMouseCursor();
		SetShowMouseCursor(bShow);
		SetIgnoreLookInput(bShow);
		if (bShow)
		{
			FInputModeGameAndUI InputMode;
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			SetInputMode(InputMode);
		}
		else
		{
			SetInputMode(FInputModeGameOnly());
		}
	}
}

void ATP_VehicleAdvPlayerController::BuildPrevItemPressed()
{
	if (UCountyConstructionSubsystem* ConSys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr)
	{
		if (!ConSys->IsBuildModeActive()) return;
		const int32 NumPieces = static_cast<int32>(ECountyBuildPieceKind::Fence) + 1;
		const int32 NumMachines = static_cast<int32>(ECountyMachineKind::AirScrubber) + 1;
		const int32 Total = NumPieces + NumMachines;
		const int32 Current = ConSys->IsPlacingMachine()
			? (NumPieces + static_cast<int32>(ConSys->GetSelectedMachineKind()))
			: static_cast<int32>(ConSys->GetSelectedPieceKind());
		const int32 Next = (Current - 1 + Total) % Total;
		if (Next < NumPieces) ConSys->SelectPieceKind(static_cast<ECountyBuildPieceKind>(Next));
		else ConSys->SelectMachineKind(static_cast<ECountyMachineKind>(Next - NumPieces));
		if (BuildModeWidget) BuildModeWidget->RefreshState();
	}
}

void ATP_VehicleAdvPlayerController::BuildNextItemPressed()
{
	if (UCountyConstructionSubsystem* ConSys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr)
	{
		if (!ConSys->IsBuildModeActive()) return;
		const int32 NumPieces = static_cast<int32>(ECountyBuildPieceKind::Fence) + 1;
		const int32 NumMachines = static_cast<int32>(ECountyMachineKind::AirScrubber) + 1;
		const int32 Total = NumPieces + NumMachines;
		const int32 Current = ConSys->IsPlacingMachine()
			? (NumPieces + static_cast<int32>(ConSys->GetSelectedMachineKind()))
			: static_cast<int32>(ConSys->GetSelectedPieceKind());
		const int32 Next = (Current + 1) % Total;
		if (Next < NumPieces) ConSys->SelectPieceKind(static_cast<ECountyBuildPieceKind>(Next));
		else ConSys->SelectMachineKind(static_cast<ECountyMachineKind>(Next - NumPieces));
		if (BuildModeWidget) BuildModeWidget->RefreshState();
	}
}

void ATP_VehicleAdvPlayerController::ParkVehicleSafely(ATP_VehicleAdvPawn* Vehicle)
{
	if (!IsValid(Vehicle)) return;
	if (UChaosWheeledVehicleMovementComponent* Movement = Vehicle->GetChaosVehicleMovement())
	{
		Movement->bReverseAsBrake = false;
		Movement->SetThrottleInput(0.0f);
		Movement->SetSteeringInput(0.0f);
		Movement->SetBrakeInput(1.0f);
		Movement->SetHandbrakeInput(true);
		Movement->SetTargetGear(0, true);
		Movement->SetParked(true);
		if (FMath::Abs(Movement->GetForwardSpeed()) < 220.0f)
		{
			if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(Vehicle->GetRootComponent()))
			{
				Prim->SetPhysicsLinearVelocity(FVector::ZeroVector);
				Prim->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
			}
			Movement->SetSleeping(true);
		}
	}
}

void ATP_VehicleAdvPlayerController::ToggleCharacterCustomization()
{
	const UCountySaveSubsystem* Saves = GetGameInstance()->GetSubsystem<UCountySaveSubsystem>();
	const bool bAtOpeningMirror = OpeningStep == EOpeningStep::CharacterCreation;
	if (!IsLocalPlayerController() || (!bAtOpeningMirror && Saves &&
		(Saves->NeedsOpeningAppearance(GetWorld()) || Saves->HasConfirmedOpeningAppearance(GetWorld()))))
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
	if (!bAtOpeningMirror)
	{
		BeginCustomizationView(OnFootCharacter);
	}
	CharacterCustomizationWidget->SetSelection(
		OnFootCharacter->GetAppearanceComponent()->GetBodyPresetIndex(),
		OnFootCharacter->GetAppearanceComponent()->GetFacePresetIndex(),
		OnFootCharacter->GetAppearanceComponent()->GetHairStyleIndex(),
		OnFootCharacter->GetAppearanceComponent()->GetShirtStyleIndex(),
		OnFootCharacter->GetAppearanceComponent()->GetPantsStyleIndex(),
		OnFootCharacter->GetAppearanceComponent()->GetShoesStyleIndex(),
		OnFootCharacter->GetAppearanceComponent()->GetHatStyleIndex(),
		OnFootCharacter->GetAppearanceComponent()->GetOccupationOutfitIndex());
	if (bAtOpeningMirror)
	{
		ACountyCharacterPreview::CreateFor(CharacterCustomizationWidget);
		CharacterCustomizationWidget->SetMirrorCreationMode();
	}
	else
	{
		CharacterCustomizationWidget->SetChangeMode();
	}
	CharacterCustomizationWidget->AddToViewport(100);
	SetShowMouseCursor(true);
	SetIgnoreMoveInput(true);
	SetIgnoreLookInput(true);
	if (bAtOpeningMirror)
	{
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(CharacterCustomizationWidget->TakeWidget());
		SetInputMode(InputMode);
		CharacterCustomizationWidget->FocusCharacterNameInput();
	}
	else
	{
		FInputModeGameAndUI InputMode;
		InputMode.SetWidgetToFocus(CharacterCustomizationWidget->TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(InputMode);
	}
}

void ATP_VehicleAdvPlayerController::CloseCharacterCustomization()
{
	if (bWritingOpeningSave)
	{
		return;
	}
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
	if (!Appearance || !CharacterCustomizationWidget || bWritingOpeningSave)
	{
		return;
	}

	const bool bOpening = OpeningStep == EOpeningStep::CharacterCreation;
	bool bApplied = false;
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ACountyCharacterPreview> It(World); It; ++It)
		{
			if (const UCountyCharacterAppearanceComponent* PreviewApp = It->GetPreviewAppearanceComponent())
			{
				FCountyCharacterAppearance FullApp = PreviewApp->GetSavedAppearance();
				FullApp.BodyPreset = static_cast<ECountyCharacterBodyPreset>(FMath::Clamp(BodyIndex, 0, 1));
				FullApp.FacePresetId = UCountyCharacterAppearanceComponent::GetFacePresetIdForIndex(FaceIndex);
				FullApp.HairStyleId = UCountyCharacterAppearanceComponent::GetHairStyleIdForIndex(HairIndex);
				FullApp.ShirtStyleId = UCountyCharacterAppearanceComponent::GetShirtStyleIdForIndex(ShirtIndex);
				FullApp.PantsStyleId = UCountyCharacterAppearanceComponent::GetPantsStyleIdForIndex(PantsIndex);
				FullApp.ShoesStyleId = UCountyCharacterAppearanceComponent::GetShoesStyleIdForIndex(ShoesIndex);
				FullApp.HatStyleId = UCountyCharacterAppearanceComponent::GetHatStyleIdForIndex(HatIndex);
				FullApp.OutfitPreset = static_cast<ECountyCharacterOutfitPreset>(OutfitIndex);
				bApplied = Appearance->RestoreSavedAppearance(FullApp);
				break;
			}
		}
	}
	if (!bApplied)
	{
		bApplied = Appearance->ApplyCustomizationIndices(BodyIndex, FaceIndex, HairIndex, ShirtIndex, PantsIndex, ShoesIndex, HatIndex, !bOpening, OutfitIndex);
	}
	if (bApplied)
	{
		CharacterCustomizationWidget->SetSelection(
			Appearance->GetBodyPresetIndex(), Appearance->GetFacePresetIndex(), Appearance->GetHairStyleIndex(),
			Appearance->GetShirtStyleIndex(), Appearance->GetPantsStyleIndex(), Appearance->GetShoesStyleIndex(), Appearance->GetHatStyleIndex(), Appearance->GetOccupationOutfitIndex());
		if (bOpening)
		{
			UCountySaveSubsystem* Saves = GetGameInstance()->GetSubsystem<UCountySaveSubsystem>();
			Saves->OnSaveFinished.RemoveAll(this);
			Saves->OnSaveFinished.AddUObject(this, &ATP_VehicleAdvPlayerController::OnOpeningSaveFinished);
			bWritingOpeningSave = Saves->SaveOpeningAppearance(this, CharacterCustomizationWidget->GetCharacterName());
			CharacterCustomizationWidget->SetStatus(bWritingOpeningSave
				? NSLOCTEXT("CountyOpening", "Saving", "Creating your save…")
				: Saves->GetLastError(),
				!bWritingOpeningSave);
			if (!bWritingOpeningSave)
			{
				Saves->OnSaveFinished.RemoveAll(this);
			}
		}
		else
		{
			CharacterCustomizationWidget->SetStatus(FText::FromString(TEXT("Appearance saved.")));
		}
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
	if (IsPhoneOpen())
	{
		if (ATP_ThirdPersonCharacter* PlayerCharacter = Cast<ATP_ThirdPersonCharacter>(GetPawn()))
		{
			PlayerCharacter->SetPhoneRequested(false);
		}
		ClosePhoneSurface();
	}
	if (LanWidget && LanWidget->IsInViewport())
	{
		LanWidget->RemoveFromParent();
	}

	SetShowMouseCursor(false);
	ResetIgnoreMoveInput();
	ResetIgnoreLookInput();
	FInputModeGameOnly InputMode;
	SetInputMode(InputMode);
}

void ATP_VehicleAdvPlayerController::ToggleVehicleSeat()
{
	if (!IsLocalPlayerController())
	{
		return;
	}
	if (TryOpeningInteraction())
	{
		return;
	}
	if (!GIsAutomationTesting && GetWorld())
	{
		if (const UCountyRadioBroadcastSubsystem* Radio = GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>())
		{
			if (Radio->OwnsDrivingControls())
			{
				return;
			}
		}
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
			|| !CanEnterArrivalVehicle(Actor) || !CountyGameplayContracts::Vehicle::CanAcceptDriver(Actor, OnFootCharacter))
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
		if (IsPhoneOpen())
		{
			CloseMenus();
		}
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
	if (IsPhoneOpen()) return;
	if (const UCountyConstructionSubsystem* ConSys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr)
	{
		if (ConSys->IsBuildModeActive()) return;
	}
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
	if (const UCountyConstructionSubsystem* ConSys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr)
	{
		if (ConSys->IsBuildModeActive()) return;
	}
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

void ATP_VehicleAdvPlayerController::UpdateIntroCamera(float Delta, bool bArrived)
{
	if (!IsLocalController())
	{
		return;
	}
	ATP_VehicleAdvPawn* CameraVehicle = OpeningStep == EOpeningStep::Taxi
		? OpeningTaxi.Get()
		: VehiclePawn.Get();
	if (!IsValid(CameraVehicle))
	{
		return;
	}
	const bool bNewCamera = !IsValid(IntroCamera);
	if (bNewCamera)
	{
		FActorSpawnParameters Params;
		Params.Owner = this;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		IntroCamera = GetWorld()->SpawnActor<ACameraActor>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
		if (!IntroCamera)
		{
			return;
		}
		IntroCameraStartedAt = GetWorld()->GetTimeSeconds();
	}

	const FVector Forward = CameraVehicle->GetActorForwardVector().GetSafeNormal2D();
	const FVector Right = FVector::CrossProduct(FVector::UpVector, Forward);
	const FVector Car = CameraVehicle->GetActorLocation();
	const float Elapsed = GetWorld()->GetTimeSeconds() - IntroCameraStartedAt;
	const float Reveal = bArrived ? 0.0f : FMath::SmoothStep(4.0f, 14.0f, Elapsed);
	const float Lateral = FMath::Lerp(340.0f, -290.0f, Reveal);
	const FVector LookAt = Car + Forward * 40.0f + FVector(0, 0, 95);
	FVector Desired = Car + Forward * FMath::Lerp(-640.0f, -430.0f, Reveal)
		+ Right * Lateral + FVector(0, 0, FMath::Lerp(285.0f, 235.0f, Reveal));

	FCollisionQueryParams Query(SCENE_QUERY_STAT(CountyIntroCamera), false, CameraVehicle);
	if (OpeningTaxiDriver.IsValid())
	{
		Query.AddIgnoredActor(OpeningTaxiDriver.Get());
	}
	if (GetPawn())
	{
		Query.AddIgnoredActor(GetPawn());
	}
	FHitResult Hit;
	if (GetWorld()->SweepSingleByChannel(Hit, LookAt, Desired, FQuat::Identity, ECC_Camera,
		FCollisionShape::MakeSphere(28.0f), Query))
	{
		// Never pin the camera right inside or flush against the taxi roof/side panels.
		const FVector Dir = (Desired - LookAt).GetSafeNormal();
		const float SafeDist = FMath::Max(FVector::Dist(LookAt, Hit.Location) - 20.0f, 290.0f);
		Desired = LookAt + Dir * SafeDist;
	}
	const FVector CameraLocation = bNewCamera || Hit.bBlockingHit ? Desired
		: FMath::VInterpTo(IntroCamera->GetActorLocation(), Desired, Delta, 4.0f);
	const FRotator Facing = (LookAt - CameraLocation).Rotation();
	IntroCamera->SetActorLocationAndRotation(CameraLocation, Facing);
	UCameraComponent* Lens = IntroCamera->GetCameraComponent();
	Lens->SetFieldOfView(FMath::FInterpTo(Lens->FieldOfView, bArrived ? 63.0f : 72.0f, Delta, 1.4f));
	Lens->SetConstraintAspectRatio(false);

	if (bNewCamera)
	{
		SetViewTarget(IntroCamera);
	}
}

void ATP_VehicleAdvPlayerController::ReleaseIntroCamera()
{
	if (IsValid(IntroCamera))
	{
		if (GetViewTarget() == IntroCamera)
		{
			AActor* GameplayView = GetPawn() ? static_cast<AActor*>(GetPawn()) : this;
			SetViewTarget(GameplayView);
		}
		IntroCamera->Destroy();
	}
	IntroCamera = nullptr;
}

void ATP_VehicleAdvPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (CountyGameMenu)
	{
		CountyGameMenu->RemoveFromParent();
	}
	if (IsValid(IntroCamera))
	{
		IntroCamera->Destroy();
		IntroCamera = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void ATP_VehicleAdvPlayerController::Tick(float Delta)
{
	Super::Tick(Delta);
	UpdateCountyOpening(Delta);
	UpdateCountyGameOver();
	UpdatePhoneSurface();
	if (const ATP_VehicleAdvPawn* Driven = Cast<ATP_VehicleAdvPawn>(GetPawn());
		HasAuthority() && Driven && Driven->VehicleInstanceId.IsValid())
	{
		if (UCountyConstructionSubsystem* Construction = GetWorld()->GetSubsystem<UCountyConstructionSubsystem>())
		{
			Construction->TrackDealerTestDrive(Driven->VehicleInstanceId, Driven, Delta);
		}
	}
	if (BirdsAmbienceAudio)
	{
		bool bDuckForIntro = false;
		if (const UCountyRadioBroadcastSubsystem* Radio = GetWorld() ? GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>() : nullptr)
		{
			bDuckForIntro = Radio->IsCinematicIntroActive();
		}
		const float TargetBirdsVol = bDuckForIntro ? 0.08f : (GetPawn() == VehiclePawn ? 0.16f : 0.28f);
		BirdsAmbienceAudio->SetVolumeMultiplier(FMath::FInterpTo(BirdsAmbienceAudio->VolumeMultiplier, TargetBirdsVol, Delta, 3.0f));
	}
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
			if (!GIsAutomationTesting && Radio->OwnsDrivingControls())
			{
				SetVehicleMappingsActive(false);
				SetVehicleMouseLookMappingActive(false);
				if (VehicleUI)
				{
					VehicleUI->SetVisibility(ESlateVisibility::Collapsed);
				}

				if (Radio->IsAutoCruiseActive())
				{
					if (UChaosWheeledVehicleMovementComponent* Movement = VehiclePawn->GetChaosVehicleMovement())
					{
						Movement->SetSleeping(false);
						Movement->SetParked(false);
						Movement->SetHandbrakeInput(false);
					}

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
					// Only invoke DoBrake when actually braking, because DoBrake(0.0f) zeros throttle input.
					if (AutoBrake > KINDA_SMALL_NUMBER)
					{
						VehiclePawn->DoBrake(AutoBrake);
					}
					else
					{
						VehiclePawn->DoThrottle(AutoThrottle);
					}
				}
				else
				{
					// Car has arrived in the Town Hall Parking Lot: lock into Park with bReverseAsBrake=false so it NEVER reverses!
					ParkVehicleSafely(VehiclePawn);
				}

				bWasCinematicActiveLastTick = true;
				UpdateIntroCamera(Delta, !Radio->IsAutoCruiseActive());
			}
			else
			{
				if (bWasCinematicActiveLastTick)
				{
					bWasCinematicActiveLastTick = false;
					ReleaseIntroCamera();
					ParkVehicleSafely(VehiclePawn);
					if (UChaosWheeledVehicleMovementComponent* Movement = VehiclePawn->GetChaosVehicleMovement())
					{
						Movement->bReverseAsBrake = true;
					}
				}
				SetVehicleMappingsActive(true);
				SetVehicleMouseLookMappingActive(true);
				if (VehicleUI && VehicleUI->GetVisibility() != ESlateVisibility::Visible)
				{
					VehicleUI->SetVisibility(ESlateVisibility::Visible);
				}
			}
		}
	}

	if (IntroCamera && OpeningStep != EOpeningStep::Taxi && (!IsValid(VehiclePawn) || GetPawn() != VehiclePawn))
	{
		ReleaseIntroCamera();
	}

	if (IsValid(VehiclePawn) && IsValid(VehicleUI) && GetPawn() == VehiclePawn)
	{
		if (const UChaosVehicleMovementComponent* Movement = VehiclePawn->GetChaosVehicleMovement())
		{
			VehicleUI->UpdateSpeed(Movement->GetForwardSpeed());
			VehicleUI->UpdateGear(Movement->GetCurrentGear());
		}
		VehicleUI->UpdateFuel(
			CountyGameplayContracts::Vehicle::GetFuelFraction(VehiclePawn),
			CountyGameplayContracts::Vehicle::GetFuelLiters(VehiclePawn),
			CountyGameplayContracts::Vehicle::GetFuelCapacityLiters(VehiclePawn));
	}
}

void ATP_VehicleAdvPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (IsValid(InPawn) && InPawn->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass()))
	{
		if (CombatEquipment)
		{
			CombatEquipment->SetSprintingRequested(false);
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

			UCountyRadioBroadcastSubsystem* Radio = GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>();
			const UCountySaveSubsystem* Saves = GetGameInstance()->GetSubsystem<UCountySaveSubsystem>();
			if (OnFootPawn)
			{
				if (!GIsAutomationTesting && GetNetMode() == NM_Standalone &&
					(!Saves || (!Saves->HasStagedLoad() && !Saves->NeedsOpeningAppearance(GetWorld()))) &&
					Radio && Radio->ShouldStartDriveInIntro() && VehiclePawn)
				{
					StageCountyArrival(OnFootPawn, VehiclePawn);
				}
				SetControlRotation(OnFootPawn->GetActorRotation());
				Possess(OnFootPawn);
			}
		}
		else
		{
			StartArrivalDriveIfReady(VehiclePawn);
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
				if (ATP_VehicleAdvGameMode* Mode = GetWorld()->GetAuthGameMode<ATP_VehicleAdvGameMode>();
					Mode && IsLocalController())
				{
					Mode->ApplyStartingAppearance(Appearance);
				}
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

void ATP_VehicleAdvPlayerController::EquipFistsPressed()
{
	if (CombatEquipment && !IsPhoneOpen()) { CombatEquipment->SelectMeleeWeapon(ECountyMeleeWeapon::Unarmed); }
}

void ATP_VehicleAdvPlayerController::EquipKnifePressed()
{
	if (CombatEquipment && !IsPhoneOpen()) { CombatEquipment->SelectMeleeWeapon(ECountyMeleeWeapon::Knife); }
}

void ATP_VehicleAdvPlayerController::EquipAxePressed()
{
	if (CombatEquipment && !IsPhoneOpen()) { CombatEquipment->SelectMeleeWeapon(ECountyMeleeWeapon::Axe); }
}

void ATP_VehicleAdvPlayerController::OpenEstateRollPressed()
{
	if (UWorld* W = GetWorld())
	{
		if (UCountyPlayerLifeSubsystem* Life = W->GetSubsystem<UCountyPlayerLifeSubsystem>())
		{
			Life->OpenLawyerRollUI(this);
		}
	}
}

void ATP_VehicleAdvPlayerController::WorkMechanicShiftPressed()
{
	if (UWorld* W = GetWorld())
	{
		float Mult = 1.0f;
		if (UCountyPlayerLifeSubsystem* Life = W->GetSubsystem<UCountyPlayerLifeSubsystem>())
		{
			Mult = Life->GetMechanicPayoutMultiplier();
		}
		if (UCountyConstructionSubsystem* Con = W->GetSubsystem<UCountyConstructionSubsystem>())
		{
			const int64 Pay = FMath::RoundToInt64(FMath::RandRange(220, 480) * 100 * Mult);
			Con->CreditPlayerRevenue(Pay, TEXT("Mechanic Bay Diagnostic & Repair Shift"));
		}
	}
}

void ATP_VehicleAdvPlayerController::CycleGraphicsTierPressed()
{
	if (UWorld* W = GetWorld())
	{
		if (UCountyGraphicsDirectorSubsystem* GD = W->GetSubsystem<UCountyGraphicsDirectorSubsystem>())
		{
			const int32 Next = (static_cast<int32>(GD->GetGraphicsTier()) + 1) % 5;
			GD->SetGraphicsTier(static_cast<ECountyGraphicsTier>(Next));
		}
	}
}

void ATP_VehicleAdvPlayerController::CycleWeatherPressed()
{
	if (UWorld* W = GetWorld())
	{
		if (UCountyGraphicsDirectorSubsystem* GD = W->GetSubsystem<UCountyGraphicsDirectorSubsystem>())
		{
			const int32 Next = (static_cast<int32>(GD->GetWeatherState()) + 1) % 6;
			GD->SetWeatherState(static_cast<ECountyWeatherState>(Next));
		}
	}
}
