// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/CountyFirearmDefinition.h"
#include "CountyEquipmentComponent.generated.h"

class ACountyFirearm;
class ATP_ThirdPersonCharacter;
class UCameraComponent;
class USceneComponent;
class USpringArmComponent;
class UStaticMeshComponent;
struct FCountySavedEquipment;

UENUM(BlueprintType)
enum class ECountyMeleeWeapon : uint8
{
	Unarmed,
	Knife,
	Axe
};

UENUM(BlueprintType)
enum class ECountySprintState : uint8
{
	Inactive,
	Holstering,
	Sprinting
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyReserveAmmo
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Ammunition")
	FName AmmunitionType;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Ammunition")
	int32 Count = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCountyEquipmentChanged, ACountyFirearm*, Weapon, int32, ReserveAmmo);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCountyWeaponObstructionChanged, bool, bObstructed);

/** Temporary player equipment owner for the prototype range. */
UCLASS(ClassGroup=(County), BlueprintType, Blueprintable, meta=(BlueprintSpawnableComponent))
class TP_THIRDPERSON_API UCountyEquipmentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCountyEquipmentComponent();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(BlueprintAssignable, Category="Equipment|Events")
	FCountyEquipmentChanged OnEquipmentChanged;

	UPROPERTY(BlueprintAssignable, Category="Equipment|Events")
	FCountyWeaponObstructionChanged OnObstructionChanged;

	UFUNCTION(BlueprintPure, Category="Equipment")
	ACountyFirearm* GetCurrentWeapon() const { return CurrentWeapon; }

	const TArray<TObjectPtr<ACountyFirearm>>& GetOwnedWeapons() const { return OwnedWeapons; }

	UFUNCTION(BlueprintPure, Category="Equipment")
	int32 GetReserveAmmo(FName AmmunitionType) const;

	UFUNCTION(BlueprintPure, Category="Equipment")
	int32 GetCurrentWeaponReserveAmmo() const;

	UFUNCTION(BlueprintPure, Category="Equipment")
	bool IsAiming() const { return bAiming; }

	UFUNCTION(BlueprintPure, Category="Equipment")
	bool IsWeaponObstructed() const { return bWeaponObstructed; }

	UFUNCTION(BlueprintCallable, Category="Equipment")
	bool PickupWeapon(ACountyFirearm* Weapon);

	UFUNCTION(BlueprintCallable, Category="Equipment")
	int32 AddReserveAmmo(FName AmmunitionType, int32 Count);

	UFUNCTION(BlueprintCallable, Category="Equipment")
	void StartFire();

	UFUNCTION(BlueprintCallable, Category="Equipment")
	void StopFire();

	UFUNCTION(BlueprintCallable, Category="Equipment")
	void SetAiming(bool bNewAiming);

	UFUNCTION(BlueprintCallable, Category="Equipment")
	void ReloadCurrentWeapon();

	UFUNCTION(BlueprintCallable, Category="Equipment")
	void SelectWeaponSlot(int32 SlotIndex);

	UFUNCTION(BlueprintCallable, Category="Equipment")
	void CycleWeapon();

	UFUNCTION(BlueprintCallable, Category="Equipment")
	void CycleFireMode();

	UFUNCTION(BlueprintCallable, Category="Equipment")
	void DropCurrentWeapon();

	UFUNCTION(BlueprintCallable, Category="Equipment")
	void HolsterCurrentWeapon();

	UFUNCTION(BlueprintCallable, Category="Equipment|Melee")
	void SelectMeleeWeapon(ECountyMeleeWeapon NewMelee);

	UFUNCTION(BlueprintPure, Category="Equipment|Melee")
	ECountyMeleeWeapon GetActiveMeleeWeapon() const { return ActiveMeleeWeapon; }

	UFUNCTION(BlueprintPure, Category="Equipment|Melee")
	FText GetActiveMeleeDisplayName() const;

	UFUNCTION(BlueprintCallable, Category="Equipment|Sprint")
	void SetSprintingRequested(bool bRequested);

	UFUNCTION(BlueprintPure, Category="Equipment|Sprint")
	ECountySprintState GetSprintState() const { return SprintState; }

	void CaptureSaveState(FCountySavedEquipment& OutState) const;
	bool RestoreSaveState(const FCountySavedEquipment& State);

	UFUNCTION(BlueprintCallable, Category="Equipment|Arsenal")
	bool EquipWeaponFromCatalog(FName WeaponId, bool bReplaceCurrentIfFull = true);

	UFUNCTION(BlueprintCallable, Category="Equipment|Attachments")
	void CycleCurrentWeaponOptic();

	UFUNCTION(BlueprintCallable, Category="Equipment|Attachments")
	void CycleCurrentWeaponMuzzle();

	UFUNCTION(BlueprintCallable, Category="Equipment|Attachments")
	void CycleCurrentWeaponUnderbarrel();

	UFUNCTION(BlueprintCallable, Category="Equipment|Attachments")
	void CycleCurrentWeaponMagazine();

	UFUNCTION(BlueprintCallable, Category="Equipment|Debug")
	void ReplenishAllAmmunition(int32 RoundsPerWeapon = 60);

	UFUNCTION(BlueprintCallable, Category="Equipment|Development")
	void ResetForDevelopmentRange();

protected:
	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing=OnRep_Equipment, BlueprintReadOnly, Category="Equipment")
	TArray<TObjectPtr<ACountyFirearm>> OwnedWeapons;

	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing=OnRep_Equipment, BlueprintReadOnly, Category="Equipment")
	TObjectPtr<ACountyFirearm> CurrentWeapon;

	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing=OnRep_Equipment, BlueprintReadOnly, Category="Equipment")
	TArray<FCountyReserveAmmo> ReserveAmmunition;

	UPROPERTY(VisibleInstanceOnly, Replicated, BlueprintReadOnly, Category="Equipment")
	bool bAiming = false;

	UPROPERTY(VisibleInstanceOnly, Replicated, BlueprintReadOnly, Category="Equipment")
	bool bWeaponObstructed = false;

	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing=OnRep_MeleeWeapon, BlueprintReadOnly, Category="Equipment|Melee")
	ECountyMeleeWeapon ActiveMeleeWeapon = ECountyMeleeWeapon::Unarmed;

private:
	static constexpr int32 MaximumWeaponCount = 5;
	static constexpr int32 MaximumReserveAmmoPerType = 999;
	FTimerHandle FireTimer;
	FTimerHandle ReloadTimer;
	FTimerHandle AimRefreshTimer;
	FTimerHandle HolsterTimer;
	UPROPERTY(Replicated)
	ECountySprintState SprintState = ECountySprintState::Inactive;
	TWeakObjectPtr<ATP_ThirdPersonCharacter> SprintCharacter;
	bool bSprintRequested = false;
	bool bRequireExplicitEquip = false;
	bool bTriggerHeld = false;
	int32 ShotsFiredThisTrigger = 0;
	TWeakObjectPtr<APawn> CameraProfilePawn;
	float DefaultFollowFov = 90.0f;
	float DefaultFirstPersonFov = 90.0f;
	float DefaultBoomLength = 400.0f;
	FVector DefaultBoomSocketOffset = FVector::ZeroVector;
	TWeakObjectPtr<ATP_ThirdPersonCharacter> AimRotationPawn;

	UFUNCTION(Server, Reliable)
	void ServerStartFire();

	UFUNCTION(Server, Reliable)
	void ServerStopFire();

	UFUNCTION(Server, Reliable)
	void ServerSetAiming(bool bNewAiming);

	UFUNCTION(Server, Reliable)
	void ServerReloadCurrentWeapon();

	UFUNCTION(Server, Reliable)
	void ServerSelectWeaponSlot(int32 SlotIndex);

	UFUNCTION(Server, Reliable)
	void ServerCycleWeapon();

	UFUNCTION(Server, Reliable)
	void ServerCycleFireMode();

	UFUNCTION(Server, Reliable)
	void ServerDropCurrentWeapon();

	UFUNCTION(Server, Reliable)
	void ServerSelectMeleeWeapon(ECountyMeleeWeapon NewMelee);

	UFUNCTION()
	void OnRep_MeleeWeapon();

	UFUNCTION(Client, Reliable)
	void ClientPlayMeleeSwing(ECountyMeleeWeapon Weapon, int32 SwingVariant, float Duration);

	void PerformMeleeAttack();
	void StartMeleeSwingPresentation(ECountyMeleeWeapon Weapon, int32 SwingVariant, float Duration);
	void UpdateMeleeSwingPresentation();
	void FinishMeleeSwingPresentation();
	void RefreshMeleeVisualAttachment();
	void ClearMeleeVisuals();
	void EnsureFirstPersonMeleeVisuals(ATP_ThirdPersonCharacter* Character, ECountyMeleeWeapon Weapon);
	void ClearFirstPersonMeleeVisuals();
	void UpdateMeleeArmIK(ATP_ThirdPersonCharacter* Character, ECountyMeleeWeapon Weapon, int32 SwingVariant, float Alpha);
	void ClearMeleeArmIK(ATP_ThirdPersonCharacter* Character);
	double NextMeleeAttackTime = 0.0;
	int32 MeleeSwingCounter = 0;
	bool bMeleeSwingActive = false;
	ECountyMeleeWeapon ActiveSwingWeapon = ECountyMeleeWeapon::Unarmed;
	int32 ActiveSwingVariant = 0;
	float MeleeSwingElapsed = 0.0f;
	float MeleeSwingDuration = 0.34f;
	FTimerHandle MeleeSwingTimer;
	FTimerHandle MeleeHitStopTimer;
	TWeakObjectPtr<ATP_ThirdPersonCharacter> MeleeSwingCharacter;
	TArray<FTransform> MeleeBasePartTransforms;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> MeleeVisualParts;
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> FirstPersonMeleePivot;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> FirstPersonMeleeParts;

	UFUNCTION(Server, Reliable)
	void ServerSetSprintingRequested(bool bRequested);

	UFUNCTION(Client, Unreliable)
	void ClientApplyRecoil(float PitchDegrees, float YawDegrees);

	UFUNCTION()
	void OnRep_Equipment();

	UFUNCTION()
	void CompleteReload();
	void FinishSprintHolster();
	void StopSprint();
	void CancelWeaponActions();
	void StoreCurrentWeapon();
	bool CanEquipWeapons() const;

	void FireNextShot();
	void UpdateAimPresentation();
	void UpdateAimCharacterRotation(ATP_ThirdPersonCharacter* Character, bool bShouldAim);
	void RefreshAimObstruction();
	void SetObstruction(bool bNewObstructed);
	void EquipWeapon(ACountyFirearm* Weapon);
	void AddReserveAmmoAuthority(FName AmmunitionType, int32 Count);
	int32 ConsumeReserveAmmo(FName AmmunitionType, int32 Count);
	void BroadcastEquipmentChanged();
	bool CanUseEquippedWeapon() const;
	bool IsControlledCharacterAlive() const;
};

