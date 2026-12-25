// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyCombatLifeComponent.h"

#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "BrainComponent.h"
#include "Character/CountyCharacterAppearanceComponent.h"
#include "Combat/CountyCombatSubsystem.h"
#include "Combat/CountyEquipmentComponent.h"
#include "Combat/CountyHealthComponent.h"
#include "Combat/CountyPoliceController.h"
#include "Lifecycle/CountyPlayerLifeSubsystem.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "TP_ThirdPersonCharacter.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

UCountyCombatLifeComponent::UCountyCombatLifeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
	static ConstructorHelpers::FObjectFinder<UAnimSequence> HitReaction(
		TEXT("/Game/Characters/Mannequins/Anims/Rifle/HitReact/MM_HitReact_Front_Lgt_01.MM_HitReact_Front_Lgt_01"));
	HitReactionAnimation = HitReaction.Object;
}

void UCountyCombatLifeComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UCountyCombatLifeComponent, LifeState);
}

USkeletalMeshComponent* UCountyCombatLifeComponent::FindBodyMesh(AActor* Actor)
{
	if (!IsValid(Actor))
	{
		return nullptr;
	}
	if (const ATP_ThirdPersonCharacter* CountyCharacter = Cast<ATP_ThirdPersonCharacter>(Actor))
	{
		if (const UCountyCharacterAppearanceComponent* Appearance = CountyCharacter->GetAppearanceComponent())
		{
			if (USkeletalMeshComponent* Mesh = Appearance->GetPresentationMesh())
			{
				return Mesh;
			}
		}
	}
	if (const ACharacter* Character = Cast<ACharacter>(Actor))
	{
		return Character->GetMesh();
	}
	return Actor->FindComponentByClass<USkeletalMeshComponent>();
}

void UCountyCombatLifeComponent::BeginPlay()
{
	Super::BeginPlay();
	InitialTransform = GetOwner()->GetActorTransform();
	HealthComponent = GetOwner()->FindComponentByClass<UCountyHealthComponent>();
	RefreshBodyCollision();

	// A customized mesh may be registered by another component during BeginPlay.
	GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(
		this, &UCountyCombatLifeComponent::RefreshBodyCollision));

	if (HealthComponent.IsValid())
	{
		HealthComponent->OnDamageReceived.AddUniqueDynamic(this, &UCountyCombatLifeComponent::HandleDamage);
		HealthComponent->OnDeath.AddUniqueDynamic(this, &UCountyCombatLifeComponent::HandleDeath);
	}
}

void UCountyCombatLifeComponent::RefreshBodyCollision()
{
	if (LifeState == ECountyCombatLifeState::Dead)
	{
		return;
	}
	USkeletalMeshComponent* Mesh = FindBodyMesh(GetOwner());
	if (Mesh != VisibleCharacterMesh.Get())
	{
		VisibleCharacterMesh = Mesh;
		MeshRelativeTransform = Mesh ? Mesh->GetRelativeTransform() : FTransform::Identity;
	}
	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		Character->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Ignore);
		if (Character->GetMesh() != Mesh)
		{
			Character->GetMesh()->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Ignore);
		}
	}
	if (Mesh)
	{
		Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		if (!Mesh->IsQueryCollisionEnabled())
		{
			Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		}
		Mesh->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
	}
}

void UCountyCombatLifeComponent::HandleDamage(const FCountyDamageEvent& DamageEvent)
{
	if (!GetOwner()->HasAuthority() || !HealthComponent.IsValid() || HealthComponent->IsDead()
		|| DamageEvent.Category != ECountyDamageCategory::Projectile || !DamageEvent.DamageInstigator)
	{
		return;
	}
	if (UCountyCombatSubsystem* Combat = GetWorld()->GetSubsystem<UCountyCombatSubsystem>())
	{
		Combat->ReportInjuryIncident(GetOwner(), DamageEvent.DamageInstigator, DamageEvent.HitLocation,
			FString::Printf(TEXT("injury_%u"), ++InjurySequence));
	}
}

void UCountyCombatLifeComponent::PresentHitReaction()
{
	if (LifeState != ECountyCombatLifeState::Alive || !HitReactionAnimation || !GetWorld()
		|| GetWorld()->GetTimeSeconds() < NextHitReactionTime)
	{
		return;
	}
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : FindBodyMesh(GetOwner());
	if (UAnimInstance* Anim = Mesh ? Mesh->GetAnimInstance() : nullptr)
	{
		Anim->PlaySlotAnimationAsDynamicMontage(HitReactionAnimation, HitReactionSlot, 0.07f, 0.12f);
		NextHitReactionTime = GetWorld()->GetTimeSeconds() + 0.35;
	}
}

void UCountyCombatLifeComponent::SetPersistentNpcId(const FName NpcId)
{
	if (!GetOwner()->HasAuthority() || NpcId.IsNone() || PersistentNpcId == NpcId)
	{
		return;
	}
	PersistentNpcId = NpcId;
	if (UCountyCombatSubsystem* Combat = GetWorld()->GetSubsystem<UCountyCombatSubsystem>())
	{
		Combat->RegisterPersistentNpc(NpcId, *this);
	}
}

void UCountyCombatLifeComponent::RestorePersistentNpcDeath()
{
	if (HealthComponent.IsValid())
	{
		HealthComponent->RestoreSavedNpcDeath();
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

bool UCountyCombatLifeComponent::RestorePlayerAlive()
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	UCountyHealthComponent* Health = HealthComponent.Get();
	if (!Character)
	{
		return false;
	}
	if (UWorld* W = GetWorld())
	{
		W->GetTimerManager().ClearTimer(RespawnTimer);
	}
	RestoreAlivePresentation();
	Character->SetActorEnableCollision(true);
	Character->SetActorHiddenInGame(false);
	if (UCapsuleComponent* Cap = Character->GetCapsuleComponent())
	{
		Cap->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}
	if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
	{
		Move->SetMovementMode(MOVE_Walking);
		Move->StopMovementImmediately();
	}
	if (USkeletalMeshComponent* Mesh = Character->GetMesh())
	{
		Mesh->bPauseAnims = false;
	}
	LifeState = ECountyCombatLifeState::Alive;
	Character->ForceNetUpdate();
	return Health ? Health->ResetHealth() : true;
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
	if (!PersistentNpcId.IsNone())
	{
		if (UCountyCombatSubsystem* Combat = GetWorld()->GetSubsystem<UCountyCombatSubsystem>())
		{
			Combat->RecordNpcDeath(PersistentNpcId);
		}
	}

	if (UWorld* World = GetWorld(); World && IsValid(FatalDamageEvent.DamageInstigator)
		&& FatalDamageEvent.DamageInstigator != GetOwner())
	{
		if (UCountyCombatSubsystem* CombatSubsystem = World->GetSubsystem<UCountyCombatSubsystem>())
		{
			const FString SourceEventId = FString::Printf(TEXT("death_%u"), ++InjurySequence);
			const FVector Location = FatalDamageEvent.HitComponent
				? FatalDamageEvent.HitLocation : GetOwner()->GetActorLocation();
			CombatSubsystem->ReportInjuryIncident(
				GetOwner(), FatalDamageEvent.DamageInstigator, Location, SourceEventId, true);
		}
	}

	if (APawn* Pawn = Cast<APawn>(GetOwner()))
	{
		if (APlayerController* PC = Cast<APlayerController>(Pawn->GetController()))
		{
			if (UCountyEquipmentComponent* Equipment = PC->FindComponentByClass<UCountyEquipmentComponent>())
			{
				Equipment->HolsterCurrentWeapon();
			}
			if (UWorld* W = GetWorld())
			{
				if (UCountyPlayerLifeSubsystem* Life = W->GetSubsystem<UCountyPlayerLifeSubsystem>())
				{
					Life->TriggerPlayerDeathPipeline(PC, TEXT("Fatal Combat Injury"));
				}
			}
		}
		else if (AAIController* AI = Cast<AAIController>(Pawn->GetController()))
		{
			AI->StopMovement();
			if (UBrainComponent* Brain = AI->GetBrainComponent())
			{
				Brain->StopLogic(TEXT("County character died"));
			}
			if (ACountyPoliceController* Police = Cast<ACountyPoliceController>(AI))
			{
				Police->ReleaseAssignedWeapon();
			}
			AI->SetActorTickEnabled(false);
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
	USkeletalMeshComponent* Mesh = FindBodyMesh(GetOwner());
	if (Mesh != VisibleCharacterMesh.Get())
	{
		VisibleCharacterMesh = Mesh;
		MeshRelativeTransform = Mesh ? Mesh->GetRelativeTransform() : FTransform::Identity;
	}

	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		Character->GetCharacterMovement()->StopMovementImmediately();
		Character->GetCharacterMovement()->DisableMovement();
		Character->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Character->GetMesh()->bPauseAnims = true;
	}
	if (!Mesh)
	{
		return;
	}
	Mesh->bPauseAnims = true;
	if (!Mesh->GetPhysicsAsset() || Mesh->GetPhysicsAsset()->SkeletalBodySetups.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("Character %s has no physics bodies for death presentation."), *GetNameSafe(GetOwner()));
		return;
	}

	Mesh->SetCollisionProfileName(TEXT("Ragdoll"));
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Mesh->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Mesh->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
	Mesh->SetAllBodiesSimulatePhysics(true);
	Mesh->SetAllBodiesPhysicsBlendWeight(1.0f);
	Mesh->SetAllPhysicsLinearVelocity(FVector::ZeroVector);
	Mesh->SetAllPhysicsAngularVelocityInRadians(FVector::ZeroVector);
	Mesh->WakeAllRigidBodies();
}

void UCountyCombatLifeComponent::RestoreAlivePresentation()
{
	if (USkeletalMeshComponent* Mesh = VisibleCharacterMesh.Get())
	{
		Mesh->SetAllBodiesPhysicsBlendWeight(0.0f);
		Mesh->SetAllBodiesSimulatePhysics(false);
		if (USceneComponent* Root = GetOwner()->GetRootComponent())
		{
			if (Mesh->GetAttachParent() != Root)
			{
				Mesh->AttachToComponent(Root, FAttachmentTransformRules::KeepRelativeTransform);
			}
			Mesh->SetRelativeTransform(MeshRelativeTransform);
		}
		Mesh->bPauseAnims = false;
		Mesh->SetCollisionProfileName(TEXT("CharacterMesh"));
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
		Mesh->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
	}
	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		Character->GetMesh()->bPauseAnims = false;
		Character->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Character->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Ignore);
		Character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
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
