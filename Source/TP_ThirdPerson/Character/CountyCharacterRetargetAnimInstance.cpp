// Copyright Epic Games, Inc. All Rights Reserved.

#include "Character/CountyCharacterRetargetAnimInstance.h"

#include "Animation/AnimInstanceProxy.h"
#include "BonePose.h"
#include "Engine/SkeletalMesh.h"
#include "Retargeter/IKRetargeter.h"
#include "Components/SkeletalMeshComponent.h"
#include "TwoBoneIK.h"

namespace
{
	bool SolvePoseLimb(FPoseContext& Output, const FName RootName, const FName JointName, const FName EndName,
		const FVector& JointTarget, const FVector& EffectorTarget, const FRotator& EffectorRotation,
		const bool bApplyEffectorRotation = true)
	{
		const FBoneContainer& BoneContainer = Output.Pose.GetBoneContainer();
		const FReferenceSkeleton& ReferenceSkeleton = BoneContainer.GetReferenceSkeleton();
		auto FindCompactBone = [&BoneContainer, &ReferenceSkeleton](const FName BoneName)
		{
			const int32 MeshBoneIndex = ReferenceSkeleton.FindBoneIndex(BoneName);
			return MeshBoneIndex != INDEX_NONE
				? BoneContainer.MakeCompactPoseIndex(FMeshPoseBoneIndex(MeshBoneIndex))
				: FCompactPoseBoneIndex(INDEX_NONE);
		};
		const FCompactPoseBoneIndex RootIndex = FindCompactBone(RootName);
		const FCompactPoseBoneIndex JointIndex = FindCompactBone(JointName);
		const FCompactPoseBoneIndex EndIndex = FindCompactBone(EndName);
		if (!RootIndex.IsValid() || !JointIndex.IsValid() || !EndIndex.IsValid())
		{
			return false;
		}

		FCSPose<FCompactPose> ComponentPose;
		ComponentPose.InitPose(Output.Pose);
		FTransform RootTransform = ComponentPose.GetComponentSpaceTransform(RootIndex);
		FTransform JointTransform = ComponentPose.GetComponentSpaceTransform(JointIndex);
		FTransform EndTransform = ComponentPose.GetComponentSpaceTransform(EndIndex);
		const float UpperLength = FVector::Distance(RootTransform.GetLocation(), JointTransform.GetLocation());
		const float LowerLength = FVector::Distance(JointTransform.GetLocation(), EndTransform.GetLocation());
		if (UpperLength <= KINDA_SMALL_NUMBER || LowerLength <= KINDA_SMALL_NUMBER)
		{
			return false;
		}

		const float Reach = FVector::Distance(RootTransform.GetLocation(), EffectorTarget);
		if (Reach < FMath::Abs(UpperLength - LowerLength) + 0.25f || Reach > UpperLength + LowerLength - 0.25f)
		{
			return false;
		}

		const FQuat PreJointRot = JointTransform.GetRotation();
		const FQuat PreEndRot = EndTransform.GetRotation();
		AnimationCore::SolveTwoBoneIK(RootTransform, JointTransform, EndTransform,
			JointTarget, EffectorTarget, false, 1.0, 1.0);
		if (bApplyEffectorRotation)
		{
			EndTransform.SetRotation(EffectorRotation.Quaternion());
		}
		else
		{
			// Keep wrist/hand naturally aligned with the solved forearm delta so hands never twist backwards.
			const FQuat DeltaJoint = JointTransform.GetRotation() * PreJointRot.Inverse();
			EndTransform.SetRotation((DeltaJoint * PreEndRot).GetNormalized());
		}
		const TArray<FBoneTransform, TInlineAllocator<3>> BoneTransforms = {
			FBoneTransform(RootIndex, RootTransform),
			FBoneTransform(JointIndex, JointTransform),
			FBoneTransform(EndIndex, EndTransform)};
		ComponentPose.SafeSetCSBoneTransforms(BoneTransforms);
		FCSPose<FCompactPose>::ConvertComponentPosesToLocalPosesSafe(ComponentPose, Output.Pose);
		return true;
	}

	class FCountyCharacterRetargetAnimInstanceProxy final : public FAnimInstanceProxy
	{
	public:
		FCountyCharacterRetargetAnimInstanceProxy(UAnimInstance* InAnimInstance, FAnimNode_RetargetPoseFromMesh* InNode)
			: FAnimInstanceProxy(InAnimInstance), Node(InNode)
		{
		}

		virtual void Initialize(UAnimInstance* InAnimInstance) override
		{
			FAnimInstanceProxy::Initialize(InAnimInstance);
			if (Node)
			{
				Node->Initialize_AnyThread(FAnimationInitializeContext(this));
			}
		}

		virtual void CacheBones() override
		{
			if (bBoneCachesInvalidated && Node)
			{
				Node->CacheBones_AnyThread(FAnimationCacheBonesContext(this));
				bBoneCachesInvalidated = false;
			}
		}

		virtual bool Evaluate(FPoseContext& Output) override
		{
			if (!Node)
			{
				return false;
			}
			Node->Evaluate_AnyThread(Output);
			if (SeatPoseTargets.bEnabled)
			{
				SolvePoseLimb(Output, TEXT("thigh_l"), TEXT("calf_l"), TEXT("foot_l"),
					SeatPoseTargets.LeftKneePole, SeatPoseTargets.LeftFootTarget, SeatPoseTargets.LeftFootRotation);
				SolvePoseLimb(Output, TEXT("thigh_r"), TEXT("calf_r"), TEXT("foot_r"),
					SeatPoseTargets.RightKneePole, SeatPoseTargets.RightFootTarget, SeatPoseTargets.RightFootRotation);
				SolvePoseLimb(Output, TEXT("upperarm_l"), TEXT("lowerarm_l"), TEXT("hand_l"),
					SeatPoseTargets.LeftElbowPole, SeatPoseTargets.LeftHandTarget, SeatPoseTargets.LeftHandRotation,
					SeatPoseTargets.bOverrideHandRotation);
				SolvePoseLimb(Output, TEXT("upperarm_r"), TEXT("lowerarm_r"), TEXT("hand_r"),
					SeatPoseTargets.RightElbowPole, SeatPoseTargets.RightHandTarget, SeatPoseTargets.RightHandRotation,
					SeatPoseTargets.bOverrideHandRotation);
				// The temporary retargeted driving clip tips the head upward even while
				// the torso stays upright. Keep the seated gaze neutral by removing only
				// that head-to-neck kink; the unseated animation remains untouched.
				LevelSeatedHead(Output);
			}
			else if (WeaponPoseTargets.bEnabled)
			{
				if (WeaponPoseTargets.bUseSupportHand)
				{
					SolvePoseLimb(Output, TEXT("upperarm_l"), TEXT("lowerarm_l"), TEXT("hand_l"),
						WeaponPoseTargets.LeftElbowPole, WeaponPoseTargets.LeftHandTarget,
						WeaponPoseTargets.LeftHandRotation, WeaponPoseTargets.bOverrideLeftHandRotation);
				}
				SolvePoseLimb(Output, TEXT("upperarm_r"), TEXT("lowerarm_r"), TEXT("hand_r"),
					WeaponPoseTargets.RightElbowPole, WeaponPoseTargets.RightHandTarget,
						WeaponPoseTargets.RightHandRotation, WeaponPoseTargets.bOverrideRightHandRotation);
			}
			else if (PhonePoseTargets.bEnabled)
			{
				SolvePoseLimb(Output, TEXT("upperarm_r"), TEXT("lowerarm_r"), TEXT("hand_r"),
					PhonePoseTargets.RightElbowPole, PhonePoseTargets.RightHandTarget, PhonePoseTargets.RightHandRotation, false);
			}
			return true;
		}

		virtual FAnimNode_Base* GetCustomRootNode() override
		{
			return Node;
		}

		virtual void GetCustomNodes(TArray<FAnimNode_Base*>& OutNodes) override
		{
			if (Node)
			{
				OutNodes.Add(Node);
			}
		}

		virtual void UpdateAnimationNode(const FAnimationUpdateContext& Context) override
		{
			if (Node)
			{
				Node->Update_AnyThread(Context);
			}
		}

		void Configure(USkeletalMeshComponent* SourceMesh, UIKRetargeter* Retargeter)
		{
			if (!Node)
			{
				return;
			}
			Node->RetargetFrom = ERetargetSourceMode::CustomSkeletalMeshComponent;
			Node->SourceMeshComponent = SourceMesh;
			Node->IKRetargeterAsset = Retargeter;
			if (FIKRetargetProcessor* Processor = Node->GetRetargetProcessor())
			{
				Processor->SetNeedsInitialized();
			}
		}

		void SetSeatPoseTargets(const FCountyVehicleSeatPoseTargets& Targets)
		{
			SeatPoseTargets = Targets;
		}

		void SetWeaponPoseTargets(const FCountyWeaponPoseTargets& Targets)
		{
			WeaponPoseTargets = Targets;
		}

		void SetPhonePoseTargets(const FCountyWeaponPoseTargets& Targets)
		{
			PhonePoseTargets = Targets;
		}

	private:
		static void LevelSeatedHead(FPoseContext& Output)
		{
			const FBoneContainer& BoneContainer = Output.Pose.GetBoneContainer();
			const FReferenceSkeleton& ReferenceSkeleton = BoneContainer.GetReferenceSkeleton();
			const int32 NeckMeshIndex = ReferenceSkeleton.FindBoneIndex(TEXT("neck_01"));
			const int32 HeadMeshIndex = ReferenceSkeleton.FindBoneIndex(TEXT("head"));
			if (NeckMeshIndex == INDEX_NONE || HeadMeshIndex == INDEX_NONE)
			{
				return;
			}
			const FCompactPoseBoneIndex NeckIndex = BoneContainer.MakeCompactPoseIndex(FMeshPoseBoneIndex(NeckMeshIndex));
			const FCompactPoseBoneIndex HeadIndex = BoneContainer.MakeCompactPoseIndex(FMeshPoseBoneIndex(HeadMeshIndex));
			if (!NeckIndex.IsValid() || !HeadIndex.IsValid())
			{
				return;
			}

			FCSPose<FCompactPose> ComponentPose;
			ComponentPose.InitPose(Output.Pose);
			FTransform HeadTransform = ComponentPose.GetComponentSpaceTransform(HeadIndex);
			HeadTransform.SetRotation(ComponentPose.GetComponentSpaceTransform(NeckIndex).GetRotation());
			const TArray<FBoneTransform, TInlineAllocator<1>> BoneTransforms = {
				FBoneTransform(HeadIndex, HeadTransform)};
			ComponentPose.SafeSetCSBoneTransforms(BoneTransforms);
			FCSPose<FCompactPose>::ConvertComponentPosesToLocalPosesSafe(ComponentPose, Output.Pose);
		}

		FAnimNode_RetargetPoseFromMesh* Node = nullptr;
		FCountyVehicleSeatPoseTargets SeatPoseTargets;
		FCountyWeaponPoseTargets WeaponPoseTargets;
		FCountyWeaponPoseTargets PhonePoseTargets;
	};
}

void UCountyCharacterRetargetAnimInstance::ConfigureRetargetSource(
	USkeletalMeshComponent* SourceMesh,
	UIKRetargeter* Retargeter)
{
	GetProxyOnGameThread<FCountyCharacterRetargetAnimInstanceProxy>().Configure(SourceMesh, Retargeter);
}

void UCountyCharacterRetargetAnimInstance::SetVehicleSeatPoseTargets(const FCountyVehicleSeatPoseTargets& Targets)
{
	GetProxyOnGameThread<FCountyCharacterRetargetAnimInstanceProxy>().SetSeatPoseTargets(Targets);
}

void UCountyCharacterRetargetAnimInstance::SetWeaponPoseTargets(const FCountyWeaponPoseTargets& Targets)
{
	GetProxyOnGameThread<FCountyCharacterRetargetAnimInstanceProxy>().SetWeaponPoseTargets(Targets);
}

void UCountyCharacterRetargetAnimInstance::SetPhonePoseTargets(const FCountyWeaponPoseTargets& Targets)
{
	GetProxyOnGameThread<FCountyCharacterRetargetAnimInstanceProxy>().SetPhonePoseTargets(Targets);
}

FAnimInstanceProxy* UCountyCharacterRetargetAnimInstance::CreateAnimInstanceProxy()
{
	return new FCountyCharacterRetargetAnimInstanceProxy(this, &RetargetPoseNode);
}

