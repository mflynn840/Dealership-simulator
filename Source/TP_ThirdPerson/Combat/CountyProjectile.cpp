// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyProjectile.h"

#include "Combat/CountyCombatSubsystem.h"
#include "Combat/CountyCombatLifeComponent.h"
#include "Combat/CountyDamageTypes.h"
#include "Combat/CountyFirearm.h"
#include "Combat/CountyFirearmDefinition.h"
#include "Combat/CountyHealthComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "CountyGameplayContracts/CountyVehicleInterfaces.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	ECountyImpactSurface ToCountyImpactSurface(const EPhysicalSurface Surface)
	{
		switch (Surface)
		{
		case SurfaceType_Default: return ECountyImpactSurface::Default;
		case SurfaceType1: return ECountyImpactSurface::Metal;
		case SurfaceType2: return ECountyImpactSurface::Concrete;
		case SurfaceType3: return ECountyImpactSurface::Wood;
		case SurfaceType4: return ECountyImpactSurface::Dirt;
		case SurfaceType5: return ECountyImpactSurface::Grass;
		case SurfaceType6: return ECountyImpactSurface::Glass;
		case SurfaceType7: return ECountyImpactSurface::Paper;
		case SurfaceType8: return ECountyImpactSurface::Character;
		case SurfaceType9: return ECountyImpactSurface::Vehicle;
		default: return ECountyImpactSurface::Unknown;
		}
	}
}

ACountyProjectile::ACountyProjectile()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(true);

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	SetRootComponent(Collision);
	Collision->InitSphereRadius(2.0f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Collision->SetCollisionObjectType(ECC_GameTraceChannel1);
	Collision->SetCollisionResponseToAllChannels(ECR_Block);
	Collision->bReturnMaterialOnMove = true;
	Collision->SetGenerateOverlapEvents(false);

	TracerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TrainingTracer"));
	TracerMesh->SetupAttachment(Collision);
	TracerMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TracerMesh->SetCastShadow(false);
	TracerMesh->SetRelativeLocation(FVector(-18.0f, 0.0f, 0.0f));
	TracerMesh->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
	TracerMesh->SetRelativeScale3D(FVector(0.012f, 0.012f, 0.44f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderTracerMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> EmissiveMaterial(TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));
	if (CylinderTracerMesh.Succeeded())
	{
		TracerMesh->SetStaticMesh(CylinderTracerMesh.Object);
	}
	if (EmissiveMaterial.Succeeded())
	{
		if (UMaterialInstanceDynamic* TracerMaterial = UMaterialInstanceDynamic::Create(EmissiveMaterial.Object, this))
		{
			TracerMaterial->SetVectorParameterValue(
				TEXT("Color"), FLinearColor(TracerColor.R * 18.0f, TracerColor.G * 14.0f, TracerColor.B * 6.0f, 1.0f));
			TracerMesh->SetMaterial(0, TracerMaterial);
		}
	}

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->SetUpdatedComponent(Collision);
	ProjectileMovement->InitialSpeed = 30000.0f;
	ProjectileMovement->MaxSpeed = 30000.0f;
	ProjectileMovement->ProjectileGravityScale = 0.0f;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bShouldBounce = false;
	ProjectileMovement->bSweepCollision = true;
	ProjectileMovement->bForceSubStepping = true;
	ProjectileMovement->MaxSimulationTimeStep = 0.016f;
	ProjectileMovement->MaxSimulationIterations = 8;
	Collision->OnComponentHit.AddDynamic(this, &ACountyProjectile::HandleProjectileHit);
}

void ACountyProjectile::BeginPlay()
{
	Super::BeginPlay();
	SpawnLocation = GetActorLocation();
}

void ACountyProjectile::InitializeProjectile(
	AActor* InDamageInstigator,
	AActor* InDamageCauser,
	UCountyFirearmDefinition* InDefinition,
	const int32 InBaseDamage,
	const float InEffectiveRangeCm,
	const float InMinimumDamageScale,
	const float InGravityScale,
	const float InLifetimeSeconds,
	const float InInitialSpeedCmPerSecond,
	const FVector& Direction)
{
	DamageInstigator = InDamageInstigator;
	DamageCauser = InDamageCauser;
	WeaponDefinition = InDefinition;
	if (TracerMesh && InDefinition)
	{
		TracerColor = InDefinition->TracerColor;
		if (UMaterialInstanceDynamic* TracerMaterial = Cast<UMaterialInstanceDynamic>(TracerMesh->GetMaterial(0)))
		{
			TracerMaterial->SetVectorParameterValue(
				TEXT("Color"), FLinearColor(TracerColor.R * 14.0f, TracerColor.G * 14.0f, TracerColor.B * 14.0f, 1.0f));
		}
	}
	BaseDamage = FMath::Max(1, InBaseDamage);
	EffectiveRangeCm = FMath::Max(100.0f, InEffectiveRangeCm);
	MinimumDamageScale = FMath::Clamp(InMinimumDamageScale, 0.0f, 1.0f);
	ProjectileMovement->ProjectileGravityScale = FMath::Clamp(InGravityScale, 0.0f, 2.0f);
	ProjectileMovement->InitialSpeed = FMath::Max(1000.0f, InInitialSpeedCmPerSecond);
	ProjectileMovement->MaxSpeed = ProjectileMovement->InitialSpeed;
	ProjectileMovement->bForceSubStepping = ProjectileMovement->ProjectileGravityScale > 0.0f;
	ProjectileMovement->Velocity = Direction.GetSafeNormal() * ProjectileMovement->InitialSpeed;
	SetLifeSpan(FMath::Clamp(InLifetimeSeconds, 0.1f, 30.0f));
	SpawnLocation = GetActorLocation();
	if (AActor* InstigatorActor = InDamageInstigator)
	{
		Collision->IgnoreActorWhenMoving(InstigatorActor, true);
	}
	if (AActor* CauserActor = InDamageCauser)
	{
		Collision->IgnoreActorWhenMoving(CauserActor, true);
	}
}

float ACountyProjectile::GetDistanceTravelledCm() const
{
	return FVector::Distance(SpawnLocation, GetActorLocation());
}

void ACountyProjectile::HandleProjectileHit(
	UPrimitiveComponent* HitComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComponent,
	FVector NormalImpulse,
	const FHitResult& Hit)
{
	if (bHasImpacted || !HasAuthority())
	{
		return;
	}
	bHasImpacted = true;
	const FVector HitDirection = (Hit.TraceEnd - Hit.TraceStart).GetSafeNormal(UE_SMALL_NUMBER, GetActorForwardVector());
	ProjectileMovement->StopMovementImmediately();
	ProjectileMovement->Deactivate();
	Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	const UCountyCombatLifeComponent* Life = IsValid(OtherActor)
		? OtherActor->FindComponentByClass<UCountyCombatLifeComponent>() : nullptr;
	USkeletalMeshComponent* BodyMesh = Life ? UCountyCombatLifeComponent::FindBodyMesh(OtherActor) : nullptr;
	const bool bCharacterHit = BodyMesh && OtherComponent == BodyMesh
		&& BodyMesh->GetBoneIndex(Hit.BoneName) != INDEX_NONE;
	// Only the visible body can resolve a character hit. Movement capsules and
	// interaction bounds are not authoritative hit surfaces.
	if (Life && !bCharacterHit)
	{
		Destroy();
		return;
	}

	EPhysicalSurface ImpactSurface = Hit.PhysMaterial.IsValid()
		? UPhysicalMaterial::DetermineSurfaceType(Hit.PhysMaterial.Get())
		: SurfaceType_Default;
	if (bCharacterHit)
	{
		ImpactSurface = SurfaceType8;
	}
	else if (IsValid(OtherActor) && OtherActor->Implements<UCountyVehicleInterface>())
	{
		ImpactSurface = SurfaceType9;
	}

	// Store the coordinate before a fatal damage callback can change the pose.
	FVector BonePoint = FVector::ZeroVector;
	FVector BoneNormal = FVector::ZeroVector;
	if (bCharacterHit)
	{
		const FTransform Bone = BodyMesh->GetSocketTransform(Hit.BoneName);
		BonePoint = Bone.InverseTransformPosition(Hit.ImpactPoint);
		BoneNormal = Bone.InverseTransformVectorNoScale(Hit.ImpactNormal);
	}

	int32 AppliedDamage = 0;
	bool bKilledTarget = false;
	if (IsValid(OtherActor) && OtherActor != DamageInstigator.Get() && OtherActor != DamageCauser.Get())
	{
		if (UCountyHealthComponent* Health = OtherActor->FindComponentByClass<UCountyHealthComponent>())
		{
			const APawn* InstigatorPawn = Cast<APawn>(DamageInstigator.Get());
			const APlayerController* InstigatorPlayer = Cast<APlayerController>(DamageInstigator.Get());
			if (!InstigatorPlayer && InstigatorPawn)
			{
				InstigatorPlayer = Cast<APlayerController>(InstigatorPawn->GetController());
			}
			const APawn* TargetPawn = Cast<APawn>(OtherActor);
			const bool bBlockedByDefaultPvPPolicy = InstigatorPlayer && TargetPawn && TargetPawn->IsPlayerControlled()
				&& !Health->AllowsPlayerVersusPlayerDamage();
			if (!bBlockedByDefaultPvPPolicy)
			{
				const float DistanceCm = FVector::Distance(SpawnLocation, Hit.ImpactPoint);
				const float PracticalRange = FMath::Max(1.0f, EffectiveRangeCm);
				const float Falloff = FMath::Clamp((DistanceCm - PracticalRange) / PracticalRange, 0.0f, 1.0f);
				const int32 Damage = FMath::Max(1, FMath::RoundToInt(static_cast<float>(BaseDamage)
					* FMath::Lerp(1.0f, MinimumDamageScale, Falloff)));

				FCountyDamageEvent DamageEvent;
				DamageEvent.DamageAmount = Damage;
				DamageEvent.Category = ECountyDamageCategory::Projectile;
				DamageEvent.DamageInstigator = DamageInstigator.Get();
				DamageEvent.DamageCauser = DamageCauser.Get();
				DamageEvent.HitLocation = Hit.ImpactPoint;
				DamageEvent.HitDirection = HitDirection;
				DamageEvent.HitComponent = OtherComponent;
				DamageEvent.HitBone = Hit.BoneName;
				DamageEvent.ImpactSurface = ToCountyImpactSurface(ImpactSurface);
				const int32 HealthBefore = Health->GetCurrentHealth();
				if (Health->ApplyDamage(DamageEvent))
				{
					AppliedDamage = HealthBefore - Health->GetCurrentHealth();
					bKilledTarget = Health->IsDead();
				}
			}
		}
	}

	const bool bShowTracer = WeaponDefinition && WeaponDefinition->ProjectilesPerShot > 1;
	MulticastImpactEffects(SpawnLocation, TracerColor, Hit, static_cast<uint8>(ImpactSurface),
		OtherActor, BonePoint, BoneNormal, DamageInstigator.Get(), AppliedDamage, bKilledTarget, bShowTracer);
	SetActorHiddenInGame(true);
	SetLifeSpan(0.2f);
}

void ACountyProjectile::MulticastImpactEffects_Implementation(
	FVector TraceStart,
	FLinearColor InTracerColor,
	FHitResult Hit,
	const uint8 SurfaceTypeValue,
	AActor* ImpactActor,
	FVector_NetQuantize10 BonePoint,
	FVector_NetQuantizeNormal BoneNormal,
	AActor* HitInstigator,
	const int32 AppliedDamage,
	const bool bKilledTarget,
	const bool bShowTracer)
{
	if (TracerMesh)
	{
		TracerMesh->SetVisibility(false);
	}
	if (!GetWorld() || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	UCountyCombatSubsystem* CombatSubsystem = GetWorld()->GetSubsystem<UCountyCombatSubsystem>();
	if (!CombatSubsystem)
	{
		return;
	}
	if (bShowTracer)
	{
		CombatSubsystem->SpawnBulletTracerTrail(TraceStart, Hit.ImpactPoint, InTracerColor, 0.09f);
	}

	const EPhysicalSurface Surface = static_cast<EPhysicalSurface>(SurfaceTypeValue);
	bool bCanPresent = true;
	if (Surface == SurfaceType8)
	{
		USkeletalMeshComponent* Mesh = UCountyCombatLifeComponent::FindBodyMesh(ImpactActor);
		bCanPresent = AppliedDamage > 0 && Mesh && Mesh->GetBoneIndex(Hit.BoneName) != INDEX_NONE;
		if (bCanPresent)
		{
			const FTransform Bone = Mesh->GetSocketTransform(Hit.BoneName);
			Hit.Component = Mesh;
			Hit.ImpactPoint = Bone.TransformPosition(BonePoint);
			Hit.ImpactNormal = Bone.TransformVectorNoScale(BoneNormal).GetSafeNormal();
			if (!bKilledTarget)
			{
				if (UCountyCombatLifeComponent* Life = ImpactActor->FindComponentByClass<UCountyCombatLifeComponent>())
				{
					Life->PresentHitReaction();
				}
			}
		}
	}
	if (bCanPresent)
	{
		const ACountyFirearm* Weapon = Cast<ACountyFirearm>(GetOwner());
		const UCountyFirearmDefinition* Definition = WeaponDefinition ? WeaponDefinition.Get()
			: (Weapon ? Weapon->GetDefinition() : nullptr);
		CombatSubsystem->SpawnImpactEffectsForSurface(Hit, Definition, Surface);
	}
	CombatSubsystem->BroadcastHitFeedback(HitInstigator, AppliedDamage, bKilledTarget);
}

