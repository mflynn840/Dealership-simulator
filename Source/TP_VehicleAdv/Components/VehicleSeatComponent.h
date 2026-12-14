// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Components/SkinnedMeshComponent.h"
#include "CountyGameplayContracts/CountyVehicleInterfaces.h"
#include "VehicleSeatComponent.generated.h"

class ACharacter;
class AActor;
class UAnimSequence;
class UPoseableMeshComponent;
class USkeletalMeshComponent;

/** Owns one vehicle's driver seat attachment and stopped-only enter/exit rules. */
UCLASS(ClassGroup=(Vehicle), meta=(BlueprintSpawnableComponent))
class TP_VEHICLEADV_API UVehicleSeatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UVehicleSeatComponent();

	/** Attaches the player character to the driver seat if the vehicle is stopped and the seat is free. */
	bool TryEnter(ACharacter* Character);

	/** Places the seated character beside the vehicle if the vehicle is stopped and an exit is clear. */
	bool TryExit(ACharacter* Character);

	/** Returns the sole current driver, if any. */
	ACharacter* GetOccupant() const { return Occupant; }

	/** Evaluates the occupant against the vehicle's shared cockpit layout and body-space frame. */
	FCountyVehicleCockpitFitReport EvaluateOccupantFit(const ACharacter* Character) const;

	/** Returns the temporary poseable mesh used to keep the seated driver visible. */
	UPoseableMeshComponent* GetDriverPoseMesh() const { return DriverPoseMesh; }

	/** Returns the hidden skeletal mesh that evaluates the configured seated animation. */
	USkeletalMeshComponent* GetDriverAnimationSourceMesh() const { return DriverAnimationSourceMesh; }

	/** Evaluates the seated body, pedal IK, and steering-wheel hand targets for the current frame. */
	void UpdateDriverPose();

	/** Speed threshold for entering or leaving, in Unreal cm/s. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Seat", meta=(ClampMin="0.0", Units="cm/s"))
	float MaximumSeatTransitionSpeed = 25.0f;

	/** Model-authored cockpit anchors and limits. Every value uses the interface's vehicle cockpit frame. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Seat|Cockpit")
	FCountyVehicleCockpitLayout CockpitLayout;

	/** Reusable seated base animation for this seat. It must use the occupant mesh's skeleton. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Driver Seat|Pose")
	TObjectPtr<UAnimSequence> SeatedDriverAnimation = nullptr;

	/** Fixed source-animation sample used as the stable seated base pose; steering and pedals are applied by IK. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Driver Seat|Pose", meta=(ClampMin="0.0", Units="s"))
	float SeatedDriverPoseTimeSeconds = 0.5f;

	/** Character skeleton bone names used by the shared two-bone solvers. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Seat|Pose|Skeleton")
	FName PelvisBoneName = TEXT("pelvis");
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Seat|Pose|Skeleton")
	FName LeftLegRootBone = TEXT("thigh_l");
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Seat|Pose|Skeleton")
	FName LeftLegJointBone = TEXT("calf_l");
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Seat|Pose|Skeleton")
	FName LeftLegEndBone = TEXT("foot_l");
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Seat|Pose|Skeleton")
	FName RightLegRootBone = TEXT("thigh_r");
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Seat|Pose|Skeleton")
	FName RightLegJointBone = TEXT("calf_r");
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Seat|Pose|Skeleton")
	FName RightLegEndBone = TEXT("foot_r");
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Seat|Pose|Skeleton")
	FName LeftArmRootBone = TEXT("upperarm_l");
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Seat|Pose|Skeleton")
	FName LeftArmJointBone = TEXT("lowerarm_l");
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Seat|Pose|Skeleton")
	FName LeftArmEndBone = TEXT("hand_l");
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Seat|Pose|Skeleton")
	FName RightArmRootBone = TEXT("upperarm_r");
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Seat|Pose|Skeleton")
	FName RightArmJointBone = TEXT("lowerarm_r");
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Seat|Pose|Skeleton")
	FName RightArmEndBone = TEXT("hand_r");

	/** Sideways distance from the car's center used to find a safe exit. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Seat", meta=(ClampMin="120.0", Units="cm"))
	float ExitSideDistance = 260.0f;

	/** Enable seat anchors, limb targets, joint positions and reach measurements during PIE. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Driver Pose|Debug")
	bool bDrawSeatPoseDebug = false;

	/** Log measured driver joints without drawing debug primitives into visual captures. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Driver Pose|Debug")
	bool bLogSeatPoseDiagnostics = false;

	/** True when both pedal and both steering wheel targets are reachable without limb stretching. */
	UPROPERTY(Transient, BlueprintReadOnly, Category="Driver Pose|Debug")
	bool bDriverPoseTargetsReachable = false;

private:
	UPROPERTY(Transient)
	TObjectPtr<ACharacter> Occupant;

	UPROPERTY(Transient)
	TObjectPtr<UPoseableMeshComponent> DriverPoseMesh;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> DriverAnimationSourceMesh;

	bool bRestoreFirstPersonView = false;
	bool bRestoreCharacterMeshVisibility = true;
	EVisibilityBasedAnimTickOption PreviousVisibilityTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;

	bool CreateDriverPoseMesh(ACharacter* Character);
	void DestroyDriverPoseMesh(ACharacter* Character);
	FTransform GetResolvedSeatTransform(const ACharacter* Character) const;
	FVector VehicleLocalToPoseComponent(const FVector& VehicleLocalPoint, const AActor* Vehicle) const;
	bool SolveTwoBoneLimb(const FName RootBone, const FName JointBone, const FName EndBone,
		const FVector& JointTarget, const FVector& EffectorTarget, const FQuat& EffectorRotation,
		bool bApplyEffectorRotation = true);
	void DrawSeatPoseDebug(const AActor* Vehicle) const;
	TSet<FName> WarnedUnreachableTargets;
	float PoseDiagnosticLogAccumulator = 0.0f;
	void LogDriverPoseDiagnostics(const AActor* Vehicle);
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};
