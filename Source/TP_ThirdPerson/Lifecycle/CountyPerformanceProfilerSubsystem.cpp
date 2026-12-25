// Copyright Epic Games, Inc. All Rights Reserved.

#include "Lifecycle/CountyPerformanceProfilerSubsystem.h"

#include "Algo/Sort.h"
#include "Math/UnrealMathUtility.h"

void UCountyPerformanceProfilerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	TargetFPS = ECountyPerfTargetFPS::FPS60;
	RingSamples.Empty();
	RingSamples.Reserve(MaxRingBufferCapacity);
	RingWriteIndex = 0;
	ElapsedClockSeconds = 0.0f;

	PSOHitchHistory.Empty();
	TotalPSOHitchCount = 0;
	TotalPSOStallMs = 0.0f;

	DynamicResState = FCountyPerfDynamicResState();
	TextureStreamingState = FCountyPerfTextureStreamingState();

	ActiveDomainBudgets.Empty();
	for (const FCountyBudgetAllocation& Alloc : BuildDefaultDomainBudgets(TargetFPS))
	{
		ActiveDomainBudgets.Add(Alloc.Domain, Alloc.BudgetMs);
	}
	ResetDomainAccumulators();
}

void UCountyPerformanceProfilerSubsystem::Deinitialize()
{
	RingSamples.Empty();
	PSOHitchHistory.Empty();
	DomainAccumulators.Empty();
	ActiveDomainBudgets.Empty();
	Super::Deinitialize();
}

void UCountyPerformanceProfilerSubsystem::SetTargetFPS(ECountyPerfTargetFPS NewTarget)
{
	TargetFPS = NewTarget;
	ActiveDomainBudgets.Empty();
	for (const FCountyBudgetAllocation& Alloc : BuildDefaultDomainBudgets(TargetFPS))
	{
		ActiveDomainBudgets.Add(Alloc.Domain, Alloc.BudgetMs);
	}
	DynamicResState.IntegralError = 0.0f;
	DynamicResState.PreviousErrorMs = 0.0f;
}

void UCountyPerformanceProfilerSubsystem::RecordFrameSample(
	float TotalFrameMs,
	float GameThreadMs,
	float RenderThreadMs,
	float GpuMs,
	bool bPSOHitch,
	bool bStreamingSpike)
{
	if (TotalFrameMs <= 0.0f || FMath::IsNaN(TotalFrameMs))
	{
		return;
	}

	const float ClampedTotal = FMath::Clamp(TotalFrameMs, 0.2f, 5000.0f);
	ElapsedClockSeconds += ClampedTotal * 0.001f;

	FCountyPerfSample Sample;
	Sample.TotalFrameMs = ClampedTotal;
	Sample.GameThreadMs = FMath::Max(0.0f, GameThreadMs);
	Sample.RenderThreadMs = FMath::Max(0.0f, RenderThreadMs);
	Sample.GpuMs = FMath::Max(0.0f, GpuMs);
	Sample.TimestampSeconds = ElapsedClockSeconds;
	Sample.HitchSeverity = ClassifyHitchSeverity(ClampedTotal, GetTargetFrameBudgetMs());
	Sample.bPSOHitch = bPSOHitch;
	Sample.bStreamingSpike = bStreamingSpike;

	if (RingSamples.Num() < MaxRingBufferCapacity)
	{
		RingSamples.Add(Sample);
	}
	else
	{
		RingSamples[RingWriteIndex] = Sample;
	}
	RingWriteIndex = (RingWriteIndex + 1) % MaxRingBufferCapacity;

	if (GameThreadMs > 0.0f)
	{
		RecordDomainTimeMs(ECountyPerfDomain::GameThread, GameThreadMs);
	}
	if (RenderThreadMs > 0.0f)
	{
		RecordDomainTimeMs(ECountyPerfDomain::RenderThread, RenderThreadMs);
	}
	if (GpuMs > 0.0f)
	{
		RecordDomainTimeMs(ECountyPerfDomain::RHIGPU, GpuMs);
	}
	if (bStreamingSpike)
	{
		++TextureStreamingState.StreamingSpikeCount;
	}
}

void UCountyPerformanceProfilerSubsystem::RecordDomainTimeMs(ECountyPerfDomain Domain, float MeasuredMs)
{
	if (MeasuredMs < 0.0f || FMath::IsNaN(MeasuredMs))
	{
		return;
	}
	FDomainAccumulator& Acc = DomainAccumulators.FindOrAdd(Domain);
	Acc.SumMs += static_cast<double>(MeasuredMs);
	Acc.PeakMs = FMath::Max(Acc.PeakMs, MeasuredMs);
	++Acc.Count;
}

void UCountyPerformanceProfilerSubsystem::ClearSamples()
{
	RingSamples.Empty();
	RingWriteIndex = 0;
	ElapsedClockSeconds = 0.0f;
	PSOHitchHistory.Empty();
	TotalPSOHitchCount = 0;
	TotalPSOStallMs = 0.0f;
	TextureStreamingState.StreamingSpikeCount = 0;
	ResetDomainAccumulators();
}

FCountyPerfStatsSnapshot UCountyPerformanceProfilerSubsystem::ComputeStatsSnapshot() const
{
	FCountyPerfStatsSnapshot S;
	S.RingCapacity = MaxRingBufferCapacity;
	S.TargetFPS = TargetFPS;
	S.TargetFrameBudgetMs = GetTargetFrameBudgetMs();
	S.SampleCount = RingSamples.Num();

	if (S.SampleCount == 0)
	{
		return S;
	}

	TArray<float> Sorted;
	Sorted.Reserve(S.SampleCount);
	double Sum = 0.0;
	float MinMs = TNumericLimits<float>::Max();
	float MaxMs = 0.0f;

	for (const FCountyPerfSample& Sample : RingSamples)
	{
		Sorted.Add(Sample.TotalFrameMs);
		Sum += static_cast<double>(Sample.TotalFrameMs);
		MinMs = FMath::Min(MinMs, Sample.TotalFrameMs);
		MaxMs = FMath::Max(MaxMs, Sample.TotalFrameMs);

		switch (Sample.HitchSeverity)
		{
		case ECountyPerfHitchSeverity::Minor: ++S.MinorHitchCount; break;
		case ECountyPerfHitchSeverity::Moderate: ++S.ModerateHitchCount; break;
		case ECountyPerfHitchSeverity::Severe: ++S.SevereHitchCount; break;
		case ECountyPerfHitchSeverity::Freeze: ++S.FreezeHitchCount; break;
		default: break;
		}
	}

	Algo::Sort(Sorted);

	S.AvgFrameMs = static_cast<float>(Sum / static_cast<double>(S.SampleCount));
	S.MinFrameMs = MinMs;
	S.MaxFrameMs = MaxMs;

	double VarianceSum = 0.0;
	const float StutterThresholdMs = FMath::Max(20.0f, S.AvgFrameMs * 1.5f);
	for (const float Ms : Sorted)
	{
		const double Diff = static_cast<double>(Ms - S.AvgFrameMs);
		VarianceSum += Diff * Diff;
		if (Ms > StutterThresholdMs)
		{
			++S.StutterSpikeCount;
		}
	}
	S.StdDevMs = static_cast<float>(FMath::Sqrt(VarianceSum / static_cast<double>(S.SampleCount)));

	S.P50Ms = ComputePercentileFromSorted(Sorted, 50.0f);
	S.P95Ms = ComputePercentileFromSorted(Sorted, 95.0f);
	S.P99Ms = ComputePercentileFromSorted(Sorted, 99.0f);
	const float P99_9Ms = ComputePercentileFromSorted(Sorted, 99.9f);

	S.AvgFPS = (S.AvgFrameMs > 0.01f) ? (1000.0f / S.AvgFrameMs) : 0.0f;
	S.Low1PercentFPS = (S.P99Ms > 0.01f) ? (1000.0f / S.P99Ms) : 0.0f;
	S.Low0_1PercentFPS = (P99_9Ms > 0.01f) ? (1000.0f / P99_9Ms) : 0.0f;
	S.BudgetState = ClassifyBudgetState(S.AvgFrameMs, S.P95Ms, S.TargetFrameBudgetMs);
	return S;
}

TArray<FCountyBudgetAllocation> UCountyPerformanceProfilerSubsystem::GetDomainBudgetAllocations() const
{
	TArray<FCountyBudgetAllocation> Result = BuildDefaultDomainBudgets(TargetFPS);
	for (FCountyBudgetAllocation& Alloc : Result)
	{
		if (const float* OverrideBudget = ActiveDomainBudgets.Find(Alloc.Domain))
		{
			Alloc.BudgetMs = *OverrideBudget;
		}
		if (const FDomainAccumulator* Acc = DomainAccumulators.Find(Alloc.Domain))
		{
			if (Acc->Count > 0)
			{
				Alloc.MeasuredAvgMs = static_cast<float>(Acc->SumMs / static_cast<double>(Acc->Count));
				Alloc.MeasuredPeakMs = Acc->PeakMs;
				Alloc.UtilizationPct = (Alloc.BudgetMs > 0.01f) ? ((Alloc.MeasuredAvgMs / Alloc.BudgetMs) * 100.0f) : 0.0f;
				Alloc.bOverBudget = Alloc.MeasuredAvgMs > Alloc.BudgetMs;
			}
		}
	}
	return Result;
}

// --- PID Dynamic Resolution & Quality Governor ---

void UCountyPerformanceProfilerSubsystem::ConfigureDynamicResGovernor(
	float MinPct,
	float MaxPct,
	float DeadbandMs,
	float CooldownSeconds)
{
	DynamicResState.MinScreenPercentage = FMath::Clamp(MinPct, 40.0f, 95.0f);
	DynamicResState.MaxScreenPercentage = FMath::Clamp(MaxPct, DynamicResState.MinScreenPercentage + 5.0f, 120.0f);
	DynamicResState.CurrentScreenPercentage = FMath::Clamp(
		DynamicResState.CurrentScreenPercentage,
		DynamicResState.MinScreenPercentage,
		DynamicResState.MaxScreenPercentage);
	DynamicResState.HysteresisDeadbandMs = FMath::Clamp(DeadbandMs, 0.1f, 8.0f);
	DynamicResState.CooldownSeconds = FMath::Clamp(CooldownSeconds, 0.05f, 5.0f);
}

void UCountyPerformanceProfilerSubsystem::ResetDynamicResGovernor(float InitialScreenPercentage)
{
	DynamicResState.CurrentScreenPercentage = FMath::Clamp(
		InitialScreenPercentage,
		DynamicResState.MinScreenPercentage,
		DynamicResState.MaxScreenPercentage);
	DynamicResState.IntegralError = 0.0f;
	DynamicResState.PreviousErrorMs = 0.0f;
	DynamicResState.CooldownRemainingSeconds = 0.0f;
	DynamicResState.LastStepDirection = 0;
	DynamicResState.ReversalCount = 0;
	DynamicResState.SuggestedQualityStepDelta = 0;
	DynamicResState.AdjustmentCount = 0;
	DynamicResState.bOscillationGuardActive = false;
	DynamicResState.LastAdjustmentReason = TEXT("Reset");
}

float UCountyPerformanceProfilerSubsystem::UpdateDynamicResGovernor(float MeasuredFrameMs, float DeltaSeconds)
{
	if (DeltaSeconds <= 0.0f || MeasuredFrameMs <= 0.0f || FMath::IsNaN(MeasuredFrameMs))
	{
		return DynamicResState.CurrentScreenPercentage;
	}

	const float Dt = FMath::Min(DeltaSeconds, 2.0f);
	DynamicResState.CooldownRemainingSeconds = FMath::Max(0.0f, DynamicResState.CooldownRemainingSeconds - Dt);

	// Positive error = under budget (headroom available to scale UP).
	// Negative error = over budget (need to scale DOWN).
	const float TargetMs = GetTargetFrameBudgetMs();
	const float ErrorMs = TargetMs - MeasuredFrameMs;

	// Inside hysteresis deadband: hold steady and gently bleed integral windup.
	if (FMath::Abs(ErrorMs) <= DynamicResState.HysteresisDeadbandMs)
	{
		DynamicResState.IntegralError *= 0.85f;
		DynamicResState.PreviousErrorMs = ErrorMs;
		DynamicResState.SuggestedQualityStepDelta = 0;
		DynamicResState.LastAdjustmentReason = TEXT("Within hysteresis deadband");
		return DynamicResState.CurrentScreenPercentage;
	}

	// Accumulate anti-windup integral term.
	DynamicResState.IntegralError = FMath::Clamp(DynamicResState.IntegralError + ErrorMs * Dt, -8.0f, 8.0f);
	const float Derivative = (ErrorMs - DynamicResState.PreviousErrorMs) / FMath::Max(0.01f, Dt);
	DynamicResState.PreviousErrorMs = ErrorMs;

	// Respect cooldown window before changing screen percentage.
	if (DynamicResState.CooldownRemainingSeconds > 0.0f)
	{
		DynamicResState.LastAdjustmentReason = TEXT("Cooldown active");
		return DynamicResState.CurrentScreenPercentage;
	}

	const float RawControl = DynamicResState.PIDKp * ErrorMs +
		DynamicResState.PIDKi * DynamicResState.IntegralError +
		DynamicResState.PIDKd * FMath::Clamp(Derivative, -12.0f, 12.0f);

	const float ClampedDelta = FMath::Clamp(
		RawControl,
		-DynamicResState.MaxStepPctPerUpdate,
		DynamicResState.MaxStepPctPerUpdate);

	if (FMath::Abs(ClampedDelta) < DynamicResState.MinEffectiveStepPct)
	{
		DynamicResState.LastAdjustmentReason = TEXT("Below minimum step threshold");
		return DynamicResState.CurrentScreenPercentage;
	}

	const int32 NewDir = (ClampedDelta > 0.0f) ? 1 : -1;
	// Detect rapid ping-pong reversals and engage oscillation guard (halves step & doubles cooldown).
	float AppliedDelta = ClampedDelta;
	float NextCooldown = DynamicResState.CooldownSeconds;
	if (DynamicResState.LastStepDirection != 0 && NewDir != DynamicResState.LastStepDirection)
	{
		DynamicResState.ReversalCount = FMath::Min(DynamicResState.ReversalCount + 1, 10);
		if (DynamicResState.ReversalCount >= 2)
		{
			DynamicResState.bOscillationGuardActive = true;
			AppliedDelta *= 0.5f;
			NextCooldown *= 2.0f;
		}
	}
	else
	{
		DynamicResState.ReversalCount = FMath::Max(0, DynamicResState.ReversalCount - 1);
		if (DynamicResState.ReversalCount == 0)
		{
			DynamicResState.bOscillationGuardActive = false;
		}
	}

	const float OldPct = DynamicResState.CurrentScreenPercentage;
	DynamicResState.CurrentScreenPercentage = FMath::Clamp(
		OldPct + AppliedDelta,
		DynamicResState.MinScreenPercentage,
		DynamicResState.MaxScreenPercentage);

	DynamicResState.LastStepDirection = NewDir;
	DynamicResState.CooldownRemainingSeconds = NextCooldown;
	++DynamicResState.AdjustmentCount;

	// If pinned at minimum/maximum resolution and still missing budget, suggest discrete tier change.
	if (DynamicResState.CurrentScreenPercentage <= DynamicResState.MinScreenPercentage + 0.01f && ErrorMs < -DynamicResState.HysteresisDeadbandMs)
	{
		DynamicResState.SuggestedQualityStepDelta = (ErrorMs < -TargetMs * 0.45f) ? -2 : -1;
		DynamicResState.LastAdjustmentReason = TEXT("At DynRes floor; suggesting quality tier step down");
	}
	else if (DynamicResState.CurrentScreenPercentage >= DynamicResState.MaxScreenPercentage - 0.01f && ErrorMs > TargetMs * 0.25f)
	{
		DynamicResState.SuggestedQualityStepDelta = 1;
		DynamicResState.LastAdjustmentReason = TEXT("At DynRes ceiling with headroom; quality step up available");
	}
	else
	{
		DynamicResState.SuggestedQualityStepDelta = 0;
		DynamicResState.LastAdjustmentReason = FString::Printf(
			TEXT("PID adjusted %.1f%% -> %.1f%% (err=%.2fms%s)"),
			OldPct,
			DynamicResState.CurrentScreenPercentage,
			ErrorMs,
			DynamicResState.bOscillationGuardActive ? TEXT(", guard") : TEXT(""));
	}

	return DynamicResState.CurrentScreenPercentage;
}

// --- PSO Hitch Tracking ---

void UCountyPerformanceProfilerSubsystem::RecordPSOHitch(float DurationMs, const FString& PipelineTag, bool bWasPrecached)
{
	if (DurationMs <= 0.0f)
	{
		return;
	}

	FCountyPerfPSOHitchEvent Event;
	Event.TimestampSeconds = ElapsedClockSeconds;
	Event.DurationMs = DurationMs;
	Event.PipelineTag = PipelineTag;
	Event.bWasPrecached = bWasPrecached;

	if (PSOHitchHistory.Num() >= MaxPSOHistoryCount)
	{
		PSOHitchHistory.RemoveAt(0, 1, EAllowShrinking::No);
	}
	PSOHitchHistory.Add(Event);
	++TotalPSOHitchCount;
	TotalPSOStallMs += DurationMs;
}

// --- Texture Streaming Pressure ---

void UCountyPerformanceProfilerSubsystem::UpdateTextureStreamingUsage(float UsedMB, float PoolBudgetMB)
{
	TextureStreamingState.PoolBudgetMB = FMath::Max(64.0f, PoolBudgetMB);
	TextureStreamingState.UsedMB = FMath::Max(0.0f, UsedMB);
	TextureStreamingState.OverBudgetMB = FMath::Max(0.0f, TextureStreamingState.UsedMB - TextureStreamingState.PoolBudgetMB);
	TextureStreamingState.UtilizationPct = (TextureStreamingState.UsedMB / TextureStreamingState.PoolBudgetMB) * 100.0f;
	TextureStreamingState.PressureLevel = ClassifyStreamingPressure(
		TextureStreamingState.UtilizationPct,
		TextureStreamingState.OverBudgetMB);

	switch (TextureStreamingState.PressureLevel)
	{
	case ECountyPerfStreamingPressure::Normal:
		TextureStreamingState.AlertMessage = TEXT("Texture pool healthy.");
		break;
	case ECountyPerfStreamingPressure::Elevated:
		TextureStreamingState.AlertMessage = TEXT("Texture pool above 80% utilization; monitor high-density districts.");
		break;
	case ECountyPerfStreamingPressure::High:
		TextureStreamingState.AlertMessage = TEXT("Texture pool near ceiling (>92%); consider reducing MIP bias or expanding pool.");
		break;
	case ECountyPerfStreamingPressure::Critical:
		TextureStreamingState.AlertMessage = FString::Printf(
			TEXT("CRITICAL: Texture pool over budget by %.1f MB!"),
			TextureStreamingState.OverBudgetMB);
		break;
	default:
		break;
	}
}

// --- Benchmark Export ---

FString UCountyPerformanceProfilerSubsystem::GenerateCSVReport() const
{
	FString CSV = TEXT("Index,TimestampS,TotalMs,GameThreadMs,RenderThreadMs,GpuMs,HitchSeverity,PSOHitch,StreamingSpike\n");
	for (int32 i = 0; i < RingSamples.Num(); ++i)
	{
		const FCountyPerfSample& S = RingSamples[i];
		CSV += FString::Printf(
			TEXT("%d,%.3f,%.3f,%.3f,%.3f,%.3f,%s,%d,%d\n"),
			i,
			S.TimestampSeconds,
			S.TotalFrameMs,
			S.GameThreadMs,
			S.RenderThreadMs,
			S.GpuMs,
			*GetHitchSeverityDisplayName(S.HitchSeverity),
			S.bPSOHitch ? 1 : 0,
			S.bStreamingSpike ? 1 : 0);
	}
	return CSV;
}

FString UCountyPerformanceProfilerSubsystem::GenerateMarkdownReport(const FString& SessionLabel) const
{
	const FCountyPerfStatsSnapshot Stats = ComputeStatsSnapshot();
	const TArray<FCountyBudgetAllocation> Allocations = GetDomainBudgetAllocations();

	FString MD;
	MD += FString::Printf(TEXT("# %s\n\n"), *SessionLabel);
	MD += FString::Printf(
		TEXT("- **Target:** %s (%.2f ms)\n- **Samples:** %d / %d\n- **Status:** %s\n- **Avg FPS / Frame:** %.1f FPS (%.2f ms)\n- **Percentiles:** P50=%.2f ms | P95=%.2f ms | P99=%.2f ms\n- **Lows:** 1%% Low=%.1f FPS | 0.1%% Low=%.1f FPS\n- **Hitches:** Minor=%d, Moderate=%d, Severe=%d, Freeze=%d | Stutters=%d\n- **PSO Hitches:** %d (total %.1f ms stall)\n- **DynRes Governor:** %.1f%% (adjustments=%d, guard=%s)\n- **Texture Streaming:** %.1f / %.1f MB (%.1f%%, %s)\n\n"),
		*GetTargetFPSDisplayName(Stats.TargetFPS),
		Stats.TargetFrameBudgetMs,
		Stats.SampleCount,
		Stats.RingCapacity,
		*GetBudgetStateDisplayName(Stats.BudgetState),
		Stats.AvgFPS,
		Stats.AvgFrameMs,
		Stats.P50Ms,
		Stats.P95Ms,
		Stats.P99Ms,
		Stats.Low1PercentFPS,
		Stats.Low0_1PercentFPS,
		Stats.MinorHitchCount,
		Stats.ModerateHitchCount,
		Stats.SevereHitchCount,
		Stats.FreezeHitchCount,
		Stats.StutterSpikeCount,
		TotalPSOHitchCount,
		TotalPSOStallMs,
		DynamicResState.CurrentScreenPercentage,
		DynamicResState.AdjustmentCount,
		DynamicResState.bOscillationGuardActive ? TEXT("ON") : TEXT("OFF"),
		TextureStreamingState.UsedMB,
		TextureStreamingState.PoolBudgetMB,
		TextureStreamingState.UtilizationPct,
		*GetStreamingPressureDisplayName(TextureStreamingState.PressureLevel));

	MD += TEXT("## Domain Budget Breakdown\n\n");
	MD += TEXT("| Domain | Budget (ms) | Avg (ms) | Peak (ms) | Util (%) | Status |\n");
	MD += TEXT("|---|---|---|---|---|---|\n");
	for (const FCountyBudgetAllocation& A : Allocations)
	{
		MD += FString::Printf(
			TEXT("| %s | %.2f | %.2f | %.2f | %.1f%% | %s |\n"),
			*GetDomainDisplayName(A.Domain),
			A.BudgetMs,
			A.MeasuredAvgMs,
			A.MeasuredPeakMs,
			A.UtilizationPct,
			A.bOverBudget ? TEXT("OVER") : TEXT("OK"));
	}
	return MD;
}

FCountyPerfBenchmarkReport UCountyPerformanceProfilerSubsystem::BuildFullBenchmarkReport(const FString& SessionLabel) const
{
	FCountyPerfBenchmarkReport Report;
	Report.SessionLabel = SessionLabel;
	Report.Stats = ComputeStatsSnapshot();
	Report.DomainAllocations = GetDomainBudgetAllocations();
	Report.DynamicRes = DynamicResState;
	Report.TextureStreaming = TextureStreamingState;
	Report.TotalPSOHitches = TotalPSOHitchCount;
	Report.TotalPSOStallMs = TotalPSOStallMs;
	Report.CSVReport = GenerateCSVReport();
	Report.MarkdownReport = GenerateMarkdownReport(SessionLabel);
	return Report;
}

// --- Pure Static Helpers ---

float UCountyPerformanceProfilerSubsystem::GetTargetBudgetMsForFPS(ECountyPerfTargetFPS Target)
{
	switch (Target)
	{
	case ECountyPerfTargetFPS::FPS30: return 33.3333f;
	case ECountyPerfTargetFPS::FPS60: return 16.6667f;
	case ECountyPerfTargetFPS::FPS90: return 11.1111f;
	case ECountyPerfTargetFPS::FPS120: return 8.3333f;
	default: return 16.6667f;
	}
}

FString UCountyPerformanceProfilerSubsystem::GetTargetFPSDisplayName(ECountyPerfTargetFPS Target)
{
	switch (Target)
	{
	case ECountyPerfTargetFPS::FPS30: return TEXT("30 FPS");
	case ECountyPerfTargetFPS::FPS60: return TEXT("60 FPS");
	case ECountyPerfTargetFPS::FPS90: return TEXT("90 FPS");
	case ECountyPerfTargetFPS::FPS120: return TEXT("120 FPS");
	default: return TEXT("60 FPS");
	}
}

FString UCountyPerformanceProfilerSubsystem::GetDomainDisplayName(ECountyPerfDomain Domain)
{
	switch (Domain)
	{
	case ECountyPerfDomain::GameThread: return TEXT("GameThread");
	case ECountyPerfDomain::RenderThread: return TEXT("RenderThread");
	case ECountyPerfDomain::RHIGPU: return TEXT("RHI/GPU");
	case ECountyPerfDomain::Shadows: return TEXT("Shadows");
	case ECountyPerfDomain::LumenGI: return TEXT("LumenGI");
	case ECountyPerfDomain::Reflections: return TEXT("Reflections");
	case ECountyPerfDomain::PostProcess: return TEXT("PostProcess");
	case ECountyPerfDomain::Audio: return TEXT("Audio");
	case ECountyPerfDomain::AI: return TEXT("AI");
	case ECountyPerfDomain::Physics: return TEXT("Physics");
	default: return TEXT("Unknown");
	}
}

FString UCountyPerformanceProfilerSubsystem::GetHitchSeverityDisplayName(ECountyPerfHitchSeverity Severity)
{
	switch (Severity)
	{
	case ECountyPerfHitchSeverity::None: return TEXT("None");
	case ECountyPerfHitchSeverity::Minor: return TEXT("Minor");
	case ECountyPerfHitchSeverity::Moderate: return TEXT("Moderate");
	case ECountyPerfHitchSeverity::Severe: return TEXT("Severe");
	case ECountyPerfHitchSeverity::Freeze: return TEXT("Freeze");
	default: return TEXT("Unknown");
	}
}

FString UCountyPerformanceProfilerSubsystem::GetBudgetStateDisplayName(ECountyPerfBudgetState State)
{
	switch (State)
	{
	case ECountyPerfBudgetState::Healthy: return TEXT("Healthy");
	case ECountyPerfBudgetState::Watch: return TEXT("Watch");
	case ECountyPerfBudgetState::OverBudget: return TEXT("OverBudget");
	case ECountyPerfBudgetState::Critical: return TEXT("Critical");
	default: return TEXT("Unknown");
	}
}

FString UCountyPerformanceProfilerSubsystem::GetStreamingPressureDisplayName(ECountyPerfStreamingPressure Pressure)
{
	switch (Pressure)
	{
	case ECountyPerfStreamingPressure::Normal: return TEXT("Normal");
	case ECountyPerfStreamingPressure::Elevated: return TEXT("Elevated");
	case ECountyPerfStreamingPressure::High: return TEXT("High");
	case ECountyPerfStreamingPressure::Critical: return TEXT("Critical");
	default: return TEXT("Unknown");
	}
}

ECountyPerfHitchSeverity UCountyPerformanceProfilerSubsystem::ClassifyHitchSeverity(float FrameTimeMs, float TargetBudgetMs)
{
	const float Budget = FMath::Max(1.0f, TargetBudgetMs);
	if (FrameTimeMs >= 250.0f)
	{
		return ECountyPerfHitchSeverity::Freeze;
	}
	if (FrameTimeMs >= FMath::Max(60.0f, Budget * 3.5f))
	{
		return ECountyPerfHitchSeverity::Severe;
	}
	if (FrameTimeMs >= FMath::Max(34.0f, Budget * 2.0f))
	{
		return ECountyPerfHitchSeverity::Moderate;
	}
	if (FrameTimeMs > Budget * 1.35f)
	{
		return ECountyPerfHitchSeverity::Minor;
	}
	return ECountyPerfHitchSeverity::None;
}

ECountyPerfBudgetState UCountyPerformanceProfilerSubsystem::ClassifyBudgetState(
	float AvgFrameMs,
	float P95Ms,
	float TargetBudgetMs)
{
	const float Budget = FMath::Max(1.0f, TargetBudgetMs);
	if (AvgFrameMs > Budget * 1.25f || P95Ms > Budget * 1.75f)
	{
		return ECountyPerfBudgetState::Critical;
	}
	if (AvgFrameMs > Budget * 1.02f || P95Ms > Budget * 1.35f)
	{
		return ECountyPerfBudgetState::OverBudget;
	}
	if (AvgFrameMs > Budget * 0.88f || P95Ms > Budget * 1.15f)
	{
		return ECountyPerfBudgetState::Watch;
	}
	return ECountyPerfBudgetState::Healthy;
}

ECountyPerfStreamingPressure UCountyPerformanceProfilerSubsystem::ClassifyStreamingPressure(
	float UtilizationPct,
	float OverBudgetMB)
{
	if (OverBudgetMB > 1.0f || UtilizationPct >= 100.0f)
	{
		return ECountyPerfStreamingPressure::Critical;
	}
	if (UtilizationPct >= 92.0f)
	{
		return ECountyPerfStreamingPressure::High;
	}
	if (UtilizationPct >= 80.0f)
	{
		return ECountyPerfStreamingPressure::Elevated;
	}
	return ECountyPerfStreamingPressure::Normal;
}

float UCountyPerformanceProfilerSubsystem::ComputePercentileFromSorted(const TArray<float>& SortedValues, float Percentile0To100)
{
	const int32 N = SortedValues.Num();
	if (N == 0)
	{
		return 0.0f;
	}
	if (N == 1)
	{
		return SortedValues[0];
	}

	const float P = FMath::Clamp(Percentile0To100, 0.0f, 100.0f) * 0.01f;
	const float Rank = P * static_cast<float>(N - 1);
	const int32 LowIdx = FMath::FloorToInt(Rank);
	const int32 HighIdx = FMath::Min(N - 1, LowIdx + 1);
	const float Frac = Rank - static_cast<float>(LowIdx);
	return FMath::Lerp(SortedValues[LowIdx], SortedValues[HighIdx], Frac);
}

TArray<FCountyBudgetAllocation> UCountyPerformanceProfilerSubsystem::BuildDefaultDomainBudgets(ECountyPerfTargetFPS Target)
{
	const float TotalMs = GetTargetBudgetMsForFPS(Target);
	const float Scale = TotalMs / 16.6667f;

	auto Make = [](ECountyPerfDomain Domain, float Ms) -> FCountyBudgetAllocation
	{
		FCountyBudgetAllocation A;
		A.Domain = Domain;
		A.BudgetMs = Ms;
		return A;
	};

	// Allocations sum thoughtfully for overlapped GameThread/RenderThread/GPU pipelines.
	TArray<FCountyBudgetAllocation> List;
	List.Reserve(10);
	List.Add(Make(ECountyPerfDomain::GameThread, TotalMs * 0.68f));
	List.Add(Make(ECountyPerfDomain::RenderThread, TotalMs * 0.65f));
	List.Add(Make(ECountyPerfDomain::RHIGPU, TotalMs * 0.92f));
	List.Add(Make(ECountyPerfDomain::Shadows, 2.4f * Scale));
	List.Add(Make(ECountyPerfDomain::LumenGI, 3.2f * Scale));
	List.Add(Make(ECountyPerfDomain::Reflections, 1.8f * Scale));
	List.Add(Make(ECountyPerfDomain::PostProcess, 1.1f * Scale));
	List.Add(Make(ECountyPerfDomain::Audio, 0.85f * Scale));
	List.Add(Make(ECountyPerfDomain::AI, 1.6f * Scale));
	List.Add(Make(ECountyPerfDomain::Physics, 2.2f * Scale));
	return List;
}

void UCountyPerformanceProfilerSubsystem::ResetDomainAccumulators()
{
	DomainAccumulators.Empty();
	const ECountyPerfDomain AllDomains[] = {
		ECountyPerfDomain::GameThread,
		ECountyPerfDomain::RenderThread,
		ECountyPerfDomain::RHIGPU,
		ECountyPerfDomain::Shadows,
		ECountyPerfDomain::LumenGI,
		ECountyPerfDomain::Reflections,
		ECountyPerfDomain::PostProcess,
		ECountyPerfDomain::Audio,
		ECountyPerfDomain::AI,
		ECountyPerfDomain::Physics
	};
	for (ECountyPerfDomain Domain : AllDomains)
	{
		DomainAccumulators.Add(Domain, FDomainAccumulator());
	}
}
