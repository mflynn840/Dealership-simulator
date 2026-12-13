// Copyright Epic Games, Inc. All Rights Reserved.

#include "Character/CountyCharacterRetargetAnimInstance.h"

#include "Animation/AnimInstanceProxy.h"
#include "Engine/SkeletalMesh.h"
#include "Retargeter/IKRetargeter.h"
#include "Components/SkeletalMeshComponent.h"

namespace
{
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

	private:
		FAnimNode_RetargetPoseFromMesh* Node = nullptr;
	};
}

void UCountyCharacterRetargetAnimInstance::ConfigureRetargetSource(
	USkeletalMeshComponent* SourceMesh,
	UIKRetargeter* Retargeter)
{
	GetProxyOnGameThread<FCountyCharacterRetargetAnimInstanceProxy>().Configure(SourceMesh, Retargeter);
}

FAnimInstanceProxy* UCountyCharacterRetargetAnimInstance::CreateAnimInstanceProxy()
{
	return new FCountyCharacterRetargetAnimInstanceProxy(this, &RetargetPoseNode);
}

