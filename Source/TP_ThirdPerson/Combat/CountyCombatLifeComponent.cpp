// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyCombatLifeComponent.h"

#include "Character/CountyCharacterAppearanceComponent.h"
#include "Combat/CountyCombatSubsystem.h"
#include "Combat/CountyEquipmentComponent.h"
#include "Combat/CountyHealthComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "PhysicsEngine/PhysicsAsset.h"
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
	if (!GetOwner() || !GetOwner()->HasAuthority() || LifeState == ECountyCombatLifeState::Dead)
	{
		return;
	}

	LifeState = ECountyCombatLifeState::Dead;
	GetOwner()->ForceNetUpdate();
	StartDeathPresentation();

	if (UWorld* World = GetWorld())
	{
		if (UCountyCombatSubsystem* CombatSubsystem = World->GetSubsystem<UCountyCombatSubsystem>())
		{
			const FString SourceEventId = FString::Printf(
				TEXT("death_%u_%.3f"), GetOwner()->GetUniqueID(), World->GetTimeSeconds());
			CombatSubsystem->ReportInjuryIncident(
				GetOwner(), FatalDamageEvent.DamageInstigator, GetOwner()->GetActorLocation(), SourceEventId);
		}
	}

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
	if (Character->GetMesh())
	{
		Character->GetMesh()->bPauseAnims = true;
	}
	if (USkeletalMeshComponent* Mesh = VisibleCharacterMesh.Get())
	{
		if (!Mesh->GetPhysicsAsset() || Mesh->GetPhysicsAsset()->SkeletalBodySetups.IsEmpty())
		{
			if (UPhysicsAsset* FallbackPhysics = LoadObject<UPhysicsAsset>(nullptr,
				TEXT("/Game/AnimStarterPack/UE4_Mannequin/Mesh/SK_Mannequin_PhysicsAsset.SK_Mannequin_PhysicsAsset")))
			{
				Mesh->SetPhysicsAsset(FallbackPhysics);
			}
		}
		Mesh->bPauseAnims = true;
		Mesh->SetCollisionProfileName(TEXT("Ragdoll"));
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Mesh->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
		Mesh->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
		Mesh->SetAllBodiesSimulatePhysics(true);
		Mesh->SetAllBodiesPhysicsBlendWeight(1.0f);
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
	if (Character->GetMesh())
	{
		Character->GetMesh()->bPauseAnims = false;
	}
	if (USkeletalMeshComponent* Mesh = VisibleCharacterMesh.Get())
	{
		Mesh->bPauseAnims = false;
		Mesh->SetAllBodiesPhysicsBlendWeight(0.0f);
		Mesh->SetAllBodiesSimulatePhysics(false);
		Mesh->SetCollisionProfileName(TEXT("CharacterMesh"));
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Mesh->SetCollisionObjectType(ECC_Pawn);
		Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
		Mesh->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
	}
	Character->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Character->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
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
