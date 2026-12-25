// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "TP_VehicleAdvPlayerController.generated.h"

class ACameraActor;
class UAudioComponent;
class UInputMappingContext;
class UInputAction;
class ATP_VehicleAdvPawn;
class ATP_ThirdPersonCharacter;
class UTP_VehicleAdvUI;
class UGraphicsSettingsWidget;
class UControlsMenuWidget;
class UCharacterCustomizationWidget;
class UCountyEquipmentComponent;
class UCountyInteractionComponent;
class ATutorialGuideCharacter;
class UCountyBuildModeWidget;
class UCountyCombatHUDWidget;
class UCountyLanMultiplayerWidget;
class UCountyPhoneWidget;
class UCountyPhoneScreenComponent;
class UCountyGameMenu;
class ACountyArrivalAttendant;
class ACountyOpeningSequence;
class ACountyRegionalAirport;
enum class ECountySaveSlot : uint8;
enum class ECountyMenuContext : uint8;
enum class ECountyMenuCommand : uint8;
class UCountyWeaponWheelWidget;
struct FCountyDealershipCarSpec;
class ACountyTrainingRange;

/**
 *  Vehicle Player Controller class
 *  Handles input mapping and user interface
 */
UCLASS(abstract, Config="Game")
class ATP_VehicleAdvPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category ="Input|Input Mappings")
	TArray<UInputMappingContext*> DefaultMappingContexts;

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> MobileExcludedMappingContexts;

	/** Third-person movement and mouse-look mappings used only while on foot. */
	UPROPERTY()
	TArray<TObjectPtr<UInputMappingContext>> OnFootMappingContexts;

	bool bOnFootMappingsActive = false;
	bool bVehicleMappingsActive = false;

	/** Mouse-X orbit mapping, active only while possessing a vehicle. */
	UPROPERTY()
	TObjectPtr<UInputMappingContext> VehicleMouseLookMappingContext;

	/** Shared vehicle keyboard/gamepad context, always active while a vehicle is possessed. */
	UPROPERTY()
	TObjectPtr<UInputMappingContext> VehicleDefaultMappingContext;

	/** On-foot-only firearm action mappings and shared contextual interaction mapping. */
	UPROPERTY()
	TObjectPtr<UInputMappingContext> CombatMappingContext;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> InteractionMappingContext;

	UPROPERTY()
	TObjectPtr<UInputAction> CombatFireAction;

	UPROPERTY()
	TObjectPtr<UInputAction> CombatAimAction;

	UPROPERTY()
	TObjectPtr<UInputAction> CombatReloadAction;

	UPROPERTY()
	TObjectPtr<UInputAction> CombatCycleWeaponAction;

	UPROPERTY()
	TObjectPtr<UInputAction> CombatDropWeaponAction;

	UPROPERTY()
	TObjectPtr<UInputAction> CombatChangeFireModeAction;

	UPROPERTY()
	TArray<TObjectPtr<UInputAction>> CombatWeaponSlotActions;

	UPROPERTY()
	TObjectPtr<UInputAction> CountyInteractAction;

	/** Mobile controls widget to spawn */
	UPROPERTY(EditAnywhere, Category="Input|Touch Controls")
	TSubclassOf<UUserWidget> MobileControlsWidgetClass;

	/** Pointer to the mobile controls widget */
	UPROPERTY()
	TObjectPtr<UUserWidget> MobileControlsWidget;

	/** If true, the player will use UMG touch controls even if not playing on mobile platforms */
	UPROPERTY(EditAnywhere, Config, Category = "Input|Touch Controls")
	bool bForceTouchControls = false;

	/** If true, the optional steering wheel input mapping context will be registered */
	UPROPERTY(EditAnywhere, Category = "Input|Steering Wheel Controls")
	bool bUseSteeringWheelControls = false;

	/** Optional Input Mapping Context to be used for steering wheel input.
	 *  This is added alongside the default Input Mapping Context and does not block other forms of input.
	 */
	UPROPERTY(EditAnywhere, Category = "Input|Steering Wheel Controls", meta = (EditCondition = "bUseSteeringWheelControls"))
	UInputMappingContext* SteeringWheelInputMappingContext;

	/** Type of vehicle to automatically respawn when it's destroyed */
	UPROPERTY(EditAnywhere, Category="Vehicle|Respawn")
	TSubclassOf<ATP_VehicleAdvPawn> VehiclePawnClass;

	/** On-foot character spawned beside the starter vehicle and reused when entering/exiting. */
	UPROPERTY(EditDefaultsOnly, Category="Vehicle|Occupant")
	TSubclassOf<ATP_ThirdPersonCharacter> OnFootPawnClass;

	/** Pointer to the controlled vehicle pawn */
	UPROPERTY(Transient)
	TObjectPtr<ATP_VehicleAdvPawn> VehiclePawn;

	/** The one player character associated with this controller and vehicle. */
	UPROPERTY(Transient)
	TObjectPtr<ACharacter> OnFootPawn;

	/** Type of the UI to spawn */
	UPROPERTY(EditAnywhere, Category="Vehicle|UI")
	TSubclassOf<UTP_VehicleAdvUI> VehicleUIClass;

	/** Pointer to the UI widget */
	UPROPERTY()
	TObjectPtr<UTP_VehicleAdvUI> VehicleUI;

	/** Runtime graphics menu owned by this local player controller. */
	UPROPERTY()
	TObjectPtr<UGraphicsSettingsWidget> GraphicsSettingsWidget;

	/** Keyboard reference panel, opened with F2. */
	UPROPERTY()
	TObjectPtr<UControlsMenuWidget> ControlsMenuWidget;

	/** Local appearance screen. It is only available while the player is on foot. */
	UPROPERTY()
	TObjectPtr<UCharacterCustomizationWidget> CharacterCustomizationWidget;

	/** Temporary local camera state used to keep the character visible while editing appearance. */
	bool bCustomizationViewStateCaptured = false;
	bool bCustomizationWasFirstPerson = false;
	FRotator CustomizationSavedControlRotation = FRotator::ZeroRotator;
	FVector CustomizationSavedCameraTargetOffset = FVector::ZeroVector;
	float CustomizationSavedCameraArmLength = 0.0f;

	UPROPERTY(VisibleAnywhere, Category="Combat")
	TObjectPtr<UCountyEquipmentComponent> CombatEquipment;

	UPROPERTY(VisibleAnywhere, Category="Interaction")
	TObjectPtr<UCountyInteractionComponent> WorldInteraction;

	UPROPERTY()
	TObjectPtr<UCountyCombatHUDWidget> CombatHUD;

	UPROPERTY()
	TObjectPtr<UCountyWeaponWheelWidget> WeaponWheelWidget;

	UPROPERTY()
	TObjectPtr<UCountyPhoneWidget> PhoneWidget;

	UPROPERTY(Transient)
	TObjectPtr<UCountyPhoneScreenComponent> PhoneScreen;

	bool IsPhoneOpen() const;
	void SetPhoneSurface(bool bPhysicalScreen);
	void UpdatePhoneSurface();
	void ClosePhoneSurface();

	UPROPERTY()
	TObjectPtr<UCountyBuildModeWidget> BuildModeWidget;

	UPROPERTY()
	TObjectPtr<UCountyLanMultiplayerWidget> LanWidget;

	UPROPERTY(Transient)
	TObjectPtr<UCountyGameMenu> CountyGameMenu;

	TWeakObjectPtr<APawn> ObservedDeadPawn;
	TWeakObjectPtr<ACountyArrivalAttendant> ArrivalAttendant;
	TWeakObjectPtr<ATP_VehicleAdvPawn> ArrivalCar;
	double GameOverAt = 0.0;
	bool bPausedForCountyMenu = false;
	bool bCountyLobbyOpen = false;

	void HandleMenuEscape();
	void ShowCountyMenu(ECountyMenuContext Context);
	void DismissCountyMenu();
	void HandleCountyMenuCommand(ECountyMenuCommand Command);
	void UpdateCountyGameOver();
	void SprintPressed();
	void SprintReleased();
	bool StageCountyArrival(APawn* Visitor, ATP_VehicleAdvPawn* Car);
	bool CanEnterArrivalVehicle(AActor* Vehicle) const;
	void StartArrivalDriveIfReady(ATP_VehicleAdvPawn* Car);

	enum class EOpeningStep : uint8 { Uninitialized, Inactive, Film, CharacterCreation, AirportLanding, TaxiWalk, Taxi, MayorGreeting };
	EOpeningStep OpeningStep = EOpeningStep::Uninitialized;
	bool bWritingOpeningSave = false;
	TWeakObjectPtr<ACountyRegionalAirport> OpeningAirport;
	TWeakObjectPtr<ACountyOpeningSequence> OpeningSequence;
	TWeakObjectPtr<ATP_VehicleAdvPawn> OpeningTaxi;
	TWeakObjectPtr<ATP_ThirdPersonCharacter> OpeningTaxiDriver;
	void UpdateCountyOpening(float DeltaSeconds);
	void FinishCountyOpeningFilm();
	void PlayCountyOpeningFilm();
	void ReturnFromCountyOpeningMap();
	bool TryOpeningInteraction();
	void OnOpeningSaveFinished(ECountySaveSlot Slot, bool bSuccess);
	bool SpawnOpeningTaxi();
	void BeginTownAirportLanding();
	void UpdateTownAirportLanding(float DeltaSeconds);
	void BeginTaxiWalkBoarding();
	void UpdateTaxiWalkBoarding(float DeltaSeconds);
	bool BeginOpeningTaxiRide();
	void UpdateOpeningTaxiRide(float DeltaSeconds);
	void CompleteOpeningTaxiRide();
	void BeginMayorArrivalGreeting();
	void UpdateMayorArrivalGreeting(float DeltaSeconds);
	void FinishMayorArrivalGreeting();
	bool CheckOpeningDoubleSpace(const FText& PromptText);
	bool IsOpeningOverlayBlockingPlay() const;
	float OpeningStageTimer = 0.0f;
	double OpeningLastSpaceTime = -10.0;
	TWeakObjectPtr<class ACameraActor> OpeningStageCamera;
	FVector TaxiWalkStart = FVector::ZeroVector;
	FVector TaxiWalkEnd = FVector::ZeroVector;
	FVector MayorStartLocation = FVector::ZeroVector;
	FVector MayorGreetLocation = FVector::ZeroVector;

	UPROPERTY(Transient)
	TObjectPtr<ACountyTrainingRange> TrainingRange;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> BirdsAmbienceAudio;

	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> IntroCamera;

	double IntroCameraStartedAt = 0.0;
	void UpdateIntroCamera(float Delta, bool bArrived);
	void ReleaseIntroCamera();

	bool bWasCinematicActiveLastTick = false;

	bool bPendingVehicleExit = false;
	float NextVehicleExitAttemptTime = 0.0f;
		
protected:

	/** Gameplay initialization */
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Input setup */
	virtual void SetupInputComponent() override;

public:
	ATP_VehicleAdvPlayerController();

	UFUNCTION(Client, Reliable)
	void ClientSetCountyLobby(bool bInLobby);
	const UInputMappingContext* GetVehicleDefaultMappingContext() const { return VehicleDefaultMappingContext; }
	const UInputMappingContext* GetVehicleMouseLookMappingContext() const { return VehicleMouseLookMappingContext; }

	/** Update vehicle UI on tick */
	virtual void Tick(float Delta) override;

protected:

	/** Pawn setup */
	virtual void OnPossess(APawn* InPawn) override;
	virtual void AcknowledgePossession(APawn* InPawn) override;

	/** Handles pawn destruction and respawning */
	UFUNCTION()
	void OnPawnDestroyed(AActor* DestroyedPawn);

	/** Returns true if the player should use UMG touch controls */
	bool ShouldUseTouchControls() const;

	UFUNCTION()
	void ToggleGraphicsSettings();

	UFUNCTION()
	void CloseGraphicsSettings();

	UFUNCTION()
	void ToggleControlsMenu();

	UFUNCTION()
	void CloseControlsMenu();

	UFUNCTION()
	void ToggleWeaponWheel();

	UFUNCTION()
	void CloseWeaponWheel();

	UFUNCTION()
	void TogglePhone();

	UFUNCTION()
	void ClosePhone();

	UFUNCTION()
	void ToggleLanMenu();

	UFUNCTION()
	void CloseLanMenu();

	void HandleDealershipVehiclePurchase(const FCountyDealershipCarSpec& Spec, const FVector& SpawnLoc, const FRotator& SpawnRot);

	UFUNCTION()
	void ToggleBuildMode();

	UFUNCTION()
	void ToggleFullMap();

	UFUNCTION()
	void BuildPlacePressed();

	UFUNCTION()
	void BuildRotatePressed();

	UFUNCTION()
	void BuildFloorUpPressed();

	UFUNCTION()
	void BuildFloorDownPressed();

	UFUNCTION()
	void BuildUpgradeFinishPressed();

	UFUNCTION()
	void BuildCycleStylePressed();

	UFUNCTION()
	void BuildDemolishPressed();

	UFUNCTION()
	void ToggleBuildCursorPressed();

	UFUNCTION()
	void BuildPrevItemPressed();

	UFUNCTION()
	void BuildNextItemPressed();

	void ParkVehicleSafely(ATP_VehicleAdvPawn* Vehicle);

	UFUNCTION()
	void SkipIntroBroadcast();

	UFUNCTION()
	void EquipFistsPressed();

	UFUNCTION()
	void EquipKnifePressed();

	UFUNCTION()
	void EquipAxePressed();

	UFUNCTION()
	void OpenEstateRollPressed();

	UFUNCTION()
	void WorkMechanicShiftPressed();

	UFUNCTION()
	void CycleGraphicsTierPressed();

	UFUNCTION()
	void CycleWeatherPressed();

	UFUNCTION()
	void ToggleIntroAutoCruise();

	UFUNCTION()
	void ToggleCharacterCustomization();

	UFUNCTION()
	void CloseCharacterCustomization();

	UFUNCTION()
	void ApplyCharacterAppearance(int32 BodyIndex, int32 FaceIndex, int32 HairIndex, int32 ShirtIndex, int32 PantsIndex, int32 ShoesIndex, int32 HatIndex, int32 OutfitIndex);

	UFUNCTION()
	void ToggleVehicleSeat();

	/** T key: pause or resume the tutorial guide tour. */
	UFUNCTION()
	void ToggleTutorialTourPause();

	UFUNCTION()
	void ToggleVehicleCamera();
	void FirePressed();
	void FireReleased();
	void AimPressed();
	void AimReleased();
	void ReloadPressed();
	void CycleWeaponPressed();
	void DropWeaponPressed();
	void CycleFireModePressed();
	void SelectWeapon1();
	void SelectWeapon2();
	void SelectWeapon3();
	void SelectWeapon4();
	void SelectWeapon5();
	void EnsureTrainingRange(APawn* OnFootCharacter);

	void TryCompleteVehicleExit();

	void SetOnFootMappingsActive(bool bActive);
	void SetVehicleMappingsActive(bool bActive);
	void SetVehicleMouseLookMappingActive(bool bActive);
	void BeginCustomizationView(ATP_ThirdPersonCharacter* OnFootCharacter);
	void RestoreCustomizationView();

	void CloseMenus();
};
