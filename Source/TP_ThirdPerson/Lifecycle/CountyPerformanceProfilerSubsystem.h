// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CountyPerformanceProfilerSubsystem.generated.h"

/** Supported target frame-rate tiers governing per-domain frame-time budgets. */
UENUM(BlueprintType)
enum class ECountyPerfTargetFPS : uint8
{
	FPS30,
	FPS60,
	FPS90,
	FPS120
};

/** Per-subsystem profiling domains tracked inside the frame budget table (10 domains). */
UENUM(BlueprintType)
enum class ECountyPerfDomain : uint8
{
	GameThread,
	RenderThread,
	RHIGPU,
	Shadows,
	LumenGI,
	Reflections,
	PostProcess,
	Audio,
	AI,
	Physics
};

/** Hitch severity classifier for individual frame spikes. */
UENUM(BlueprintType)
enum class ECountyPerfHitchSeverity : uint8
{
	None,
	Minor,
	Moderate,
	Severe,
	Freeze
};

/** Aggregate budget compliance status relative to the active target frame time. */
UENUM(BlueprintType)
enum class ECountyPerfBudgetState : uint8
{
	Healthy,
	Watch,
	OverBudget,
	Critical
};

/** Texture streaming memory pressure alert tier. */
UENUM(BlueprintType)
enum class ECountyPerfStreamingPressure : uint8
{
	Normal,
	Elevated,
	High,
	Critical
};

/** Single captured frame entry stored inside the 600-sample rolling ring buffer. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPerfSample
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf")
	float TotalFrameMs = 16.6667f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf")
	float GameThreadMs = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf")
	float RenderThreadMs = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf")
	float GpuMs = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf")
	float TimestampSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf")
	ECountyPerfHitchSeverity HitchSeverity = ECountyPerfHitchSeverity::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf")
	bool bPSOHitch = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf")
	bool bStreamingSpike = false;
};

/** Computed percentile, FPS-low, variance, and stutter statistics over the active ring buffer. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPerfStatsSnapshot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Stats")
	int32 SampleCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Stats")
	int32 RingCapacity = 600;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Stats")
	float AvgFrameMs = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Stats")
	float MinFrameMs = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Stats")
	float MaxFrameMs = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Stats")
	float StdDevMs = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Stats")
	float P50Ms = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Stats")
	float P95Ms = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Stats")
	float P99Ms = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Stats")
	float AvgFPS = 0.0f;

	/** FPS corresponding to the slowest 1% frame-time bucket (p99 frame time). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Stats")
	float Low1PercentFPS = 0.0f;

	/** FPS corresponding to the slowest 0.1% frame-time bucket (p99.9 / worst sample). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Stats")
	float Low0_1PercentFPS = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Stats")
	int32 StutterSpikeCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Stats")
	int32 MinorHitchCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Stats")
	int32 ModerateHitchCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Stats")
	int32 SevereHitchCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Stats")
	int32 FreezeHitchCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Stats")
	ECountyPerfBudgetState BudgetState = ECountyPerfBudgetState::Healthy;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Stats")
	ECountyPerfTargetFPS TargetFPS = ECountyPerfTargetFPS::FPS60;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Stats")
	float TargetFrameBudgetMs = 16.6667f;
};

/** Budget target vs measured rolling average/peak for one engine domain. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyBudgetAllocation
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perf|Budget")
	ECountyPerfDomain Domain = ECountyPerfDomain::GameThread;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perf|Budget")
	float BudgetMs = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Budget")
	float MeasuredAvgMs = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Budget")
	float MeasuredPeakMs = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Budget")
	float UtilizationPct = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Budget")
	bool bOverBudget = false;
};

/** PID-style dynamic resolution & quality governor state with hysteresis oscillation guard. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPerfDynamicResState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perf|DynRes")
	float CurrentScreenPercentage = 85.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perf|DynRes", meta=(ClampMin="40.0", ClampMax="100.0"))
	float MinScreenPercentage = 55.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perf|DynRes", meta=(ClampMin="50.0", ClampMax="120.0"))
	float MaxScreenPercentage = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perf|DynRes")
	float PIDKp = 1.65f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perf|DynRes")
	float PIDKi = 0.18f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perf|DynRes")
	float PIDKd = 0.42f;

	/** Error band around target frame time (ms) where governor intentionally holds steady. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perf|DynRes", meta=(ClampMin="0.1"))
	float HysteresisDeadbandMs = 1.15f;

	/** Minimum seconds between consecutive resolution changes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perf|DynRes", meta=(ClampMin="0.05"))
	float CooldownSeconds = 0.45f;

	/** Minimum maximum adjustment step (% screen resolution) per governor update. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perf|DynRes", meta=(ClampMin="0.5"))
	float MaxStepPctPerUpdate = 6.0f;

	/** Minimum step threshold (%) suppressing tiny jitter adjustments. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perf|DynRes", meta=(ClampMin="0.2"))
	float MinEffectiveStepPct = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|DynRes")
	float IntegralError = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|DynRes")
	float PreviousErrorMs = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|DynRes")
	float CooldownRemainingSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|DynRes")
	int32 LastStepDirection = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|DynRes")
	int32 ReversalCount = 0;

	/** Suggested discrete scalability step delta (-2..+1) if DynRes floor/ceiling is hit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|DynRes")
	int32 SuggestedQualityStepDelta = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|DynRes")
	int32 AdjustmentCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|DynRes")
	bool bOscillationGuardActive = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|DynRes")
	FString LastAdjustmentReason;
};

/** Captured shader compilation or PSO pipeline stall event. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPerfPSOHitchEvent
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|PSO")
	float TimestampSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|PSO")
	float DurationMs = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|PSO")
	FString PipelineTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|PSO")
	bool bWasPrecached = false;
};

/** Texture streaming memory pool usage snapshot and pressure alert. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPerfTextureStreamingState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Streaming")
	float PoolBudgetMB = 2048.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Streaming")
	float UsedMB = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Streaming")
	float OverBudgetMB = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Streaming")
	float UtilizationPct = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Streaming")
	ECountyPerfStreamingPressure PressureLevel = ECountyPerfStreamingPressure::Normal;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Streaming")
	int32 StreamingSpikeCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Streaming")
	FString AlertMessage;
};

/** Complete structured benchmark artifact containing numeric stats, CSV, and Markdown text. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPerfBenchmarkReport
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Report")
	FString SessionLabel;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Report")
	FCountyPerfStatsSnapshot Stats;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Report")
	TArray<FCountyBudgetAllocation> DomainAllocations;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Report")
	FCountyPerfDynamicResState DynamicRes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Report")
	FCountyPerfTextureStreamingState TextureStreaming;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Report")
	int32 TotalPSOHitches = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Report")
	float TotalPSOStallMs = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Report")
	FString MarkdownReport;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Perf|Report")
	FString CSVReport;
};

/**
 * Rolling 600-Sample Frame Profiler, Per-Domain Budget Allocator, PID Dynamic
 * Resolution Governor (with Hysteresis), PSO Hitch Tracker, Texture Streaming
 * Pressure Monitor, and CSV/Markdown Benchmark Generator (UE 5.9).
 */
UCLASS()
class TP_THIRDPERSON_API UCountyPerformanceProfilerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxRingBufferCapacity = 600;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// --- Target FPS & Sample Capture ---

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Perf")
	void SetTargetFPS(ECountyPerfTargetFPS NewTarget);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Perf")
	ECountyPerfTargetFPS GetTargetFPS() const { return TargetFPS; }

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Perf")
	float GetTargetFrameBudgetMs() const { return GetTargetBudgetMsForFPS(TargetFPS); }

	/** Records one frame sample into the rolling 600-sample ring buffer. */
	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Perf")
	void RecordFrameSample(
		float TotalFrameMs,
		float GameThreadMs = 0.0f,
		float RenderThreadMs = 0.0f,
		float GpuMs = 0.0f,
		bool bPSOHitch = false,
		bool bStreamingSpike = false);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Perf")
	void RecordDomainTimeMs(ECountyPerfDomain Domain, float MeasuredMs);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Perf")
	void ClearSamples();

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Perf")
	FCountyPerfStatsSnapshot ComputeStatsSnapshot() const;

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Perf")
	TArray<FCountyBudgetAllocation> GetDomainBudgetAllocations() const;

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Perf")
	int32 GetSampleCount() const { return RingSamples.Num(); }

	// --- Dynamic Resolution & Quality Governor (PID + Hysteresis) ---

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Perf")
	void ConfigureDynamicResGovernor(
		float MinPct,
		float MaxPct,
		float DeadbandMs = 1.15f,
		float CooldownSeconds = 0.45f);

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Perf")
	void ResetDynamicResGovernor(float InitialScreenPercentage = 85.0f);

	/** Updates PID governor from measured frame time. Returns newly selected screen percentage. */
	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Perf")
	float UpdateDynamicResGovernor(float MeasuredFrameMs, float DeltaSeconds);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Perf")
	const FCountyPerfDynamicResState& GetDynamicResState() const { return DynamicResState; }

	// --- PSO Hitch Tracking ---

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Perf")
	void RecordPSOHitch(float DurationMs, const FString& PipelineTag, bool bWasPrecached = false);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Perf")
	const TArray<FCountyPerfPSOHitchEvent>& GetRecentPSOHitches() const { return PSOHitchHistory; }

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Perf")
	int32 GetTotalPSOHitchCount() const { return TotalPSOHitchCount; }

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Perf")
	float GetTotalPSOStallMs() const { return TotalPSOStallMs; }

	// --- Texture Streaming Pressure ---

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Perf")
	void UpdateTextureStreamingUsage(float UsedMB, float PoolBudgetMB);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Perf")
	const FCountyPerfTextureStreamingState& GetTextureStreamingState() const { return TextureStreamingState; }

	// --- Benchmark Export ---

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Perf")
	FString GenerateCSVReport() const;

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Perf")
	FString GenerateMarkdownReport(const FString& SessionLabel = TEXT("Enterprise County Runtime Benchmark")) const;

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Perf")
	FCountyPerfBenchmarkReport BuildFullBenchmarkReport(const FString& SessionLabel = TEXT("Enterprise County Runtime Benchmark")) const;

	// --- Pure Static Helpers ---

	static float GetTargetBudgetMsForFPS(ECountyPerfTargetFPS Target);
	static FString GetTargetFPSDisplayName(ECountyPerfTargetFPS Target);
	static FString GetDomainDisplayName(ECountyPerfDomain Domain);
	static FString GetHitchSeverityDisplayName(ECountyPerfHitchSeverity Severity);
	static FString GetBudgetStateDisplayName(ECountyPerfBudgetState State);
	static FString GetStreamingPressureDisplayName(ECountyPerfStreamingPressure Pressure);

	static ECountyPerfHitchSeverity ClassifyHitchSeverity(float FrameTimeMs, float TargetBudgetMs);
	static ECountyPerfBudgetState ClassifyBudgetState(float AvgFrameMs, float P95Ms, float TargetBudgetMs);
	static ECountyPerfStreamingPressure ClassifyStreamingPressure(float UtilizationPct, float OverBudgetMB);
	static float ComputePercentileFromSorted(const TArray<float>& SortedValues, float Percentile0To100);
	static TArray<FCountyBudgetAllocation> BuildDefaultDomainBudgets(ECountyPerfTargetFPS Target);

private:
	struct FDomainAccumulator
	{
		double SumMs = 0.0;
		float PeakMs = 0.0f;
		int32 Count = 0;
	};

	void ResetDomainAccumulators();

	ECountyPerfTargetFPS TargetFPS = ECountyPerfTargetFPS::FPS60;
	TArray<FCountyPerfSample> RingSamples;
	int32 RingWriteIndex = 0;
	float ElapsedClockSeconds = 0.0f;

	TMap<ECountyPerfDomain, FDomainAccumulator> DomainAccumulators;
	TMap<ECountyPerfDomain, float> ActiveDomainBudgets;

	FCountyPerfDynamicResState DynamicResState;

	TArray<FCountyPerfPSOHitchEvent> PSOHitchHistory;
	int32 TotalPSOHitchCount = 0;
	float TotalPSOStallMs = 0.0f;
	static constexpr int32 MaxPSOHistoryCount = 64;

	FCountyPerfTextureStreamingState TextureStreamingState;
};
