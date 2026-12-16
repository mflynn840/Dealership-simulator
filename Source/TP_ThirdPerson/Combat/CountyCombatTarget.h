// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Combat/CountyDamageTypes.h"
#include "CountyCombatTarget.generated.h"

class UCountyHealthComponent;
class UStaticMeshComponent;
class USceneComponent;
class UPhysicalMaterial;
class UTextRenderComponent;

UENUM(BlueprintType)
enum class ECountyRangeTargetSurface : uint8
{
	Paper,
	Metal,
	Wood,
	Concrete,
	Reactive
};

UCLASS()
class TP_THIRDPERSON_API ACountyCombatTarget : public AActor
{
	GENERATED_BODY()

public:
	ACountyCombatTarget();
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing=OnRep_TargetConfiguration, Category="Target")
	FText TargetLabel = FText::FromString(TEXT("Training target"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing=OnRep_TargetConfiguration, Category="Target")
	ECountyRangeTargetSurface SurfaceType = ECountyRangeTargetSurface::Paper;

	UFUNCTION(BlueprintCallable, Category="Target|Configuration")
	void SetTargetConfiguration(const FText& NewLabel, ECountyRangeTargetSurface NewSurface);

	UFUNCTION(BlueprintPure, Category="Target")
	UCountyHealthComponent* GetHealthComponent() const { return HealthComponent; }

	UFUNCTION(BlueprintCallable, Category="Target|Debug")
	void ResetTarget();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> StandMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> BackboardMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> TargetFaceMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> TargetRingMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> TargetCenterMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UCountyHealthComponent> HealthComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UTextRenderComponent> TargetLabelComponent;

private:
	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing=OnRep_TargetDisabled, BlueprintReadOnly, Category="Target", meta=(AllowPrivateAccess="true"))
	bool bTargetDisabled = false;

	UPROPERTY(Transient)
	TObjectPtr<UPhysicalMaterial> RuntimePhysicalMaterial;

	void ApplyTargetDisabledState();
	void ApplyTargetConfiguration();
	void UpdateTargetLabel();
	void RestoreTargetRotation();

	FTimerHandle HitReactionTimer;

	UFUNCTION()
	void OnRep_TargetDisabled();

	UFUNCTION()
	void OnRep_TargetConfiguration();

	UFUNCTION()
	void OnTargetHealthChanged(const FCountyHealthChange& Change);

	UFUNCTION()
	void OnTargetDeath(const FCountyDamageEvent& FatalDamageEvent);
};

