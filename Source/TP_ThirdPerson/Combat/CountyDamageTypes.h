// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CountyDamageTypes.generated.h"

class AActor;
class UPrimitiveComponent;

UENUM(BlueprintType)
enum class ECountyDamageCategory : uint8
{
	Unknown,
	Projectile,
	Fall,
	VehicleCollision,
	Environment,
	Fire,
	Machinery,
	Melee
};

UENUM(BlueprintType)
enum class ECountyCharacterHitRegion : uint8
{
	Head,
	Torso,
	Arms,
	Legs
};

UENUM(BlueprintType)
enum class ECountyImpactSurface : uint8
{
	Unknown,
	Default,
	Metal,
	Concrete,
	Wood,
	Dirt,
	Grass,
	Glass,
	Paper,
	Character,
	Vehicle
};

/** Context for one authoritative health change caused by damage. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyDamageEvent
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Damage", meta=(ClampMin="0"))
	int32 DamageAmount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Damage", meta=(ClampMin="0"))
	int32 AppliedDamage = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Damage")
	ECountyDamageCategory Category = ECountyDamageCategory::Unknown;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Damage")
	TObjectPtr<AActor> DamageInstigator = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Damage")
	TObjectPtr<AActor> DamageCauser = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Damage")
	FVector HitLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Damage")
	FVector HitDirection = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Damage")
	TObjectPtr<UPrimitiveComponent> HitComponent = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Damage")
	FName HitBone = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Damage")
	ECountyImpactSurface ImpactSurface = ECountyImpactSurface::Unknown;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Damage")
	ECountyCharacterHitRegion HitRegion = ECountyCharacterHitRegion::Torso;

	/** Monotonic world time when available, or process time for actors without a world. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Damage")
	double TimestampSeconds = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Damage")
	bool bRestoredFromSave = false;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyHealthChange
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Health")
	int32 PreviousHealth = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Health")
	int32 CurrentHealth = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Health")
	int32 MaximumHealth = 0;
};
