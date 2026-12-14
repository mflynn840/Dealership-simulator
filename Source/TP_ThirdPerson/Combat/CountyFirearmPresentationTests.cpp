// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "Combat/CountyFirearm.h"

#include "Character/CountyCharacterAppearanceComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Editor.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "TP_ThirdPersonCharacter.h"

namespace
{
	bool IsHandTargetComfortablyReachable(
		USkeletalMeshComponent* Mesh,
		const FName UpperArmBone,
		const FName LowerArmBone,
		const FName HandBone,
		const FVector& TargetWorld)
	{
		if (!Mesh || Mesh->GetBoneIndex(UpperArmBone) == INDEX_NONE
			|| Mesh->GetBoneIndex(LowerArmBone) == INDEX_NONE || Mesh->GetBoneIndex(HandBone) == INDEX_NONE)
		{
			return false;
		}

		const FVector Shoulder = Mesh->GetSocketLocation(UpperArmBone);
		const FVector Elbow = Mesh->GetSocketLocation(LowerArmBone);
		const FVector Wrist = Mesh->GetSocketLocation(HandBone);
		const float UpperLength = FVector::Distance(Shoulder, Elbow);
		const float LowerLength = FVector::Distance(Elbow, Wrist);
		const float Reach = FVector::Distance(Shoulder, TargetWorld);
		return UpperLength > KINDA_SMALL_NUMBER && LowerLength > KINDA_SMALL_NUMBER
			&& Reach >= FMath::Abs(UpperLength - LowerLength) + 0.25f
			&& Reach <= (UpperLength + LowerLength) * 0.91f;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyFirearmFirstPersonPresentationTest,
	"EnterpriseCounty.Combat.Firearm.FirstPersonViewmodelFollowsCameraAndRestoresThirdPerson",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyFirearmFirstPersonPresentationTest::RunTest(const FString& Parameters)
{
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!TestNotNull(TEXT("The editor test world is available"), World))
	{
		return false;
	}

	UClass* CharacterClass = LoadClass<ATP_ThirdPersonCharacter>(nullptr,
		TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C"));
	UCountyFirearmDefinition* Definition = LoadObject<UCountyFirearmDefinition>(nullptr,
		TEXT("/Game/County/Combat/Weapons/DA_TrainingRifle.DA_TrainingRifle"));
	if (!TestNotNull(TEXT("The County player Blueprint is available"), CharacterClass)
		|| !TestNotNull(TEXT("The standard rifle definition is available"), Definition))
	{
		return false;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.ObjectFlags |= RF_Transient;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ATP_ThirdPersonCharacter* Character = World->SpawnActor<ATP_ThirdPersonCharacter>(
		CharacterClass, FVector(0.0f, 0.0f, 52000.0f), FRotator::ZeroRotator, SpawnParameters);
	if (!TestNotNull(TEXT("The County player spawns"), Character))
	{
		return false;
	}
	Character->DispatchBeginPlay();
	UCountyCharacterAppearanceComponent* Appearance = Character->GetAppearanceComponent();
	if (!TestNotNull(TEXT("The character appearance owner exists"), Appearance)
		|| !TestTrue(TEXT("The retargeted body presentation initializes"), Appearance->ApplyPresetIndices(0, 0, 0, false)))
	{
		Character->Destroy();
		return false;
	}

	ACountyFirearm* Weapon = World->SpawnActor<ACountyFirearm>(
		ACountyFirearm::StaticClass(), FVector(0.0f, 0.0f, 52000.0f), FRotator::ZeroRotator, SpawnParameters);
	if (!TestNotNull(TEXT("The test firearm spawns"), Weapon))
	{
		Character->Destroy();
		return false;
	}
	Weapon->SetDefinition(Definition);
	Weapon->SetEquipped(Character, true);

	Character->SetFootCameraMode(true, false);
	TestTrue(TEXT("First person keeps the retargeted arms visible to the local player"),
		Appearance->GetPresentationMesh()->IsVisible()
		&& !Appearance->GetPresentationMesh()->bHiddenInGame
		&& !Appearance->GetPresentationMesh()->bOnlyOwnerSee
		&& !Appearance->GetPresentationMesh()->bOwnerNoSee);
	Weapon->UpdateAimingPresentation(Character, false, true);
	UStaticMeshComponent* Viewmodel = Weapon->GetFirstPersonViewmodel();
	TestNotNull(TEXT("First person creates a separate local weapon mesh"), Viewmodel);
	TestTrue(TEXT("The camera-space weapon mesh attaches to the active first-person camera"),
		Viewmodel && Viewmodel->GetAttachParent() == Character->GetFirstPersonCamera());
	TestTrue(TEXT("The replicated weapon actor remains attached to the retargeted character mesh"),
		Weapon->GetRootComponent()->GetAttachParent() == Appearance->GetPresentationMesh());
	if (Viewmodel)
	{
		const FVector ActualGrip = Viewmodel->GetComponentTransform().TransformPosition(
			Definition->RightHandGripTransform.GetLocation());
		TestTrue(TEXT("The first-person right-hand contact stays inside a comfortable arm bend"),
			IsHandTargetComfortablyReachable(Appearance->GetPresentationMesh(), TEXT("upperarm_r"),
				TEXT("lowerarm_r"), TEXT("hand_r"), ActualGrip));
		if (Definition->bUseSupportHand)
		{
			const FVector LeftGrip = Viewmodel->GetComponentTransform().TransformPosition(
				Definition->LeftHandGripTransform.GetLocation());
			TestTrue(TEXT("The first-person support-hand contact also stays inside a comfortable arm bend"),
				IsHandTargetComfortablyReachable(Appearance->GetPresentationMesh(), TEXT("upperarm_l"),
					TEXT("lowerarm_l"), TEXT("hand_l"), LeftGrip));
		}
	}

	Weapon->UpdateAimingPresentation(Character, true, true);
	Viewmodel = Weapon->GetFirstPersonViewmodel();
	if (Viewmodel)
	{
		const FVector ActualSight = Viewmodel->GetComponentTransform().TransformPosition(
			Definition->SightAlignmentTransform.GetLocation());
		const FVector ActualSightInCamera = Character->GetFirstPersonCamera()->GetComponentTransform().InverseTransformPosition(ActualSight);
		TestTrue(TEXT("The aimed sight stays on the camera reticle line"),
			FMath::Abs(ActualSightInCamera.Y) < 0.5f && FMath::Abs(ActualSightInCamera.Z) < 0.5f
				&& ActualSightInCamera.X > 0.5f && ActualSightInCamera.X <= 150.0f);
		const FVector RightGrip = Viewmodel->GetComponentTransform().TransformPosition(
			Definition->RightHandGripTransform.GetLocation());
		TestTrue(TEXT("The aimed right hand stays within a comfortable arm bend"),
			IsHandTargetComfortablyReachable(Appearance->GetPresentationMesh(), TEXT("upperarm_r"),
				TEXT("lowerarm_r"), TEXT("hand_r"), RightGrip));
		if (Definition->bUseSupportHand)
		{
			const FVector LeftGrip = Viewmodel->GetComponentTransform().TransformPosition(
				Definition->LeftHandGripTransform.GetLocation());
			TestTrue(TEXT("The aimed support hand stays within a comfortable arm bend"),
				IsHandTargetComfortablyReachable(Appearance->GetPresentationMesh(), TEXT("upperarm_l"),
					TEXT("lowerarm_l"), TEXT("hand_l"), LeftGrip));
		}
	}

	Character->SetFootCameraMode(false, false);
	Weapon->UpdateAimingPresentation(Character, false, false);
	TestNull(TEXT("Third person removes the camera-space weapon mesh"), Weapon->GetFirstPersonViewmodel());
	TestTrue(TEXT("Third-person presentation keeps the replicated firearm on the body hand mesh"),
		Weapon->GetRootComponent()->GetAttachParent() == Appearance->GetPresentationMesh());
	TInlineComponentArray<UStaticMeshComponent*> WeaponMeshes(Weapon);
	UStaticMeshComponent* WorldMesh = WeaponMeshes.IsEmpty() ? nullptr : WeaponMeshes[0];
	TestTrue(TEXT("Third-person presentation restores the hand-attached weapon mesh visibility"),
		WorldMesh && !WorldMesh->bOwnerNoSee);

	Weapon->Destroy();
	Character->Destroy();
	return true;
}

#endif
