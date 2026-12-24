// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "WheeledVehiclePawn.h"
#include "CountyGameplayContracts/CountyVehicleInterfaces.h"
#include "TP_VehicleAdvPawn.generated.h"

class UAudioComponent;
class UCameraComponent;
class USpringArmComponent;
class USceneComponent;
class UInputAction;
class UChaosWheeledVehicleMovementComponent;
class UVehicleSeatComponent;
struct FInputActionValue;

/** Data-driven baseline for automatic light-vehicle gearing. Ratios are normalized by
 * the final drive; the last ratio is calibrated from tire radius, engine redline, and
 * the requested design top speed when the vehicle begins play. Upshifts are
 * calibrated from the engine curve's peak-power band, not from RPM alone. */
USTRUCT(BlueprintType)
struct FVehicleAutomaticTransmissionProfile
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vehicle|Transmission", meta=(ClampMin="1.0"))
	float FinalDriveRatio = 3.55f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vehicle|Transmission", meta=(ClampMin="2"))
	int32 ForwardGearCount = 6;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vehicle|Transmission", meta=(ClampMin="1.0"))
	float FirstGearRatio = 3.9f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vehicle|Transmission", meta=(ClampMin="0.1", ClampMax="200.0", Units="mph"))
	float TargetTopSpeedMPH = 150.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vehicle|Transmission", meta=(ClampMin="0.1", ClampMax="0.98"))
	float UpshiftRPMFraction = 0.90f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vehicle|Transmission", meta=(ClampMin="0.1", ClampMax="0.9"))
	float DownshiftRPMFraction = 0.45f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vehicle|Transmission", meta=(ClampMin="0.05", ClampMax="1.0", Units="s"))
	float GearChangeTimeSeconds = 0.28f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vehicle|Transmission", meta=(ClampMin="1.0"))
	float ReverseGearRatio = 10.5f;
};

/**
 *  Vehicle Pawn class
 *  Handles common functionality for all vehicle types,
 *  including input handling and camera management.
 *  
 *  Specific vehicle configurations are handled in subclasses.
 */
UCLASS(abstract)
class ATP_VehicleAdvPawn : public AWheeledVehiclePawn, public ICountyVehicleInterface
{
	GENERATED_BODY()

	/** Spring Arm for the front camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category ="Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* FrontSpringArm;

	/** Front Camera component */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category ="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FrontCamera;

	/** Spring Arm for the back camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category ="Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* BackSpringArm;

	/** Back Camera component */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category ="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* BackCamera;

	/** Reusable driver seat and safe enter/exit handling. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category ="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UVehicleSeatComponent> DriverSeat;

	/** Simple modeled steering wheel, animated from the Chaos steering input. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category ="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInstancedStaticMeshComponent> SteeringWheelVisual;

	/** Cast pointer to the Chaos Vehicle movement component */
	TObjectPtr<UChaosWheeledVehicleMovementComponent> ChaosVehicleMovement;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Audio", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UAudioComponent> EngineAudioComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Audio", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UAudioComponent> TireAudioComp;

	/** Shared automatic-transmission settings. Vehicle subclasses and Blueprint children can tune this profile. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vehicle|Transmission", meta=(AllowPrivateAccess="true"))
	FVehicleAutomaticTransmissionProfile AutomaticTransmissionProfile;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PreRegisterAllComponents() override;
	void RebuildSteeringWheelGeometry();
	void ApplyAutomaticTransmissionProfile();

	/** Steering Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* SteeringAction;

	/** Throttle Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* ThrottleAction;

	/** Brake Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* BrakeAction;

	/** Handbrake Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* HandbrakeAction;

	/** Look Around Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* LookAroundAction;

	/** Toggle Camera Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* ToggleCameraAction;

	/** Reset Vehicle Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* ResetVehicleAction;

	/** Keeps track of which camera is active */
	bool bFrontCameraActive = false;
	bool bWasMovingForward = false;
	/** Keep the safe egress stop from becoming an automatic reverse launch. */
	bool bSafeDriverExitStopPending = false;
	bool bReverseAsBrakeBeforeSafeExit = true;
	float VisualSteeringWheelAngleDegrees = 0.0f;
	FRotator VisualSteeringWheelBaseRotation = FRotator::ZeroRotator;
	int32 LastTelemetryGear = INDEX_NONE;
	float VehicleTelemetryLogAccumulator = 0.0f;

	/** Keeps track of whether the car is flipped. If this is true for two flip checks, resets the vehicle automatically */
	bool bPreviousFlipCheck = false;

	/** Time between automatic flip checks */
	UPROPERTY(EditAnywhere, Category="Flip Check", meta = (Units = "s"))
	float FlipCheckTime = 3.0f;

	/** Minimum dot product value for the vehicle's up direction that we still consider upright */
	UPROPERTY(EditAnywhere, Category="Flip Check")
	float FlipCheckMinDot = -0.2f;

	/** Flip check timer */
	FTimerHandle FlipCheckTimer;

public:
	/** Inventory identifier assigned when the purchased vehicle is delivered. */
	UPROPERTY(BlueprintReadOnly, Transient, Category="Vehicle|Ownership")
	FGuid VehicleInstanceId;

	ATP_VehicleAdvPawn();

	/** Recompute the live wheel, engine, and transmission setup after a model swap. */
	void RefreshVehicleDynamicsSetup();

	/** Default outside diameter for the procedural reference wheel, in centimeters. */
	static constexpr float SteeringWheelOutsideDiameterCm = 26.0f;

	/** Presentation-only wheel rotation limit; keep hands on their side until hand-over-hand animation exists. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vehicle|Interior", meta=(ClampMin="15.0", ClampMax="90.0", Units="deg"))
	float MaxVisualSteeringWheelAngleDegrees = 60.0f;

	/** Maximum wheel/hand-IK angular speed for smooth response to steering input. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vehicle|Interior", meta=(ClampMin="30.0", ClampMax="360.0", Units="deg/s"))
	float VisualSteeringWheelTurnRateDegreesPerSecond = 180.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vehicle|Fuel", meta=(ClampMin="10.0", ClampMax="250.0"))
	float FuelTankCapacityLiters = 55.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle|Fuel", meta=(ClampMin="0.0"))
	float CurrentFuelLiters = 46.75f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vehicle|Fuel", meta=(ClampMin="1.0", ClampMax="60.0"))
	float FuelConsumptionLitersPer100Km = 9.5f;

	UFUNCTION(BlueprintPure, Category="Vehicle|Transmission")
	float GetTargetTopSpeedMPH() const { return AutomaticTransmissionProfile.TargetTopSpeedMPH; }

	UFUNCTION(BlueprintCallable, Category="Vehicle|Fuel")
	void ConsumeFuelLiters(float AmountLiters);

	UFUNCTION(BlueprintPure, Category="Vehicle|Fuel")
	bool HasFuel() const { return CurrentFuelLiters > KINDA_SMALL_NUMBER; }

	// Begin Pawn interface

	virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;

	// End Pawn interface

	// Begin Actor interface

	/** Initialization */
	virtual void BeginPlay() override;

	/** Cleanup */
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

	/** Update */
	virtual void Tick(float Delta) override;

	// End Actor interface

protected:

	/** Handles steering input */
	void Steering(const FInputActionValue& Value);

	/** Handles throttle input */
	void Throttle(const FInputActionValue& Value);

	/** Handles brake input */
	void Brake(const FInputActionValue& Value);

	/** Handles brake start/stop inputs */
	void StartBrake(const FInputActionValue& Value);
	void StopBrake(const FInputActionValue& Value);

	/** Handles handbrake start/stop inputs */
	void StartHandbrake(const FInputActionValue& Value);
	void StopHandbrake(const FInputActionValue& Value);

	/** Handles look around input */
	void LookAround(const FInputActionValue& Value);

	/** Handles toggle camera input */
	void ToggleCamera(const FInputActionValue& Value);

	/** Handles reset vehicle input */
	void ResetVehicle(const FInputActionValue& Value);

public:

	/** Handle steering input by input actions or mobile interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoSteering(float SteeringValue);

	/** Handle throttle input by input actions or mobile interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoThrottle(float ThrottleValue);

	/** Handle brake input by input actions or mobile interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoBrake(float BrakeValue);

	/** Handle brake start input by input actions or mobile interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoBrakeStart();

	/** Handle brake stop input by input actions or mobile interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoBrakeStop();

	/** Handle handbrake start input by input actions or mobile interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoHandbrakeStart();

	/** Handle handbrake stop input by input actions or mobile interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoHandbrakeStop();

	/** Handle look input by input actions or mobile interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoLookAround(float YawDelta);

	/** Handle toggle camera input by input actions or mobile interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoToggleCamera();

	/** Applies speed cues to the active cameras while preserving the speedometer's real unit conversion. */
	void UpdateSpeedPresentation(float SpeedKmh);

	/** Recenters once when changing from stopped/reverse into forward motion. */
	void UpdateChaseCameraAlignment(float ForwardSpeedCmPerSecond, float DeltaSeconds);

	/** Handle reset vehicle input by input actions or mobile interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoResetVehicle();

	/** Clears driving input and secures the vehicle after the driver exits. */
	void SecureAfterDriverExit();

	/** Applies the cockpit profile's wheel-frame transform after model components are constructed. */
	virtual void ApplyCockpitLayoutToVehicle();

	virtual FCountyVehicleCockpitLayout GetVehicleCockpitLayout_Implementation() const override;
	virtual USceneComponent* GetVehicleCockpitFrame_Implementation() const override;
	virtual USceneComponent* GetVehicleSteeringWheelFrame_Implementation() const override;
	virtual ACharacter* GetVehicleDriver_Implementation() const override;
	virtual bool CanAcceptVehicleDriver_Implementation(ACharacter* Character) const override;
	virtual bool TryEnterVehicle_Implementation(ACharacter* Character) override;
	virtual bool TryExitVehicle_Implementation(ACharacter* Character) override;
	virtual float GetVehicleForwardSpeedCmPerSecond_Implementation() const override;
	virtual float GetVehicleSeatTransitionSpeedCmPerSecond_Implementation() const override;
	virtual void RequestSafeDriverExitStop_Implementation() override;
	virtual void SecureVehicleAfterDriverExit_Implementation() override;
	virtual void ToggleVehicleCamera_Implementation() override;
	virtual float RefuelVehicleLiters_Implementation(float AmountLiters) override;
	virtual float GetVehicleFuelFraction_Implementation() const override;
	virtual float GetVehicleFuelLiters_Implementation() const override;
	virtual float GetVehicleFuelCapacityLiters_Implementation() const override;
	virtual bool RepairVehicleCondition_Implementation(float AmountBps, const FString& ServiceDescription) override;

protected:

	/** Called when the brake lights are turned on or off */
	UFUNCTION(BlueprintImplementableEvent, Category="Vehicle")
	void BrakeLights(bool bBraking);

	/** Checks if the car is flipped upside down and automatically resets it */
	UFUNCTION()
	void FlippedCheck();

public:
	/** Returns the front spring arm subobject */
	FORCEINLINE USpringArmComponent* GetFrontSpringArm() const { return FrontSpringArm; }
	/** Returns the front camera subobject */
	FORCEINLINE UCameraComponent* GetFollowCamera() const { return FrontCamera; }
	/** Returns the back spring arm subobject */
	FORCEINLINE USpringArmComponent* GetBackSpringArm() const { return BackSpringArm; }
	/** Returns the back camera subobject */
	FORCEINLINE UCameraComponent* GetBackCamera() const { return BackCamera; }
	/** Returns the reusable driver seat component. */
	FORCEINLINE UVehicleSeatComponent* GetDriverSeat() const { return DriverSeat; }
	/** Returns the procedural-by-instances steering wheel visual. */
	FORCEINLINE UInstancedStaticMeshComponent* GetSteeringWheelVisual() const { return SteeringWheelVisual; }
	/** Returns the rotating steering-wheel frame used by occupant hand IK. */
	virtual USceneComponent* GetDriverSteeringWheelComponent() const { return SteeringWheelVisual.Get(); }
	/** Returns the model-local axis normal to the steering-wheel plane. */
	virtual FVector GetDriverSteeringWheelRotationAxisLocal() const { return FVector::ForwardVector; }
	/** Returns the cast Chaos Vehicle Movement subobject */
	FORCEINLINE const TObjectPtr<UChaosWheeledVehicleMovementComponent>& GetChaosVehicleMovement() const { return ChaosVehicleMovement; }
	FORCEINLINE UAudioComponent* GetEngineAudioComponent() const { return EngineAudioComp.Get(); }
	FORCEINLINE UAudioComponent* GetTireAudioComponent() const { return TireAudioComp.Get(); }
	FORCEINLINE const UInputAction* GetSteeringAction() const { return SteeringAction; }
	FORCEINLINE const UInputAction* GetThrottleAction() const { return ThrottleAction; }
	FORCEINLINE const UInputAction* GetBrakeAction() const { return BrakeAction; }
	FORCEINLINE const UInputAction* GetLookAroundAction() const { return LookAroundAction; }
};
