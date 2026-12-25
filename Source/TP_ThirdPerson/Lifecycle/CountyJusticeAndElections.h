// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CountyJusticeAndElections.generated.h"

/**
 * Severity classification for statutory criminal and civil charges in Enterprise County.
 * Higher tiers increase bail bands, juror count requirements, and statutory sentencing ceilings.
 */
UENUM(BlueprintType)
enum class ECountyCourtChargeTier : uint8
{
	Infraction    UMETA(DisplayName = "Infraction"),
	Misdemeanor   UMETA(DisplayName = "Misdemeanor"),
	Felony        UMETA(DisplayName = "Felony"),
	CapitalFelony UMETA(DisplayName = "Capital Felony")
};

/**
 * Full lifecycle state of a courthouse docket case.
 * Transitions are strictly validated and recorded in the immutable audit log.
 */
UENUM(BlueprintType)
enum class ECountyCourtCaseStatus : uint8
{
	Open           UMETA(DisplayName = "Open"),
	Assigned       UMETA(DisplayName = "Assigned"),
	EvidenceReview UMETA(DisplayName = "Evidence Review"),
	Charged        UMETA(DisplayName = "Charged"),
	Pretrial       UMETA(DisplayName = "Pretrial"),
	InTrial        UMETA(DisplayName = "In Trial"),
	Deliberation   UMETA(DisplayName = "Deliberation"),
	Convicted      UMETA(DisplayName = "Convicted"),
	Acquitted      UMETA(DisplayName = "Acquitted"),
	Dismissed      UMETA(DisplayName = "Dismissed"),
	Sentenced      UMETA(DisplayName = "Sentenced"),
	AppealPending  UMETA(DisplayName = "Appeal Pending"),
	AppealUpheld   UMETA(DisplayName = "Appeal Upheld"),
	AppealReversed UMETA(DisplayName = "Appeal Reversed"),
	AppealModified UMETA(DisplayName = "Appeal Modified"),
	Expunged       UMETA(DisplayName = "Expunged"),
	Closed         UMETA(DisplayName = "Closed")
};

/**
 * Evidentiary category for chain-of-custody records tied to committed simulation events.
 */
UENUM(BlueprintType)
enum class ECountyJusticeEvidenceKind : uint8
{
	PhysicalObject  UMETA(DisplayName = "Physical Object"),
	ForensicSample  UMETA(DisplayName = "Forensic Sample"),
	FinancialLedger UMETA(DisplayName = "Financial Ledger"),
	WitnessStatement UMETA(DisplayName = "Witness Statement"),
	CameraRecording UMETA(DisplayName = "Camera Recording"),
	DigitalLog      UMETA(DisplayName = "Digital Log"),
	PermitRecord    UMETA(DisplayName = "Permit Record"),
	ContrabandItem  UMETA(DisplayName = "Contraband Item")
};

/**
 * Chain-of-custody lifecycle status for a single piece of evidence.
 */
UENUM(BlueprintType)
enum class ECountyJusticeEvidenceStatus : uint8
{
	Collected   UMETA(DisplayName = "Collected"),
	Sealed      UMETA(DisplayName = "Sealed"),
	InLab       UMETA(DisplayName = "In Lab"),
	LabComplete UMETA(DisplayName = "Lab Complete"),
	Admitted    UMETA(DisplayName = "Admitted"),
	Excluded    UMETA(DisplayName = "Excluded"),
	Tampered    UMETA(DisplayName = "Tampered"),
	Released    UMETA(DisplayName = "Released")
};

/**
 * Judicial warrant classification issued by a conflict-free county judge.
 */
UENUM(BlueprintType)
enum class ECountyWarrantType : uint8
{
	Arrest UMETA(DisplayName = "Arrest Warrant"),
	Search UMETA(DisplayName = "Search Warrant"),
	Bench  UMETA(DisplayName = "Bench Warrant")
};

/**
 * Lifecycle state of an arrest, search, or bench warrant.
 */
UENUM(BlueprintType)
enum class ECountyWarrantStatus : uint8
{
	Requested UMETA(DisplayName = "Requested"),
	Issued    UMETA(DisplayName = "Issued"),
	Active    UMETA(DisplayName = "Active"),
	Executed  UMETA(DisplayName = "Executed"),
	Expired   UMETA(DisplayName = "Expired"),
	Quashed   UMETA(DisplayName = "Quashed"),
	Recalled  UMETA(DisplayName = "Recalled")
};

/**
 * Pretrial release / bail conditions ordered at arraignment.
 */
UENUM(BlueprintType)
enum class ECountyCourtBailType : uint8
{
	ReleaseOnOwnRecognizance UMETA(DisplayName = "Release on Own Recognizance"),
	CashBail                 UMETA(DisplayName = "Cash Bail"),
	SuretyBond               UMETA(DisplayName = "Surety Bond"),
	DeniedNoBail             UMETA(DisplayName = "Denied (No Bail)")
};

/**
 * Disposition state of a bail or surety bond posting.
 */
UENUM(BlueprintType)
enum class ECountyCourtBailStatus : uint8
{
	NotSet    UMETA(DisplayName = "Not Set"),
	Ordered   UMETA(DisplayName = "Ordered"),
	Posted    UMETA(DisplayName = "Posted"),
	Exonerated UMETA(DisplayName = "Exonerated"),
	Forfeited UMETA(DisplayName = "Forfeited"),
	Denied    UMETA(DisplayName = "Denied")
};

/**
 * Negotiation state of a prosecutor plea bargain proposal.
 */
UENUM(BlueprintType)
enum class ECountyCourtPleaStatus : uint8
{
	None     UMETA(DisplayName = "None"),
	Offered  UMETA(DisplayName = "Offered"),
	Countered UMETA(DisplayName = "Countered"),
	Accepted UMETA(DisplayName = "Accepted"),
	Rejected UMETA(DisplayName = "Rejected"),
	Approved UMETA(DisplayName = "Approved"),
	VetoedByJudge UMETA(DisplayName = "Vetoed by Judge"),
	Expired  UMETA(DisplayName = "Expired")
};

/**
 * Grounds cited when appealing a conviction or imposed sentence.
 */
UENUM(BlueprintType)
enum class ECountyCourtAppealGround : uint8
{
	ProceduralError      UMETA(DisplayName = "Procedural Error"),
	InsufficientEvidence UMETA(DisplayName = "Insufficient Evidence"),
	NewEvidence          UMETA(DisplayName = "New Evidence"),
	ExcessiveSentence    UMETA(DisplayName = "Excessive Sentence"),
	Misconduct           UMETA(DisplayName = "Misconduct"),
	TamperedEvidence     UMETA(DisplayName = "Tampered Evidence")
};

/**
 * Final outcome of a jury deliberation round sequence.
 */
UENUM(BlueprintType)
enum class ECountyCourtVerdictType : uint8
{
	Pending   UMETA(DisplayName = "Pending"),
	Guilty    UMETA(DisplayName = "Guilty"),
	NotGuilty UMETA(DisplayName = "Not Guilty"),
	HungJury  UMETA(DisplayName = "Hung Jury"),
	Dismissed UMETA(DisplayName = "Dismissed")
};

/**
 * The eight voting and economic districts of Enterprise County.
 */
UENUM(BlueprintType)
enum class ECountyElectionDistrict : uint8
{
	HarborView    UMETA(DisplayName = "Harbor View"),
	OldTown       UMETA(DisplayName = "Old Town"),
	IndustrialBelt UMETA(DisplayName = "Industrial Belt"),
	PineRidge     UMETA(DisplayName = "Pine Ridge"),
	Meadowbrook   UMETA(DisplayName = "Meadowbrook"),
	HeartlandMall UMETA(DisplayName = "Heartland Mall"),
	WestFarmlands UMETA(DisplayName = "West Farmlands"),
	CivicCenter   UMETA(DisplayName = "Civic Center")
};

/**
 * Elected offices in Enterprise County government (7 total seats).
 */
UENUM(BlueprintType)
enum class ECountyElectionOffice : uint8
{
	Mayor            UMETA(DisplayName = "Mayor"),
	Sheriff          UMETA(DisplayName = "Sheriff"),
	DistrictAttorney UMETA(DisplayName = "District Attorney"),
	CountyJudge      UMETA(DisplayName = "County Judge"),
	CouncilDistrict1 UMETA(DisplayName = "Council Seat 1"),
	CouncilDistrict2 UMETA(DisplayName = "Council Seat 2"),
	CouncilDistrict3 UMETA(DisplayName = "Council Seat 3")
};

/**
 * Lifecycle stage of a county election contest.
 */
UENUM(BlueprintType)
enum class ECountyElectionPhase : uint8
{
	Scheduled      UMETA(DisplayName = "Scheduled"),
	NominationOpen UMETA(DisplayName = "Nomination Open"),
	Campaigning    UMETA(DisplayName = "Campaigning"),
	VotingOpen     UMETA(DisplayName = "Voting Open"),
	Counting       UMETA(DisplayName = "Counting"),
	RunoffRequired UMETA(DisplayName = "Runoff Required"),
	RunoffVoting   UMETA(DisplayName = "Runoff Voting"),
	Certified      UMETA(DisplayName = "Certified"),
	Cancelled      UMETA(DisplayName = "Cancelled")
};

/**
 * Vote-tallying algorithm used for an election contest.
 */
UENUM(BlueprintType)
enum class ECountyElectionTallyMode : uint8
{
	Plurality   UMETA(DisplayName = "Plurality"),
	RankedChoice UMETA(DisplayName = "Ranked Choice (IRV)")
};

/**
 * Policy domains that candidates campaign on and county voters weigh.
 */
UENUM(BlueprintType)
enum class ECountyElectionPolicyAxis : uint8
{
	TaxPolicy     UMETA(DisplayName = "Tax Policy"),
	PublicSafety  UMETA(DisplayName = "Public Safety"),
	BusinessGrowth UMETA(DisplayName = "Business Growth"),
	Infrastructure UMETA(DisplayName = "Infrastructure"),
	GreenEnergy   UMETA(DisplayName = "Green Energy"),
	SocialServices UMETA(DisplayName = "Social Services"),
	JusticeReform UMETA(DisplayName = "Justice Reform")
};

/**
 * Typed legislative ordinance categories governed by charter caps.
 */
UENUM(BlueprintType)
enum class ECountyOrdinanceType : uint8
{
	SalesTax            UMETA(DisplayName = "Sales Tax (Basis Points)"),
	FuelTax             UMETA(DisplayName = "Fuel Tax (Cents/Gallon)"),
	BusinessLicenseFee  UMETA(DisplayName = "Business License Fee (Cents)"),
	SpeedLimit          UMETA(DisplayName = "Default Speed Limit (MPH)"),
	Curfew              UMETA(DisplayName = "Curfew Hour (0-23)"),
	GreenEnergySubsidy  UMETA(DisplayName = "Green Energy Subsidy (Cents/Mo)"),
	RestrictedOpsPolicy UMETA(DisplayName = "Restricted Ops Policy (Tier 0-3)"),
	ParkingFee          UMETA(DisplayName = "Parking Fee (Cents/Hr)"),
	ZoningRule          UMETA(DisplayName = "Zoning Density Rule (Tier 1-5)"),
	PublicSafetyBudget  UMETA(DisplayName = "Public Safety Budget (Cents/Mo)")
};

/**
 * State machine lifecycle of a county ordinance bill.
 */
UENUM(BlueprintType)
enum class ECountyOrdinanceStatus : uint8
{
	Draft         UMETA(DisplayName = "Draft"),
	Validated     UMETA(DisplayName = "Validated"),
	PublicComment UMETA(DisplayName = "Public Comment"),
	CouncilVote   UMETA(DisplayName = "Council Vote"),
	Passed        UMETA(DisplayName = "Passed"),
	Vetoed        UMETA(DisplayName = "Vetoed"),
	Overridden    UMETA(DisplayName = "Overridden"),
	Published     UMETA(DisplayName = "Published"),
	Effective     UMETA(DisplayName = "Effective"),
	Rejected      UMETA(DisplayName = "Rejected"),
	Repealed      UMETA(DisplayName = "Repealed"),
	Superseded    UMETA(DisplayName = "Superseded")
};

/**
 * Type of accountability petition submitted by county residents.
 */
UENUM(BlueprintType)
enum class ECountyElectionPetitionType : uint8
{
	LegislationAgenda UMETA(DisplayName = "Legislation Agenda"),
	RecallOfficial    UMETA(DisplayName = "Recall Official"),
	ImpeachmentInquiry UMETA(DisplayName = "Impeachment Inquiry")
};

/**
 * Lifecycle state of an accountability or agenda petition.
 */
UENUM(BlueprintType)
enum class ECountyElectionPetitionStatus : uint8
{
	CollectingSignatures UMETA(DisplayName = "Collecting Signatures"),
	Qualified            UMETA(DisplayName = "Qualified"),
	InHearing            UMETA(DisplayName = "In Hearing"),
	UpheldOrPassed       UMETA(DisplayName = "Upheld / Passed"),
	RejectedOrFailed     UMETA(DisplayName = "Rejected / Failed"),
	Expired              UMETA(DisplayName = "Expired")
};

/**
 * Statutory definition of a single offense in the Enterprise County penal code.
 * All currency bounds are expressed in integer cents.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyCourtChargeDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Charges")
	FString ChargeCode;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Charges")
	FString Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Charges")
	ECountyCourtChargeTier Tier = ECountyCourtChargeTier::Misdemeanor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Charges")
	int64 MinFineCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Charges")
	int64 MaxFineCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Charges")
	int32 MinJailDays = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Charges")
	int32 MaxJailDays = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Charges")
	int32 MinProbationDays = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Charges")
	int32 MaxProbationDays = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Charges")
	int32 MinCommunityServiceHours = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Charges")
	int32 MaxCommunityServiceHours = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Charges")
	int64 BaseBailCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Charges")
	bool bBailEligible = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Charges")
	bool bExpungementEligible = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Charges")
	int32 ExpungementWaitDays = 180;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Charges")
	int32 StatuteOfLimitationsDays = 365;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Charges")
	int32 EnactedLawVersion = 1;
};

/**
 * Single transfer or inspection entry in an evidence item's immutable custody log.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyJusticeCustodyHop
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	int64 TimestampSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	FString FromActorId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	FString ToActorId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	FString LocationTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	FString Action;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	int64 VerifiedDigest = 0;
};

/**
 * Evidence item bound to an immutable simulation event with tamper-evident digest tracking.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyJusticeEvidenceItem
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	int32 EvidenceId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	int32 CaseId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	FString SourceEventId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	ECountyJusticeEvidenceKind Kind = ECountyJusticeEvidenceKind::PhysicalObject;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	ECountyJusticeEvidenceStatus Status = ECountyJusticeEvidenceStatus::Collected;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	FString Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	FString CollectedByActorId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	FString CurrentCustodianId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	FString SubjectActorId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	int64 CollectedAtSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	int64 OriginalDigest = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	int64 CurrentDigest = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	int32 LinkedWarrantId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	bool bSealed = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	bool bTampered = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	bool bLabTested = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	bool bLabInculpatory = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	float BaseReliability = 0.70f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	float EvidentiaryWeight = 0.50f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	FString LabFindings;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	FString ExclusionReason;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Evidence")
	TArray<FCountyJusticeCustodyHop> CustodyHistory;
};

/**
 * Judicial warrant record with probable-cause scoring, conflict checking, and expiry.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyWarrantRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Warrants")
	int32 WarrantId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Warrants")
	int32 CaseId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Warrants")
	ECountyWarrantType WarrantType = ECountyWarrantType::Arrest;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Warrants")
	ECountyWarrantStatus Status = ECountyWarrantStatus::Requested;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Warrants")
	FString TargetActorId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Warrants")
	FString TargetLocationTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Warrants")
	FString RequestingOfficerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Warrants")
	FString IssuingJudgeId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Warrants")
	FString ExecutingOfficerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Warrants")
	FString AffidavitSummary;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Warrants")
	float ProbableCauseScore = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Warrants")
	float MinimumRequiredScore = 0.60f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Warrants")
	int64 RequestedAtSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Warrants")
	int64 IssuedAtSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Warrants")
	int64 ExpiresAtSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Warrants")
	int64 ExecutedAtSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Warrants")
	FString QuashOrRecallReason;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Warrants")
	TArray<int32> SupportingEvidenceIds;
};

/**
 * Bail or surety bond assessment and financial status (all currency in integer cents).
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyCourtBailRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Bail")
	ECountyCourtBailType BailType = ECountyCourtBailType::CashBail;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Bail")
	ECountyCourtBailStatus Status = ECountyCourtBailStatus::NotSet;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Bail")
	int64 RequiredAmountCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Bail")
	int64 PostedAmountCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Bail")
	int64 SuretyFeeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Bail")
	int64 RefundedAmountCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Bail")
	int64 ForfeitedAmountCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Bail")
	float FlightRiskScore = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Bail")
	float PublicDangerScore = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Bail")
	FString PostedByActorId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Bail")
	int64 PostedAtSeconds = 0;
};

/**
 * Prosecutor plea bargain proposal bound to a specific docket case.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyCourtPleaOffer
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Plea")
	ECountyCourtPleaStatus Status = ECountyCourtPleaStatus::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Plea")
	FString OriginalChargeCode;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Plea")
	FString OfferedChargeCode;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Plea")
	int64 OfferedFineCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Plea")
	int32 OfferedJailDays = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Plea")
	int32 OfferedProbationDays = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Plea")
	int32 OfferedCommunityServiceHours = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Plea")
	int64 OfferedRestitutionCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Plea")
	float ProsecutionWinProbability = 0.50f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Plea")
	int64 ExpiresAtSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Plea")
	FString Rationale;
};

/**
 * Single seated juror profile participating in deterministic deliberation.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyCourtJuror
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Jury")
	int32 JurorId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Jury")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Jury")
	ECountyElectionDistrict HomeDistrict = ECountyElectionDistrict::CivicCenter;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Jury")
	int32 Age = 35;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Jury")
	float Skepticism = 0.50f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Jury")
	float LawAndOrderBias = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Jury")
	float PersuasionStrength = 0.50f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Jury")
	float CurrentGuiltyLeaning = 0.50f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Jury")
	bool bStruck = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Jury")
	bool bVotedGuilty = false;
};

/**
 * Complete jury deliberation summary produced by the deterministic panel engine.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyCourtJuryDeliberationResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Jury")
	ECountyCourtVerdictType Verdict = ECountyCourtVerdictType::Pending;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Jury")
	int32 JurySize = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Jury")
	int32 GuiltyVotes = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Jury")
	int32 NotGuiltyVotes = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Jury")
	int32 RoundsCompleted = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Jury")
	float AverageFinalLeaning = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Jury")
	bool bUnanimous = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Jury")
	TArray<FCountyCourtJuror> SeatedJurors;
};

/**
 * Imposed criminal or civil sentence calculated strictly within enacted statutory bands.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyCourtSentence
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Sentencing")
	bool bImposed = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Sentencing")
	int32 AppliedLawVersion = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Sentencing")
	int64 FineCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Sentencing")
	int64 CourtCostsCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Sentencing")
	int64 RestitutionCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Sentencing")
	int32 GrossJailDays = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Sentencing")
	int32 TimeServedCreditDays = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Sentencing")
	int32 NetJailDays = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Sentencing")
	int32 ActiveDetentionHoursRequired = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Sentencing")
	int32 ProbationDays = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Sentencing")
	int32 CommunityServiceHours = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Sentencing")
	float SeverityIndex = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Sentencing")
	FString JudgeActorId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Sentencing")
	int64 ImposedAtSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Sentencing")
	int64 AppealDeadlineSeconds = 0;
};

/**
 * Appellate filing and ruling attached to a sentenced case.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyCourtAppealRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Appeals")
	bool bFiled = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Appeals")
	ECountyCourtAppealGround Ground = ECountyCourtAppealGround::ProceduralError;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Appeals")
	FString FilingSummary;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Appeals")
	FString ReviewingJudgeId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Appeals")
	int64 FiledAtSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Appeals")
	int64 ResolvedAtSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Appeals")
	bool bResolved = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Appeals")
	ECountyCourtCaseStatus OutcomeStatus = ECountyCourtCaseStatus::AppealPending;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Appeals")
	int64 RefundedFineCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Appeals")
	int32 ReducedJailDays = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Appeals")
	FString OpinionText;
};

/**
 * Complete docket case record uniting charges, evidence, bail, plea, jury, sentence, and appeal.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyCourtCaseRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	int32 CaseId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	FString CaseNumber;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	FString IncidentId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	FString DefendantActorId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	FString VictimActorId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	FString InvestigatingOfficerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	FString ProsecutorId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	FString DefenseCounselId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	FString AssignedJudgeId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	FString ChargeCode;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	ECountyCourtChargeTier ChargeTier = ECountyCourtChargeTier::Misdemeanor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	ECountyCourtCaseStatus Status = ECountyCourtCaseStatus::Open;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	int32 IncidentLawVersion = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	int32 PriorConvictions = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	int32 PretrialDetentionDays = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	int64 ClaimedDamagesCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	int64 OpenedAtSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	int64 PretrialDeadlineSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	int64 ClosedAtSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	bool bConflictReassigned = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	bool bSealed = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	int32 Revision = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	TArray<int32> EvidenceIds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	TArray<int32> WarrantIds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	FCountyCourtBailRecord Bail;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	FCountyCourtPleaOffer PleaOffer;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	FCountyCourtJuryDeliberationResult JuryResult;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	FCountyCourtSentence Sentence;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	FCountyCourtAppealRecord Appeal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Docket")
	FString DispositionNotes;
};

/**
 * Immutable audit record emitted for sensitive reads, rulings, evidence transfers, and overrides.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyJusticeAuditEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Audit")
	int32 AuditId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Audit")
	int64 TimestampSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Audit")
	FString ActorId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Audit")
	FString Domain;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Audit")
	FString Action;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Audit")
	int32 EntityId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Justice|Audit")
	FString Detail;
};

/**
 * Demographic, turnout, and policy-preference profile for one of the 8 county districts.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyElectionDistrictProfile
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Districts")
	ECountyElectionDistrict District = ECountyElectionDistrict::CivicCenter;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Districts")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Districts")
	int32 RegisteredVoters = 1000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Districts")
	float BaseTurnoutRate = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Districts")
	float EconomicSensitivity = 0.50f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Districts")
	float SwingPropensity = 0.35f;

	/** Policy alignment targets in [-1, 1] per axis. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Districts")
	TMap<ECountyElectionPolicyAxis, float> PolicyLeanings;
};

/**
 * Campaign platform and financial ledger for a candidate running for elected office.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyElectionCandidate
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Candidates")
	int32 CandidateId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Candidates")
	FString ActorId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Candidates")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Candidates")
	FString PartyOrSlate;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Candidates")
	ECountyElectionOffice Office = ECountyElectionOffice::Mayor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Candidates")
	ECountyElectionDistrict HomeDistrict = ECountyElectionDistrict::CivicCenter;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Candidates")
	int32 ResidencyHours = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Candidates")
	bool bHasDisqualifyingFelony = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Candidates")
	bool bIncumbent = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Candidates")
	int64 FilingFeePaidCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Candidates")
	int64 CampaignFundsCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Candidates")
	int64 CampaignSpentCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Candidates")
	int64 SpendingCapCents = 25000000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Candidates")
	int32 RalliesHeld = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Candidates")
	int32 DebatesWon = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Candidates")
	float CharismaScore = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Candidates")
	float ApprovalRating = 0.50f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Candidates")
	float MomentumBonus = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Candidates")
	TMap<ECountyElectionPolicyAxis, float> Platform;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Candidates")
	FString Slogan;
};

/**
 * Single ballot cast by an eligible voter (supports both plurality and ranked-choice IRV).
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyElectionBallot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Voting")
	FString VoterId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Voting")
	ECountyElectionDistrict District = ECountyElectionDistrict::CivicCenter;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Voting")
	int32 Weight = 1;

	/** Ordered candidate IDs from first choice to last choice. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Voting")
	TArray<int32> RankedCandidateIds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Voting")
	int64 CastAtSeconds = 0;
};

/**
 * Single round snapshot produced during plurality or instant-runoff tallying.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyElectionTallyRound
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Voting")
	int32 RoundNumber = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Voting")
	TMap<int32, int32> CandidateVotes;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Voting")
	int32 ExhaustedBallots = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Voting")
	int32 EliminatedCandidateId = 0;
};

/**
 * Complete certified or runoff-pending outcome for a single election contest.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyElectionTallyResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Voting")
	ECountyElectionTallyMode Mode = ECountyElectionTallyMode::Plurality;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Voting")
	int32 TotalBallots = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Voting")
	int32 ValidVotes = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Voting")
	int32 WinnerCandidateId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Voting")
	int32 RunnerUpCandidateId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Voting")
	bool bMajorityAchieved = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Voting")
	bool bRunoffRequired = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Voting")
	bool bTieBreakUsed = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Voting")
	TMap<int32, int32> FinalVotes;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Voting")
	TArray<FCountyElectionTallyRound> Rounds;
};

/**
 * Single scheduled or active county election contest.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyElectionContest
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Contests")
	int32 ElectionId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Contests")
	ECountyElectionOffice Office = ECountyElectionOffice::Mayor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Contests")
	ECountyElectionPhase Phase = ECountyElectionPhase::Scheduled;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Contests")
	ECountyElectionTallyMode TallyMode = ECountyElectionTallyMode::Plurality;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Contests")
	bool bSpecialElection = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Contests")
	int64 NominationCloseSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Contests")
	int64 VotingOpenSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Contests")
	int64 VotingCloseSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Contests")
	int64 ElectionSeed = 1337;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Contests")
	TArray<int32> CandidateIds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Contests")
	TArray<int32> RunoffCandidateIds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Contests")
	TArray<FCountyElectionBallot> Ballots;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Contests")
	FCountyElectionTallyResult Result;
};

/**
 * Seated official occupying one of the 7 elected Enterprise County offices.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyElectionOfficeHolder
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Government")
	ECountyElectionOffice Office = ECountyElectionOffice::Mayor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Government")
	FString ActorId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Government")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Government")
	bool bIsNPC = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Government")
	bool bInterimAppointment = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Government")
	float ApprovalRating = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Government")
	int64 TermStartSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Government")
	int64 TermEndSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Government")
	int64 SalaryPerDayCents = 8000;
};

/**
 * Legislative bill / county ordinance with fiscal projections, veto/override tracking, and law version.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyOrdinanceBill
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	int32 BillId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	FString Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	FString Summary;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	ECountyOrdinanceType OrdinanceType = ECountyOrdinanceType::SalesTax;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	ECountyOrdinanceStatus Status = ECountyOrdinanceStatus::Draft;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	FString SponsorActorId;

	/** New typed integer parameter value (e.g. basis points, cents, MPH, hour, tier). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	int64 ProposedValue = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	int64 PreviousValue = 0;

	/** Monthly projected county treasury delta in integer cents (positive = revenue, negative = cost). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	int64 EstimatedMonthlyFiscalDeltaCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	bool bRetroactiveAttempt = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	bool bTargetsSpecificIndividual = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	int32 BaseLawVersion = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	int32 EnactedLawVersion = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	int32 PublicCommentsCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	TMap<ECountyElectionOffice, bool> CouncilVotes;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	int32 Ayes = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	int32 Nays = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	bool bExecutiveVetoed = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	bool bOverrideVote = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	int64 CreatedAtSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	int64 EffectiveAtSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	FString ValidationMessage;
};

/**
 * Snapshot of currently active enacted county ordinances bound to a monotonically increasing LawVersion.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyOrdinancePolicySnapshot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	int32 LawVersion = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	int64 SalesTaxBasisPoints = 600; // 6.00%

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	int64 FuelTaxCentsPerGallon = 28;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	int64 BusinessLicenseFeeCents = 25000; // $250.00

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	int64 DefaultSpeedLimitMPH = 45;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	int64 CurfewHour = 0; // 0 = no curfew

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	int64 GreenEnergySubsidyCents = 5000000; // $50,000/mo

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	int64 RestrictedOpsTier = 1; // 0 = unrestricted, 3 = strict

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	int64 ParkingFeeCentsPerHour = 200; // $2.00/hr

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	int64 ZoningDensityTier = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Legislation")
	int64 PublicSafetyBudgetCents = 45000000; // $450,000/mo
};

/**
 * Citizen petition supporting agenda placement, recall election, or impeachment inquiry.
 */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyElectionPetition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Petitions")
	int32 PetitionId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Petitions")
	ECountyElectionPetitionType Type = ECountyElectionPetitionType::LegislationAgenda;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Petitions")
	ECountyElectionPetitionStatus Status = ECountyElectionPetitionStatus::CollectingSignatures;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Petitions")
	ECountyElectionOffice TargetOffice = ECountyElectionOffice::Mayor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Petitions")
	FString Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Petitions")
	FString Grounds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Petitions")
	FString SponsorActorId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Petitions")
	int32 RequiredSignatures = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Petitions")
	TArray<FString> SignerIds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Petitions")
	int64 CreatedAtSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Petitions")
	int64 ExpiresAtSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elections|Petitions")
	FString OutcomeSummary;
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FCountyCourtCaseStatusChanged, int32 /*CaseId*/, ECountyCourtCaseStatus /*NewStatus*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FCountyElectionCertified, int32 /*ElectionId*/, ECountyElectionOffice /*Office*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FCountyOrdinanceEnacted, int32 /*BillId*/, int32 /*NewLawVersion*/);

/**
 * Authoritative GameInstance subsystem for Enterprise County's courthouse docket,
 * evidence chain-of-custody, warrants, bail, plea bargaining, jury trials, appeals,
 * expungements, county government offices, district elections, legislation, and petitions.
 *
 * Pure deterministic static helper methods allow full headless automation testing without a UWorld.
 */
UCLASS()
class TP_THIRDPERSON_API UCountyJusticeAndElectionsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	FCountyCourtCaseStatusChanged OnCaseStatusChanged;
	FCountyElectionCertified OnElectionCertified;
	FCountyOrdinanceEnacted OnOrdinanceEnacted;

	// ---- Clock & Initialization ----

	UFUNCTION(BlueprintCallable, Category = "Justice|Core")
	void SetSimulationClockSeconds(int64 NewUnixSeconds);

	UFUNCTION(BlueprintPure, Category = "Justice|Core")
	int64 GetSimulationClockSeconds() const { return SimClockSeconds; }

	UFUNCTION(BlueprintCallable, Category = "Justice|Core")
	void ResetToDefaultCountyState();

	UFUNCTION(BlueprintPure, Category = "Justice|Core")
	int64 GetCountyTreasuryCents() const { return CountyTreasuryCents; }

	UFUNCTION(BlueprintCallable, Category = "Justice|Core")
	void AdjustCountyTreasuryCents(int64 DeltaCents, const FString& Reason);

	UFUNCTION(BlueprintPure, Category = "Justice|Core")
	int32 GetCurrentLawVersion() const { return ActivePolicy.LawVersion; }

	UFUNCTION(BlueprintPure, Category = "Justice|Core")
	FCountyOrdinancePolicySnapshot GetActivePolicy() const { return ActivePolicy; }

	UFUNCTION(BlueprintPure, Category = "Justice|Core")
	bool GetPolicySnapshotForVersion(int32 LawVersion, FCountyOrdinancePolicySnapshot& OutSnapshot) const;

	// ---- Charge Catalog ----

	UFUNCTION(BlueprintPure, Category = "Justice|Charges")
	bool GetChargeDefinition(const FString& ChargeCode, FCountyCourtChargeDefinition& OutDef) const;

	UFUNCTION(BlueprintPure, Category = "Justice|Charges")
	TArray<FCountyCourtChargeDefinition> GetAllChargeDefinitions() const;

	// ---- Courthouse Docket ----

	UFUNCTION(BlueprintCallable, Category = "Justice|Docket")
	int32 OpenCase(
		const FString& IncidentId,
		const FString& DefendantActorId,
		const FString& VictimActorId,
		const FString& InvestigatingOfficerId,
		const FString& ChargeCode,
		int32 PriorConvictions,
		int64 ClaimedDamagesCents = 0);

	UFUNCTION(BlueprintPure, Category = "Justice|Docket")
	bool GetCase(int32 CaseId, FCountyCourtCaseRecord& OutCase) const;

	UFUNCTION(BlueprintPure, Category = "Justice|Docket")
	TArray<FCountyCourtCaseRecord> GetAllCases() const;

	UFUNCTION(BlueprintCallable, Category = "Justice|Docket")
	bool AssignJudgeAndCounsel(
		int32 CaseId,
		const FString& RequestedJudgeId,
		const FString& ProsecutorId,
		const FString& DefenseCounselId,
		const TArray<FString>& JudgeConflictActorIds,
		FString& OutAssignedJudgeId);

	UFUNCTION(BlueprintCallable, Category = "Justice|Docket")
	bool FileFormalCharges(int32 CaseId, const FString& ProsecutorId);

	UFUNCTION(BlueprintCallable, Category = "Justice|Docket")
	bool DismissCase(int32 CaseId, const FString& ActorId, const FString& Reason);

	UFUNCTION(BlueprintCallable, Category = "Justice|Docket")
	bool AddPretrialDetentionDays(int32 CaseId, int32 AdditionalDays);

	UFUNCTION(BlueprintPure, Category = "Justice|Docket")
	int32 CheckExpiredPretrialTimeouts();

	// ---- Evidence Chain of Custody ----

	UFUNCTION(BlueprintCallable, Category = "Justice|Evidence")
	int32 CollectEvidence(
		int32 CaseId,
		const FString& SourceEventId,
		ECountyJusticeEvidenceKind Kind,
		const FString& Description,
		const FString& CollectingOfficerId,
		const FString& SubjectActorId,
		float BaseReliability = 0.72f,
		int32 LinkedWarrantId = 0);

	UFUNCTION(BlueprintCallable, Category = "Justice|Evidence")
	bool SealEvidence(int32 EvidenceId, const FString& ActorId, const FString& LockerTag);

	UFUNCTION(BlueprintCallable, Category = "Justice|Evidence")
	bool TransferEvidenceCustody(int32 EvidenceId, const FString& FromActorId, const FString& ToActorId, const FString& LocationTag);

	UFUNCTION(BlueprintCallable, Category = "Justice|Evidence")
	bool SubmitEvidenceToLab(int32 EvidenceId, const FString& LabTechId);

	UFUNCTION(BlueprintCallable, Category = "Justice|Evidence")
	bool CompleteEvidenceLabTest(int32 EvidenceId, const FString& LabTechId, bool bInculpatory, float LabConfidence, const FString& Findings);

	UFUNCTION(BlueprintCallable, Category = "Justice|Evidence")
	bool RuleEvidenceAdmissibility(int32 EvidenceId, const FString& JudgeId, FString& OutReason);

	UFUNCTION(BlueprintCallable, Category = "Justice|Evidence")
	bool ReportEvidenceTamperingSimulation(int32 EvidenceId, const FString& CorruptedPayloadTag);

	UFUNCTION(BlueprintPure, Category = "Justice|Evidence")
	bool VerifyEvidenceIntegrity(int32 EvidenceId) const;

	UFUNCTION(BlueprintPure, Category = "Justice|Evidence")
	bool GetEvidence(int32 EvidenceId, FCountyJusticeEvidenceItem& OutItem) const;

	UFUNCTION(BlueprintPure, Category = "Justice|Evidence")
	TArray<FCountyJusticeEvidenceItem> GetEvidenceForCase(int32 CaseId) const;

	// ---- Warrants ----

	UFUNCTION(BlueprintCallable, Category = "Justice|Warrants")
	int32 RequestWarrant(
		int32 CaseId,
		ECountyWarrantType WarrantType,
		const FString& TargetActorId,
		const FString& TargetLocationTag,
		const FString& RequestingOfficerId,
		const FString& AffidavitSummary,
		const TArray<int32>& SupportingEvidenceIds,
		bool bUrgentThreat = false);

	UFUNCTION(BlueprintCallable, Category = "Justice|Warrants")
	bool ReviewAndIssueWarrant(
		int32 WarrantId,
		const FString& JudgeId,
		const TArray<FString>& JudgeConflictActorIds,
		int64 ValiditySeconds,
		FString& OutDecisionReason);

	UFUNCTION(BlueprintCallable, Category = "Justice|Warrants")
	bool ExecuteWarrant(int32 WarrantId, const FString& ExecutingOfficerId);

	UFUNCTION(BlueprintCallable, Category = "Justice|Warrants")
	bool QuashWarrant(int32 WarrantId, const FString& JudgeId, const FString& Reason);

	UFUNCTION(BlueprintCallable, Category = "Justice|Warrants")
	int32 ExpireOverdueWarrants();

	UFUNCTION(BlueprintPure, Category = "Justice|Warrants")
	bool GetWarrant(int32 WarrantId, FCountyWarrantRecord& OutWarrant) const;

	UFUNCTION(BlueprintPure, Category = "Justice|Warrants")
	TArray<FCountyWarrantRecord> GetActiveWarrantsForActor(const FString& ActorId) const;

	// ---- Bail / Bond ----

	UFUNCTION(BlueprintCallable, Category = "Justice|Bail")
	bool SetBailSchedule(int32 CaseId, float CommunityTiesScore, bool bViolentHistory, FCountyCourtBailRecord& OutBail);

	UFUNCTION(BlueprintCallable, Category = "Justice|Bail")
	bool PostBail(int32 CaseId, const FString& PayerActorId, ECountyCourtBailType PaymentType, int64 AmountCents);

	UFUNCTION(BlueprintCallable, Category = "Justice|Bail")
	bool ForfeitBailAndIssueBenchWarrant(int32 CaseId, const FString& JudgeId, int32& OutBenchWarrantId);

	UFUNCTION(BlueprintCallable, Category = "Justice|Bail")
	int64 ExonerateAndRefundBail(int32 CaseId);

	// ---- Plea Bargains ----

	UFUNCTION(BlueprintCallable, Category = "Justice|Plea")
	bool GeneratePleaOffer(int32 CaseId, float DocketCongestion01, FCountyCourtPleaOffer& OutOffer);

	UFUNCTION(BlueprintCallable, Category = "Justice|Plea")
	bool RespondToPleaOffer(int32 CaseId, bool bAccept, int64 CounterFineCents, int32 CounterJailDays, const FString& JudgeId);

	// ---- Jury Trial, Sentencing, Appeals, Expungement ----

	UFUNCTION(BlueprintCallable, Category = "Justice|Trial")
	bool RunJuryTrialAndDeliberation(
		int32 CaseId,
		int64 TrialSeed,
		float DefenseAdvocacyQuality,
		float ProsecutionAdvocacyQuality,
		FCountyCourtJuryDeliberationResult& OutResult);

	UFUNCTION(BlueprintCallable, Category = "Justice|Sentencing")
	bool ImposeSentence(
		int32 CaseId,
		const FString& JudgeId,
		float AggravatingScore,
		float MitigatingScore,
		FCountyCourtSentence& OutSentence);

	UFUNCTION(BlueprintCallable, Category = "Justice|Appeals")
	bool FileAppeal(int32 CaseId, ECountyCourtAppealGround Ground, const FString& Summary);

	UFUNCTION(BlueprintCallable, Category = "Justice|Appeals")
	bool ResolveAppeal(int32 CaseId, const FString& AppellateJudgeId, bool bPanelOverturn, bool bModifySentence, float SentenceReductionFactor, const FString& Opinion);

	UFUNCTION(BlueprintCallable, Category = "Justice|Expungement")
	bool RequestExpungement(int32 CaseId, int32 DaysSinceSentenceCompleted, bool bRestitutionPaid, int32 SubsequentConvictions, FString& OutResultReason);

	// ---- County Government & Elections ----

	UFUNCTION(BlueprintPure, Category = "Elections|Districts")
	TArray<FCountyElectionDistrictProfile> GetDistrictProfiles() const;

	UFUNCTION(BlueprintPure, Category = "Elections|Government")
	bool GetOfficeHolder(ECountyElectionOffice Office, FCountyElectionOfficeHolder& OutHolder) const;

	UFUNCTION(BlueprintPure, Category = "Elections|Government")
	TArray<FCountyElectionOfficeHolder> GetAllOfficeHolders() const;

	UFUNCTION(BlueprintCallable, Category = "Elections|Government")
	bool UpdateOfficeApproval(ECountyElectionOffice Office, float Delta, const FString& Reason);

	UFUNCTION(BlueprintCallable, Category = "Elections|Contests")
	int32 ScheduleElection(
		ECountyElectionOffice Office,
		ECountyElectionTallyMode TallyMode,
		int64 NominationCloseSeconds,
		int64 VotingOpenSeconds,
		int64 VotingCloseSeconds,
		int64 Seed,
		bool bSpecialElection = false);

	UFUNCTION(BlueprintCallable, Category = "Elections|Candidates")
	int32 FileCandidate(
		int32 ElectionId,
		const FString& ActorId,
		const FString& DisplayName,
		const FString& PartyOrSlate,
		ECountyElectionDistrict HomeDistrict,
		int32 ResidencyHours,
		bool bHasDisqualifyingFelony,
		int64 FilingFeeCents,
		const TMap<ECountyElectionPolicyAxis, float>& Platform,
		const FString& Slogan,
		FString& OutRejectionReason);

	UFUNCTION(BlueprintCallable, Category = "Elections|Campaign")
	bool RecordCampaignDonation(int32 CandidateId, const FString& DonorId, int64 AmountCents);

	UFUNCTION(BlueprintCallable, Category = "Elections|Campaign")
	bool HostCampaignRally(int32 CandidateId, ECountyElectionDistrict District, int64 CostCents, float SpeechQuality01);

	UFUNCTION(BlueprintCallable, Category = "Elections|Campaign")
	bool RunCandidateDebate(int32 ElectionId, int64 DebateSeed, int32& OutWinnerCandidateId);

	UFUNCTION(BlueprintCallable, Category = "Elections|Voting")
	bool OpenElectionVoting(int32 ElectionId);

	UFUNCTION(BlueprintCallable, Category = "Elections|Voting")
	bool CastBallot(int32 ElectionId, const FString& VoterId, ECountyElectionDistrict District, const TArray<int32>& RankedCandidateIds);

	UFUNCTION(BlueprintCallable, Category = "Elections|Voting")
	int32 SimulateDistrictVotes(int32 ElectionId, float EconomicHealth01);

	UFUNCTION(BlueprintCallable, Category = "Elections|Voting")
	bool CertifyOrAdvanceElection(int32 ElectionId, FCountyElectionTallyResult& OutResult);

	UFUNCTION(BlueprintCallable, Category = "Elections|Voting")
	bool ResolveRunoffElection(int32 ElectionId, float EconomicHealth01, FCountyElectionTallyResult& OutResult);

	UFUNCTION(BlueprintPure, Category = "Elections|Contests")
	bool GetElection(int32 ElectionId, FCountyElectionContest& OutContest) const;

	UFUNCTION(BlueprintPure, Category = "Elections|Candidates")
	bool GetCandidate(int32 CandidateId, FCountyElectionCandidate& OutCandidate) const;

	// ---- Legislation & Ordinances ----

	UFUNCTION(BlueprintCallable, Category = "Elections|Legislation")
	int32 DraftOrdinanceBill(
		const FString& Title,
		const FString& Summary,
		ECountyOrdinanceType OrdinanceType,
		const FString& SponsorActorId,
		int64 ProposedValue,
		bool bRetroactiveAttempt = false,
		bool bTargetsSpecificIndividual = false);

	UFUNCTION(BlueprintCallable, Category = "Elections|Legislation")
	bool ValidateOrdinanceBill(int32 BillId, FString& OutValidationMessage);

	UFUNCTION(BlueprintCallable, Category = "Elections|Legislation")
	bool AdvanceBillToPublicComment(int32 BillId);

	UFUNCTION(BlueprintCallable, Category = "Elections|Legislation")
	bool RecordPublicComment(int32 BillId, const FString& CitizenId, const FString& CommentText);

	UFUNCTION(BlueprintCallable, Category = "Elections|Legislation")
	bool OpenBillForCouncilVote(int32 BillId);

	UFUNCTION(BlueprintCallable, Category = "Elections|Legislation")
	bool CastCouncilVote(int32 BillId, ECountyElectionOffice CouncilSeat, bool bAye);

	UFUNCTION(BlueprintCallable, Category = "Elections|Legislation")
	bool FinalizeCouncilVote(int32 BillId);

	UFUNCTION(BlueprintCallable, Category = "Elections|Legislation")
	bool ExecutiveSignOrVetoBill(int32 BillId, bool bSignApprove, const FString& Message);

	UFUNCTION(BlueprintCallable, Category = "Elections|Legislation")
	bool AttemptCouncilVetoOverride(int32 BillId, const TMap<ECountyElectionOffice, bool>& OverrideVotes);

	UFUNCTION(BlueprintCallable, Category = "Elections|Legislation")
	bool PublishAndEnactBill(int32 BillId);

	UFUNCTION(BlueprintPure, Category = "Elections|Legislation")
	bool GetOrdinanceBill(int32 BillId, FCountyOrdinanceBill& OutBill) const;

	// ---- Petitions, Recall & Impeachment ----

	UFUNCTION(BlueprintCallable, Category = "Elections|Petitions")
	int32 SubmitPetition(
		ECountyElectionPetitionType Type,
		ECountyElectionOffice TargetOffice,
		const FString& Title,
		const FString& Grounds,
		const FString& SponsorActorId,
		int32 EligibleHumanResidentCount,
		int64 DurationSeconds = 604800);

	UFUNCTION(BlueprintCallable, Category = "Elections|Petitions")
	bool SignPetition(int32 PetitionId, const FString& SignerId);

	UFUNCTION(BlueprintCallable, Category = "Elections|Petitions")
	bool ResolveImpeachmentOrRecall(int32 PetitionId, int32 CouncilConvictionVotes, bool bSpecialRecallSucceeded, int32& OutSpecialElectionId);

	UFUNCTION(BlueprintPure, Category = "Elections|Petitions")
	bool GetPetition(int32 PetitionId, FCountyElectionPetition& OutPetition) const;

	// ---- Audit Log ----

	UFUNCTION(BlueprintPure, Category = "Justice|Audit")
	TArray<FCountyJusticeAuditEntry> GetAuditLog() const { return AuditLog; }

	// ---- Pure Deterministic Static Helpers (Testable Headless) ----

	static int64 ComputeEvidenceDigest(
		const FString& SourceEventId,
		ECountyJusticeEvidenceKind Kind,
		const FString& Description,
		const FString& SubjectActorId,
		int64 CollectedAtSeconds);

	static float ComputeProbableCauseScore(
		const TArray<FCountyJusticeEvidenceItem>& SupportingEvidence,
		int32 WitnessCount,
		bool bUrgentThreat,
		bool bPriorViolations);

	static bool CheckConflictOfInterest(
		const FString& JudgeId,
		const FString& InvestigatingOfficerId,
		const FString& DefendantId,
		const FString& VictimId,
		const TArray<FString>& ExtraConflictIds);

	static FCountyCourtBailRecord ComputeBailSchedule(
		const FCountyCourtChargeDefinition& Charge,
		int32 PriorConvictions,
		float CommunityTiesScore,
		bool bViolentHistory);

	static float ComputeEvidenceStrength(const TArray<FCountyJusticeEvidenceItem>& EvidenceItems);

	static FCountyCourtPleaOffer BuildPleaOffer(
		const FCountyCourtChargeDefinition& Charge,
		const FString& ReducedChargeCode,
		const FCountyCourtChargeDefinition& ReducedCharge,
		float EvidenceStrength01,
		int32 PriorConvictions,
		float DocketCongestion01,
		int64 ExpiresAtSeconds);

	static TArray<FCountyCourtJuror> GenerateJuryPool(int32 JurySize, int64 Seed);

	static FCountyCourtJuryDeliberationResult SimulateJuryDeliberation(
		const TArray<FCountyCourtJuror>& Pool,
		ECountyCourtChargeTier Tier,
		float AdmissibleEvidenceStrength01,
		float DefenseAdvocacy01,
		float ProsecutionAdvocacy01,
		int32 MaxRounds = 6);

	static FCountyCourtSentence ComputeSentenceWithinBand(
		const FCountyCourtChargeDefinition& Charge,
		int32 PriorConvictions,
		int32 PretrialDetentionDays,
		int64 ClaimedDamagesCents,
		float AggravatingScore,
		float MitigatingScore,
		int32 LawVersion,
		int64 ImposedAtSeconds,
		const FString& JudgeActorId);

	static int32 ComputePetitionThreshold(int32 EligibleResidentCount);

	static int64 EstimateOrdinanceMonthlyFiscalDeltaCents(
		ECountyOrdinanceType OrdinanceType,
		int64 PreviousValue,
		int64 ProposedValue);

	static bool ValidateOrdinanceBounds(
		ECountyOrdinanceType OrdinanceType,
		int64 ProposedValue,
		bool bRetroactiveAttempt,
		bool bTargetsSpecificIndividual,
		FString& OutReason);

	static FCountyElectionTallyResult TallyPlurality(
		const TArray<int32>& CandidateIds,
		const TArray<FCountyElectionBallot>& Ballots,
		int64 TieBreakSeed,
		bool bRequireMajorityForWinner);

	static FCountyElectionTallyResult TallyRankedChoiceIRV(
		const TArray<int32>& CandidateIds,
		const TArray<FCountyElectionBallot>& Ballots,
		int64 TieBreakSeed);

	static float EvaluateCandidateDistrictAffinity(
		const FCountyElectionCandidate& Candidate,
		const FCountyElectionDistrictProfile& District,
		float EconomicHealth01);

	static TArray<FCountyElectionDistrictProfile> BuildDefaultDistrictProfiles();

	static int32 ComputeNewApprovalBasisDelta(float Delta);

private:
	void SeedDefaultChargeCatalog();
	void SeedDefaultGovernment();
	void RecordAudit(const FString& ActorId, const FString& Domain, const FString& Action, int32 EntityId, const FString& Detail);
	void SetCaseStatus(FCountyCourtCaseRecord& CaseRef, ECountyCourtCaseStatus NewStatus);
	FString SelectFallbackNPCJudge(const FString& ExcludedJudgeId, const FString& InvestigatorId, const FString& DefendantId, const FString& VictimId) const;
	void DeduplicateAndStoreBallot(FCountyElectionContest& Contest, const FCountyElectionBallot& Ballot);
	void ApplyOrdinanceValueToPolicy(FCountyOrdinancePolicySnapshot& Policy, ECountyOrdinanceType Type, int64 Value);
	int64 GetCurrentOrdinanceValue(const FCountyOrdinancePolicySnapshot& Policy, ECountyOrdinanceType Type) const;
	FString GetReducedChargeCodeForPlea(const FString& OriginalCode) const;
	int64 NextIdSeed(int32& Counter) { return static_cast<int64>(++Counter); }

	int64 SimClockSeconds = 1767225600; // 2026-01-01T00:00:00Z default baseline
	int64 CountyTreasuryCents = 2500000000LL; // $25,000,000.00 initial treasury

	int32 NextCaseId = 1;
	int32 NextEvidenceId = 1;
	int32 NextWarrantId = 1;
	int32 NextElectionId = 1;
	int32 NextCandidateId = 1;
	int32 NextBillId = 1;
	int32 NextPetitionId = 1;
	int32 NextAuditId = 1;

	FCountyOrdinancePolicySnapshot ActivePolicy;
	TMap<int32, FCountyOrdinancePolicySnapshot> PolicyHistory;

	TMap<FString, FCountyCourtChargeDefinition> ChargeCatalog;
	TMap<int32, FCountyCourtCaseRecord> Cases;
	TMap<int32, FCountyJusticeEvidenceItem> EvidenceStore;
	TMap<int32, FCountyWarrantRecord> Warrants;

	TArray<FCountyElectionDistrictProfile> DistrictProfiles;
	TMap<ECountyElectionOffice, FCountyElectionOfficeHolder> OfficeHolders;
	TMap<int32, FCountyElectionContest> Elections;
	TMap<int32, FCountyElectionCandidate> Candidates;
	TMap<int32, FCountyOrdinanceBill> OrdinanceBills;
	TMap<int32, FCountyElectionPetition> Petitions;

	TArray<FCountyJusticeAuditEntry> AuditLog;
};
