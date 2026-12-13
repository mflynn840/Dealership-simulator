// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Components/SkinnedMeshComponent.h"
#include "VehicleSeatComponent.generated.h"

class ACharacter;
class ATP_VehicleAdvPawn;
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

	/** Returns the temporary poseable mesh used to keep the seated driver visible. */
	UPoseableMeshComponent* GetDriverPoseMesh() const { return DriverPoseMesh; }

	/** Returns the hidden skeletal mesh that evaluates the configured seated animation. */
	USkeletalMeshComponent* GetDriverAnimationSourceMesh() const { return DriverAnimationSourceMesh; }

	/** Evaluates the seated body, pedal IK, and steering-wheel hand targets for the current frame. */
	void UpdateDriverPose();

	/** Speed threshold for entering or leaving, in Unreal cm/s. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Seat", meta=(ClampMin="0.0", Units="cm/s"))
	float MaximumSeatTransitionSpeed = 25.0f;

	/** Character orientation and fallback anchor relative to the vehicle skeletal mesh. The final actor location is solved from PelvisReferenceVehicleLocal. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Seat")
	FTransform DriverSeatRelativeTransform = FTransform(FRotator::ZeroRotator, FVector(-15.0f, -30.0f, 60.0f));

	/** The seated pelvis reference, in the vehicle skeletal mesh's local space. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Seat|Pose", meta=(Units="cm"))
	FVector PelvisReferenceVehicleLocal = FVector(-15.0f, -30.0f, 68.0f);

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

	/** Hand contact points in the configured steering wheel component's local space. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Pose|Steering Wheel", meta=(Units="cm"))
	FVector LeftHandWheelContact = FVector(0.0f, -10.9f, 6.3f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Pose|Steering Wheel", meta=(Units="cm"))
	FVector RightHandWheelContact = FVector(0.0f, 10.9f, 6.3f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Pose|Steering Wheel", meta=(Units="deg"))
	FRotator LeftHandWheelContactRotation = FRotator::ZeroRotator;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Pose|Steering Wheel", meta=(Units="deg"))
	FRotator RightHandWheelContactRotation = FRotator::ZeroRotator;

	/** Elbow pole vectors in vehicle skeletal mesh space, to keep the arms bending toward the wheel. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Pose|Steering Wheel", meta=(Units="cm"))
	FVector LeftElbowPoleVehicleLocal = FVector(5.0f, -65.0f, 125.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Pose|Steering Wheel", meta=(Units="cm"))
	FVector RightElbowPoleVehicleLocal = FVector(5.0f, 5.0f, 125.0f);

	/** Pedal target points in the vehicle skeletal mesh's local space. Configure inside each model's footwell. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Pose|Pedals", meta=(Units="cm"))
	FVector LeftFootPedalTargetVehicleLocal = FVector(23.0f, -45.0f, 70.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Pose|Pedals", meta=(Units="cm"))
	FVector RightFootPedalTargetVehicleLocal = FVector(23.0f, -15.0f, 70.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Pose|Pedals", meta=(Units="deg"))
	FRotator LeftFootTargetRotationVehicleLocal = FRotator::ZeroRotator;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Pose|Pedals", meta=(Units="deg"))
	FRotator RightFootTargetRotationVehicleLocal = FRotator::ZeroRotator;

	/** Knee pole vectors in the vehicle skeletal mesh's local space; position each toward the cabin front. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Pose|Pedals", meta=(Units="cm"))
	FVector LeftKneePoleVehicleLocal = FVector(70.0f, -65.0f, 115.0f);
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Pose|Pedals", meta=(Units="cm"))
	FVector RightKneePoleVehicleLocal = FVector(70.0f, -30.0f, 115.0f);

	/** Inclusive footwell bounds in the vehicle skeletal mesh's local space. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Pose|Pedals", meta=(Units="cm"))
	FVector FootWellMinimumVehicleLocal = FVector(20.0f, -85.0f, 60.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Pose|Pedals", meta=(Units="cm"))
	FVector FootWellMaximumVehicleLocal = FVector(120.0f, 10.0f, 120.0f);

	/** Permitted envelope for knee, calf and foot joints, relative to the vehicle skeletal mesh. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Pose|Pedals", meta=(Units="cm"))
	FVector DriverLegsMinimumVehicleLocal = FVector(-60.0f, -95.0f, 40.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Pose|Pedals", meta=(Units="cm"))
	FVector DriverLegsMaximumVehicleLocal = FVector(130.0f, 25.0f, 150.0f);

	/** Local-space cabin envelope shown by the seating debugger. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Pose|Debug", meta=(Units="cm"))
	FVector CabinMinimumVehicleLocal = FVector(-60.0f, -130.0f, 20.0f);
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Driver Pose|Debug", meta=(Units="cm"))
	FVector CabinMaximumVehicleLocal = FVector(180.0f, 40.0f, 200.0f);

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
	FVector VehicleLocalToPoseComponent(const FVector& VehicleLocalPoint, const ATP_VehicleAdvPawn* Vehicle) const;
	bool SolveTwoBoneLimb(const FName RootBone, const FName JointBone, const FName EndBone,
		const FVector& JointTarget, const FVector& EffectorTarget, const FQuat& EffectorRotation);
	void DrawSeatPoseDebug(const ATP_VehicleAdvPawn* Vehicle) const;
	TSet<FName> WarnedUnreachableTargets;
	float PoseDiagnosticLogAccumulator = 0.0f;
	void LogDriverPoseDiagnostics(const ATP_VehicleAdvPawn* Vehicle);
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};
