// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Combat/CountyInteractable.h"
#include "CountyTrainingRange.generated.h"

class ACountyAmmoPickup;
class ACountyCombatTarget;
class ACountyFirearm;
class ATP_ThirdPersonCharacter;
class UBoxComponent;
class UCountyFirearmDefinition;
class UStaticMeshComponent;
class UTextRenderComponent;
class USceneComponent;

/** Fictional development shooting range built from original engine primitives. */
UCLASS()
class TP_THIRDPERSON_API ACountyTrainingRange : public AActor, public ICountyInteractable
{
	GENERATED_BODY()

public:
	ACountyTrainingRange();
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool Interact_Implementation(AActor* Interactor) override;

	UFUNCTION(BlueprintCallable, Category="Range|Development")
	void ResetRangeContents();

	/** Shrinks floor/markers so the armory table + targets fit right alongside Town Hall Plaza. */
	UFUNCTION(BlueprintCallable, Category="Range|Development")
	void ConfigureAsTownHallArmory();

	/** True when the actor was spawned by this range (targets, weapons, pickups). */
	UFUNCTION(BlueprintPure, Category="Range")
	bool IsRangeOwned(const AActor* Actor) const;

	/** True only for the dedicated reset console components so floors/tables do not steal E prompts. */
	bool IsResetInteractionComponent(const UPrimitiveComponent* Component) const;

protected:
	UPROPERTY(EditAnywhere, Category="Range")
	bool bCompactTownHallArmory = false;

	UPROPERTY(EditDefaultsOnly, Category="Range|Weapons")
	TArray<TSoftObjectPtr<UCountyFirearmDefinition>> WeaponDefinitionAssets;

	UPROPERTY(EditDefaultsOnly, Category="Range|Weapons")
	TSubclassOf<ACountyFirearm> WeaponClass;

	UPROPERTY(EditDefaultsOnly, Category="Range|Targets")
	TSubclassOf<ACountyCombatTarget> TargetClass;

	UPROPERTY(EditDefaultsOnly, Category="Range|Character")
	TSubclassOf<ATP_ThirdPersonCharacter> TrainingCharacterClass;

private:
	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> RangeFloor;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Backstop;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> WorkbenchTop;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> WorkbenchLegA;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> WorkbenchLegB;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> WorkbenchLegC;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> WorkbenchLegD;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> ConsoleMesh;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UBoxComponent> ResetCollision;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UTextRenderComponent> RangeTitle;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UTextRenderComponent> ResetLabel;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> FiringLine;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TArray<TObjectPtr<UTextRenderComponent>> DistanceMarkers;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ACountyFirearm>> RangeWeapons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ACountyCombatTarget>> RangeTargets;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ACountyAmmoPickup>> RangeAmmoPickups;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UCountyFirearmDefinition>> LoadedWeaponDefinitions;

	UPROPERTY(Transient)
	TObjectPtr<ATP_ThirdPersonCharacter> TrainingCharacter;

	TArray<FTransform> AmmoPickupInitialTransforms;
	TArray<int32> AmmoPickupInitialCounts;
	TArray<FName> AmmoPickupAmmunitionTypes;

	void BuildRangeVisuals();
	void SpawnRangeContents();
	UCountyFirearmDefinition* LoadWeaponDefinition(int32 Index);
	UCountyFirearmDefinition* CreateFallbackDefinition(int32 Index);
};
