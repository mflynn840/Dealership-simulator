// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CountySurfaceDecalsAndVFX.generated.h"

class UDecalComponent;

/** Surface decal categories managed by Enterprise County's pooled decal subsystem. */
UENUM(BlueprintType)
enum class ECountyDecalCategory : uint8
{
	TireSkidmark,
	BrakingRubber,
	MudTrack,
	FootstepDust,
	BootPrint,
	RainPuddle,
	OilLeak,
	ScorchMark,
	BulletImpact,
	GlassShard,
	PaintTransfer,
	LeafPile
};

/** Physical ground/wall material classes evaluated for decal compatibility rules. */
UENUM(BlueprintType)
enum class ECountyDecalSurfaceMaterial : uint8
{
	Asphalt,
	Concrete,
	Gravel,
	Dirt,
	Grass,
	Mud,
	Wood,
	Tile,
	Metal,
	Snow,
	Water
};

/** Eviction priority tiers for pooled decals and VFX queue entries. */
UENUM(BlueprintType)
enum class ECountyDecalPriority : uint8
{
	Low = 0,
	Normal = 1,
	High = 2,
	Critical = 3
};

/** Distance-based LOD classification reported by the decal culling pass. */
UENUM(BlueprintType)
enum class ECountyDecalLODTier : uint8
{
	Full,
	Medium,
	Low,
	Culled
};

/** Pooled one-shot and continuous VFX event categories. */
UENUM(BlueprintType)
enum class ECountyVFXEffectType : uint8
{
	Sparks,
	ExhaustPuff,
	Steam,
	TireSmoke,
	WaterSpray,
	SplashRing,
	DustPlume,
	LightningArc,
	BonfireEmbers,
	CookingSizzleSteam
};

/** Per-category pool cap, memory footprint estimate, lifetime, and rain-wash rules. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyDecalCategoryBudget
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Decals|Budget")
	ECountyDecalCategory Category = ECountyDecalCategory::TireSkidmark;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Decals|Budget", meta=(ClampMin="1"))
	int32 MaxActiveCount = 64;

	/** Estimated GPU + CPU memory footprint per active decal instance in bytes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Decals|Budget", meta=(ClampMin="64"))
	int32 EstimatedBytesPerDecal = 2048;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Decals|Budget", meta=(ClampMin="0.5"))
	float DefaultLifetimeSeconds = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Decals|Budget", meta=(ClampMin="0.0"))
	float FadeInSeconds = 0.08f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Decals|Budget", meta=(ClampMin="0.1"))
	float FadeOutSeconds = 8.0f;

	/** Extra lifetime-decay multiplier applied per unit of rain intensity [0..1]. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Decals|Budget", meta=(ClampMin="0.0"))
	float RainWashMultiplier = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Decals|Budget", meta=(ClampMin="100.0"))
	float MaxDrawDistanceCm = 8000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Decals|Budget")
	ECountyDecalPriority DefaultPriority = ECountyDecalPriority::Normal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Decals|Budget")
	FString DefaultMaterialPath;
};

/** Input request used to spawn or pool a surface decal. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyDecalSpawnRequest
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Decals")
	ECountyDecalCategory Category = ECountyDecalCategory::TireSkidmark;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Decals")
	ECountyDecalSurfaceMaterial SurfaceMaterial = ECountyDecalSurfaceMaterial::Asphalt;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Decals")
	FVector Location = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Decals")
	FVector Normal = FVector::UpVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Decals")
	FVector Tangent = FVector::ForwardVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Decals")
	FVector SizeCm = FVector(12.0, 22.0, 48.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Decals")
	float RotationDeg = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Decals", meta=(ClampMin="0.0", ClampMax="1.0"))
	float Opacity = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Decals")
	FLinearColor Tint = FLinearColor(0.08f, 0.08f, 0.09f, 1.0f);

	/** Negative value uses category default lifetime. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Decals")
	float OverrideLifetimeSeconds = -1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Decals")
	bool bUseOverridePriority = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Decals")
	ECountyDecalPriority OverridePriority = ECountyDecalPriority::Normal;

	/** Optional ribbon identifier grouping consecutive tire skid segments. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Decals")
	int32 RibbonGroupId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Decals")
	bool bBypassSurfaceCompatibility = false;
};

/** Live pooled decal slot tracked inside the ring-buffer pool. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyDecalRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals")
	int32 DecalId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals")
	ECountyDecalCategory Category = ECountyDecalCategory::TireSkidmark;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals")
	ECountyDecalSurfaceMaterial SurfaceMaterial = ECountyDecalSurfaceMaterial::Asphalt;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals")
	ECountyDecalPriority Priority = ECountyDecalPriority::Normal;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals")
	FVector Location = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals")
	FVector Normal = FVector::UpVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals")
	FVector Tangent = FVector::ForwardVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals")
	FVector SizeCm = FVector(12.0, 22.0, 48.0);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals")
	float RotationDeg = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals")
	float InitialOpacity = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals")
	float CurrentOpacity = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals")
	FLinearColor Tint = FLinearColor::Black;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals")
	float AgeSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals")
	float LifetimeSeconds = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals")
	float FadeInSeconds = 0.08f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals")
	float FadeOutSeconds = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals")
	float RainWashMultiplier = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals")
	int32 EstimatedBytes = 2048;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals")
	int32 RibbonGroupId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals")
	int32 RibbonSegmentIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals")
	ECountyDecalLODTier LODTier = ECountyDecalLODTier::Full;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals")
	float LastDistanceToCameraCm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals")
	bool bActive = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals")
	FString MaterialPath;

	TWeakObjectPtr<UDecalComponent> SpawnedComponent;
};

/** Continuity tracker for connecting sequential tire skidmark/mud segments into smooth ribbons. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyDecalTireRibbonState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|Ribbon")
	int32 RibbonGroupId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|Ribbon")
	FString WheelKey;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|Ribbon")
	ECountyDecalCategory Category = ECountyDecalCategory::TireSkidmark;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|Ribbon")
	FVector LastWorldLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|Ribbon")
	float LastSpawnTimeSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|Ribbon")
	float LastOpacity = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|Ribbon")
	int32 SegmentCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|Ribbon")
	float TotalLengthCm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|Ribbon")
	bool bIsOpen = false;
};

/** Aggregate decal pool memory, eviction, rejection, and visibility statistics. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyDecalPoolStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|Stats")
	int32 ActiveCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|Stats")
	int32 GlobalMaxDecals = 512;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|Stats")
	int32 TotalMemoryBytes = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|Stats")
	int32 MemoryBudgetBytes = 2 * 1024 * 1024;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|Stats")
	int32 TotalSpawned = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|Stats")
	int32 EvictedByAge = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|Stats")
	int32 EvictedByCap = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|Stats")
	int32 EvictedByMemory = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|Stats")
	int32 EvictedByDistance = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|Stats")
	int32 RejectedIncompatibleSurface = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|Stats")
	int32 VisibleFullLOD = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|Stats")
	int32 VisibleMediumLOD = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|Stats")
	int32 VisibleLowLOD = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|Stats")
	int32 CulledByDistance = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|Stats")
	TMap<ECountyDecalCategory, int32> ActivePerCategory;
};

/** Per-decal entry emitted by BuildLODReport. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyDecalLODReportEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|LOD")
	int32 DecalId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|LOD")
	ECountyDecalCategory Category = ECountyDecalCategory::TireSkidmark;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|LOD")
	float DistanceCm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|LOD")
	ECountyDecalLODTier LODTier = ECountyDecalLODTier::Full;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|LOD")
	float Opacity = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|LOD")
	float ScreenSizeEstimate = 0.0f;
};

/** Snapshot report summarizing LOD distribution and draw-cost weight from a camera viewpoint. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyDecalLODReport
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|LOD")
	FVector CameraLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|LOD")
	int32 TotalEvaluated = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|LOD")
	int32 FullLODCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|LOD")
	int32 MediumLODCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|LOD")
	int32 LowLODCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|LOD")
	int32 CulledCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|LOD")
	float EstimatedDrawCostScore = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decals|LOD")
	TArray<FCountyDecalLODReportEntry> Entries;
};

/** Request describing a pooled VFX burst or continuous puff. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyVFXTriggerRequest
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="VFX")
	ECountyVFXEffectType EffectType = ECountyVFXEffectType::Sparks;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="VFX")
	FVector Location = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="VFX")
	FVector Direction = FVector::UpVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="VFX", meta=(ClampMin="0.05"))
	float Scale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="VFX", meta=(ClampMin="0.0", ClampMax="1.0"))
	float Intensity01 = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="VFX", meta=(ClampMin="0.05"))
	float DurationSeconds = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="VFX")
	FLinearColor ColorTint = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="VFX")
	ECountyDecalSurfaceMaterial SurfaceMaterial = ECountyDecalSurfaceMaterial::Asphalt;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="VFX")
	ECountyDecalPriority Priority = ECountyDecalPriority::Normal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="VFX")
	FString SourceTag;
};

/** Enqueued VFX trigger entry prepared for Niagara or fallback emitter dispatch. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyVFXQueuedEvent
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="VFX")
	int32 EventId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="VFX")
	FCountyVFXTriggerRequest Request;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="VFX")
	float QueuedTimeSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="VFX")
	float DistanceToCameraCm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="VFX")
	float EffectiveScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="VFX")
	FString ResolvedSystemPath;
};

/** Queue throughput and budget statistics for the pooled VFX trigger queue. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyVFXPoolStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="VFX|Stats")
	int32 PendingCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="VFX|Stats")
	int32 MaxQueueCapacity = 192;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="VFX|Stats")
	int32 MaxDispatchesPerFrame = 24;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="VFX|Stats")
	int32 TotalEnqueued = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="VFX|Stats")
	int32 TotalDispatched = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="VFX|Stats")
	int32 DroppedByDistance = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="VFX|Stats")
	int32 DroppedByBudget = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="VFX|Stats")
	TMap<ECountyVFXEffectType, int32> DispatchedPerType;
};

/**
 * Pooled Surface Decal & VFX Trigger Queue Subsystem (UE 5.9).
 *
 * Enforces strict per-category caps, global byte budgets, priority/age/distance ring-buffer
 * eviction, physical surface compatibility rules, continuous tire-skid ribbons, rain-wash
 * decay curves, LOD culling diagnostics, and a bounded per-frame VFX trigger queue.
 */
UCLASS()
class TP_THIRDPERSON_API UCountySurfaceDecalPoolSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	// --- Budget & Pool Configuration ---

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Decals")
	void SetGlobalBudgets(int32 InGlobalMaxDecals, int32 InMemoryBudgetBytes);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Decals")
	void SetCategoryBudget(const FCountyDecalCategoryBudget& Budget);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Decals")
	FCountyDecalCategoryBudget GetCategoryBudget(ECountyDecalCategory Category) const;

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Decals")
	void ClearAllDecals();

	// --- Decal Spawning, Tire Ribbons & Simulation ---

	/** Attempts to pool a decal. Returns valid DecalId or INDEX_NONE if rejected by rules/budget. */
	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Decals")
	int32 SpawnPooledDecal(const FCountyDecalSpawnRequest& Request);

	/** Tracks wheel contact continuity and spawns an oriented skid/mud ribbon segment. */
	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Decals")
	int32 SubmitTireSkidSegment(
		const FString& WheelKey,
		ECountyDecalCategory Category,
		ECountyDecalSurfaceMaterial SurfaceMaterial,
		const FVector& ContactWorldLocation,
		const FVector& SurfaceNormal,
		float WidthCm,
		float Opacity,
		const FLinearColor& Tint);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Decals")
	void BreakTireRibbon(const FString& WheelKey);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Decals")
	bool GetTireRibbonState(const FString& WheelKey, FCountyDecalTireRibbonState& OutState) const;

	/** Advances age, rain-wash acceleration, fade curves, eviction, and LOD classification. */
	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Decals")
	void AdvancePoolSimulation(float DeltaSeconds, float RainIntensity01, const FVector& CameraLocation);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Decals")
	bool FindDecalById(int32 DecalId, FCountyDecalRecord& OutRecord) const;

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Decals")
	const TArray<FCountyDecalRecord>& GetAllDecalRecords() const { return DecalPool; }

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Decals")
	FCountyDecalPoolStats GetPoolStats() const;

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Decals")
	FCountyDecalLODReport BuildLODReport(const FVector& CameraLocation, float FOVDegrees = 90.0f) const;

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Decals")
	bool RemoveDecalById(int32 DecalId);

	// --- Pooled VFX Trigger Queue ---

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|VFX")
	void SetVFXBudgets(int32 InMaxQueueCapacity, int32 InMaxDispatchesPerFrame, float InMaxCullDistanceCm);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|VFX")
	int32 EnqueueVFXTrigger(const FCountyVFXTriggerRequest& Request, const FVector& CameraLocation);

	/** Pops up to MaxDispatchesPerFrame highest-priority/nearest events for Niagara dispatch. */
	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|VFX")
	TArray<FCountyVFXQueuedEvent> FlushPendingVFXEvents(int32 OverrideMaxCount = -1);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|VFX")
	FCountyVFXPoolStats GetVFXPoolStats() const;

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|VFX")
	void ClearVFXQueue();

	// --- Pure Static Rules & Curves ---

	static FCountyDecalCategoryBudget GetDefaultCategoryBudget(ECountyDecalCategory Category);
	static FString GetDecalCategoryDisplayName(ECountyDecalCategory Category);
	static FString GetVFXEffectDisplayName(ECountyVFXEffectType EffectType);
	static FString GetDefaultVFXAssetPath(ECountyVFXEffectType EffectType);
	static float GetVFXMaxDrawDistanceCm(ECountyVFXEffectType EffectType);

	static bool IsDecalCompatibleWithSurface(ECountyDecalCategory Category, ECountyDecalSurfaceMaterial Surface);

	/** Computes smooth fade-in and fade-out opacity multiplier [0..1] over a decal's lifespan. */
	static float EvaluateDecalFadeAlpha(
		float AgeSeconds,
		float LifetimeSeconds,
		float FadeInSeconds,
		float FadeOutSeconds);

	static ECountyDecalLODTier ClassifyDecalLOD(float DistanceCm, float MaxDrawDistanceCm, float ScreenSizeEstimate);

	static float EstimateDecalScreenSize(float MaxExtentCm, float DistanceCm, float FOVDegrees = 90.0f);

private:
	void InitDefaultBudgets();
	int32 CountActiveInCategory(ECountyDecalCategory Category) const;
	int32 EvictBestCandidate(bool bRestrictToCategory, ECountyDecalCategory Category, const FVector& ReferenceLocation);
	void EnforceGlobalBudgets(const FVector& ReferenceLocation);
	void RecomputeMemoryAndActiveCounters();
	void DestroyDecalVisual(FCountyDecalRecord& Record) const;

	TMap<ECountyDecalCategory, FCountyDecalCategoryBudget> CategoryBudgets;
	TArray<FCountyDecalRecord> DecalPool;
	TMap<FString, FCountyDecalTireRibbonState> ActiveTireRibbons;

	int32 GlobalMaxDecals = 512;
	int32 MemoryBudgetBytes = 2 * 1024 * 1024;
	int32 NextDecalId = 1;
	int32 NextRibbonGroupId = 1;
	float PoolSimTimeSeconds = 0.0f;

	// Running telemetry counters.
	int32 CurrentMemoryBytes = 0;
	int32 CurrentActiveCount = 0;
	int32 TotalSpawnedCount = 0;
	int32 EvictedByAgeCount = 0;
	int32 EvictedByCapCount = 0;
	int32 EvictedByMemoryCount = 0;
	int32 EvictedByDistanceCount = 0;
	int32 RejectedIncompatibleCount = 0;
	int32 LastVisibleFull = 0;
	int32 LastVisibleMedium = 0;
	int32 LastVisibleLow = 0;
	int32 LastCulledByDistance = 0;

	// VFX trigger queue state.
	TArray<FCountyVFXQueuedEvent> PendingVFXQueue;
	TMap<ECountyVFXEffectType, int32> VFXDispatchedPerType;
	int32 MaxVFXQueueCapacity = 192;
	int32 MaxVFXDispatchesPerFrame = 24;
	float MaxVFXCullDistanceCm = 14000.0f;
	int32 NextVFXEventId = 1;
	int32 VFXTotalEnqueued = 0;
	int32 VFXTotalDispatched = 0;
	int32 VFXDroppedByDistance = 0;
	int32 VFXDroppedByBudget = 0;
};
