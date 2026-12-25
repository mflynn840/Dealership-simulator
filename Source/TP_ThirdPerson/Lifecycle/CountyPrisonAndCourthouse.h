// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CountyPrisonAndCourthouse.generated.h"

class UBoxComponent;
class UPointLightComponent;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * Custody security classification determining cell block assignment, job eligibility, and privileges.
 */
UENUM(BlueprintType)
enum class ECountyPrisonSecurityClass : uint8
{
	Minimum  UMETA(DisplayName = "Minimum Security"),
	Medium   UMETA(DisplayName = "Medium Security"),
	Maximum  UMETA(DisplayName = "Maximum Security"),
	Solitary UMETA(DisplayName = "Solitary Confinement")
};

/**
 * Daily 24-hour facility schedule phases governing inmate movement and available activities.
 */
UENUM(BlueprintType)
enum class ECountyPrisonSchedulePhase : uint8
{
	LightsOn   UMETA(DisplayName = "Lights On"),
	Breakfast  UMETA(DisplayName = "Breakfast"),
	Yard       UMETA(DisplayName = "Yard Time"),
	WorkDetail UMETA(DisplayName = "Work Detail"),
	Lunch      UMETA(DisplayName = "Lunch"),
	Education  UMETA(DisplayName = "Education"),
	Dinner     UMETA(DisplayName = "Dinner"),
	LockDown   UMETA(DisplayName = "Lock Down")
};

/**
 * Paid prison work assignments earning integer commissary cents per completed shift.
 */
UENUM(BlueprintType)
enum class ECountyPrisonJob : uint8
{
	None          UMETA(DisplayName = "Unassigned"),
	Laundry       UMETA(DisplayName = "Laundry"),
	Kitchen       UMETA(DisplayName = "Kitchen"),
	Woodshop      UMETA(DisplayName = "Woodshop"),
	LicensePlates UMETA(DisplayName = "License Plates"),
	Library       UMETA(DisplayName = "Library")
};

/**
 * Custody lifecycle state matching dual-clock persistence rules in LAW-10.
 */
UENUM(BlueprintType)
enum class ECountyPrisonCustodyStatus : uint8
{
	Booking       UMETA(DisplayName = "Booking / Intake"),
	ActiveCustody UMETA(DisplayName = "Active Custody"),
	SolitaryHold  UMETA(DisplayName = "Solitary Hold"),
	Escaped       UMETA(DisplayName = "Escaped (Clock Paused)"),
	Paroled       UMETA(DisplayName = "Released on Parole"),
	Released      UMETA(DisplayName = "Released (Time Served)"),
	Transferred   UMETA(DisplayName = "Transferred Out")
};

/**
 * Sequential stages of the inmate booking and intake pipeline.
 */
UENUM(BlueprintType)
enum class ECountyPrisonIntakeStage : uint8
{
	IdentityCheck       UMETA(DisplayName = "Identity Check"),
	WarrantVerify       UMETA(DisplayName = "Warrant Verification"),
	MedicalScreen       UMETA(DisplayName = "Medical Screening"),
	PropertyEscrow      UMETA(DisplayName = "Property Escrow"),
	SecurityClassify    UMETA(DisplayName = "Security Classification"),
	CellAssign          UMETA(DisplayName = "Cell Assignment"),
	OrientationComplete UMETA(DisplayName = "Orientation Complete")
};

/**
 * Sequential stages of the idempotent release clearance pipeline.
 */
UENUM(BlueprintType)
enum class ECountyPrisonReleaseStage : uint8
{
	NotStarted            UMETA(DisplayName = "Not Started"),
	MedicalClearance      UMETA(DisplayName = "Medical Clearance"),
	PropertyReturn        UMETA(DisplayName = "Property Return"),
	AccountReconciliation UMETA(DisplayName = "Account Reconciliation"),
	WarrantCheck          UMETA(DisplayName = "Warrant Check"),
	SupervisionAssigned   UMETA(DisplayName = "Supervision Assigned"),
	FinalSignoff          UMETA(DisplayName = "Final Signoff")
};

/**
 * Outcome status of a scheduled parole board hearing.
 */
UENUM(BlueprintType)
enum class ECountyPrisonParoleDecision : uint8
{
	NotEligible UMETA(DisplayName = "Not Eligible"),
	Pending     UMETA(DisplayName = "Pending"),
	Granted     UMETA(DisplayName = "Granted"),
	Denied      UMETA(DisplayName = "Denied"),
	Deferred    UMETA(DisplayName = "Deferred")
};

/**
 * Status of an approved or requested inmate visitation slot.
 */
UENUM(BlueprintType)
enum class ECountyPrisonVisitationStatus : uint8
{
	Requested UMETA(DisplayName = "Requested"),
	Approved  UMETA(DisplayName = "Approved"),
	Denied    UMETA(DisplayName = "Denied"),
	Completed UMETA(DisplayName = "Completed"),
	Cancelled UMETA(DisplayName = "Cancelled")
};

/**
 * Contraband item severity classification used during shakedown searches.
 */
UENUM(BlueprintType)
enum class ECountyPrisonContrabandSeverity : uint8
{
	Minor    UMETA(DisplayName = "Minor"),
	Moderate UMETA(DisplayName = "Moderate"),
	Severe   UMETA(DisplayName = "Severe")
};

/**
 * Physical cell block wing capacity and occupancy tracking.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPrisonCellBlock
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Blocks")
	FString BlockId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Blocks")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Blocks")
	ECountyPrisonSecurityClass SecurityClass = ECountyPrisonSecurityClass::Minimum;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Blocks")
	int32 TotalBeds = 16;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Blocks")
	int32 OccupiedBeds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Blocks")
	int32 StaffingAssigned = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Blocks")
	int32 StaffingRequired = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Blocks")
	bool bDoubleBunkingEnabled = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Blocks")
	bool bInLockdown = false;
};

/**
 * Escrowed civilian property held strictly once during custody and returned once upon release.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPrisonEscrowedProperty
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Property")
	FString ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Property")
	FString ItemName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Property")
	int32 Quantity = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Property")
	bool bReturned = false;
};

/**
 * Inmate psychological and physiological needs tracked in [0, 100].
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPrisonInmateNeeds
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Needs")
	float Hunger = 80.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Needs")
	float Energy = 85.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Needs")
	float Hygiene = 80.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Needs")
	float Safety = 75.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Needs")
	float Social = 65.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Needs")
	float Morale = 68.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Needs")
	float Stress = 28.0f;
};

/**
 * Commissary catalog product priced strictly in integer cents.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPrisonCommissaryItem
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Commissary")
	FString ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Commissary")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Commissary")
	FString Category;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Commissary")
	int64 PriceCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Commissary")
	int32 StockCount = 50;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Commissary")
	float MoraleBoost = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Commissary")
	float HungerBoost = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Commissary")
	float HygieneBoost = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Commissary")
	float SocialBoost = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Commissary")
	bool bAllowedInSolitary = false;
};

/**
 * Job specification defining eligibility, base pay in cents, and skill multipliers.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPrisonJobSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Jobs")
	ECountyPrisonJob Job = ECountyPrisonJob::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Jobs")
	FString Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Jobs")
	ECountyPrisonSecurityClass MaxAllowedSecurity = ECountyPrisonSecurityClass::Medium;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Jobs")
	int64 BasePayCentsPerShift = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Jobs")
	float EnergyCost = 18.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Jobs")
	float MoraleDelta = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Jobs")
	int32 MaxSlots = 8;
};

/**
 * Contraband item confiscated during a cell or person search.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPrisonContrabandRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Security")
	int32 RecordId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Security")
	int32 CustodyId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Security")
	FString ItemCode;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Security")
	FString ItemLabel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Security")
	ECountyPrisonContrabandSeverity Severity = ECountyPrisonContrabandSeverity::Minor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Security")
	FString ConfiscatingOfficerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Security")
	int64 TimestampSeconds = 0;
};

/**
 * Scheduled or completed inmate visitation request.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPrisonVisitationRequest
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Visitation")
	int32 RequestId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Visitation")
	int32 CustodyId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Visitation")
	FString VisitorActorId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Visitation")
	FString Relationship;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Visitation")
	ECountyPrisonVisitationStatus Status = ECountyPrisonVisitationStatus::Requested;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Visitation")
	int64 ScheduledAtSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Visitation")
	bool bPassedContrabandScreening = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Visitation")
	FString DenialReason;
};

/**
 * Parole board hearing result emitted by the 3-member deterministic panel.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPrisonParoleHearingResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Parole")
	int32 HearingId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Parole")
	int32 CustodyId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Parole")
	ECountyPrisonParoleDecision Decision = ECountyPrisonParoleDecision::Pending;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Parole")
	int32 VotesForRelease = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Parole")
	int32 VotesAgainst = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Parole")
	float RehabilitationScore = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Parole")
	int64 NextEligibleAtSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Parole")
	FString Rationale;
};

/**
 * Result of an abstract, non-operational fictional escape challenge (LAW-10.4).
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPrisonEscapeAttemptResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Escape")
	bool bAttemptAllowed = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Escape")
	bool bSucceeded = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Escape")
	bool bContainedImmediately = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Escape")
	float ComputedRiskScore = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Escape")
	float ComputedSuccessProbability = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Escape")
	int64 NextRetryAllowedAtSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Escape")
	FString Summary;
};

/**
 * Receipt returned when the idempotent release clearance pipeline completes.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPrisonReleaseReceipt
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Release")
	bool bReleasedNow = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Release")
	bool bAlreadyReleased = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Release")
	int32 CustodyId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Release")
	FString InmateActorId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Release")
	int64 ReturnedEscrowCashCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Release")
	int64 ReturnedCommissaryCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Release")
	int32 ReturnedPropertyItemCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Release")
	ECountyPrisonCustodyStatus FinalStatus = ECountyPrisonCustodyStatus::Released;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Release")
	FString Message;
};

/**
 * Full authoritative custody dossier for a single incarcerated resident.
 * Supports dual-clock sentence tracking (calendar + active seconds), escrow, jobs, behavior, and parole.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPrisonInmateRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Inmates")
	int32 CustodyId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Inmates")
	int32 SourceCaseId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Inmates")
	FString InmateActorId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Inmates")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Inmates")
	ECountyPrisonCustodyStatus Status = ECountyPrisonCustodyStatus::Booking;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Inmates")
	ECountyPrisonSecurityClass SecurityClass = ECountyPrisonSecurityClass::Minimum;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Inmates")
	ECountyPrisonIntakeStage IntakeStage = ECountyPrisonIntakeStage::IdentityCheck;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Inmates")
	ECountyPrisonReleaseStage ReleaseStage = ECountyPrisonReleaseStage::NotStarted;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Inmates")
	FString AssignedBlockId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Inmates")
	int32 CellNumber = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Inmates")
	ECountyPrisonJob AssignedJob = ECountyPrisonJob::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Inmates")
	int32 ShiftsCompleted = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Inmates")
	int32 EducationClassesCompleted = 0;

	// ---- Dual-Clock Sentence Tracking (LAW-10) ----
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Sentence")
	int64 TotalCalendarSentenceSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Sentence")
	int64 ServedCalendarSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Sentence")
	int64 RequiredActiveSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Sentence")
	int64 ServedActiveSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Sentence")
	int64 GoodBehaviorReductionSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Sentence")
	int32 GoodBehaviorStreakDays = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Sentence")
	int32 DisciplinaryInfractions = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Sentence")
	bool bRestitutionPaid = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Sentence")
	bool bViolentOffense = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Sentence")
	int32 PriorCustodyCount = 0;

	// ---- Behavior, Risk & Needs ----
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Behavior")
	float BehaviorScore = 72.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Behavior")
	float RiskScore = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Behavior")
	FCountyPrisonInmateNeeds Needs;

	// ---- Finances & Escrow (Strict Integer Cents) ----
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Finance")
	int64 EscrowedCashCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Finance")
	int64 CommissaryBalanceCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Finance")
	int64 CommissarySpentTodayCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Finance")
	int64 DailyCommissaryCapCents = 3500; // $35.00/day

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Finance")
	TArray<FCountyPrisonEscrowedProperty> EscrowedProperties;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Finance")
	bool bPropertyReturnedOnce = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Parole")
	int64 NextParoleEligibleAtSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Escape")
	int64 EscapeCooldownUntilSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Escape")
	int32 EscapeAttempts = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Timestamps")
	int64 AdmittedAtSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Timestamps")
	int64 ReleasedAtSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Security")
	TArray<FString> PossessedContrabandCodes;
};

/**
 * High-level facility occupancy and operational telemetry snapshot.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPrisonFacilitySummary
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Telemetry")
	int32 TotalBeds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Telemetry")
	int32 OccupiedBeds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Telemetry")
	int32 ActiveInmates = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Telemetry")
	int32 SolitaryInmates = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Telemetry")
	int32 EscapedInmates = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Telemetry")
	int32 ContrabandConfiscatedCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Telemetry")
	ECountyPrisonSchedulePhase CurrentPhase = ECountyPrisonSchedulePhase::LightsOn;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prison|Telemetry")
	bool bFacilityLockdown = false;
};

/**
 * Pure C++ prison simulation engine owned by ACountyPrisonFacility and directly
 * instantiable headless inside automation tests without a UWorld or Actor.
 */
class TP_THIRDPERSON_API FCountyPrisonSimulation
{
public:
	FCountyPrisonSimulation();

	void ResetToDefaults();

	void SetSimClockSeconds(int64 NewUnixSeconds) { SimClockSeconds = FMath::Max<int64>(0, NewUnixSeconds); }
	int64 GetSimClockSeconds() const { return SimClockSeconds; }

	// ---- Schedule ----
	static ECountyPrisonSchedulePhase GetSchedulePhaseForHour(float Hour0To24);
	static bool IsActivityAllowedInPhase(ECountyPrisonSchedulePhase Phase, const FString& ActivityTag);
	static int32 GetMinimumStaffForPhase(ECountyPrisonSchedulePhase Phase);
	ECountyPrisonSchedulePhase GetCurrentPhase(float Hour0To24) const { return GetSchedulePhaseForHour(Hour0To24); }

	// ---- Security Classification & Blocks ----
	static ECountyPrisonSecurityClass ClassifySecurity(bool bViolentOffense, int32 PriorCustodyCount, int32 SentenceDays, float InitialRiskScore);
	const TArray<FCountyPrisonCellBlock>& GetCellBlocks() const { return CellBlocks; }
	bool FindBestBlockForSecurity(ECountyPrisonSecurityClass Class, FString& OutBlockId) const;
	void SetBlockLockdown(const FString& BlockId, bool bLocked);

	// ---- Booking / Intake Pipeline ----
	int32 AdmitInmate(
		int32 SourceCaseId,
		const FString& ActorId,
		const FString& DisplayName,
		int64 SentenceDays,
		int64 RequiredActiveHours,
		bool bViolentOffense,
		int32 PriorCustodyCount,
		int64 EscrowedCashCents,
		const TArray<FCountyPrisonEscrowedProperty>& Properties,
		bool bRestitutionPaid = true);

	bool AdvanceIntakeStage(int32 CustodyId, ECountyPrisonIntakeStage TargetStage);
	bool CompleteFullIntakePipeline(int32 CustodyId);
	bool GetInmate(int32 CustodyId, FCountyPrisonInmateRecord& OutRecord) const;
	TArray<FCountyPrisonInmateRecord> GetAllInmates() const;

	// ---- Dual-Clock Progression & Good Behavior ----
	bool AdvanceCustodyClock(int32 CustodyId, int64 CalendarDeltaSeconds, int64 ActiveDeltaSeconds, bool bPlayerOnline);
	static int64 ComputeGoodBehaviorReductionSeconds(int64 TotalSentenceSeconds, int32 StreakDays, int32 Infractions, bool bViolentOffense);
	int64 ApplyGoodBehaviorDay(int32 CustodyId, bool bCleanDay);
	bool IsSentenceSatisfied(int32 CustodyId) const;

	// ---- Needs & Activities ----
	bool StepInmateNeedsForPhase(int32 CustodyId, ECountyPrisonSchedulePhase Phase, float HoursElapsed);
	bool AttendEducationClass(int32 CustodyId);

	// ---- Prison Jobs ----
	const TArray<FCountyPrisonJobSpec>& GetJobCatalog() const { return JobCatalog; }
	bool AssignJob(int32 CustodyId, ECountyPrisonJob Job);
	int64 CompleteJobShift(int32 CustodyId, float SkillMultiplier = 1.0f);

	// ---- Commissary ----
	const TArray<FCountyPrisonCommissaryItem>& GetCommissaryCatalog() const { return CommissaryCatalog; }
	void ResetDailyCommissaryCaps();
	bool PurchaseCommissaryItem(int32 CustodyId, const FString& ItemId, int32 Quantity, FString& OutReason);

	// ---- Contraband & Searches ----
	bool PlantContrabandForTesting(int32 CustodyId, const FString& ItemCode);
	int32 RunContrabandSearch(int32 CustodyId, const FString& OfficerId, int64 SearchSeed, float Thoroughness01, TArray<FCountyPrisonContrabandRecord>& OutConfiscated);
	const TArray<FCountyPrisonContrabandRecord>& GetContrabandLog() const { return ContrabandLog; }

	// ---- Visitation ----
	int32 RequestVisitation(int32 CustodyId, const FString& VisitorActorId, const FString& Relationship, int64 ScheduledAtSeconds);
	bool ScreenAndApproveVisitation(int32 RequestId, bool bPassedScreening, const FString& DenialReason = FString());
	bool CompleteVisitation(int32 RequestId);
	bool GetVisitationRequest(int32 RequestId, FCountyPrisonVisitationRequest& OutReq) const;

	// ---- Parole Board Hearings ----
	static float ComputeParoleEligibilityFraction(bool bViolentOffense);
	bool IsEligibleForParole(int32 CustodyId) const;
	FCountyPrisonParoleHearingResult ConductParoleHearing(int32 CustodyId, int64 HearingSeed);

	// ---- Escape Risk & Abstract Containment Challenge (LAW-10.4) ----
	static float ComputeEscapeRiskScore(const FCountyPrisonInmateRecord& Inmate);
	FCountyPrisonEscapeAttemptResult AttemptAbstractEscapeChallenge(int32 CustodyId, float ChallengeSkill01, int64 AttemptSeed);
	bool ReturnEscapedInmateToCustody(int32 CustodyId, bool bVoluntarySurrender);

	// ---- Idempotent Release Clearance Pipeline ----
	bool AdvanceReleaseClearance(int32 CustodyId, ECountyPrisonReleaseStage TargetStage);
	FCountyPrisonReleaseReceipt ExecuteReleasePipeline(int32 CustodyId, bool bIsParoleRelease = false);

	// ---- Telemetry ----
	FCountyPrisonFacilitySummary GetSummary(float Hour0To24) const;

private:
	void SeedCellBlocks();
	void SeedJobCatalog();
	void SeedCommissaryCatalog();
	void ReleaseBedInBlock(const FString& BlockId);
	int32 AssignNextBedInBlock(const FString& BlockId);
	bool IsJobAllowedForSecurity(ECountyPrisonJob Job, ECountyPrisonSecurityClass Class) const;

	int64 SimClockSeconds = 1767225600;
	int32 NextCustodyId = 1;
	int32 NextContrabandId = 1;
	int32 NextVisitationId = 1;
	int32 NextHearingId = 1;

	TArray<FCountyPrisonCellBlock> CellBlocks;
	TArray<FCountyPrisonJobSpec> JobCatalog;
	TArray<FCountyPrisonCommissaryItem> CommissaryCatalog;
	TMap<int32, FCountyPrisonInmateRecord> Inmates;
	TArray<FCountyPrisonContrabandRecord> ContrabandLog;
	TMap<int32, FCountyPrisonVisitationRequest> VisitationRequests;
};

/**
 * Rich multi-part procedural Enterprise County Detention & Correctional Facility.
 * Constructed purely from engine cube/cylinder primitives with safe asset fallbacks.
 * Visualizes perimeter security walls, guard towers, sally port, cell blocks A-D, yard, and mess hall.
 */
UCLASS()
class TP_THIRDPERSON_API ACountyPrisonFacility : public AActor
{
	GENERATED_BODY()

public:
	ACountyPrisonFacility();

	UFUNCTION(BlueprintCallable, Category = "Prison|Facility")
	void SetFacilityHourOfDay(float NewHour0To24);

	UFUNCTION(BlueprintPure, Category = "Prison|Facility")
	float GetFacilityHourOfDay() const { return CurrentHourOfDay; }

	UFUNCTION(BlueprintCallable, Category = "Prison|Facility")
	int32 AdmitInmateBP(
		int32 SourceCaseId,
		const FString& ActorId,
		const FString& DisplayName,
		int64 SentenceDays,
		int64 RequiredActiveHours,
		bool bViolentOffense,
		int64 EscrowedCashCents);

	UFUNCTION(BlueprintCallable, Category = "Prison|Facility")
	bool AssignInmateJob(int32 CustodyId, ECountyPrisonJob Job);

	UFUNCTION(BlueprintCallable, Category = "Prison|Facility")
	int64 CompleteInmateShift(int32 CustodyId, float SkillMultiplier = 1.0f);

	UFUNCTION(BlueprintCallable, Category = "Prison|Facility")
	bool BuyCommissaryItem(int32 CustodyId, const FString& ItemId, int32 Quantity, FString& OutReason);

	UFUNCTION(BlueprintCallable, Category = "Prison|Facility")
	FCountyPrisonParoleHearingResult HoldParoleHearing(int32 CustodyId, int64 HearingSeed);

	UFUNCTION(BlueprintCallable, Category = "Prison|Facility")
	FCountyPrisonReleaseReceipt ReleaseInmate(int32 CustodyId, bool bParole);

	UFUNCTION(BlueprintPure, Category = "Prison|Facility")
	FCountyPrisonFacilitySummary GetFacilitySummary() const;

	UFUNCTION(BlueprintCallable, Category = "Prison|Facility")
	void RefreshFacilitySignageAndLighting();

	FCountyPrisonSimulation& GetSimulation() { return Sim; }
	const FCountyPrisonSimulation& GetSimulation() const { return Sim; }

protected:
	virtual void BeginPlay() override;

private:
	void BuildProceduralFacility(UStaticMesh* CubeMesh, UStaticMesh* CylinderMesh);
	UStaticMeshComponent* AddFacilityPart(
		const FString& PartName,
		UStaticMesh* Mesh,
		const FVector& RelLocation,
		const FVector& RelScale,
		const FRotator& RelRotation = FRotator::ZeroRotator,
		bool bCollisionEnabled = true);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> FacilityBounds;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UTextRenderComponent> MainSignText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UTextRenderComponent> StatusBoardText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> YardLightWest;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> YardLightEast;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> SallyPortLight;

	UPROPERTY(EditAnywhere, Category = "Prison|Facility")
	float CurrentHourOfDay = 8.0f;

	FCountyPrisonSimulation Sim;
};

/**
 * Rich multi-part procedural classical Enterprise County Courthouse building.
 * Features a stepped marble podium, 6 portico columns, triangular pediment, central cupola dome,
 * double entry doors, exterior signage, and a furnished interior courtroom layout.
 */
UCLASS()
class TP_THIRDPERSON_API ACountyCourthouseBuilding : public AActor
{
	GENERATED_BODY()

public:
	ACountyCourthouseBuilding();

	UFUNCTION(BlueprintCallable, Category = "Courthouse")
	void SetActiveDocketStatus(const FString& CaseNumber, const FString& Headline, bool bCourtInSession);

	UFUNCTION(BlueprintPure, Category = "Courthouse")
	bool IsCourtInSession() const { return bInSession; }

	UFUNCTION(BlueprintPure, Category = "Courthouse")
	FString GetDisplayedCaseNumber() const { return ActiveCaseNumber; }

	UFUNCTION(BlueprintCallable, Category = "Courthouse")
	void SetDoorsOpen(bool bOpen);

	UFUNCTION(BlueprintPure, Category = "Courthouse")
	bool AreDoorsOpen() const { return bDoorsOpen; }

protected:
	virtual void BeginPlay() override;

private:
	void BuildProceduralCourthouse(UStaticMesh* CubeMesh, UStaticMesh* CylinderMesh);
	UStaticMeshComponent* AddCourthousePart(
		const FString& PartName,
		UStaticMesh* Mesh,
		const FVector& RelLocation,
		const FVector& RelScale,
		const FRotator& RelRotation = FRotator::ZeroRotator,
		bool bCollisionEnabled = true);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> CourthouseBounds;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> EntryDoorLeft;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> EntryDoorRight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UTextRenderComponent> PedimentSignText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UTextRenderComponent> DocketBoardText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> PorticoLightLeft;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> PorticoLightRight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> CourtroomLight;

	UPROPERTY(VisibleAnywhere, Category = "Courthouse")
	bool bInSession = false;

	UPROPERTY(VisibleAnywhere, Category = "Courthouse")
	bool bDoorsOpen = false;

	UPROPERTY(VisibleAnywhere, Category = "Courthouse")
	FString ActiveCaseNumber = TEXT("NO ACTIVE HEARING");
};
