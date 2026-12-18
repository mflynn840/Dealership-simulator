// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "CountyGameplayContracts/CountyVehicleInterfaces.h"
#include "Combat/CountyFallDamagePolicy.h"
#include "TP_ThirdPersonCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UCountyCharacterAppearanceComponent;
class UCountyHealthComponent;
class UCountyCombatLifeComponent;
class UCountyPhonePresentationComponent;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  A simple player-controllable third person character
 *  Implements a controllable orbiting camera
 */
UCLASS(abstract)
class TP_THIRDPERSON_API ATP_ThirdPersonCharacter : public ACharacter, public ICountyVehicleOccupantInterface
{
	GENERATED_BODY()

	/** Camera boom positioning the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;

	/** Local-only first-person view; vehicles use an independent camera. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FirstPersonCamera;

	/** Reusable appearance owner; only cosmetic state lives here. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCountyCharacterAppearanceComponent> AppearanceComponent;

	/** Reusable authoritative health state; UI observes its delegates instead of owning health. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCountyHealthComponent> HealthComponent;

	/** Data-driven fall damage boundaries applied on authoritative landings. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Health", meta = (AllowPrivateAccess = "true"))
	FCountyFallDamagePolicy FallDamagePolicy;

	/** Character death presentation and temporary development respawn. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCountyCombatLifeComponent> CombatLifeComponent;

	/** Local presentation state. This is intentionally not replicated. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Camera", meta = (AllowPrivateAccess = "true"))
	bool bFirstPersonView = false;

	/** Camera-local eye point in the capsule frame, just forward of the chest. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Camera|First Person", meta=(AllowPrivateAccess="true", Units="cm"))
	FVector FirstPersonCameraRelativeLocation = FVector(28.0f, 0.0f, 68.0f);

	bool bDefaultControllerRotationYaw = false;
	bool bDefaultOrientRotationToMovement = true;
	bool bDefaultUseControllerDesiredRotation = false;
	float FootstepStrideAccum = 0.0f;
	float WalkSpeedBeforeSprint = 0.0f;

	UPROPERTY(EditDefaultsOnly, Category="Movement|Sprint", meta=(ClampMin="1.0", ClampMax="2.0"))
	float SprintSpeedMultiplier = 1.45f;

	UPROPERTY(ReplicatedUsing=OnRep_Sprinting)
	bool bSprinting = false;

	UFUNCTION()
	void OnRep_Sprinting();
	void PlayFootstepSFX(bool bIsLanding = false);
	void ApplyLocalCameraPreferences();
	
protected:

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MouseLookAction;

public:
	void SetPhoneRequested(bool bRequested);

	/** Constructor */
	ATP_ThirdPersonCharacter();	

	virtual void BeginPlay() override;
	virtual void PawnClientRestart() override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintPure, Category="Movement|Sprint")
	bool IsSprinting() const { return bSprinting; }
	bool CanStartSprint() const;
	void SetSprintingAuthority(bool bNewSprinting);

	/** Authoritative landing damage from the movement component's velocity. */
	virtual void Landed(const FHitResult& Hit) override;

protected:

	/** Initialize input action bindings */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

protected:

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);
	void LookWithMouse(const FInputActionValue& Value);

	/** Switches the local on-foot view between first person and third person. */
	void ToggleFootCamera();

public:

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles look inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoLook(float Yaw, float Pitch);

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

public:

	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }

	/** Returns the first-person camera subobject. */
	FORCEINLINE class UCameraComponent* GetFirstPersonCamera() const { return FirstPersonCamera; }

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	UCountyCharacterAppearanceComponent* GetAppearanceComponent() const { return AppearanceComponent; }

	UFUNCTION(BlueprintPure, Category="Character|Health")
	UCountyHealthComponent* GetHealthComponent() const { return HealthComponent; }

	/** Selects local on-foot presentation without changing replicated gameplay state. */
	UFUNCTION(BlueprintCallable, Category = "Camera", meta = (AdvancedDisplay = "bPersistPreference"))
	void SetFootCameraMode(bool bUseFirstPerson, bool bPersistPreference = true);

	UFUNCTION(BlueprintPure, Category = "Camera")
	FORCEINLINE bool IsFirstPersonView() const { return bFirstPersonView; }

	/** Applies the rotation policy for the active on-foot view and combat aim state. */
	void ApplyCombatRotationPolicy(bool bAiming);

	virtual FCountyCharacterVehicleFitMetrics GetVehicleFitMetrics_Implementation() const override;
	virtual USkeletalMeshComponent* GetVehicleOccupantMesh_Implementation() const override;
	virtual USkeletalMeshComponent* GetVehicleOccupantPresentationMesh_Implementation() const override;
	virtual void SetVehicleSeatPoseTargets_Implementation(const FCountyVehicleSeatPoseTargets& Targets) override;
	virtual bool BeginVehicleSeatPresentation_Implementation(USkeletalMeshComponent* SeatPoseSource) override;
	virtual void EndVehicleSeatPresentation_Implementation() override;
	virtual bool IsFirstPersonOnFootView_Implementation() const override;
	virtual void SetFirstPersonOnFootView_Implementation(bool bFirstPerson, bool bBlend) override;
};

