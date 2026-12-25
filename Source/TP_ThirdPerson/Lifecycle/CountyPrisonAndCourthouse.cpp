// Copyright Epic Games, Inc. All Rights Reserved.

#include "Lifecycle/CountyPrisonAndCourthouse.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Math/RandomStream.h"
#include "Math/UnrealMathUtility.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr int64 KPrisonSecondsPerHour = 3600;
	constexpr int64 KPrisonSecondsPerDay = 86400;
	constexpr int64 KPrisonEscapeCooldownSeconds = 1800; // 30 real minutes (LAW-10.4)
	constexpr int64 KPrisonParoleRetrySeconds = 7 * KPrisonSecondsPerDay;

	int32 GetSecurityRank(ECountyPrisonSecurityClass Class)
	{
		switch (Class)
		{
		case ECountyPrisonSecurityClass::Minimum:  return 0;
		case ECountyPrisonSecurityClass::Medium:   return 1;
		case ECountyPrisonSecurityClass::Maximum:  return 2;
		case ECountyPrisonSecurityClass::Solitary: return 3;
		default:                                   return 1;
		}
	}

	FString GetSchedulePhaseLabel(ECountyPrisonSchedulePhase Phase)
	{
		switch (Phase)
		{
		case ECountyPrisonSchedulePhase::LightsOn:   return TEXT("LIGHTS ON");
		case ECountyPrisonSchedulePhase::Breakfast:  return TEXT("BREAKFAST");
		case ECountyPrisonSchedulePhase::Yard:       return TEXT("YARD TIME");
		case ECountyPrisonSchedulePhase::WorkDetail: return TEXT("WORK DETAIL");
		case ECountyPrisonSchedulePhase::Lunch:      return TEXT("LUNCH");
		case ECountyPrisonSchedulePhase::Education:  return TEXT("EDUCATION");
		case ECountyPrisonSchedulePhase::Dinner:     return TEXT("DINNER");
		case ECountyPrisonSchedulePhase::LockDown:   return TEXT("LOCK DOWN");
		default:                                     return TEXT("ROUTINE");
		}
	}

	struct FPrisonContrabandDef
	{
		const TCHAR* Code;
		const TCHAR* Label;
		ECountyPrisonContrabandSeverity Severity;
		float RiskBump;
		float BehaviorPenalty;
	};

	const FPrisonContrabandDef* LookupContrabandDef(const FString& ItemCode)
	{
		static const FPrisonContrabandDef Catalog[] = {
			{ TEXT("CB-SMOKES"),  TEXT("Unapproved Tobacco Pack"),  ECountyPrisonContrabandSeverity::Minor,    4.0f,  4.0f },
			{ TEXT("CB-EXTRA"),   TEXT("Hoarded Mess Hall Ration"), ECountyPrisonContrabandSeverity::Minor,    2.0f,  2.0f },
			{ TEXT("CB-DICE"),    TEXT("Unlicensed Gambling Dice"), ECountyPrisonContrabandSeverity::Minor,    3.0f,  3.0f },
			{ TEXT("CB-BURN"),    TEXT("Unauthorized Burner Phone"),ECountyPrisonContrabandSeverity::Moderate, 10.0f, 10.0f },
			{ TEXT("CB-CASH"),    TEXT("Undeclared Paper Currency"),ECountyPrisonContrabandSeverity::Moderate, 8.0f,  8.0f },
			{ TEXT("CB-BREACH"),  TEXT("Prohibited Tamper Tool"),   ECountyPrisonContrabandSeverity::Severe,   22.0f, 20.0f },
			{ TEXT("CB-MEDS"),    TEXT("Unprescribed Stimulant"),   ECountyPrisonContrabandSeverity::Severe,   18.0f, 15.0f }
		};
		for (const FPrisonContrabandDef& Def : Catalog)
		{
			if (ItemCode.Equals(Def.Code, ESearchCase::IgnoreCase))
			{
				return &Def;
			}
		}
		return nullptr;
	}
} // namespace

// ============================================================================
// FCountyPrisonSimulation
// ============================================================================

FCountyPrisonSimulation::FCountyPrisonSimulation()
{
	ResetToDefaults();
}

void FCountyPrisonSimulation::ResetToDefaults()
{
	SimClockSeconds = 1767225600;
	NextCustodyId = 1;
	NextContrabandId = 1;
	NextVisitationId = 1;
	NextHearingId = 1;

	Inmates.Empty();
	ContrabandLog.Empty();
	VisitationRequests.Empty();

	SeedCellBlocks();
	SeedJobCatalog();
	SeedCommissaryCatalog();
}

void FCountyPrisonSimulation::SeedCellBlocks()
{
	CellBlocks.Empty();

	auto AddBlock = [this](const TCHAR* Id, const TCHAR* Name, ECountyPrisonSecurityClass SecClass, int32 Beds, int32 StaffReq)
	{
		FCountyPrisonCellBlock Block;
		Block.BlockId = Id;
		Block.DisplayName = Name;
		Block.SecurityClass = SecClass;
		Block.TotalBeds = Beds;
		Block.OccupiedBeds = 0;
		Block.StaffingRequired = StaffReq;
		Block.StaffingAssigned = StaffReq;
		CellBlocks.Add(Block);
	};

	AddBlock(TEXT("BLOCK-A"), TEXT("Cell Block A - Minimum"),   ECountyPrisonSecurityClass::Minimum,  24, 2);
	AddBlock(TEXT("BLOCK-B"), TEXT("Cell Block B - Medium"),    ECountyPrisonSecurityClass::Medium,   32, 4);
	AddBlock(TEXT("BLOCK-C"), TEXT("Cell Block C - Maximum"),   ECountyPrisonSecurityClass::Maximum,  16, 6);
	AddBlock(TEXT("BLOCK-D"), TEXT("Segregation Unit D - SHU"), ECountyPrisonSecurityClass::Solitary,  8, 4);
}

void FCountyPrisonSimulation::SeedJobCatalog()
{
	JobCatalog.Empty();

	auto AddJob = [this](ECountyPrisonJob Job, const TCHAR* Title, ECountyPrisonSecurityClass MaxSec, int64 PayCents, float EnergyCost, float MoraleDelta, int32 Slots)
	{
		FCountyPrisonJobSpec Spec;
		Spec.Job = Job;
		Spec.Title = Title;
		Spec.MaxAllowedSecurity = MaxSec;
		Spec.BasePayCentsPerShift = PayCents;
		Spec.EnergyCost = EnergyCost;
		Spec.MoraleDelta = MoraleDelta;
		Spec.MaxSlots = Slots;
		JobCatalog.Add(Spec);
	};

	AddJob(ECountyPrisonJob::Laundry,       TEXT("Facility Laundry"),       ECountyPrisonSecurityClass::Medium,  1250, 18.0f, 2.0f, 10);
	AddJob(ECountyPrisonJob::Kitchen,       TEXT("Mess Hall Kitchen"),      ECountyPrisonSecurityClass::Medium,  1400, 20.0f, 3.0f, 10);
	AddJob(ECountyPrisonJob::Woodshop,      TEXT("Carpentry Woodshop"),     ECountyPrisonSecurityClass::Minimum, 1850, 22.0f, 6.0f,  6);
	AddJob(ECountyPrisonJob::LicensePlates, TEXT("License Plate Pressing"), ECountyPrisonSecurityClass::Maximum, 1100, 24.0f, 0.5f, 12);
	AddJob(ECountyPrisonJob::Library,       TEXT("Law & General Library"),  ECountyPrisonSecurityClass::Minimum, 1550, 10.0f, 8.0f,  4);
}

void FCountyPrisonSimulation::SeedCommissaryCatalog()
{
	CommissaryCatalog.Empty();

	auto AddItem = [this](
		const TCHAR* Id,
		const TCHAR* Name,
		const TCHAR* Cat,
		int64 PriceCents,
		int32 Stock,
		float Morale,
		float Hunger,
		float Hygiene,
		float Social,
		bool bSolitaryOk)
	{
		FCountyPrisonCommissaryItem Item;
		Item.ItemId = Id;
		Item.DisplayName = Name;
		Item.Category = Cat;
		Item.PriceCents = PriceCents;
		Item.StockCount = Stock;
		Item.MoraleBoost = Morale;
		Item.HungerBoost = Hunger;
		Item.HygieneBoost = Hygiene;
		Item.SocialBoost = Social;
		Item.bAllowedInSolitary = bSolitaryOk;
		CommissaryCatalog.Add(Item);
	};

	AddItem(TEXT("COM-RAMEN"),    TEXT("Spicy Noodle Cup"),      TEXT("Food"),     175,  100,  3.0f, 22.0f,  0.0f,  0.0f, true);
	AddItem(TEXT("COM-COFFEE"),   TEXT("Instant Roast Coffee"),  TEXT("Beverage"), 425,   80,  7.0f,  4.0f,  0.0f,  2.0f, false);
	AddItem(TEXT("COM-TRAILMIX"), TEXT("Heartland Trail Mix"),   TEXT("Food"),     295,   75,  4.0f, 18.0f,  0.0f,  0.0f, true);
	AddItem(TEXT("COM-SOAP"),     TEXT("Herbal Bath Soap"),      TEXT("Hygiene"),  220,  120,  3.0f,  0.0f, 28.0f,  0.0f, true);
	AddItem(TEXT("COM-BRUSH"),    TEXT("Toothbrush & Paste"),    TEXT("Hygiene"),  310,  120,  2.0f,  0.0f, 22.0f,  0.0f, true);
	AddItem(TEXT("COM-NOTEBOOK"), TEXT("Ruled Legal Pad"),       TEXT("Supplies"), 350,   60,  5.0f,  0.0f,  0.0f,  1.0f, true);
	AddItem(TEXT("COM-STAMPS"),   TEXT("Postage Stamp Pack"),    TEXT("Mail"),     650,   90,  6.0f,  0.0f,  0.0f, 12.0f, true);
	AddItem(TEXT("COM-PHONE"),    TEXT("Prepaid Phone Card"),    TEXT("Comms"),   1000,   60,  9.0f,  0.0f,  0.0f, 24.0f, false);
	AddItem(TEXT("COM-BOOK"),     TEXT("County History Paperback"),TEXT("Leisure"),  850,   40, 12.0f,  0.0f,  0.0f,  4.0f, true);
	AddItem(TEXT("COM-SHOES"),    TEXT("Canvas Yard Sneakers"),  TEXT("Apparel"), 2400,   25, 14.0f,  0.0f,  4.0f,  3.0f, false);
}

ECountyPrisonSchedulePhase FCountyPrisonSimulation::GetSchedulePhaseForHour(float Hour0To24)
{
	float H = FMath::Fmod(Hour0To24, 24.0f);
	if (H < 0.0f) { H += 24.0f; }

	if (H >= 6.0f && H < 7.0f)   return ECountyPrisonSchedulePhase::LightsOn;
	if (H >= 7.0f && H < 8.5f)   return ECountyPrisonSchedulePhase::Breakfast;
	if (H >= 8.5f && H < 10.5f)  return ECountyPrisonSchedulePhase::Yard;
	if (H >= 10.5f && H < 12.5f) return ECountyPrisonSchedulePhase::WorkDetail;
	if (H >= 12.5f && H < 14.0f) return ECountyPrisonSchedulePhase::Lunch;
	if (H >= 14.0f && H < 17.0f) return ECountyPrisonSchedulePhase::Education;
	if (H >= 17.0f && H < 19.0f) return ECountyPrisonSchedulePhase::Dinner;
	return ECountyPrisonSchedulePhase::LockDown;
}

bool FCountyPrisonSimulation::IsActivityAllowedInPhase(ECountyPrisonSchedulePhase Phase, const FString& ActivityTag)
{
	if (Phase == ECountyPrisonSchedulePhase::LockDown)
	{
		return ActivityTag == TEXT("Sleep") || ActivityTag == TEXT("Read") || ActivityTag == TEXT("LegalMail");
	}
	if (ActivityTag == TEXT("Meal"))
	{
		return Phase == ECountyPrisonSchedulePhase::Breakfast
			|| Phase == ECountyPrisonSchedulePhase::Lunch
			|| Phase == ECountyPrisonSchedulePhase::Dinner;
	}
	if (ActivityTag == TEXT("Yard") || ActivityTag == TEXT("Recreation"))
	{
		return Phase == ECountyPrisonSchedulePhase::Yard;
	}
	if (ActivityTag == TEXT("Job") || ActivityTag == TEXT("WorkDetail"))
	{
		return Phase == ECountyPrisonSchedulePhase::WorkDetail;
	}
	if (ActivityTag == TEXT("Education") || ActivityTag == TEXT("Library"))
	{
		return Phase == ECountyPrisonSchedulePhase::Education || Phase == ECountyPrisonSchedulePhase::Yard;
	}
	if (ActivityTag == TEXT("Commissary"))
	{
		return Phase != ECountyPrisonSchedulePhase::LockDown && Phase != ECountyPrisonSchedulePhase::LightsOn;
	}
	if (ActivityTag == TEXT("Visitation"))
	{
		return Phase == ECountyPrisonSchedulePhase::Yard || Phase == ECountyPrisonSchedulePhase::Education;
	}
	return true;
}

int32 FCountyPrisonSimulation::GetMinimumStaffForPhase(ECountyPrisonSchedulePhase Phase)
{
	switch (Phase)
	{
	case ECountyPrisonSchedulePhase::LockDown:   return 6;
	case ECountyPrisonSchedulePhase::LightsOn:   return 8;
	case ECountyPrisonSchedulePhase::Breakfast:
	case ECountyPrisonSchedulePhase::Lunch:
	case ECountyPrisonSchedulePhase::Dinner:     return 12;
	case ECountyPrisonSchedulePhase::Yard:
	case ECountyPrisonSchedulePhase::WorkDetail: return 16;
	case ECountyPrisonSchedulePhase::Education:  return 10;
	default:                                     return 8;
	}
}

ECountyPrisonSecurityClass FCountyPrisonSimulation::ClassifySecurity(bool bViolentOffense, int32 PriorCustodyCount, int32 SentenceDays, float InitialRiskScore)
{
	const float Score =
		(bViolentOffense ? 40.0f : 5.0f)
		+ FMath::Clamp(PriorCustodyCount, 0, 6) * 10.0f
		+ (SentenceDays >= 365 ? 25.0f : (SentenceDays >= 90 ? 12.0f : 0.0f))
		+ InitialRiskScore * 0.35f;

	if (Score >= 72.0f)
	{
		return ECountyPrisonSecurityClass::Maximum;
	}
	if (Score >= 36.0f)
	{
		return ECountyPrisonSecurityClass::Medium;
	}
	return ECountyPrisonSecurityClass::Minimum;
}

bool FCountyPrisonSimulation::FindBestBlockForSecurity(ECountyPrisonSecurityClass Class, FString& OutBlockId) const
{
	for (const FCountyPrisonCellBlock& Block : CellBlocks)
	{
		const int32 EffectiveCapacity = Block.bDoubleBunkingEnabled ? (Block.TotalBeds * 2) : Block.TotalBeds;
		if (Block.SecurityClass == Class && Block.OccupiedBeds < EffectiveCapacity)
		{
			OutBlockId = Block.BlockId;
			return true;
		}
	}
	// Overflow fallback: place into next higher security block if available.
	for (const FCountyPrisonCellBlock& Block : CellBlocks)
	{
		const int32 EffectiveCapacity = Block.bDoubleBunkingEnabled ? (Block.TotalBeds * 2) : Block.TotalBeds;
		if (GetSecurityRank(Block.SecurityClass) >= GetSecurityRank(Class) && Block.OccupiedBeds < EffectiveCapacity)
		{
			OutBlockId = Block.BlockId;
			return true;
		}
	}
	OutBlockId.Empty();
	return false;
}

void FCountyPrisonSimulation::SetBlockLockdown(const FString& BlockId, bool bLocked)
{
	for (FCountyPrisonCellBlock& Block : CellBlocks)
	{
		if (Block.BlockId.Equals(BlockId, ESearchCase::CaseSensitive))
		{
			Block.bInLockdown = bLocked;
			return;
		}
	}
}

void FCountyPrisonSimulation::ReleaseBedInBlock(const FString& BlockId)
{
	for (FCountyPrisonCellBlock& Block : CellBlocks)
	{
		if (Block.BlockId.Equals(BlockId, ESearchCase::CaseSensitive))
		{
			Block.OccupiedBeds = FMath::Max(0, Block.OccupiedBeds - 1);
			return;
		}
	}
}

int32 FCountyPrisonSimulation::AssignNextBedInBlock(const FString& BlockId)
{
	for (FCountyPrisonCellBlock& Block : CellBlocks)
	{
		if (Block.BlockId.Equals(BlockId, ESearchCase::CaseSensitive))
		{
			Block.OccupiedBeds += 1;
			return Block.OccupiedBeds;
		}
	}
	return 0;
}

int32 FCountyPrisonSimulation::AdmitInmate(
	int32 SourceCaseId,
	const FString& ActorId,
	const FString& DisplayName,
	int64 SentenceDays,
	int64 RequiredActiveHours,
	bool bViolentOffense,
	int32 PriorCustodyCount,
	int64 EscrowedCashCents,
	const TArray<FCountyPrisonEscrowedProperty>& Properties,
	bool bRestitutionPaid)
{
	if (ActorId.IsEmpty() || SentenceDays <= 0)
	{
		return 0;
	}

	// Prevent two simultaneous active custody records for the same resident (LAW-12).
	for (const TPair<int32, FCountyPrisonInmateRecord>& Pair : Inmates)
	{
		const FCountyPrisonInmateRecord& Existing = Pair.Value;
		const bool bStillInCustody =
			Existing.Status == ECountyPrisonCustodyStatus::Booking
			|| Existing.Status == ECountyPrisonCustodyStatus::ActiveCustody
			|| Existing.Status == ECountyPrisonCustodyStatus::SolitaryHold
			|| Existing.Status == ECountyPrisonCustodyStatus::Escaped;
		if (bStillInCustody && Existing.InmateActorId.Equals(ActorId, ESearchCase::CaseSensitive))
		{
			return Existing.CustodyId;
		}
	}

	FCountyPrisonInmateRecord Rec;
	Rec.CustodyId = NextCustodyId++;
	Rec.SourceCaseId = SourceCaseId;
	Rec.InmateActorId = ActorId;
	Rec.DisplayName = DisplayName.IsEmpty() ? ActorId : DisplayName;
	Rec.Status = ECountyPrisonCustodyStatus::Booking;
	Rec.IntakeStage = ECountyPrisonIntakeStage::IdentityCheck;
	Rec.ReleaseStage = ECountyPrisonReleaseStage::NotStarted;
	Rec.TotalCalendarSentenceSeconds = SentenceDays * KPrisonSecondsPerDay;
	Rec.RequiredActiveSeconds = FMath::Max<int64>(0, RequiredActiveHours * KPrisonSecondsPerHour);
	Rec.bViolentOffense = bViolentOffense;
	Rec.PriorCustodyCount = FMath::Max(0, PriorCustodyCount);
	Rec.bRestitutionPaid = bRestitutionPaid;
	Rec.EscrowedCashCents = FMath::Max<int64>(0, EscrowedCashCents);
	Rec.EscrowedProperties = Properties;
	Rec.RiskScore = FMath::Clamp(15.0f + (bViolentOffense ? 30.0f : 0.0f) + PriorCustodyCount * 10.0f, 5.0f, 95.0f);
	Rec.SecurityClass = ClassifySecurity(bViolentOffense, PriorCustodyCount, static_cast<int32>(SentenceDays), Rec.RiskScore);
	Rec.AdmittedAtSeconds = SimClockSeconds;

	const float ParoleFrac = ComputeParoleEligibilityFraction(bViolentOffense);
	Rec.NextParoleEligibleAtSeconds = SimClockSeconds + static_cast<int64>(static_cast<double>(Rec.TotalCalendarSentenceSeconds) * ParoleFrac);

	Inmates.Add(Rec.CustodyId, Rec);
	return Rec.CustodyId;
}

bool FCountyPrisonSimulation::AdvanceIntakeStage(int32 CustodyId, ECountyPrisonIntakeStage TargetStage)
{
	FCountyPrisonInmateRecord* Rec = Inmates.Find(CustodyId);
	if (!Rec || Rec->Status != ECountyPrisonCustodyStatus::Booking)
	{
		return false;
	}

	Rec->IntakeStage = TargetStage;
	if (TargetStage == ECountyPrisonIntakeStage::CellAssign)
	{
		FString BlockId;
		if (FindBestBlockForSecurity(Rec->SecurityClass, BlockId))
		{
			Rec->AssignedBlockId = BlockId;
			Rec->CellNumber = AssignNextBedInBlock(BlockId);
		}
		else
		{
			Rec->Status = ECountyPrisonCustodyStatus::Transferred;
			return false;
		}
	}
	else if (TargetStage == ECountyPrisonIntakeStage::OrientationComplete)
	{
		if (Rec->AssignedBlockId.IsEmpty())
		{
			FString BlockId;
			if (!FindBestBlockForSecurity(Rec->SecurityClass, BlockId))
			{
				Rec->Status = ECountyPrisonCustodyStatus::Transferred;
				return false;
			}
			Rec->AssignedBlockId = BlockId;
			Rec->CellNumber = AssignNextBedInBlock(BlockId);
		}
		Rec->Status = (Rec->SecurityClass == ECountyPrisonSecurityClass::Solitary)
			? ECountyPrisonCustodyStatus::SolitaryHold
			: ECountyPrisonCustodyStatus::ActiveCustody;
	}
	return true;
}

bool FCountyPrisonSimulation::CompleteFullIntakePipeline(int32 CustodyId)
{
	const ECountyPrisonIntakeStage Stages[] = {
		ECountyPrisonIntakeStage::IdentityCheck,
		ECountyPrisonIntakeStage::WarrantVerify,
		ECountyPrisonIntakeStage::MedicalScreen,
		ECountyPrisonIntakeStage::PropertyEscrow,
		ECountyPrisonIntakeStage::SecurityClassify,
		ECountyPrisonIntakeStage::CellAssign,
		ECountyPrisonIntakeStage::OrientationComplete
	};
	for (ECountyPrisonIntakeStage Stage : Stages)
	{
		if (!AdvanceIntakeStage(CustodyId, Stage))
		{
			return false;
		}
	}
	return true;
}

bool FCountyPrisonSimulation::GetInmate(int32 CustodyId, FCountyPrisonInmateRecord& OutRecord) const
{
	if (const FCountyPrisonInmateRecord* Found = Inmates.Find(CustodyId))
	{
		OutRecord = *Found;
		return true;
	}
	return false;
}

TArray<FCountyPrisonInmateRecord> FCountyPrisonSimulation::GetAllInmates() const
{
	TArray<FCountyPrisonInmateRecord> Result;
	Inmates.GenerateValueArray(Result);
	return Result;
}

bool FCountyPrisonSimulation::AdvanceCustodyClock(int32 CustodyId, int64 CalendarDeltaSeconds, int64 ActiveDeltaSeconds, bool bPlayerOnline)
{
	FCountyPrisonInmateRecord* Rec = Inmates.Find(CustodyId);
	if (!Rec)
	{
		return false;
	}
	// Clocks strictly pause while escaped or after release (LAW-10.4).
	if (Rec->Status != ECountyPrisonCustodyStatus::ActiveCustody && Rec->Status != ECountyPrisonCustodyStatus::SolitaryHold)
	{
		return false;
	}

	Rec->ServedCalendarSeconds += FMath::Max<int64>(0, CalendarDeltaSeconds);
	// Active sentence credit only accrues while connected/present (PRISON-02).
	if (bPlayerOnline && ActiveDeltaSeconds > 0)
	{
		Rec->ServedActiveSeconds += ActiveDeltaSeconds;
	}
	return true;
}

int64 FCountyPrisonSimulation::ComputeGoodBehaviorReductionSeconds(int64 TotalSentenceSeconds, int32 StreakDays, int32 Infractions, bool bViolentOffense)
{
	if (TotalSentenceSeconds <= 0 || StreakDays <= 0)
	{
		return 0;
	}
	// Cap good-time credit at 30% for non-violent offenses, 15% for violent offenses.
	const double MaxFraction = bViolentOffense ? 0.15 : 0.30;
	const int64 MaxReduction = static_cast<int64>(static_cast<double>(TotalSentenceSeconds) * MaxFraction);
	// Each clean day earns 6 hours credit (4 clean days = 1 full day off), penalized by infractions.
	const int64 RawEarned = static_cast<int64>(StreakDays) * (6 * KPrisonSecondsPerHour);
	const int64 Penalty = static_cast<int64>(FMath::Max(0, Infractions)) * (12 * KPrisonSecondsPerHour);
	return FMath::Clamp<int64>(RawEarned - Penalty, 0, MaxReduction);
}

int64 FCountyPrisonSimulation::ApplyGoodBehaviorDay(int32 CustodyId, bool bCleanDay)
{
	FCountyPrisonInmateRecord* Rec = Inmates.Find(CustodyId);
	if (!Rec)
	{
		return 0;
	}
	if (bCleanDay)
	{
		++Rec->GoodBehaviorStreakDays;
		Rec->BehaviorScore = FMath::Clamp(Rec->BehaviorScore + 2.0f, 0.0f, 100.0f);
		Rec->RiskScore = FMath::Clamp(Rec->RiskScore - 1.0f, 0.0f, 100.0f);
	}
	else
	{
		Rec->GoodBehaviorStreakDays = FMath::Max(0, Rec->GoodBehaviorStreakDays / 2);
		++Rec->DisciplinaryInfractions;
		Rec->BehaviorScore = FMath::Clamp(Rec->BehaviorScore - 10.0f, 0.0f, 100.0f);
		Rec->RiskScore = FMath::Clamp(Rec->RiskScore + 8.0f, 0.0f, 100.0f);
	}

	Rec->GoodBehaviorReductionSeconds = ComputeGoodBehaviorReductionSeconds(
		Rec->TotalCalendarSentenceSeconds,
		Rec->GoodBehaviorStreakDays,
		Rec->DisciplinaryInfractions,
		Rec->bViolentOffense);
	return Rec->GoodBehaviorReductionSeconds;
}

bool FCountyPrisonSimulation::IsSentenceSatisfied(int32 CustodyId) const
{
	const FCountyPrisonInmateRecord* Rec = Inmates.Find(CustodyId);
	if (!Rec)
	{
		return false;
	}
	const int64 EffectiveCalendarReq = FMath::Max<int64>(0, Rec->TotalCalendarSentenceSeconds - Rec->GoodBehaviorReductionSeconds);
	return Rec->ServedCalendarSeconds >= EffectiveCalendarReq && Rec->ServedActiveSeconds >= Rec->RequiredActiveSeconds;
}

bool FCountyPrisonSimulation::StepInmateNeedsForPhase(int32 CustodyId, ECountyPrisonSchedulePhase Phase, float HoursElapsed)
{
	FCountyPrisonInmateRecord* Rec = Inmates.Find(CustodyId);
	if (!Rec || HoursElapsed <= 0.0f)
	{
		return false;
	}
	FCountyPrisonInmateNeeds& N = Rec->Needs;
	N.Hunger = FMath::Clamp(N.Hunger - 4.0f * HoursElapsed, 0.0f, 100.0f);
	N.Hygiene = FMath::Clamp(N.Hygiene - 2.0f * HoursElapsed, 0.0f, 100.0f);

	switch (Phase)
	{
	case ECountyPrisonSchedulePhase::Breakfast:
	case ECountyPrisonSchedulePhase::Lunch:
	case ECountyPrisonSchedulePhase::Dinner:
		N.Hunger = FMath::Clamp(N.Hunger + 45.0f * HoursElapsed, 0.0f, 100.0f);
		N.Morale = FMath::Clamp(N.Morale + 4.0f * HoursElapsed, 0.0f, 100.0f);
		break;
	case ECountyPrisonSchedulePhase::Yard:
		N.Social = FMath::Clamp(N.Social + 14.0f * HoursElapsed, 0.0f, 100.0f);
		N.Stress = FMath::Clamp(N.Stress - 10.0f * HoursElapsed, 0.0f, 100.0f);
		N.Energy = FMath::Clamp(N.Energy - 6.0f * HoursElapsed, 0.0f, 100.0f);
		break;
	case ECountyPrisonSchedulePhase::Education:
		N.Morale = FMath::Clamp(N.Morale + 6.0f * HoursElapsed, 0.0f, 100.0f);
		N.Stress = FMath::Clamp(N.Stress - 4.0f * HoursElapsed, 0.0f, 100.0f);
		break;
	case ECountyPrisonSchedulePhase::LockDown:
		N.Energy = FMath::Clamp(N.Energy + 16.0f * HoursElapsed, 0.0f, 100.0f);
		N.Social = FMath::Clamp(N.Social - 3.0f * HoursElapsed, 0.0f, 100.0f);
		if (Rec->SecurityClass == ECountyPrisonSecurityClass::Solitary)
		{
			N.Stress = FMath::Clamp(N.Stress + 8.0f * HoursElapsed, 0.0f, 100.0f);
		}
		break;
	default:
		break;
	}
	return true;
}

bool FCountyPrisonSimulation::AttendEducationClass(int32 CustodyId)
{
	FCountyPrisonInmateRecord* Rec = Inmates.Find(CustodyId);
	if (!Rec || Rec->Status != ECountyPrisonCustodyStatus::ActiveCustody)
	{
		return false;
	}
	++Rec->EducationClassesCompleted;
	Rec->BehaviorScore = FMath::Clamp(Rec->BehaviorScore + 3.0f, 0.0f, 100.0f);
	Rec->RiskScore = FMath::Clamp(Rec->RiskScore - 2.0f, 0.0f, 100.0f);
	Rec->Needs.Morale = FMath::Clamp(Rec->Needs.Morale + 7.0f, 0.0f, 100.0f);
	Rec->Needs.Energy = FMath::Clamp(Rec->Needs.Energy - 8.0f, 0.0f, 100.0f);
	return true;
}

bool FCountyPrisonSimulation::IsJobAllowedForSecurity(ECountyPrisonJob Job, ECountyPrisonSecurityClass Class) const
{
	if (Class == ECountyPrisonSecurityClass::Solitary)
	{
		return false;
	}
	for (const FCountyPrisonJobSpec& Spec : JobCatalog)
	{
		if (Spec.Job == Job)
		{
			return GetSecurityRank(Class) <= GetSecurityRank(Spec.MaxAllowedSecurity);
		}
	}
	return false;
}

bool FCountyPrisonSimulation::AssignJob(int32 CustodyId, ECountyPrisonJob Job)
{
	FCountyPrisonInmateRecord* Rec = Inmates.Find(CustodyId);
	if (!Rec || Rec->Status != ECountyPrisonCustodyStatus::ActiveCustody)
	{
		return false;
	}
	if (Job == ECountyPrisonJob::None)
	{
		Rec->AssignedJob = ECountyPrisonJob::None;
		return true;
	}
	if (!IsJobAllowedForSecurity(Job, Rec->SecurityClass))
	{
		return false;
	}
	Rec->AssignedJob = Job;
	return true;
}

int64 FCountyPrisonSimulation::CompleteJobShift(int32 CustodyId, float SkillMultiplier)
{
	FCountyPrisonInmateRecord* Rec = Inmates.Find(CustodyId);
	if (!Rec || Rec->Status != ECountyPrisonCustodyStatus::ActiveCustody || Rec->AssignedJob == ECountyPrisonJob::None)
	{
		return 0;
	}

	const FCountyPrisonJobSpec* SpecPtr = nullptr;
	for (const FCountyPrisonJobSpec& Spec : JobCatalog)
	{
		if (Spec.Job == Rec->AssignedJob)
		{
			SpecPtr = &Spec;
			break;
		}
	}
	if (!SpecPtr)
	{
		return 0;
	}

	const float ClampedMult = FMath::Clamp(SkillMultiplier, 0.75f, 1.50f);
	const int64 PayCents = static_cast<int64>(FMath::RoundToDouble(static_cast<double>(SpecPtr->BasePayCentsPerShift) * ClampedMult));
	Rec->CommissaryBalanceCents += PayCents;
	++Rec->ShiftsCompleted;
	Rec->Needs.Energy = FMath::Clamp(Rec->Needs.Energy - SpecPtr->EnergyCost, 0.0f, 100.0f);
	Rec->Needs.Morale = FMath::Clamp(Rec->Needs.Morale + SpecPtr->MoraleDelta, 0.0f, 100.0f);
	Rec->BehaviorScore = FMath::Clamp(Rec->BehaviorScore + 1.5f, 0.0f, 100.0f);
	return PayCents;
}

void FCountyPrisonSimulation::ResetDailyCommissaryCaps()
{
	for (TPair<int32, FCountyPrisonInmateRecord>& Pair : Inmates)
	{
		Pair.Value.CommissarySpentTodayCents = 0;
	}
}

bool FCountyPrisonSimulation::PurchaseCommissaryItem(int32 CustodyId, const FString& ItemId, int32 Quantity, FString& OutReason)
{
	FCountyPrisonInmateRecord* Rec = Inmates.Find(CustodyId);
	if (!Rec || Quantity <= 0)
	{
		OutReason = TEXT("Invalid inmate or quantity");
		return false;
	}
	if (Rec->Status != ECountyPrisonCustodyStatus::ActiveCustody && Rec->Status != ECountyPrisonCustodyStatus::SolitaryHold)
	{
		OutReason = TEXT("Inmate is not in active custody");
		return false;
	}

	FCountyPrisonCommissaryItem* FoundItem = nullptr;
	for (FCountyPrisonCommissaryItem& Item : CommissaryCatalog)
	{
		if (Item.ItemId.Equals(ItemId, ESearchCase::CaseSensitive))
		{
			FoundItem = &Item;
			break;
		}
	}
	if (!FoundItem)
	{
		OutReason = TEXT("Commissary item not found");
		return false;
	}
	if (Rec->SecurityClass == ECountyPrisonSecurityClass::Solitary && !FoundItem->bAllowedInSolitary)
	{
		OutReason = TEXT("Item restricted in Solitary confinement");
		return false;
	}
	if (FoundItem->StockCount < Quantity)
	{
		OutReason = TEXT("Insufficient commissary stock");
		return false;
	}

	const int64 TotalCostCents = FoundItem->PriceCents * static_cast<int64>(Quantity);
	if ((Rec->CommissarySpentTodayCents + TotalCostCents) > Rec->DailyCommissaryCapCents)
	{
		OutReason = TEXT("Purchase exceeds daily commissary spending cap");
		return false;
	}
	if (Rec->CommissaryBalanceCents < TotalCostCents)
	{
		OutReason = TEXT("Insufficient commissary balance");
		return false;
	}

	Rec->CommissaryBalanceCents -= TotalCostCents;
	Rec->CommissarySpentTodayCents += TotalCostCents;
	FoundItem->StockCount -= Quantity;

	Rec->Needs.Morale = FMath::Clamp(Rec->Needs.Morale + FoundItem->MoraleBoost * Quantity, 0.0f, 100.0f);
	Rec->Needs.Hunger = FMath::Clamp(Rec->Needs.Hunger + FoundItem->HungerBoost * Quantity, 0.0f, 100.0f);
	Rec->Needs.Hygiene = FMath::Clamp(Rec->Needs.Hygiene + FoundItem->HygieneBoost * Quantity, 0.0f, 100.0f);
	Rec->Needs.Social = FMath::Clamp(Rec->Needs.Social + FoundItem->SocialBoost * Quantity, 0.0f, 100.0f);

	OutReason = FString::Printf(TEXT("Purchased %dx %s for %lld cents"), Quantity, *FoundItem->DisplayName, TotalCostCents);
	return true;
}

bool FCountyPrisonSimulation::PlantContrabandForTesting(int32 CustodyId, const FString& ItemCode)
{
	FCountyPrisonInmateRecord* Rec = Inmates.Find(CustodyId);
	if (!Rec || !LookupContrabandDef(ItemCode))
	{
		return false;
	}
	Rec->PossessedContrabandCodes.Add(ItemCode);
	return true;
}

int32 FCountyPrisonSimulation::RunContrabandSearch(
	int32 CustodyId,
	const FString& OfficerId,
	int64 SearchSeed,
	float Thoroughness01,
	TArray<FCountyPrisonContrabandRecord>& OutConfiscated)
{
	OutConfiscated.Empty();
	FCountyPrisonInmateRecord* Rec = Inmates.Find(CustodyId);
	if (!Rec)
	{
		return 0;
	}

	FRandomStream Rng(static_cast<int32>(SearchSeed ^ 0x71E2B39));
	const float DetectChance = FMath::Clamp(0.35f + Thoroughness01 * 0.65f, 0.15f, 1.0f);

	TArray<FString> Remaining;
	for (const FString& Code : Rec->PossessedContrabandCodes)
	{
		if (Rng.FRand() <= DetectChance)
		{
			const FPrisonContrabandDef* Def = LookupContrabandDef(Code);
			FCountyPrisonContrabandRecord Log;
			Log.RecordId = NextContrabandId++;
			Log.CustodyId = CustodyId;
			Log.ItemCode = Code;
			Log.ItemLabel = Def ? Def->Label : Code;
			Log.Severity = Def ? Def->Severity : ECountyPrisonContrabandSeverity::Minor;
			Log.ConfiscatingOfficerId = OfficerId;
			Log.TimestampSeconds = SimClockSeconds;
			ContrabandLog.Add(Log);
			OutConfiscated.Add(Log);

			if (Def)
			{
				Rec->RiskScore = FMath::Clamp(Rec->RiskScore + Def->RiskBump, 0.0f, 100.0f);
				Rec->BehaviorScore = FMath::Clamp(Rec->BehaviorScore - Def->BehaviorPenalty, 0.0f, 100.0f);
				if (Def->Severity == ECountyPrisonContrabandSeverity::Severe)
				{
					++Rec->DisciplinaryInfractions;
					Rec->GoodBehaviorStreakDays = 0;
				}
			}
		}
		else
		{
			Remaining.Add(Code);
		}
	}

	Rec->PossessedContrabandCodes = Remaining;
	return OutConfiscated.Num();
}

int32 FCountyPrisonSimulation::RequestVisitation(int32 CustodyId, const FString& VisitorActorId, const FString& Relationship, int64 ScheduledAtSeconds)
{
	const FCountyPrisonInmateRecord* Rec = Inmates.Find(CustodyId);
	if (!Rec || VisitorActorId.IsEmpty())
	{
		return 0;
	}
	FCountyPrisonVisitationRequest Req;
	Req.RequestId = NextVisitationId++;
	Req.CustodyId = CustodyId;
	Req.VisitorActorId = VisitorActorId;
	Req.Relationship = Relationship;
	Req.ScheduledAtSeconds = ScheduledAtSeconds;
	Req.Status = ECountyPrisonVisitationStatus::Requested;
	VisitationRequests.Add(Req.RequestId, Req);
	return Req.RequestId;
}

bool FCountyPrisonSimulation::ScreenAndApproveVisitation(int32 RequestId, bool bPassedScreening, const FString& DenialReason)
{
	FCountyPrisonVisitationRequest* Req = VisitationRequests.Find(RequestId);
	if (!Req || Req->Status != ECountyPrisonVisitationStatus::Requested)
	{
		return false;
	}
	const FCountyPrisonInmateRecord* Rec = Inmates.Find(Req->CustodyId);
	if (!Rec || Rec->Status != ECountyPrisonCustodyStatus::ActiveCustody || Rec->SecurityClass == ECountyPrisonSecurityClass::Solitary)
	{
		Req->Status = ECountyPrisonVisitationStatus::Denied;
		Req->DenialReason = TEXT("Inmate restricted from standard visitation");
		return false;
	}
	if (!bPassedScreening)
	{
		Req->Status = ECountyPrisonVisitationStatus::Denied;
		Req->bPassedContrabandScreening = false;
		Req->DenialReason = DenialReason.IsEmpty() ? TEXT("Failed intake screening") : DenialReason;
		return false;
	}
	Req->bPassedContrabandScreening = true;
	Req->Status = ECountyPrisonVisitationStatus::Approved;
	return true;
}

bool FCountyPrisonSimulation::CompleteVisitation(int32 RequestId)
{
	FCountyPrisonVisitationRequest* Req = VisitationRequests.Find(RequestId);
	if (!Req || Req->Status != ECountyPrisonVisitationStatus::Approved)
	{
		return false;
	}
	Req->Status = ECountyPrisonVisitationStatus::Completed;
	if (FCountyPrisonInmateRecord* Rec = Inmates.Find(Req->CustodyId))
	{
		Rec->Needs.Social = FMath::Clamp(Rec->Needs.Social + 26.0f, 0.0f, 100.0f);
		Rec->Needs.Morale = FMath::Clamp(Rec->Needs.Morale + 14.0f, 0.0f, 100.0f);
		Rec->Needs.Stress = FMath::Clamp(Rec->Needs.Stress - 12.0f, 0.0f, 100.0f);
	}
	return true;
}

bool FCountyPrisonSimulation::GetVisitationRequest(int32 RequestId, FCountyPrisonVisitationRequest& OutReq) const
{
	if (const FCountyPrisonVisitationRequest* Found = VisitationRequests.Find(RequestId))
	{
		OutReq = *Found;
		return true;
	}
	return false;
}

float FCountyPrisonSimulation::ComputeParoleEligibilityFraction(bool bViolentOffense)
{
	return bViolentOffense ? 0.65f : 0.45f;
}

bool FCountyPrisonSimulation::IsEligibleForParole(int32 CustodyId) const
{
	const FCountyPrisonInmateRecord* Rec = Inmates.Find(CustodyId);
	if (!Rec || Rec->Status != ECountyPrisonCustodyStatus::ActiveCustody)
	{
		return false;
	}
	const float ReqFrac = ComputeParoleEligibilityFraction(Rec->bViolentOffense);
	const int64 MinCalendarReq = static_cast<int64>(static_cast<double>(Rec->TotalCalendarSentenceSeconds) * ReqFrac);
	const int64 EffectiveServed = Rec->ServedCalendarSeconds + Rec->GoodBehaviorReductionSeconds;
	return EffectiveServed >= MinCalendarReq && SimClockSeconds >= Rec->NextParoleEligibleAtSeconds;
}

FCountyPrisonParoleHearingResult FCountyPrisonSimulation::ConductParoleHearing(int32 CustodyId, int64 HearingSeed)
{
	FCountyPrisonParoleHearingResult Result;
	Result.HearingId = NextHearingId++;
	Result.CustodyId = CustodyId;

	FCountyPrisonInmateRecord* Rec = Inmates.Find(CustodyId);
	if (!Rec || !IsEligibleForParole(CustodyId))
	{
		Result.Decision = ECountyPrisonParoleDecision::NotEligible;
		Result.Rationale = TEXT("Minimum parole eligibility threshold not yet satisfied");
		return Result;
	}

	// Rehabilitation score based on conduct, work/education participation, restitution, and risk.
	const float Rehab =
		(Rec->BehaviorScore * 0.45f)
		+ (FMath::Min(Rec->ShiftsCompleted, 20) * 1.1f)
		+ (FMath::Min(Rec->EducationClassesCompleted, 10) * 2.2f)
		+ (Rec->bRestitutionPaid ? 10.0f : -15.0f)
		- (Rec->DisciplinaryInfractions * 12.0f)
		- (Rec->RiskScore * 0.30f);

	Result.RehabilitationScore = FMath::Clamp(Rehab, 0.0f, 100.0f);

	FRandomStream Rng(static_cast<int32>(HearingSeed ^ 0x3D4912A7));
	const float Thresholds[3] = { 42.0f, 48.0f, 54.0f }; // Conservative, moderate, strict board seats.
	int32 VotesYes = 0;
	for (int32 Seat = 0; Seat < 3; ++Seat)
	{
		const float Jitter = Rng.FRandRange(-6.0f, 6.0f);
		if ((Result.RehabilitationScore + Jitter) >= Thresholds[Seat])
		{
			++VotesYes;
		}
	}

	Result.VotesForRelease = VotesYes;
	Result.VotesAgainst = 3 - VotesYes;

	if (VotesYes >= 2)
	{
		Result.Decision = ECountyPrisonParoleDecision::Granted;
		Result.Rationale = FString::Printf(TEXT("Parole granted %d-to-%d (Rehab=%.1f)"), VotesYes, 3 - VotesYes, Result.RehabilitationScore);
	}
	else
	{
		Result.Decision = ECountyPrisonParoleDecision::Denied;
		Result.NextEligibleAtSeconds = SimClockSeconds + KPrisonParoleRetrySeconds;
		Rec->NextParoleEligibleAtSeconds = Result.NextEligibleAtSeconds;
		Result.Rationale = FString::Printf(TEXT("Parole denied %d-to-%d (Rehab=%.1f)"), VotesYes, 3 - VotesYes, Result.RehabilitationScore);
	}
	return Result;
}

float FCountyPrisonSimulation::ComputeEscapeRiskScore(const FCountyPrisonInmateRecord& Inmate)
{
	const float SecFactor = (Inmate.SecurityClass == ECountyPrisonSecurityClass::Solitary) ? 0.15f
		: (Inmate.SecurityClass == ECountyPrisonSecurityClass::Maximum) ? 0.25f
		: (Inmate.SecurityClass == ECountyPrisonSecurityClass::Medium) ? 0.45f : 0.65f;

	const float StressDrive = Inmate.Needs.Stress * 0.35f;
	const float LowMoraleDrive = (100.0f - Inmate.Needs.Morale) * 0.25f;
	const float Base = (Inmate.RiskScore * 0.40f + StressDrive + LowMoraleDrive) * SecFactor;
	return FMath::Clamp(Base, 1.0f, 95.0f);
}

FCountyPrisonEscapeAttemptResult FCountyPrisonSimulation::AttemptAbstractEscapeChallenge(int32 CustodyId, float ChallengeSkill01, int64 AttemptSeed)
{
	FCountyPrisonEscapeAttemptResult Res;
	FCountyPrisonInmateRecord* Rec = Inmates.Find(CustodyId);
	if (!Rec || (Rec->Status != ECountyPrisonCustodyStatus::ActiveCustody && Rec->Status != ECountyPrisonCustodyStatus::SolitaryHold))
	{
		Res.Summary = TEXT("Inmate not currently in active custody");
		return Res;
	}
	if (SimClockSeconds < Rec->EscapeCooldownUntilSeconds)
	{
		Res.NextRetryAllowedAtSeconds = Rec->EscapeCooldownUntilSeconds;
		Res.Summary = TEXT("Escape challenge is on cooldown");
		return Res;
	}

	Res.bAttemptAllowed = true;
	++Rec->EscapeAttempts;
	Rec->EscapeCooldownUntilSeconds = SimClockSeconds + KPrisonEscapeCooldownSeconds;
	Res.NextRetryAllowedAtSeconds = Rec->EscapeCooldownUntilSeconds;

	Res.ComputedRiskScore = ComputeEscapeRiskScore(*Rec);
	const float SecurityPenalty = (Rec->SecurityClass == ECountyPrisonSecurityClass::Solitary) ? 0.45f
		: (Rec->SecurityClass == ECountyPrisonSecurityClass::Maximum) ? 0.30f
		: (Rec->SecurityClass == ECountyPrisonSecurityClass::Medium) ? 0.18f : 0.08f;

	// Abstract non-operational puzzle/timing success probability.
	Res.ComputedSuccessProbability = FMath::Clamp(0.20f + FMath::Clamp(ChallengeSkill01, 0.0f, 1.0f) * 0.55f - SecurityPenalty, 0.05f, 0.72f);

	FRandomStream Rng(static_cast<int32>(AttemptSeed ^ 0x62F0A91B));
	const float Roll = Rng.FRand();
	if (Roll <= Res.ComputedSuccessProbability)
	{
		Res.bSucceeded = true;
		Res.bContainedImmediately = false;
		// Transition to Escaped: dual-clock pauses, escrow property remains locked in custody!
		Rec->Status = ECountyPrisonCustodyStatus::Escaped;
		ReleaseBedInBlock(Rec->AssignedBlockId);
		Res.Summary = TEXT("Abstract escape challenge succeeded; custody clocks paused and violation recorded");
	}
	else
	{
		Res.bSucceeded = false;
		Res.bContainedImmediately = true;
		// LAW-10.4: no automatic arbitrary added sentence; custody preserved.
		Res.Summary = TEXT("Containment held; inmate remains in custody with retry cooldown");
	}
	return Res;
}

bool FCountyPrisonSimulation::ReturnEscapedInmateToCustody(int32 CustodyId, bool bVoluntarySurrender)
{
	FCountyPrisonInmateRecord* Rec = Inmates.Find(CustodyId);
	if (!Rec || Rec->Status != ECountyPrisonCustodyStatus::Escaped)
	{
		return false;
	}
	FString BlockId;
	if (!FindBestBlockForSecurity(Rec->SecurityClass, BlockId))
	{
		return false;
	}
	Rec->AssignedBlockId = BlockId;
	Rec->CellNumber = AssignNextBedInBlock(BlockId);
	Rec->Status = ECountyPrisonCustodyStatus::ActiveCustody;
	if (bVoluntarySurrender)
	{
		Rec->BehaviorScore = FMath::Clamp(Rec->BehaviorScore + 4.0f, 0.0f, 100.0f);
	}
	else
	{
		Rec->RiskScore = FMath::Clamp(Rec->RiskScore + 12.0f, 0.0f, 100.0f);
	}
	return true;
}

bool FCountyPrisonSimulation::AdvanceReleaseClearance(int32 CustodyId, ECountyPrisonReleaseStage TargetStage)
{
	FCountyPrisonInmateRecord* Rec = Inmates.Find(CustodyId);
	if (!Rec)
	{
		return false;
	}
	Rec->ReleaseStage = TargetStage;
	return true;
}

FCountyPrisonReleaseReceipt FCountyPrisonSimulation::ExecuteReleasePipeline(int32 CustodyId, bool bIsParoleRelease)
{
	FCountyPrisonReleaseReceipt Receipt;
	Receipt.CustodyId = CustodyId;

	FCountyPrisonInmateRecord* Rec = Inmates.Find(CustodyId);
	if (!Rec)
	{
		Receipt.Message = TEXT("Custody record not found");
		return Receipt;
	}
	Receipt.InmateActorId = Rec->InmateActorId;

	// Idempotency guard (PRISON-03 / PRISON-05): property & cash returned strictly once!
	if (Rec->Status == ECountyPrisonCustodyStatus::Released || Rec->Status == ECountyPrisonCustodyStatus::Paroled || Rec->bPropertyReturnedOnce)
	{
		Receipt.bReleasedNow = false;
		Receipt.bAlreadyReleased = true;
		Receipt.FinalStatus = Rec->Status;
		Receipt.Message = TEXT("Inmate already released; escrow return skipped to prevent duplication");
		return Receipt;
	}

	if (!bIsParoleRelease && !IsSentenceSatisfied(CustodyId))
	{
		Receipt.bReleasedNow = false;
		Receipt.FinalStatus = Rec->Status;
		Receipt.Message = TEXT("Dual-clock sentence requirements are not yet satisfied");
		return Receipt;
	}

	AdvanceReleaseClearance(CustodyId, ECountyPrisonReleaseStage::MedicalClearance);
	AdvanceReleaseClearance(CustodyId, ECountyPrisonReleaseStage::PropertyReturn);

	int32 ReturnedItems = 0;
	for (FCountyPrisonEscrowedProperty& Prop : Rec->EscrowedProperties)
	{
		if (!Prop.bReturned)
		{
			Prop.bReturned = true;
			++ReturnedItems;
		}
	}

	Receipt.ReturnedEscrowCashCents = Rec->EscrowedCashCents;
	Receipt.ReturnedCommissaryCents = Rec->CommissaryBalanceCents;
	Receipt.ReturnedPropertyItemCount = ReturnedItems;

	Rec->EscrowedCashCents = 0;
	Rec->CommissaryBalanceCents = 0;
	Rec->bPropertyReturnedOnce = true;

	AdvanceReleaseClearance(CustodyId, ECountyPrisonReleaseStage::AccountReconciliation);
	AdvanceReleaseClearance(CustodyId, ECountyPrisonReleaseStage::WarrantCheck);
	AdvanceReleaseClearance(CustodyId, ECountyPrisonReleaseStage::SupervisionAssigned);
	AdvanceReleaseClearance(CustodyId, ECountyPrisonReleaseStage::FinalSignoff);

	ReleaseBedInBlock(Rec->AssignedBlockId);
	Rec->AssignedJob = ECountyPrisonJob::None;
	Rec->ReleasedAtSeconds = SimClockSeconds;
	Rec->Status = bIsParoleRelease ? ECountyPrisonCustodyStatus::Paroled : ECountyPrisonCustodyStatus::Released;

	Receipt.bReleasedNow = true;
	Receipt.bAlreadyReleased = false;
	Receipt.FinalStatus = Rec->Status;
	Receipt.Message = bIsParoleRelease ? TEXT("Parole release clearance complete") : TEXT("Sentence complete; release clearance finalized");
	return Receipt;
}

FCountyPrisonFacilitySummary FCountyPrisonSimulation::GetSummary(float Hour0To24) const
{
	FCountyPrisonFacilitySummary S;
	S.CurrentPhase = GetSchedulePhaseForHour(Hour0To24);
	S.ContrabandConfiscatedCount = ContrabandLog.Num();

	for (const FCountyPrisonCellBlock& Block : CellBlocks)
	{
		S.TotalBeds += Block.TotalBeds;
		S.OccupiedBeds += Block.OccupiedBeds;
		if (Block.bInLockdown)
		{
			S.bFacilityLockdown = true;
		}
	}
	for (const TPair<int32, FCountyPrisonInmateRecord>& Pair : Inmates)
	{
		const ECountyPrisonCustodyStatus St = Pair.Value.Status;
		if (St == ECountyPrisonCustodyStatus::ActiveCustody || St == ECountyPrisonCustodyStatus::Booking)
		{
			++S.ActiveInmates;
		}
		else if (St == ECountyPrisonCustodyStatus::SolitaryHold)
		{
			++S.ActiveInmates;
			++S.SolitaryInmates;
		}
		else if (St == ECountyPrisonCustodyStatus::Escaped)
		{
			++S.EscapedInmates;
		}
	}
	return S;
}

// ============================================================================
// ACountyPrisonFacility (Procedural Multi-Part Actor)
// ============================================================================

ACountyPrisonFacility::ACountyPrisonFacility()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	FacilityBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("FacilityBounds"));
	FacilityBounds->SetupAttachment(Root);
	FacilityBounds->SetBoxExtent(FVector(3600.0f, 3200.0f, 600.0f));
	FacilityBounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	UStaticMesh* CubeMesh = CubeFinder.Succeeded() ? CubeFinder.Object : nullptr;
	UStaticMesh* CylinderMesh = CylinderFinder.Succeeded() ? CylinderFinder.Object : nullptr;

	BuildProceduralFacility(CubeMesh, CylinderMesh);

	MainSignText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("MainSignText"));
	MainSignText->SetupAttachment(Root);
	MainSignText->SetRelativeLocation(FVector(-3450.0f, 0.0f, 520.0f));
	MainSignText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	MainSignText->SetHorizontalAlignment(EHTA_Center);
	MainSignText->SetWorldSize(64.0f);
	MainSignText->SetText(FText::FromString(TEXT("ENTERPRISE COUNTY CORRECTIONAL FACILITY")));

	StatusBoardText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("StatusBoardText"));
	StatusBoardText->SetupAttachment(Root);
	StatusBoardText->SetRelativeLocation(FVector(-3450.0f, 0.0f, 410.0f));
	StatusBoardText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	StatusBoardText->SetHorizontalAlignment(EHTA_Center);
	StatusBoardText->SetWorldSize(36.0f);

	YardLightWest = CreateDefaultSubobject<UPointLightComponent>(TEXT("YardLightWest"));
	YardLightWest->SetupAttachment(Root);
	YardLightWest->SetRelativeLocation(FVector(0.0f, -1200.0f, 820.0f));
	YardLightWest->SetIntensity(12000.0f);
	YardLightWest->SetAttenuationRadius(2800.0f);

	YardLightEast = CreateDefaultSubobject<UPointLightComponent>(TEXT("YardLightEast"));
	YardLightEast->SetupAttachment(Root);
	YardLightEast->SetRelativeLocation(FVector(0.0f, 1200.0f, 820.0f));
	YardLightEast->SetIntensity(12000.0f);
	YardLightEast->SetAttenuationRadius(2800.0f);

	SallyPortLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("SallyPortLight"));
	SallyPortLight->SetupAttachment(Root);
	SallyPortLight->SetRelativeLocation(FVector(-3100.0f, 0.0f, 420.0f));
	SallyPortLight->SetIntensity(8000.0f);
	SallyPortLight->SetAttenuationRadius(1600.0f);
}

void ACountyPrisonFacility::BeginPlay()
{
	Super::BeginPlay();
	RefreshFacilitySignageAndLighting();
}

UStaticMeshComponent* ACountyPrisonFacility::AddFacilityPart(
	const FString& PartName,
	UStaticMesh* Mesh,
	const FVector& RelLocation,
	const FVector& RelScale,
	const FRotator& RelRotation,
	bool bCollisionEnabled)
{
	UStaticMeshComponent* Comp = CreateDefaultSubobject<UStaticMeshComponent>(*PartName);
	if (!Comp)
	{
		return nullptr;
	}
	Comp->SetupAttachment(Root);
	if (Mesh)
	{
		Comp->SetStaticMesh(Mesh);
	}
	Comp->SetRelativeLocation(RelLocation);
	Comp->SetRelativeScale3D(RelScale);
	Comp->SetRelativeRotation(RelRotation);
	Comp->SetCollisionEnabled(bCollisionEnabled ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	return Comp;
}

void ACountyPrisonFacility::BuildProceduralFacility(UStaticMesh* CubeMesh, UStaticMesh* CylinderMesh)
{
	// Base concrete compound slab
	AddFacilityPart(TEXT("CompoundSlab"), CubeMesh, FVector(0.0f, 0.0f, -15.0f), FVector(70.0f, 62.0f, 0.3f));

	// Perimeter security walls (leaving front sally port opening on -X side)
	AddFacilityPart(TEXT("WallNorth"),      CubeMesh, FVector(0.0f, 3050.0f, 260.0f),     FVector(68.0f, 0.8f, 5.2f));
	AddFacilityPart(TEXT("WallSouth"),      CubeMesh, FVector(0.0f, -3050.0f, 260.0f),    FVector(68.0f, 0.8f, 5.2f));
	AddFacilityPart(TEXT("WallEast"),       CubeMesh, FVector(3400.0f, 0.0f, 260.0f),     FVector(0.8f, 61.0f, 5.2f));
	AddFacilityPart(TEXT("WallWestLeft"),   CubeMesh, FVector(-3400.0f, -1750.0f, 260.0f),FVector(0.8f, 27.0f, 5.2f));
	AddFacilityPart(TEXT("WallWestRight"),  CubeMesh, FVector(-3400.0f, 1750.0f, 260.0f), FVector(0.8f, 27.0f, 5.2f));

	// Sally port vehicle intake gate & overhead canopy
	AddFacilityPart(TEXT("SallyPortCanopy"), CubeMesh, FVector(-3350.0f, 0.0f, 500.0f),  FVector(4.2f, 9.5f, 0.8f));
	AddFacilityPart(TEXT("SallyPortPillarL"),CubeMesh, FVector(-3350.0f, -440.0f, 250.0f),FVector(0.8f, 0.8f, 5.0f));
	AddFacilityPart(TEXT("SallyPortPillarR"),CubeMesh, FVector(-3350.0f, 440.0f, 250.0f), FVector(0.8f, 0.8f, 5.0f));
	AddFacilityPart(TEXT("SallyPortGate"),   CubeMesh, FVector(-3400.0f, 0.0f, 210.0f),  FVector(0.25f, 7.6f, 4.2f));

	// Four corner watch towers (cylindrical shafts + square observation cabs + roofs)
	const FVector TowerCoords[] = {
		FVector(-3380.0f, -3030.0f, 0.0f),
		FVector(-3380.0f,  3030.0f, 0.0f),
		FVector( 3380.0f, -3030.0f, 0.0f),
		FVector( 3380.0f,  3030.0f, 0.0f)
	};
	for (int32 Idx = 0; Idx < 4; ++Idx)
	{
		AddFacilityPart(FString::Printf(TEXT("TowerShaft_%d"), Idx), CylinderMesh, TowerCoords[Idx] + FVector(0.0f, 0.0f, 420.0f), FVector(2.8f, 2.8f, 8.4f));
		AddFacilityPart(FString::Printf(TEXT("TowerCab_%d"), Idx),   CubeMesh,     TowerCoords[Idx] + FVector(0.0f, 0.0f, 920.0f), FVector(4.0f, 4.0f, 2.2f));
		AddFacilityPart(FString::Printf(TEXT("TowerRoof_%d"), Idx),  CubeMesh,     TowerCoords[Idx] + FVector(0.0f, 0.0f, 1060.0f),FVector(4.8f, 4.8f, 0.4f));
	}

	// Administration & Booking intake wing
	AddFacilityPart(TEXT("AdminBookingWing"), CubeMesh, FVector(-2200.0f, 0.0f, 230.0f),  FVector(10.0f, 18.0f, 4.6f));
	AddFacilityPart(TEXT("AdminBookingRoof"), CubeMesh, FVector(-2200.0f, 0.0f, 480.0f),  FVector(10.8f, 18.8f, 0.4f));

	// Cell Blocks A (Minimum), B (Medium), C (Maximum), D (Solitary/SHU)
	AddFacilityPart(TEXT("CellBlockA_Min"), CubeMesh, FVector(1200.0f, -1900.0f, 280.0f), FVector(18.0f, 10.0f, 5.6f));
	AddFacilityPart(TEXT("CellBlockB_Med"), CubeMesh, FVector(1200.0f,  1900.0f, 280.0f), FVector(18.0f, 10.0f, 5.6f));
	AddFacilityPart(TEXT("CellBlockC_Max"), CubeMesh, FVector(2400.0f,     0.0f, 320.0f), FVector(10.0f, 24.0f, 6.4f));
	AddFacilityPart(TEXT("CellBlockD_SHU"), CubeMesh, FVector( 400.0f,  2300.0f, 220.0f), FVector( 9.0f,  7.0f, 4.4f));

	// Mess hall / Commissary & Workshop wing
	AddFacilityPart(TEXT("MessHallWing"),  CubeMesh, FVector(-600.0f, -2000.0f, 220.0f),  FVector(14.0f, 10.0f, 4.4f));
	AddFacilityPart(TEXT("WorkshopWing"),  CubeMesh, FVector(-600.0f,  2000.0f, 220.0f),  FVector(12.0f,  9.0f, 4.4f));

	// Central recreation yard basketball court & hoops
	AddFacilityPart(TEXT("YardCourtSlab"),   CubeMesh,     FVector(250.0f, 0.0f, 4.0f),     FVector(14.0f, 8.0f, 0.08f), FRotator::ZeroRotator, false);
	AddFacilityPart(TEXT("YardHoopPostW"),   CylinderMesh, FVector(-420.0f, 0.0f, 155.0f),  FVector(0.2f, 0.2f, 3.1f));
	AddFacilityPart(TEXT("YardHoopBoardW"),  CubeMesh,     FVector(-400.0f, 0.0f, 290.0f),  FVector(0.12f, 1.8f, 1.1f));
	AddFacilityPart(TEXT("YardHoopPostE"),   CylinderMesh, FVector(920.0f, 0.0f, 155.0f),   FVector(0.2f, 0.2f, 3.1f));
	AddFacilityPart(TEXT("YardHoopBoardE"),  CubeMesh,     FVector(900.0f, 0.0f, 290.0f),   FVector(0.12f, 1.8f, 1.1f));
}

void ACountyPrisonFacility::SetFacilityHourOfDay(float NewHour0To24)
{
	CurrentHourOfDay = FMath::Fmod(NewHour0To24, 24.0f);
	if (CurrentHourOfDay < 0.0f) { CurrentHourOfDay += 24.0f; }
	RefreshFacilitySignageAndLighting();
}

int32 ACountyPrisonFacility::AdmitInmateBP(
	int32 SourceCaseId,
	const FString& ActorId,
	const FString& DisplayName,
	int64 SentenceDays,
	int64 RequiredActiveHours,
	bool bViolentOffense,
	int64 EscrowedCashCents)
{
	const TArray<FCountyPrisonEscrowedProperty> EmptyProps;
	const int32 CustodyId = Sim.AdmitInmate(SourceCaseId, ActorId, DisplayName, SentenceDays, RequiredActiveHours, bViolentOffense, 0, EscrowedCashCents, EmptyProps, true);
	if (CustodyId > 0)
	{
		Sim.CompleteFullIntakePipeline(CustodyId);
		RefreshFacilitySignageAndLighting();
	}
	return CustodyId;
}

bool ACountyPrisonFacility::AssignInmateJob(int32 CustodyId, ECountyPrisonJob Job)
{
	return Sim.AssignJob(CustodyId, Job);
}

int64 ACountyPrisonFacility::CompleteInmateShift(int32 CustodyId, float SkillMultiplier)
{
	return Sim.CompleteJobShift(CustodyId, SkillMultiplier);
}

bool ACountyPrisonFacility::BuyCommissaryItem(int32 CustodyId, const FString& ItemId, int32 Quantity, FString& OutReason)
{
	return Sim.PurchaseCommissaryItem(CustodyId, ItemId, Quantity, OutReason);
}

FCountyPrisonParoleHearingResult ACountyPrisonFacility::HoldParoleHearing(int32 CustodyId, int64 HearingSeed)
{
	return Sim.ConductParoleHearing(CustodyId, HearingSeed);
}

FCountyPrisonReleaseReceipt ACountyPrisonFacility::ReleaseInmate(int32 CustodyId, bool bParole)
{
	const FCountyPrisonReleaseReceipt Receipt = Sim.ExecuteReleasePipeline(CustodyId, bParole);
	RefreshFacilitySignageAndLighting();
	return Receipt;
}

FCountyPrisonFacilitySummary ACountyPrisonFacility::GetFacilitySummary() const
{
	return Sim.GetSummary(CurrentHourOfDay);
}

void ACountyPrisonFacility::RefreshFacilitySignageAndLighting()
{
	const FCountyPrisonFacilitySummary Summary = GetFacilitySummary();
	const bool bNight = (CurrentHourOfDay < 6.5f || CurrentHourOfDay >= 19.0f);

	if (StatusBoardText)
	{
		const FString Line = FString::Printf(
			TEXT("PHASE: %s  |  OCCUPANCY: %d/%d  |  ACTIVE: %d"),
			*GetSchedulePhaseLabel(Summary.CurrentPhase),
			Summary.OccupiedBeds,
			Summary.TotalBeds,
			Summary.ActiveInmates);
		StatusBoardText->SetText(FText::FromString(Line));
	}

	const float YardIntensity = bNight ? 18000.0f : 2500.0f;
	if (YardLightWest)  { YardLightWest->SetIntensity(YardIntensity); }
	if (YardLightEast)  { YardLightEast->SetIntensity(YardIntensity); }
	if (SallyPortLight) { SallyPortLight->SetIntensity(bNight ? 11000.0f : 4000.0f); }
}

// ============================================================================
// ACountyCourthouseBuilding (Procedural Classical Architecture)
// ============================================================================

ACountyCourthouseBuilding::ACountyCourthouseBuilding()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	CourthouseBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("CourthouseBounds"));
	CourthouseBounds->SetupAttachment(Root);
	CourthouseBounds->SetBoxExtent(FVector(1900.0f, 1600.0f, 900.0f));
	CourthouseBounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	UStaticMesh* CubeMesh = CubeFinder.Succeeded() ? CubeFinder.Object : nullptr;
	UStaticMesh* CylinderMesh = CylinderFinder.Succeeded() ? CylinderFinder.Object : nullptr;

	BuildProceduralCourthouse(CubeMesh, CylinderMesh);

	PedimentSignText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("PedimentSignText"));
	PedimentSignText->SetupAttachment(Root);
	PedimentSignText->SetRelativeLocation(FVector(-1285.0f, 0.0f, 895.0f));
	PedimentSignText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	PedimentSignText->SetHorizontalAlignment(EHTA_Center);
	PedimentSignText->SetWorldSize(58.0f);
	PedimentSignText->SetText(FText::FromString(TEXT("ENTERPRISE COUNTY COURTHOUSE")));

	DocketBoardText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("DocketBoardText"));
	DocketBoardText->SetupAttachment(Root);
	DocketBoardText->SetRelativeLocation(FVector(-1265.0f, -520.0f, 340.0f));
	DocketBoardText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	DocketBoardText->SetHorizontalAlignment(EHTA_Center);
	DocketBoardText->SetWorldSize(28.0f);
	DocketBoardText->SetText(FText::FromString(TEXT("DOCKET: NO ACTIVE HEARING")));

	PorticoLightLeft = CreateDefaultSubobject<UPointLightComponent>(TEXT("PorticoLightLeft"));
	PorticoLightLeft->SetupAttachment(Root);
	PorticoLightLeft->SetRelativeLocation(FVector(-1180.0f, -420.0f, 520.0f));
	PorticoLightLeft->SetIntensity(7500.0f);
	PorticoLightLeft->SetAttenuationRadius(1400.0f);

	PorticoLightRight = CreateDefaultSubobject<UPointLightComponent>(TEXT("PorticoLightRight"));
	PorticoLightRight->SetupAttachment(Root);
	PorticoLightRight->SetRelativeLocation(FVector(-1180.0f, 420.0f, 520.0f));
	PorticoLightRight->SetIntensity(7500.0f);
	PorticoLightRight->SetAttenuationRadius(1400.0f);

	CourtroomLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("CourtroomLight"));
	CourtroomLight->SetupAttachment(Root);
	CourtroomLight->SetRelativeLocation(FVector(250.0f, 0.0f, 680.0f));
	CourtroomLight->SetIntensity(11000.0f);
	CourtroomLight->SetAttenuationRadius(2000.0f);
}

void ACountyCourthouseBuilding::BeginPlay()
{
	Super::BeginPlay();
}

UStaticMeshComponent* ACountyCourthouseBuilding::AddCourthousePart(
	const FString& PartName,
	UStaticMesh* Mesh,
	const FVector& RelLocation,
	const FVector& RelScale,
	const FRotator& RelRotation,
	bool bCollisionEnabled)
{
	UStaticMeshComponent* Comp = CreateDefaultSubobject<UStaticMeshComponent>(*PartName);
	if (!Comp)
	{
		return nullptr;
	}
	Comp->SetupAttachment(Root);
	if (Mesh)
	{
		Comp->SetStaticMesh(Mesh);
	}
	Comp->SetRelativeLocation(RelLocation);
	Comp->SetRelativeScale3D(RelScale);
	Comp->SetRelativeRotation(RelRotation);
	Comp->SetCollisionEnabled(bCollisionEnabled ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	return Comp;
}

void ACountyCourthouseBuilding::BuildProceduralCourthouse(UStaticMesh* CubeMesh, UStaticMesh* CylinderMesh)
{
	// Raised classical podium & grand entrance steps (-X front facade)
	AddCourthousePart(TEXT("PodiumBase"), CubeMesh, FVector(100.0f, 0.0f, 60.0f),     FVector(29.0f, 26.0f, 1.2f));
	AddCourthousePart(TEXT("Step1"),      CubeMesh, FVector(-1420.0f, 0.0f, 15.0f),   FVector(2.2f, 14.0f, 0.3f));
	AddCourthousePart(TEXT("Step2"),      CubeMesh, FVector(-1340.0f, 0.0f, 45.0f),   FVector(1.8f, 13.6f, 0.3f));
	AddCourthousePart(TEXT("Step3"),      CubeMesh, FVector(-1260.0f, 0.0f, 75.0f),   FVector(1.4f, 13.2f, 0.3f));

	// Exterior masonry shell
	AddCourthousePart(TEXT("RearWall"),        CubeMesh, FVector(1420.0f, 0.0f, 520.0f),    FVector(0.8f, 24.0f, 8.2f));
	AddCourthousePart(TEXT("LeftWall"),        CubeMesh, FVector(220.0f, -1180.0f, 520.0f), FVector(24.0f, 0.8f, 8.2f));
	AddCourthousePart(TEXT("RightWall"),       CubeMesh, FVector(220.0f,  1180.0f, 520.0f), FVector(24.0f, 0.8f, 8.2f));
	AddCourthousePart(TEXT("FrontWallLeft"),   CubeMesh, FVector(-940.0f, -680.0f, 520.0f), FVector(0.8f, 10.2f, 8.2f));
	AddCourthousePart(TEXT("FrontWallRight"),  CubeMesh, FVector(-940.0f,  680.0f, 520.0f), FVector(0.8f, 10.2f, 8.2f));
	AddCourthousePart(TEXT("FrontTransom"),    CubeMesh, FVector(-940.0f,    0.0f, 740.0f), FVector(0.8f,  3.8f, 3.8f));
	AddCourthousePart(TEXT("MainRoofSlab"),    CubeMesh, FVector(220.0f,     0.0f, 950.0f), FVector(25.2f, 25.0f, 0.6f));

	// Double entry doors
	EntryDoorLeft = AddCourthousePart(TEXT("EntryDoorLeft"),  CubeMesh, FVector(-940.0f, -95.0f, 320.0f), FVector(0.22f, 1.75f, 4.0f));
	EntryDoorRight = AddCourthousePart(TEXT("EntryDoorRight"), CubeMesh, FVector(-940.0f,  95.0f, 320.0f), FVector(0.22f, 1.75f, 4.0f));

	// Six grand cylindrical portico columns
	const float ColYs[6] = { -960.0f, -580.0f, -240.0f, 240.0f, 580.0f, 960.0f };
	for (int32 Idx = 0; Idx < 6; ++Idx)
	{
		AddCourthousePart(FString::Printf(TEXT("PorticoCol_%d"), Idx), CylinderMesh,
			FVector(-1220.0f, ColYs[Idx], 470.0f), FVector(0.95f, 0.95f, 7.2f));
		AddCourthousePart(FString::Printf(TEXT("PorticoPlinth_%d"), Idx), CubeMesh,
			FVector(-1220.0f, ColYs[Idx], 130.0f), FVector(1.3f, 1.3f, 0.4f));
	}

	// Entablature & stepped triangular pediment
	AddCourthousePart(TEXT("Entablature"), CubeMesh, FVector(-1180.0f, 0.0f, 895.0f), FVector(2.8f, 22.8f, 1.3f));
	AddCourthousePart(TEXT("PedimentTier1"), CubeMesh, FVector(-1180.0f, 0.0f, 990.0f), FVector(2.4f, 18.0f, 0.7f));
	AddCourthousePart(TEXT("PedimentTier2"), CubeMesh, FVector(-1180.0f, 0.0f, 1055.0f), FVector(2.4f, 12.0f, 0.65f));
	AddCourthousePart(TEXT("PedimentTier3"), CubeMesh, FVector(-1180.0f, 0.0f, 1115.0f), FVector(2.4f,  6.0f, 0.6f));

	// Central rotunda drum & cupola dome
	AddCourthousePart(TEXT("CupolaDrum"), CylinderMesh, FVector(200.0f, 0.0f, 1140.0f), FVector(6.8f, 6.8f, 3.4f));
	AddCourthousePart(TEXT("CupolaRing"), CylinderMesh, FVector(200.0f, 0.0f, 1320.0f), FVector(7.4f, 7.4f, 0.45f));
	AddCourthousePart(TEXT("CupolaDomeBase"), CylinderMesh, FVector(200.0f, 0.0f, 1420.0f), FVector(5.4f, 5.4f, 1.6f));
	AddCourthousePart(TEXT("CupolaLantern"), CylinderMesh, FVector(200.0f, 0.0f, 1560.0f), FVector(1.6f, 1.6f, 1.4f));
	AddCourthousePart(TEXT("CupolaSpire"), CylinderMesh, FVector(200.0f, 0.0f, 1710.0f), FVector(0.28f, 0.28f, 2.0f));

	// Interior Courtroom furnishings
	AddCourthousePart(TEXT("JudgeDais"),       CubeMesh, FVector(1020.0f,    0.0f, 155.0f), FVector(3.4f, 6.8f, 0.7f));
	AddCourthousePart(TEXT("JudgeBench"),      CubeMesh, FVector( 930.0f,    0.0f, 235.0f), FVector(1.2f, 5.2f, 1.2f));
	AddCourthousePart(TEXT("WitnessStand"),    CubeMesh, FVector( 840.0f, -380.0f, 200.0f), FVector(1.3f, 1.3f, 1.1f));
	AddCourthousePart(TEXT("JuryBoxPlatform"), CubeMesh, FVector( 360.0f, -850.0f, 145.0f), FVector(5.6f, 3.0f, 0.5f));
	AddCourthousePart(TEXT("JuryRail"),        CubeMesh, FVector( 360.0f, -695.0f, 205.0f), FVector(5.6f, 0.2f, 1.0f));
	AddCourthousePart(TEXT("ProsecutionTbl"),  CubeMesh, FVector( 430.0f, -240.0f, 165.0f), FVector(1.4f, 2.6f, 0.9f));
	AddCourthousePart(TEXT("DefenseTbl"),      CubeMesh, FVector( 430.0f,  240.0f, 165.0f), FVector(1.4f, 2.6f, 0.9f));
	AddCourthousePart(TEXT("GalleryDivider"),  CubeMesh, FVector( 120.0f,    0.0f, 175.0f), FVector(0.25f, 14.0f, 1.0f));

	// Spectator gallery benches
	for (int32 Row = 0; Row < 3; ++Row)
	{
		const float BenchX = -160.0f - Row * 210.0f;
		AddCourthousePart(FString::Printf(TEXT("BenchLeft_%d"), Row),  CubeMesh, FVector(BenchX, -420.0f, 155.0f), FVector(0.9f, 5.2f, 0.6f));
		AddCourthousePart(FString::Printf(TEXT("BenchRight_%d"), Row), CubeMesh, FVector(BenchX,  420.0f, 155.0f), FVector(0.9f, 5.2f, 0.6f));
	}

	// Ceremonial exterior flagpole
	AddCourthousePart(TEXT("Flagpole"), CylinderMesh, FVector(-1560.0f, 920.0f, 540.0f), FVector(0.16f, 0.16f, 10.8f));
}

void ACountyCourthouseBuilding::SetActiveDocketStatus(const FString& CaseNumber, const FString& Headline, bool bCourtInSession)
{
	ActiveCaseNumber = CaseNumber.IsEmpty() ? TEXT("NO ACTIVE HEARING") : CaseNumber;
	bInSession = bCourtInSession;

	if (DocketBoardText)
	{
		const FString Text = bCourtInSession
			? FString::Printf(TEXT("IN SESSION: %s - %s"), *ActiveCaseNumber, *Headline)
			: FString::Printf(TEXT("DOCKET: %s"), *ActiveCaseNumber);
		DocketBoardText->SetText(FText::FromString(Text));
	}
	if (CourtroomLight)
	{
		CourtroomLight->SetIntensity(bCourtInSession ? 18000.0f : 7000.0f);
	}
}

void ACountyCourthouseBuilding::SetDoorsOpen(bool bOpen)
{
	bDoorsOpen = bOpen;
	if (EntryDoorLeft)
	{
		EntryDoorLeft->SetRelativeLocation(FVector(-940.0f, bOpen ? -245.0f : -95.0f, 320.0f));
		EntryDoorLeft->SetCollisionEnabled(bOpen ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	}
	if (EntryDoorRight)
	{
		EntryDoorRight->SetRelativeLocation(FVector(-940.0f, bOpen ? 245.0f : 95.0f, 320.0f));
		EntryDoorRight->SetCollisionEnabled(bOpen ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	}
}
