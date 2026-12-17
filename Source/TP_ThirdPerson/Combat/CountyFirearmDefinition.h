// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/EngineTypes.h"
#include "CountyFirearmDefinition.generated.h"

class ACountyProjectile;
class UNiagaraSystem;
class USoundBase;
class UStaticMesh;
class UMaterialInterface;
class UAnimSequenceBase;

UENUM(BlueprintType)
enum class ECountyFirearmCategory : uint8
{
	Handgun,
	Shotgun,
	Rifle,
	ScopedRifle,
	AutomaticRifle
};

UENUM(BlueprintType)
enum class ECountyWeaponFamily : uint8
{
	Handgun,
	Shotgun,
	SMGCarbine,
	RifleMarksman
};

UENUM(BlueprintType)
enum class ECountyOpticAttachment : uint8
{
	None,
	RedDot,
	HoloSight,
	TacticalScope2x,
	LongRangeScope4x
};

UENUM(BlueprintType)
enum class ECountyMuzzleAttachment : uint8
{
	None,
	Suppressor,
	Compensator,
	HeavyChoke
};

UENUM(BlueprintType)
enum class ECountyUnderbarrelAttachment : uint8
{
	None,
	VerticalGrip,
	TacticalLaser
};

UENUM(BlueprintType)
enum class ECountyMagazineAttachment : uint8
{
	Standard,
	ExtendedMag,
	QuickDrawMag
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyWeaponAttachmentLoadout
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attachments")
	ECountyOpticAttachment Optic = ECountyOpticAttachment::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attachments")
	ECountyMuzzleAttachment Muzzle = ECountyMuzzleAttachment::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attachments")
	ECountyUnderbarrelAttachment Underbarrel = ECountyUnderbarrelAttachment::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attachments")
	ECountyMagazineAttachment Magazine = ECountyMagazineAttachment::Standard;

	bool operator==(const FCountyWeaponAttachmentLoadout& Other) const
	{
		return Optic == Other.Optic && Muzzle == Other.Muzzle
			&& Underbarrel == Other.Underbarrel && Magazine == Other.Magazine;
	}

	bool operator!=(const FCountyWeaponAttachmentLoadout& Other) const
	{
		return !(*this == Other);
	}

	FString GetSummaryText() const;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyWeaponCatalogEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	FName WeaponId;

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	FText DisplayName;

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	ECountyWeaponFamily Family = ECountyWeaponFamily::Handgun;

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	ECountyFirearmCategory Category = ECountyFirearmCategory::Handgun;

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	FString BaseAssetPath;

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	FName AmmunitionType = TEXT("training.pistol");

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	int32 BaseDamage = 24;

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	int32 ProjectilesPerShot = 1;

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	int32 MagazineCapacity = 15;

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	int32 StartingReserveAmmo = 60;

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	float FireIntervalSeconds = 0.22f;

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	float ReloadDurationSeconds = 1.45f;

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	float BaseSpreadDegrees = 1.4f;

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	float MovingSpreadDegrees = 1.1f;

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	float AimedSpreadScale = 0.35f;

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	float SustainedFireSpreadPerShotDegrees = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	float RecoilPitchDegrees = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	float RecoilYawDegrees = 0.35f;

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	float ProjectileSpeedCmPerSecond = 32000.0f;

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	float ProjectileGravityScale = 0.06f;

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	float EffectiveRangeCm = 3200.0f;

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	bool bSupportsFullAuto = false;

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	float ScopeMagnification = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	float MeshScaleMultiplier = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	int32 PriceCents = 45000;

	UPROPERTY(BlueprintReadOnly, Category="Arsenal")
	FCountyWeaponAttachmentLoadout DefaultAttachments;
};

UENUM(BlueprintType)
enum class ECountyFireMode : uint8
{
	SemiAutomatic,
	FullyAutomatic
};

UENUM(BlueprintType)
enum class ECountyFirearmState : uint8
{
	Unequipped,
	Ready,
	Aiming,
	Firing,
	Reloading,
	Empty,
	Holstering
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountySurfaceImpactEffect
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Impact")
	TEnumAsByte<EPhysicalSurface> Surface = SurfaceType_Default;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Impact")
	TObjectPtr<UNiagaraSystem> Particle = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Impact")
	TObjectPtr<USoundBase> Sound = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Impact")
	TObjectPtr<UMaterialInterface> ImpactMarkMaterial = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Impact", meta=(ClampMin="1.0", ClampMax="24.0"))
	float ImpactMarkSizeCm = 6.0f;
};

/**
 * Static tuning for a fictional county prototype weapon. Runtime ammunition and
 * state live on each ACountyFirearm actor instance.
 */
UCLASS(BlueprintType)
class TP_THIRDPERSON_API UCountyFirearmDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Identity")
	FName DefinitionId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Identity")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Identity")
	ECountyFirearmCategory Category = ECountyFirearmCategory::Handgun;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Presentation")
	TObjectPtr<UStaticMesh> WorldMesh = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Presentation")
	TObjectPtr<UStaticMesh> EquippedMesh = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Presentation")
	FTransform MuzzleTransform = FTransform(FRotator::ZeroRotator, FVector(48.0f, 0.0f, 2.0f));

	/** Local transform from weapon origin to the actual front sight/optic center. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Presentation")
	FTransform SightAlignmentTransform = FTransform(FRotator::ZeroRotator, FVector(24.0f, 0.0f, 5.0f));

	/** Local transform used when attached to the character's right hand. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Presentation")
	FTransform HandGripTransform = FTransform(FRotator(0.0f, 0.0f, 0.0f), FVector(0.0f, 0.0f, 0.0f));

	/** Actual right-hand contact on the weapon mesh, in weapon-local centimeters. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Presentation|Hand Contacts")
	FTransform RightHandGripTransform = FTransform::Identity;

	/** Support-hand contact on the weapon mesh, in weapon-local centimeters. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Presentation|Hand Contacts")
	FTransform LeftHandGripTransform = FTransform(FRotator::ZeroRotator, FVector(20.0f, 0.0f, 0.0f));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Presentation|Hand Contacts")
	bool bUseSupportHand = true;

	/** Uniform scale for the first-person presentation. World pickup/equipped scale stays at WorldMeshScale. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Presentation", meta=(ClampMin="0.05", ClampMax="2.0"))
	float FirstPersonWeaponScale = 0.8f;

	/** Camera-local right-hand grip point for the relaxed first-person weapon pose (forward, right, up). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Presentation|First Person", meta=(Units="cm"))
	FVector FirstPersonHipGripOffset = FVector(38.0f, 18.0f, -12.0f);

	/** Camera-to-front-sight distance while aiming in first person. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Presentation|First Person", meta=(ClampMin="40.0", ClampMax="150.0", Units="cm"))
	float FirstPersonSightDistanceCm = 85.0f;

	/** Per-asset correction applied to the imported mesh without scaling the character or weapon actor. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Presentation", meta=(ClampMin="0.01", ClampMax="100.0"))
	float WorldMeshScale = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ammunition")
	FName AmmunitionType = TEXT("training.standard");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ammunition", meta=(ClampMin="1", ClampMax="200"))
	int32 MagazineCapacity = 12;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ammunition", meta=(ClampMin="0", ClampMax="2000"))
	int32 StartingReserveAmmo = 48;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ammunition")
	TArray<ECountyFireMode> AvailableFireModes = {ECountyFireMode::SemiAutomatic};

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Handling", meta=(ClampMin="0"))
	int32 InitialFireModeIndex = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Handling", meta=(ClampMin="0.05", ClampMax="3.0"))
	float FireIntervalSeconds = 0.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Handling", meta=(ClampMin="0.1", ClampMax="10.0"))
	float ReloadDurationSeconds = 1.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Handling", meta=(ClampMin="0.0", ClampMax="15.0"))
	float RecoilPitchDegrees = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Handling", meta=(ClampMin="0.0", ClampMax="8.0"))
	float RecoilYawDegrees = 0.4f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ballistics", meta=(ClampMin="1", ClampMax="100"))
	int32 BaseDamage = 20;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ballistics", meta=(ClampMin="1000.0", ClampMax="100000.0"))
	float ProjectileSpeedCmPerSecond = 30000.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ballistics", meta=(ClampMin="0.0", ClampMax="2.0"))
	float ProjectileGravityScale = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ballistics")
	FLinearColor TracerColor = FLinearColor(1.0f, 0.72f, 0.28f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ballistics", meta=(ClampMin="0.1", ClampMax="30.0"))
	float ProjectileLifetimeSeconds = 8.0f;

	/** Practical gameplay range. Projectiles continue beyond this range with reduced damage. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ballistics", meta=(ClampMin="100.0"))
	float EffectiveRangeCm = 5000.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ballistics", meta=(ClampMin="0.0", ClampMax="1.0"))
	float MinimumDamageScaleBeyondEffectiveRange = 0.35f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ballistics", meta=(ClampMin="0.0", ClampMax="20.0"))
	float BaseSpreadDegrees = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ballistics", meta=(ClampMin="0.0", ClampMax="20.0"))
	float MovingSpreadDegrees = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ballistics", meta=(ClampMin="0.0", ClampMax="1.0"))
	float AimedSpreadScale = 0.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ballistics", meta=(ClampMin="0.0", ClampMax="2.0"))
	float SustainedFireSpreadPerShotDegrees = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ballistics", meta=(ClampMin="1", ClampMax="32"))
	int32 ProjectilesPerShot = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Aiming", meta=(ClampMin="30.0", ClampMax="100.0"))
	float AimedFieldOfView = 65.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Aiming", meta=(ClampMin="1.0", ClampMax="6.0"))
	float ScopeMagnification = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Animation")
	TObjectPtr<UAnimSequenceBase> AimPose = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Animation")
	TObjectPtr<UAnimSequenceBase> FireAnimation = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Animation")
	TObjectPtr<UAnimSequenceBase> ReloadAnimation = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Animation")
	TObjectPtr<UAnimSequenceBase> EquipAnimation = nullptr;

	/** An authored holster clip. When empty, the equip clip is played in reverse. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Animation")
	TObjectPtr<UAnimSequenceBase> HolsterAnimation = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Animation", meta=(ClampMin="0.1", ClampMax="0.8", Units="s"))
	float HolsterDurationSeconds = 0.24f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Projectile")
	TSubclassOf<ACountyProjectile> ProjectileClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Audio")
	TObjectPtr<USoundBase> FireSound = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Audio")
	TObjectPtr<USoundBase> ReloadSound = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Audio")
	TObjectPtr<USoundBase> EmptySound = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Effects")
	TObjectPtr<UNiagaraSystem> MuzzleEffect = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Effects")
	TArray<FCountySurfaceImpactEffect> SurfaceImpactEffects;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Presentation|Attachments")
	FCountyWeaponAttachmentLoadout DefaultAttachments;

	/** Returns positive integer damage at all distances; EffectiveRange is not an invisible cutoff. */
	UFUNCTION(BlueprintPure, Category="Ballistics")
	int32 GetDamageAtDistance(float DistanceCm) const;

	UFUNCTION(BlueprintPure, Category="Ballistics")
	float GetSpreadDegrees(bool bAiming, bool bMoving, int32 ShotsFiredThisTrigger) const;

	UFUNCTION(BlueprintPure, Category="Ballistics|Attachments")
	float GetModifiedSpreadDegrees(bool bAiming, bool bMoving, int32 ShotsFiredThisTrigger, const FCountyWeaponAttachmentLoadout& Attachments) const;

	UFUNCTION(BlueprintPure, Category="Ballistics|Attachments")
	int32 GetModifiedMagazineCapacity(const FCountyWeaponAttachmentLoadout& Attachments) const;

	UFUNCTION(BlueprintPure, Category="Ballistics|Attachments")
	float GetModifiedReloadDuration(const FCountyWeaponAttachmentLoadout& Attachments) const;

	UFUNCTION(BlueprintPure, Category="Ballistics|Attachments")
	float GetModifiedRecoilPitch(const FCountyWeaponAttachmentLoadout& Attachments) const;

	UFUNCTION(BlueprintPure, Category="Ballistics|Attachments")
	float GetModifiedRecoilYaw(const FCountyWeaponAttachmentLoadout& Attachments) const;

	UFUNCTION(BlueprintPure, Category="Ballistics|Attachments")
	float GetModifiedNoiseRangeCm(const FCountyWeaponAttachmentLoadout& Attachments) const;

	UFUNCTION(BlueprintPure, Category="Ballistics|Attachments")
	float GetModifiedScopeMagnification(const FCountyWeaponAttachmentLoadout& Attachments) const;

	UFUNCTION(BlueprintPure, Category="Ballistics|Attachments")
	float GetModifiedAimedFieldOfView(const FCountyWeaponAttachmentLoadout& Attachments) const;

	UFUNCTION(BlueprintPure, Category="Ballistics|Attachments")
	float GetBulletHoleSizeCm() const;

	const FCountySurfaceImpactEffect* FindImpactEffect(EPhysicalSurface Surface) const;

	UFUNCTION(BlueprintPure, Category="Definition")
	bool IsDefinitionValid() const;

	/** True when the configured presentation mesh and all local contact points are usable. */
	UFUNCTION(BlueprintPure, Category="Definition")
	bool HasValidPresentation() const;

	/** Full 20-gun Enterprise County arsenal (5 per family across 4 weapon families). */
	UFUNCTION(BlueprintPure, Category="Arsenal")
	static const TArray<FCountyWeaponCatalogEntry>& GetCountyArsenalCatalog();

	UFUNCTION(BlueprintCallable, Category="Arsenal")
	static UCountyFirearmDefinition* CreateArsenalDefinition(UObject* Outer, FName WeaponId);
};

