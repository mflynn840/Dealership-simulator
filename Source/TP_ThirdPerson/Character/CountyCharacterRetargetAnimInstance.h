// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "AnimNodes/AnimNode_RetargetPoseFromMesh.h"
#include "CountyGameplayContracts/CountyVehicleInterfaces.h"
#include "CountyCharacterRetargetAnimInstance.generated.h"

class UIKRetargeter;
class USkeletalMeshComponent;
class UAnimInstance;

/** Weapon hand targets expressed in the appearance mesh's component-space centimeters. */
struct FCountyWeaponPoseTargets
{
	bool bEnabled = false;
	bool bUseSupportHand = false;
	bool bOverrideLeftHandRotation = true;
	bool bOverrideRightHandRotation = true;
	FVector RightElbowPole = FVector::ZeroVector;
	FVector RightHandTarget = FVector::ZeroVector;
	FRotator RightHandRotation = FRotator::ZeroRotator;
	FVector LeftElbowPole = FVector::ZeroVector;
	FVector LeftHandTarget = FVector::ZeroVector;
	FRotator LeftHandRotation = FRotator::ZeroRotator;
};

/** Runtime IK Retarget Pose From Mesh node used by the player appearance mesh. */
UCLASS(Transient, NotBlueprintable)
class TP_THIRDPERSON_API UCountyCharacterRetargetAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	void ConfigureRetargetSource(USkeletalMeshComponent* SourceMesh, UIKRetargeter* Retargeter);
	void SetVehicleSeatPoseTargets(const FCountyVehicleSeatPoseTargets& Targets);
	void SetWeaponPoseTargets(const FCountyWeaponPoseTargets& Targets);
	void SetMeleePoseTargets(const FCountyWeaponPoseTargets& Targets);
	void SetPhonePoseTargets(const FCountyWeaponPoseTargets& Targets);
	void SetHandNormalization(bool bMale, float Height01);

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;

private:
	UPROPERTY(Transient)
	FAnimNode_RetargetPoseFromMesh RetargetPoseNode;
};

