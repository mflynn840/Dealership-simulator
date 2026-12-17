// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CountyProjectile.generated.h"

class UCountyFirearmDefinition;
class USphereComponent;
class UProjectileMovementComponent;
class UStaticMeshComponent;

/** Swept, authority-spawned training projectile. */
UCLASS()
class TP_THIRDPERSON_API ACountyProjectile : public AActor
{
	GENERATED_BODY()

public:
	ACountyProjectile();

	void InitializeProjectile(
		AActor* InDamageInstigator,
		AActor* InDamageCauser,
		UCountyFirearmDefinition* InDefinition,
		int32 InBaseDamage,
		float InEffectiveRangeCm,
		float InMinimumDamageScale,
		float InGravityScale,
		float InLifetimeSeconds,
		float InInitialSpeedCmPerSecond,
		const FVector& Direction);

	UFUNCTION(BlueprintPure, Category="Projectile")
	float GetDistanceTravelledCm() const;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UStaticMeshComponent> TracerMesh;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Projectile", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UCountyFirearmDefinition> WeaponDefinition;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Projectile", meta=(AllowPrivateAccess="true"))
	int32 BaseDamage = 20;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Projectile", meta=(AllowPrivateAccess="true"))
	float EffectiveRangeCm = 5000.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Projectile", meta=(AllowPrivateAccess="true"))
	float MinimumDamageScale = 0.35f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Projectile", meta=(AllowPrivateAccess="true"))
	FVector SpawnLocation = FVector::ZeroVector;

	TWeakObjectPtr<AActor> DamageInstigator;
	TWeakObjectPtr<AActor> DamageCauser;
	FLinearColor TracerColor = FLinearColor(1.0f, 0.72f, 0.28f, 1.0f);
	bool bHasImpacted = false;

	UFUNCTION()
	void HandleProjectileHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent,
		FVector NormalImpulse, const FHitResult& Hit);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastImpactEffects(FVector TraceStart, FLinearColor InTracerColor, FHitResult Hit, uint8 SurfaceTypeValue,
		AActor* ImpactActor, FVector_NetQuantize10 BonePoint, FVector_NetQuantizeNormal BoneNormal,
		AActor* HitInstigator, int32 AppliedDamage, bool bKilledTarget, bool bShowTracer);
};

