// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyProjectile.h"

#include "Combat/CountyCombatSubsystem.h"
#include "Combat/CountyDamageTypes.h"
#include "Combat/CountyFirearmDefinition.h"
#include "Combat/CountyHealthComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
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
	ProjectileMovement->StopMovementImmediately();
	ProjectileMovement->Deactivate();
	Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	int32 AppliedDamage = 0;
	bool bKilledTarget = false;
	const EPhysicalSurface ImpactSurface = Hit.PhysMaterial.IsValid()
		? UPhysicalMaterial::DetermineSurfaceType(Hit.PhysMaterial.Get())
		: SurfaceType_Default;
	if (HitComponent && HitComponent->IsSimulatingPhysics())
	{
		const FVector ImpulseDir = ProjectileMovement->Velocity.GetSafeNormal();
		HitComponent->AddImpulseAtLocation(ImpulseDir * FMath::Clamp(static_cast<float>(BaseDamage) * 28.0f, 250.0f, 4500.0f), Hit.ImpactPoint);
	}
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
			const ACharacter* TargetCharacter = Cast<ACharacter>(OtherActor);
			const APlayerController* TargetPlayer = TargetCharacter
				? Cast<APlayerController>(TargetCharacter->GetController())
				: nullptr;
			const bool bBlockedByDefaultPvPPolicy = InstigatorPlayer && TargetPlayer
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
				DamageEvent.HitDirection = ProjectileMovement->Velocity.GetSafeNormal();
				DamageEvent.HitComponent = Hit.GetComponent();
				DamageEvent.HitBone = Hit.BoneName;
				DamageEvent.ImpactSurface = ToCountyImpactSurface(ImpactSurface);
				const int32 HealthBefore = Health->GetCurrentHealth();
				if (Health->ApplyDamage(DamageEvent))
				{
					AppliedDamage = FMath::Max(1, HealthBefore - Health->GetCurrentHealth());
					bKilledTarget = Health->IsDead();
				}
			}
		}
	}

	MulticastImpactEffects(SpawnLocation, TracerColor, Hit, static_cast<uint8>(ImpactSurface),
		DamageInstigator.Get(), AppliedDamage, bKilledTarget);
	Destroy();
}

void ACountyProjectile::MulticastImpactEffects_Implementation(
	FVector TraceStart,
	FLinearColor InTracerColor,
	FHitResult Hit,
	const uint8 SurfaceTypeValue,
	AActor* HitInstigator,
	const int32 AppliedDamage,
	const bool bKilledTarget)
{
	if (UCountyCombatSubsystem* CombatSubsystem = GetWorld()->GetSubsystem<UCountyCombatSubsystem>())
	{
		if (WeaponDefinition && WeaponDefinition->ProjectilesPerShot > 1)
		{
			const FVector TraceEnd = Hit.bBlockingHit ? FVector(Hit.ImpactPoint) : GetActorLocation();
			CombatSubsystem->SpawnBulletTracerTrail(TraceStart, TraceEnd, InTracerColor, 0.16f);
		}
		CombatSubsystem->SpawnImpactEffectsForSurface(
			Hit, WeaponDefinition, static_cast<EPhysicalSurface>(SurfaceTypeValue));
		CombatSubsystem->BroadcastHitFeedback(HitInstigator, AppliedDamage, bKilledTarget);
	}
}

