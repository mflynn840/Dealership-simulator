// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CountyFirearmDefinition.h"
#include "CountyCombatSubsystem.generated.h"

class USceneComponent;
class USoundAttenuation;
class USoundBase;

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyNoiseEvent
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category="Noise")
	FVector Location = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category="Noise")
	float Loudness = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category="Noise")
	float MaxRangeCm = 10000.0f;

	UPROPERTY(BlueprintReadOnly, Category="Noise")
	FName NoiseType = TEXT("firearm");

	UPROPERTY(BlueprintReadOnly, Category="Noise")
	TObjectPtr<AActor> Instigator = nullptr;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCountyNoiseEmitted, const FCountyNoiseEvent&, NoiseEvent);

/** World-scoped impact mark budget and noise notification seam. */
UCLASS()
class TP_THIRDPERSON_API UCountyCombatSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UPROPERTY(BlueprintAssignable, Category="Combat|Noise")
	FCountyNoiseEmitted OnNoiseEmitted;

	UFUNCTION(BlueprintCallable, Category="Combat|Effects")
	void SpawnImpactEffects(const FHitResult& Hit, const UCountyFirearmDefinition* Definition);

	void SpawnImpactEffectsForSurface(const FHitResult& Hit, const UCountyFirearmDefinition* Definition, EPhysicalSurface Surface);

	UFUNCTION(BlueprintCallable, Category="Combat|Effects")
	void ClearImpactMarks();

	void ReportNoise(AActor* Instigator, const FVector& Location, float Loudness, float MaxRangeCm, FName NoiseType);
	void PlaySpatialSound(USoundBase* Sound, const FVector& Location, float Volume = 1.0f, float Pitch = 1.0f) const;
	virtual void Deinitialize() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> CombatSoundAttenuation;

	struct FActiveImpactMark
	{
		TWeakObjectPtr<USceneComponent> Component;
		FTimerHandle ExpiryTimer;
	};

	TArray<FActiveImpactMark> ImpactMarks;
	int32 MaximumImpactMarks = 256;
	float DefaultImpactMarkLifetimeSeconds = 18.0f;

	void ExpireImpactMark(TWeakObjectPtr<USceneComponent> Component);
};

