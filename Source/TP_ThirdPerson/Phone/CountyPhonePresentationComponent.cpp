// Copyright Epic Games, Inc. All Rights Reserved.

#include "Phone/CountyPhonePresentationComponent.h"

#include "Character/CountyCharacterAppearanceComponent.h"
#include "Character/CountyCharacterRetargetAnimInstance.h"
#include "Combat/CountyEquipmentComponent.h"
#include "Combat/CountyHealthComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Controller.h"
#include "Net/UnrealNetwork.h"
#include "Phone/CountyPhoneScreenComponent.h"
#include "TP_ThirdPersonCharacter.h"
#include "UObject/ConstructorHelpers.h"

UCountyPhonePresentationComponent::UCountyPhonePresentationComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	SetIsReplicatedByDefault(true);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Asset(TEXT("/Game/County/Phone/SM_CountyPhone.SM_CountyPhone"));
	PhoneMesh = Asset.Object;
}

void UCountyPhonePresentationComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UCountyPhonePresentationComponent, bPhoneHeld);
}

void UCountyPhonePresentationComponent::SetPhoneRequested(bool bRequested)
{
	if (const ATP_ThirdPersonCharacter* PlayerCharacter = Cast<ATP_ThirdPersonCharacter>(GetOwner());
		PlayerCharacter && (!bRequested || PlayerCharacter->IsLocallyControlled()))
	{
		if (PlayerCharacter->HasAuthority())
		{
			ServerSetPhoneRequested_Implementation(bRequested);
		}
		else if (PlayerCharacter->IsLocallyControlled())
		{
			ServerSetPhoneRequested(bRequested);
		}
	}
}

void UCountyPhonePresentationComponent::ServerSetPhoneRequested_Implementation(bool bRequested)
{
	ATP_ThirdPersonCharacter* PlayerCharacter = Cast<ATP_ThirdPersonCharacter>(GetOwner());
	if (!PlayerCharacter)
	{
		return;
	}
	const UCountyHealthComponent* Health = PlayerCharacter->GetHealthComponent();
	const bool bCanHold = PlayerCharacter->IsPlayerControlled() && !PlayerCharacter->IsSprinting() && Health && !Health->IsDead();
	const bool bShouldHold = bRequested && bCanHold;
	if (bShouldHold == bPhoneHeld)
	{
		return;
	}
	if (bShouldHold)
	{
		AController* Controller = PlayerCharacter->GetController();
		if (UCountyEquipmentComponent* Equipment = Controller ? Controller->FindComponentByClass<UCountyEquipmentComponent>() : nullptr)
		{
			Equipment->HolsterCurrentWeapon();
		}
	}
	bPhoneHeld = bShouldHold;
	OnRep_PhoneHeld();
	PlayerCharacter->ForceNetUpdate();
}

void UCountyPhonePresentationComponent::OnRep_PhoneHeld()
{
	SetComponentTickEnabled(true);
}

void UCountyPhonePresentationComponent::ClearPose()
{
	if (UCountyCharacterRetargetAnimInstance* Pose = BoundPose.Get())
	{
		Pose->SetPhonePoseTargets(FCountyWeaponPoseTargets());
	}
	BoundPose.Reset();
	if (PhoneProp)
	{
		PhoneProp->SetHiddenInGame(true);
	}
}

void UCountyPhonePresentationComponent::TickComponent(float Delta, ELevelTick TickType, FActorComponentTickFunction* TickFunction)
{
	Super::TickComponent(Delta, TickType, TickFunction);
	ATP_ThirdPersonCharacter* PlayerCharacter = Cast<ATP_ThirdPersonCharacter>(GetOwner());
	if (!PlayerCharacter || GetNetMode() == NM_DedicatedServer)
	{
		SetComponentTickEnabled(false);
		return;
	}

	UCountyCharacterAppearanceComponent* Appearance = PlayerCharacter->GetAppearanceComponent();
	const UCountyHealthComponent* Health = PlayerCharacter->GetHealthComponent();
	AController* Controller = PlayerCharacter->GetController();
	const UCountyEquipmentComponent* Equipment = Controller ? Controller->FindComponentByClass<UCountyEquipmentComponent>() : nullptr;
	const bool bInterrupted = !Health || Health->IsDead() || PlayerCharacter->IsSprinting() ||
		(Appearance && Appearance->IsVehiclePosePresentationActive()) || (Equipment && Equipment->GetCurrentWeapon());
	if (bPhoneHeld && bInterrupted && PlayerCharacter->HasAuthority())
	{
		ServerSetPhoneRequested_Implementation(false);
	}
	RaiseAmount = FMath::FInterpConstantTo(RaiseAmount, bPhoneHeld && !bInterrupted ? 1.f : 0.f, Delta, 4.8f);
	if (RaiseAmount <= KINDA_SMALL_NUMBER || bInterrupted)
	{
		ClearPose();
		if (!bPhoneHeld && RaiseAmount <= KINDA_SMALL_NUMBER)
		{
			SetComponentTickEnabled(false);
		}
		return;
	}

	USkeletalMeshComponent* Body = Appearance ? Appearance->GetPresentationMesh() : nullptr;
	if (!Body)
	{
		return;
	}
	if (!PhoneProp && PhoneMesh)
	{
		PhoneProp = NewObject<UStaticMeshComponent>(PlayerCharacter, TEXT("HeldCountyPhone"));
		PhoneProp->SetupAttachment(PlayerCharacter->GetRootComponent());
		PhoneProp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		PhoneProp->SetStaticMesh(PhoneMesh);
		PhoneProp->RegisterComponent();
	}
	if (UCountyCharacterRetargetAnimInstance* Pose = Cast<UCountyCharacterRetargetAnimInstance>(Body->GetAnimInstance()))
	{
		if (BoundPose.Get() != Pose)
		{
			ClearPose();
			BoundPose = Pose;
		}
		const FTransform BodyTransform = Body->GetComponentTransform();
		const FVector Origin = PlayerCharacter->GetActorLocation();
		const FVector Forward = PlayerCharacter->GetActorForwardVector();
		const FVector Right = PlayerCharacter->GetActorRightVector();
		const FVector Pocket = Origin + Right * 24.f + Forward * 6.f - FVector::UpVector * 21.f;
		const bool bFirstPerson = PlayerCharacter->IsLocallyControlled() && PlayerCharacter->IsFirstPersonView();
		const FTransform Screen = bFirstPerson ? UCountyPhoneScreenComponent::GetDisplayTransform(*PlayerCharacter) : FTransform::Identity;
		const FVector PhoneUp = bFirstPerson ? Screen.GetUnitAxis(EAxis::Z) : FVector::UpVector;
		const FVector PhoneRight = bFirstPerson ? -Screen.GetUnitAxis(EAxis::Y) : Right;
		const FVector PhoneNormal = bFirstPerson ? Screen.GetUnitAxis(EAxis::X) : -Forward;
		const FVector Raised = bFirstPerson ? Screen.GetLocation() + PhoneRight * 2.3f - PhoneUp * 4.5f :
			Origin + Right * 19.f + Forward * 36.f + FVector::UpVector * 42.f;
		const FVector Hand = FMath::Lerp(Pocket, Raised, FMath::SmoothStep(0.f, 1.f, RaiseAmount));
		FCountyWeaponPoseTargets Targets;
		Targets.bEnabled = true;
		Targets.bOverrideRightHandRotation = false;
		Targets.RightHandTarget = BodyTransform.InverseTransformPosition(Hand);
		Targets.RightElbowPole = BodyTransform.InverseTransformPosition(Origin + Right * 65.f - FVector::UpVector * 13.f);
		Pose->SetPhonePoseTargets(Targets);
		if (PhoneProp)
		{
			const FQuat PhoneOrientation = FRotationMatrix::MakeFromYZ(PhoneUp, PhoneNormal).ToQuat();
			PhoneProp->SetWorldLocationAndRotation(Hand + PhoneUp * 4.5f - PhoneRight * 2.3f - PhoneNormal * 0.6f, PhoneOrientation);
			PhoneProp->SetHiddenInGame(false);
		}
	}
}
