// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Combat/CountyFirearmDefinition.h"
#include "Combat/CountyInteractable.h"
#include "CountyFirearm.generated.h"

class ACountyProjectile;
class APlayerController;
class UCameraComponent;
class UAnimMontage;
class USkeletalMeshComponent;
class USphereComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UCountyEquipmentComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCountyWeaponStateChanged, ECountyFirearmState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCountyWeaponAmmoChanged, int32, MagazineAmmo, int32, MagazineCapacity);

/** One firearm instance. Its magazine survives switching, storage and dropping. */
UCLASS()
class TP_THIRDPERSON_API ACountyFirearm : public AActor, public ICountyInteractable
{
	GENERATED_BODY()

public:
	ACountyFirearm();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(BlueprintAssignable, Category="Weapon|Events")
	FCountyWeaponStateChanged OnStateChanged;

	UPROPERTY(BlueprintAssignable, Category="Weapon|Events")
	FCountyWeaponAmmoChanged OnAmmoChanged;

	UFUNCTION(BlueprintPure, Category="Weapon")
	UCountyFirearmDefinition* GetDefinition() const { return Definition; }

	UFUNCTION(BlueprintPure, Category="Weapon")
	int32 GetMagazineAmmo() const { return CurrentMagazineAmmo; }

	UFUNCTION(BlueprintPure, Category="Weapon")
	ECountyFirearmState GetFirearmState() const { return FirearmState; }

	UFUNCTION(BlueprintPure, Category="Weapon")
	ECountyFireMode GetCurrentFireMode() const;

	UFUNCTION(BlueprintPure, Category="Weapon")
	bool IsEquipped() const { return bEquipped; }

	UStaticMeshComponent* GetFirstPersonViewmodel() const { return FirstPersonViewmodel; }

	UFUNCTION(BlueprintCallable, Category="Weapon")
	void SetDefinition(UCountyFirearmDefinition* NewDefinition);

	UFUNCTION(BlueprintPure, Category="Weapon|Attachments")
	const FCountyWeaponAttachmentLoadout& GetAttachments() const { return Attachments; }

	UFUNCTION(BlueprintCallable, Category="Weapon|Attachments")
	void SetAttachments(const FCountyWeaponAttachmentLoadout& NewAttachments);

	UFUNCTION(BlueprintPure, Category="Weapon|Attachments")
	int32 GetEffectiveMagazineCapacity() const;

	UFUNCTION(BlueprintPure, Category="Weapon|Attachments")
	float GetEffectiveReloadDuration() const;

	UFUNCTION(BlueprintPure, Category="Weapon|Attachments")
	float GetEffectiveScopeMagnification() const;

	UFUNCTION(BlueprintPure, Category="Weapon|Attachments")
	float GetEffectiveAimedFieldOfView() const;

	UFUNCTION(BlueprintPure, Category="Weapon|Attachments")
	float GetEffectiveRecoilPitch() const;

	UFUNCTION(BlueprintPure, Category="Weapon|Attachments")
	float GetEffectiveRecoilYaw() const;

	int32 ClaimStartingReserveAmmo();
	void StopFiring(bool bAiming);

	bool TryFire(APlayerController* FiringController, bool bAiming, bool bMoving, int32 ShotsFiredThisTrigger, bool& bOutMuzzleObstructed);
	bool TryFireByController(AController* FiringController, bool bAiming, bool bMoving, int32 ShotsFiredThisTrigger, bool& bOutMuzzleObstructed);
	void BeginReload();
	int32 CompleteReload(int32 AvailableReserveAmmo);
	void CancelReload();
	float BeginHolster();
	void CycleFireMode();
	void SetEquipped(APawn* NewOwnerPawn, bool bNewEquipped);
	void SetStored();
	void DropToWorld();
	void ResetToInitialPickupState();
	void UpdateAimingPresentation(APawn* OwnerPawn, bool bAiming, bool bFirstPerson, float DeltaSeconds = 0.0f);
	bool IsMuzzleObstructed(APlayerController* PlayerController) const;

	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool Interact_Implementation(AActor* Interactor) override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USphereComponent> PickupCollision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> MainMesh;

	/** Local camera-space copy; the replicated firearm stays attached to the hand. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> FirstPersonViewmodel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> BarrelMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> GripMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> StockMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> SightMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> MuzzleFlashMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UPointLightComponent> MuzzleFlashLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components|Attachments")
	TObjectPtr<UStaticMeshComponent> AttachmentOpticMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components|Attachments")
	TObjectPtr<UStaticMeshComponent> AttachmentMuzzleMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components|Attachments")
	TObjectPtr<UStaticMeshComponent> AttachmentUnderbarrelMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components|Attachments")
	TObjectPtr<UStaticMeshComponent> AttachmentMagazineMesh;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> FirstPersonAttachmentMeshes;

private:
	friend class UCountyEquipmentComponent;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Weapon", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UCountyFirearmDefinition> Definition;

	UPROPERTY(ReplicatedUsing=OnRep_WeaponRuntimeState)
	TObjectPtr<UCountyFirearmDefinition> AssetDefinition;

	UPROPERTY(ReplicatedUsing=OnRep_WeaponRuntimeState)
	FName CatalogDefinitionId;

	UPROPERTY(EditInstanceOnly, ReplicatedUsing=OnRep_Attachments, BlueprintReadOnly, Category="Weapon|Attachments", meta=(AllowPrivateAccess="true"))
	FCountyWeaponAttachmentLoadout Attachments;

	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing=OnRep_WeaponRuntimeState, BlueprintReadOnly, Category="Weapon", meta=(AllowPrivateAccess="true"))
	int32 CurrentMagazineAmmo = 0;

	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing=OnRep_WeaponRuntimeState, BlueprintReadOnly, Category="Weapon", meta=(AllowPrivateAccess="true"))
	ECountyFirearmState FirearmState = ECountyFirearmState::Unequipped;

	UPROPERTY(VisibleInstanceOnly, Replicated, BlueprintReadOnly, Category="Weapon", meta=(AllowPrivateAccess="true"))
	int32 CurrentFireModeIndex = 0;

	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing=OnRep_WeaponRuntimeState, BlueprintReadOnly, Category="Weapon", meta=(AllowPrivateAccess="true"))
	bool bEquipped = false;

	UPROPERTY(ReplicatedUsing=OnRep_WeaponRuntimeState)
	bool bStored = false;

	UPROPERTY(ReplicatedUsing=OnRep_WeaponRuntimeState)
	TObjectPtr<APawn> EquippedPawn;
	TWeakObjectPtr<APawn> PresentationPawn;
	TWeakObjectPtr<USceneComponent> HandAttachmentMesh;
	FTransform InitialPickupTransform = FTransform::Identity;
	bool bMagazineInitialized = false;
	bool bInitialPickupTransformCaptured = false;
	bool bStartingReserveGranted = false;
	FTimerHandle MuzzleFlashTimer;
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> AimPoseMontage;
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> ActionMontage;
	TWeakObjectPtr<USkeletalMeshComponent> AimPoseMesh;
	float FirstPersonAimAlpha = 0.0f;
	float RecoilKickBackCm = 0.0f;
	float RecoilKickPitchDeg = 0.0f;
	uint32 PvPShotSequence = 0;

	UFUNCTION()
	void OnRep_WeaponRuntimeState();

	UFUNCTION()
	void OnRep_Attachments();

	void SetFirearmState(ECountyFirearmState NewState);
	void ApplyDefinitionPresentation();
	void UpdateAttachmentMeshes(USceneComponent* ParentMesh, bool bUseFirstPersonSet);
	void ClearFirstPersonAttachments();
	void UpdateFirstPersonViewmodel(UCameraComponent* Camera, USkeletalMeshComponent* PresentationMesh, bool bAiming, float DeltaSeconds = 0.0f);
	void ClearFirstPersonViewmodel();
	void UpdateWeaponPoseTargets(APawn* OwnerPawn, bool bUseTargets, bool bUseAimAnimationHandRotations = false);
	void UpdateAimPose(APawn* OwnerPawn, bool bAiming);
	void StopAimPose();
	void StopActionPose();
	void ClearEquippedPresentation();
	void AttachWeaponToHand(APawn* Pawn);
	FTransform GetHandAttachmentTransform() const;
	void PlayActionPose(UAnimSequenceBase* Animation, float PlayRate = 1.0f);
	void SetCollisionForWorldPickup(bool bEnablePhysics);
	FVector GetMuzzleLocation() const;
	FTransform GetMuzzleWorldTransform() const;
	void TraceIntendedAim(AController* FiringController, FVector& OutTarget, bool& bOutMuzzleObstructed) const;
	void HideMuzzleFlash();

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayFiringPresentation(bool bPlayCharacterFireAnimation, FVector TracerStart, FVector TracerEnd);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayReloadPresentation();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastPlayHolsterPresentation(float Duration);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayEmptyPresentation();
};

