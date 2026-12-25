// Copyright Epic Games, Inc. All Rights Reserved.

#include "Lifecycle/CountySurfaceDecalsAndVFX.h"

#include "Algo/Sort.h"
#include "Components/DecalComponent.h"
#include "Engine/World.h"
#include "Math/UnrealMathUtility.h"

namespace CountyDecalConstants
{
	constexpr float RibbonMaxGapCm = 240.0f;
	constexpr float RibbonMinSegmentCm = 14.0f;
	constexpr float RibbonMaxTimeGapSeconds = 0.85f;
	constexpr double DegToRad = 3.14159265358979323846 / 180.0;
}

void UCountySurfaceDecalPoolSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	DecalPool.Empty();
	ActiveTireRibbons.Empty();
	PendingVFXQueue.Empty();
	VFXDispatchedPerType.Empty();
	InitDefaultBudgets();

	NextDecalId = 1;
	NextRibbonGroupId = 1;
	NextVFXEventId = 1;
	PoolSimTimeSeconds = 0.0f;
	CurrentMemoryBytes = 0;
	CurrentActiveCount = 0;
	TotalSpawnedCount = 0;
	EvictedByAgeCount = 0;
	EvictedByCapCount = 0;
	EvictedByMemoryCount = 0;
	EvictedByDistanceCount = 0;
	RejectedIncompatibleCount = 0;
	LastVisibleFull = 0;
	LastVisibleMedium = 0;
	LastVisibleLow = 0;
	LastCulledByDistance = 0;
	VFXTotalEnqueued = 0;
	VFXTotalDispatched = 0;
	VFXDroppedByDistance = 0;
	VFXDroppedByBudget = 0;
}

void UCountySurfaceDecalPoolSubsystem::Deinitialize()
{
	ClearAllDecals();
	ClearVFXQueue();
	CategoryBudgets.Empty();
	Super::Deinitialize();
}

bool UCountySurfaceDecalPoolSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game ||
		WorldType == EWorldType::PIE ||
		WorldType == EWorldType::Editor ||
		WorldType == EWorldType::GamePreview;
}

void UCountySurfaceDecalPoolSubsystem::InitDefaultBudgets()
{
	CategoryBudgets.Empty();
	const ECountyDecalCategory AllCategories[] = {
		ECountyDecalCategory::TireSkidmark,
		ECountyDecalCategory::BrakingRubber,
		ECountyDecalCategory::MudTrack,
		ECountyDecalCategory::FootstepDust,
		ECountyDecalCategory::BootPrint,
		ECountyDecalCategory::RainPuddle,
		ECountyDecalCategory::OilLeak,
		ECountyDecalCategory::ScorchMark,
		ECountyDecalCategory::BulletImpact,
		ECountyDecalCategory::GlassShard,
		ECountyDecalCategory::PaintTransfer,
		ECountyDecalCategory::LeafPile
	};

	for (ECountyDecalCategory Cat : AllCategories)
	{
		CategoryBudgets.Add(Cat, GetDefaultCategoryBudget(Cat));
	}
}

void UCountySurfaceDecalPoolSubsystem::SetGlobalBudgets(int32 InGlobalMaxDecals, int32 InMemoryBudgetBytes)
{
	GlobalMaxDecals = FMath::Clamp(InGlobalMaxDecals, 16, 4096);
	MemoryBudgetBytes = FMath::Clamp(InMemoryBudgetBytes, 64 * 1024, 64 * 1024 * 1024);
	EnforceGlobalBudgets(FVector::ZeroVector);
}

void UCountySurfaceDecalPoolSubsystem::SetCategoryBudget(const FCountyDecalCategoryBudget& Budget)
{
	FCountyDecalCategoryBudget Clamped = Budget;
	Clamped.MaxActiveCount = FMath::Clamp(Clamped.MaxActiveCount, 1, 2048);
	Clamped.EstimatedBytesPerDecal = FMath::Clamp(Clamped.EstimatedBytesPerDecal, 64, 128 * 1024);
	Clamped.DefaultLifetimeSeconds = FMath::Max(0.5f, Clamped.DefaultLifetimeSeconds);
	Clamped.MaxDrawDistanceCm = FMath::Max(100.0f, Clamped.MaxDrawDistanceCm);
	CategoryBudgets.Add(Clamped.Category, Clamped);

	while (CountActiveInCategory(Clamped.Category) > Clamped.MaxActiveCount)
	{
		const int32 Evicted = EvictBestCandidate(true, Clamped.Category, FVector::ZeroVector);
		if (Evicted == INDEX_NONE)
		{
			break;
		}
		++EvictedByCapCount;
	}
	RecomputeMemoryAndActiveCounters();
}

FCountyDecalCategoryBudget UCountySurfaceDecalPoolSubsystem::GetCategoryBudget(ECountyDecalCategory Category) const
{
	if (const FCountyDecalCategoryBudget* Found = CategoryBudgets.Find(Category))
	{
		return *Found;
	}
	return GetDefaultCategoryBudget(Category);
}

void UCountySurfaceDecalPoolSubsystem::ClearAllDecals()
{
	for (FCountyDecalRecord& Rec : DecalPool)
	{
		DestroyDecalVisual(Rec);
	}
	DecalPool.Empty();
	ActiveTireRibbons.Empty();
	CurrentMemoryBytes = 0;
	CurrentActiveCount = 0;
	LastVisibleFull = 0;
	LastVisibleMedium = 0;
	LastVisibleLow = 0;
	LastCulledByDistance = 0;
}

int32 UCountySurfaceDecalPoolSubsystem::SpawnPooledDecal(const FCountyDecalSpawnRequest& Request)
{
	if (!Request.bBypassSurfaceCompatibility &&
		!IsDecalCompatibleWithSurface(Request.Category, Request.SurfaceMaterial))
	{
		++RejectedIncompatibleCount;
		return INDEX_NONE;
	}

	const FCountyDecalCategoryBudget Budget = GetCategoryBudget(Request.Category);

	// Enforce per-category cap via ring-buffer eviction before allocating.
	while (CountActiveInCategory(Request.Category) >= Budget.MaxActiveCount)
	{
		const int32 Evicted = EvictBestCandidate(true, Request.Category, Request.Location);
		if (Evicted == INDEX_NONE)
		{
			return INDEX_NONE;
		}
		++EvictedByCapCount;
	}

	// Enforce global count and memory caps prior to insertion.
	while (CurrentActiveCount >= GlobalMaxDecals)
	{
		const int32 Evicted = EvictBestCandidate(false, Request.Category, Request.Location);
		if (Evicted == INDEX_NONE)
		{
			return INDEX_NONE;
		}
		++EvictedByCapCount;
	}
	while (CurrentMemoryBytes + Budget.EstimatedBytesPerDecal > MemoryBudgetBytes)
	{
		const int32 Evicted = EvictBestCandidate(false, Request.Category, Request.Location);
		if (Evicted == INDEX_NONE)
		{
			return INDEX_NONE;
		}
		++EvictedByMemoryCount;
	}

	FCountyDecalRecord Record;
	Record.DecalId = NextDecalId++;
	Record.Category = Request.Category;
	Record.SurfaceMaterial = Request.SurfaceMaterial;
	Record.Priority = Request.bUseOverridePriority ? Request.OverridePriority : Budget.DefaultPriority;
	Record.Location = Request.Location;
	Record.Normal = Request.Normal.GetSafeNormal();
	if (Record.Normal.IsNearlyZero())
	{
		Record.Normal = FVector::UpVector;
	}
	Record.Tangent = Request.Tangent.GetSafeNormal();
	if (Record.Tangent.IsNearlyZero())
	{
		Record.Tangent = FVector::ForwardVector;
	}
	Record.SizeCm = FVector(
		FMath::Max(1.0, Request.SizeCm.X),
		FMath::Max(1.0, Request.SizeCm.Y),
		FMath::Max(1.0, Request.SizeCm.Z));
	Record.RotationDeg = Request.RotationDeg;
	Record.InitialOpacity = FMath::Clamp(Request.Opacity, 0.0f, 1.0f);
	Record.LifetimeSeconds = (Request.OverrideLifetimeSeconds > 0.0f)
		? Request.OverrideLifetimeSeconds
		: Budget.DefaultLifetimeSeconds;
	Record.FadeInSeconds = FMath::Min(Budget.FadeInSeconds, Record.LifetimeSeconds * 0.25f);
	Record.FadeOutSeconds = FMath::Min(Budget.FadeOutSeconds, Record.LifetimeSeconds * 0.65f);
	Record.RainWashMultiplier = Budget.RainWashMultiplier;
	Record.AgeSeconds = 0.0f;
	Record.CurrentOpacity = Record.InitialOpacity * EvaluateDecalFadeAlpha(0.0f, Record.LifetimeSeconds, Record.FadeInSeconds, Record.FadeOutSeconds);
	Record.Tint = Request.Tint;
	Record.EstimatedBytes = Budget.EstimatedBytesPerDecal;
	Record.RibbonGroupId = Request.RibbonGroupId;
	Record.LODTier = ECountyDecalLODTier::Full;
	Record.bActive = true;
	Record.MaterialPath = Budget.DefaultMaterialPath;

	DecalPool.Add(Record);
	++TotalSpawnedCount;
	RecomputeMemoryAndActiveCounters();
	return Record.DecalId;
}

int32 UCountySurfaceDecalPoolSubsystem::SubmitTireSkidSegment(
	const FString& WheelKey,
	ECountyDecalCategory Category,
	ECountyDecalSurfaceMaterial SurfaceMaterial,
	const FVector& ContactWorldLocation,
	const FVector& SurfaceNormal,
	float WidthCm,
	float Opacity,
	const FLinearColor& Tint)
{
	if (!IsDecalCompatibleWithSurface(Category, SurfaceMaterial))
	{
		++RejectedIncompatibleCount;
		return INDEX_NONE;
	}

	FCountyDecalTireRibbonState& Ribbon = ActiveTireRibbons.FindOrAdd(WheelKey);
	const bool bHasPrevious = Ribbon.bIsOpen &&
		(PoolSimTimeSeconds - Ribbon.LastSpawnTimeSeconds) <= CountyDecalConstants::RibbonMaxTimeGapSeconds &&
		Ribbon.Category == Category;

	if (!bHasPrevious)
	{
		// Start a new continuous ribbon chain.
		Ribbon.RibbonGroupId = NextRibbonGroupId++;
		Ribbon.WheelKey = WheelKey;
		Ribbon.Category = Category;
		Ribbon.LastWorldLocation = ContactWorldLocation;
		Ribbon.LastSpawnTimeSeconds = PoolSimTimeSeconds;
		Ribbon.LastOpacity = FMath::Clamp(Opacity, 0.0f, 1.0f);
		Ribbon.SegmentCount = 0;
		Ribbon.TotalLengthCm = 0.0f;
		Ribbon.bIsOpen = true;
		return INDEX_NONE;
	}

	const FVector Delta = ContactWorldLocation - Ribbon.LastWorldLocation;
	const float SegmentLenCm = static_cast<float>(Delta.Size());

	if (SegmentLenCm < CountyDecalConstants::RibbonMinSegmentCm)
	{
		return INDEX_NONE;
	}

	// If wheel hopped or teleported past continuity gap, break and restart ribbon cleanly.
	if (SegmentLenCm > CountyDecalConstants::RibbonMaxGapCm)
	{
		Ribbon.RibbonGroupId = NextRibbonGroupId++;
		Ribbon.LastWorldLocation = ContactWorldLocation;
		Ribbon.LastSpawnTimeSeconds = PoolSimTimeSeconds;
		Ribbon.LastOpacity = FMath::Clamp(Opacity, 0.0f, 1.0f);
		Ribbon.SegmentCount = 0;
		Ribbon.TotalLengthCm = 0.0f;
		return INDEX_NONE;
	}

	const FVector Midpoint = (Ribbon.LastWorldLocation + ContactWorldLocation) * 0.5;
	const FVector TravelDir = Delta.GetSafeNormal();
	const float YawDeg = static_cast<float>(FMath::Atan2(TravelDir.Y, TravelDir.X) / CountyDecalConstants::DegToRad);
	const float BlendedOpacity = FMath::Lerp(Ribbon.LastOpacity, FMath::Clamp(Opacity, 0.0f, 1.0f), 0.5f);

	FCountyDecalSpawnRequest Req;
	Req.Category = Category;
	Req.SurfaceMaterial = SurfaceMaterial;
	Req.Location = Midpoint;
	Req.Normal = SurfaceNormal;
	Req.Tangent = TravelDir;
	Req.SizeCm = FVector(10.0, FMath::Max(6.0f, WidthCm), SegmentLenCm * 1.12f);
	Req.RotationDeg = YawDeg;
	Req.Opacity = BlendedOpacity;
	Req.Tint = Tint;
	Req.RibbonGroupId = Ribbon.RibbonGroupId;

	const int32 SpawnedId = SpawnPooledDecal(Req);
	if (SpawnedId != INDEX_NONE)
	{
		// Record segment index back onto the spawned decal record.
		if (FCountyDecalRecord* Rec = DecalPool.FindByPredicate([SpawnedId](const FCountyDecalRecord& R) { return R.DecalId == SpawnedId; }))
		{
			Rec->RibbonSegmentIndex = Ribbon.SegmentCount;
		}
		Ribbon.LastWorldLocation = ContactWorldLocation;
		Ribbon.LastSpawnTimeSeconds = PoolSimTimeSeconds;
		Ribbon.LastOpacity = FMath::Clamp(Opacity, 0.0f, 1.0f);
		Ribbon.SegmentCount++;
		Ribbon.TotalLengthCm += SegmentLenCm;
	}
	return SpawnedId;
}

void UCountySurfaceDecalPoolSubsystem::BreakTireRibbon(const FString& WheelKey)
{
	if (FCountyDecalTireRibbonState* Ribbon = ActiveTireRibbons.Find(WheelKey))
	{
		Ribbon->bIsOpen = false;
	}
}

bool UCountySurfaceDecalPoolSubsystem::GetTireRibbonState(const FString& WheelKey, FCountyDecalTireRibbonState& OutState) const
{
	if (const FCountyDecalTireRibbonState* Ribbon = ActiveTireRibbons.Find(WheelKey))
	{
		OutState = *Ribbon;
		return true;
	}
	return false;
}

void UCountySurfaceDecalPoolSubsystem::AdvancePoolSimulation(
	float DeltaSeconds,
	float RainIntensity01,
	const FVector& CameraLocation)
{
	if (DeltaSeconds <= 0.0f || FMath::IsNaN(DeltaSeconds))
	{
		return;
	}

	const float ClampedDt = FMath::Min(DeltaSeconds, 10.0f);
	const float ClampedRain = FMath::Clamp(RainIntensity01, 0.0f, 1.0f);
	PoolSimTimeSeconds += ClampedDt;

	LastVisibleFull = 0;
	LastVisibleMedium = 0;
	LastVisibleLow = 0;
	LastCulledByDistance = 0;

	for (int32 i = DecalPool.Num() - 1; i >= 0; --i)
	{
		FCountyDecalRecord& Rec = DecalPool[i];
		const FCountyDecalCategoryBudget Budget = GetCategoryBudget(Rec.Category);

		// Rain accelerates wash-off for tire marks, dust, boot prints, oil sheen, etc.
		// Rain puddles naturally refresh / slow their decay while it is actively raining.
		float AgeStep = ClampedDt;
		if (Rec.Category == ECountyDecalCategory::RainPuddle)
		{
			AgeStep = (ClampedRain > 0.15f) ? ClampedDt * FMath::Lerp(0.6f, 0.05f, ClampedRain) : ClampedDt * 1.4f;
		}
		else if (ClampedRain > 0.01f)
		{
			AgeStep = ClampedDt * (1.0f + Rec.RainWashMultiplier * ClampedRain);
		}

		Rec.AgeSeconds += AgeStep;
		if (Rec.AgeSeconds >= Rec.LifetimeSeconds)
		{
			DestroyDecalVisual(Rec);
			DecalPool.RemoveAtSwap(i, EAllowShrinking::No);
			++EvictedByAgeCount;
			continue;
		}

		const float FadeAlpha = EvaluateDecalFadeAlpha(
			Rec.AgeSeconds,
			Rec.LifetimeSeconds,
			Rec.FadeInSeconds,
			Rec.FadeOutSeconds);
		Rec.CurrentOpacity = Rec.InitialOpacity * FadeAlpha;

		Rec.LastDistanceToCameraCm = static_cast<float>(FVector::Dist(Rec.Location, CameraLocation));
		const float MaxExtent = static_cast<float>(FMath::Max3(Rec.SizeCm.X, Rec.SizeCm.Y, Rec.SizeCm.Z));
		const float ScreenSize = EstimateDecalScreenSize(MaxExtent, Rec.LastDistanceToCameraCm, 90.0f);
		Rec.LODTier = ClassifyDecalLOD(Rec.LastDistanceToCameraCm, Budget.MaxDrawDistanceCm, ScreenSize);

		// Automatically recycle low-priority decals drifted far beyond draw distance (1.8x).
		if (Rec.Priority == ECountyDecalPriority::Low &&
			Rec.LastDistanceToCameraCm > Budget.MaxDrawDistanceCm * 1.8f)
		{
			DestroyDecalVisual(Rec);
			DecalPool.RemoveAtSwap(i, EAllowShrinking::No);
			++EvictedByDistanceCount;
			continue;
		}

		switch (Rec.LODTier)
		{
		case ECountyDecalLODTier::Full: ++LastVisibleFull; break;
		case ECountyDecalLODTier::Medium: ++LastVisibleMedium; break;
		case ECountyDecalLODTier::Low: ++LastVisibleLow; break;
		case ECountyDecalLODTier::Culled: ++LastCulledByDistance; break;
		default: break;
		}
	}

	// Expire stale open tire ribbons that haven't received contacts recently.
	for (auto& Pair : ActiveTireRibbons)
	{
		if (Pair.Value.bIsOpen &&
			(PoolSimTimeSeconds - Pair.Value.LastSpawnTimeSeconds) > CountyDecalConstants::RibbonMaxTimeGapSeconds)
		{
			Pair.Value.bIsOpen = false;
		}
	}

	RecomputeMemoryAndActiveCounters();
}

bool UCountySurfaceDecalPoolSubsystem::FindDecalById(int32 DecalId, FCountyDecalRecord& OutRecord) const
{
	for (const FCountyDecalRecord& Rec : DecalPool)
	{
		if (Rec.DecalId == DecalId)
		{
			OutRecord = Rec;
			return true;
		}
	}
	return false;
}

bool UCountySurfaceDecalPoolSubsystem::RemoveDecalById(int32 DecalId)
{
	for (int32 i = 0; i < DecalPool.Num(); ++i)
	{
		if (DecalPool[i].DecalId == DecalId)
		{
			DestroyDecalVisual(DecalPool[i]);
			DecalPool.RemoveAtSwap(i, EAllowShrinking::No);
			RecomputeMemoryAndActiveCounters();
			return true;
		}
	}
	return false;
}

FCountyDecalPoolStats UCountySurfaceDecalPoolSubsystem::GetPoolStats() const
{
	FCountyDecalPoolStats Stats;
	Stats.ActiveCount = CurrentActiveCount;
	Stats.GlobalMaxDecals = GlobalMaxDecals;
	Stats.TotalMemoryBytes = CurrentMemoryBytes;
	Stats.MemoryBudgetBytes = MemoryBudgetBytes;
	Stats.TotalSpawned = TotalSpawnedCount;
	Stats.EvictedByAge = EvictedByAgeCount;
	Stats.EvictedByCap = EvictedByCapCount;
	Stats.EvictedByMemory = EvictedByMemoryCount;
	Stats.EvictedByDistance = EvictedByDistanceCount;
	Stats.RejectedIncompatibleSurface = RejectedIncompatibleCount;
	Stats.VisibleFullLOD = LastVisibleFull;
	Stats.VisibleMediumLOD = LastVisibleMedium;
	Stats.VisibleLowLOD = LastVisibleLow;
	Stats.CulledByDistance = LastCulledByDistance;

	for (const FCountyDecalRecord& Rec : DecalPool)
	{
		int32& Count = Stats.ActivePerCategory.FindOrAdd(Rec.Category);
		++Count;
	}
	return Stats;
}

FCountyDecalLODReport UCountySurfaceDecalPoolSubsystem::BuildLODReport(const FVector& CameraLocation, float FOVDegrees) const
{
	FCountyDecalLODReport Report;
	Report.CameraLocation = CameraLocation;
	Report.TotalEvaluated = DecalPool.Num();
	Report.Entries.Reserve(DecalPool.Num());

	for (const FCountyDecalRecord& Rec : DecalPool)
	{
		const FCountyDecalCategoryBudget Budget = GetCategoryBudget(Rec.Category);
		const float DistCm = static_cast<float>(FVector::Dist(Rec.Location, CameraLocation));
		const float MaxExtent = static_cast<float>(FMath::Max3(Rec.SizeCm.X, Rec.SizeCm.Y, Rec.SizeCm.Z));
		const float ScreenSize = EstimateDecalScreenSize(MaxExtent, DistCm, FOVDegrees);
		const ECountyDecalLODTier Tier = ClassifyDecalLOD(DistCm, Budget.MaxDrawDistanceCm, ScreenSize);

		FCountyDecalLODReportEntry Entry;
		Entry.DecalId = Rec.DecalId;
		Entry.Category = Rec.Category;
		Entry.DistanceCm = DistCm;
		Entry.LODTier = Tier;
		Entry.Opacity = Rec.CurrentOpacity;
		Entry.ScreenSizeEstimate = ScreenSize;
		Report.Entries.Add(Entry);

		switch (Tier)
		{
		case ECountyDecalLODTier::Full:
			++Report.FullLODCount;
			Report.EstimatedDrawCostScore += 1.0f;
			break;
		case ECountyDecalLODTier::Medium:
			++Report.MediumLODCount;
			Report.EstimatedDrawCostScore += 0.55f;
			break;
		case ECountyDecalLODTier::Low:
			++Report.LowLODCount;
			Report.EstimatedDrawCostScore += 0.25f;
			break;
		case ECountyDecalLODTier::Culled:
			++Report.CulledCount;
			break;
		default:
			break;
		}
	}

	return Report;
}

// --- Pooled VFX Trigger Queue ---

void UCountySurfaceDecalPoolSubsystem::SetVFXBudgets(
	int32 InMaxQueueCapacity,
	int32 InMaxDispatchesPerFrame,
	float InMaxCullDistanceCm)
{
	MaxVFXQueueCapacity = FMath::Clamp(InMaxQueueCapacity, 16, 2048);
	MaxVFXDispatchesPerFrame = FMath::Clamp(InMaxDispatchesPerFrame, 1, 256);
	MaxVFXCullDistanceCm = FMath::Max(500.0f, InMaxCullDistanceCm);
}

int32 UCountySurfaceDecalPoolSubsystem::EnqueueVFXTrigger(
	const FCountyVFXTriggerRequest& Request,
	const FVector& CameraLocation)
{
	const float DistCm = static_cast<float>(FVector::Dist(Request.Location, CameraLocation));
	const float EffectMaxDist = FMath::Min(MaxVFXCullDistanceCm, GetVFXMaxDrawDistanceCm(Request.EffectType));

	if (DistCm > EffectMaxDist && Request.Priority != ECountyDecalPriority::Critical)
	{
		++VFXDroppedByDistance;
		return INDEX_NONE;
	}

	if (PendingVFXQueue.Num() >= MaxVFXQueueCapacity)
	{
		// Evict lowest-priority farthest entry if incoming event is higher priority or closer.
		int32 WorstIdx = INDEX_NONE;
		float WorstScore = -1.0f;
		for (int32 i = 0; i < PendingVFXQueue.Num(); ++i)
		{
			const float Score = (3.0f - static_cast<float>(PendingVFXQueue[i].Request.Priority)) * 100000.0f +
				PendingVFXQueue[i].DistanceToCameraCm;
			if (Score > WorstScore)
			{
				WorstScore = Score;
				WorstIdx = i;
			}
		}

		const float NewScore = (3.0f - static_cast<float>(Request.Priority)) * 100000.0f + DistCm;
		if (WorstIdx == INDEX_NONE || NewScore >= WorstScore)
		{
			++VFXDroppedByBudget;
			return INDEX_NONE;
		}
		PendingVFXQueue.RemoveAtSwap(WorstIdx, EAllowShrinking::No);
		++VFXDroppedByBudget;
	}

	FCountyVFXQueuedEvent Event;
	Event.EventId = NextVFXEventId++;
	Event.Request = Request;
	Event.Request.Direction = Request.Direction.GetSafeNormal();
	if (Event.Request.Direction.IsNearlyZero())
	{
		Event.Request.Direction = FVector::UpVector;
	}
	Event.Request.Intensity01 = FMath::Clamp(Request.Intensity01, 0.0f, 1.0f);
	Event.QueuedTimeSeconds = PoolSimTimeSeconds;
	Event.DistanceToCameraCm = DistCm;
	Event.EffectiveScale = FMath::Max(0.05f, Request.Scale * FMath::Lerp(0.55f, 1.25f, Event.Request.Intensity01));
	Event.ResolvedSystemPath = GetDefaultVFXAssetPath(Request.EffectType);

	PendingVFXQueue.Add(Event);
	++VFXTotalEnqueued;
	return Event.EventId;
}

TArray<FCountyVFXQueuedEvent> UCountySurfaceDecalPoolSubsystem::FlushPendingVFXEvents(int32 OverrideMaxCount)
{
	const int32 MaxCount = (OverrideMaxCount > 0) ? OverrideMaxCount : MaxVFXDispatchesPerFrame;
	TArray<FCountyVFXQueuedEvent> Dispatched;

	if (PendingVFXQueue.Num() == 0)
	{
		return Dispatched;
	}

	Algo::Sort(PendingVFXQueue, [](const FCountyVFXQueuedEvent& A, const FCountyVFXQueuedEvent& B)
	{
		if (A.Request.Priority != B.Request.Priority)
		{
			return static_cast<uint8>(A.Request.Priority) > static_cast<uint8>(B.Request.Priority);
		}
		if (!FMath::IsNearlyEqual(A.DistanceToCameraCm, B.DistanceToCameraCm, 10.0f))
		{
			return A.DistanceToCameraCm < B.DistanceToCameraCm;
		}
		return A.EventId < B.EventId;
	});

	const int32 EmitCount = FMath::Min(MaxCount, PendingVFXQueue.Num());
	Dispatched.Reserve(EmitCount);
	for (int32 i = 0; i < EmitCount; ++i)
	{
		const FCountyVFXQueuedEvent& Evt = PendingVFXQueue[i];
		Dispatched.Add(Evt);
		int32& Count = VFXDispatchedPerType.FindOrAdd(Evt.Request.EffectType);
		++Count;
		++VFXTotalDispatched;
	}
	PendingVFXQueue.RemoveAt(0, EmitCount, EAllowShrinking::No);
	return Dispatched;
}

FCountyVFXPoolStats UCountySurfaceDecalPoolSubsystem::GetVFXPoolStats() const
{
	FCountyVFXPoolStats Stats;
	Stats.PendingCount = PendingVFXQueue.Num();
	Stats.MaxQueueCapacity = MaxVFXQueueCapacity;
	Stats.MaxDispatchesPerFrame = MaxVFXDispatchesPerFrame;
	Stats.TotalEnqueued = VFXTotalEnqueued;
	Stats.TotalDispatched = VFXTotalDispatched;
	Stats.DroppedByDistance = VFXDroppedByDistance;
	Stats.DroppedByBudget = VFXDroppedByBudget;
	Stats.DispatchedPerType = VFXDispatchedPerType;
	return Stats;
}

void UCountySurfaceDecalPoolSubsystem::ClearVFXQueue()
{
	PendingVFXQueue.Empty();
}

// --- Pure Static Rules & Curves ---

FCountyDecalCategoryBudget UCountySurfaceDecalPoolSubsystem::GetDefaultCategoryBudget(ECountyDecalCategory Category)
{
	FCountyDecalCategoryBudget B;
	B.Category = Category;

	switch (Category)
	{
	case ECountyDecalCategory::TireSkidmark:
		B.MaxActiveCount = 128; B.EstimatedBytesPerDecal = 1536; B.DefaultLifetimeSeconds = 110.0f;
		B.FadeInSeconds = 0.04f; B.FadeOutSeconds = 16.0f; B.RainWashMultiplier = 2.6f; B.MaxDrawDistanceCm = 9500.0f;
		B.DefaultPriority = ECountyDecalPriority::Normal;
		B.DefaultMaterialPath = TEXT("/Game/County/Materials/Decals/M_Decal_TireSkid.M_Decal_TireSkid");
		break;
	case ECountyDecalCategory::BrakingRubber:
		B.MaxActiveCount = 96; B.EstimatedBytesPerDecal = 1536; B.DefaultLifetimeSeconds = 135.0f;
		B.FadeInSeconds = 0.03f; B.FadeOutSeconds = 20.0f; B.RainWashMultiplier = 1.9f; B.MaxDrawDistanceCm = 9500.0f;
		B.DefaultPriority = ECountyDecalPriority::Normal;
		B.DefaultMaterialPath = TEXT("/Game/County/Materials/Decals/M_Decal_BrakingRubber.M_Decal_BrakingRubber");
		break;
	case ECountyDecalCategory::MudTrack:
		B.MaxActiveCount = 80; B.EstimatedBytesPerDecal = 1792; B.DefaultLifetimeSeconds = 75.0f;
		B.FadeInSeconds = 0.05f; B.FadeOutSeconds = 14.0f; B.RainWashMultiplier = 4.2f; B.MaxDrawDistanceCm = 6500.0f;
		B.DefaultPriority = ECountyDecalPriority::Low;
		B.DefaultMaterialPath = TEXT("/Game/County/Materials/Decals/M_Decal_MudTrack.M_Decal_MudTrack");
		break;
	case ECountyDecalCategory::FootstepDust:
		B.MaxActiveCount = 64; B.EstimatedBytesPerDecal = 1024; B.DefaultLifetimeSeconds = 12.0f;
		B.FadeInSeconds = 0.08f; B.FadeOutSeconds = 4.5f; B.RainWashMultiplier = 5.5f; B.MaxDrawDistanceCm = 3200.0f;
		B.DefaultPriority = ECountyDecalPriority::Low;
		B.DefaultMaterialPath = TEXT("/Game/County/Materials/Decals/M_Decal_FootstepDust.M_Decal_FootstepDust");
		break;
	case ECountyDecalCategory::BootPrint:
		B.MaxActiveCount = 96; B.EstimatedBytesPerDecal = 1024; B.DefaultLifetimeSeconds = 42.0f;
		B.FadeInSeconds = 0.03f; B.FadeOutSeconds = 10.0f; B.RainWashMultiplier = 4.8f; B.MaxDrawDistanceCm = 3600.0f;
		B.DefaultPriority = ECountyDecalPriority::Low;
		B.DefaultMaterialPath = TEXT("/Game/County/Materials/Decals/M_Decal_BootPrint.M_Decal_BootPrint");
		break;
	case ECountyDecalCategory::RainPuddle:
		B.MaxActiveCount = 48; B.EstimatedBytesPerDecal = 4096; B.DefaultLifetimeSeconds = 180.0f;
		B.FadeInSeconds = 1.5f; B.FadeOutSeconds = 25.0f; B.RainWashMultiplier = 0.0f; B.MaxDrawDistanceCm = 11000.0f;
		B.DefaultPriority = ECountyDecalPriority::Normal;
		B.DefaultMaterialPath = TEXT("/Game/County/Materials/Decals/M_Decal_RainPuddle.M_Decal_RainPuddle");
		break;
	case ECountyDecalCategory::OilLeak:
		B.MaxActiveCount = 40; B.EstimatedBytesPerDecal = 2560; B.DefaultLifetimeSeconds = 240.0f;
		B.FadeInSeconds = 0.4f; B.FadeOutSeconds = 30.0f; B.RainWashMultiplier = 1.2f; B.MaxDrawDistanceCm = 6200.0f;
		B.DefaultPriority = ECountyDecalPriority::High;
		B.DefaultMaterialPath = TEXT("/Game/County/Materials/Decals/M_Decal_OilLeak.M_Decal_OilLeak");
		break;
	case ECountyDecalCategory::ScorchMark:
		B.MaxActiveCount = 32; B.EstimatedBytesPerDecal = 3072; B.DefaultLifetimeSeconds = 300.0f;
		B.FadeInSeconds = 0.05f; B.FadeOutSeconds = 40.0f; B.RainWashMultiplier = 0.85f; B.MaxDrawDistanceCm = 12000.0f;
		B.DefaultPriority = ECountyDecalPriority::High;
		B.DefaultMaterialPath = TEXT("/Game/County/Materials/Decals/M_Decal_ScorchMark.M_Decal_ScorchMark");
		break;
	case ECountyDecalCategory::BulletImpact:
		B.MaxActiveCount = 80; B.EstimatedBytesPerDecal = 1280; B.DefaultLifetimeSeconds = 160.0f;
		B.FadeInSeconds = 0.01f; B.FadeOutSeconds = 18.0f; B.RainWashMultiplier = 0.25f; B.MaxDrawDistanceCm = 5500.0f;
		B.DefaultPriority = ECountyDecalPriority::High;
		B.DefaultMaterialPath = TEXT("/Game/County/Materials/Decals/M_Decal_BulletImpact.M_Decal_BulletImpact");
		break;
	case ECountyDecalCategory::GlassShard:
		B.MaxActiveCount = 48; B.EstimatedBytesPerDecal = 2048; B.DefaultLifetimeSeconds = 140.0f;
		B.FadeInSeconds = 0.02f; B.FadeOutSeconds = 15.0f; B.RainWashMultiplier = 0.15f; B.MaxDrawDistanceCm = 4800.0f;
		B.DefaultPriority = ECountyDecalPriority::Normal;
		B.DefaultMaterialPath = TEXT("/Game/County/Materials/Decals/M_Decal_GlassShard.M_Decal_GlassShard");
		break;
	case ECountyDecalCategory::PaintTransfer:
		B.MaxActiveCount = 36; B.EstimatedBytesPerDecal = 1536; B.DefaultLifetimeSeconds = 200.0f;
		B.FadeInSeconds = 0.02f; B.FadeOutSeconds = 20.0f; B.RainWashMultiplier = 0.55f; B.MaxDrawDistanceCm = 6500.0f;
		B.DefaultPriority = ECountyDecalPriority::High;
		B.DefaultMaterialPath = TEXT("/Game/County/Materials/Decals/M_Decal_PaintTransfer.M_Decal_PaintTransfer");
		break;
	case ECountyDecalCategory::LeafPile:
		B.MaxActiveCount = 48; B.EstimatedBytesPerDecal = 3072; B.DefaultLifetimeSeconds = 260.0f;
		B.FadeInSeconds = 0.6f; B.FadeOutSeconds = 24.0f; B.RainWashMultiplier = 1.6f; B.MaxDrawDistanceCm = 8500.0f;
		B.DefaultPriority = ECountyDecalPriority::Low;
		B.DefaultMaterialPath = TEXT("/Game/County/Materials/Decals/M_Decal_LeafPile.M_Decal_LeafPile");
		break;
	default:
		break;
	}
	return B;
}

FString UCountySurfaceDecalPoolSubsystem::GetDecalCategoryDisplayName(ECountyDecalCategory Category)
{
	switch (Category)
	{
	case ECountyDecalCategory::TireSkidmark: return TEXT("Tire Skidmark");
	case ECountyDecalCategory::BrakingRubber: return TEXT("Braking Rubber");
	case ECountyDecalCategory::MudTrack: return TEXT("Mud Track");
	case ECountyDecalCategory::FootstepDust: return TEXT("Footstep Dust");
	case ECountyDecalCategory::BootPrint: return TEXT("Boot Print");
	case ECountyDecalCategory::RainPuddle: return TEXT("Rain Puddle");
	case ECountyDecalCategory::OilLeak: return TEXT("Oil Leak");
	case ECountyDecalCategory::ScorchMark: return TEXT("Scorch Mark");
	case ECountyDecalCategory::BulletImpact: return TEXT("Bullet Impact");
	case ECountyDecalCategory::GlassShard: return TEXT("Glass Shard");
	case ECountyDecalCategory::PaintTransfer: return TEXT("Paint Transfer");
	case ECountyDecalCategory::LeafPile: return TEXT("Leaf Pile");
	default: return TEXT("Unknown");
	}
}

FString UCountySurfaceDecalPoolSubsystem::GetVFXEffectDisplayName(ECountyVFXEffectType EffectType)
{
	switch (EffectType)
	{
	case ECountyVFXEffectType::Sparks: return TEXT("Sparks");
	case ECountyVFXEffectType::ExhaustPuff: return TEXT("Exhaust Puff");
	case ECountyVFXEffectType::Steam: return TEXT("Steam");
	case ECountyVFXEffectType::TireSmoke: return TEXT("Tire Smoke");
	case ECountyVFXEffectType::WaterSpray: return TEXT("Water Spray");
	case ECountyVFXEffectType::SplashRing: return TEXT("Splash Ring");
	case ECountyVFXEffectType::DustPlume: return TEXT("Dust Plume");
	case ECountyVFXEffectType::LightningArc: return TEXT("Lightning Arc");
	case ECountyVFXEffectType::BonfireEmbers: return TEXT("Bonfire Embers");
	case ECountyVFXEffectType::CookingSizzleSteam: return TEXT("Cooking Sizzle Steam");
	default: return TEXT("Unknown");
	}
}

FString UCountySurfaceDecalPoolSubsystem::GetDefaultVFXAssetPath(ECountyVFXEffectType EffectType)
{
	switch (EffectType)
	{
	case ECountyVFXEffectType::Sparks: return TEXT("/Game/County/VFX/NS_Sparks.NS_Sparks");
	case ECountyVFXEffectType::ExhaustPuff: return TEXT("/Game/County/VFX/NS_ExhaustPuff.NS_ExhaustPuff");
	case ECountyVFXEffectType::Steam: return TEXT("/Game/County/VFX/NS_Steam.NS_Steam");
	case ECountyVFXEffectType::TireSmoke: return TEXT("/Game/County/VFX/NS_TireSmoke.NS_TireSmoke");
	case ECountyVFXEffectType::WaterSpray: return TEXT("/Game/County/VFX/NS_WaterSpray.NS_WaterSpray");
	case ECountyVFXEffectType::SplashRing: return TEXT("/Game/County/VFX/NS_SplashRing.NS_SplashRing");
	case ECountyVFXEffectType::DustPlume: return TEXT("/Game/County/VFX/NS_DustPlume.NS_DustPlume");
	case ECountyVFXEffectType::LightningArc: return TEXT("/Game/County/VFX/NS_LightningArc.NS_LightningArc");
	case ECountyVFXEffectType::BonfireEmbers: return TEXT("/Game/County/VFX/NS_BonfireEmbers.NS_BonfireEmbers");
	case ECountyVFXEffectType::CookingSizzleSteam: return TEXT("/Game/County/VFX/NS_CookingSizzleSteam.NS_CookingSizzleSteam");
	default: return FString();
	}
}

float UCountySurfaceDecalPoolSubsystem::GetVFXMaxDrawDistanceCm(ECountyVFXEffectType EffectType)
{
	switch (EffectType)
	{
	case ECountyVFXEffectType::LightningArc: return 65000.0f;
	case ECountyVFXEffectType::TireSmoke: return 14000.0f;
	case ECountyVFXEffectType::DustPlume: return 12000.0f;
	case ECountyVFXEffectType::WaterSpray: return 10000.0f;
	case ECountyVFXEffectType::SplashRing: return 9000.0f;
	case ECountyVFXEffectType::BonfireEmbers: return 7500.0f;
	case ECountyVFXEffectType::ExhaustPuff: return 6500.0f;
	case ECountyVFXEffectType::Steam: return 6000.0f;
	case ECountyVFXEffectType::Sparks: return 5500.0f;
	case ECountyVFXEffectType::CookingSizzleSteam: return 2600.0f;
	default: return 8000.0f;
	}
}

bool UCountySurfaceDecalPoolSubsystem::IsDecalCompatibleWithSurface(
	ECountyDecalCategory Category,
	ECountyDecalSurfaceMaterial Surface)
{
	// No static surface decals stick to open water surfaces.
	if (Surface == ECountyDecalSurfaceMaterial::Water)
	{
		return false;
	}

	switch (Category)
	{
	case ECountyDecalCategory::TireSkidmark:
	case ECountyDecalCategory::BrakingRubber:
		return Surface == ECountyDecalSurfaceMaterial::Asphalt ||
			Surface == ECountyDecalSurfaceMaterial::Concrete ||
			Surface == ECountyDecalSurfaceMaterial::Tile ||
			Surface == ECountyDecalSurfaceMaterial::Metal;

	case ECountyDecalCategory::MudTrack:
		return Surface == ECountyDecalSurfaceMaterial::Asphalt ||
			Surface == ECountyDecalSurfaceMaterial::Concrete ||
			Surface == ECountyDecalSurfaceMaterial::Dirt ||
			Surface == ECountyDecalSurfaceMaterial::Gravel ||
			Surface == ECountyDecalSurfaceMaterial::Grass ||
			Surface == ECountyDecalSurfaceMaterial::Mud ||
			Surface == ECountyDecalSurfaceMaterial::Wood ||
			Surface == ECountyDecalSurfaceMaterial::Snow;

	case ECountyDecalCategory::FootstepDust:
		return Surface == ECountyDecalSurfaceMaterial::Dirt ||
			Surface == ECountyDecalSurfaceMaterial::Gravel ||
			Surface == ECountyDecalSurfaceMaterial::Concrete ||
			Surface == ECountyDecalSurfaceMaterial::Asphalt;

	case ECountyDecalCategory::BootPrint:
		return Surface == ECountyDecalSurfaceMaterial::Mud ||
			Surface == ECountyDecalSurfaceMaterial::Snow ||
			Surface == ECountyDecalSurfaceMaterial::Dirt ||
			Surface == ECountyDecalSurfaceMaterial::Concrete ||
			Surface == ECountyDecalSurfaceMaterial::Tile ||
			Surface == ECountyDecalSurfaceMaterial::Wood;

	case ECountyDecalCategory::RainPuddle:
		return Surface == ECountyDecalSurfaceMaterial::Asphalt ||
			Surface == ECountyDecalSurfaceMaterial::Concrete ||
			Surface == ECountyDecalSurfaceMaterial::Tile ||
			Surface == ECountyDecalSurfaceMaterial::Metal;

	case ECountyDecalCategory::OilLeak:
		return Surface == ECountyDecalSurfaceMaterial::Asphalt ||
			Surface == ECountyDecalSurfaceMaterial::Concrete ||
			Surface == ECountyDecalSurfaceMaterial::Tile ||
			Surface == ECountyDecalSurfaceMaterial::Metal ||
			Surface == ECountyDecalSurfaceMaterial::Wood;

	case ECountyDecalCategory::ScorchMark:
	case ECountyDecalCategory::BulletImpact:
	case ECountyDecalCategory::GlassShard:
		return true;

	case ECountyDecalCategory::PaintTransfer:
		return Surface == ECountyDecalSurfaceMaterial::Metal ||
			Surface == ECountyDecalSurfaceMaterial::Concrete ||
			Surface == ECountyDecalSurfaceMaterial::Asphalt ||
			Surface == ECountyDecalSurfaceMaterial::Wood;

	case ECountyDecalCategory::LeafPile:
		return Surface == ECountyDecalSurfaceMaterial::Asphalt ||
			Surface == ECountyDecalSurfaceMaterial::Concrete ||
			Surface == ECountyDecalSurfaceMaterial::Grass ||
			Surface == ECountyDecalSurfaceMaterial::Dirt ||
			Surface == ECountyDecalSurfaceMaterial::Gravel;

	default:
		return true;
	}
}

float UCountySurfaceDecalPoolSubsystem::EvaluateDecalFadeAlpha(
	float AgeSeconds,
	float LifetimeSeconds,
	float FadeInSeconds,
	float FadeOutSeconds)
{
	if (LifetimeSeconds <= 0.0f || AgeSeconds >= LifetimeSeconds)
	{
		return 0.0f;
	}
	if (AgeSeconds < 0.0f)
	{
		return 0.0f;
	}

	float Alpha = 1.0f;
	if (FadeInSeconds > 0.001f && AgeSeconds < FadeInSeconds)
	{
		const float T = FMath::Clamp(AgeSeconds / FadeInSeconds, 0.0f, 1.0f);
		Alpha = FMath::SmoothStep(0.0f, 1.0f, T);
	}

	const float Remaining = LifetimeSeconds - AgeSeconds;
	if (FadeOutSeconds > 0.001f && Remaining < FadeOutSeconds)
	{
		const float T = FMath::Clamp(Remaining / FadeOutSeconds, 0.0f, 1.0f);
		Alpha = FMath::Min(Alpha, FMath::SmoothStep(0.0f, 1.0f, T));
	}

	return FMath::Clamp(Alpha, 0.0f, 1.0f);
}

float UCountySurfaceDecalPoolSubsystem::EstimateDecalScreenSize(float MaxExtentCm, float DistanceCm, float FOVDegrees)
{
	if (DistanceCm <= 1.0f)
	{
		return 1.0f;
	}
	const float HalfFOVRad = static_cast<float>(FMath::Clamp(FOVDegrees, 30.0f, 140.0f) * 0.5 * CountyDecalConstants::DegToRad);
	const float ViewHeightAtDist = 2.0f * DistanceCm * FMath::Tan(HalfFOVRad);
	return FMath::Clamp(MaxExtentCm / FMath::Max(1.0f, ViewHeightAtDist), 0.0f, 1.0f);
}

ECountyDecalLODTier UCountySurfaceDecalPoolSubsystem::ClassifyDecalLOD(
	float DistanceCm,
	float MaxDrawDistanceCm,
	float ScreenSizeEstimate)
{
	if (DistanceCm > MaxDrawDistanceCm || ScreenSizeEstimate < 0.003f)
	{
		return ECountyDecalLODTier::Culled;
	}
	const float Ratio = DistanceCm / FMath::Max(1.0f, MaxDrawDistanceCm);
	if (Ratio <= 0.35f && ScreenSizeEstimate >= 0.025f)
	{
		return ECountyDecalLODTier::Full;
	}
	if (Ratio <= 0.70f && ScreenSizeEstimate >= 0.010f)
	{
		return ECountyDecalLODTier::Medium;
	}
	return ECountyDecalLODTier::Low;
}

int32 UCountySurfaceDecalPoolSubsystem::CountActiveInCategory(ECountyDecalCategory Category) const
{
	int32 Count = 0;
	for (const FCountyDecalRecord& Rec : DecalPool)
	{
		if (Rec.Category == Category)
		{
			++Count;
		}
	}
	return Count;
}

int32 UCountySurfaceDecalPoolSubsystem::EvictBestCandidate(
	bool bRestrictToCategory,
	ECountyDecalCategory Category,
	const FVector& ReferenceLocation)
{
	int32 BestIdx = INDEX_NONE;
	float BestScore = -1.0f;

	for (int32 i = 0; i < DecalPool.Num(); ++i)
	{
		const FCountyDecalRecord& Rec = DecalPool[i];
		if (bRestrictToCategory && Rec.Category != Category)
		{
			continue;
		}

		// Higher score = better eviction victim:
		// low priority dominates, followed by normalized age and distance from reference point.
		const float PriorityPenalty = (3.0f - static_cast<float>(Rec.Priority)) * 100.0f;
		const float NormalizedAge = (Rec.LifetimeSeconds > 0.0f) ? (Rec.AgeSeconds / Rec.LifetimeSeconds) : 1.0f;
		const float DistMeters = static_cast<float>(FVector::Dist(Rec.Location, ReferenceLocation)) * 0.01f;
		const float EvictScore = PriorityPenalty + NormalizedAge * 25.0f + FMath::Min(DistMeters * 0.15f, 30.0f) - static_cast<float>(Rec.DecalId) * 1e-4f;

		if (EvictScore > BestScore)
		{
			BestScore = EvictScore;
			BestIdx = i;
		}
	}

	if (BestIdx == INDEX_NONE)
	{
		return INDEX_NONE;
	}

	const int32 EvictedId = DecalPool[BestIdx].DecalId;
	DestroyDecalVisual(DecalPool[BestIdx]);
	DecalPool.RemoveAtSwap(BestIdx, EAllowShrinking::No);
	RecomputeMemoryAndActiveCounters();
	return EvictedId;
}

void UCountySurfaceDecalPoolSubsystem::EnforceGlobalBudgets(const FVector& ReferenceLocation)
{
	while (DecalPool.Num() > GlobalMaxDecals)
	{
		if (EvictBestCandidate(false, ECountyDecalCategory::TireSkidmark, ReferenceLocation) == INDEX_NONE)
		{
			break;
		}
		++EvictedByCapCount;
	}
	RecomputeMemoryAndActiveCounters();
	while (CurrentMemoryBytes > MemoryBudgetBytes)
	{
		if (EvictBestCandidate(false, ECountyDecalCategory::TireSkidmark, ReferenceLocation) == INDEX_NONE)
		{
			break;
		}
		++EvictedByMemoryCount;
	}
}

void UCountySurfaceDecalPoolSubsystem::RecomputeMemoryAndActiveCounters()
{
	CurrentActiveCount = DecalPool.Num();
	CurrentMemoryBytes = 0;
	for (const FCountyDecalRecord& Rec : DecalPool)
	{
		CurrentMemoryBytes += Rec.EstimatedBytes;
	}
}

void UCountySurfaceDecalPoolSubsystem::DestroyDecalVisual(FCountyDecalRecord& Record) const
{
	if (UDecalComponent* Comp = Record.SpawnedComponent.Get())
	{
		Comp->DestroyComponent();
	}
	Record.SpawnedComponent.Reset();
}
