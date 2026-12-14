// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CountyCombatLifeComponent.generated.h"

class UCountyHealthComponent;
class USkeletalMeshComponent;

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
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintPure, Category="Life")
	ECountyCombatLifeState GetLifeState() const { return LifeState; }

	UFUNCTION(BlueprintCallable, Category="Life|Development")
	void SetDevelopmentAutoRespawn(bool bEnabled) { bDevelopmentAutoRespawn = bEnabled; }

	UFUNCTION(BlueprintCallable, Category="Life|Development")
	bool ResetLifeForDevelopment();

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Life|Development")
	bool bDevelopmentAutoRespawn = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Life|Development", meta=(ClampMin="0.1", ClampMax="30.0"))
	float DevelopmentRespawnDelaySeconds = 4.0f;

private:
	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing=OnRep_LifeState, BlueprintReadOnly, Category="Life", meta=(AllowPrivateAccess="true"))
	ECountyCombatLifeState LifeState = ECountyCombatLifeState::Alive;

	TWeakObjectPtr<UCountyHealthComponent> HealthComponent;
	TWeakObjectPtr<USkeletalMeshComponent> VisibleCharacterMesh;
	FTransform InitialTransform;
	FTimerHandle RespawnTimer;

	UFUNCTION()
	void HandleDeath(const struct FCountyDamageEvent& FatalDamageEvent);

	UFUNCTION()
	void OnRep_LifeState();

	void StartDeathPresentation();
	void RestoreAlivePresentation();
};
