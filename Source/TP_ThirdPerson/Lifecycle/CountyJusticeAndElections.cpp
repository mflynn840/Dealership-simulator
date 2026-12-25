// Copyright Epic Games, Inc. All Rights Reserved.

#include "Lifecycle/CountyJusticeAndElections.h"

#include "Containers/StringConv.h"
#include "Math/RandomStream.h"
#include "Math/UnrealMathUtility.h"

namespace
{
	constexpr int64 KCountySecondsPerHour = 3600;
	constexpr int64 KCountySecondsPerDay = 86400;
	constexpr int64 KCountyDefaultTermSeconds = 28 * KCountySecondsPerDay;
	constexpr int64 KCountyMinFilingFeeCents = 25000; // $250.00
	constexpr int32 KCountyMinResidencyHours = 72;
	constexpr int64 KCountyCourtCostsInfractionCents = 3500;
	constexpr int64 KCountyCourtCostsMisdemeanorCents = 12500;
	constexpr int64 KCountyCourtCostsFelonyCents = 35000;
	constexpr int64 KCountyCourtCostsCapitalCents = 75000;
	constexpr int64 KCountyMaxCampaignDonationCents = 5000000; // $50,000.00

	int64 MixFnv1aByte(int64 Hash, uint8 Byte)
	{
		constexpr uint64 FnvPrime = 1099511628211ULL;
		uint64 UHash = static_cast<uint64>(Hash);
		UHash ^= static_cast<uint64>(Byte);
		UHash *= FnvPrime;
		// Mask sign bit so digest stays non-negative in Blueprint-visible int64.
		return static_cast<int64>(UHash & 0x7FFFFFFFFFFFFFFFULL);
	}

	int64 HashStringBytes(int64 Hash, const FString& Text)
	{
		FTCHARToUTF8 Utf8(*Text);
		const char* Data = Utf8.Get();
		const int32 Len = Utf8.Length();
		for (int32 Idx = 0; Idx < Len; ++Idx)
		{
			Hash = MixFnv1aByte(Hash, static_cast<uint8>(Data[Idx]));
		}
		Hash = MixFnv1aByte(Hash, 0xFF);
		return Hash;
	}

	int64 HashInt64Bytes(int64 Hash, int64 Value)
	{
		const uint64 UVal = static_cast<uint64>(Value);
		for (int32 Shift = 0; Shift < 64; Shift += 8)
		{
			Hash = MixFnv1aByte(Hash, static_cast<uint8>((UVal >> Shift) & 0xFF));
		}
		return Hash;
	}

	int64 ComputeCourtCostsCents(ECountyCourtChargeTier Tier)
	{
		switch (Tier)
		{
		case ECountyCourtChargeTier::Infraction:    return KCountyCourtCostsInfractionCents;
		case ECountyCourtChargeTier::Misdemeanor:   return KCountyCourtCostsMisdemeanorCents;
		case ECountyCourtChargeTier::Felony:        return KCountyCourtCostsFelonyCents;
		case ECountyCourtChargeTier::CapitalFelony: return KCountyCourtCostsCapitalCents;
		default:                                    return KCountyCourtCostsMisdemeanorCents;
		}
	}

	int32 GetRequiredJurySize(ECountyCourtChargeTier Tier)
	{
		switch (Tier)
		{
		case ECountyCourtChargeTier::CapitalFelony:
		case ECountyCourtChargeTier::Felony:
			return 12;
		case ECountyCourtChargeTier::Misdemeanor:
		case ECountyCourtChargeTier::Infraction:
		default:
			return 6;
		}
	}

	int64 GetPretrialDeadlineSeconds(ECountyCourtChargeTier Tier)
	{
		switch (Tier)
		{
		case ECountyCourtChargeTier::Infraction:    return 3 * KCountySecondsPerDay;
		case ECountyCourtChargeTier::Misdemeanor:   return 7 * KCountySecondsPerDay;
		case ECountyCourtChargeTier::Felony:        return 14 * KCountySecondsPerDay;
		case ECountyCourtChargeTier::CapitalFelony: return 21 * KCountySecondsPerDay;
		default:                                    return 7 * KCountySecondsPerDay;
		}
	}

	bool IsCouncilSeat(ECountyElectionOffice Office)
	{
		return Office == ECountyElectionOffice::CouncilDistrict1
			|| Office == ECountyElectionOffice::CouncilDistrict2
			|| Office == ECountyElectionOffice::CouncilDistrict3;
	}

	FString GetOfficeDefaultNPCName(ECountyElectionOffice Office)
	{
		switch (Office)
		{
		case ECountyElectionOffice::Mayor:            return TEXT("Mayor Evelyn Mercer");
		case ECountyElectionOffice::Sheriff:          return TEXT("Sheriff Marcus Boone");
		case ECountyElectionOffice::DistrictAttorney: return TEXT("DA Helen Vance");
		case ECountyElectionOffice::CountyJudge:      return TEXT("Hon. Arthur Halvorsen");
		case ECountyElectionOffice::CouncilDistrict1: return TEXT("Councilor Priya Nair");
		case ECountyElectionOffice::CouncilDistrict2: return TEXT("Councilor Dale Holloway");
		case ECountyElectionOffice::CouncilDistrict3: return TEXT("Councilor Carmen Delgado");
		default:                                      return TEXT("Interim County Official");
		}
	}

	FString GetDistrictDisplayName(ECountyElectionDistrict District)
	{
		switch (District)
		{
		case ECountyElectionDistrict::HarborView:     return TEXT("Harbor View");
		case ECountyElectionDistrict::OldTown:        return TEXT("Old Town");
		case ECountyElectionDistrict::IndustrialBelt: return TEXT("Industrial Belt");
		case ECountyElectionDistrict::PineRidge:      return TEXT("Pine Ridge");
		case ECountyElectionDistrict::Meadowbrook:    return TEXT("Meadowbrook");
		case ECountyElectionDistrict::HeartlandMall:  return TEXT("Heartland Mall");
		case ECountyElectionDistrict::WestFarmlands:  return TEXT("West Farmlands");
		case ECountyElectionDistrict::CivicCenter:    return TEXT("Civic Center");
		default:                                      return TEXT("County District");
		}
	}

	FString GetJurorNameForIndex(int32 Index, FRandomStream& Rng)
	{
		static const TCHAR* FirstNames[] = {
			TEXT("Alice"), TEXT("Ben"), TEXT("Clara"), TEXT("Devon"),
			TEXT("Elena"), TEXT("Frank"), TEXT("Grace"), TEXT("Hector"),
			TEXT("Iris"), TEXT("Jonas"), TEXT("Kira"), TEXT("Liam"),
			TEXT("Maya"), TEXT("Nolan"), TEXT("Olive"), TEXT("Peter")
		};
		static const TCHAR* LastNames[] = {
			TEXT("Alvarez"), TEXT("Bennett"), TEXT("Carter"), TEXT("Diaz"),
			TEXT("Evans"), TEXT("Foster"), TEXT("Gomez"), TEXT("Harper"),
			TEXT("Ibarra"), TEXT("Jenkins"), TEXT("Kim"), TEXT("Lawson"),
			TEXT("Mitchell"), TEXT("Nguyen"), TEXT("Okafor"), TEXT("Patel")
		};
		const int32 FIdx = Rng.RandRange(0, 15);
		const int32 LIdx = Rng.RandRange(0, 15);
		return FString::Printf(TEXT("%s %s (#%d)"), FirstNames[FIdx], LastNames[LIdx], Index + 1);
	}

	int32 PickDeterministicTieWinner(const TArray<int32>& TiedIds, int64 Seed)
	{
		if (TiedIds.Num() == 0)
		{
			return 0;
		}
		TArray<int32> Sorted = TiedIds;
		Sorted.Sort();
		FRandomStream Rng(static_cast<int32>(Seed ^ 0x5A3C9E17));
		const int32 ChosenIdx = Rng.RandRange(0, Sorted.Num() - 1);
		return Sorted[ChosenIdx];
	}

	bool DoesBallotContainCandidate(const FCountyElectionBallot& Ballot, int32 CandidateId)
	{
		return Ballot.RankedCandidateIds.Contains(CandidateId);
	}

	int32 GetTopActivePreference(const FCountyElectionBallot& Ballot, const TSet<int32>& ActiveCandidates)
	{
		for (int32 CandId : Ballot.RankedCandidateIds)
		{
			if (ActiveCandidates.Contains(CandId))
			{
				return CandId;
			}
		}
		return 0;
	}
} // namespace

// ============================================================================
// Subsystem Lifecycle
// ============================================================================

void UCountyJusticeAndElectionsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ResetToDefaultCountyState();
}

void UCountyJusticeAndElectionsSubsystem::Deinitialize()
{
	Cases.Empty();
	EvidenceStore.Empty();
	Warrants.Empty();
	Elections.Empty();
	Candidates.Empty();
	OrdinanceBills.Empty();
	Petitions.Empty();
	AuditLog.Empty();
	Super::Deinitialize();
}

void UCountyJusticeAndElectionsSubsystem::SetSimulationClockSeconds(int64 NewUnixSeconds)
{
	if (NewUnixSeconds > 0)
	{
		SimClockSeconds = NewUnixSeconds;
	}
}

void UCountyJusticeAndElectionsSubsystem::ResetToDefaultCountyState()
{
	SimClockSeconds = 1767225600;
	CountyTreasuryCents = 2500000000LL; // $25,000,000.00

	NextCaseId = 1;
	NextEvidenceId = 1;
	NextWarrantId = 1;
	NextElectionId = 1;
	NextCandidateId = 1;
	NextBillId = 1;
	NextPetitionId = 1;
	NextAuditId = 1;

	ActivePolicy = FCountyOrdinancePolicySnapshot();
	PolicyHistory.Empty();
	PolicyHistory.Add(ActivePolicy.LawVersion, ActivePolicy);

	Cases.Empty();
	EvidenceStore.Empty();
	Warrants.Empty();
	Elections.Empty();
	Candidates.Empty();
	OrdinanceBills.Empty();
	Petitions.Empty();
	AuditLog.Empty();

	SeedDefaultChargeCatalog();
	DistrictProfiles = BuildDefaultDistrictProfiles();
	SeedDefaultGovernment();

	RecordAudit(TEXT("SYSTEM"), TEXT("Core"), TEXT("ResetToDefaultCountyState"), 0, TEXT("Initialized Enterprise County justice & election subsystem"));
}

void UCountyJusticeAndElectionsSubsystem::AdjustCountyTreasuryCents(int64 DeltaCents, const FString& Reason)
{
	CountyTreasuryCents += DeltaCents;
	RecordAudit(TEXT("TREASURY"), TEXT("Finance"), TEXT("AdjustTreasury"), 0,
		FString::Printf(TEXT("Delta=%lld cents NewBalance=%lld cents Reason=%s"), DeltaCents, CountyTreasuryCents, *Reason));
}

bool UCountyJusticeAndElectionsSubsystem::GetPolicySnapshotForVersion(int32 LawVersion, FCountyOrdinancePolicySnapshot& OutSnapshot) const
{
	if (const FCountyOrdinancePolicySnapshot* Found = PolicyHistory.Find(LawVersion))
	{
		OutSnapshot = *Found;
		return true;
	}
	return false;
}

void UCountyJusticeAndElectionsSubsystem::SeedDefaultChargeCatalog()
{
	ChargeCatalog.Empty();

	auto AddCharge = [this](
		const TCHAR* Code,
		const TCHAR* Title,
		ECountyCourtChargeTier Tier,
		int64 MinFineCents,
		int64 MaxFineCents,
		int32 MinJailDays,
		int32 MaxJailDays,
		int32 MinProbDays,
		int32 MaxProbDays,
		int32 MinSvcHours,
		int32 MaxSvcHours,
		int64 BaseBailCents,
		bool bExpungeable,
		int32 ExpungeWaitDays,
		int32 StatuteDays)
	{
		FCountyCourtChargeDefinition Def;
		Def.ChargeCode = Code;
		Def.Title = Title;
		Def.Tier = Tier;
		Def.MinFineCents = MinFineCents;
		Def.MaxFineCents = MaxFineCents;
		Def.MinJailDays = MinJailDays;
		Def.MaxJailDays = MaxJailDays;
		Def.MinProbationDays = MinProbDays;
		Def.MaxProbationDays = MaxProbDays;
		Def.MinCommunityServiceHours = MinSvcHours;
		Def.MaxCommunityServiceHours = MaxSvcHours;
		Def.BaseBailCents = BaseBailCents;
		Def.bBailEligible = (Tier != ECountyCourtChargeTier::CapitalFelony) && (BaseBailCents > 0);
		Def.bExpungementEligible = bExpungeable;
		Def.ExpungementWaitDays = ExpungeWaitDays;
		Def.StatuteOfLimitationsDays = StatuteDays;
		Def.EnactedLawVersion = 1;
		ChargeCatalog.Add(Def.ChargeCode, Def);
	};

	// Infractions
	AddCharge(TEXT("INF-SPEED"),   TEXT("Excessive Speed"),           ECountyCourtChargeTier::Infraction,    5000,   45000,    0,    0,    0,   30,    0,   10,       0, true,   60,  180);
	AddCharge(TEXT("INF-PARK"),    TEXT("Unlawful Parking"),          ECountyCourtChargeTier::Infraction,    2500,   15000,    0,    0,    0,    0,    0,    4,       0, true,   30,   90);
	AddCharge(TEXT("INF-PERMIT"),  TEXT("Expired Business Permit"),   ECountyCourtChargeTier::Infraction,   15000,  100000,    0,    0,    0,   60,    0,   20,       0, true,   90,  365);
	AddCharge(TEXT("INF-CURFEW"),  TEXT("County Curfew Violation"),   ECountyCourtChargeTier::Infraction,    7500,   35000,    0,    0,    0,   30,    0,   12,       0, true,   60,  180);

	// Misdemeanors
	AddCharge(TEXT("MIS-RECKLESS"), TEXT("Reckless Driving"),         ECountyCourtChargeTier::Misdemeanor,  35000,  200000,    0,   14,   30,  180,   10,   60,   50000, true,  180,  365);
	AddCharge(TEXT("MIS-TRESPASS"), TEXT("Criminal Trespass"),        ECountyCourtChargeTier::Misdemeanor,  25000,  150000,    0,   10,   30,  120,    8,   40,   40000, true,  180,  365);
	AddCharge(TEXT("MIS-PETTY"),    TEXT("Petty Larceny"),            ECountyCourtChargeTier::Misdemeanor,  30000,  250000,    0,   21,   60,  180,   16,   80,   75000, true,  240,  730);
	AddCharge(TEXT("MIS-CONTEMPT"), TEXT("Contempt of Court"),        ECountyCourtChargeTier::Misdemeanor,  25000,  150000,    1,   14,    0,   90,    8,   40,   60000, true,  180,  365);
	AddCharge(TEXT("MIS-ASSAULT"),  TEXT("Simple Assault"),           ECountyCourtChargeTier::Misdemeanor,  50000,  300000,    1,   30,   60,  240,   20,  100,  150000, true,  365,  730);
	AddCharge(TEXT("MIS-CONTRA"),   TEXT("Contraband Possession"),    ECountyCourtChargeTier::Misdemeanor,  40000,  220000,    1,   20,   60,  180,   16,   80,  100000, true,  270,  730);

	// Felonies
	AddCharge(TEXT("FEL-GRAND"),    TEXT("Grand Larceny"),            ECountyCourtChargeTier::Felony,      200000, 1500000,   30,  365,  180,  730,   60,  240, 1000000, true,  730, 1825);
	AddCharge(TEXT("FEL-FRAUD"),    TEXT("Commercial Fraud"),         ECountyCourtChargeTier::Felony,      350000, 2500000,   45,  540,  240, 1095,   80,  300, 1500000, true,  730, 1825);
	AddCharge(TEXT("FEL-TAX"),      TEXT("Tax Evasion"),              ECountyCourtChargeTier::Felony,      500000, 4000000,   60,  730,  365, 1095,  100,  320, 2000000, true,  900, 2555);
	AddCharge(TEXT("FEL-EMBEZZLE"), TEXT("Embezzlement"),             ECountyCourtChargeTier::Felony,      400000, 3000000,   60,  730,  365, 1095,   80,  320, 2000000, true,  900, 2555);
	AddCharge(TEXT("FEL-AGGASSAULT"), TEXT("Aggravated Assault"),     ECountyCourtChargeTier::Felony,      300000, 2000000,   90,  900,  365, 1095,  100,  320, 2500000, true, 1095, 2555);
	AddCharge(TEXT("FEL-ROBBERY"),  TEXT("Armed Robbery"),            ECountyCourtChargeTier::Felony,      500000, 3500000,  180, 1460,  365, 1460,  120,  400, 5000000, true, 1460, 3650);
	AddCharge(TEXT("FEL-PERJURY"),  TEXT("Perjury Under Oath"),       ECountyCourtChargeTier::Felony,      250000, 1500000,   30,  365,  180,  730,   60,  200, 1000000, true,  730, 1825);
	AddCharge(TEXT("FEL-ESCAPE"),   TEXT("Unlawful Escape Custody"),  ECountyCourtChargeTier::Felony,      200000, 1200000,   60,  540,  180,  730,   40,  160, 3000000, false, 1460, 3650);

	// Capital Felonies (matches LAW-10 / LAW-11 serious unlawful killing policy)
	AddCharge(TEXT("CAP-HOMICIDE"), TEXT("Unlawful Killing"),         ECountyCourtChargeTier::CapitalFelony, 1000000, 10000000, 365, 3650, 730, 1825, 0, 500, 25000000, false, 0, 36500);
}

void UCountyJusticeAndElectionsSubsystem::SeedDefaultGovernment()
{
	OfficeHolders.Empty();
	const ECountyElectionOffice AllOffices[] = {
		ECountyElectionOffice::Mayor,
		ECountyElectionOffice::Sheriff,
		ECountyElectionOffice::DistrictAttorney,
		ECountyElectionOffice::CountyJudge,
		ECountyElectionOffice::CouncilDistrict1,
		ECountyElectionOffice::CouncilDistrict2,
		ECountyElectionOffice::CouncilDistrict3
	};

	for (ECountyElectionOffice Office : AllOffices)
	{
		FCountyElectionOfficeHolder Holder;
		Holder.Office = Office;
		Holder.ActorId = FString::Printf(TEXT("NPC_OFFICIAL_%d"), static_cast<int32>(Office));
		Holder.DisplayName = GetOfficeDefaultNPCName(Office);
		Holder.bIsNPC = true;
		Holder.bInterimAppointment = false;
		Holder.ApprovalRating = (Office == ECountyElectionOffice::CountyJudge) ? 0.62f : 0.56f;
		Holder.TermStartSeconds = SimClockSeconds;
		Holder.TermEndSeconds = SimClockSeconds + KCountyDefaultTermSeconds;
		Holder.SalaryPerDayCents = (Office == ECountyElectionOffice::Mayor || Office == ECountyElectionOffice::CountyJudge) ? 12000 : 8000;
		OfficeHolders.Add(Office, Holder);
	}
}

void UCountyJusticeAndElectionsSubsystem::RecordAudit(const FString& ActorId, const FString& Domain, const FString& Action, int32 EntityId, const FString& Detail)
{
	FCountyJusticeAuditEntry Entry;
	Entry.AuditId = NextAuditId++;
	Entry.TimestampSeconds = SimClockSeconds;
	Entry.ActorId = ActorId;
	Entry.Domain = Domain;
	Entry.Action = Action;
	Entry.EntityId = EntityId;
	Entry.Detail = Detail;
	AuditLog.Add(Entry);
}

void UCountyJusticeAndElectionsSubsystem::SetCaseStatus(FCountyCourtCaseRecord& CaseRef, ECountyCourtCaseStatus NewStatus)
{
	if (CaseRef.Status != NewStatus)
	{
		CaseRef.Status = NewStatus;
		++CaseRef.Revision;
		OnCaseStatusChanged.Broadcast(CaseRef.CaseId, NewStatus);
	}
}

FString UCountyJusticeAndElectionsSubsystem::SelectFallbackNPCJudge(
	const FString& ExcludedJudgeId,
	const FString& InvestigatorId,
	const FString& DefendantId,
	const FString& VictimId) const
{
	static const TCHAR* Roster[] = {
		TEXT("NPC_JUDGE_HALVORSEN"),
		TEXT("NPC_JUDGE_OKONKWO"),
		TEXT("NPC_JUDGE_SATO"),
		TEXT("NPC_JUDGE_BISHOP")
	};
	for (const TCHAR* Candidate : Roster)
	{
		const FString Id(Candidate);
		if (Id != ExcludedJudgeId && Id != InvestigatorId && Id != DefendantId && Id != VictimId)
		{
			return Id;
		}
	}
	return TEXT("NPC_JUDGE_RESERVE");
}

// ============================================================================
// Charge Catalog
// ============================================================================

bool UCountyJusticeAndElectionsSubsystem::GetChargeDefinition(const FString& ChargeCode, FCountyCourtChargeDefinition& OutDef) const
{
	if (const FCountyCourtChargeDefinition* Found = ChargeCatalog.Find(ChargeCode))
	{
		OutDef = *Found;
		return true;
	}
	return false;
}

TArray<FCountyCourtChargeDefinition> UCountyJusticeAndElectionsSubsystem::GetAllChargeDefinitions() const
{
	TArray<FCountyCourtChargeDefinition> Result;
	ChargeCatalog.GenerateValueArray(Result);
	return Result;
}

// ============================================================================
// Courthouse Docket
// ============================================================================

int32 UCountyJusticeAndElectionsSubsystem::OpenCase(
	const FString& IncidentId,
	const FString& DefendantActorId,
	const FString& VictimActorId,
	const FString& InvestigatingOfficerId,
	const FString& ChargeCode,
	int32 PriorConvictions,
	int64 ClaimedDamagesCents)
{
	const FCountyCourtChargeDefinition* ChargeDef = ChargeCatalog.Find(ChargeCode);
	if (!ChargeDef || DefendantActorId.IsEmpty() || IncidentId.IsEmpty())
	{
		return 0;
	}

	FCountyCourtCaseRecord Record;
	Record.CaseId = NextCaseId++;
	Record.CaseNumber = FString::Printf(TEXT("EC-2026-%05d"), Record.CaseId);
	Record.IncidentId = IncidentId;
	Record.DefendantActorId = DefendantActorId;
	Record.VictimActorId = VictimActorId;
	Record.InvestigatingOfficerId = InvestigatingOfficerId;
	Record.ChargeCode = ChargeCode;
	Record.ChargeTier = ChargeDef->Tier;
	Record.Status = ECountyCourtCaseStatus::Open;
	// Bind case strictly to the law version active at incident time (no retroactivity).
	Record.IncidentLawVersion = ActivePolicy.LawVersion;
	Record.PriorConvictions = FMath::Max(0, PriorConvictions);
	Record.ClaimedDamagesCents = FMath::Max<int64>(0, ClaimedDamagesCents);
	Record.OpenedAtSeconds = SimClockSeconds;
	Record.PretrialDeadlineSeconds = SimClockSeconds + GetPretrialDeadlineSeconds(ChargeDef->Tier);
	Record.Revision = 1;

	Cases.Add(Record.CaseId, Record);
	RecordAudit(InvestigatingOfficerId, TEXT("Docket"), TEXT("OpenCase"), Record.CaseId,
		FString::Printf(TEXT("Case=%s Charge=%s LawV=%d Defendant=%s"),
			*Record.CaseNumber, *ChargeCode, Record.IncidentLawVersion, *DefendantActorId));
	OnCaseStatusChanged.Broadcast(Record.CaseId, Record.Status);
	return Record.CaseId;
}

bool UCountyJusticeAndElectionsSubsystem::GetCase(int32 CaseId, FCountyCourtCaseRecord& OutCase) const
{
	if (const FCountyCourtCaseRecord* Found = Cases.Find(CaseId))
	{
		OutCase = *Found;
		return true;
	}
	return false;
}

TArray<FCountyCourtCaseRecord> UCountyJusticeAndElectionsSubsystem::GetAllCases() const
{
	TArray<FCountyCourtCaseRecord> Result;
	Cases.GenerateValueArray(Result);
	return Result;
}

bool UCountyJusticeAndElectionsSubsystem::AssignJudgeAndCounsel(
	int32 CaseId,
	const FString& RequestedJudgeId,
	const FString& ProsecutorId,
	const FString& DefenseCounselId,
	const TArray<FString>& JudgeConflictActorIds,
	FString& OutAssignedJudgeId)
{
	FCountyCourtCaseRecord* CaseRef = Cases.Find(CaseId);
	if (!CaseRef)
	{
		return false;
	}

	const bool bConflict = CheckConflictOfInterest(
		RequestedJudgeId,
		CaseRef->InvestigatingOfficerId,
		CaseRef->DefendantActorId,
		CaseRef->VictimActorId,
		JudgeConflictActorIds);

	if (bConflict || RequestedJudgeId.IsEmpty())
	{
		OutAssignedJudgeId = SelectFallbackNPCJudge(
			RequestedJudgeId,
			CaseRef->InvestigatingOfficerId,
			CaseRef->DefendantActorId,
			CaseRef->VictimActorId);
		CaseRef->bConflictReassigned = true;
		RecordAudit(TEXT("CLERK"), TEXT("Docket"), TEXT("ConflictRecusal"), CaseId,
			FString::Printf(TEXT("Recused=%s ReplacedBy=%s"), *RequestedJudgeId, *OutAssignedJudgeId));
	}
	else
	{
		OutAssignedJudgeId = RequestedJudgeId;
	}

	CaseRef->AssignedJudgeId = OutAssignedJudgeId;
	CaseRef->ProsecutorId = ProsecutorId;
	CaseRef->DefenseCounselId = DefenseCounselId;
	SetCaseStatus(*CaseRef, ECountyCourtCaseStatus::Assigned);
	RecordAudit(OutAssignedJudgeId, TEXT("Docket"), TEXT("AssignJudgeAndCounsel"), CaseId,
		FString::Printf(TEXT("Prosecutor=%s Defense=%s"), *ProsecutorId, *DefenseCounselId));
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::FileFormalCharges(int32 CaseId, const FString& ProsecutorId)
{
	FCountyCourtCaseRecord* CaseRef = Cases.Find(CaseId);
	if (!CaseRef || ProsecutorId.IsEmpty())
	{
		return false;
	}
	if (CaseRef->Status == ECountyCourtCaseStatus::Closed || CaseRef->Status == ECountyCourtCaseStatus::Dismissed)
	{
		return false;
	}

	// Verify at least one non-excluded, non-tampered piece of evidence exists before formal charging.
	int32 ValidEvidenceCount = 0;
	for (int32 EvId : CaseRef->EvidenceIds)
	{
		if (const FCountyJusticeEvidenceItem* Ev = EvidenceStore.Find(EvId))
		{
			if (!Ev->bTampered && Ev->Status != ECountyJusticeEvidenceStatus::Excluded)
			{
				++ValidEvidenceCount;
			}
		}
	}
	if (ValidEvidenceCount == 0)
	{
		RecordAudit(ProsecutorId, TEXT("Docket"), TEXT("ChargeRejectedNoEvidence"), CaseId, TEXT("Cannot file charges without intact evidence"));
		return false;
	}

	CaseRef->ProsecutorId = ProsecutorId;
	SetCaseStatus(*CaseRef, ECountyCourtCaseStatus::Charged);
	RecordAudit(ProsecutorId, TEXT("Docket"), TEXT("FileFormalCharges"), CaseId,
		FString::Printf(TEXT("Charge=%s ValidEvidence=%d"), *CaseRef->ChargeCode, ValidEvidenceCount));
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::DismissCase(int32 CaseId, const FString& ActorId, const FString& Reason)
{
	FCountyCourtCaseRecord* CaseRef = Cases.Find(CaseId);
	if (!CaseRef)
	{
		return false;
	}
	if (CaseRef->Bail.Status == ECountyCourtBailStatus::Posted)
	{
		ExonerateAndRefundBail(CaseId);
	}
	CaseRef->DispositionNotes = Reason;
	CaseRef->ClosedAtSeconds = SimClockSeconds;
	SetCaseStatus(*CaseRef, ECountyCourtCaseStatus::Dismissed);
	RecordAudit(ActorId, TEXT("Docket"), TEXT("DismissCase"), CaseId, Reason);
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::AddPretrialDetentionDays(int32 CaseId, int32 AdditionalDays)
{
	FCountyCourtCaseRecord* CaseRef = Cases.Find(CaseId);
	if (!CaseRef || AdditionalDays <= 0)
	{
		return false;
	}
	CaseRef->PretrialDetentionDays += AdditionalDays;
	++CaseRef->Revision;
	return true;
}

int32 UCountyJusticeAndElectionsSubsystem::CheckExpiredPretrialTimeouts()
{
	int32 TimedOut = 0;
	for (TPair<int32, FCountyCourtCaseRecord>& Pair : Cases)
	{
		FCountyCourtCaseRecord& CaseRef = Pair.Value;
		const bool bIsPretrial =
			CaseRef.Status == ECountyCourtCaseStatus::Open
			|| CaseRef.Status == ECountyCourtCaseStatus::Assigned
			|| CaseRef.Status == ECountyCourtCaseStatus::EvidenceReview
			|| CaseRef.Status == ECountyCourtCaseStatus::Charged
			|| CaseRef.Status == ECountyCourtCaseStatus::Pretrial;

		if (bIsPretrial && CaseRef.PretrialDeadlineSeconds > 0 && SimClockSeconds > CaseRef.PretrialDeadlineSeconds)
		{
			++TimedOut;
		}
	}
	return TimedOut;
}

// ============================================================================
// Evidence Chain of Custody
// ============================================================================

int64 UCountyJusticeAndElectionsSubsystem::ComputeEvidenceDigest(
	const FString& SourceEventId,
	ECountyJusticeEvidenceKind Kind,
	const FString& Description,
	const FString& SubjectActorId,
	int64 CollectedAtSeconds)
{
	int64 Hash = static_cast<int64>(1469598103934665603ULL & 0x7FFFFFFFFFFFFFFFULL);
	Hash = HashStringBytes(Hash, SourceEventId);
	Hash = MixFnv1aByte(Hash, static_cast<uint8>(Kind));
	Hash = HashStringBytes(Hash, Description);
	Hash = HashStringBytes(Hash, SubjectActorId);
	Hash = HashInt64Bytes(Hash, CollectedAtSeconds);
	return Hash;
}

int32 UCountyJusticeAndElectionsSubsystem::CollectEvidence(
	int32 CaseId,
	const FString& SourceEventId,
	ECountyJusticeEvidenceKind Kind,
	const FString& Description,
	const FString& CollectingOfficerId,
	const FString& SubjectActorId,
	float BaseReliability,
	int32 LinkedWarrantId)
{
	FCountyCourtCaseRecord* CaseRef = Cases.Find(CaseId);
	if (!CaseRef || SourceEventId.IsEmpty() || CollectingOfficerId.IsEmpty())
	{
		return 0;
	}

	// Prevent duplicate submission of the exact same source event ID within the same case (LAW-03).
	for (int32 ExistingId : CaseRef->EvidenceIds)
	{
		if (const FCountyJusticeEvidenceItem* Existing = EvidenceStore.Find(ExistingId))
		{
			if (Existing->SourceEventId.Equals(SourceEventId, ESearchCase::CaseSensitive))
			{
				return Existing->EvidenceId;
			}
		}
	}

	FCountyJusticeEvidenceItem Item;
	Item.EvidenceId = NextEvidenceId++;
	Item.CaseId = CaseId;
	Item.SourceEventId = SourceEventId;
	Item.Kind = Kind;
	Item.Status = ECountyJusticeEvidenceStatus::Collected;
	Item.Description = Description;
	Item.CollectedByActorId = CollectingOfficerId;
	Item.CurrentCustodianId = CollectingOfficerId;
	Item.SubjectActorId = SubjectActorId;
	Item.CollectedAtSeconds = SimClockSeconds;
	Item.LinkedWarrantId = LinkedWarrantId;
	Item.BaseReliability = FMath::Clamp(BaseReliability, 0.05f, 1.0f);
	Item.EvidentiaryWeight = Item.BaseReliability * 0.70f;
	Item.OriginalDigest = ComputeEvidenceDigest(SourceEventId, Kind, Description, SubjectActorId, SimClockSeconds);
	Item.CurrentDigest = Item.OriginalDigest;

	FCountyJusticeCustodyHop Hop;
	Hop.TimestampSeconds = SimClockSeconds;
	Hop.FromActorId = TEXT("SCENE");
	Hop.ToActorId = CollectingOfficerId;
	Hop.LocationTag = TEXT("IncidentScene");
	Hop.Action = TEXT("Collected");
	Hop.VerifiedDigest = Item.OriginalDigest;
	Item.CustodyHistory.Add(Hop);

	EvidenceStore.Add(Item.EvidenceId, Item);
	CaseRef->EvidenceIds.Add(Item.EvidenceId);
	if (CaseRef->Status == ECountyCourtCaseStatus::Assigned)
	{
		SetCaseStatus(*CaseRef, ECountyCourtCaseStatus::EvidenceReview);
	}
	RecordAudit(CollectingOfficerId, TEXT("Evidence"), TEXT("CollectEvidence"), Item.EvidenceId,
		FString::Printf(TEXT("Case=%d Event=%s Digest=%lld"), CaseId, *SourceEventId, Item.OriginalDigest));
	return Item.EvidenceId;
}

bool UCountyJusticeAndElectionsSubsystem::SealEvidence(int32 EvidenceId, const FString& ActorId, const FString& LockerTag)
{
	FCountyJusticeEvidenceItem* Item = EvidenceStore.Find(EvidenceId);
	if (!Item || Item->bTampered || ActorId.IsEmpty())
	{
		return false;
	}
	if (!VerifyEvidenceIntegrity(EvidenceId))
	{
		return false;
	}

	Item->bSealed = true;
	Item->Status = ECountyJusticeEvidenceStatus::Sealed;
	Item->CurrentCustodianId = LockerTag.IsEmpty() ? TEXT("EVIDENCE_LOCKER") : LockerTag;

	FCountyJusticeCustodyHop Hop;
	Hop.TimestampSeconds = SimClockSeconds;
	Hop.FromActorId = ActorId;
	Hop.ToActorId = Item->CurrentCustodianId;
	Hop.LocationTag = Item->CurrentCustodianId;
	Hop.Action = TEXT("Sealed");
	Hop.VerifiedDigest = Item->CurrentDigest;
	Item->CustodyHistory.Add(Hop);

	RecordAudit(ActorId, TEXT("Evidence"), TEXT("SealEvidence"), EvidenceId, LockerTag);
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::TransferEvidenceCustody(int32 EvidenceId, const FString& FromActorId, const FString& ToActorId, const FString& LocationTag)
{
	FCountyJusticeEvidenceItem* Item = EvidenceStore.Find(EvidenceId);
	if (!Item || ToActorId.IsEmpty())
	{
		return false;
	}
	if (!Item->CurrentCustodianId.Equals(FromActorId, ESearchCase::CaseSensitive))
	{
		return false;
	}

	Item->CurrentCustodianId = ToActorId;
	FCountyJusticeCustodyHop Hop;
	Hop.TimestampSeconds = SimClockSeconds;
	Hop.FromActorId = FromActorId;
	Hop.ToActorId = ToActorId;
	Hop.LocationTag = LocationTag;
	Hop.Action = TEXT("Transfer");
	Hop.VerifiedDigest = Item->CurrentDigest;
	Item->CustodyHistory.Add(Hop);

	if (Item->CurrentDigest != Item->OriginalDigest)
	{
		Item->bTampered = true;
		Item->Status = ECountyJusticeEvidenceStatus::Tampered;
		Item->ExclusionReason = TEXT("Digest mismatch detected during custody transfer");
	}
	RecordAudit(FromActorId, TEXT("Evidence"), TEXT("TransferCustody"), EvidenceId,
		FString::Printf(TEXT("To=%s Location=%s"), *ToActorId, *LocationTag));
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::SubmitEvidenceToLab(int32 EvidenceId, const FString& LabTechId)
{
	FCountyJusticeEvidenceItem* Item = EvidenceStore.Find(EvidenceId);
	if (!Item || !Item->bSealed || Item->bTampered || LabTechId.IsEmpty())
	{
		return false;
	}

	const FString PrevCustodian = Item->CurrentCustodianId;
	Item->CurrentCustodianId = LabTechId;
	Item->Status = ECountyJusticeEvidenceStatus::InLab;

	FCountyJusticeCustodyHop Hop;
	Hop.TimestampSeconds = SimClockSeconds;
	Hop.FromActorId = PrevCustodian;
	Hop.ToActorId = LabTechId;
	Hop.LocationTag = TEXT("CountyForensicsLab");
	Hop.Action = TEXT("LabIntake");
	Hop.VerifiedDigest = Item->CurrentDigest;
	Item->CustodyHistory.Add(Hop);

	RecordAudit(LabTechId, TEXT("Evidence"), TEXT("SubmitToLab"), EvidenceId, TEXT("Lab intake accepted"));
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::CompleteEvidenceLabTest(int32 EvidenceId, const FString& LabTechId, bool bInculpatory, float LabConfidence, const FString& Findings)
{
	FCountyJusticeEvidenceItem* Item = EvidenceStore.Find(EvidenceId);
	if (!Item || Item->Status != ECountyJusticeEvidenceStatus::InLab)
	{
		return false;
	}
	if (Item->CurrentDigest != Item->OriginalDigest)
	{
		Item->bTampered = true;
		Item->Status = ECountyJusticeEvidenceStatus::Tampered;
		Item->ExclusionReason = TEXT("Digest mismatch discovered at lab examination");
		return false;
	}

	const float ClampedConf = FMath::Clamp(LabConfidence, 0.05f, 1.0f);
	Item->bLabTested = true;
	Item->bLabInculpatory = bInculpatory;
	Item->LabFindings = Findings;
	Item->Status = ECountyJusticeEvidenceStatus::LabComplete;
	Item->EvidentiaryWeight = FMath::Clamp(
		bInculpatory ? (Item->BaseReliability * 0.45f + ClampedConf * 0.55f) : (Item->BaseReliability * 0.15f),
		0.0f,
		1.0f);

	FCountyJusticeCustodyHop Hop;
	Hop.TimestampSeconds = SimClockSeconds;
	Hop.FromActorId = LabTechId;
	Hop.ToActorId = LabTechId;
	Hop.LocationTag = TEXT("CountyForensicsLab");
	Hop.Action = TEXT("LabComplete");
	Hop.VerifiedDigest = Item->CurrentDigest;
	Item->CustodyHistory.Add(Hop);

	RecordAudit(LabTechId, TEXT("Evidence"), TEXT("CompleteLabTest"), EvidenceId,
		FString::Printf(TEXT("Inculpatory=%d Conf=%.2f Weight=%.2f"), bInculpatory ? 1 : 0, ClampedConf, Item->EvidentiaryWeight));
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::RuleEvidenceAdmissibility(int32 EvidenceId, const FString& JudgeId, FString& OutReason)
{
	FCountyJusticeEvidenceItem* Item = EvidenceStore.Find(EvidenceId);
	if (!Item)
	{
		OutReason = TEXT("Evidence item not found");
		return false;
	}

	if (Item->bTampered || Item->CurrentDigest != Item->OriginalDigest)
	{
		Item->bTampered = true;
		Item->Status = ECountyJusticeEvidenceStatus::Excluded;
		Item->ExclusionReason = TEXT("Excluded: chain-of-custody tampering detected");
		OutReason = Item->ExclusionReason;
		RecordAudit(JudgeId, TEXT("Evidence"), TEXT("ExcludeTampered"), EvidenceId, OutReason);
		return false;
	}

	if (!Item->bSealed)
	{
		Item->Status = ECountyJusticeEvidenceStatus::Excluded;
		Item->ExclusionReason = TEXT("Excluded: evidence was never properly sealed");
		OutReason = Item->ExclusionReason;
		RecordAudit(JudgeId, TEXT("Evidence"), TEXT("ExcludeUnsealed"), EvidenceId, OutReason);
		return false;
	}

	// Fruit of the poisonous tree: exclude evidence collected under a quashed or expired warrant.
	if (Item->LinkedWarrantId > 0)
	{
		const FCountyWarrantRecord* Warrant = Warrants.Find(Item->LinkedWarrantId);
		if (!Warrant || Warrant->Status == ECountyWarrantStatus::Quashed || Warrant->Status == ECountyWarrantStatus::Expired)
		{
			Item->Status = ECountyJusticeEvidenceStatus::Excluded;
			Item->ExclusionReason = TEXT("Excluded: linked warrant was invalid, expired, or quashed");
			OutReason = Item->ExclusionReason;
			RecordAudit(JudgeId, TEXT("Evidence"), TEXT("ExcludeBadWarrant"), EvidenceId, OutReason);
			return false;
		}
	}

	Item->Status = ECountyJusticeEvidenceStatus::Admitted;
	Item->ExclusionReason.Empty();
	OutReason = TEXT("Admitted: intact chain of custody and lawful foundation");
	RecordAudit(JudgeId, TEXT("Evidence"), TEXT("AdmitEvidence"), EvidenceId, OutReason);
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::ReportEvidenceTamperingSimulation(int32 EvidenceId, const FString& CorruptedPayloadTag)
{
	FCountyJusticeEvidenceItem* Item = EvidenceStore.Find(EvidenceId);
	if (!Item)
	{
		return false;
	}
	Item->CurrentDigest = HashStringBytes(Item->CurrentDigest, CorruptedPayloadTag);
	if (Item->CurrentDigest == Item->OriginalDigest)
	{
		Item->CurrentDigest = (Item->CurrentDigest + 1) & 0x7FFFFFFFFFFFFFFFULL;
	}
	Item->bTampered = true;
	Item->Status = ECountyJusticeEvidenceStatus::Tampered;
	Item->ExclusionReason = FString::Printf(TEXT("Tampering detected: %s"), *CorruptedPayloadTag);
	RecordAudit(TEXT("SYSTEM"), TEXT("Evidence"), TEXT("TamperDetected"), EvidenceId, Item->ExclusionReason);
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::VerifyEvidenceIntegrity(int32 EvidenceId) const
{
	const FCountyJusticeEvidenceItem* Item = EvidenceStore.Find(EvidenceId);
	if (!Item)
	{
		return false;
	}
	const int64 Expected = ComputeEvidenceDigest(
		Item->SourceEventId,
		Item->Kind,
		Item->Description,
		Item->SubjectActorId,
		Item->CollectedAtSeconds);
	return !Item->bTampered && Item->OriginalDigest == Expected && Item->CurrentDigest == Expected;
}

bool UCountyJusticeAndElectionsSubsystem::GetEvidence(int32 EvidenceId, FCountyJusticeEvidenceItem& OutItem) const
{
	if (const FCountyJusticeEvidenceItem* Found = EvidenceStore.Find(EvidenceId))
	{
		OutItem = *Found;
		return true;
	}
	return false;
}

TArray<FCountyJusticeEvidenceItem> UCountyJusticeAndElectionsSubsystem::GetEvidenceForCase(int32 CaseId) const
{
	TArray<FCountyJusticeEvidenceItem> Result;
	const FCountyCourtCaseRecord* CaseRef = Cases.Find(CaseId);
	if (!CaseRef)
	{
		return Result;
	}
	for (int32 EvId : CaseRef->EvidenceIds)
	{
		if (const FCountyJusticeEvidenceItem* Found = EvidenceStore.Find(EvId))
		{
			Result.Add(*Found);
		}
	}
	return Result;
}

// ============================================================================
// Warrants
// ============================================================================

float UCountyJusticeAndElectionsSubsystem::ComputeProbableCauseScore(
	const TArray<FCountyJusticeEvidenceItem>& SupportingEvidence,
	int32 WitnessCount,
	bool bUrgentThreat,
	bool bPriorViolations)
{
	float Score = 0.0f;
	int32 IntactCount = 0;
	for (const FCountyJusticeEvidenceItem& Ev : SupportingEvidence)
	{
		if (Ev.bTampered || Ev.Status == ECountyJusticeEvidenceStatus::Excluded)
		{
			continue;
		}
		float Contribution = Ev.BaseReliability * 0.32f;
		if (Ev.bSealed)
		{
			Contribution += 0.06f;
		}
		if (Ev.bLabTested && Ev.bLabInculpatory)
		{
			Contribution += 0.14f;
		}
		Score += Contribution;
		++IntactCount;
	}

	if (IntactCount >= 2)
	{
		Score += 0.08f; // Corroboration bonus
	}
	Score += FMath::Clamp(WitnessCount, 0, 5) * 0.07f;
	if (bUrgentThreat)
	{
		Score += 0.08f;
	}
	if (bPriorViolations)
	{
		Score += 0.06f;
	}
	return FMath::Clamp(Score, 0.0f, 1.0f);
}

int32 UCountyJusticeAndElectionsSubsystem::RequestWarrant(
	int32 CaseId,
	ECountyWarrantType WarrantType,
	const FString& TargetActorId,
	const FString& TargetLocationTag,
	const FString& RequestingOfficerId,
	const FString& AffidavitSummary,
	const TArray<int32>& SupportingEvidenceIds,
	bool bUrgentThreat)
{
	FCountyCourtCaseRecord* CaseRef = Cases.Find(CaseId);
	if (!CaseRef || RequestingOfficerId.IsEmpty())
	{
		return 0;
	}

	TArray<FCountyJusticeEvidenceItem> Items;
	int32 WitnessCount = 0;
	for (int32 EvId : SupportingEvidenceIds)
	{
		if (const FCountyJusticeEvidenceItem* Ev = EvidenceStore.Find(EvId))
		{
			Items.Add(*Ev);
			if (Ev->Kind == ECountyJusticeEvidenceKind::WitnessStatement && !Ev->bTampered)
			{
				++WitnessCount;
			}
		}
	}

	FCountyWarrantRecord Warrant;
	Warrant.WarrantId = NextWarrantId++;
	Warrant.CaseId = CaseId;
	Warrant.WarrantType = WarrantType;
	Warrant.Status = ECountyWarrantStatus::Requested;
	Warrant.TargetActorId = TargetActorId;
	Warrant.TargetLocationTag = TargetLocationTag;
	Warrant.RequestingOfficerId = RequestingOfficerId;
	Warrant.AffidavitSummary = AffidavitSummary;
	Warrant.SupportingEvidenceIds = SupportingEvidenceIds;
	Warrant.RequestedAtSeconds = SimClockSeconds;
	Warrant.MinimumRequiredScore = (WarrantType == ECountyWarrantType::Bench) ? 0.50f
		: (WarrantType == ECountyWarrantType::Search ? 0.62f : 0.58f);
	Warrant.ProbableCauseScore = (WarrantType == ECountyWarrantType::Bench && Items.Num() == 0)
		? 0.75f
		: ComputeProbableCauseScore(Items, WitnessCount, bUrgentThreat, CaseRef->PriorConvictions > 0);

	Warrants.Add(Warrant.WarrantId, Warrant);
	CaseRef->WarrantIds.Add(Warrant.WarrantId);
	RecordAudit(RequestingOfficerId, TEXT("Warrant"), TEXT("RequestWarrant"), Warrant.WarrantId,
		FString::Printf(TEXT("Type=%d PC=%.2f Min=%.2f"), static_cast<int32>(WarrantType), Warrant.ProbableCauseScore, Warrant.MinimumRequiredScore));
	return Warrant.WarrantId;
}

bool UCountyJusticeAndElectionsSubsystem::ReviewAndIssueWarrant(
	int32 WarrantId,
	const FString& JudgeId,
	const TArray<FString>& JudgeConflictActorIds,
	int64 ValiditySeconds,
	FString& OutDecisionReason)
{
	FCountyWarrantRecord* Warrant = Warrants.Find(WarrantId);
	if (!Warrant || Warrant->Status != ECountyWarrantStatus::Requested)
	{
		OutDecisionReason = TEXT("Warrant not found or not in Requested state");
		return false;
	}

	const FCountyCourtCaseRecord* CaseRef = Cases.Find(Warrant->CaseId);
	const FString DefendantId = CaseRef ? CaseRef->DefendantActorId : Warrant->TargetActorId;
	const FString VictimId = CaseRef ? CaseRef->VictimActorId : FString();

	if (CheckConflictOfInterest(JudgeId, Warrant->RequestingOfficerId, DefendantId, VictimId, JudgeConflictActorIds))
	{
		OutDecisionReason = TEXT("Judicial conflict of interest: recusal required");
		RecordAudit(JudgeId, TEXT("Warrant"), TEXT("WarrantRecusal"), WarrantId, OutDecisionReason);
		return false;
	}

	if (Warrant->ProbableCauseScore < Warrant->MinimumRequiredScore)
	{
		Warrant->Status = ECountyWarrantStatus::Recalled;
		Warrant->QuashOrRecallReason = FString::Printf(TEXT("Insufficient probable cause (%.2f < %.2f)"),
			Warrant->ProbableCauseScore, Warrant->MinimumRequiredScore);
		OutDecisionReason = Warrant->QuashOrRecallReason;
		RecordAudit(JudgeId, TEXT("Warrant"), TEXT("DenyWarrantPC"), WarrantId, OutDecisionReason);
		return false;
	}

	const int64 SafeValidity = FMath::Max<int64>(3600, ValiditySeconds);
	Warrant->IssuingJudgeId = JudgeId;
	Warrant->IssuedAtSeconds = SimClockSeconds;
	Warrant->ExpiresAtSeconds = SimClockSeconds + SafeValidity;
	Warrant->Status = ECountyWarrantStatus::Active;
	OutDecisionReason = FString::Printf(TEXT("Issued with probable cause %.2f"), Warrant->ProbableCauseScore);
	RecordAudit(JudgeId, TEXT("Warrant"), TEXT("IssueWarrant"), WarrantId, OutDecisionReason);
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::ExecuteWarrant(int32 WarrantId, const FString& ExecutingOfficerId)
{
	FCountyWarrantRecord* Warrant = Warrants.Find(WarrantId);
	if (!Warrant || (Warrant->Status != ECountyWarrantStatus::Active && Warrant->Status != ECountyWarrantStatus::Issued))
	{
		return false;
	}
	if (Warrant->ExpiresAtSeconds > 0 && SimClockSeconds > Warrant->ExpiresAtSeconds)
	{
		Warrant->Status = ECountyWarrantStatus::Expired;
		RecordAudit(ExecutingOfficerId, TEXT("Warrant"), TEXT("ExecuteFailedExpired"), WarrantId, TEXT("Warrant expired before execution"));
		return false;
	}

	Warrant->ExecutingOfficerId = ExecutingOfficerId;
	Warrant->ExecutedAtSeconds = SimClockSeconds;
	Warrant->Status = ECountyWarrantStatus::Executed;
	RecordAudit(ExecutingOfficerId, TEXT("Warrant"), TEXT("ExecuteWarrant"), WarrantId,
		FString::Printf(TEXT("Target=%s"), *Warrant->TargetActorId));
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::QuashWarrant(int32 WarrantId, const FString& JudgeId, const FString& Reason)
{
	FCountyWarrantRecord* Warrant = Warrants.Find(WarrantId);
	if (!Warrant)
	{
		return false;
	}

	Warrant->Status = ECountyWarrantStatus::Quashed;
	Warrant->QuashOrRecallReason = Reason;

	// Cascade suppression to any evidence gathered directly under this quashed warrant.
	for (TPair<int32, FCountyJusticeEvidenceItem>& Pair : EvidenceStore)
	{
		if (Pair.Value.LinkedWarrantId == WarrantId)
		{
			Pair.Value.Status = ECountyJusticeEvidenceStatus::Excluded;
			Pair.Value.ExclusionReason = FString::Printf(TEXT("Suppressed: warrant #%d quashed (%s)"), WarrantId, *Reason);
		}
	}

	RecordAudit(JudgeId, TEXT("Warrant"), TEXT("QuashWarrant"), WarrantId, Reason);
	return true;
}

int32 UCountyJusticeAndElectionsSubsystem::ExpireOverdueWarrants()
{
	int32 ExpiredCount = 0;
	for (TPair<int32, FCountyWarrantRecord>& Pair : Warrants)
	{
		FCountyWarrantRecord& W = Pair.Value;
		if ((W.Status == ECountyWarrantStatus::Active || W.Status == ECountyWarrantStatus::Issued)
			&& W.ExpiresAtSeconds > 0 && SimClockSeconds > W.ExpiresAtSeconds)
		{
			W.Status = ECountyWarrantStatus::Expired;
			++ExpiredCount;
			RecordAudit(TEXT("SYSTEM"), TEXT("Warrant"), TEXT("ExpireWarrant"), W.WarrantId, TEXT("Exceeded validity window"));
		}
	}
	return ExpiredCount;
}

bool UCountyJusticeAndElectionsSubsystem::GetWarrant(int32 WarrantId, FCountyWarrantRecord& OutWarrant) const
{
	if (const FCountyWarrantRecord* Found = Warrants.Find(WarrantId))
	{
		OutWarrant = *Found;
		return true;
	}
	return false;
}

TArray<FCountyWarrantRecord> UCountyJusticeAndElectionsSubsystem::GetActiveWarrantsForActor(const FString& ActorId) const
{
	TArray<FCountyWarrantRecord> Result;
	for (const TPair<int32, FCountyWarrantRecord>& Pair : Warrants)
	{
		if ((Pair.Value.Status == ECountyWarrantStatus::Active || Pair.Value.Status == ECountyWarrantStatus::Issued)
			&& Pair.Value.TargetActorId.Equals(ActorId, ESearchCase::CaseSensitive))
		{
			Result.Add(Pair.Value);
		}
	}
	return Result;
}

// ============================================================================
// Bail & Bond
// ============================================================================

bool UCountyJusticeAndElectionsSubsystem::CheckConflictOfInterest(
	const FString& JudgeId,
	const FString& InvestigatingOfficerId,
	const FString& DefendantId,
	const FString& VictimId,
	const TArray<FString>& ExtraConflictIds)
{
	if (JudgeId.IsEmpty())
	{
		return true;
	}
	if (JudgeId == InvestigatingOfficerId || JudgeId == DefendantId || (!VictimId.IsEmpty() && JudgeId == VictimId))
	{
		return true;
	}
	return ExtraConflictIds.Contains(JudgeId);
}

FCountyCourtBailRecord UCountyJusticeAndElectionsSubsystem::ComputeBailSchedule(
	const FCountyCourtChargeDefinition& Charge,
	int32 PriorConvictions,
	float CommunityTiesScore,
	bool bViolentHistory)
{
	FCountyCourtBailRecord Bail;
	const float Ties = FMath::Clamp(CommunityTiesScore, 0.0f, 1.0f);
	Bail.FlightRiskScore = FMath::Clamp(0.45f + PriorConvictions * 0.12f - Ties * 0.35f, 0.05f, 1.0f);
	Bail.PublicDangerScore = FMath::Clamp(
		(Charge.Tier == ECountyCourtChargeTier::CapitalFelony ? 0.90f
			: Charge.Tier == ECountyCourtChargeTier::Felony ? 0.55f
			: Charge.Tier == ECountyCourtChargeTier::Misdemeanor ? 0.28f : 0.08f)
		+ (bViolentHistory ? 0.22f : 0.0f)
		+ PriorConvictions * 0.06f,
		0.0f, 1.0f);

	if (!Charge.bBailEligible || Bail.PublicDangerScore >= 0.92f)
	{
		Bail.BailType = ECountyCourtBailType::DeniedNoBail;
		Bail.Status = ECountyCourtBailStatus::Denied;
		Bail.RequiredAmountCents = 0;
		return Bail;
	}

	if (Charge.Tier == ECountyCourtChargeTier::Infraction || (Charge.Tier == ECountyCourtChargeTier::Misdemeanor && Bail.FlightRiskScore < 0.25f && PriorConvictions == 0))
	{
		Bail.BailType = ECountyCourtBailType::ReleaseOnOwnRecognizance;
		Bail.Status = ECountyCourtBailStatus::Ordered;
		Bail.RequiredAmountCents = 0;
		return Bail;
	}

	// Integer-cent multiplier scaling by prior convictions and flight risk.
	const double PriorMult = 1.0 + FMath::Clamp(PriorConvictions, 0, 10) * 0.25;
	const double RiskMult = 0.85 + static_cast<double>(Bail.FlightRiskScore) * 0.70;
	const int64 ScaledBail = static_cast<int64>(FMath::RoundToDouble(static_cast<double>(Charge.BaseBailCents) * PriorMult * RiskMult));
	// Round up to nearest $50 (5000 cents) for statutory schedule cleanliness.
	const int64 RoundedBail = ((ScaledBail + 4999) / 5000) * 5000;

	Bail.BailType = ECountyCourtBailType::CashBail;
	Bail.Status = ECountyCourtBailStatus::Ordered;
	Bail.RequiredAmountCents = FMath::Max<int64>(5000, RoundedBail);
	Bail.SuretyFeeCents = (Bail.RequiredAmountCents * 10) / 100; // 10% non-refundable bond premium
	return Bail;
}

bool UCountyJusticeAndElectionsSubsystem::SetBailSchedule(int32 CaseId, float CommunityTiesScore, bool bViolentHistory, FCountyCourtBailRecord& OutBail)
{
	FCountyCourtCaseRecord* CaseRef = Cases.Find(CaseId);
	if (!CaseRef)
	{
		return false;
	}
	const FCountyCourtChargeDefinition* ChargeDef = ChargeCatalog.Find(CaseRef->ChargeCode);
	if (!ChargeDef)
	{
		return false;
	}
	CaseRef->Bail = ComputeBailSchedule(*ChargeDef, CaseRef->PriorConvictions, CommunityTiesScore, bViolentHistory);
	OutBail = CaseRef->Bail;
	SetCaseStatus(*CaseRef, ECountyCourtCaseStatus::Pretrial);
	RecordAudit(CaseRef->AssignedJudgeId, TEXT("Bail"), TEXT("SetBailSchedule"), CaseId,
		FString::Printf(TEXT("Type=%d Required=%lld cents"), static_cast<int32>(OutBail.BailType), OutBail.RequiredAmountCents));
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::PostBail(int32 CaseId, const FString& PayerActorId, ECountyCourtBailType PaymentType, int64 AmountCents)
{
	FCountyCourtCaseRecord* CaseRef = Cases.Find(CaseId);
	if (!CaseRef || PayerActorId.IsEmpty() || CaseRef->Bail.Status == ECountyCourtBailStatus::Denied)
	{
		return false;
	}
	if (CaseRef->Bail.BailType == ECountyCourtBailType::ReleaseOnOwnRecognizance)
	{
		CaseRef->Bail.Status = ECountyCourtBailStatus::Posted;
		CaseRef->Bail.PostedByActorId = PayerActorId;
		CaseRef->Bail.PostedAtSeconds = SimClockSeconds;
		return true;
	}

	if (PaymentType == ECountyCourtBailType::SuretyBond)
	{
		const int64 RequiredFee = (CaseRef->Bail.RequiredAmountCents * 10) / 100;
		if (AmountCents < RequiredFee)
		{
			return false;
		}
		CaseRef->Bail.BailType = ECountyCourtBailType::SuretyBond;
		CaseRef->Bail.SuretyFeeCents = RequiredFee;
		CaseRef->Bail.PostedAmountCents = RequiredFee;
		CaseRef->Bail.Status = ECountyCourtBailStatus::Posted;
		CaseRef->Bail.PostedByActorId = PayerActorId;
		CaseRef->Bail.PostedAtSeconds = SimClockSeconds;
		AdjustCountyTreasuryCents(RequiredFee / 5, TEXT("Surety bond court filing fee"));
		return true;
	}

	if (AmountCents < CaseRef->Bail.RequiredAmountCents)
	{
		return false;
	}
	CaseRef->Bail.BailType = ECountyCourtBailType::CashBail;
	CaseRef->Bail.PostedAmountCents = CaseRef->Bail.RequiredAmountCents;
	CaseRef->Bail.Status = ECountyCourtBailStatus::Posted;
	CaseRef->Bail.PostedByActorId = PayerActorId;
	CaseRef->Bail.PostedAtSeconds = SimClockSeconds;
	RecordAudit(PayerActorId, TEXT("Bail"), TEXT("PostCashBail"), CaseId,
		FString::Printf(TEXT("Posted=%lld cents"), CaseRef->Bail.PostedAmountCents));
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::ForfeitBailAndIssueBenchWarrant(int32 CaseId, const FString& JudgeId, int32& OutBenchWarrantId)
{
	FCountyCourtCaseRecord* CaseRef = Cases.Find(CaseId);
	if (!CaseRef || CaseRef->Bail.Status != ECountyCourtBailStatus::Posted)
	{
		return false;
	}

	CaseRef->Bail.Status = ECountyCourtBailStatus::Forfeited;
	CaseRef->Bail.ForfeitedAmountCents = CaseRef->Bail.PostedAmountCents;
	AdjustCountyTreasuryCents(CaseRef->Bail.ForfeitedAmountCents, FString::Printf(TEXT("Bail forfeiture Case %d"), CaseId));

	const TArray<int32> EmptyEv;
	OutBenchWarrantId = RequestWarrant(
		CaseId,
		ECountyWarrantType::Bench,
		CaseRef->DefendantActorId,
		TEXT("LastKnownAddress"),
		TEXT("COURT_CLERK"),
		TEXT("Defendant failed to appear after posting bail"),
		EmptyEv,
		false);

	FString DecisionReason;
	const TArray<FString> NoConflicts;
	ReviewAndIssueWarrant(OutBenchWarrantId, JudgeId, NoConflicts, 30 * KCountySecondsPerDay, DecisionReason);
	RecordAudit(JudgeId, TEXT("Bail"), TEXT("ForfeitBail"), CaseId,
		FString::Printf(TEXT("Forfeited=%lld cents BenchWarrant=%d"), CaseRef->Bail.ForfeitedAmountCents, OutBenchWarrantId));
	return true;
}

int64 UCountyJusticeAndElectionsSubsystem::ExonerateAndRefundBail(int32 CaseId)
{
	FCountyCourtCaseRecord* CaseRef = Cases.Find(CaseId);
	if (!CaseRef || CaseRef->Bail.Status != ECountyCourtBailStatus::Posted)
	{
		return 0;
	}
	// Surety bond premiums are non-refundable; cash bail is fully refunded on exoneration.
	const int64 RefundCents = (CaseRef->Bail.BailType == ECountyCourtBailType::CashBail) ? CaseRef->Bail.PostedAmountCents : 0;
	CaseRef->Bail.Status = ECountyCourtBailStatus::Exonerated;
	CaseRef->Bail.RefundedAmountCents = RefundCents;
	RecordAudit(TEXT("CLERK"), TEXT("Bail"), TEXT("ExonerateBail"), CaseId,
		FString::Printf(TEXT("Refund=%lld cents"), RefundCents));
	return RefundCents;
}

// ============================================================================
// Plea Bargain Engine
// ============================================================================

float UCountyJusticeAndElectionsSubsystem::ComputeEvidenceStrength(const TArray<FCountyJusticeEvidenceItem>& EvidenceItems)
{
	float CombinedMissProb = 1.0f;
	for (const FCountyJusticeEvidenceItem& Ev : EvidenceItems)
	{
		if (Ev.bTampered || Ev.Status == ECountyJusticeEvidenceStatus::Excluded)
		{
			continue;
		}
		// Only properly sealed/lab-complete/admitted items count strongly.
		float EffectiveWeight = Ev.EvidentiaryWeight;
		if (Ev.Status == ECountyJusticeEvidenceStatus::Admitted)
		{
			EffectiveWeight *= 1.15f;
		}
		else if (!Ev.bSealed)
		{
			EffectiveWeight *= 0.25f;
		}
		EffectiveWeight = FMath::Clamp(EffectiveWeight, 0.0f, 0.90f);
		CombinedMissProb *= (1.0f - EffectiveWeight * 0.65f);
	}
	return FMath::Clamp(1.0f - CombinedMissProb, 0.0f, 1.0f);
}

FString UCountyJusticeAndElectionsSubsystem::GetReducedChargeCodeForPlea(const FString& OriginalCode) const
{
	if (OriginalCode == TEXT("FEL-ROBBERY"))    return TEXT("FEL-AGGASSAULT");
	if (OriginalCode == TEXT("FEL-GRAND"))      return TEXT("MIS-PETTY");
	if (OriginalCode == TEXT("FEL-FRAUD"))      return TEXT("MIS-PETTY");
	if (OriginalCode == TEXT("FEL-AGGASSAULT")) return TEXT("MIS-ASSAULT");
	if (OriginalCode == TEXT("MIS-RECKLESS"))   return TEXT("INF-SPEED");
	if (OriginalCode == TEXT("MIS-TRESPASS"))   return TEXT("INF-CURFEW");
	if (OriginalCode == TEXT("MIS-ASSAULT"))    return TEXT("MIS-CONTEMPT");
	return OriginalCode;
}

FCountyCourtPleaOffer UCountyJusticeAndElectionsSubsystem::BuildPleaOffer(
	const FCountyCourtChargeDefinition& Charge,
	const FString& ReducedChargeCode,
	const FCountyCourtChargeDefinition& ReducedCharge,
	float EvidenceStrength01,
	int32 PriorConvictions,
	float DocketCongestion01,
	int64 ExpiresAtSeconds)
{
	FCountyCourtPleaOffer Offer;
	Offer.Status = ECountyCourtPleaStatus::Offered;
	Offer.OriginalChargeCode = Charge.ChargeCode;
	Offer.OfferedChargeCode = ReducedChargeCode;
	Offer.ProsecutionWinProbability = FMath::Clamp(EvidenceStrength01 * 0.85f + PriorConvictions * 0.04f, 0.05f, 0.98f);
	Offer.ExpiresAtSeconds = ExpiresAtSeconds;

	// Discount increases when docket congestion is high or prosecution evidence is weak.
	const float Discount = FMath::Clamp(0.45f - EvidenceStrength01 * 0.25f + DocketCongestion01 * 0.18f - PriorConvictions * 0.04f, 0.08f, 0.55f);
	const float BandFraction = FMath::Clamp(0.55f - Discount * 0.65f, 0.10f, 0.85f);

	const int64 FineSpan = ReducedCharge.MaxFineCents - ReducedCharge.MinFineCents;
	Offer.OfferedFineCents = ReducedCharge.MinFineCents + static_cast<int64>(FMath::RoundToDouble(static_cast<double>(FineSpan) * BandFraction));

	const int32 JailSpan = ReducedCharge.MaxJailDays - ReducedCharge.MinJailDays;
	Offer.OfferedJailDays = ReducedCharge.MinJailDays + FMath::RoundToInt(static_cast<float>(JailSpan) * BandFraction * 0.70f);

	const int32 ProbSpan = ReducedCharge.MaxProbationDays - ReducedCharge.MinProbationDays;
	Offer.OfferedProbationDays = ReducedCharge.MinProbationDays + FMath::RoundToInt(static_cast<float>(ProbSpan) * BandFraction);

	const int32 SvcSpan = ReducedCharge.MaxCommunityServiceHours - ReducedCharge.MinCommunityServiceHours;
	Offer.OfferedCommunityServiceHours = ReducedCharge.MinCommunityServiceHours + FMath::RoundToInt(static_cast<float>(SvcSpan) * BandFraction);

	Offer.Rationale = FString::Printf(TEXT("WinProb=%.0f%% Discount=%.0f%% Reduced=%s"),
		Offer.ProsecutionWinProbability * 100.0f, Discount * 100.0f, *ReducedChargeCode);
	return Offer;
}

bool UCountyJusticeAndElectionsSubsystem::GeneratePleaOffer(int32 CaseId, float DocketCongestion01, FCountyCourtPleaOffer& OutOffer)
{
	FCountyCourtCaseRecord* CaseRef = Cases.Find(CaseId);
	if (!CaseRef)
	{
		return false;
	}
	const FCountyCourtChargeDefinition* OrigDef = ChargeCatalog.Find(CaseRef->ChargeCode);
	if (!OrigDef)
	{
		return false;
	}
	const FString ReducedCode = GetReducedChargeCodeForPlea(CaseRef->ChargeCode);
	const FCountyCourtChargeDefinition* ReducedDef = ChargeCatalog.Find(ReducedCode);
	if (!ReducedDef)
	{
		ReducedDef = OrigDef;
	}

	const TArray<FCountyJusticeEvidenceItem> EvItems = GetEvidenceForCase(CaseId);
	const float Strength = ComputeEvidenceStrength(EvItems);
	CaseRef->PleaOffer = BuildPleaOffer(
		*OrigDef,
		ReducedDef->ChargeCode,
		*ReducedDef,
		Strength,
		CaseRef->PriorConvictions,
		FMath::Clamp(DocketCongestion01, 0.0f, 1.0f),
		SimClockSeconds + 3 * KCountySecondsPerDay);
	CaseRef->PleaOffer.OfferedRestitutionCents = CaseRef->ClaimedDamagesCents;
	OutOffer = CaseRef->PleaOffer;

	RecordAudit(CaseRef->ProsecutorId, TEXT("Plea"), TEXT("GeneratePleaOffer"), CaseId, OutOffer.Rationale);
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::RespondToPleaOffer(int32 CaseId, bool bAccept, int64 CounterFineCents, int32 CounterJailDays, const FString& JudgeId)
{
	FCountyCourtCaseRecord* CaseRef = Cases.Find(CaseId);
	if (!CaseRef || CaseRef->PleaOffer.Status != ECountyCourtPleaStatus::Offered)
	{
		return false;
	}
	if (CaseRef->PleaOffer.ExpiresAtSeconds > 0 && SimClockSeconds > CaseRef->PleaOffer.ExpiresAtSeconds)
	{
		CaseRef->PleaOffer.Status = ECountyCourtPleaStatus::Expired;
		return false;
	}

	if (!bAccept)
	{
		if (CounterFineCents > 0 || CounterJailDays >= 0)
		{
			CaseRef->PleaOffer.Status = ECountyCourtPleaStatus::Countered;
			CaseRef->PleaOffer.OfferedFineCents = FMath::Max<int64>(0, CounterFineCents);
			CaseRef->PleaOffer.OfferedJailDays = FMath::Max(0, CounterJailDays);
			return true;
		}
		CaseRef->PleaOffer.Status = ECountyCourtPleaStatus::Rejected;
		return true;
	}

	// Judge sanity-check: ensure plea stays within statutory limits of offered charge.
	const FCountyCourtChargeDefinition* OfferedDef = ChargeCatalog.Find(CaseRef->PleaOffer.OfferedChargeCode);
	if (!OfferedDef)
	{
		CaseRef->PleaOffer.Status = ECountyCourtPleaStatus::VetoedByJudge;
		return false;
	}
	if (CaseRef->PleaOffer.OfferedFineCents < OfferedDef->MinFineCents
		|| CaseRef->PleaOffer.OfferedFineCents > OfferedDef->MaxFineCents
		|| CaseRef->PleaOffer.OfferedJailDays < OfferedDef->MinJailDays
		|| CaseRef->PleaOffer.OfferedJailDays > OfferedDef->MaxJailDays)
	{
		CaseRef->PleaOffer.Status = ECountyCourtPleaStatus::VetoedByJudge;
		RecordAudit(JudgeId, TEXT("Plea"), TEXT("VetoOutOfBandPlea"), CaseId, TEXT("Plea sentence fell outside statutory band"));
		return false;
	}

	CaseRef->ChargeCode = OfferedDef->ChargeCode;
	CaseRef->ChargeTier = OfferedDef->Tier;
	CaseRef->PleaOffer.Status = ECountyCourtPleaStatus::Approved;

	FCountyCourtSentence Sent;
	Sent.bImposed = true;
	Sent.AppliedLawVersion = CaseRef->IncidentLawVersion;
	Sent.FineCents = CaseRef->PleaOffer.OfferedFineCents;
	Sent.CourtCostsCents = ComputeCourtCostsCents(OfferedDef->Tier);
	Sent.RestitutionCents = CaseRef->PleaOffer.OfferedRestitutionCents;
	Sent.GrossJailDays = CaseRef->PleaOffer.OfferedJailDays;
	Sent.TimeServedCreditDays = FMath::Min(CaseRef->PretrialDetentionDays, Sent.GrossJailDays);
	Sent.NetJailDays = FMath::Max(0, Sent.GrossJailDays - Sent.TimeServedCreditDays);
	Sent.ActiveDetentionHoursRequired = Sent.NetJailDays * 2;
	Sent.ProbationDays = CaseRef->PleaOffer.OfferedProbationDays;
	Sent.CommunityServiceHours = CaseRef->PleaOffer.OfferedCommunityServiceHours;
	Sent.JudgeActorId = JudgeId;
	Sent.ImposedAtSeconds = SimClockSeconds;
	Sent.AppealDeadlineSeconds = SimClockSeconds + 7 * KCountySecondsPerDay;
	CaseRef->Sentence = Sent;

	if (CaseRef->Bail.Status == ECountyCourtBailStatus::Posted)
	{
		ExonerateAndRefundBail(CaseId);
	}
	AdjustCountyTreasuryCents(Sent.FineCents + Sent.CourtCostsCents, FString::Printf(TEXT("Plea fine & costs Case %d"), CaseId));
	SetCaseStatus(*CaseRef, ECountyCourtCaseStatus::Sentenced);
	RecordAudit(JudgeId, TEXT("Plea"), TEXT("ApprovePlea"), CaseId,
		FString::Printf(TEXT("Charge=%s Fine=%lld cents NetJail=%d"), *CaseRef->ChargeCode, Sent.FineCents, Sent.NetJailDays));
	return true;
}

// ============================================================================
// Jury Pool, Deliberation, Sentencing, Appeals & Expungement
// ============================================================================

TArray<FCountyCourtJuror> UCountyJusticeAndElectionsSubsystem::GenerateJuryPool(int32 JurySize, int64 Seed)
{
	TArray<FCountyCourtJuror> Pool;
	const int32 ClampedSize = FMath::Clamp(JurySize, 1, 12);
	FRandomStream Rng(static_cast<int32>(Seed ^ 0x2F6E2B1));

	for (int32 i = 0; i < ClampedSize; ++i)
	{
		FCountyCourtJuror J;
		J.JurorId = i + 1;
		J.DisplayName = GetJurorNameForIndex(i, Rng);
		J.HomeDistrict = static_cast<ECountyElectionDistrict>(Rng.RandRange(0, 7));
		J.Age = Rng.RandRange(21, 74);
		J.Skepticism = Rng.FRandRange(0.20f, 0.85f);
		J.LawAndOrderBias = Rng.FRandRange(-0.18f, 0.18f);
		J.PersuasionStrength = Rng.FRandRange(0.25f, 0.90f);
		J.CurrentGuiltyLeaning = 0.50f;
		Pool.Add(J);
	}
	return Pool;
}

FCountyCourtJuryDeliberationResult UCountyJusticeAndElectionsSubsystem::SimulateJuryDeliberation(
	const TArray<FCountyCourtJuror>& Pool,
	ECountyCourtChargeTier Tier,
	float AdmissibleEvidenceStrength01,
	float DefenseAdvocacy01,
	float ProsecutionAdvocacy01,
	int32 MaxRounds)
{
	FCountyCourtJuryDeliberationResult Result;
	Result.SeatedJurors = Pool;
	Result.JurySize = Pool.Num();
	if (Result.JurySize == 0)
	{
		Result.Verdict = ECountyCourtVerdictType::Dismissed;
		return Result;
	}

	// Burden of proof: higher for felonies/capital felonies (beyond reasonable doubt).
	const float BurdenThreshold = (Tier == ECountyCourtChargeTier::CapitalFelony) ? 0.72f
		: (Tier == ECountyCourtChargeTier::Felony) ? 0.66f
		: (Tier == ECountyCourtChargeTier::Misdemeanor) ? 0.58f : 0.52f;

	const float Evidence = FMath::Clamp(AdmissibleEvidenceStrength01, 0.0f, 1.0f);
	const float DefQuality = FMath::Clamp(DefenseAdvocacy01, 0.0f, 1.0f);
	const float ProsQuality = FMath::Clamp(ProsecutionAdvocacy01, 0.0f, 1.0f);

	// Initialize each juror's post-closing-argument leaning.
	for (FCountyCourtJuror& J : Result.SeatedJurors)
	{
		const float NetAdvocacy = (ProsQuality - DefQuality) * 0.18f;
		const float SkepticPenalty = J.Skepticism * (1.0f - Evidence) * 0.25f;
		J.CurrentGuiltyLeaning = FMath::Clamp(Evidence + NetAdvocacy + J.LawAndOrderBias - SkepticPenalty, 0.0f, 1.0f);
		J.bVotedGuilty = (J.CurrentGuiltyLeaning >= BurdenThreshold);
	}

	const int32 RoundsCap = FMath::Clamp(MaxRounds, 1, 12);
	for (int32 Round = 1; Round <= RoundsCap; ++Round)
	{
		Result.RoundsCompleted = Round;
		int32 GuiltyCount = 0;
		float WeightedSum = 0.0f;
		float WeightTotal = 0.0f;

		for (const FCountyCourtJuror& J : Result.SeatedJurors)
		{
			if (J.bVotedGuilty)
			{
				++GuiltyCount;
			}
			WeightedSum += J.CurrentGuiltyLeaning * J.PersuasionStrength;
			WeightTotal += J.PersuasionStrength;
		}

		Result.GuiltyVotes = GuiltyCount;
		Result.NotGuiltyVotes = Result.JurySize - GuiltyCount;

		if (GuiltyCount == Result.JurySize)
		{
			Result.Verdict = ECountyCourtVerdictType::Guilty;
			Result.bUnanimous = true;
			break;
		}
		if (GuiltyCount == 0)
		{
			Result.Verdict = ECountyCourtVerdictType::NotGuilty;
			Result.bUnanimous = true;
			break;
		}

		// Peer persuasion nudges moderate jurors toward the weighted panel consensus.
		const float PanelConsensus = (WeightTotal > 0.001f) ? (WeightedSum / WeightTotal) : 0.50f;
		for (FCountyCourtJuror& J : Result.SeatedJurors)
		{
			const float Stubbornness = FMath::Clamp(FMath::Abs(J.CurrentGuiltyLeaning - BurdenThreshold) * 1.4f, 0.15f, 0.85f);
			const float ShiftRate = (1.0f - Stubbornness) * 0.28f;
			J.CurrentGuiltyLeaning = FMath::Clamp(
				FMath::Lerp(J.CurrentGuiltyLeaning, PanelConsensus, ShiftRate),
				0.0f, 1.0f);
			J.bVotedGuilty = (J.CurrentGuiltyLeaning >= BurdenThreshold);
		}
	}

	float FinalSum = 0.0f;
	for (const FCountyCourtJuror& J : Result.SeatedJurors)
	{
		FinalSum += J.CurrentGuiltyLeaning;
	}
	Result.AverageFinalLeaning = FinalSum / static_cast<float>(Result.JurySize);

	if (!Result.bUnanimous)
	{
		Result.Verdict = ECountyCourtVerdictType::HungJury;
	}
	return Result;
}

bool UCountyJusticeAndElectionsSubsystem::RunJuryTrialAndDeliberation(
	int32 CaseId,
	int64 TrialSeed,
	float DefenseAdvocacyQuality,
	float ProsecutionAdvocacyQuality,
	FCountyCourtJuryDeliberationResult& OutResult)
{
	FCountyCourtCaseRecord* CaseRef = Cases.Find(CaseId);
	if (!CaseRef)
	{
		return false;
	}

	SetCaseStatus(*CaseRef, ECountyCourtCaseStatus::InTrial);
	const TArray<FCountyJusticeEvidenceItem> EvItems = GetEvidenceForCase(CaseId);
	TArray<FCountyJusticeEvidenceItem> AdmittedOnly;
	for (const FCountyJusticeEvidenceItem& Ev : EvItems)
	{
		if (Ev.Status == ECountyJusticeEvidenceStatus::Admitted && !Ev.bTampered)
		{
			AdmittedOnly.Add(Ev);
		}
	}

	const float AdmittedStrength = ComputeEvidenceStrength(AdmittedOnly);
	const int32 JurySize = GetRequiredJurySize(CaseRef->ChargeTier);
	const TArray<FCountyCourtJuror> Pool = GenerateJuryPool(JurySize, TrialSeed);

	SetCaseStatus(*CaseRef, ECountyCourtCaseStatus::Deliberation);
	OutResult = SimulateJuryDeliberation(Pool, CaseRef->ChargeTier, AdmittedStrength, DefenseAdvocacyQuality, ProsecutionAdvocacyQuality, 6);
	CaseRef->JuryResult = OutResult;

	if (OutResult.Verdict == ECountyCourtVerdictType::Guilty)
	{
		SetCaseStatus(*CaseRef, ECountyCourtCaseStatus::Convicted);
	}
	else if (OutResult.Verdict == ECountyCourtVerdictType::NotGuilty)
	{
		if (CaseRef->Bail.Status == ECountyCourtBailStatus::Posted)
		{
			ExonerateAndRefundBail(CaseId);
		}
		CaseRef->ClosedAtSeconds = SimClockSeconds;
		SetCaseStatus(*CaseRef, ECountyCourtCaseStatus::Acquitted);
	}
	else
	{
		SetCaseStatus(*CaseRef, ECountyCourtCaseStatus::Pretrial);
	}

	RecordAudit(CaseRef->AssignedJudgeId, TEXT("Trial"), TEXT("JuryVerdict"), CaseId,
		FString::Printf(TEXT("Verdict=%d Guilty=%d/%d Evidence=%.2f"),
			static_cast<int32>(OutResult.Verdict), OutResult.GuiltyVotes, OutResult.JurySize, AdmittedStrength));
	return true;
}

FCountyCourtSentence UCountyJusticeAndElectionsSubsystem::ComputeSentenceWithinBand(
	const FCountyCourtChargeDefinition& Charge,
	int32 PriorConvictions,
	int32 PretrialDetentionDays,
	int64 ClaimedDamagesCents,
	float AggravatingScore,
	float MitigatingScore,
	int32 LawVersion,
	int64 ImposedAtSeconds,
	const FString& JudgeActorId)
{
	FCountyCourtSentence Sent;
	Sent.bImposed = true;
	Sent.AppliedLawVersion = LawVersion;
	Sent.JudgeActorId = JudgeActorId;
	Sent.ImposedAtSeconds = ImposedAtSeconds;
	Sent.AppealDeadlineSeconds = ImposedAtSeconds + 7 * KCountySecondsPerDay;

	const float PriorBump = FMath::Clamp(PriorConvictions * 0.14f, 0.0f, 0.45f);
	const float NetScore = FMath::Clamp(0.35f + PriorBump + AggravatingScore * 0.45f - MitigatingScore * 0.40f, 0.0f, 1.0f);
	Sent.SeverityIndex = NetScore;

	const int64 FineSpan = Charge.MaxFineCents - Charge.MinFineCents;
	Sent.FineCents = FMath::Clamp(
		Charge.MinFineCents + static_cast<int64>(FMath::RoundToDouble(static_cast<double>(FineSpan) * NetScore)),
		Charge.MinFineCents,
		Charge.MaxFineCents);

	Sent.CourtCostsCents = ComputeCourtCostsCents(Charge.Tier);
	Sent.RestitutionCents = FMath::Max<int64>(0, ClaimedDamagesCents);

	const int32 JailSpan = Charge.MaxJailDays - Charge.MinJailDays;
	Sent.GrossJailDays = FMath::Clamp(
		Charge.MinJailDays + FMath::RoundToInt(static_cast<float>(JailSpan) * NetScore),
		Charge.MinJailDays,
		Charge.MaxJailDays);

	Sent.TimeServedCreditDays = FMath::Clamp(PretrialDetentionDays, 0, Sent.GrossJailDays);
	Sent.NetJailDays = FMath::Max(0, Sent.GrossJailDays - Sent.TimeServedCreditDays);
	// Dual-clock active hours baseline (LAW-10): 2 active hours per sentence day, capped conservatively.
	Sent.ActiveDetentionHoursRequired = FMath::Clamp(Sent.NetJailDays * 2, 0, 1200);

	const int32 ProbSpan = Charge.MaxProbationDays - Charge.MinProbationDays;
	Sent.ProbationDays = FMath::Clamp(
		Charge.MinProbationDays + FMath::RoundToInt(static_cast<float>(ProbSpan) * (0.4f + NetScore * 0.6f)),
		Charge.MinProbationDays,
		Charge.MaxProbationDays);

	const int32 SvcSpan = Charge.MaxCommunityServiceHours - Charge.MinCommunityServiceHours;
	Sent.CommunityServiceHours = FMath::Clamp(
		Charge.MinCommunityServiceHours + FMath::RoundToInt(static_cast<float>(SvcSpan) * (1.0f - NetScore * 0.35f)),
		Charge.MinCommunityServiceHours,
		Charge.MaxCommunityServiceHours);

	return Sent;
}

bool UCountyJusticeAndElectionsSubsystem::ImposeSentence(
	int32 CaseId,
	const FString& JudgeId,
	float AggravatingScore,
	float MitigatingScore,
	FCountyCourtSentence& OutSentence)
{
	FCountyCourtCaseRecord* CaseRef = Cases.Find(CaseId);
	if (!CaseRef || CaseRef->Status != ECountyCourtCaseStatus::Convicted)
	{
		return false;
	}
	const FCountyCourtChargeDefinition* ChargeDef = ChargeCatalog.Find(CaseRef->ChargeCode);
	if (!ChargeDef)
	{
		return false;
	}

	// Strictly use the IncidentLawVersion captured when the case opened (no retroactive harsher sentencing).
	OutSentence = ComputeSentenceWithinBand(
		*ChargeDef,
		CaseRef->PriorConvictions,
		CaseRef->PretrialDetentionDays,
		CaseRef->ClaimedDamagesCents,
		FMath::Clamp(AggravatingScore, 0.0f, 1.0f),
		FMath::Clamp(MitigatingScore, 0.0f, 1.0f),
		CaseRef->IncidentLawVersion,
		SimClockSeconds,
		JudgeId);

	CaseRef->Sentence = OutSentence;
	if (CaseRef->Bail.Status == ECountyCourtBailStatus::Posted)
	{
		ExonerateAndRefundBail(CaseId);
	}
	AdjustCountyTreasuryCents(OutSentence.FineCents + OutSentence.CourtCostsCents,
		FString::Printf(TEXT("Sentencing fines & court costs Case %d"), CaseId));
	SetCaseStatus(*CaseRef, ECountyCourtCaseStatus::Sentenced);
	RecordAudit(JudgeId, TEXT("Sentencing"), TEXT("ImposeSentence"), CaseId,
		FString::Printf(TEXT("LawV=%d Fine=%lld cents NetJail=%d Prob=%d Svc=%d"),
			OutSentence.AppliedLawVersion, OutSentence.FineCents, OutSentence.NetJailDays,
			OutSentence.ProbationDays, OutSentence.CommunityServiceHours));
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::FileAppeal(int32 CaseId, ECountyCourtAppealGround Ground, const FString& Summary)
{
	FCountyCourtCaseRecord* CaseRef = Cases.Find(CaseId);
	if (!CaseRef || CaseRef->Status != ECountyCourtCaseStatus::Sentenced)
	{
		return false;
	}
	if (CaseRef->Sentence.AppealDeadlineSeconds > 0 && SimClockSeconds > CaseRef->Sentence.AppealDeadlineSeconds)
	{
		return false;
	}

	CaseRef->Appeal.bFiled = true;
	CaseRef->Appeal.bResolved = false;
	CaseRef->Appeal.Ground = Ground;
	CaseRef->Appeal.FilingSummary = Summary;
	CaseRef->Appeal.FiledAtSeconds = SimClockSeconds;
	CaseRef->Appeal.OutcomeStatus = ECountyCourtCaseStatus::AppealPending;

	SetCaseStatus(*CaseRef, ECountyCourtCaseStatus::AppealPending);
	RecordAudit(CaseRef->DefendantActorId, TEXT("Appeal"), TEXT("FileAppeal"), CaseId, Summary);
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::ResolveAppeal(
	int32 CaseId,
	const FString& AppellateJudgeId,
	bool bPanelOverturn,
	bool bModifySentence,
	float SentenceReductionFactor,
	const FString& Opinion)
{
	FCountyCourtCaseRecord* CaseRef = Cases.Find(CaseId);
	if (!CaseRef || CaseRef->Status != ECountyCourtCaseStatus::AppealPending)
	{
		return false;
	}
	// Appellate judge must be independent from trial judge & investigator.
	if (AppellateJudgeId == CaseRef->AssignedJudgeId || AppellateJudgeId == CaseRef->InvestigatingOfficerId)
	{
		RecordAudit(AppellateJudgeId, TEXT("Appeal"), TEXT("AppellateConflictRejected"), CaseId, TEXT("Trial judge or investigator cannot hear appeal"));
		return false;
	}

	CaseRef->Appeal.bResolved = true;
	CaseRef->Appeal.ReviewingJudgeId = AppellateJudgeId;
	CaseRef->Appeal.ResolvedAtSeconds = SimClockSeconds;
	CaseRef->Appeal.OpinionText = Opinion;

	if (bPanelOverturn)
	{
		const int64 RefundCents = CaseRef->Sentence.FineCents + CaseRef->Sentence.CourtCostsCents;
		CaseRef->Appeal.RefundedFineCents = RefundCents;
		CaseRef->Appeal.ReducedJailDays = CaseRef->Sentence.NetJailDays;
		CaseRef->Sentence.FineCents = 0;
		CaseRef->Sentence.NetJailDays = 0;
		CaseRef->Appeal.OutcomeStatus = ECountyCourtCaseStatus::AppealReversed;
		AdjustCountyTreasuryCents(-RefundCents, FString::Printf(TEXT("Appeal reversal refund Case %d"), CaseId));
		SetCaseStatus(*CaseRef, ECountyCourtCaseStatus::AppealReversed);
	}
	else if (bModifySentence)
	{
		const float Factor = FMath::Clamp(SentenceReductionFactor, 0.05f, 0.80f);
		const int64 FineRefund = static_cast<int64>(FMath::RoundToDouble(static_cast<double>(CaseRef->Sentence.FineCents) * Factor));
		const int32 JailCut = FMath::RoundToInt(static_cast<float>(CaseRef->Sentence.NetJailDays) * Factor);
		CaseRef->Sentence.FineCents -= FineRefund;
		CaseRef->Sentence.NetJailDays = FMath::Max(0, CaseRef->Sentence.NetJailDays - JailCut);
		CaseRef->Appeal.RefundedFineCents = FineRefund;
		CaseRef->Appeal.ReducedJailDays = JailCut;
		CaseRef->Appeal.OutcomeStatus = ECountyCourtCaseStatus::AppealModified;
		AdjustCountyTreasuryCents(-FineRefund, FString::Printf(TEXT("Appeal sentence reduction refund Case %d"), CaseId));
		SetCaseStatus(*CaseRef, ECountyCourtCaseStatus::AppealModified);
	}
	else
	{
		CaseRef->Appeal.OutcomeStatus = ECountyCourtCaseStatus::AppealUpheld;
		SetCaseStatus(*CaseRef, ECountyCourtCaseStatus::AppealUpheld);
	}

	RecordAudit(AppellateJudgeId, TEXT("Appeal"), TEXT("ResolveAppeal"), CaseId, Opinion);
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::RequestExpungement(
	int32 CaseId,
	int32 DaysSinceSentenceCompleted,
	bool bRestitutionPaid,
	int32 SubsequentConvictions,
	FString& OutResultReason)
{
	FCountyCourtCaseRecord* CaseRef = Cases.Find(CaseId);
	if (!CaseRef)
	{
		OutResultReason = TEXT("Case not found");
		return false;
	}
	const bool EligibleState =
		CaseRef->Status == ECountyCourtCaseStatus::Sentenced
		|| CaseRef->Status == ECountyCourtCaseStatus::AppealUpheld
		|| CaseRef->Status == ECountyCourtCaseStatus::AppealModified;
	if (!EligibleState)
	{
		OutResultReason = TEXT("Case status is not eligible for expungement");
		return false;
	}

	const FCountyCourtChargeDefinition* ChargeDef = ChargeCatalog.Find(CaseRef->ChargeCode);
	if (!ChargeDef || !ChargeDef->bExpungementEligible)
	{
		OutResultReason = TEXT("Offense is statutorily ineligible for expungement");
		return false;
	}
	if (!bRestitutionPaid)
	{
		OutResultReason = TEXT("Restitution must be fully satisfied prior to expungement");
		return false;
	}
	if (SubsequentConvictions > 0)
	{
		OutResultReason = TEXT("Subsequent convictions disqualify expungement request");
		return false;
	}
	if (DaysSinceSentenceCompleted < ChargeDef->ExpungementWaitDays)
	{
		OutResultReason = FString::Printf(TEXT("Waiting period not met (%d / %d days)"),
			DaysSinceSentenceCompleted, ChargeDef->ExpungementWaitDays);
		return false;
	}

	CaseRef->bSealed = true;
	CaseRef->ClosedAtSeconds = SimClockSeconds;
	SetCaseStatus(*CaseRef, ECountyCourtCaseStatus::Expunged);
	OutResultReason = TEXT("Record sealed and expunged");
	RecordAudit(TEXT("COURT_CLERK"), TEXT("Expungement"), TEXT("ExpungeCase"), CaseId, OutResultReason);
	return true;
}

// ============================================================================
// County Government & Election Cycle
// ============================================================================

TArray<FCountyElectionDistrictProfile> UCountyJusticeAndElectionsSubsystem::BuildDefaultDistrictProfiles()
{
	TArray<FCountyElectionDistrictProfile> Profiles;

	auto AddDistrict = [&Profiles](
		ECountyElectionDistrict Dist,
		int32 Voters,
		float Turnout,
		float EconSens,
		float Swing,
		float Tax,
		float Safety,
		float Biz,
		float Infra,
		float Green,
		float Social,
		float Justice)
	{
		FCountyElectionDistrictProfile P;
		P.District = Dist;
		P.DisplayName = GetDistrictDisplayName(Dist);
		P.RegisteredVoters = Voters;
		P.BaseTurnoutRate = Turnout;
		P.EconomicSensitivity = EconSens;
		P.SwingPropensity = Swing;
		P.PolicyLeanings.Add(ECountyElectionPolicyAxis::TaxPolicy, Tax);
		P.PolicyLeanings.Add(ECountyElectionPolicyAxis::PublicSafety, Safety);
		P.PolicyLeanings.Add(ECountyElectionPolicyAxis::BusinessGrowth, Biz);
		P.PolicyLeanings.Add(ECountyElectionPolicyAxis::Infrastructure, Infra);
		P.PolicyLeanings.Add(ECountyElectionPolicyAxis::GreenEnergy, Green);
		P.PolicyLeanings.Add(ECountyElectionPolicyAxis::SocialServices, Social);
		P.PolicyLeanings.Add(ECountyElectionPolicyAxis::JusticeReform, Justice);
		Profiles.Add(P);
	};

	AddDistrict(ECountyElectionDistrict::HarborView,     1450, 0.58f, 0.60f, 0.40f, -0.10f,  0.25f,  0.40f,  0.50f,  0.45f,  0.10f,  0.15f);
	AddDistrict(ECountyElectionDistrict::OldTown,        1200, 0.64f, 0.45f, 0.30f, -0.25f,  0.45f,  0.15f,  0.30f,  0.25f,  0.30f,  0.20f);
	AddDistrict(ECountyElectionDistrict::IndustrialBelt, 1650, 0.52f, 0.80f, 0.48f,  0.45f,  0.40f,  0.70f,  0.65f, -0.35f,  0.05f, -0.10f);
	AddDistrict(ECountyElectionDistrict::PineRidge,       980, 0.68f, 0.40f, 0.25f,  0.30f,  0.55f,  0.20f,  0.10f,  0.60f, -0.10f, -0.05f);
	AddDistrict(ECountyElectionDistrict::Meadowbrook,    1320, 0.61f, 0.55f, 0.42f,  0.05f,  0.50f,  0.30f,  0.35f,  0.35f,  0.35f,  0.20f);
	AddDistrict(ECountyElectionDistrict::HeartlandMall,  1540, 0.54f, 0.72f, 0.52f,  0.35f,  0.30f,  0.80f,  0.55f,  0.00f, -0.05f,  0.05f);
	AddDistrict(ECountyElectionDistrict::WestFarmlands,   860, 0.66f, 0.68f, 0.22f,  0.65f,  0.60f,  0.45f,  0.25f, -0.25f, -0.30f, -0.25f);
	AddDistrict(ECountyElectionDistrict::CivicCenter,    1100, 0.62f, 0.50f, 0.36f, -0.20f,  0.35f,  0.25f,  0.60f,  0.50f,  0.55f,  0.45f);
	return Profiles;
}

TArray<FCountyElectionDistrictProfile> UCountyJusticeAndElectionsSubsystem::GetDistrictProfiles() const
{
	return DistrictProfiles;
}

bool UCountyJusticeAndElectionsSubsystem::GetOfficeHolder(ECountyElectionOffice Office, FCountyElectionOfficeHolder& OutHolder) const
{
	if (const FCountyElectionOfficeHolder* Found = OfficeHolders.Find(Office))
	{
		OutHolder = *Found;
		return true;
	}
	return false;
}

TArray<FCountyElectionOfficeHolder> UCountyJusticeAndElectionsSubsystem::GetAllOfficeHolders() const
{
	TArray<FCountyElectionOfficeHolder> Result;
	OfficeHolders.GenerateValueArray(Result);
	return Result;
}

int32 UCountyJusticeAndElectionsSubsystem::ComputeNewApprovalBasisDelta(float Delta)
{
	return FMath::RoundToInt(FMath::Clamp(Delta, -1.0f, 1.0f) * 10000.0f);
}

bool UCountyJusticeAndElectionsSubsystem::UpdateOfficeApproval(ECountyElectionOffice Office, float Delta, const FString& Reason)
{
	FCountyElectionOfficeHolder* Holder = OfficeHolders.Find(Office);
	if (!Holder)
	{
		return false;
	}
	Holder->ApprovalRating = FMath::Clamp(Holder->ApprovalRating + Delta, 0.05f, 0.98f);
	RecordAudit(TEXT("SYSTEM"), TEXT("Government"), TEXT("UpdateApproval"), static_cast<int32>(Office),
		FString::Printf(TEXT("Delta=%.3f New=%.3f Reason=%s"), Delta, Holder->ApprovalRating, *Reason));
	return true;
}

int32 UCountyJusticeAndElectionsSubsystem::ScheduleElection(
	ECountyElectionOffice Office,
	ECountyElectionTallyMode TallyMode,
	int64 NominationCloseSeconds,
	int64 VotingOpenSeconds,
	int64 VotingCloseSeconds,
	int64 Seed,
	bool bSpecialElection)
{
	FCountyElectionContest Contest;
	Contest.ElectionId = NextElectionId++;
	Contest.Office = Office;
	Contest.Phase = ECountyElectionPhase::NominationOpen;
	Contest.TallyMode = TallyMode;
	Contest.bSpecialElection = bSpecialElection;
	Contest.NominationCloseSeconds = NominationCloseSeconds;
	Contest.VotingOpenSeconds = VotingOpenSeconds;
	Contest.VotingCloseSeconds = VotingCloseSeconds;
	Contest.ElectionSeed = Seed;

	Elections.Add(Contest.ElectionId, Contest);
	RecordAudit(TEXT("CLERK"), TEXT("Elections"), TEXT("ScheduleElection"), Contest.ElectionId,
		FString::Printf(TEXT("Office=%d Mode=%d Special=%d"), static_cast<int32>(Office), static_cast<int32>(TallyMode), bSpecialElection ? 1 : 0));
	return Contest.ElectionId;
}

int32 UCountyJusticeAndElectionsSubsystem::FileCandidate(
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
	FString& OutRejectionReason)
{
	FCountyElectionContest* Contest = Elections.Find(ElectionId);
	if (!Contest || Contest->Phase != ECountyElectionPhase::NominationOpen)
	{
		OutRejectionReason = TEXT("Nomination window is not open for this election");
		return 0;
	}
	if (ActorId.IsEmpty() || DisplayName.IsEmpty())
	{
		OutRejectionReason = TEXT("Candidate identity fields are required");
		return 0;
	}
	if (bHasDisqualifyingFelony)
	{
		OutRejectionReason = TEXT("Disqualifying felony conviction on record");
		return 0;
	}
	if (ResidencyHours < KCountyMinResidencyHours)
	{
		OutRejectionReason = FString::Printf(TEXT("Residency requirement not met (%d / %d hours)"), ResidencyHours, KCountyMinResidencyHours);
		return 0;
	}
	if (FilingFeeCents < KCountyMinFilingFeeCents)
	{
		OutRejectionReason = FString::Printf(TEXT("Filing fee below minimum (%lld / %lld cents)"), FilingFeeCents, KCountyMinFilingFeeCents);
		return 0;
	}

	// Reject duplicate filing in the same contest.
	for (int32 ExistingId : Contest->CandidateIds)
	{
		if (const FCountyElectionCandidate* Existing = Candidates.Find(ExistingId))
		{
			if (Existing->ActorId.Equals(ActorId, ESearchCase::CaseSensitive))
			{
				OutRejectionReason = TEXT("Candidate already filed in this contest");
				return 0;
			}
		}
	}

	FCountyElectionCandidate Cand;
	Cand.CandidateId = NextCandidateId++;
	Cand.ActorId = ActorId;
	Cand.DisplayName = DisplayName;
	Cand.PartyOrSlate = PartyOrSlate;
	Cand.Office = Contest->Office;
	Cand.HomeDistrict = HomeDistrict;
	Cand.ResidencyHours = ResidencyHours;
	Cand.bHasDisqualifyingFelony = false;
	Cand.FilingFeePaidCents = FilingFeeCents;
	Cand.CampaignFundsCents = FilingFeeCents; // Seed budget starts from fee refund-match or initial deposit
	Cand.Platform = Platform;
	Cand.Slogan = Slogan;

	if (const FCountyElectionOfficeHolder* Holder = OfficeHolders.Find(Contest->Office))
	{
		if (Holder->ActorId.Equals(ActorId, ESearchCase::CaseSensitive))
		{
			Cand.bIncumbent = true;
			Cand.ApprovalRating = Holder->ApprovalRating;
		}
	}

	Candidates.Add(Cand.CandidateId, Cand);
	Contest->CandidateIds.Add(Cand.CandidateId);
	AdjustCountyTreasuryCents(FilingFeeCents, FString::Printf(TEXT("Election filing fee Candidate %d"), Cand.CandidateId));
	OutRejectionReason.Empty();
	RecordAudit(ActorId, TEXT("Elections"), TEXT("FileCandidate"), Cand.CandidateId, DisplayName);
	return Cand.CandidateId;
}

bool UCountyJusticeAndElectionsSubsystem::RecordCampaignDonation(int32 CandidateId, const FString& DonorId, int64 AmountCents)
{
	FCountyElectionCandidate* Cand = Candidates.Find(CandidateId);
	if (!Cand || DonorId.IsEmpty() || AmountCents <= 0 || AmountCents > KCountyMaxCampaignDonationCents)
	{
		return false;
	}
	Cand->CampaignFundsCents += AmountCents;
	RecordAudit(DonorId, TEXT("Campaign"), TEXT("Donation"), CandidateId,
		FString::Printf(TEXT("Amount=%lld cents Balance=%lld cents"), AmountCents, Cand->CampaignFundsCents));
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::HostCampaignRally(int32 CandidateId, ECountyElectionDistrict District, int64 CostCents, float SpeechQuality01)
{
	FCountyElectionCandidate* Cand = Candidates.Find(CandidateId);
	if (!Cand || CostCents < 0)
	{
		return false;
	}
	if (Cand->CampaignFundsCents < CostCents || (Cand->CampaignSpentCents + CostCents) > Cand->SpendingCapCents)
	{
		return false;
	}

	Cand->CampaignFundsCents -= CostCents;
	Cand->CampaignSpentCents += CostCents;
	++Cand->RalliesHeld;
	const float Quality = FMath::Clamp(SpeechQuality01, 0.0f, 1.0f);
	const float HomeBonus = (District == Cand->HomeDistrict) ? 0.02f : 0.01f;
	Cand->MomentumBonus = FMath::Clamp(Cand->MomentumBonus + Quality * 0.06f + HomeBonus, -0.30f, 0.45f);
	Cand->ApprovalRating = FMath::Clamp(Cand->ApprovalRating + (Quality - 0.35f) * 0.04f, 0.05f, 0.98f);
	RecordAudit(Cand->ActorId, TEXT("Campaign"), TEXT("HostRally"), CandidateId,
		FString::Printf(TEXT("District=%d Cost=%lld cents Momentum=%.3f"), static_cast<int32>(District), CostCents, Cand->MomentumBonus));
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::RunCandidateDebate(int32 ElectionId, int64 DebateSeed, int32& OutWinnerCandidateId)
{
	FCountyElectionContest* Contest = Elections.Find(ElectionId);
	if (!Contest || Contest->CandidateIds.Num() < 2)
	{
		return false;
	}
	Contest->Phase = ECountyElectionPhase::Campaigning;

	FRandomStream Rng(static_cast<int32>(DebateSeed ^ 0x19B5A2D1));
	float BestScore = -10.0f;
	OutWinnerCandidateId = 0;

	for (int32 CandId : Contest->CandidateIds)
	{
		FCountyElectionCandidate* Cand = Candidates.Find(CandId);
		if (!Cand)
		{
			continue;
		}
		const float Score = Cand->CharismaScore * 0.45f + Cand->ApprovalRating * 0.30f + Rng.FRandRange(0.0f, 0.35f);
		if (Score > BestScore)
		{
			BestScore = Score;
			OutWinnerCandidateId = CandId;
		}
	}

	if (FCountyElectionCandidate* Winner = Candidates.Find(OutWinnerCandidateId))
	{
		++Winner->DebatesWon;
		Winner->MomentumBonus = FMath::Clamp(Winner->MomentumBonus + 0.08f, -0.30f, 0.45f);
		Winner->ApprovalRating = FMath::Clamp(Winner->ApprovalRating + 0.03f, 0.05f, 0.98f);
	}
	RecordAudit(TEXT("MODERATOR"), TEXT("Campaign"), TEXT("RunDebate"), ElectionId,
		FString::Printf(TEXT("Winner=%d"), OutWinnerCandidateId));
	return OutWinnerCandidateId != 0;
}

bool UCountyJusticeAndElectionsSubsystem::OpenElectionVoting(int32 ElectionId)
{
	FCountyElectionContest* Contest = Elections.Find(ElectionId);
	if (!Contest || Contest->CandidateIds.Num() == 0)
	{
		return false;
	}
	Contest->Phase = ECountyElectionPhase::VotingOpen;
	RecordAudit(TEXT("CLERK"), TEXT("Elections"), TEXT("OpenVoting"), ElectionId, TEXT("Voting window opened"));
	return true;
}

void UCountyJusticeAndElectionsSubsystem::DeduplicateAndStoreBallot(FCountyElectionContest& Contest, const FCountyElectionBallot& Ballot)
{
	for (FCountyElectionBallot& Existing : Contest.Ballots)
	{
		if (Existing.VoterId.Equals(Ballot.VoterId, ESearchCase::CaseSensitive))
		{
			Existing = Ballot; // Revisable until voting closes (LAW-08.2)
			return;
		}
	}
	Contest.Ballots.Add(Ballot);
}

bool UCountyJusticeAndElectionsSubsystem::CastBallot(int32 ElectionId, const FString& VoterId, ECountyElectionDistrict District, const TArray<int32>& RankedCandidateIds)
{
	FCountyElectionContest* Contest = Elections.Find(ElectionId);
	if (!Contest || (Contest->Phase != ECountyElectionPhase::VotingOpen && Contest->Phase != ECountyElectionPhase::RunoffVoting))
	{
		return false;
	}
	if (VoterId.IsEmpty() || RankedCandidateIds.Num() == 0)
	{
		return false;
	}

	const TArray<int32>& LegalCandidates = (Contest->Phase == ECountyElectionPhase::RunoffVoting)
		? Contest->RunoffCandidateIds
		: Contest->CandidateIds;

	TArray<int32> Filtered;
	for (int32 CandId : RankedCandidateIds)
	{
		if (LegalCandidates.Contains(CandId) && !Filtered.Contains(CandId))
		{
			Filtered.Add(CandId);
		}
	}
	if (Filtered.Num() == 0)
	{
		return false;
	}

	FCountyElectionBallot Ballot;
	Ballot.VoterId = VoterId;
	Ballot.District = District;
	Ballot.Weight = 1;
	Ballot.RankedCandidateIds = Filtered;
	Ballot.CastAtSeconds = SimClockSeconds;
	DeduplicateAndStoreBallot(*Contest, Ballot);
	return true;
}

float UCountyJusticeAndElectionsSubsystem::EvaluateCandidateDistrictAffinity(
	const FCountyElectionCandidate& Candidate,
	const FCountyElectionDistrictProfile& District,
	float EconomicHealth01)
{
	float PolicyDot = 0.0f;
	int32 AxesCount = 0;
	for (const TPair<ECountyElectionPolicyAxis, float>& DistPair : District.PolicyLeanings)
	{
		if (const float* CandPos = Candidate.Platform.Find(DistPair.Key))
		{
			const float Diff = FMath::Abs(*CandPos - DistPair.Value);
			PolicyDot += (1.0f - FMath::Clamp(Diff * 0.5f, 0.0f, 1.0f));
			++AxesCount;
		}
	}
	const float PolicyAlign = (AxesCount > 0) ? (PolicyDot / static_cast<float>(AxesCount)) : 0.50f;
	const float EconFactor = Candidate.bIncumbent
		? ((EconomicHealth01 - 0.50f) * District.EconomicSensitivity * 0.45f)
		: ((0.50f - EconomicHealth01) * District.EconomicSensitivity * 0.25f);
	const float HomeDistrictBonus = (Candidate.HomeDistrict == District.District) ? 0.08f : 0.0f;
	const float SpendBoost = FMath::Clamp(static_cast<float>(Candidate.CampaignSpentCents) / 10000000.0f, 0.0f, 0.12f);

	return FMath::Clamp(
		PolicyAlign * 0.48f
		+ Candidate.ApprovalRating * 0.22f
		+ Candidate.CharismaScore * 0.12f
		+ Candidate.MomentumBonus * 0.25f
		+ EconFactor
		+ HomeDistrictBonus
		+ SpendBoost,
		0.05f,
		1.50f);
}

int32 UCountyJusticeAndElectionsSubsystem::SimulateDistrictVotes(int32 ElectionId, float EconomicHealth01)
{
	FCountyElectionContest* Contest = Elections.Find(ElectionId);
	if (!Contest || (Contest->Phase != ECountyElectionPhase::VotingOpen && Contest->Phase != ECountyElectionPhase::RunoffVoting))
	{
		return 0;
	}
	const TArray<int32>& ActiveIds = (Contest->Phase == ECountyElectionPhase::RunoffVoting)
		? Contest->RunoffCandidateIds
		: Contest->CandidateIds;
	if (ActiveIds.Num() == 0)
	{
		return 0;
	}

	FRandomStream Rng(static_cast<int32>(Contest->ElectionSeed ^ 0x41C64E6D));
	int32 TotalCast = 0;

	for (const FCountyElectionDistrictProfile& Dist : DistrictProfiles)
	{
		const float TurnoutJitter = Rng.FRandRange(-0.04f, 0.04f);
		const int32 VotesInDistrict = FMath::Max(8, FMath::RoundToInt(static_cast<float>(Dist.RegisteredVoters) * FMath::Clamp(Dist.BaseTurnoutRate + TurnoutJitter, 0.15f, 0.92f) * 0.05f));

		TArray<TPair<int32, float>> Affinities;
		for (int32 CandId : ActiveIds)
		{
			if (const FCountyElectionCandidate* Cand = Candidates.Find(CandId))
			{
				const float Aff = EvaluateCandidateDistrictAffinity(*Cand, Dist, FMath::Clamp(EconomicHealth01, 0.0f, 1.0f));
				Affinities.Add(TPair<int32, float>(CandId, Aff));
			}
		}

		for (int32 VIdx = 0; VIdx < VotesInDistrict; ++VIdx)
		{
			// Order preferences with slight deterministic voter variance (supports IRV naturally).
			TArray<TPair<int32, float>> Scored = Affinities;
			for (TPair<int32, float>& Entry : Scored)
			{
				Entry.Value += Rng.FRandRange(-Dist.SwingPropensity * 0.45f, Dist.SwingPropensity * 0.45f);
			}
			Scored.Sort([](const TPair<int32, float>& A, const TPair<int32, float>& B)
			{
				return A.Value > B.Value;
			});

			TArray<int32> Ranked;
			for (const TPair<int32, float>& Entry : Scored)
			{
				Ranked.Add(Entry.Key);
			}

			const FString SimVoterId = FString::Printf(TEXT("SIM_D%d_V%d"), static_cast<int32>(Dist.District), VIdx);
			if (CastBallot(ElectionId, SimVoterId, Dist.District, Ranked))
			{
				++TotalCast;
			}
		}
	}

	return TotalCast;
}

FCountyElectionTallyResult UCountyJusticeAndElectionsSubsystem::TallyPlurality(
	const TArray<int32>& CandidateIds,
	const TArray<FCountyElectionBallot>& Ballots,
	int64 TieBreakSeed,
	bool bRequireMajorityForWinner)
{
	FCountyElectionTallyResult Result;
	Result.Mode = ECountyElectionTallyMode::Plurality;
	Result.TotalBallots = Ballots.Num();

	FCountyElectionTallyRound Round1;
	Round1.RoundNumber = 1;
	for (int32 CandId : CandidateIds)
	{
		Round1.CandidateVotes.Add(CandId, 0);
	}

	TSet<int32> ValidSet(CandidateIds);
	for (const FCountyElectionBallot& B : Ballots)
	{
		const int32 Choice = GetTopActivePreference(B, ValidSet);
		if (Choice != 0)
		{
			Round1.CandidateVotes[Choice] += FMath::Max(1, B.Weight);
			Result.ValidVotes += FMath::Max(1, B.Weight);
		}
		else
		{
			Round1.ExhaustedBallots += FMath::Max(1, B.Weight);
		}
	}

	Result.FinalVotes = Round1.CandidateVotes;
	Result.Rounds.Add(Round1);

	TArray<TPair<int32, int32>> Sorted;
	for (const TPair<int32, int32>& Pair : Round1.CandidateVotes)
	{
		Sorted.Add(Pair);
	}
	Sorted.Sort([](const TPair<int32, int32>& A, const TPair<int32, int32>& B)
	{
		if (A.Value != B.Value)
		{
			return A.Value > B.Value;
		}
		return A.Key < B.Key;
	});

	if (Sorted.Num() == 0)
	{
		return Result;
	}

	const int32 TopVotes = Sorted[0].Value;
	TArray<int32> TiedTop;
	for (const TPair<int32, int32>& Pair : Sorted)
	{
		if (Pair.Value == TopVotes)
		{
			TiedTop.Add(Pair.Key);
		}
	}

	if (TiedTop.Num() > 1)
	{
		Result.bTieBreakUsed = true;
		Result.WinnerCandidateId = PickDeterministicTieWinner(TiedTop, TieBreakSeed);
		for (int32 Id : TiedTop)
		{
			if (Id != Result.WinnerCandidateId)
			{
				Result.RunnerUpCandidateId = Id;
				break;
			}
		}
	}
	else
	{
		Result.WinnerCandidateId = Sorted[0].Key;
		if (Sorted.Num() > 1)
		{
			Result.RunnerUpCandidateId = Sorted[1].Key;
		}
	}

	Result.bMajorityAchieved = (Result.ValidVotes > 0) && (TopVotes * 2 > Result.ValidVotes);
	if (bRequireMajorityForWinner && !Result.bMajorityAchieved && Sorted.Num() >= 2)
	{
		Result.bRunoffRequired = true;
	}
	return Result;
}

FCountyElectionTallyResult UCountyJusticeAndElectionsSubsystem::TallyRankedChoiceIRV(
	const TArray<int32>& CandidateIds,
	const TArray<FCountyElectionBallot>& Ballots,
	int64 TieBreakSeed)
{
	FCountyElectionTallyResult Result;
	Result.Mode = ECountyElectionTallyMode::RankedChoice;
	Result.TotalBallots = Ballots.Num();

	TSet<int32> ActiveSet(CandidateIds);
	int32 RoundNum = 1;

	while (ActiveSet.Num() > 0)
	{
		FCountyElectionTallyRound Round;
		Round.RoundNumber = RoundNum++;
		for (int32 CandId : ActiveSet)
		{
			Round.CandidateVotes.Add(CandId, 0);
		}

		int32 ActiveVotes = 0;
		for (const FCountyElectionBallot& B : Ballots)
		{
			const int32 Choice = GetTopActivePreference(B, ActiveSet);
			const int32 W = FMath::Max(1, B.Weight);
			if (Choice != 0)
			{
				Round.CandidateVotes[Choice] += W;
				ActiveVotes += W;
			}
			else
			{
				Round.ExhaustedBallots += W;
			}
		}

		TArray<TPair<int32, int32>> Sorted;
		for (const TPair<int32, int32>& Pair : Round.CandidateVotes)
		{
			Sorted.Add(Pair);
		}
		Sorted.Sort([](const TPair<int32, int32>& A, const TPair<int32, int32>& B)
		{
			if (A.Value != B.Value)
			{
				return A.Value > B.Value;
			}
			return A.Key < B.Key;
		});

		const int32 TopVotes = Sorted[0].Value;
		if (ActiveVotes > 0 && TopVotes * 2 > ActiveVotes)
		{
			Result.WinnerCandidateId = Sorted[0].Key;
			Result.RunnerUpCandidateId = (Sorted.Num() > 1) ? Sorted[1].Key : 0;
			Result.ValidVotes = ActiveVotes;
			Result.bMajorityAchieved = true;
			Result.FinalVotes = Round.CandidateVotes;
			Result.Rounds.Add(Round);
			return Result;
		}

		if (ActiveSet.Num() <= 2)
		{
			Result.ValidVotes = ActiveVotes;
			Result.FinalVotes = Round.CandidateVotes;
			if (Sorted.Num() == 2 && Sorted[0].Value == Sorted[1].Value)
			{
				Result.bTieBreakUsed = true;
				TArray<int32> Tied;
				Tied.Add(Sorted[0].Key);
				Tied.Add(Sorted[1].Key);
				Result.WinnerCandidateId = PickDeterministicTieWinner(Tied, TieBreakSeed);
				Result.RunnerUpCandidateId = (Result.WinnerCandidateId == Sorted[0].Key) ? Sorted[1].Key : Sorted[0].Key;
			}
			else
			{
				Result.WinnerCandidateId = Sorted[0].Key;
				Result.RunnerUpCandidateId = (Sorted.Num() > 1) ? Sorted[1].Key : 0;
			}
			Result.bMajorityAchieved = (ActiveVotes > 0) && (Round.CandidateVotes[Result.WinnerCandidateId] * 2 > ActiveVotes);
			Result.Rounds.Add(Round);
			return Result;
		}

		// Eliminate lowest vote-getter (deterministic tie-break if tied for last).
		const int32 LowestVotes = Sorted.Last().Value;
		TArray<int32> TiedLowest;
		for (const TPair<int32, int32>& Pair : Sorted)
		{
			if (Pair.Value == LowestVotes)
			{
				TiedLowest.Add(Pair.Key);
			}
		}
		const int32 Eliminated = (TiedLowest.Num() > 1)
			? PickDeterministicTieWinner(TiedLowest, TieBreakSeed + RoundNum)
			: TiedLowest[0];

		Round.EliminatedCandidateId = Eliminated;
		Result.Rounds.Add(Round);
		ActiveSet.Remove(Eliminated);
	}

	return Result;
}

bool UCountyJusticeAndElectionsSubsystem::CertifyOrAdvanceElection(int32 ElectionId, FCountyElectionTallyResult& OutResult)
{
	FCountyElectionContest* Contest = Elections.Find(ElectionId);
	if (!Contest || Contest->CandidateIds.Num() == 0)
	{
		return false;
	}

	Contest->Phase = ECountyElectionPhase::Counting;
	if (Contest->TallyMode == ECountyElectionTallyMode::RankedChoice)
	{
		OutResult = TallyRankedChoiceIRV(Contest->CandidateIds, Contest->Ballots, Contest->ElectionSeed);
	}
	else
	{
		OutResult = TallyPlurality(Contest->CandidateIds, Contest->Ballots, Contest->ElectionSeed, true);
	}
	Contest->Result = OutResult;

	if (OutResult.bRunoffRequired && OutResult.WinnerCandidateId != 0 && OutResult.RunnerUpCandidateId != 0)
	{
		Contest->Phase = ECountyElectionPhase::RunoffRequired;
		Contest->RunoffCandidateIds.Empty();
		Contest->RunoffCandidateIds.Add(OutResult.WinnerCandidateId);
		Contest->RunoffCandidateIds.Add(OutResult.RunnerUpCandidateId);
		RecordAudit(TEXT("CLERK"), TEXT("Elections"), TEXT("RunoffTriggered"), ElectionId,
			FString::Printf(TEXT("Top2=%d,%d"), OutResult.WinnerCandidateId, OutResult.RunnerUpCandidateId));
		return true;
	}

	Contest->Phase = ECountyElectionPhase::Certified;
	if (const FCountyElectionCandidate* Winner = Candidates.Find(OutResult.WinnerCandidateId))
	{
		FCountyElectionOfficeHolder NewHolder;
		NewHolder.Office = Contest->Office;
		NewHolder.ActorId = Winner->ActorId;
		NewHolder.DisplayName = Winner->DisplayName;
		NewHolder.bIsNPC = Winner->ActorId.StartsWith(TEXT("NPC_"));
		NewHolder.bInterimAppointment = false;
		NewHolder.ApprovalRating = Winner->ApprovalRating;
		NewHolder.TermStartSeconds = SimClockSeconds;
		NewHolder.TermEndSeconds = SimClockSeconds + KCountyDefaultTermSeconds;
		NewHolder.SalaryPerDayCents = (Contest->Office == ECountyElectionOffice::Mayor || Contest->Office == ECountyElectionOffice::CountyJudge) ? 12000 : 8000;
		OfficeHolders.Add(Contest->Office, NewHolder);
	}
	OnElectionCertified.Broadcast(ElectionId, Contest->Office);
	RecordAudit(TEXT("CLERK"), TEXT("Elections"), TEXT("CertifyElection"), ElectionId,
		FString::Printf(TEXT("Winner=%d Ballots=%d Majority=%d"), OutResult.WinnerCandidateId, OutResult.TotalBallots, OutResult.bMajorityAchieved ? 1 : 0));
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::ResolveRunoffElection(int32 ElectionId, float EconomicHealth01, FCountyElectionTallyResult& OutResult)
{
	FCountyElectionContest* Contest = Elections.Find(ElectionId);
	if (!Contest || Contest->Phase != ECountyElectionPhase::RunoffRequired || Contest->RunoffCandidateIds.Num() != 2)
	{
		return false;
	}

	Contest->Ballots.Empty();
	Contest->Phase = ECountyElectionPhase::RunoffVoting;
	SimulateDistrictVotes(ElectionId, EconomicHealth01);

	OutResult = TallyPlurality(Contest->RunoffCandidateIds, Contest->Ballots, Contest->ElectionSeed + 99, false);
	Contest->Result = OutResult;
	Contest->Phase = ECountyElectionPhase::Certified;

	if (const FCountyElectionCandidate* Winner = Candidates.Find(OutResult.WinnerCandidateId))
	{
		FCountyElectionOfficeHolder NewHolder;
		NewHolder.Office = Contest->Office;
		NewHolder.ActorId = Winner->ActorId;
		NewHolder.DisplayName = Winner->DisplayName;
		NewHolder.bIsNPC = Winner->ActorId.StartsWith(TEXT("NPC_"));
		NewHolder.bInterimAppointment = false;
		NewHolder.ApprovalRating = Winner->ApprovalRating;
		NewHolder.TermStartSeconds = SimClockSeconds;
		NewHolder.TermEndSeconds = SimClockSeconds + KCountyDefaultTermSeconds;
		NewHolder.SalaryPerDayCents = (Contest->Office == ECountyElectionOffice::Mayor || Contest->Office == ECountyElectionOffice::CountyJudge) ? 12000 : 8000;
		OfficeHolders.Add(Contest->Office, NewHolder);
	}

	OnElectionCertified.Broadcast(ElectionId, Contest->Office);
	RecordAudit(TEXT("CLERK"), TEXT("Elections"), TEXT("CertifyRunoff"), ElectionId,
		FString::Printf(TEXT("Winner=%d Ballots=%d"), OutResult.WinnerCandidateId, OutResult.TotalBallots));
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::GetElection(int32 ElectionId, FCountyElectionContest& OutContest) const
{
	if (const FCountyElectionContest* Found = Elections.Find(ElectionId))
	{
		OutContest = *Found;
		return true;
	}
	return false;
}

bool UCountyJusticeAndElectionsSubsystem::GetCandidate(int32 CandidateId, FCountyElectionCandidate& OutCandidate) const
{
	if (const FCountyElectionCandidate* Found = Candidates.Find(CandidateId))
	{
		OutCandidate = *Found;
		return true;
	}
	return false;
}

// ============================================================================
// Legislation & Ordinances
// ============================================================================

int64 UCountyJusticeAndElectionsSubsystem::GetCurrentOrdinanceValue(const FCountyOrdinancePolicySnapshot& Policy, ECountyOrdinanceType Type) const
{
	switch (Type)
	{
	case ECountyOrdinanceType::SalesTax:            return Policy.SalesTaxBasisPoints;
	case ECountyOrdinanceType::FuelTax:             return Policy.FuelTaxCentsPerGallon;
	case ECountyOrdinanceType::BusinessLicenseFee:  return Policy.BusinessLicenseFeeCents;
	case ECountyOrdinanceType::SpeedLimit:          return Policy.DefaultSpeedLimitMPH;
	case ECountyOrdinanceType::Curfew:              return Policy.CurfewHour;
	case ECountyOrdinanceType::GreenEnergySubsidy:  return Policy.GreenEnergySubsidyCents;
	case ECountyOrdinanceType::RestrictedOpsPolicy: return Policy.RestrictedOpsTier;
	case ECountyOrdinanceType::ParkingFee:          return Policy.ParkingFeeCentsPerHour;
	case ECountyOrdinanceType::ZoningRule:          return Policy.ZoningDensityTier;
	case ECountyOrdinanceType::PublicSafetyBudget:  return Policy.PublicSafetyBudgetCents;
	default:                                        return 0;
	}
}

void UCountyJusticeAndElectionsSubsystem::ApplyOrdinanceValueToPolicy(FCountyOrdinancePolicySnapshot& Policy, ECountyOrdinanceType Type, int64 Value)
{
	switch (Type)
	{
	case ECountyOrdinanceType::SalesTax:            Policy.SalesTaxBasisPoints = Value; break;
	case ECountyOrdinanceType::FuelTax:             Policy.FuelTaxCentsPerGallon = Value; break;
	case ECountyOrdinanceType::BusinessLicenseFee:  Policy.BusinessLicenseFeeCents = Value; break;
	case ECountyOrdinanceType::SpeedLimit:          Policy.DefaultSpeedLimitMPH = Value; break;
	case ECountyOrdinanceType::Curfew:              Policy.CurfewHour = Value; break;
	case ECountyOrdinanceType::GreenEnergySubsidy:  Policy.GreenEnergySubsidyCents = Value; break;
	case ECountyOrdinanceType::RestrictedOpsPolicy: Policy.RestrictedOpsTier = Value; break;
	case ECountyOrdinanceType::ParkingFee:          Policy.ParkingFeeCentsPerHour = Value; break;
	case ECountyOrdinanceType::ZoningRule:          Policy.ZoningDensityTier = Value; break;
	case ECountyOrdinanceType::PublicSafetyBudget:  Policy.PublicSafetyBudgetCents = Value; break;
	default: break;
	}
}

bool UCountyJusticeAndElectionsSubsystem::ValidateOrdinanceBounds(
	ECountyOrdinanceType OrdinanceType,
	int64 ProposedValue,
	bool bRetroactiveAttempt,
	bool bTargetsSpecificIndividual,
	FString& OutReason)
{
	if (bRetroactiveAttempt)
	{
		OutReason = TEXT("Charter violation: retroactive laws are prohibited");
		return false;
	}
	if (bTargetsSpecificIndividual)
	{
		OutReason = TEXT("Charter violation: bills of attainder targeting a specific individual are prohibited");
		return false;
	}

	switch (OrdinanceType)
	{
	case ECountyOrdinanceType::SalesTax:
		if (ProposedValue < 0 || ProposedValue > 1200)
		{
			OutReason = TEXT("Sales tax must be within 0..1200 basis points (0%..12%)");
			return false;
		}
		break;
	case ECountyOrdinanceType::FuelTax:
		if (ProposedValue < 0 || ProposedValue > 150)
		{
			OutReason = TEXT("Fuel tax must be within 0..150 cents per gallon");
			return false;
		}
		break;
	case ECountyOrdinanceType::BusinessLicenseFee:
		if (ProposedValue < 0 || ProposedValue > 500000)
		{
			OutReason = TEXT("Business license fee must be within $0..$5,000");
			return false;
		}
		break;
	case ECountyOrdinanceType::SpeedLimit:
		if (ProposedValue < 15 || ProposedValue > 75)
		{
			OutReason = TEXT("Default speed limit must be within 15..75 MPH");
			return false;
		}
		break;
	case ECountyOrdinanceType::Curfew:
		if (ProposedValue < 0 || ProposedValue > 23)
		{
			OutReason = TEXT("Curfew hour must be 0 (none) or 1..23");
			return false;
		}
		break;
	case ECountyOrdinanceType::GreenEnergySubsidy:
		if (ProposedValue < 0 || ProposedValue > 100000000LL)
		{
			OutReason = TEXT("Green energy subsidy must be within $0..$1,000,000/mo");
			return false;
		}
		break;
	case ECountyOrdinanceType::RestrictedOpsPolicy:
		if (ProposedValue < 0 || ProposedValue > 3)
		{
			OutReason = TEXT("Restricted operations policy tier must be 0..3");
			return false;
		}
		break;
	case ECountyOrdinanceType::ParkingFee:
		if (ProposedValue < 0 || ProposedValue > 2500)
		{
			OutReason = TEXT("Parking fee must be within $0..$25/hr");
			return false;
		}
		break;
	case ECountyOrdinanceType::ZoningRule:
		if (ProposedValue < 1 || ProposedValue > 5)
		{
			OutReason = TEXT("Zoning density tier must be 1..5");
			return false;
		}
		break;
	case ECountyOrdinanceType::PublicSafetyBudget:
		if (ProposedValue < 10000000LL || ProposedValue > 200000000LL)
		{
			OutReason = TEXT("Public safety budget must be within $100,000..$2,000,000/mo");
			return false;
		}
		break;
	default:
		OutReason = TEXT("Unknown ordinance type");
		return false;
	}

	OutReason = TEXT("Valid: complies with county charter and numeric bounds");
	return true;
}

int64 UCountyJusticeAndElectionsSubsystem::EstimateOrdinanceMonthlyFiscalDeltaCents(
	ECountyOrdinanceType OrdinanceType,
	int64 PreviousValue,
	int64 ProposedValue)
{
	const int64 Diff = ProposedValue - PreviousValue;
	switch (OrdinanceType)
	{
	case ECountyOrdinanceType::SalesTax:            return Diff * 250000LL;   // ~$2,500/mo per bps
	case ECountyOrdinanceType::FuelTax:             return Diff * 1200000LL;  // ~$12,000/mo per cent/gal
	case ECountyOrdinanceType::BusinessLicenseFee:  return Diff * 120LL;      // ~120 county businesses
	case ECountyOrdinanceType::ParkingFee:          return Diff * 4500LL;     // ~4,500 metered hours/mo
	case ECountyOrdinanceType::GreenEnergySubsidy:  return -Diff;             // direct monthly outflow
	case ECountyOrdinanceType::PublicSafetyBudget:  return -Diff;             // direct monthly outflow
	default:                                        return 0;
	}
}

int32 UCountyJusticeAndElectionsSubsystem::DraftOrdinanceBill(
	const FString& Title,
	const FString& Summary,
	ECountyOrdinanceType OrdinanceType,
	const FString& SponsorActorId,
	int64 ProposedValue,
	bool bRetroactiveAttempt,
	bool bTargetsSpecificIndividual)
{
	if (Title.IsEmpty() || SponsorActorId.IsEmpty())
	{
		return 0;
	}

	FCountyOrdinanceBill Bill;
	Bill.BillId = NextBillId++;
	Bill.Title = Title;
	Bill.Summary = Summary;
	Bill.OrdinanceType = OrdinanceType;
	Bill.Status = ECountyOrdinanceStatus::Draft;
	Bill.SponsorActorId = SponsorActorId;
	Bill.PreviousValue = GetCurrentOrdinanceValue(ActivePolicy, OrdinanceType);
	Bill.ProposedValue = ProposedValue;
	Bill.EstimatedMonthlyFiscalDeltaCents = EstimateOrdinanceMonthlyFiscalDeltaCents(OrdinanceType, Bill.PreviousValue, ProposedValue);
	Bill.bRetroactiveAttempt = bRetroactiveAttempt;
	Bill.bTargetsSpecificIndividual = bTargetsSpecificIndividual;
	Bill.BaseLawVersion = ActivePolicy.LawVersion;
	Bill.CreatedAtSeconds = SimClockSeconds;

	OrdinanceBills.Add(Bill.BillId, Bill);
	RecordAudit(SponsorActorId, TEXT("Legislation"), TEXT("DraftBill"), Bill.BillId, Title);
	return Bill.BillId;
}

bool UCountyJusticeAndElectionsSubsystem::ValidateOrdinanceBill(int32 BillId, FString& OutValidationMessage)
{
	FCountyOrdinanceBill* Bill = OrdinanceBills.Find(BillId);
	if (!Bill || Bill->Status != ECountyOrdinanceStatus::Draft)
	{
		OutValidationMessage = TEXT("Bill not found or not in Draft state");
		return false;
	}
	const bool bValid = ValidateOrdinanceBounds(
		Bill->OrdinanceType,
		Bill->ProposedValue,
		Bill->bRetroactiveAttempt,
		Bill->bTargetsSpecificIndividual,
		OutValidationMessage);

	Bill->ValidationMessage = OutValidationMessage;
	Bill->Status = bValid ? ECountyOrdinanceStatus::Validated : ECountyOrdinanceStatus::Rejected;
	RecordAudit(TEXT("CLERK"), TEXT("Legislation"), bValid ? TEXT("ValidateBillPass") : TEXT("ValidateBillFail"), BillId, OutValidationMessage);
	return bValid;
}

bool UCountyJusticeAndElectionsSubsystem::AdvanceBillToPublicComment(int32 BillId)
{
	FCountyOrdinanceBill* Bill = OrdinanceBills.Find(BillId);
	if (!Bill || Bill->Status != ECountyOrdinanceStatus::Validated)
	{
		return false;
	}
	Bill->Status = ECountyOrdinanceStatus::PublicComment;
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::RecordPublicComment(int32 BillId, const FString& CitizenId, const FString& CommentText)
{
	FCountyOrdinanceBill* Bill = OrdinanceBills.Find(BillId);
	if (!Bill || Bill->Status != ECountyOrdinanceStatus::PublicComment || CitizenId.IsEmpty())
	{
		return false;
	}
	++Bill->PublicCommentsCount;
	RecordAudit(CitizenId, TEXT("Legislation"), TEXT("PublicComment"), BillId, CommentText);
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::OpenBillForCouncilVote(int32 BillId)
{
	FCountyOrdinanceBill* Bill = OrdinanceBills.Find(BillId);
	if (!Bill || (Bill->Status != ECountyOrdinanceStatus::Validated && Bill->Status != ECountyOrdinanceStatus::PublicComment))
	{
		return false;
	}
	Bill->Status = ECountyOrdinanceStatus::CouncilVote;
	Bill->CouncilVotes.Empty();
	Bill->Ayes = 0;
	Bill->Nays = 0;
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::CastCouncilVote(int32 BillId, ECountyElectionOffice CouncilSeat, bool bAye)
{
	FCountyOrdinanceBill* Bill = OrdinanceBills.Find(BillId);
	if (!Bill || Bill->Status != ECountyOrdinanceStatus::CouncilVote || !IsCouncilSeat(CouncilSeat))
	{
		return false;
	}
	Bill->CouncilVotes.Add(CouncilSeat, bAye);
	int32 Ayes = 0;
	int32 Nays = 0;
	for (const TPair<ECountyElectionOffice, bool>& Pair : Bill->CouncilVotes)
	{
		if (Pair.Value) { ++Ayes; } else { ++Nays; }
	}
	Bill->Ayes = Ayes;
	Bill->Nays = Nays;
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::FinalizeCouncilVote(int32 BillId)
{
	FCountyOrdinanceBill* Bill = OrdinanceBills.Find(BillId);
	if (!Bill || Bill->Status != ECountyOrdinanceStatus::CouncilVote)
	{
		return false;
	}
	// Quorum: at least 2 of 3 council seats participating; majority required to pass.
	if (Bill->CouncilVotes.Num() < 2)
	{
		Bill->Status = ECountyOrdinanceStatus::Rejected;
		Bill->ValidationMessage = TEXT("Failed quorum (fewer than 2 council seats voted)");
		return false;
	}
	if (Bill->Ayes > Bill->Nays && Bill->Ayes >= 2)
	{
		Bill->Status = ECountyOrdinanceStatus::Passed;
		RecordAudit(TEXT("COUNCIL"), TEXT("Legislation"), TEXT("BillPassed"), BillId,
			FString::Printf(TEXT("Ayes=%d Nays=%d"), Bill->Ayes, Bill->Nays));
		return true;
	}

	Bill->Status = ECountyOrdinanceStatus::Rejected;
	Bill->ValidationMessage = FString::Printf(TEXT("Rejected on council vote (%d-%d)"), Bill->Ayes, Bill->Nays);
	RecordAudit(TEXT("COUNCIL"), TEXT("Legislation"), TEXT("BillRejected"), BillId, Bill->ValidationMessage);
	return false;
}

bool UCountyJusticeAndElectionsSubsystem::ExecutiveSignOrVetoBill(int32 BillId, bool bSignApprove, const FString& Message)
{
	FCountyOrdinanceBill* Bill = OrdinanceBills.Find(BillId);
	if (!Bill || Bill->Status != ECountyOrdinanceStatus::Passed)
	{
		return false;
	}
	if (bSignApprove)
	{
		Bill->bExecutiveVetoed = false;
		Bill->Status = ECountyOrdinanceStatus::Published;
		RecordAudit(TEXT("MAYOR"), TEXT("Legislation"), TEXT("ExecutiveSign"), BillId, Message);
	}
	else
	{
		Bill->bExecutiveVetoed = true;
		Bill->Status = ECountyOrdinanceStatus::Vetoed;
		Bill->ValidationMessage = Message;
		RecordAudit(TEXT("MAYOR"), TEXT("Legislation"), TEXT("ExecutiveVeto"), BillId, Message);
	}
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::AttemptCouncilVetoOverride(int32 BillId, const TMap<ECountyElectionOffice, bool>& OverrideVotes)
{
	FCountyOrdinanceBill* Bill = OrdinanceBills.Find(BillId);
	if (!Bill || Bill->Status != ECountyOrdinanceStatus::Vetoed)
	{
		return false;
	}

	int32 Ayes = 0;
	int32 TotalValid = 0;
	for (const TPair<ECountyElectionOffice, bool>& Pair : OverrideVotes)
	{
		if (IsCouncilSeat(Pair.Key))
		{
			++TotalValid;
			if (Pair.Value) { ++Ayes; }
		}
	}

	// 2/3 supermajority required (3 of 3 unanimous, or 2 of 3 on 3-seat council meets 2/3).
	if (TotalValid >= 2 && Ayes * 3 >= TotalValid * 2 && Ayes >= 2)
	{
		Bill->bOverrideVote = true;
		Bill->Status = ECountyOrdinanceStatus::Overridden;
		RecordAudit(TEXT("COUNCIL"), TEXT("Legislation"), TEXT("VetoOverridePassed"), BillId,
			FString::Printf(TEXT("Override Ayes=%d/%d"), Ayes, TotalValid));
		return true;
	}

	Bill->ValidationMessage = FString::Printf(TEXT("Veto override failed (%d/%d)"), Ayes, TotalValid);
	RecordAudit(TEXT("COUNCIL"), TEXT("Legislation"), TEXT("VetoOverrideFailed"), BillId, Bill->ValidationMessage);
	return false;
}

bool UCountyJusticeAndElectionsSubsystem::PublishAndEnactBill(int32 BillId)
{
	FCountyOrdinanceBill* Bill = OrdinanceBills.Find(BillId);
	if (!Bill || (Bill->Status != ECountyOrdinanceStatus::Published && Bill->Status != ECountyOrdinanceStatus::Overridden))
	{
		return false;
	}

	FCountyOrdinancePolicySnapshot NextPolicy = ActivePolicy;
	NextPolicy.LawVersion = ActivePolicy.LawVersion + 1;
	ApplyOrdinanceValueToPolicy(NextPolicy, Bill->OrdinanceType, Bill->ProposedValue);
	ActivePolicy = NextPolicy;
	PolicyHistory.Add(ActivePolicy.LawVersion, ActivePolicy);

	Bill->EnactedLawVersion = ActivePolicy.LawVersion;
	Bill->EffectiveAtSeconds = SimClockSeconds;
	Bill->Status = ECountyOrdinanceStatus::Effective;

	OnOrdinanceEnacted.Broadcast(BillId, ActivePolicy.LawVersion);
	RecordAudit(TEXT("CLERK"), TEXT("Legislation"), TEXT("EnactLaw"), BillId,
		FString::Printf(TEXT("LawVersion=%d Type=%d Value=%lld"), ActivePolicy.LawVersion, static_cast<int32>(Bill->OrdinanceType), Bill->ProposedValue));
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::GetOrdinanceBill(int32 BillId, FCountyOrdinanceBill& OutBill) const
{
	if (const FCountyOrdinanceBill* Found = OrdinanceBills.Find(BillId))
	{
		OutBill = *Found;
		return true;
	}
	return false;
}

// ============================================================================
// Petitions, Recall & Impeachment
// ============================================================================

int32 UCountyJusticeAndElectionsSubsystem::ComputePetitionThreshold(int32 EligibleResidentCount)
{
	if (EligibleResidentCount <= 0)
	{
		return 0;
	}
	// LAW-08.2: max(2, ceil(0.20 * eligible)), capped at eligible count.
	const int32 TwentyPct = FMath::CeilToInt(static_cast<float>(EligibleResidentCount) * 0.20f);
	return FMath::Min(EligibleResidentCount, FMath::Max(2, TwentyPct));
}

int32 UCountyJusticeAndElectionsSubsystem::SubmitPetition(
	ECountyElectionPetitionType Type,
	ECountyElectionOffice TargetOffice,
	const FString& Title,
	const FString& Grounds,
	const FString& SponsorActorId,
	int32 EligibleHumanResidentCount,
	int64 DurationSeconds)
{
	if (Title.IsEmpty() || SponsorActorId.IsEmpty())
	{
		return 0;
	}

	FCountyElectionPetition Pet;
	Pet.PetitionId = NextPetitionId++;
	Pet.Type = Type;
	Pet.Status = ECountyElectionPetitionStatus::CollectingSignatures;
	Pet.TargetOffice = TargetOffice;
	Pet.Title = Title;
	Pet.Grounds = Grounds;
	Pet.SponsorActorId = SponsorActorId;
	Pet.RequiredSignatures = ComputePetitionThreshold(EligibleHumanResidentCount);
	Pet.SignerIds.Add(SponsorActorId);
	Pet.CreatedAtSeconds = SimClockSeconds;
	Pet.ExpiresAtSeconds = SimClockSeconds + FMath::Max<int64>(3600, DurationSeconds);

	if (Pet.RequiredSignatures > 0 && Pet.SignerIds.Num() >= Pet.RequiredSignatures)
	{
		Pet.Status = ECountyElectionPetitionStatus::Qualified;
	}

	Petitions.Add(Pet.PetitionId, Pet);
	RecordAudit(SponsorActorId, TEXT("Petitions"), TEXT("SubmitPetition"), Pet.PetitionId,
		FString::Printf(TEXT("Type=%d ReqSigs=%d"), static_cast<int32>(Type), Pet.RequiredSignatures));
	return Pet.PetitionId;
}

bool UCountyJusticeAndElectionsSubsystem::SignPetition(int32 PetitionId, const FString& SignerId)
{
	FCountyElectionPetition* Pet = Petitions.Find(PetitionId);
	if (!Pet || SignerId.IsEmpty())
	{
		return false;
	}
	if (Pet->ExpiresAtSeconds > 0 && SimClockSeconds > Pet->ExpiresAtSeconds)
	{
		Pet->Status = ECountyElectionPetitionStatus::Expired;
		return false;
	}
	if (Pet->Status != ECountyElectionPetitionStatus::CollectingSignatures && Pet->Status != ECountyElectionPetitionStatus::Qualified)
	{
		return false;
	}
	if (Pet->SignerIds.Contains(SignerId))
	{
		return false;
	}

	Pet->SignerIds.Add(SignerId);
	if (Pet->RequiredSignatures > 0 && Pet->SignerIds.Num() >= Pet->RequiredSignatures)
	{
		Pet->Status = ECountyElectionPetitionStatus::Qualified;
	}
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::ResolveImpeachmentOrRecall(int32 PetitionId, int32 CouncilConvictionVotes, bool bSpecialRecallSucceeded, int32& OutSpecialElectionId)
{
	OutSpecialElectionId = 0;
	FCountyElectionPetition* Pet = Petitions.Find(PetitionId);
	if (!Pet || Pet->Status != ECountyElectionPetitionStatus::Qualified)
	{
		return false;
	}

	Pet->Status = ECountyElectionPetitionStatus::InHearing;
	bool bRemoveOfficial = false;
	if (Pet->Type == ECountyElectionPetitionType::ImpeachmentInquiry)
	{
		// Supermajority conviction by council (3/3 or >=2/3).
		bRemoveOfficial = (CouncilConvictionVotes >= 2);
		Pet->OutcomeSummary = bRemoveOfficial ? TEXT("Impeachment conviction passed; official removed") : TEXT("Official acquitted by council");
	}
	else if (Pet->Type == ECountyElectionPetitionType::RecallOfficial)
	{
		bRemoveOfficial = bSpecialRecallSucceeded;
		Pet->OutcomeSummary = bRemoveOfficial ? TEXT("Recall approved by voters; special election scheduled") : TEXT("Recall defeated");
	}
	else
	{
		Pet->Status = ECountyElectionPetitionStatus::UpheldOrPassed;
		Pet->OutcomeSummary = TEXT("Agenda item placed before county council");
		return true;
	}

	if (!bRemoveOfficial)
	{
		Pet->Status = ECountyElectionPetitionStatus::RejectedOrFailed;
		RecordAudit(TEXT("COUNCIL"), TEXT("Petitions"), TEXT("PetitionFailed"), PetitionId, Pet->OutcomeSummary);
		return false;
	}

	// Appoint time-limited interim NPC until special election completes (LAW-08.2).
	FCountyElectionOfficeHolder Interim;
	Interim.Office = Pet->TargetOffice;
	Interim.ActorId = FString::Printf(TEXT("NPC_INTERIM_%d"), static_cast<int32>(Pet->TargetOffice));
	Interim.DisplayName = TEXT("Interim Acting Official");
	Interim.bIsNPC = true;
	Interim.bInterimAppointment = true;
	Interim.ApprovalRating = 0.50f;
	Interim.TermStartSeconds = SimClockSeconds;
	Interim.TermEndSeconds = SimClockSeconds + 7 * KCountySecondsPerDay;
	OfficeHolders.Add(Pet->TargetOffice, Interim);

	OutSpecialElectionId = ScheduleElection(
		Pet->TargetOffice,
		ECountyElectionTallyMode::Plurality,
		SimClockSeconds + 3 * KCountySecondsPerDay,
		SimClockSeconds + 3 * KCountySecondsPerDay,
		SimClockSeconds + 6 * KCountySecondsPerDay,
		SimClockSeconds ^ PetitionId,
		true);

	Pet->Status = ECountyElectionPetitionStatus::UpheldOrPassed;
	RecordAudit(TEXT("COUNCIL"), TEXT("Petitions"), TEXT("OfficialRemoved"), PetitionId,
		FString::Printf(TEXT("Office=%d SpecialElection=%d"), static_cast<int32>(Pet->TargetOffice), OutSpecialElectionId));
	return true;
}

bool UCountyJusticeAndElectionsSubsystem::GetPetition(int32 PetitionId, FCountyElectionPetition& OutPetition) const
{
	if (const FCountyElectionPetition* Found = Petitions.Find(PetitionId))
	{
		OutPetition = *Found;
		return true;
	}
	return false;
}
