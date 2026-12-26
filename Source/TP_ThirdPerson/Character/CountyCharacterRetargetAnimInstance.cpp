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
	void StabilizeHandsAndFingers(FPoseContext& Output, const bool bNormalizeScale, const float HandScale)
	{
		const FBoneContainer& BoneContainer = Output.Pose.GetBoneContainer();
		const FReferenceSkeleton& RefSkeleton = BoneContainer.GetReferenceSkeleton();
		static const FName FingerNames[] = {
			TEXT("thumb_01_l"), TEXT("thumb_02_l"), TEXT("thumb_03_l"),
			TEXT("index_01_l"), TEXT("index_02_l"), TEXT("index_03_l"),
			TEXT("middle_01_l"), TEXT("middle_02_l"), TEXT("middle_03_l"),
			TEXT("ring_01_l"), TEXT("ring_02_l"), TEXT("ring_03_l"),
			TEXT("pinky_01_l"), TEXT("pinky_02_l"), TEXT("pinky_03_l"),
			TEXT("thumb_01_r"), TEXT("thumb_02_r"), TEXT("thumb_03_r"),
			TEXT("index_01_r"), TEXT("index_02_r"), TEXT("index_03_r"),
			TEXT("middle_01_r"), TEXT("middle_02_r"), TEXT("middle_03_r"),
			TEXT("ring_01_r"), TEXT("ring_02_r"), TEXT("ring_03_r"),
			TEXT("pinky_01_r"), TEXT("pinky_02_r"), TEXT("pinky_03_r"),
		};
		const TArray<FTransform>& RefPoses = RefSkeleton.GetRefBonePose();
		for (const FName BoneName : FingerNames)
		{
			const int32 MeshIdx = RefSkeleton.FindBoneIndex(BoneName);
			if (MeshIdx == INDEX_NONE || !RefPoses.IsValidIndex(MeshIdx))
			{
				continue;
			}
			const FCompactPoseBoneIndex CompactIdx = BoneContainer.MakeCompactPoseIndex(FMeshPoseBoneIndex(MeshIdx));
			if (CompactIdx.IsValid())
			{
				// Replace twisted IKRetargeter finger rotations with the clean anatomical MakeHuman rest pose.
				Output.Pose[CompactIdx].SetRotation(RefPoses[MeshIdx].GetRotation());
			}
		}
		if (bNormalizeScale && !FMath::IsNearlyEqual(HandScale, 1.0f, 0.005f))
		{
			for (const FName HandName : {FName(TEXT("hand_l")), FName(TEXT("hand_r"))})
			{
				const int32 MeshIdx = RefSkeleton.FindBoneIndex(HandName);
				if (MeshIdx == INDEX_NONE) continue;
				const FCompactPoseBoneIndex CompactIdx = BoneContainer.MakeCompactPoseIndex(FMeshPoseBoneIndex(MeshIdx));
				if (CompactIdx.IsValid())
				{
					Output.Pose[CompactIdx].SetScale3D(FVector(HandScale));
				}
			}
		}
	}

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

		const float MinReach = FMath::Abs(UpperLength - LowerLength) + 1.0f;
		const float MaxReach = (UpperLength + LowerLength) * 0.96f;
		if (MinReach >= MaxReach)
		{
			return false;
		}
		FVector ClampedTarget = EffectorTarget;
		const FVector ToTarget = EffectorTarget - RootTransform.GetLocation();
		const float Reach = ToTarget.Size();
		if (Reach > KINDA_SMALL_NUMBER && (Reach < MinReach || Reach > MaxReach))
		{
			const float ClampedReach = FMath::Clamp(Reach, MinReach, MaxReach);
			ClampedTarget = RootTransform.GetLocation() + (ToTarget / Reach) * ClampedReach;
		}
		else if (Reach <= KINDA_SMALL_NUMBER)
		{
			return false;
		}

		const FQuat PreJointRot = JointTransform.GetRotation();
		const FQuat PreEndRot = EndTransform.GetRotation();
		AnimationCore::SolveTwoBoneIK(RootTransform, JointTransform, EndTransform,
			JointTarget, ClampedTarget, false, 1.0, 1.0);
		if (bApplyEffectorRotation)
		{
			EndTransform.SetRotation(EffectorRotation.Quaternion().GetNormalized());
		}
		else
		{
			// Keep wrist/hand naturally aligned with the solved forearm delta so hands never twist backwards.
			const FQuat DeltaJoint = (JointTransform.GetRotation() * PreJointRot.Inverse()).GetNormalized();
			if (!DeltaJoint.ContainsNaN())
			{
				EndTransform.SetRotation((DeltaJoint * PreEndRot).GetNormalized());
			}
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
			else if (MeleePoseTargets.bEnabled)
			{
				if (MeleePoseTargets.bUseSupportHand)
				{
					SolvePoseLimb(Output, TEXT("upperarm_l"), TEXT("lowerarm_l"), TEXT("hand_l"),
						MeleePoseTargets.LeftElbowPole, MeleePoseTargets.LeftHandTarget,
						MeleePoseTargets.LeftHandRotation, MeleePoseTargets.bOverrideLeftHandRotation);
				}
				SolvePoseLimb(Output, TEXT("upperarm_r"), TEXT("lowerarm_r"), TEXT("hand_r"),
					MeleePoseTargets.RightElbowPole, MeleePoseTargets.RightHandTarget,
					MeleePoseTargets.RightHandRotation, MeleePoseTargets.bOverrideRightHandRotation);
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
			// Always stabilize retargeted fingers & compensate oversized male/tall hand morphs!
			StabilizeHandsAndFingers(Output, bNormalizeHandScale, NormalizedHandScale);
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

		void SetMeleePoseTargets(const FCountyWeaponPoseTargets& Targets)
		{
			MeleePoseTargets = Targets;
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
		FCountyWeaponPoseTargets MeleePoseTargets;
		FCountyWeaponPoseTargets PhonePoseTargets;
		bool bNormalizeHandScale = true;
		float NormalizedHandScale = 0.88f;
	public:
		void ApplyHandNormalization(const bool bNorm, const float Scale) { bNormalizeHandScale = bNorm; NormalizedHandScale = Scale; }
	private:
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

void UCountyCharacterRetargetAnimInstance::SetMeleePoseTargets(const FCountyWeaponPoseTargets& Targets)
{
	GetProxyOnGameThread<FCountyCharacterRetargetAnimInstanceProxy>().SetMeleePoseTargets(Targets);
}

void UCountyCharacterRetargetAnimInstance::SetPhonePoseTargets(const FCountyWeaponPoseTargets& Targets)
{
	GetProxyOnGameThread<FCountyCharacterRetargetAnimInstanceProxy>().SetPhonePoseTargets(Targets);
}

FAnimInstanceProxy* UCountyCharacterRetargetAnimInstance::CreateAnimInstanceProxy()
{
	return new FCountyCharacterRetargetAnimInstanceProxy(this, &RetargetPoseNode);
}


void UCountyCharacterRetargetAnimInstance::SetHandNormalization(const bool bMale, const float Height01)
{
	// Blender measurement of SK_CountyHumanBase.glb:
	//   gender_male expands hand span +11% (0.1684 -> 0.1875),
	//   height_tall expands hand span +40% (0.1684 -> 0.2331).
	// Normalize cleanly so hands stay natural human proportions for all presets.
	const float ClampedH = FMath::Clamp(Height01, 0.0f, 1.0f);
	const float GenderComp = bMale ? 0.88f : 0.96f;
	const float TallComp = FMath::Lerp(1.0f, 0.82f, FMath::Max(0.0f, (ClampedH - 0.5f) * 2.0f));
	const float Scale = FMath::Clamp(GenderComp * TallComp, 0.74f, 1.0f);
	FCountyCharacterRetargetAnimInstanceProxy& Proxy = GetProxyOnGameThread<FCountyCharacterRetargetAnimInstanceProxy>();
	Proxy.ApplyHandNormalization(true, Scale);
}
