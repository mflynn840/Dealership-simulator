// Copyright Epic Games, Inc. All Rights Reserved.

// Authoritative fall damage for the on-foot character. The movement
// component's landing velocity is the only input; no client-reported distance
// is trusted. Tuning is data-driven on the character so designers can set
// safe/damaging/lethal boundaries per the testing spec.

#pragma once

#include "CoreMinimal.h"
#include "CountyFallDamagePolicy.generated.h"

/** Data-driven fall damage boundaries in cm/s landing speed. */
USTRUCT(BlueprintType)
struct FCountyFallDamagePolicy
{
	GENERATED_BODY()

	/** Landings slower than this are harmless. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fall Damage", meta=(ClampMin="0.0", Units="cm/s"))
	float SafeLandingSpeedCmS = 900.0f;

	/** Landings at or above this speed apply lethal damage. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fall Damage", meta=(ClampMin="0.0", Units="cm/s"))
	float LethalLandingSpeedCmS = 2400.0f;

	/** Damage applied just above the safe threshold. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fall Damage", meta=(ClampMin="0.0"))
	float DamageAtSafeSpeed = 15.0f;

	/** Damage applied at the lethal threshold. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fall Damage", meta=(ClampMin="0.0"))
	float DamageAtLethalSpeed = 100.0f;

	/**
	 * Pure fall-damage function shared by server simulation and tests.
	 * Returns false within the safe band; scales linearly from the safe
	 * threshold to lethal, clamping above it.
	 */
	bool ComputeDamage(const float LandingSpeedCmS, float& OutDamage) const
	{
		OutDamage = 0.0f;
		if (LandingSpeedCmS <= SafeLandingSpeedCmS)
		{
			return false;
		}
		if (LandingSpeedCmS >= LethalLandingSpeedCmS)
		{
			OutDamage = DamageAtLethalSpeed;
			return true;
		}
		const float Span = LethalLandingSpeedCmS - SafeLandingSpeedCmS;
		if (Span <= 0.0f)
		{
			OutDamage = DamageAtLethalSpeed;
			return true;
		}
		const float Alpha = (LandingSpeedCmS - SafeLandingSpeedCmS) / Span;
		OutDamage = DamageAtSafeSpeed + Alpha * (DamageAtLethalSpeed - DamageAtSafeSpeed);
		return true;
	}
};
