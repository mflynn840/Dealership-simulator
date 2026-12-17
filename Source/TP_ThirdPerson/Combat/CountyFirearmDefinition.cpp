// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyFirearmDefinition.h"

#include "Animation/AnimSequenceBase.h"
#include "Engine/StaticMesh.h"
#include "UObject/UObjectGlobals.h"

namespace
{
	FString OpticName(const ECountyOpticAttachment Optic)
	{
		switch (Optic)
		{
		case ECountyOpticAttachment::RedDot: return TEXT("Red Dot");
		case ECountyOpticAttachment::HoloSight: return TEXT("Holo Sight");
		case ECountyOpticAttachment::TacticalScope2x: return TEXT("2x Scope");
		case ECountyOpticAttachment::LongRangeScope4x: return TEXT("4x Scope");
		default: return TEXT("Iron Sights");
		}
	}

	FString MuzzleName(const ECountyMuzzleAttachment Muzzle)
	{
		switch (Muzzle)
		{
		case ECountyMuzzleAttachment::Suppressor: return TEXT("Suppressor");
		case ECountyMuzzleAttachment::Compensator: return TEXT("Compensator");
		case ECountyMuzzleAttachment::HeavyChoke: return TEXT("Heavy Choke");
		default: return TEXT("Std Muzzle");
		}
	}

	FString UnderbarrelName(const ECountyUnderbarrelAttachment Under)
	{
		switch (Under)
		{
		case ECountyUnderbarrelAttachment::VerticalGrip: return TEXT("Vert Grip");
		case ECountyUnderbarrelAttachment::TacticalLaser: return TEXT("Laser");
		default: return TEXT("No Grip");
		}
	}

	FString MagName(const ECountyMagazineAttachment Mag)
	{
		switch (Mag)
		{
		case ECountyMagazineAttachment::ExtendedMag: return TEXT("Ext Mag");
		case ECountyMagazineAttachment::QuickDrawMag: return TEXT("Quick Mag");
		default: return TEXT("Std Mag");
		}
	}
}

FString FCountyWeaponAttachmentLoadout::GetSummaryText() const
{
	return FString::Printf(TEXT("%s · %s · %s · %s"),
		*OpticName(Optic), *MuzzleName(Muzzle), *UnderbarrelName(Underbarrel), *MagName(Magazine));
}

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

float UCountyFirearmDefinition::GetModifiedSpreadDegrees(
	const bool bAiming,
	const bool bMoving,
	const int32 ShotsFiredThisTrigger,
	const FCountyWeaponAttachmentLoadout& Attachments) const
{
	float Base = FMath::Max(0.0f, BaseSpreadDegrees);
	if (Attachments.Muzzle == ECountyMuzzleAttachment::HeavyChoke)
	{
		Base *= 0.65f;
	}
	else if (Attachments.Muzzle == ECountyMuzzleAttachment::Suppressor)
	{
		Base *= 0.92f;
	}
	float MovePenalty = FMath::Max(0.0f, MovingSpreadDegrees);
	if (Attachments.Underbarrel == ECountyUnderbarrelAttachment::VerticalGrip)
	{
		MovePenalty *= 0.72f;
	}
	float Spread = Base + (bMoving ? MovePenalty : 0.0f);
	if (!bAiming && Attachments.Underbarrel == ECountyUnderbarrelAttachment::TacticalLaser)
	{
		Spread *= 0.75f;
	}
	if (bAiming)
	{
		float AimScale = FMath::Clamp(AimedSpreadScale, 0.0f, 1.0f);
		if (Attachments.Optic != ECountyOpticAttachment::None)
		{
			AimScale *= 0.85f;
		}
		Spread *= AimScale;
	}
	float Sustained = FMath::Max(0.0f, SustainedFireSpreadPerShotDegrees);
	if (Attachments.Muzzle == ECountyMuzzleAttachment::Compensator)
	{
		Sustained *= 0.74f;
	}
	Spread += FMath::Max(0, ShotsFiredThisTrigger) * Sustained;
	return Spread;
}

int32 UCountyFirearmDefinition::GetModifiedMagazineCapacity(const FCountyWeaponAttachmentLoadout& Attachments) const
{
	const int32 BaseCap = FMath::Max(1, MagazineCapacity);
	if (Attachments.Magazine == ECountyMagazineAttachment::ExtendedMag)
	{
		return FMath::Max(BaseCap + 2, FMath::RoundToInt(BaseCap * 1.40f));
	}
	return BaseCap;
}

float UCountyFirearmDefinition::GetModifiedReloadDuration(const FCountyWeaponAttachmentLoadout& Attachments) const
{
	const float BaseReload = FMath::Max(0.25f, ReloadDurationSeconds);
	switch (Attachments.Magazine)
	{
	case ECountyMagazineAttachment::ExtendedMag: return BaseReload * 1.15f;
	case ECountyMagazineAttachment::QuickDrawMag: return FMath::Max(0.45f, BaseReload * 0.72f);
	default: return BaseReload;
	}
}

float UCountyFirearmDefinition::GetModifiedRecoilPitch(const FCountyWeaponAttachmentLoadout& Attachments) const
{
	float Pitch = FMath::Max(0.0f, RecoilPitchDegrees);
	if (Attachments.Muzzle == ECountyMuzzleAttachment::Compensator) Pitch *= 0.72f;
	else if (Attachments.Muzzle == ECountyMuzzleAttachment::Suppressor) Pitch *= 0.85f;
	if (Attachments.Underbarrel == ECountyUnderbarrelAttachment::VerticalGrip) Pitch *= 0.78f;
	return Pitch;
}

float UCountyFirearmDefinition::GetModifiedRecoilYaw(const FCountyWeaponAttachmentLoadout& Attachments) const
{
	float Yaw = FMath::Max(0.0f, RecoilYawDegrees);
	if (Attachments.Muzzle == ECountyMuzzleAttachment::Compensator) Yaw *= 0.70f;
	if (Attachments.Underbarrel == ECountyUnderbarrelAttachment::VerticalGrip) Yaw *= 0.75f;
	return Yaw;
}

float UCountyFirearmDefinition::GetModifiedNoiseRangeCm(const FCountyWeaponAttachmentLoadout& Attachments) const
{
	const float BaseNoise = Category == ECountyFirearmCategory::Handgun ? 9500.0f : 13500.0f;
	return Attachments.Muzzle == ECountyMuzzleAttachment::Suppressor ? BaseNoise * 0.35f : BaseNoise;
}

float UCountyFirearmDefinition::GetModifiedScopeMagnification(const FCountyWeaponAttachmentLoadout& Attachments) const
{
	float Mag = FMath::Max(1.0f, ScopeMagnification);
	switch (Attachments.Optic)
	{
	case ECountyOpticAttachment::RedDot: return FMath::Max(Mag, 1.25f);
	case ECountyOpticAttachment::HoloSight: return FMath::Max(Mag, 1.45f);
	case ECountyOpticAttachment::TacticalScope2x: return FMath::Max(Mag, 2.2f);
	case ECountyOpticAttachment::LongRangeScope4x: return FMath::Max(Mag, 4.0f);
	default: return Mag;
	}
}

float UCountyFirearmDefinition::GetModifiedAimedFieldOfView(const FCountyWeaponAttachmentLoadout& Attachments) const
{
	if (Attachments.Optic == ECountyOpticAttachment::LongRangeScope4x) return 58.0f;
	if (Attachments.Optic == ECountyOpticAttachment::TacticalScope2x) return 62.0f;
	return FMath::Clamp(AimedFieldOfView, 35.0f, 95.0f);
}

float UCountyFirearmDefinition::GetBulletHoleSizeCm() const
{
	switch (Category)
	{
	case ECountyFirearmCategory::Shotgun: return ProjectilesPerShot > 1 ? 1.2f : 2.3f;
	case ECountyFirearmCategory::ScopedRifle: return 2.2f;
	case ECountyFirearmCategory::Rifle: return 1.9f;
	case ECountyFirearmCategory::AutomaticRifle: return 1.6f;
	case ECountyFirearmCategory::Handgun:
	default: return 1.5f;
	}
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
	if (!WorldMesh || !EquippedMesh || !FMath::IsFinite(WorldMeshScale) || WorldMeshScale <= 0.0f
		|| !FMath::IsFinite(FirstPersonWeaponScale) || FirstPersonWeaponScale <= 0.0f)
	{
		return false;
	}

	const FBox WorldBounds = WorldMesh->GetBoundingBox();
	const FBox EquippedBounds = EquippedMesh->GetBoundingBox();
	const float WorldLengthCm = WorldBounds.GetSize().X * WorldMeshScale;
	return WorldBounds.IsValid && EquippedBounds.IsValid && WorldLengthCm >= 10.0f && WorldLengthCm <= 180.0f
		&& MuzzleTransform.GetLocation().X > 0.0f
		&& EquippedBounds.IsInsideOrOn(MuzzleTransform.GetLocation())
		&& EquippedBounds.ExpandBy(FVector(0.0f, 0.0f, 3.0f)).IsInsideOrOn(SightAlignmentTransform.GetLocation())
		&& EquippedBounds.IsInsideOrOn(RightHandGripTransform.GetLocation())
		&& (!bUseSupportHand || EquippedBounds.IsInsideOrOn(LeftHandGripTransform.GetLocation()));
}

const TArray<FCountyWeaponCatalogEntry>& UCountyFirearmDefinition::GetCountyArsenalCatalog()
{
	static TArray<FCountyWeaponCatalogEntry> Catalog;
	if (Catalog.IsEmpty())
	{
		auto AddEntry = [&](
			const TCHAR* Id,
			const TCHAR* Name,
			const ECountyWeaponFamily Family,
			const ECountyFirearmCategory Cat,
			const TCHAR* BaseAsset,
			const TCHAR* AmmoType,
			const int32 Dmg,
			const int32 Pellets,
			const int32 Mag,
			const int32 Reserve,
			const float Interval,
			const float Reload,
			const float Spread,
			const float MoveSpread,
			const float AimScale,
			const float SustainedSpread,
			const float Pitch,
			const float Yaw,
			const float Speed,
			const float Gravity,
			const float Range,
			const bool bFullAuto,
			const float ScopeMag,
			const float ScaleMult,
			const int32 PriceCents,
			const ECountyOpticAttachment DefOptic = ECountyOpticAttachment::None,
			const ECountyMuzzleAttachment DefMuzzle = ECountyMuzzleAttachment::None,
			const ECountyUnderbarrelAttachment DefUnder = ECountyUnderbarrelAttachment::None,
			const ECountyMagazineAttachment DefMag = ECountyMagazineAttachment::Standard)
		{
			FCountyWeaponCatalogEntry E;
			E.WeaponId = FName(Id);
			E.DisplayName = FText::FromString(Name);
			E.Family = Family;
			E.Category = Cat;
			E.BaseAssetPath = BaseAsset;
			E.AmmunitionType = FName(AmmoType);
			E.BaseDamage = Dmg;
			E.ProjectilesPerShot = Pellets;
			E.MagazineCapacity = Mag;
			E.StartingReserveAmmo = Reserve;
			E.FireIntervalSeconds = Interval;
			E.ReloadDurationSeconds = Reload;
			E.BaseSpreadDegrees = Spread;
			E.MovingSpreadDegrees = MoveSpread;
			E.AimedSpreadScale = AimScale;
			E.SustainedFireSpreadPerShotDegrees = SustainedSpread;
			E.RecoilPitchDegrees = Pitch;
			E.RecoilYawDegrees = Yaw;
			E.ProjectileSpeedCmPerSecond = Speed;
			E.ProjectileGravityScale = Gravity;
			E.EffectiveRangeCm = Range;
			E.bSupportsFullAuto = bFullAuto;
			E.ScopeMagnification = ScopeMag;
			E.MeshScaleMultiplier = ScaleMult;
			E.PriceCents = PriceCents;
			E.DefaultAttachments.Optic = DefOptic;
			E.DefaultAttachments.Muzzle = DefMuzzle;
			E.DefaultAttachments.Underbarrel = DefUnder;
			E.DefaultAttachments.Magazine = DefMag;
			Catalog.Add(E);
		};

		const TCHAR* PistolAsset = TEXT("/Game/County/Combat/Weapons/DA_TrainingHandgun.DA_TrainingHandgun");
		const TCHAR* ShotgunAsset = TEXT("/Game/County/Combat/Weapons/DA_TrainingShotgun.DA_TrainingShotgun");
		const TCHAR* SmgAsset = TEXT("/Game/County/Combat/Weapons/DA_TrainingAutomaticRifle.DA_TrainingAutomaticRifle");
		const TCHAR* RifleAsset = TEXT("/Game/County/Combat/Weapons/DA_TrainingRifle.DA_TrainingRifle");
		const TCHAR* ScopedAsset = TEXT("/Game/County/Combat/Weapons/DA_TrainingScopedRifle.DA_TrainingScopedRifle");

		// 1. Handguns (5)
		AddEntry(TEXT("pistol_service_9mm"), TEXT("County Service 9mm"), ECountyWeaponFamily::Handgun, ECountyFirearmCategory::Handgun,
			PistolAsset, TEXT("training.pistol"), 24, 1, 15, 75, 0.20f, 1.35f, 1.15f, 0.90f, 0.35f, 0.12f, 1.0f, 0.30f, 34000.0f, 0.06f, 3200.0f, false, 1.0f, 1.0f, 45000);
		AddEntry(TEXT("pistol_compact_380"), TEXT("Compact .380 Pocket"), ECountyWeaponFamily::Handgun, ECountyFirearmCategory::Handgun,
			PistolAsset, TEXT("training.pistol"), 19, 1, 10, 60, 0.16f, 1.15f, 1.45f, 0.65f, 0.42f, 0.15f, 0.85f, 0.28f, 30000.0f, 0.08f, 2400.0f, false, 1.0f, 0.84f, 32000);
		AddEntry(TEXT("pistol_tactical_45"), TEXT("Sheriff .45 Tactical"), ECountyWeaponFamily::Handgun, ECountyFirearmCategory::Handgun,
			PistolAsset, TEXT("training.pistol"), 32, 1, 10, 60, 0.25f, 1.50f, 1.05f, 1.00f, 0.30f, 0.16f, 1.55f, 0.45f, 32500.0f, 0.07f, 3600.0f, false, 1.0f, 1.06f, 68000,
			ECountyOpticAttachment::RedDot, ECountyMuzzleAttachment::Suppressor);
		AddEntry(TEXT("pistol_magnum_357"), TEXT("Deputy .357 Revolver"), ECountyWeaponFamily::Handgun, ECountyFirearmCategory::Handgun,
			PistolAsset, TEXT("training.pistol"), 48, 1, 6, 48, 0.42f, 2.05f, 0.70f, 1.25f, 0.22f, 0.25f, 2.60f, 0.65f, 41000.0f, 0.05f, 4800.0f, false, 1.0f, 1.12f, 89000);
		AddEntry(TEXT("pistol_auto_9mm"), TEXT("Viper Auto-9 Pistol"), ECountyWeaponFamily::Handgun, ECountyFirearmCategory::Handgun,
			PistolAsset, TEXT("training.pistol"), 17, 1, 20, 100, 0.085f, 1.55f, 2.20f, 1.40f, 0.50f, 0.22f, 1.10f, 0.55f, 31000.0f, 0.07f, 2500.0f, true, 1.0f, 1.02f, 95000,
			ECountyOpticAttachment::None, ECountyMuzzleAttachment::Compensator, ECountyUnderbarrelAttachment::None, ECountyMagazineAttachment::ExtendedMag);

		// 2. Shotguns (5)
		AddEntry(TEXT("shotgun_field_12g"), TEXT("12G Field Pump"), ECountyWeaponFamily::Shotgun, ECountyFirearmCategory::Shotgun,
			ShotgunAsset, TEXT("training.shell"), 12, 8, 6, 36, 0.78f, 2.05f, 6.20f, 2.20f, 0.62f, 0.25f, 3.20f, 0.90f, 22000.0f, 0.12f, 2000.0f, false, 1.0f, 1.0f, 65000);
		AddEntry(TEXT("shotgun_breacher_12g"), TEXT("12G Tactical Breacher"), ECountyWeaponFamily::Shotgun, ECountyFirearmCategory::Shotgun,
			ShotgunAsset, TEXT("training.shell"), 14, 8, 8, 40, 0.66f, 1.85f, 4.80f, 1.70f, 0.52f, 0.20f, 2.80f, 0.75f, 24000.0f, 0.10f, 2400.0f, false, 1.0f, 0.96f, 98000,
			ECountyOpticAttachment::RedDot, ECountyMuzzleAttachment::HeavyChoke, ECountyUnderbarrelAttachment::VerticalGrip);
		AddEntry(TEXT("shotgun_coach_double"), TEXT("Timber Coach 12G"), ECountyWeaponFamily::Shotgun, ECountyFirearmCategory::Shotgun,
			ShotgunAsset, TEXT("training.shell"), 15, 10, 2, 32, 0.28f, 1.75f, 7.20f, 2.40f, 0.65f, 0.40f, 4.10f, 1.15f, 21000.0f, 0.14f, 1700.0f, false, 1.0f, 0.92f, 54000);
		AddEntry(TEXT("shotgun_sport_semi"), TEXT("M4 Sport Semi-12G"), ECountyWeaponFamily::Shotgun, ECountyFirearmCategory::Shotgun,
			ShotgunAsset, TEXT("training.shell"), 11, 8, 7, 42, 0.31f, 2.15f, 5.40f, 2.10f, 0.58f, 0.35f, 2.50f, 0.80f, 23500.0f, 0.11f, 2200.0f, false, 1.0f, 1.04f, 132000,
			ECountyOpticAttachment::HoloSight);
		AddEntry(TEXT("shotgun_slug_carbine"), TEXT("12G Rifled Slugger"), ECountyWeaponFamily::Shotgun, ECountyFirearmCategory::Shotgun,
			ShotgunAsset, TEXT("training.shell"), 68, 1, 5, 30, 0.72f, 1.95f, 0.85f, 1.35f, 0.28f, 0.20f, 3.60f, 0.85f, 32000.0f, 0.09f, 5500.0f, false, 1.0f, 1.05f, 115000,
			ECountyOpticAttachment::TacticalScope2x);

		// 3. SMGs & Carbines (5)
		AddEntry(TEXT("smg_mp5_9mm"), TEXT("MP5 Patrol 9mm"), ECountyWeaponFamily::SMGCarbine, ECountyFirearmCategory::AutomaticRifle,
			SmgAsset, TEXT("training.auto"), 19, 1, 30, 120, 0.088f, 1.60f, 1.05f, 0.95f, 0.34f, 0.12f, 0.82f, 0.35f, 34000.0f, 0.06f, 5200.0f, true, 1.0f, 1.0f, 145000,
			ECountyOpticAttachment::HoloSight);
		AddEntry(TEXT("smg_micro_pdw"), TEXT("Vector PDW-45"), ECountyWeaponFamily::SMGCarbine, ECountyFirearmCategory::AutomaticRifle,
			SmgAsset, TEXT("training.auto"), 16, 1, 25, 125, 0.068f, 1.35f, 1.35f, 0.65f, 0.40f, 0.14f, 0.68f, 0.42f, 31000.0f, 0.07f, 4000.0f, true, 1.0f, 0.86f, 158000,
			ECountyOpticAttachment::RedDot, ECountyMuzzleAttachment::None, ECountyUnderbarrelAttachment::TacticalLaser, ECountyMagazineAttachment::QuickDrawMag);
		AddEntry(TEXT("smg_heavy_10mm"), TEXT("Enforcer 10mm SMG"), ECountyWeaponFamily::SMGCarbine, ECountyFirearmCategory::AutomaticRifle,
			SmgAsset, TEXT("training.auto"), 24, 1, 28, 112, 0.105f, 1.65f, 0.90f, 1.00f, 0.30f, 0.14f, 1.05f, 0.40f, 36000.0f, 0.06f, 5800.0f, true, 1.0f, 1.04f, 175000,
			ECountyOpticAttachment::RedDot, ECountyMuzzleAttachment::Suppressor);
		AddEntry(TEXT("carbine_m4_556"), TEXT("Patrol M4 Carbine"), ECountyWeaponFamily::SMGCarbine, ECountyFirearmCategory::AutomaticRifle,
			RifleAsset, TEXT("training.rifle"), 27, 1, 30, 120, 0.098f, 1.75f, 0.55f, 1.15f, 0.24f, 0.13f, 1.00f, 0.36f, 46000.0f, 0.04f, 8800.0f, true, 1.0f, 0.94f, 195000,
			ECountyOpticAttachment::HoloSight, ECountyMuzzleAttachment::Compensator, ECountyUnderbarrelAttachment::VerticalGrip);
		AddEntry(TEXT("carbine_saw_lmg"), TEXT("County Squad LMG"), ECountyWeaponFamily::SMGCarbine, ECountyFirearmCategory::AutomaticRifle,
			RifleAsset, TEXT("training.auto"), 26, 1, 60, 180, 0.095f, 2.85f, 1.20f, 2.10f, 0.36f, 0.10f, 1.25f, 0.52f, 45000.0f, 0.05f, 9200.0f, true, 1.0f, 1.12f, 265000,
			ECountyOpticAttachment::None, ECountyMuzzleAttachment::None, ECountyUnderbarrelAttachment::VerticalGrip, ECountyMagazineAttachment::ExtendedMag);

		// 4. Rifles & Precision Marksmen (5)
		AddEntry(TEXT("rifle_ak47_762"), TEXT("Ironworks AK-47"), ECountyWeaponFamily::RifleMarksman, ECountyFirearmCategory::Rifle,
			RifleAsset, TEXT("training.rifle"), 33, 1, 30, 120, 0.125f, 1.80f, 0.65f, 1.35f, 0.28f, 0.16f, 1.45f, 0.50f, 43000.0f, 0.05f, 8500.0f, true, 1.0f, 1.0f, 165000);
		AddEntry(TEXT("rifle_ranch_3030"), TEXT("Timber Lever .30-30"), ECountyWeaponFamily::RifleMarksman, ECountyFirearmCategory::Rifle,
			ScopedAsset, TEXT("training.rifle"), 48, 1, 8, 48, 0.58f, 1.90f, 0.35f, 1.25f, 0.20f, 0.10f, 1.90f, 0.42f, 47000.0f, 0.05f, 10500.0f, false, 1.0f, 0.94f, 125000);
		AddEntry(TEXT("rifle_dmr_308"), TEXT("Ranger DMR .308"), ECountyWeaponFamily::RifleMarksman, ECountyFirearmCategory::ScopedRifle,
			RifleAsset, TEXT("training.precision"), 52, 1, 20, 80, 0.28f, 1.95f, 0.25f, 1.45f, 0.15f, 0.15f, 1.85f, 0.45f, 52000.0f, 0.04f, 13500.0f, false, 2.2f, 1.04f, 225000,
			ECountyOpticAttachment::TacticalScope2x, ECountyMuzzleAttachment::Compensator);
		AddEntry(TEXT("rifle_m700_3006"), TEXT("M700 Hunter Bolt"), ECountyWeaponFamily::RifleMarksman, ECountyFirearmCategory::ScopedRifle,
			ScopedAsset, TEXT("training.precision"), 78, 1, 5, 35, 1.05f, 2.25f, 0.10f, 1.90f, 0.12f, 0.0f, 2.40f, 0.50f, 58000.0f, 0.04f, 18000.0f, false, 4.0f, 1.0f, 240000,
			ECountyOpticAttachment::LongRangeScope4x);
		AddEntry(TEXT("rifle_amr_338"), TEXT("Apex .338 Long-Range"), ECountyWeaponFamily::RifleMarksman, ECountyFirearmCategory::ScopedRifle,
			ScopedAsset, TEXT("training.precision"), 96, 1, 5, 30, 1.30f, 2.65f, 0.06f, 2.40f, 0.10f, 0.0f, 3.30f, 0.65f, 68000.0f, 0.03f, 25000.0f, false, 5.0f, 1.10f, 340000,
			ECountyOpticAttachment::LongRangeScope4x, ECountyMuzzleAttachment::Suppressor);
	}
	return Catalog;
}

UCountyFirearmDefinition* UCountyFirearmDefinition::CreateArsenalDefinition(UObject* Outer, const FName WeaponId)
{
	const TArray<FCountyWeaponCatalogEntry>& Catalog = GetCountyArsenalCatalog();
	const FCountyWeaponCatalogEntry* Entry = Catalog.FindByPredicate([WeaponId](const FCountyWeaponCatalogEntry& E)
	{
		return E.WeaponId == WeaponId;
	});
	if (!Entry)
	{
		return nullptr;
	}
	UCountyFirearmDefinition* Template = LoadObject<UCountyFirearmDefinition>(nullptr, *Entry->BaseAssetPath);
	UObject* SafeOuter = Outer ? Outer : GetTransientPackage();
	UCountyFirearmDefinition* Def = Template
		? DuplicateObject<UCountyFirearmDefinition>(Template, SafeOuter)
		: NewObject<UCountyFirearmDefinition>(SafeOuter);
	if (!Def)
	{
		return nullptr;
	}
	Def->DefinitionId = Entry->WeaponId;
	Def->DisplayName = Entry->DisplayName;
	Def->Category = Entry->Category;
	Def->AmmunitionType = Entry->AmmunitionType;
	Def->BaseDamage = Entry->BaseDamage;
	Def->ProjectilesPerShot = Entry->ProjectilesPerShot;
	Def->MagazineCapacity = Entry->MagazineCapacity;
	Def->StartingReserveAmmo = Entry->StartingReserveAmmo;
	Def->FireIntervalSeconds = Entry->FireIntervalSeconds;
	Def->ReloadDurationSeconds = Entry->ReloadDurationSeconds;
	Def->BaseSpreadDegrees = Entry->BaseSpreadDegrees;
	Def->MovingSpreadDegrees = Entry->MovingSpreadDegrees;
	Def->AimedSpreadScale = Entry->AimedSpreadScale;
	Def->SustainedFireSpreadPerShotDegrees = Entry->SustainedFireSpreadPerShotDegrees;
	Def->RecoilPitchDegrees = Entry->RecoilPitchDegrees;
	Def->RecoilYawDegrees = Entry->RecoilYawDegrees;
	Def->ProjectileSpeedCmPerSecond = Entry->ProjectileSpeedCmPerSecond;
	Def->ProjectileGravityScale = Entry->ProjectileGravityScale;
	Def->EffectiveRangeCm = Entry->EffectiveRangeCm;
	Def->ScopeMagnification = Entry->ScopeMagnification;
	Def->WorldMeshScale = (Template ? Template->WorldMeshScale : 1.0f) * Entry->MeshScaleMultiplier;
	Def->DefaultAttachments = Entry->DefaultAttachments;
	Def->AvailableFireModes = Entry->bSupportsFullAuto
		? TArray<ECountyFireMode>{ECountyFireMode::SemiAutomatic, ECountyFireMode::FullyAutomatic}
		: TArray<ECountyFireMode>{ECountyFireMode::SemiAutomatic};
	Def->InitialFireModeIndex = Entry->bSupportsFullAuto ? 1 : 0;

	// Ensure Aim/Fire/Reload/Equip animations are always bound even on fallback templates
	const bool bIsPistol = (Entry->Category == ECountyFirearmCategory::Handgun);
	if (!Def->AimPose)
	{
		Def->AimPose = LoadObject<UAnimSequenceBase>(nullptr, bIsPistol
			? TEXT("/Game/Characters/Mannequins/Anims/Pistol/MF_Pistol_Idle_ADS.MF_Pistol_Idle_ADS")
			: TEXT("/Game/Characters/Mannequins/Anims/Rifle/MF_Rifle_Idle_ADS.MF_Rifle_Idle_ADS"));
	}
	if (!Def->FireAnimation)
	{
		Def->FireAnimation = LoadObject<UAnimSequenceBase>(nullptr, bIsPistol
			? TEXT("/Game/Characters/Mannequins/Anims/Pistol/MM_Pistol_Fire_Montage.MM_Pistol_Fire_Montage")
			: TEXT("/Game/Characters/Mannequins/Anims/Rifle/MM_Rifle_Fire.MM_Rifle_Fire"));
	}
	if (!Def->ReloadAnimation)
	{
		Def->ReloadAnimation = LoadObject<UAnimSequenceBase>(nullptr, bIsPistol
			? TEXT("/Game/Characters/Mannequins/Anims/Pistol/MM_Pistol_Reload.MM_Pistol_Reload")
			: TEXT("/Game/Characters/Mannequins/Anims/Rifle/MM_Rifle_Reload.MM_Rifle_Reload"));
	}
	if (!Def->EquipAnimation)
	{
		Def->EquipAnimation = LoadObject<UAnimSequenceBase>(nullptr, bIsPistol
			? TEXT("/Game/Characters/Mannequins/Anims/Pistol/MM_Pistol_Equip.MM_Pistol_Equip")
			: TEXT("/Game/Characters/Mannequins/Anims/Rifle/MM_Rifle_Equip.MM_Rifle_Equip"));
	}
	return Def;
}

