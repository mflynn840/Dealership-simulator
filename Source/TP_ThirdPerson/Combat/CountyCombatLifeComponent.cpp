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
#include "Combat/CountyPoliceDispatchSubsystem.h"
#include "Lifecycle/CountyPlayerLifeSubsystem.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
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

void UCountyCombatLifeComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RespawnTimer);
		World->GetTimerManager().ClearTimer(DeathFallTimer);
		World->GetTimerManager().ClearTimer(BloodPoolTimer);
	}
	ClearBloodPool();
	Super::EndPlay(EndPlayReason);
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
	const bool bReportableCategory = DamageEvent.Category == ECountyDamageCategory::Projectile
		|| DamageEvent.Category == ECountyDamageCategory::Melee;
	if (!GetOwner()->HasAuthority() || !HealthComponent.IsValid() || HealthComponent->IsDead()
		|| !bReportableCategory || !DamageEvent.DamageInstigator)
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
	if (!FatalDamageEvent.HitDirection.IsNearlyZero())
	{
		LastDeathDirection = FatalDamageEvent.HitDirection.GetSafeNormal2D();
	}
	else if (IsValid(FatalDamageEvent.DamageInstigator))
	{
		LastDeathDirection = (GetOwner()->GetActorLocation() - FatalDamageEvent.DamageInstigator->GetActorLocation()).GetSafeNormal2D();
	}
	if (LastDeathDirection.IsNearlyZero())
	{
		LastDeathDirection = -GetOwner()->GetActorForwardVector().GetSafeNormal2D();
	}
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
		const FVector Location = FatalDamageEvent.HitComponent
			? FatalDamageEvent.HitLocation : GetOwner()->GetActorLocation();
		if (UCountyCombatSubsystem* CombatSubsystem = World->GetSubsystem<UCountyCombatSubsystem>())
		{
			const FString SourceEventId = FString::Printf(TEXT("death_%u"), ++InjurySequence);
			CombatSubsystem->ReportInjuryIncident(
				GetOwner(), FatalDamageEvent.DamageInstigator, Location, SourceEventId, true);
		}
		else if (UCountyPoliceDispatchSubsystem* Police = World->GetSubsystem<UCountyPoliceDispatchSubsystem>())
		{
			Police->TriggerDispatchAlert(Location, FatalDamageEvent.DamageInstigator);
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
		SpawnBloodPool();
		return;
	}
	Mesh->bPauseAnims = true;
	if (!Mesh->GetPhysicsAsset() || Mesh->GetPhysicsAsset()->SkeletalBodySetups.IsEmpty())
	{
		// Clean procedural tip-over fallback so dead NPCs/players NEVER stay standing frozen!
		if (!bDeathTippedOver && GetWorld())
		{
			bDeathTippedOver = true;
			DeathTipProgress = 0.0f;
			DeathBaseMeshTransform = MeshRelativeTransform;
			const FVector FallLocal = GetOwner()->GetActorTransform().InverseTransformVectorNoScale(LastDeathDirection);
			DeathTipSign = (FallLocal.X <= 0.1f) ? -1.0f : 1.0f;
			GetWorld()->GetTimerManager().SetTimer(
				DeathFallTimer, this, &UCountyCombatLifeComponent::StepDeathTipOver, 0.02f, true);
		}
		SpawnBloodPool();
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

	// Apply a natural knockback impulse so bodies topple dramatically onto the ground.
	const FVector PushDir = LastDeathDirection.IsNearlyZero()
		? -GetOwner()->GetActorForwardVector().GetSafeNormal2D()
		: LastDeathDirection.GetSafeNormal2D();
	const FVector Impulse = PushDir * 240.0f + FVector(0.0f, 0.0f, 80.0f);
	Mesh->AddImpulseToAllBodiesBelow(Impulse, NAME_None, true, true);
	SpawnBloodPool();
}

void UCountyCombatLifeComponent::StepDeathTipOver()
{
	USkeletalMeshComponent* Mesh = VisibleCharacterMesh.Get();
	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Mesh || !Owner || !World)
	{
		if (World)
		{
			World->GetTimerManager().ClearTimer(DeathFallTimer);
		}
		return;
	}
	DeathTipProgress = FMath::Min(1.0f, DeathTipProgress + 0.048f);
	// Gravity ease-in so the body accelerates into the floor realistically.
	const float Ease = DeathTipProgress * DeathTipProgress;
	const float PitchDeg = 86.0f * Ease * DeathTipSign;
	const float RollDeg = 14.0f * Ease;
	FTransform TipTransform = DeathBaseMeshTransform;
	const FRotator NewRot = (FRotator(PitchDeg, 0.0f, RollDeg).Quaternion() * DeathBaseMeshTransform.GetRotation()).Rotator();
	TipTransform.SetRotation(NewRot.Quaternion());
	// Lower torso flush onto ground level as the body tips sideways/back.
	float DropZ = 0.0f;
	if (const ACharacter* Char = Cast<ACharacter>(Owner))
	{
		const float CapHalf = Char->GetCapsuleComponent() ? Char->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.0f;
		DropZ = (CapHalf - 12.0f) * Ease;
		// Check exact floor below owner so body never sinks through slopes or floats.
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(CountyDeathFloor), true, Owner);
		if (World->LineTraceSingleByChannel(Hit, Owner->GetActorLocation(), Owner->GetActorLocation() - FVector(0.0f, 0.0f, 300.0f), ECC_WorldStatic, Params))
		{
			const float FloorDelta = (Owner->GetActorLocation().Z - Hit.ImpactPoint.Z) - 10.0f;
			DropZ = FMath::Clamp(FloorDelta, 10.0f, CapHalf + 15.0f) * Ease;
		}
	}
	FVector Loc = DeathBaseMeshTransform.GetLocation();
	Loc.Z -= DropZ;
	TipTransform.SetLocation(Loc);
	Mesh->SetRelativeTransform(TipTransform);
	if (DeathTipProgress >= 1.0f)
	{
		World->GetTimerManager().ClearTimer(DeathFallTimer);
	}
}

void UCountyCombatLifeComponent::SpawnBloodPool()
{
	UWorld* World = GetWorld();
	AActor* Owner = GetOwner();
	if (!World || !Owner || World->GetNetMode() == NM_DedicatedServer || !BloodPoolComponents.IsEmpty())
	{
		return;
	}
	UStaticMesh* CylMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!CylMesh)
	{
		return;
	}

	FVector TraceOrigin = Owner->GetActorLocation();
	if (const USkeletalMeshComponent* Mesh = VisibleCharacterMesh.Get())
	{
		if (Mesh->GetBoneIndex(TEXT("pelvis")) != INDEX_NONE)
		{
			TraceOrigin = Mesh->GetSocketLocation(TEXT("pelvis"));
		}
	}
	FHitResult FloorHit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CountyBloodPoolTrace), true, Owner);
	const bool bHitFloor = World->LineTraceSingleByChannel(
		FloorHit, TraceOrigin + FVector(0.0f, 0.0f, 60.0f), TraceOrigin - FVector(0.0f, 0.0f, 450.0f), ECC_WorldStatic, Params);
	const FVector GroundPos = bHitFloor ? FloorHit.ImpactPoint : (Owner->GetActorLocation() - FVector(0.0f, 0.0f, 92.0f));
	const FVector GroundNormal = bHitFloor ? FloorHit.ImpactNormal.GetSafeNormal() : FVector::UpVector;
	const FRotator PoolRot = FRotationMatrix::MakeFromZ(GroundNormal).Rotator();

	const float RadiusX = FMath::FRandRange(1.18f, 1.52f);
	const float RadiusY = FMath::FRandRange(0.95f, 1.32f);
	BloodPoolTargetScale = FVector(RadiusX, RadiusY, 0.008f);
	BloodPoolExpandProgress = 0.22f;

	auto CreateDisc = [&](const FName CompName, const FVector& Offset, const FVector& InitScale, const FLinearColor& Tint)
	{
		UStaticMeshComponent* Disc = NewObject<UStaticMeshComponent>(Owner, CompName, RF_Transient);
		Disc->SetMobility(EComponentMobility::Movable);
		Disc->SetStaticMesh(CylMesh);
		Disc->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Disc->SetGenerateOverlapEvents(false);
		Disc->SetCanEverAffectNavigation(false);
		Disc->SetCastShadow(false);
		Disc->SetReceivesDecals(false);
		Disc->SetUsingAbsoluteLocation(true);
		Disc->SetUsingAbsoluteRotation(true);
		Disc->SetUsingAbsoluteScale(true);
		Disc->RegisterComponent();
		Disc->SetWorldLocationAndRotation(GroundPos + Offset + GroundNormal * 0.6f, PoolRot);
		Disc->SetWorldScale3D(InitScale);
		if (BaseMat)
		{
			if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMat, Disc))
			{
				MID->SetVectorParameterValue(TEXT("Color"), Tint);
				MID->SetScalarParameterValue(TEXT("Roughness"), 0.12f);
				MID->SetScalarParameterValue(TEXT("Specular"), 0.75f);
				Disc->SetMaterial(0, MID);
			}
		}
		BloodPoolComponents.Add(Disc);
	};

	// Main dark-crimson pool + 3 organic satellite splatter droplets.
	const FLinearColor DeepCrimson(0.22f, 0.008f, 0.012f, 1.0f);
	const FLinearColor FreshCrimson(0.32f, 0.014f, 0.016f, 1.0f);
	CreateDisc(TEXT("BloodPoolMain"), FVector::ZeroVector, BloodPoolTargetScale * FVector(0.22f, 0.22f, 1.0f), DeepCrimson);
	const FVector PushDir = LastDeathDirection.IsNearlyZero() ? FVector::ForwardVector : LastDeathDirection.GetSafeNormal2D();
	const FVector SideDir = FVector::CrossProduct(GroundNormal, PushDir).GetSafeNormal();
	CreateDisc(TEXT("BloodSplatter_1"), PushDir * 56.0f + SideDir * 24.0f, FVector(0.36f, 0.28f, 0.007f), FreshCrimson);
	CreateDisc(TEXT("BloodSplatter_2"), PushDir * 38.0f - SideDir * 44.0f, FVector(0.26f, 0.22f, 0.007f), DeepCrimson);
	CreateDisc(TEXT("BloodSplatter_3"), -PushDir * 42.0f + SideDir * 36.0f, FVector(0.20f, 0.18f, 0.007f), FreshCrimson);

	World->GetTimerManager().SetTimer(
		BloodPoolTimer, this, &UCountyCombatLifeComponent::StepBloodPoolExpand, 0.04f, true);
}

void UCountyCombatLifeComponent::StepBloodPoolExpand()
{
	UWorld* World = GetWorld();
	if (!World || BloodPoolComponents.IsEmpty())
	{
		if (World)
		{
			World->GetTimerManager().ClearTimer(BloodPoolTimer);
		}
		return;
	}
	BloodPoolExpandProgress = FMath::Min(1.0f, BloodPoolExpandProgress + 0.025f);
	const float Smooth = FMath::InterpEaseOut(0.22f, 1.0f, BloodPoolExpandProgress, 2.0f);
	if (UStaticMeshComponent* MainDisc = BloodPoolComponents[0].Get())
	{
		MainDisc->SetWorldScale3D(FVector(
			BloodPoolTargetScale.X * Smooth,
			BloodPoolTargetScale.Y * Smooth,
			BloodPoolTargetScale.Z));
	}
	if (BloodPoolExpandProgress >= 1.0f)
	{
		World->GetTimerManager().ClearTimer(BloodPoolTimer);
	}
}

void UCountyCombatLifeComponent::ClearBloodPool()
{
	for (UStaticMeshComponent* Comp : BloodPoolComponents)
	{
		if (IsValid(Comp))
		{
			Comp->DestroyComponent();
		}
	}
	BloodPoolComponents.Reset();
}

void UCountyCombatLifeComponent::RestoreAlivePresentation()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DeathFallTimer);
		World->GetTimerManager().ClearTimer(BloodPoolTimer);
	}
	bDeathTippedOver = false;
	ClearBloodPool();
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
