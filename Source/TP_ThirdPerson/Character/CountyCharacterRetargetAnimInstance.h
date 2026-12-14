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

/** Runtime IK Retarget Pose From Mesh node used by the player appearance mesh. */
UCLASS(Transient, NotBlueprintable)
class TP_THIRDPERSON_API UCountyCharacterRetargetAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	void ConfigureRetargetSource(USkeletalMeshComponent* SourceMesh, UIKRetargeter* Retargeter);
	void SetVehicleSeatPoseTargets(const FCountyVehicleSeatPoseTargets& Targets);

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;

private:
	UPROPERTY(Transient)
	FAnimNode_RetargetPoseFromMesh RetargetPoseNode;
};

