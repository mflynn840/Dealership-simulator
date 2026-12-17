// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "VehicleSeatComponent.h"

#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "TwoBoneIK.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/ConstructorHelpers.h"

UVehicleSeatComponent::UVehicleSeatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
	SetComponentTickEnabled(false);

	static ConstructorHelpers::FObjectFinder<UAnimSequence> SeatedAnimation(
		TEXT("/Game/County/Animation/Quaternius/Retargeted/AS_QuaterniusDrivingLoop_Quinn.AS_QuaterniusDrivingLoop_Quinn"));
	if (SeatedAnimation.Succeeded())
	{
		SeatedDriverAnimation = SeatedAnimation.Object;
	}
}

bool UVehicleSeatComponent::CreateDriverPoseMesh(ACharacter* Character)
{
	if (!IsValid(Character) || !Character->GetClass()->ImplementsInterface(UCountyVehicleOccupantInterface::StaticClass()))
	{
		return false;
	}
	USkeletalMeshComponent* CharacterMesh = CountyGameplayContracts::Occupant::GetMesh(Character);
	USkeletalMesh* CharacterSkeletalMesh = CharacterMesh ? CharacterMesh->GetSkeletalMeshAsset() : nullptr;
	if (!CharacterMesh || !CharacterSkeletalMesh || !SeatedDriverAnimation ||
		!SeatedDriverAnimation->GetSkeleton() || CharacterSkeletalMesh->GetSkeleton() != SeatedDriverAnimation->GetSkeleton())
	{
		UE_LOG(LogTemp, Error, TEXT("Vehicle seat %s cannot create a seated pose: character mesh and configured seated animation must share a skeleton."), *GetNameSafe(this));
		return false;
	}

	bRestoreCharacterMeshVisibility = CharacterMesh->IsVisible();
	PreviousVisibilityTickOption = CharacterMesh->VisibilityBasedAnimTickOption;

	DriverAnimationSourceMesh = NewObject<USkeletalMeshComponent>(Character, NAME_None, RF_Transient);
	DriverPoseMesh = NewObject<UPoseableMeshComponent>(Character, NAME_None, RF_Transient);
	if (!DriverAnimationSourceMesh || !DriverPoseMesh)
	{
		DestroyDriverPoseMesh(Character);
		return false;
	}

	Character->AddInstanceComponent(DriverAnimationSourceMesh);
	DriverAnimationSourceMesh->SetupAttachment(Character->GetRootComponent());
	DriverAnimationSourceMesh->SetSkeletalMesh(CharacterSkeletalMesh);
	DriverAnimationSourceMesh->SetRelativeTransform(CharacterMesh->GetRelativeTransform());
	DriverAnimationSourceMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DriverAnimationSourceMesh->SetCastShadow(false);
	DriverAnimationSourceMesh->SetVisibility(false, true);
	DriverAnimationSourceMesh->SetHiddenInGame(true, true);
	DriverAnimationSourceMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	DriverAnimationSourceMesh->PrimaryComponentTick.TickGroup = TG_PrePhysics;
	DriverAnimationSourceMesh->RegisterComponent();
	DriverAnimationSourceMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	DriverAnimationSourceMesh->SetAnimation(SeatedDriverAnimation);
	DriverAnimationSourceMesh->Play(true);
	if (UAnimSingleNodeInstance* AnimationInstance = DriverAnimationSourceMesh->GetSingleNodeInstance())
	{
		const float PoseTime = FMath::Clamp(SeatedDriverPoseTimeSeconds, 0.0f, SeatedDriverAnimation->GetPlayLength());
		AnimationInstance->SetPosition(PoseTime, false);
		AnimationInstance->SetPlayRate(0.0f);
		AnimationInstance->SetPlaying(false);
	}
	DriverAnimationSourceMesh->TickAnimation(0.0f, false);
	DriverAnimationSourceMesh->RefreshBoneTransforms();

	Character->AddInstanceComponent(DriverPoseMesh);
	DriverPoseMesh->SetupAttachment(Character->GetRootComponent());
	DriverPoseMesh->SetSkinnedAsset(CharacterSkeletalMesh);
	DriverPoseMesh->SetRelativeTransform(CharacterMesh->GetRelativeTransform());
	DriverPoseMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DriverPoseMesh->SetCastShadow(true);
	DriverPoseMesh->SetVisibility(true, true);
	for (int32 MaterialIndex = 0; MaterialIndex < CharacterMesh->GetNumMaterials(); ++MaterialIndex)
	{
		DriverPoseMesh->SetMaterial(MaterialIndex, CharacterMesh->GetMaterial(MaterialIndex));
	}
	DriverPoseMesh->RegisterComponent();
	DriverPoseMesh->CopyPoseFromSkeletalComponent(DriverAnimationSourceMesh);
	DriverPoseMesh->RefreshBoneTransforms();
	CharacterMesh->SetVisibility(false, true);

	if (Character->GetClass()->ImplementsInterface(UCountyVehicleOccupantInterface::StaticClass()))
	{
		if (!CountyGameplayContracts::Occupant::BeginSeatPresentation(Character, DriverAnimationSourceMesh))
		{
			UE_LOG(LogTemp, Error, TEXT("Vehicle seat %s could not retarget the character appearance from its seated animation source."), *GetNameSafe(this));
			DestroyDriverPoseMesh(Character);
			return false;
		}
		DriverPoseMesh->SetVisibility(false, true);
	}
	return true;
}

void UVehicleSeatComponent::DestroyDriverPoseMesh(ACharacter* Character)
{
	if (IsValid(Character) && Character->GetClass()->ImplementsInterface(UCountyVehicleOccupantInterface::StaticClass()))
	{
		CountyGameplayContracts::Occupant::EndSeatPresentation(Character);
	}

	if (IsValid(DriverPoseMesh))
	{
		DriverPoseMesh->DestroyComponent();
		DriverPoseMesh = nullptr;
	}
	if (IsValid(DriverAnimationSourceMesh))
	{
		DriverAnimationSourceMesh->DestroyComponent();
		DriverAnimationSourceMesh = nullptr;
	}

	USkeletalMeshComponent* CharacterMesh = IsValid(Character)
		&& Character->GetClass()->ImplementsInterface(UCountyVehicleOccupantInterface::StaticClass())
		? CountyGameplayContracts::Occupant::GetMesh(Character)
		: nullptr;
	if (CharacterMesh)
	{
		CharacterMesh->VisibilityBasedAnimTickOption = PreviousVisibilityTickOption;
		CharacterMesh->SetVisibility(bRestoreCharacterMeshVisibility, true);
	}
}

FTransform UVehicleSeatComponent::GetResolvedSeatTransform(const ACharacter* Character) const
{
	FTransform ResolvedTransform = CockpitLayout.DriverSeatTransform;
	if (!Character || !DriverPoseMesh || !DriverPoseMesh->DoesSocketExist(PelvisBoneName))
	{
		return ResolvedTransform;
	}

	const FVector PelvisComponentPosition = DriverPoseMesh->GetBoneTransformByName(PelvisBoneName, EBoneSpaces::ComponentSpace).GetLocation();
	const FVector PelvisInCharacterActorSpace = DriverPoseMesh->GetRelativeTransform().TransformPosition(PelvisComponentPosition);
	const FVector PelvisTargetInCockpit = CockpitLayout.DriverSeatTransform.TransformPosition(
		CockpitLayout.PelvisContact + CockpitLayout.CurrentSeatAdjustment);
	ResolvedTransform.SetLocation(PelvisTargetInCockpit
		- ResolvedTransform.TransformVectorNoScale(PelvisInCharacterActorSpace));
	return ResolvedTransform;
}

FCountyVehicleCockpitFitReport UVehicleSeatComponent::EvaluateOccupantFit(const ACharacter* Character) const
{
	if (!IsValid(Character) || !Character->GetClass()->ImplementsInterface(UCountyVehicleOccupantInterface::StaticClass()))
	{
		FCountyVehicleCockpitFitReport Report;
		Report.Findings.Add(FText::FromString(TEXT("Character does not implement the vehicle occupant contract.")));
		return Report;
	}
	return CockpitLayout.EvaluateFit(CountyGameplayContracts::Occupant::GetFitMetrics(Character));
}

FVector UVehicleSeatComponent::VehicleLocalToPoseComponent(const FVector& VehicleLocalPoint, const AActor* Vehicle) const
{
	USceneComponent* CockpitFrame = IsValid(Vehicle)
		&& Vehicle->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass())
		? CountyGameplayContracts::Vehicle::GetCockpitFrame(const_cast<AActor*>(Vehicle))
		: nullptr;
	if (!CockpitFrame || !DriverPoseMesh)
	{
		return FVector::ZeroVector;
	}
	const FVector PointWorld = CockpitFrame->GetComponentTransform().TransformPosition(VehicleLocalPoint);
	return DriverPoseMesh->GetComponentTransform().InverseTransformPosition(PointWorld);
}

bool UVehicleSeatComponent::SolveTwoBoneLimb(
	const FName RootBone,
	const FName JointBone,
	const FName EndBone,
	const FVector& JointTarget,
	const FVector& EffectorTarget,
	const FQuat& EffectorRotation,
	const bool bApplyEffectorRotation)
{
	if (!DriverPoseMesh || !DriverPoseMesh->DoesSocketExist(RootBone) ||
		!DriverPoseMesh->DoesSocketExist(JointBone) || !DriverPoseMesh->DoesSocketExist(EndBone))
	{
		return false;
	}

	FTransform RootTransform = DriverPoseMesh->GetBoneTransformByName(RootBone, EBoneSpaces::ComponentSpace);
	FTransform JointTransform = DriverPoseMesh->GetBoneTransformByName(JointBone, EBoneSpaces::ComponentSpace);
	FTransform EndTransform = DriverPoseMesh->GetBoneTransformByName(EndBone, EBoneSpaces::ComponentSpace);
	const float UpperLength = FVector::Distance(RootTransform.GetLocation(), JointTransform.GetLocation());
	const float LowerLength = FVector::Distance(JointTransform.GetLocation(), EndTransform.GetLocation());
	const float DesiredLength = FVector::Distance(RootTransform.GetLocation(), EffectorTarget);
	if (UpperLength <= KINDA_SMALL_NUMBER || LowerLength <= KINDA_SMALL_NUMBER)
	{
		return false;
	}

	const float MinimumReach = FMath::Abs(UpperLength - LowerLength) + 0.25f;
	const float MaximumReach = UpperLength + LowerLength - 0.25f;
	const bool bReachable = DesiredLength >= MinimumReach && DesiredLength <= MaximumReach;
	if (!bReachable && !WarnedUnreachableTargets.Contains(RootBone))
	{
		WarnedUnreachableTargets.Add(RootBone);
		UE_LOG(LogTemp, Warning,
			TEXT("Vehicle seat %s has an unreachable target for %s: target distance %.1f cm, limb reach %.1f..%.1f cm, root %s, effector %s. No limb stretching is enabled."),
			*GetNameSafe(this), *RootBone.ToString(), DesiredLength, MinimumReach, MaximumReach,
			*RootTransform.GetLocation().ToString(), *EffectorTarget.ToString());
	}

	// Use Unreal's AnimationCore solver so limb lengths, pole vectors and non-stretching behavior match Two Bone IK nodes.
	const FQuat PreJointRot = JointTransform.GetRotation();
	const FQuat PreEndRot = EndTransform.GetRotation();
	AnimationCore::SolveTwoBoneIK(RootTransform, JointTransform, EndTransform, JointTarget, EffectorTarget, false, 1.0, 1.0);
	if (bApplyEffectorRotation)
	{
		EndTransform.SetRotation(EffectorRotation);
	}
	else
	{
		const FQuat DeltaJoint = JointTransform.GetRotation() * PreJointRot.Inverse();
		EndTransform.SetRotation((DeltaJoint * PreEndRot).GetNormalized());
	}
	DriverPoseMesh->SetBoneTransformByName(RootBone, RootTransform, EBoneSpaces::ComponentSpace);
	DriverPoseMesh->SetBoneTransformByName(JointBone, JointTransform, EBoneSpaces::ComponentSpace);
	DriverPoseMesh->SetBoneTransformByName(EndBone, EndTransform, EBoneSpaces::ComponentSpace);
	DriverPoseMesh->RefreshBoneTransforms();
	return bReachable;
}

void UVehicleSeatComponent::DrawSeatPoseDebug(const AActor* Vehicle) const
{
	USceneComponent* CockpitFrame = IsValid(Vehicle)
		&& Vehicle->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass())
		? CountyGameplayContracts::Vehicle::GetCockpitFrame(const_cast<AActor*>(Vehicle))
		: nullptr;
	if (!bDrawSeatPoseDebug || !GetWorld() || !DriverPoseMesh || !CockpitFrame)
	{
		return;
	}

	const FTransform VehicleTransform = CockpitFrame->GetComponentTransform();
	const FVector CabinCenter = (CockpitLayout.CabinMinimum + CockpitLayout.CabinMaximum) * 0.5f;
	const FVector CabinExtent = (CockpitLayout.CabinMaximum - CockpitLayout.CabinMinimum) * 0.5f;
	const FVector CabinCenterWorld = VehicleTransform.TransformPosition(CabinCenter);
	const FVector CabinExtentWorld = CabinExtent * VehicleTransform.GetScale3D().GetAbs();
	DrawDebugBox(GetWorld(), CabinCenterWorld, CabinExtentWorld, VehicleTransform.GetRotation(), FColor(40, 150, 255), false, 0.0f, 0, 1.5f);

	const FVector PelvisAnchorWorld = VehicleTransform.TransformPosition(CockpitLayout.DriverSeatTransform.TransformPosition(
		CockpitLayout.PelvisContact + CockpitLayout.CurrentSeatAdjustment));
	DrawDebugCoordinateSystem(GetWorld(), PelvisAnchorWorld, VehicleTransform.Rotator(), 18.0f, false, 0.0f, 0, 1.5f);
	DrawDebugSphere(GetWorld(), PelvisAnchorWorld, 5.0f, 8, FColor::Yellow, false, 0.0f, 0, 1.5f);

	const FTransform PoseWorld = DriverPoseMesh->GetComponentTransform();
	const TArray<FName> Bones = {PelvisBoneName, LeftLegRootBone, LeftLegJointBone, LeftLegEndBone,
		RightLegRootBone, RightLegJointBone, RightLegEndBone, LeftArmRootBone, LeftArmJointBone,
		LeftArmEndBone, RightArmRootBone, RightArmJointBone, RightArmEndBone};
	for (const FName BoneName : Bones)
	{
		if (DriverPoseMesh->DoesSocketExist(BoneName))
		{
			const FVector BoneWorld = PoseWorld.TransformPosition(
				DriverPoseMesh->GetBoneTransformByName(BoneName, EBoneSpaces::ComponentSpace).GetLocation());
			DrawDebugSphere(GetWorld(), BoneWorld, BoneName == PelvisBoneName ? 4.0f : 2.75f, 6,
				BoneName == PelvisBoneName ? FColor::Yellow : FColor::White, false, 0.0f, 0, 1.0f);
			DrawDebugString(GetWorld(), BoneWorld, BoneName.ToString(), nullptr, FColor::White, 0.0f, false, 0.7f);
		}
	}

	const FVector LeftFootTarget = VehicleTransform.TransformPosition(CockpitLayout.LeftPedalContact.ComponentMax(CockpitLayout.FootwellMinimum).ComponentMin(CockpitLayout.FootwellMaximum));
	const FVector RightFootTarget = VehicleTransform.TransformPosition(CockpitLayout.RightPedalContact.ComponentMax(CockpitLayout.FootwellMinimum).ComponentMin(CockpitLayout.FootwellMaximum));
	const FVector LeftKneeTarget = VehicleTransform.TransformPosition(CockpitLayout.LeftKneePole);
	const FVector RightKneeTarget = VehicleTransform.TransformPosition(CockpitLayout.RightKneePole);
	for (const TPair<FVector, FColor>& Target : {TPair<FVector, FColor>(LeftFootTarget, FColor::Green),
		TPair<FVector, FColor>(RightFootTarget, FColor::Cyan), TPair<FVector, FColor>(LeftKneeTarget, FColor::Orange),
		TPair<FVector, FColor>(RightKneeTarget, FColor::Magenta)})
	{
		DrawDebugSphere(GetWorld(), Target.Key, 5.0f, 8, Target.Value, false, 0.0f, 0, 1.5f);
	}
	DrawDebugLine(GetWorld(), PelvisAnchorWorld, LeftKneeTarget, FColor::Orange, false, 0.0f, 0, 1.0f);
	DrawDebugLine(GetWorld(), PelvisAnchorWorld, RightKneeTarget, FColor::Magenta, false, 0.0f, 0, 1.0f);

	const USceneComponent* SteeringWheel = CountyGameplayContracts::Vehicle::GetSteeringWheelFrame(const_cast<AActor*>(Vehicle));
	if (SteeringWheel)
	{
		const FTransform WheelWorld = SteeringWheel->GetComponentTransform();
		const FVector LeftHandTarget = WheelWorld.TransformPosition(CockpitLayout.LeftHandContact);
		const FVector RightHandTarget = WheelWorld.TransformPosition(CockpitLayout.RightHandContact);
		DrawDebugSphere(GetWorld(), LeftHandTarget, 4.0f, 8, FColor::Blue, false, 0.0f, 0, 1.5f);
		DrawDebugSphere(GetWorld(), RightHandTarget, 4.0f, 8, FColor::Purple, false, 0.0f, 0, 1.5f);
		const FVector LeftHand = PoseWorld.TransformPosition(DriverPoseMesh->GetBoneTransformByName(LeftArmEndBone, EBoneSpaces::ComponentSpace).GetLocation());
		const FVector RightHand = PoseWorld.TransformPosition(DriverPoseMesh->GetBoneTransformByName(RightArmEndBone, EBoneSpaces::ComponentSpace).GetLocation());
		DrawDebugString(GetWorld(), LeftHandTarget, FString::Printf(TEXT("L hand %.1f cm"), FVector::Distance(LeftHand, LeftHandTarget)), nullptr, FColor::Blue, 0.0f);
		DrawDebugString(GetWorld(), RightHandTarget, FString::Printf(TEXT("R hand %.1f cm"), FVector::Distance(RightHand, RightHandTarget)), nullptr, FColor::Purple, 0.0f);
	}
	const FVector LeftFoot = PoseWorld.TransformPosition(DriverPoseMesh->GetBoneTransformByName(LeftLegEndBone, EBoneSpaces::ComponentSpace).GetLocation());
	const FVector RightFoot = PoseWorld.TransformPosition(DriverPoseMesh->GetBoneTransformByName(RightLegEndBone, EBoneSpaces::ComponentSpace).GetLocation());
	DrawDebugString(GetWorld(), LeftFootTarget, FString::Printf(TEXT("L pedal %.1f cm"), FVector::Distance(LeftFoot, LeftFootTarget)), nullptr, FColor::Green, 0.0f);
	DrawDebugString(GetWorld(), RightFootTarget, FString::Printf(TEXT("R pedal %.1f cm"), FVector::Distance(RightFoot, RightFootTarget)), nullptr, FColor::Cyan, 0.0f);
}

void UVehicleSeatComponent::LogDriverPoseDiagnostics(const AActor* Vehicle)
{
	USceneComponent* CockpitFrame = IsValid(Vehicle)
		&& Vehicle->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass())
		? CountyGameplayContracts::Vehicle::GetCockpitFrame(const_cast<AActor*>(Vehicle))
		: nullptr;
	if (!bLogSeatPoseDiagnostics || !DriverPoseMesh || !CockpitFrame)
	{
		return;
	}

	PoseDiagnosticLogAccumulator += GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.0f;
	if (PoseDiagnosticLogAccumulator < 1.0f)
	{
		return;
	}
	PoseDiagnosticLogAccumulator = FMath::Fmod(PoseDiagnosticLogAccumulator, 1.0f);

	const FTransform VehicleInverse = CockpitFrame->GetComponentTransform().Inverse();
	const FTransform PoseWorld = DriverPoseMesh->GetComponentTransform();
	auto BoneInVehicle = [&](const FName BoneName)
	{
		if (!DriverPoseMesh->DoesSocketExist(BoneName))
		{
			return FVector::ZeroVector;
		}
		const FVector BoneWorld = PoseWorld.TransformPosition(
			DriverPoseMesh->GetBoneTransformByName(BoneName, EBoneSpaces::ComponentSpace).GetLocation());
		return VehicleInverse.TransformPosition(BoneWorld);
	};
	auto BoneForwardInVehicle = [&](const FName BoneName)
	{
		if (!DriverPoseMesh->DoesSocketExist(BoneName))
		{
			return FVector::ZeroVector;
		}
		const FTransform BoneComponent = DriverPoseMesh->GetBoneTransformByName(BoneName, EBoneSpaces::ComponentSpace);
		const FVector BoneForwardWorld = PoseWorld.TransformVectorNoScale(BoneComponent.GetRotation().GetForwardVector());
		return VehicleInverse.TransformVectorNoScale(BoneForwardWorld).GetSafeNormal();
	};
	auto SkeletalBoneInVehicle = [&](const USkeletalMeshComponent* SkeletalMesh, const FName BoneName)
	{
		if (!SkeletalMesh || !SkeletalMesh->DoesSocketExist(BoneName))
		{
			return FVector::ZeroVector;
		}
		return VehicleInverse.TransformPosition(SkeletalMesh->GetSocketTransform(BoneName, RTS_World).GetLocation());
	};
	const USkeletalMeshComponent* StandingMesh = IsValid(Occupant) ? Occupant->GetMesh() : nullptr;

	UE_LOG(LogTemp, Display,
		TEXT("VehicleSeatPoseDiagnostics: vehicle=%s pelvis=%s spine=%s head=%s spineBoneAxisX=%s headBoneAxisX=%s standingLeftShoulder=%s standingRightShoulder=%s baseLeftShoulder=%s baseRightShoulder=%s leftShoulder=%s leftElbow=%s leftThigh=%s leftKnee=%s leftFoot=%s rightShoulder=%s rightElbow=%s rightThigh=%s rightKnee=%s rightFoot=%s leftHand=%s rightHand=%s"),
		*GetNameSafe(Vehicle), *BoneInVehicle(PelvisBoneName).ToCompactString(),
		*BoneInVehicle(TEXT("spine_03")).ToCompactString(), *BoneInVehicle(TEXT("head")).ToCompactString(),
		*BoneForwardInVehicle(TEXT("spine_03")).ToCompactString(), *BoneForwardInVehicle(TEXT("head")).ToCompactString(),
		*SkeletalBoneInVehicle(StandingMesh, LeftArmRootBone).ToCompactString(),
		*SkeletalBoneInVehicle(StandingMesh, RightArmRootBone).ToCompactString(),
		*SkeletalBoneInVehicle(DriverAnimationSourceMesh, LeftArmRootBone).ToCompactString(),
		*SkeletalBoneInVehicle(DriverAnimationSourceMesh, RightArmRootBone).ToCompactString(),
		*BoneInVehicle(LeftArmRootBone).ToCompactString(), *BoneInVehicle(LeftArmJointBone).ToCompactString(),
		*BoneInVehicle(LeftLegRootBone).ToCompactString(), *BoneInVehicle(LeftLegJointBone).ToCompactString(),
		*BoneInVehicle(LeftLegEndBone).ToCompactString(), *BoneInVehicle(RightArmRootBone).ToCompactString(),
		*BoneInVehicle(RightArmJointBone).ToCompactString(), *BoneInVehicle(RightLegRootBone).ToCompactString(),
		*BoneInVehicle(RightLegJointBone).ToCompactString(), *BoneInVehicle(RightLegEndBone).ToCompactString(),
		*BoneInVehicle(LeftArmEndBone).ToCompactString(), *BoneInVehicle(RightArmEndBone).ToCompactString());
}

void UVehicleSeatComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsValid(Occupant))
	{
		ACharacter* Character = Occupant;
		Character->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		Character->SetActorEnableCollision(true);
		if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
		{
			Movement->SetMovementMode(MOVE_Walking);
		}
		DestroyDriverPoseMesh(Character);
		Occupant = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void UVehicleSeatComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	UpdateDriverPose();
}

void UVehicleSeatComponent::UpdateDriverPose()
{
	ACharacter* Character = Occupant;
	AActor* Vehicle = GetOwner();
	if (!IsValid(Character) || !IsValid(Vehicle)
		|| !Vehicle->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass())
		|| !IsValid(DriverPoseMesh) || !IsValid(DriverAnimationSourceMesh))
	{
		return;
	}

	DriverPoseMesh->CopyPoseFromSkeletalComponent(DriverAnimationSourceMesh);
	DriverPoseMesh->RefreshBoneTransforms();
	// Keep the character root fixed after TryEnter aligns its pelvis to the seat. Moving the
	// attached actor every frame to follow animated pelvis offsets creates visible jitter.
	USceneComponent* CockpitFrame = CountyGameplayContracts::Vehicle::GetCockpitFrame(Vehicle);
	if (!CockpitFrame)
	{
		return;
	}
	const FTransform VehicleMeshTransform = CockpitFrame->GetComponentTransform();
	const FVector LeftFootTargetVehicleLocal = (CockpitLayout.LeftPedalContact + CockpitLayout.CurrentPedalAdjustment)
		.ComponentMax(CockpitLayout.FootwellMinimum).ComponentMin(CockpitLayout.FootwellMaximum);
	const FVector RightFootTargetVehicleLocal = (CockpitLayout.RightPedalContact + CockpitLayout.CurrentPedalAdjustment)
		.ComponentMax(CockpitLayout.FootwellMinimum).ComponentMin(CockpitLayout.FootwellMaximum);
	const FVector LeftFootTarget = VehicleLocalToPoseComponent(LeftFootTargetVehicleLocal, Vehicle);
	const FVector RightFootTarget = VehicleLocalToPoseComponent(RightFootTargetVehicleLocal, Vehicle);
	const FVector LeftKneeTarget = VehicleLocalToPoseComponent(CockpitLayout.LeftKneePole + CockpitLayout.CurrentPedalAdjustment, Vehicle);
	const FVector RightKneeTarget = VehicleLocalToPoseComponent(CockpitLayout.RightKneePole + CockpitLayout.CurrentPedalAdjustment, Vehicle);
	const FQuat LeftFootRotation = DriverPoseMesh->GetComponentTransform().InverseTransformRotation(
		VehicleMeshTransform.TransformRotation(CockpitLayout.LeftPedalContactRotation.Quaternion()));
	const FQuat RightFootRotation = DriverPoseMesh->GetComponentTransform().InverseTransformRotation(
		VehicleMeshTransform.TransformRotation(CockpitLayout.RightPedalContactRotation.Quaternion()));
	FCountyVehicleSeatPoseTargets RenderedPoseTargets;

	bDriverPoseTargetsReachable = true;
	bDriverPoseTargetsReachable &= SolveTwoBoneLimb(LeftLegRootBone, LeftLegJointBone, LeftLegEndBone,
		LeftKneeTarget, LeftFootTarget, LeftFootRotation);
	bDriverPoseTargetsReachable &= SolveTwoBoneLimb(RightLegRootBone, RightLegJointBone, RightLegEndBone,
		RightKneeTarget, RightFootTarget, RightFootRotation);

	const USceneComponent* SteeringWheel = CountyGameplayContracts::Vehicle::GetSteeringWheelFrame(Vehicle);
	if (SteeringWheel)
	{
		const FTransform WheelWorldTransform = SteeringWheel->GetComponentTransform();
		const FVector LeftHandTarget = DriverPoseMesh->GetComponentTransform().InverseTransformPosition(
			WheelWorldTransform.TransformPosition(CockpitLayout.LeftHandContact));
		const FVector RightHandTarget = DriverPoseMesh->GetComponentTransform().InverseTransformPosition(
			WheelWorldTransform.TransformPosition(CockpitLayout.RightHandContact));
		const FVector SeatAdjustmentInCockpit = CockpitLayout.DriverSeatTransform.TransformVectorNoScale(
			CockpitLayout.CurrentSeatAdjustment);
		const FVector LeftElbowPole = VehicleLocalToPoseComponent(CockpitLayout.LeftElbowPole + SeatAdjustmentInCockpit, Vehicle);
		const FVector RightElbowPole = VehicleLocalToPoseComponent(CockpitLayout.RightElbowPole + SeatAdjustmentInCockpit, Vehicle);
		// Grip orientation belongs to the steering wheel, so the wrists rotate with
		// the same moving local frame as the contact positions instead of keeping the
		// base animation's static hand orientation.
		const FQuat LeftHandRotation = DriverPoseMesh->GetComponentTransform().InverseTransformRotation(
			WheelWorldTransform.TransformRotation(CockpitLayout.LeftHandContactRotation.Quaternion()));
		const FQuat RightHandRotation = DriverPoseMesh->GetComponentTransform().InverseTransformRotation(
			WheelWorldTransform.TransformRotation(CockpitLayout.RightHandContactRotation.Quaternion()));

		if (USkeletalMeshComponent* PresentationMesh = CountyGameplayContracts::Occupant::GetPresentationMesh(Character))
		{
			const FTransform PresentationTransform = PresentationMesh->GetComponentTransform();
			const FTransform CockpitTransform = CockpitFrame->GetComponentTransform();
			RenderedPoseTargets.bEnabled = true;
			RenderedPoseTargets.bOverrideHandRotation = CockpitLayout.bUseHandContactRotations;
			RenderedPoseTargets.LeftHandTarget = PresentationTransform.InverseTransformPosition(
				WheelWorldTransform.TransformPosition(CockpitLayout.LeftHandContact));
			RenderedPoseTargets.RightHandTarget = PresentationTransform.InverseTransformPosition(
				WheelWorldTransform.TransformPosition(CockpitLayout.RightHandContact));
			RenderedPoseTargets.LeftElbowPole = PresentationTransform.InverseTransformPosition(
				CockpitTransform.TransformPosition(CockpitLayout.LeftElbowPole + SeatAdjustmentInCockpit));
			RenderedPoseTargets.RightElbowPole = PresentationTransform.InverseTransformPosition(
				CockpitTransform.TransformPosition(CockpitLayout.RightElbowPole + SeatAdjustmentInCockpit));
			RenderedPoseTargets.LeftHandRotation = PresentationTransform.InverseTransformRotation(
				WheelWorldTransform.TransformRotation(CockpitLayout.LeftHandContactRotation.Quaternion())).Rotator();
			RenderedPoseTargets.RightHandRotation = PresentationTransform.InverseTransformRotation(
				WheelWorldTransform.TransformRotation(CockpitLayout.RightHandContactRotation.Quaternion())).Rotator();
			RenderedPoseTargets.LeftFootTarget = PresentationTransform.InverseTransformPosition(
				CockpitTransform.TransformPosition(LeftFootTargetVehicleLocal));
			RenderedPoseTargets.RightFootTarget = PresentationTransform.InverseTransformPosition(
				CockpitTransform.TransformPosition(RightFootTargetVehicleLocal));
			RenderedPoseTargets.LeftKneePole = PresentationTransform.InverseTransformPosition(
				CockpitTransform.TransformPosition(CockpitLayout.LeftKneePole + CockpitLayout.CurrentPedalAdjustment));
			RenderedPoseTargets.RightKneePole = PresentationTransform.InverseTransformPosition(
				CockpitTransform.TransformPosition(CockpitLayout.RightKneePole + CockpitLayout.CurrentPedalAdjustment));
			RenderedPoseTargets.LeftFootRotation = PresentationTransform.InverseTransformRotation(
				CockpitTransform.TransformRotation(CockpitLayout.LeftPedalContactRotation.Quaternion())).Rotator();
			RenderedPoseTargets.RightFootRotation = PresentationTransform.InverseTransformRotation(
				CockpitTransform.TransformRotation(CockpitLayout.RightPedalContactRotation.Quaternion())).Rotator();
		}
		CountyGameplayContracts::Occupant::SetSeatPoseTargets(Character, RenderedPoseTargets);

		bDriverPoseTargetsReachable &= SolveTwoBoneLimb(LeftArmRootBone, LeftArmJointBone, LeftArmEndBone,
			LeftElbowPole, LeftHandTarget, LeftHandRotation, CockpitLayout.bUseHandContactRotations);
		bDriverPoseTargetsReachable &= SolveTwoBoneLimb(RightArmRootBone, RightArmJointBone, RightArmEndBone,
			RightElbowPole, RightHandTarget, RightHandRotation, CockpitLayout.bUseHandContactRotations);
	}
	DrawSeatPoseDebug(Vehicle);
	LogDriverPoseDiagnostics(Vehicle);
}

bool UVehicleSeatComponent::TryEnter(ACharacter* Character)
{
	AActor* Vehicle = GetOwner();
	if (!IsValid(Vehicle) || !Vehicle->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass())
		|| !IsValid(Character) || IsValid(Occupant)
		|| !Character->GetClass()->ImplementsInterface(UCountyVehicleOccupantInterface::StaticClass()))
	{
		UE_LOG(LogTemp, Warning, TEXT("Vehicle seat %s rejected entry: vehicle, occupant, interface, or free-seat precondition failed."), *GetNameSafe(this));
		return false;
	}
	USceneComponent* CockpitFrame = CountyGameplayContracts::Vehicle::GetCockpitFrame(Vehicle);
	USceneComponent* SteeringWheelFrame = CountyGameplayContracts::Vehicle::GetSteeringWheelFrame(Vehicle);
	if (!CockpitFrame || !SteeringWheelFrame)
	{
		UE_LOG(LogTemp, Warning, TEXT("Vehicle seat %s rejected entry: cockpit frame %s, steering-wheel frame %s."),
			*GetNameSafe(this), *GetNameSafe(CockpitFrame), *GetNameSafe(SteeringWheelFrame));
		return false;
	}
	const FCountyVehicleCockpitFitReport FitReport = EvaluateOccupantFit(Character);
	if (!FitReport.IsCompatible())
	{
		UE_LOG(LogTemp, Warning, TEXT("Vehicle seat %s rejected %s: no cockpit adjustment setting satisfies the driver fit contract."),
			*GetNameSafe(this), *GetNameSafe(Character));
		return false;
	}

	if (FMath::Abs(CountyGameplayContracts::Vehicle::GetForwardSpeedCmPerSecond(Vehicle))
		> CountyGameplayContracts::Vehicle::GetSeatTransitionSpeedCmPerSecond(Vehicle))
	{
		UE_LOG(LogTemp, Warning, TEXT("Vehicle seat %s rejected entry: speed %.1f cm/s exceeds transition limit %.1f cm/s."),
			*GetNameSafe(this), FMath::Abs(CountyGameplayContracts::Vehicle::GetForwardSpeedCmPerSecond(Vehicle)),
			CountyGameplayContracts::Vehicle::GetSeatTransitionSpeedCmPerSecond(Vehicle));
		return false;
	}

	bRestoreFirstPersonView = CountyGameplayContracts::Occupant::IsFirstPersonOnFoot(Character);
	CountyGameplayContracts::Occupant::SetFirstPersonOnFoot(Character, false, false);
	CockpitLayout.CurrentSeatAdjustment = FitReport.RecommendedSeatAdjustment;
	CockpitLayout.CurrentPedalAdjustment = FitReport.RecommendedPedalAdjustment;
	if (!CreateDriverPoseMesh(Character))
	{
		UE_LOG(LogTemp, Warning, TEXT("Vehicle seat %s rejected entry: occupant presentation mesh setup failed."), *GetNameSafe(this));
		CockpitLayout.CurrentSeatAdjustment = FVector::ZeroVector;
		CockpitLayout.CurrentPedalAdjustment = FVector::ZeroVector;
		CountyGameplayContracts::Occupant::SetFirstPersonOnFoot(Character, bRestoreFirstPersonView, false);
		return false;
	}

	Character->GetCharacterMovement()->StopMovementImmediately();
	Character->GetCharacterMovement()->DisableMovement();
	Character->SetActorEnableCollision(false);
	Character->AttachToComponent(CockpitFrame, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	Occupant = Character;
	Character->SetActorRelativeTransform(GetResolvedSeatTransform(Character));
	WarnedUnreachableTargets.Reset();
	SetComponentTickEnabled(true);
	UpdateDriverPose();
	return true;
}

bool UVehicleSeatComponent::TryExit(ACharacter* Character)
{
	AActor* Vehicle = GetOwner();
	if (!IsValid(Vehicle) || !Vehicle->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass())
		|| !IsValid(Character) || Occupant != Character)
	{
		return false;
	}

	if (FMath::Abs(CountyGameplayContracts::Vehicle::GetForwardSpeedCmPerSecond(Vehicle))
		> CountyGameplayContracts::Vehicle::GetSeatTransitionSpeedCmPerSecond(Vehicle))
	{
		return false;
	}

	Character->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Character->SetActorEnableCollision(true);
	Character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);

	const FVector VehicleLocation = Vehicle->GetActorLocation();
	USceneComponent* CockpitFrame = CountyGameplayContracts::Vehicle::GetCockpitFrame(Vehicle);
	const FTransform CockpitTransform = CockpitFrame ? CockpitFrame->GetComponentTransform() : Vehicle->GetActorTransform();
	const FCountyVehicleCockpitLayout Layout = CountyGameplayContracts::Vehicle::GetCockpitLayout(Vehicle);
	const float CapsuleRadius = Character->GetCapsuleComponent()->GetScaledCapsuleRadius();
	const float CapsuleHalfHeight = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

	FCollisionQueryParams ExitQueryParams(SCENE_QUERY_STAT(VehicleSeatExitClearance), false);
	ExitQueryParams.AddIgnoredActor(Character);
	ExitQueryParams.AddIgnoredActor(Vehicle);

	auto TryPlaceAt = [&](const FVector& CandidateLocation, const FRotator& CandidateRotation)
	{
		FVector ExitLocation = CandidateLocation;
		const FCollisionShape ExitCapsule = FCollisionShape::MakeCapsule(CapsuleRadius, CapsuleHalfHeight);
		const FVector SweepStart = ExitLocation + FVector::UpVector * (CapsuleHalfHeight + 600.0f);
		const FVector SweepEnd = ExitLocation - FVector::UpVector * 1200.0f;
		FHitResult GroundHit;
		if (GetWorld()->SweepSingleByChannel(
			GroundHit, SweepStart, SweepEnd, CandidateRotation.Quaternion(), ECC_Pawn, ExitCapsule, ExitQueryParams) &&
			GroundHit.ImpactNormal.Z >= 0.45f)
		{
			// Sweeping the full capsule gives a valid upright placement on uneven
			// ground; a center-point ray can put the capsule through a slope.
			ExitLocation = GroundHit.Location;
		}
		else
		{
			ExitLocation.Z = VehicleLocation.Z + CapsuleHalfHeight;
		}

		if (GetWorld()->OverlapBlockingTestByChannel(
			ExitLocation, CandidateRotation.Quaternion(), ECC_Pawn, ExitCapsule, ExitQueryParams))
		{
			return false;
		}

		if (!Character->SetActorLocation(ExitLocation, false, nullptr, ETeleportType::TeleportPhysics))
		{
			return false;
		}

		Character->SetActorRotation(CandidateRotation);
		Character->GetCharacterMovement()->StopMovementImmediately();
		Character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		DestroyDriverPoseMesh(Character);
		CountyGameplayContracts::Occupant::SetFirstPersonOnFoot(Character, bRestoreFirstPersonView, false);
		CockpitLayout.CurrentSeatAdjustment = FVector::ZeroVector;
		CockpitLayout.CurrentPedalAdjustment = FVector::ZeroVector;
		Occupant = nullptr;
		SetComponentTickEnabled(false);
		return true;
	};

	// Vehicle-specific door anchors are the primary contract. The previous full
	// component-bounds calculation could include oversized imported collision and
	// fling the character many metres away from the vehicle.
	for (const FTransform& ExitTransform : Layout.DriverExitTransforms)
	{
		const FVector ExitLocation = CockpitTransform.TransformPosition(ExitTransform.GetLocation());
		const FVector ExitForward = CockpitTransform.TransformVectorNoScale(ExitTransform.GetRotation().GetForwardVector());
		const FRotator ExitRotation(0.0f, ExitForward.Rotation().Yaw, 0.0f);
		if (TryPlaceAt(ExitLocation, ExitRotation))
		{
			return true;
		}
	}

	// Generic fallback for older vehicles without authored door anchors. Bound the
	// search radius; large or unusual bodies must provide valid anchors above.
	const FVector Forward = Vehicle->GetActorForwardVector().GetSafeNormal2D();
	const FVector Right = Vehicle->GetActorRightVector().GetSafeNormal2D();
	const TArray<FVector> ExitDirections = {
		Right, -Right, Forward, -Forward,
		(Forward + Right).GetSafeNormal2D(), (Forward - Right).GetSafeNormal2D(),
		(-Forward + Right).GetSafeNormal2D(), (-Forward - Right).GetSafeNormal2D()};
	const TArray<float> DistanceOffsets = {0.0f, 140.0f, 300.0f};
	const FBox VehicleBounds = Vehicle->GetComponentsBoundingBox(true);
	const FVector BoundsCenterOffset = VehicleBounds.GetCenter() - VehicleLocation;
	const FVector BoundsExtent = VehicleBounds.GetExtent();
	for (const float DistanceOffset : DistanceOffsets)
	{
		for (const FVector& Direction : ExitDirections)
		{
			const float ProjectedVehicleExtent = FMath::Abs(Direction.X) * BoundsExtent.X
				+ FMath::Abs(Direction.Y) * BoundsExtent.Y;
			const float ProjectedCenterOffset = FVector::DotProduct(BoundsCenterOffset, Direction);
			const float DistanceToClearVehicle = ProjectedCenterOffset + ProjectedVehicleExtent + CapsuleRadius + 35.0f;
			const float ExitDistance = FMath::Clamp(
				FMath::Max(ExitSideDistance, DistanceToClearVehicle) + DistanceOffset,
				ExitSideDistance,
				600.0f);
			const FVector ExitLocation = VehicleLocation + Direction * ExitDistance;
			const FRotator ExitRotation(0.0f, Direction.Rotation().Yaw, 0.0f);
			if (TryPlaceAt(ExitLocation, ExitRotation))
			{
				return true;
			}
		}
	}

	Character->GetCharacterMovement()->DisableMovement();
	Character->SetActorEnableCollision(false);
	if (CockpitFrame)
	{
		Character->AttachToComponent(CockpitFrame, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	}
	Character->SetActorRelativeTransform(GetResolvedSeatTransform(Character));
	return false;
}
