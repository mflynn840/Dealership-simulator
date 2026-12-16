// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/CountyDamageTypes.h"
#include "CountyHealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCountyHealthChanged, const FCountyHealthChange&, Change);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCountyDamageReceived, const FCountyDamageEvent&, DamageEvent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCountyDeathEvent, const FCountyDamageEvent&, FatalDamageEvent);

/** Reusable server-owned vitality state for characters and damageable actors. */
UCLASS(ClassGroup=(County), BlueprintType, Blueprintable, meta=(BlueprintSpawnableComponent))
class TP_THIRDPERSON_API UCountyHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCountyHealthComponent();

protected:
	virtual void BeginPlay() override;

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(BlueprintAssignable, Category="Health|Events")
	FCountyHealthChanged OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category="Health|Events")
	FCountyDamageReceived OnDamageReceived;

	UPROPERTY(BlueprintAssignable, Category="Health|Events")
	FCountyDeathEvent OnDeath;

	UFUNCTION(BlueprintPure, Category="Health")
	int32 GetCurrentHealth() const { return CurrentHealth; }

	UFUNCTION(BlueprintPure, Category="Health")
	int32 GetMaximumHealth() const { return MaximumHealth; }

	UFUNCTION(BlueprintPure, Category="Health")
	float GetNormalizedHealth() const;

	UFUNCTION(BlueprintPure, Category="Health")
	bool IsDead() const { return bDeathEventFired; }

	UFUNCTION(BlueprintPure, Category="Health")
	bool HasDeathEventFired() const { return bDeathEventFired; }

	UFUNCTION(BlueprintPure, Category="Health")
	bool IsInvulnerable() const { return bInvulnerable; }

	UFUNCTION(BlueprintPure, Category="Health|Damage")
	bool AllowsPlayerVersusPlayerDamage() const { return bAllowPlayerVersusPlayerDamage; }

	/** Applies damage on authority. Damage and health are integer gameplay quantities. */
	UFUNCTION(BlueprintCallable, Category="Health")
	bool ApplyDamage(FCountyDamageEvent DamageEvent);

	/** Healing cannot revive a dead actor; use ResetHealth for an explicit new life. */
	UFUNCTION(BlueprintCallable, Category="Health")
	bool ApplyHealing(int32 HealingAmount, AActor* Healer = nullptr);

	/** Client intent: heals on authority through a validated Server RPC. */
	UFUNCTION(BlueprintCallable, Category="Health")
	void RequestHealing(int32 HealingAmount);

	/** Resets one life to full health and rearms the one-shot death event. */
	UFUNCTION(BlueprintCallable, Category="Health")
	bool ResetHealth();

	UFUNCTION(BlueprintCallable, Category="Health")
	void SetInvulnerable(bool bNewInvulnerable);

	UFUNCTION(BlueprintCallable, Category="Health|Damage")
	void SetDamageResistance(ECountyDamageCategory Category, float Resistance);

	UFUNCTION(BlueprintPure, Category="Health|Damage")
	ECountyCharacterHitRegion ResolveHitRegion(FName BoneName) const;

	UFUNCTION(BlueprintPure, Category="Health|Damage")
	float GetHitRegionMultiplier(ECountyCharacterHitRegion HitRegion) const;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Health", meta=(ClampMin="1"))
	int32 MaximumHealth = 100;

	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing=OnRep_CurrentHealth, BlueprintReadOnly, Category="Health")
	int32 CurrentHealth = 100;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Health")
	bool bInvulnerable = false;

	/** PvP stays disabled unless a future scenario explicitly opts the target in. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Health|Damage")
	bool bAllowPlayerVersusPlayerDamage = false;

	/** Fraction of incoming damage removed for each category, clamped to [0, 1]. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Health|Damage")
	TMap<ECountyDamageCategory, float> DamageResistance;

	/** Bone-to-region map lets each rig define its own visible hit regions. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Health|Damage")
	TMap<FName, ECountyCharacterHitRegion> BoneHitRegions;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Health|Damage", meta=(ClampMin="0"))
	float HeadDamageMultiplier = 2.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Health|Damage", meta=(ClampMin="0"))
	float TorsoDamageMultiplier = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Health|Damage", meta=(ClampMin="0"))
	float ArmDamageMultiplier = 0.75f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Health|Damage", meta=(ClampMin="0"))
	float LegDamageMultiplier = 0.75f;

private:
	UPROPERTY(VisibleInstanceOnly, Replicated, BlueprintReadOnly, Category="Health", meta=(AllowPrivateAccess="true"))
	bool bDeathEventFired = false;

	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing=OnRep_LastDeathEvent, BlueprintReadOnly, Category="Health", meta=(AllowPrivateAccess="true"))
	FCountyDamageEvent LastDeathEvent;

	bool bInitializedForPlay = false;
	double LastObservedDeathTimestamp = 0.0;

	bool HasMutationAuthority() const;
	void EnsureInitialized();
	double GetEventTimestamp() const;

	/** Server RPC: applies healing on authority for a client intent. */
	UFUNCTION(Server, Reliable)
	void ServerHeal(int32 HealingAmount);

	UFUNCTION()
	void OnRep_CurrentHealth(int32 PreviousHealth);

	UFUNCTION()
	void OnRep_LastDeathEvent();
};
