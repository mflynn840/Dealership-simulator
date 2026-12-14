// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyCombatLifeComponent.h"

#include "Character/CountyCharacterAppearanceComponent.h"
#include "Combat/CountyEquipmentComponent.h"
#include "Combat/CountyHealthComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "TP_ThirdPersonCharacter.h"
#include "TimerManager.h"

UCountyCombatLifeComponent::UCountyCombatLifeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UCountyCombatLifeComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UCountyCombatLifeComponent, LifeState);
}

void UCountyCombatLifeComponent::BeginPlay()
{
	Super::BeginPlay();
	InitialTransform = GetOwner()->GetActorTransform();

	if (ATP_ThirdPersonCharacter* CountyCharacter = Cast<ATP_ThirdPersonCharacter>(GetOwner()))
	{
		HealthComponent = CountyCharacter->GetHealthComponent();
		USkeletalMeshComponent* VisibleMesh = CountyCharacter->GetAppearanceComponent()
			? CountyCharacter->GetAppearanceComponent()->GetPresentationMesh()
			: nullptr;
		VisibleCharacterMesh = VisibleMesh ? VisibleMesh : CountyCharacter->GetMesh();
	}
	else if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		HealthComponent = Character->FindComponentByClass<UCountyHealthComponent>();
		VisibleCharacterMesh = Character->GetMesh();
	}

	if (HealthComponent.IsValid())
	{
		HealthComponent->OnDeath.AddUniqueDynamic(this, &UCountyCombatLifeComponent::HandleDeath);
	}
}

bool UCountyCombatLifeComponent::ResetLifeForDevelopment()
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	UCountyHealthComponent* Health = HealthComponent.Get();
	if (!GetOwner() || !GetOwner()->HasAuthority() || !Character || !Health)
	{
		return false;
	}

	GetWorld()->GetTimerManager().ClearTimer(RespawnTimer);
	RestoreAlivePresentation();
	Character->SetActorTransform(InitialTransform, false, nullptr, ETeleportType::TeleportPhysics);
	if (APlayerController* PC = Cast<APlayerController>(Character->GetController()))
	{
		PC->SetControlRotation(InitialTransform.Rotator());
	}

	LifeState = ECountyCombatLifeState::Alive;
	Character->ForceNetUpdate();
	return Health->ResetHealth();
}

void UCountyCombatLifeComponent::HandleDeath(const FCountyDamageEvent& FatalDamageEvent)
{
	(void)FatalDamageEvent;
	if (!GetOwner() || !GetOwner()->HasAuthority() || LifeState == ECountyCombatLifeState::Dead)
	{
		return;
	}

	LifeState = ECountyCombatLifeState::Dead;
	GetOwner()->ForceNetUpdate();
	StartDeathPresentation();

	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		if (APlayerController* PC = Cast<APlayerController>(Character->GetController()))
		{
			if (UCountyEquipmentComponent* Equipment = PC->FindComponentByClass<UCountyEquipmentComponent>())
			{
				Equipment->HolsterCurrentWeapon();
			}
		}
	}

	if (bDevelopmentAutoRespawn)
	{
		const FTimerDelegate RespawnDelegate = FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			ResetLifeForDevelopment();
		});
		GetWorld()->GetTimerManager().SetTimer(
			RespawnTimer, RespawnDelegate, FMath::Max(0.1f, DevelopmentRespawnDelaySeconds), false);
	}
}

void UCountyCombatLifeComponent::StartDeathPresentation()
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character)
	{
		return;
	}

	Character->GetCharacterMovement()->StopMovementImmediately();
	Character->GetCharacterMovement()->DisableMovement();
	Character->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (USkeletalMeshComponent* Mesh = VisibleCharacterMesh.Get())
	{
		Mesh->SetCollisionProfileName(TEXT("Ragdoll"));
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Mesh->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
		Mesh->SetAllBodiesSimulatePhysics(true);
		Mesh->WakeAllRigidBodies();
	}
}

void UCountyCombatLifeComponent::RestoreAlivePresentation()
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character)
	{
		return;
	}
	if (USkeletalMeshComponent* Mesh = VisibleCharacterMesh.Get())
	{
		Mesh->SetAllBodiesSimulatePhysics(false);
		Mesh->SetCollisionProfileName(TEXT("CharacterMesh"));
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Mesh->SetCollisionObjectType(ECC_Pawn);
		Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
		Mesh->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
	}
	Character->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Character->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Ignore);
	Character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}

void UCountyCombatLifeComponent::OnRep_LifeState()
{
	if (LifeState == ECountyCombatLifeState::Dead)
	{
		StartDeathPresentation();
	}
	else
	{
		RestoreAlivePresentation();
	}
}
