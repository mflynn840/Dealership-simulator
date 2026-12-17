// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CountyFirearmDefinition.h"
#include "CountyCombatSubsystem.generated.h"

class UTexture2D;
class UMaterialInterface;
class UCountyCombatLifeComponent;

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

/**
 * One authoritative candidate injury/shooting incident. Emitted only for
 * live non-training targets; training-range events never reach this seam.
 * Deduplication happens in the police dispatch owner keyed by IncidentKey.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyIncidentEvent
{
	GENERATED_BODY()

	/** Stable dedup key: victim id + source event id + sim bucket. */
	UPROPERTY(BlueprintReadOnly, Category="Incident")
	FString IncidentKey;

	/** Victim actor id (may be an NPC or a player pawn). */
	UPROPERTY(BlueprintReadOnly, Category="Incident")
	TObjectPtr<AActor> Victim = nullptr;

	/** Known instigator, if attribution is possible server-side. */
	UPROPERTY(BlueprintReadOnly, Category="Incident")
	TObjectPtr<AActor> Instigator = nullptr;

	UPROPERTY(BlueprintReadOnly, Category="Incident")
	FVector Location = FVector::ZeroVector;

	/** 'firearm_injury' for the current slice. */
	UPROPERTY(BlueprintReadOnly, Category="Incident")
	FName Kind = TEXT("firearm_injury");
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCountyIncidentReported, const FCountyIncidentEvent&, IncidentEvent);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FCountyHitFeedbackNative, AActor* /*Instigator*/, int32 /*AppliedDamage*/, bool /*bKilled*/);

/** World-scoped impact mark budget and noise notification seam. */
UCLASS()
class TP_THIRDPERSON_API UCountyCombatSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UPROPERTY(BlueprintAssignable, Category="Combat|Noise")
	FCountyNoiseEmitted OnNoiseEmitted;

	/** Fired only for live, non-training injury incidents (Stage F seam). */
	UPROPERTY(BlueprintAssignable, Category="Combat|Incidents")
	FCountyIncidentReported OnIncidentReported;

	/**
	 * Reports a candidate incident from authoritative damage code. Training
	 * range actors and reactive range targets are excluded here so no police
	 * response can ever be generated from range practice. Deduplicates on
	 * IncidentKey within the same world.
	 */
	UFUNCTION(BlueprintCallable, Category="Combat|Incidents")
	void ReportInjuryIncident(AActor* Victim, AActor* Instigator, const FVector& Location, const FString& SourceEventId,
		bool bFatal = false);
	void RegisterPersistentNpc(FName Id, UCountyCombatLifeComponent& Life);
	void RecordNpcDeath(FName Id);
	void CaptureDeceasedNpcIds(TArray<FName>& OutIds) const;
	void RestoreDeceasedNpcIds(const TArray<FName>& Ids);

	UFUNCTION(BlueprintCallable, Category="Combat|Effects")
	void SpawnImpactEffects(const FHitResult& Hit, const UCountyFirearmDefinition* Definition);

	void SpawnImpactEffectsForSurface(const FHitResult& Hit, const UCountyFirearmDefinition* Definition, EPhysicalSurface Surface);

	UFUNCTION(BlueprintCallable, Category="Combat|Effects")
	void ClearImpactMarks();

	void ReportNoise(AActor* Instigator, const FVector& Location, float Loudness, float MaxRangeCm, FName NoiseType);
	void PlaySpatialSound(USoundBase* Sound, const FVector& Location, float Volume = 1.0f, float Pitch = 1.0f) const;
	void SpawnBulletTracerTrail(const FVector& StartLocation, const FVector& EndLocation, const FLinearColor& Color, float LifetimeSeconds = 0.16f);
	void BroadcastHitFeedback(AActor* Instigator, int32 AppliedDamage, bool bKilled);
	virtual void Deinitialize() override;

	FCountyHitFeedbackNative OnHitFeedback;

private:
	/** Reported incident dedup keys for this world's lifetime. */
	TSet<FString> ReportedIncidentKeys;
	TSet<FName> DeceasedNpcIds;
	TMap<FName, TWeakObjectPtr<UCountyCombatLifeComponent>> PersistentNpcs;

	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> CombatSoundAttenuation;

	UPROPERTY(Transient)
	TMap<uint8, TObjectPtr<UTexture2D>> ImpactSpriteTextures;

	UPROPERTY(Transient)
	TMap<uint8, TObjectPtr<USoundBase>> ImpactSounds;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> DefaultImpactDecal;

	struct FActiveImpactMark
	{
		TWeakObjectPtr<USceneComponent> Component;
		FTimerHandle ExpiryTimer;
	};

	TArray<FActiveImpactMark> ImpactMarks;
	int32 MaximumImpactMarks = 256;
	float DefaultImpactMarkLifetimeSeconds = 18.0f;

	void RegisterTransientVisual(USceneComponent* Component, float LifetimeSeconds);
	void ExpireImpactMark(TWeakObjectPtr<USceneComponent> Component);
	void SpawnImpactSprites(const FHitResult& Hit, EPhysicalSurface Surface);
	USoundBase* GetDefaultImpactSound(EPhysicalSurface Surface);
};

