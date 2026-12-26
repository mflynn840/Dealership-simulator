// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CountyCombatLifeComponent.generated.h"

class UCountyHealthComponent;
class UAnimSequenceBase;
class USkeletalMeshComponent;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class ECountyCombatLifeState : uint8
{
	Alive,
	Dead
};

/** Character death presentation and the temporary development reset workflow. */
UCLASS(ClassGroup=(County), BlueprintType, Blueprintable, meta=(BlueprintSpawnableComponent))
class TP_THIRDPERSON_API UCountyCombatLifeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCountyCombatLifeComponent();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** The collision rig used by projectile contact and local hit presentation. */
	static USkeletalMeshComponent* FindBodyMesh(AActor* Actor);
	void RefreshBodyCollision();
	void PresentHitReaction();
	void SetPersistentNpcId(FName NpcId);
	void RestorePersistentNpcDeath();

	UFUNCTION(BlueprintPure, Category="Life")
	ECountyCombatLifeState GetLifeState() const { return LifeState; }

	UFUNCTION(BlueprintCallable, Category="Life|Development")
	void SetDevelopmentAutoRespawn(bool bEnabled) { bDevelopmentAutoRespawn = bEnabled; }

	UFUNCTION(BlueprintCallable, Category="Life|Development")
	bool ResetLifeForDevelopment();

	/** Restores alive state, capsule collision, walking mode, animations, and full health after paramedic revive or heir respawn. */
	UFUNCTION(BlueprintCallable, Category="Life")
	bool RestorePlayerAlive();

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Life|Development")
	bool bDevelopmentAutoRespawn = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Life|Development", meta=(ClampMin="0.1", ClampMax="30.0"))
	float DevelopmentRespawnDelaySeconds = 4.0f;

	/** Optional, non-root-motion montage source. The animation graph owns slot blending. */
	UPROPERTY(EditDefaultsOnly, Category="Life|Presentation")
	TObjectPtr<UAnimSequenceBase> HitReactionAnimation;

	UPROPERTY(EditDefaultsOnly, Category="Life|Presentation")
	FName HitReactionSlot = TEXT("DefaultSlot");

private:
	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing=OnRep_LifeState, BlueprintReadOnly, Category="Life", meta=(AllowPrivateAccess="true"))
	ECountyCombatLifeState LifeState = ECountyCombatLifeState::Alive;

	TWeakObjectPtr<UCountyHealthComponent> HealthComponent;
	TWeakObjectPtr<USkeletalMeshComponent> VisibleCharacterMesh;
	FTransform InitialTransform;
	FTransform MeshRelativeTransform;
	FTransform DeathBaseMeshTransform;
	FVector LastDeathDirection = FVector(-1.0f, 0.0f, 0.0f);
	FTimerHandle RespawnTimer;
	FTimerHandle DeathFallTimer;
	FTimerHandle BloodPoolTimer;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> BloodPoolComponents;
	float DeathTipProgress = 0.0f;
	float DeathTipSign = -1.0f;
	bool bDeathTippedOver = false;
	float BloodPoolExpandProgress = 0.0f;
	FVector BloodPoolTargetScale = FVector(1.35f, 1.15f, 0.008f);
	double NextHitReactionTime = 0.0;
	uint32 InjurySequence = 0;
	FName PersistentNpcId;

	UFUNCTION()
	void HandleDamage(const struct FCountyDamageEvent& DamageEvent);

	UFUNCTION()
	void HandleDeath(const struct FCountyDamageEvent& FatalDamageEvent);

	UFUNCTION()
	void OnRep_LifeState();

	void StartDeathPresentation();
	void StepDeathTipOver();
	void SpawnBloodPool();
	void StepBloodPoolExpand();
	void ClearBloodPool();
	void RestoreAlivePresentation();
};
