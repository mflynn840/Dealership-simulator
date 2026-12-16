// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyFirearmDefinition.h"

#include "Engine/StaticMesh.h"

int32 UCountyFirearmDefinition::GetDamageAtDistance(const float DistanceCm) const
{
	const float PracticalRange = FMath::Max(1.0f, EffectiveRangeCm);
	const float BeyondRange = FMath::Max(0.0f, DistanceCm - PracticalRange);
	const float FalloffProgress = FMath::Clamp(BeyondRange / PracticalRange, 0.0f, 1.0f);
	const float Scale = FMath::Lerp(1.0f, FMath::Clamp(MinimumDamageScaleBeyondEffectiveRange, 0.0f, 1.0f), FalloffProgress);
	return FMath::Max(1, FMath::RoundToInt(static_cast<float>(FMath::Max(1, BaseDamage)) * Scale));
}

float UCountyFirearmDefinition::GetSpreadDegrees(const bool bAiming, const bool bMoving, const int32 ShotsFiredThisTrigger) const
{
	float Spread = FMath::Max(0.0f, BaseSpreadDegrees);
	if (bMoving)
	{
		Spread += FMath::Max(0.0f, MovingSpreadDegrees);
	}
	if (bAiming)
	{
		Spread *= FMath::Clamp(AimedSpreadScale, 0.0f, 1.0f);
	}
	Spread += FMath::Max(0, ShotsFiredThisTrigger) * FMath::Max(0.0f, SustainedFireSpreadPerShotDegrees);
	return Spread;
}

const FCountySurfaceImpactEffect* UCountyFirearmDefinition::FindImpactEffect(const EPhysicalSurface Surface) const
{
	const FCountySurfaceImpactEffect* Fallback = nullptr;
	for (const FCountySurfaceImpactEffect& Effect : SurfaceImpactEffects)
	{
		if (Effect.Surface.GetValue() == Surface)
		{
			return &Effect;
		}
		if (Effect.Surface.GetValue() == SurfaceType_Default)
		{
			Fallback = &Effect;
		}
	}
	return Fallback;
}

bool UCountyFirearmDefinition::IsDefinitionValid() const
{
	return !DefinitionId.IsNone()
		&& !DisplayName.IsEmpty()
		&& !AmmunitionType.IsNone()
		&& MagazineCapacity > 0
		&& FireIntervalSeconds >= 0.05f
		&& ReloadDurationSeconds > 0.0f
		&& BaseDamage > 0
		&& ProjectileSpeedCmPerSecond > 0.0f
		&& ProjectileLifetimeSeconds > 0.0f
		&& EffectiveRangeCm > 0.0f
		&& FMath::IsFinite(FirstPersonSightDistanceCm)
		&& FirstPersonSightDistanceCm >= 40.0f
		&& FirstPersonSightDistanceCm <= 150.0f
		&& !FirstPersonHipGripOffset.ContainsNaN()
		&& ProjectilesPerShot > 0
		&& !AvailableFireModes.IsEmpty();
}

bool UCountyFirearmDefinition::HasValidPresentation() const
{
	if (!WorldMesh || !EquippedMesh || WorldMeshScale <= 0.0f || FirstPersonWeaponScale <= 0.0f)
	{
		return false;
	}

	const FBox Bounds = WorldMesh->GetBoundingBox();
	return Bounds.IsValid
		&& Bounds.IsInsideOrOn(MuzzleTransform.GetLocation())
		&& Bounds.ExpandBy(FVector(0.0f, 0.0f, 3.0f)).IsInsideOrOn(SightAlignmentTransform.GetLocation())
		&& Bounds.IsInsideOrOn(RightHandGripTransform.GetLocation())
		&& (!bUseSupportHand || Bounds.IsInsideOrOn(LeftHandGripTransform.GetLocation()))
		&& MuzzleTransform.GetLocation().X > 0.0f;
}

