// Copyright Epic Games, Inc. All Rights Reserved.

#include "Lifecycle/CountyPlayerProgressionAndNeeds.h"

#include "Math/UnrealMathUtility.h"
#include "Misc/DateTime.h"

namespace
{
	/** Lookup table for XP required to go from Level L to Level L+1 (index = L, 1..19). */
	constexpr int64 GSkillXpCurve[21] =
	{
		0,     // unused (0)
		120,   // 1 -> 2
		210,   // 2 -> 3
		330,   // 3 -> 4
		480,   // 4 -> 5
		660,   // 5 -> 6
		880,   // 6 -> 7
		1140,  // 7 -> 8
		1450,  // 8 -> 9
		1810,  // 9 -> 10
		2230,  // 10 -> 11
		2710,  // 11 -> 12
		3260,  // 12 -> 13
		3890,  // 13 -> 14
		4600,  // 14 -> 15
		5400,  // 15 -> 16
		6300,  // 16 -> 17
		7310,  // 17 -> 18
		8440,  // 18 -> 19
		9700,  // 19 -> 20
		0      // 20 (cap)
	};

	FCountyNeedConsumableEffect MakeConsumable(
		const TCHAR* Id,
		const TCHAR* Name,
		float Hunger,
		float Thirst,
		float Energy,
		float Hygiene,
		float Stress,
		float Fitness,
		float Morale,
		float Warmth,
		float Health,
		bool bGrantsStatus,
		ECountyNeedStatusEffect Status,
		float StatusSec,
		bool bClearsInjured = false)
	{
		FCountyNeedConsumableEffect E;
		E.EffectId = FName(Id);
		E.DisplayName = FText::FromString(Name);
		E.HungerDelta = Hunger;
		E.ThirstDelta = Thirst;
		E.EnergyDelta = Energy;
		E.HygieneDelta = Hygiene;
		E.StressDelta = Stress;
		E.FitnessDelta = Fitness;
		E.MoraleDelta = Morale;
		E.WarmthDelta = Warmth;
		E.HealthDelta = Health;
		E.bGrantsStatus = bGrantsStatus;
		E.GrantedStatus = Status;
		E.StatusDurationSeconds = StatusSec;
		E.bClearsInjured = bClearsInjured;
		return E;
	}

	FCountyPerkDefinition MakePerk(
		const TCHAR* Id,
		const TCHAR* Name,
		const TCHAR* Desc,
		ECountySkillType Skill,
		int32 Tier,
		int32 ReqLevel,
		const TCHAR* Prereq,
		int32 Cost,
		const FCountyPerkModifiers& Mods)
	{
		FCountyPerkDefinition P;
		P.PerkId = FName(Id);
		P.DisplayName = FText::FromString(Name);
		P.Description = FText::FromString(Desc);
		P.PrimarySkill = Skill;
		P.Tier = Tier;
		P.RequiredSkillLevel = ReqLevel;
		P.PrerequisitePerkId = (Prereq && Prereq[0] != TEXT('\0')) ? FName(Prereq) : NAME_None;
		P.PerkPointCost = Cost;
		P.Modifiers = Mods;
		return P;
	}

	FCountyAchievementDefinition MakeAchievement(
		const TCHAR* Id,
		const TCHAR* Title,
		const TCHAR* Desc,
		ECountyAchievementCategory Category,
		int64 Target,
		int32 Points,
		int32 PerkPts,
		int64 CashCents,
		const TCHAR* TitleTag,
		bool bHidden = false)
	{
		FCountyAchievementDefinition A;
		A.AchievementId = FName(Id);
		A.Title = FText::FromString(Title);
		A.Description = FText::FromString(Desc);
		A.Category = Category;
		A.TargetValue = FMath::Max<int64>(1, Target);
		A.RewardPoints = Points;
		A.RewardPerkPoints = PerkPts;
		A.RewardCashCents = CashCents;
		A.RewardTitleTag = (TitleTag && TitleTag[0] != TEXT('\0')) ? FName(TitleTag) : NAME_None;
		A.bHidden = bHidden;
		return A;
	}

	bool IsDebuffEffect(ECountyNeedStatusEffect Effect)
	{
		switch (Effect)
		{
		case ECountyNeedStatusEffect::Exhausted:
		case ECountyNeedStatusEffect::Dehydrated:
		case ECountyNeedStatusEffect::Stressed:
		case ECountyNeedStatusEffect::Injured:
		case ECountyNeedStatusEffect::Cold:
		case ECountyNeedStatusEffect::Overheated:
			return true;
		default:
			return false;
		}
	}

	int32 GetMaxStacksForEffect(ECountyNeedStatusEffect Effect)
	{
		switch (Effect)
		{
		case ECountyNeedStatusEffect::Caffeinated: return 2;
		case ECountyNeedStatusEffect::Focused:     return 2;
		case ECountyNeedStatusEffect::Inspired:    return 2;
		default:                                   return 1;
		}
	}

	FName MakeSkillAchievId(ECountySkillType Skill, bool bGrandmaster)
	{
		switch (Skill)
		{
		case ECountySkillType::Driving:     return bGrandmaster ? FName(TEXT("ach.drive.grandmaster")) : FName(TEXT("ach.drive.journeyman"));
		case ECountySkillType::Wrenching:   return bGrandmaster ? FName(TEXT("ach.career.master_wrench")) : FName(TEXT("ach.career.first_wrench"));
		case ECountySkillType::Sales:       return bGrandmaster ? FName(TEXT("ach.biz.closer_pro")) : FName(TEXT("ach.biz.first_sale"));
		case ECountySkillType::Culinary:    return bGrandmaster ? FName(TEXT("ach.career.executive_chef")) : NAME_None;
		case ECountySkillType::Finance:     return bGrandmaster ? FName(TEXT("ach.biz.cfo_rank")) : NAME_None;
		case ECountySkillType::Law:         return bGrandmaster ? FName(TEXT("ach.civic.counselor")) : NAME_None;
		case ECountySkillType::Athletics:   return bGrandmaster ? FName(TEXT("ach.surv.iron_body")) : NAME_None;
		default:                            return NAME_None;
		}
	}
}

// =============================================================================
// FCountyNeedState helpers
// =============================================================================

float FCountyNeedState::GetValue(ECountyNeedType Type) const
{
	switch (Type)
	{
	case ECountyNeedType::Hunger:  return Hunger;
	case ECountyNeedType::Thirst:  return Thirst;
	case ECountyNeedType::Energy:  return Energy;
	case ECountyNeedType::Hygiene: return Hygiene;
	case ECountyNeedType::Stress:  return Stress;
	case ECountyNeedType::Fitness: return Fitness;
	case ECountyNeedType::Morale:  return Morale;
	case ECountyNeedType::Warmth:  return Warmth;
	default:                       return 0.0f;
	}
}

void FCountyNeedState::SetValue(ECountyNeedType Type, float NewValue)
{
	const float Clamped = FMath::Clamp(NewValue, 0.0f, 100.0f);
	switch (Type)
	{
	case ECountyNeedType::Hunger:  Hunger = Clamped; break;
	case ECountyNeedType::Thirst:  Thirst = Clamped; break;
	case ECountyNeedType::Energy:  Energy = Clamped; break;
	case ECountyNeedType::Hygiene: Hygiene = Clamped; break;
	case ECountyNeedType::Stress:  Stress = Clamped; break;
	case ECountyNeedType::Fitness: Fitness = Clamped; break;
	case ECountyNeedType::Morale:  Morale = Clamped; break;
	case ECountyNeedType::Warmth:  Warmth = Clamped; break;
	default: break;
	}
}

void FCountyNeedState::AddDelta(ECountyNeedType Type, float Delta)
{
	SetValue(Type, GetValue(Type) + Delta);
}

void FCountyNeedState::ClampAll()
{
	Hunger = FMath::Clamp(Hunger, 0.0f, 100.0f);
	Thirst = FMath::Clamp(Thirst, 0.0f, 100.0f);
	Energy = FMath::Clamp(Energy, 0.0f, 100.0f);
	Hygiene = FMath::Clamp(Hygiene, 0.0f, 100.0f);
	Stress = FMath::Clamp(Stress, 0.0f, 100.0f);
	Fitness = FMath::Clamp(Fitness, 0.0f, 100.0f);
	Morale = FMath::Clamp(Morale, 0.0f, 100.0f);
	Warmth = FMath::Clamp(Warmth, 0.0f, 100.0f);
	WellnessHealth = FMath::Clamp(WellnessHealth, 0.0f, 100.0f);
	ClothingInsulation = FMath::Clamp(ClothingInsulation, 0.0f, 1.0f);
	CheckupCooldownSeconds = FMath::Max(0.0f, CheckupCooldownSeconds);
}

// =============================================================================
// FCountyPerkModifiers helpers
// =============================================================================

void FCountyPerkModifiers::AddFrom(const FCountyPerkModifiers& Other)
{
	WorkDurationReductionBps += Other.WorkDurationReductionBps;
	MaterialSavingsBps += Other.MaterialSavingsBps;
	SalePriceBonusBps += Other.SalePriceBonusBps;
	PurchaseDiscountBps += Other.PurchaseDiscountBps;
	XpGainBonusBps += Other.XpGainBonusBps;
	NeedDecayReductionBps += Other.NeedDecayReductionBps;
	CarryWeightBonusGrams += Other.CarryWeightBonusGrams;
	RepairBonusBps += Other.RepairBonusBps;
	FuelEfficiencyBps += Other.FuelEfficiencyBps;
	LegalFeeReductionBps += Other.LegalFeeReductionBps;
	CritQualityChanceBps += Other.CritQualityChanceBps;
	QualityBonusBps += Other.QualityBonusBps;
	InterestRateBonusBps += Other.InterestRateBonusBps;
	HospitalityTipBonusBps += Other.HospitalityTipBonusBps;
	HealthRegenBonusPerHour += Other.HealthRegenBonusPerHour;
	MaxStaminaBonus += Other.MaxStaminaBonus;
	FarmingYieldBonusBps += Other.FarmingYieldBonusBps;
}

void FCountyPerkModifiers::ClampToDesignBounds()
{
	WorkDurationReductionBps = FMath::Clamp(WorkDurationReductionBps, 0, UCountyPlayerProgressionSubsystem::MaxWorkDurationReductionBpsCap);
	MaterialSavingsBps = FMath::Clamp(MaterialSavingsBps, 0, 3500);
	SalePriceBonusBps = FMath::Clamp(SalePriceBonusBps, 0, 3000);
	PurchaseDiscountBps = FMath::Clamp(PurchaseDiscountBps, 0, 2500);
	XpGainBonusBps = FMath::Clamp(XpGainBonusBps, 0, 5000);
	NeedDecayReductionBps = FMath::Clamp(NeedDecayReductionBps, 0, 4000);
	CarryWeightBonusGrams = FMath::Clamp(CarryWeightBonusGrams, 0, 50000);
	RepairBonusBps = FMath::Clamp(RepairBonusBps, 0, 5000);
	FuelEfficiencyBps = FMath::Clamp(FuelEfficiencyBps, 0, 3500);
	LegalFeeReductionBps = FMath::Clamp(LegalFeeReductionBps, 0, 4000);
	CritQualityChanceBps = FMath::Clamp(CritQualityChanceBps, 0, 4500);
	QualityBonusBps = FMath::Clamp(QualityBonusBps, 0, 3000);
	InterestRateBonusBps = FMath::Clamp(InterestRateBonusBps, 0, 500);
	HospitalityTipBonusBps = FMath::Clamp(HospitalityTipBonusBps, 0, 3500);
	HealthRegenBonusPerHour = FMath::Clamp(HealthRegenBonusPerHour, 0.0f, 15.0f);
	MaxStaminaBonus = FMath::Clamp(MaxStaminaBonus, 0.0f, 60.0f);
	FarmingYieldBonusBps = FMath::Clamp(FarmingYieldBonusBps, 0, 4000);
}

// =============================================================================
// Subsystem lifecycle
// =============================================================================

void UCountyPlayerProgressionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	EnsureInitialized();
}

void UCountyPlayerProgressionSubsystem::Deinitialize()
{
	Super::Deinitialize();
}

void UCountyPlayerProgressionSubsystem::EnsureInitialized()
{
	if (bInitialized)
	{
		return;
	}

	bInitialized = true;
	RegisterActivityRates();
	RegisterConsumableEffects();
	RegisterSkillDefinitions();
	RegisterPerkDefinitions();
	RegisterAchievementDefinitions();
	ResetRuntimeState();
}

void UCountyPlayerProgressionSubsystem::ResetRuntimeState()
{
	NeedState = FCountyNeedState();
	RpgStats = FCountyPlayerStatsRecord();
	ActiveStatuses.Reset();
	ConsumedXpActionKeys.Reset();
	UnlockedPerks.Reset();
	CachedPerkModifiers = FCountyPerkModifiers();
	AvailablePerkPoints = 2; // Starter onboarding perk points
	SpentPerkPoints = 0;
	RespecCooldownRemainingSec = 0.0f;
	RecentUnlockedAchievements.Reset();
	TotalSimSecondsPlayed = 0;

	SkillProgress.Reset();
	for (const TPair<ECountySkillType, FCountySkillDefinition>& Pair : SkillDefinitions)
	{
		FCountySkillProgress P;
		P.Skill = Pair.Key;
		P.Level = MinSkillLevel;
		P.CurrentLevelXp = 0;
		P.TotalXpEarned = 0;
		P.TimesUsed = 0;
		P.MasteryRank = ECountySkillMasteryRank::Novice;
		SkillProgress.Add(Pair.Key, P);
	}

	AchievementProgress.Reset();
	for (const FName& Id : AchievementOrder)
	{
		FCountyAchievementProgress P;
		P.AchievementId = Id;
		P.CurrentValue = 0;
		P.bUnlocked = false;
		AchievementProgress.Add(Id, P);
	}

	EvaluateThresholdStatuses();
}

// =============================================================================
// Catalog registration
// =============================================================================

void UCountyPlayerProgressionSubsystem::RegisterActivityRates()
{
	ActivityRates.Reset();

	auto Add = [this](ECountyNeedActivity Act, float Hunger, float Thirst, float Energy, float Hygiene, float Stress, float Fitness, float Morale, float WarmthOffset)
	{
		FCountyNeedActivityRates R;
		R.Activity = Act;
		R.HungerPerHour = Hunger;
		R.ThirstPerHour = Thirst;
		R.EnergyPerHour = Energy;
		R.HygienePerHour = Hygiene;
		R.StressPerHour = Stress;
		R.FitnessPerHour = Fitness;
		R.MoralePerHour = Morale;
		R.ActivityWarmthOffset = WarmthOffset;
		ActivityRates.Add(Act, R);
	};

	//         Activity                    Hunger  Thirst  Energy  Hygiene  Stress  Fitness  Morale  WarmthOff
	Add(ECountyNeedActivity::Idle,         -2.0f,  -3.0f,  -1.2f,   -1.0f,   -1.5f,  -0.1f,   0.2f,    0.0f);
	Add(ECountyNeedActivity::Walking,      -3.5f,  -5.0f,  -3.2f,   -2.2f,   -0.8f,   0.6f,   0.5f,    2.5f);
	Add(ECountyNeedActivity::Sprinting,    -8.0f, -12.0f, -14.0f,   -7.5f,    2.0f,   2.8f,   0.0f,    9.0f);
	Add(ECountyNeedActivity::Working,      -5.5f,  -7.0f,  -7.5f,   -5.0f,    4.2f,   0.5f,  -0.8f,    3.0f);
	Add(ECountyNeedActivity::Driving,      -2.8f,  -4.2f,  -4.0f,   -1.5f,    2.5f,  -0.2f,   0.0f,    1.0f);
	Add(ECountyNeedActivity::Sleeping,     -1.2f,  -1.8f,  15.0f,   -0.8f,   -8.0f,   0.0f,   2.0f,    4.0f);
	Add(ECountyNeedActivity::Cooking,      -3.0f,  -4.5f,  -4.5f,   -2.8f,    0.8f,   0.1f,   1.8f,    6.0f);
	Add(ECountyNeedActivity::Combat,       -9.0f, -13.0f, -16.0f,   -8.0f,   12.0f,   1.8f,  -3.0f,    8.0f);
}

void UCountyPlayerProgressionSubsystem::RegisterConsumableEffects()
{
	ConsumableEffects.Reset();
	auto Reg = [this](const FCountyNeedConsumableEffect& E)
	{
		ConsumableEffects.Add(E.EffectId, E);
	};

	Reg(MakeConsumable(TEXT("consume.water"),        TEXT("Bottled Water"),         0.0f, 38.0f,  2.0f,  0.0f, -2.0f, 0.0f,  1.0f, -2.0f,  0.0f, false, ECountyNeedStatusEffect::WellFed,     0.0f));
	Reg(MakeConsumable(TEXT("consume.coffee"),       TEXT("Diner Coffee"),          0.0f, 10.0f, 22.0f,  0.0f,  2.0f, 0.0f,  4.0f,  5.0f,  0.0f, true,  ECountyNeedStatusEffect::Caffeinated, 3600.0f));
	Reg(MakeConsumable(TEXT("consume.energy_drink"), TEXT("County Spark Drink"),    2.0f, 18.0f, 34.0f,  0.0f,  6.0f, 0.0f,  3.0f,  0.0f,  0.0f, true,  ECountyNeedStatusEffect::Caffeinated, 5400.0f));
	Reg(MakeConsumable(TEXT("consume.sandwich"),     TEXT("Deli Sandwich"),        28.0f,  2.0f,  5.0f,  0.0f, -3.0f, 0.0f,  4.0f,  1.0f,  2.0f, false, ECountyNeedStatusEffect::WellFed,     0.0f));
	Reg(MakeConsumable(TEXT("consume.meal"),         TEXT("Hot Diner Meal"),       52.0f,  8.0f, 10.0f,  0.0f, -8.0f, 0.0f, 10.0f,  4.0f,  5.0f, true,  ECountyNeedStatusEffect::WellFed,     7200.0f));
	Reg(MakeConsumable(TEXT("consume.apple"),        TEXT("Orchard Apple"),        14.0f,  8.0f,  4.0f,  0.0f, -1.0f, 1.0f,  2.0f,  0.0f,  2.0f, false, ECountyNeedStatusEffect::WellFed,     0.0f));
	Reg(MakeConsumable(TEXT("consume.steak"),        TEXT("Seared Steak Plate"),   65.0f,  0.0f, 12.0f,  0.0f,-10.0f, 2.0f, 14.0f,  5.0f,  8.0f, true,  ECountyNeedStatusEffect::WellFed,     10800.0f));
	Reg(MakeConsumable(TEXT("consume.tea"),          TEXT("Herbal Tea"),            0.0f, 24.0f,  6.0f,  0.0f,-14.0f, 0.0f,  8.0f,  8.0f,  2.0f, true,  ECountyNeedStatusEffect::Focused,     3600.0f));
	Reg(MakeConsumable(TEXT("consume.milk"),         TEXT("Cold Farm Milk"),       14.0f, 22.0f,  5.0f,  0.0f, -2.0f, 1.5f,  3.0f, -3.0f,  3.0f, false, ECountyNeedStatusEffect::WellFed,     0.0f));
	Reg(MakeConsumable(TEXT("consume.medkit"),       TEXT("First Aid Kit"),         0.0f,  0.0f,  0.0f,  0.0f, -6.0f, 0.0f,  4.0f,  0.0f, 35.0f, false, ECountyNeedStatusEffect::WellRested,  0.0f, true));
	Reg(MakeConsumable(TEXT("consume.bandage"),      TEXT("Field Bandage"),         0.0f,  0.0f,  0.0f,  0.0f, -2.0f, 0.0f,  1.0f,  0.0f, 15.0f, false, ECountyNeedStatusEffect::WellRested,  0.0f, false));
	Reg(MakeConsumable(TEXT("consume.vitamins"),     TEXT("Daily Vitamins"),        0.0f,  0.0f,  8.0f,  0.0f, -4.0f, 2.0f,  5.0f,  0.0f,  6.0f, true,  ECountyNeedStatusEffect::Focused,     5400.0f));
	Reg(MakeConsumable(TEXT("consume.heat_pack"),    TEXT("Pocket Heat Pack"),      0.0f,  0.0f,  0.0f,  0.0f, -3.0f, 0.0f,  4.0f, 28.0f,  0.0f, false, ECountyNeedStatusEffect::WellFed,     0.0f));
	Reg(MakeConsumable(TEXT("consume.ice_pack"),     TEXT("Cooling Gel Pack"),      0.0f,  4.0f,  2.0f,  0.0f, -4.0f, 0.0f,  4.0f,-28.0f,  2.0f, false, ECountyNeedStatusEffect::WellFed,     0.0f));
	Reg(MakeConsumable(TEXT("consume.shower"),       TEXT("Hot Shower Refresh"),    0.0f,  0.0f,  8.0f, 65.0f,-12.0f, 0.0f, 10.0f,  8.0f,  0.0f, true,  ECountyNeedStatusEffect::Inspired,    3600.0f));
	Reg(MakeConsumable(TEXT("consume.pain_relief"),  TEXT("OTC Pain Reliever"),     0.0f,  0.0f,  0.0f,  0.0f,-10.0f, 0.0f,  6.0f,  0.0f, 12.0f, false, ECountyNeedStatusEffect::WellRested,  0.0f, true));
}

void UCountyPlayerProgressionSubsystem::RegisterSkillDefinitions()
{
	SkillDefinitions.Reset();

	auto AddSkill = [this](ECountySkillType Type, const TCHAR* Id, const TCHAR* Name, const TCHAR* Desc, ECountyNeedRpgStat Primary, ECountyNeedRpgStat Secondary)
	{
		FCountySkillDefinition D;
		D.Skill = Type;
		D.SkillId = FName(Id);
		D.DisplayName = FText::FromString(Name);
		D.Description = FText::FromString(Desc);
		D.PrimaryStat = Primary;
		D.SecondaryStat = Secondary;
		D.MaxDurationReductionBps = MaxWorkDurationReductionBpsCap;
		SkillDefinitions.Add(Type, D);
	};

	AddSkill(ECountySkillType::Driving,     TEXT("skill.driving"),     TEXT("Driving"),     TEXT("Precision handling, fuel economy, delivery speed, and towing control."), ECountyNeedRpgStat::Dexterity,    ECountyNeedRpgStat::Luck);
	AddSkill(ECountySkillType::Wrenching,   TEXT("skill.wrenching"),   TEXT("Wrenching"),   TEXT("Diagnostics, mechanical repair quality, fabrication, and salvage recovery."), ECountyNeedRpgStat::Intelligence, ECountyNeedRpgStat::Dexterity);
	AddSkill(ECountySkillType::Sales,       TEXT("skill.sales"),       TEXT("Sales"),       TEXT("Negotiation, retail conversion, appraisal accuracy, and dealer margins."), ECountyNeedRpgStat::Charm,        ECountyNeedRpgStat::Luck);
	AddSkill(ECountySkillType::Culinary,    TEXT("skill.culinary"),    TEXT("Culinary"),    TEXT("Meal prep speed, dish quality tiers, pantry efficiency, and menu craft."), ECountyNeedRpgStat::Dexterity,    ECountyNeedRpgStat::Intelligence);
	AddSkill(ECountySkillType::Hospitality, TEXT("skill.hospitality"), TEXT("Hospitality"), TEXT("Guest satisfaction, motel turnover, diner service tips, and de-escalation."), ECountyNeedRpgStat::Charm,        ECountyNeedRpgStat::Endurance);
	AddSkill(ECountySkillType::Farming,     TEXT("skill.farming"),     TEXT("Farming"),     TEXT("Crop yields, soil rotation, harvest pace, and orchard preservation."), ECountyNeedRpgStat::Endurance,    ECountyNeedRpgStat::Strength);
	AddSkill(ECountySkillType::Law,         TEXT("skill.law"),         TEXT("Law"),         TEXT("Contracts, regulatory filings, permits, court prep, and compliance."), ECountyNeedRpgStat::Intelligence, ECountyNeedRpgStat::Charm);
	AddSkill(ECountySkillType::Rhetoric,    TEXT("skill.rhetoric"),    TEXT("Rhetoric"),    TEXT("Persuasion, public speaking, dispute mediation, and civic influence."), ECountyNeedRpgStat::Charm,        ECountyNeedRpgStat::Intelligence);
	AddSkill(ECountySkillType::Athletics,   TEXT("skill.athletics"),   TEXT("Athletics"),   TEXT("Carry stamina, sprint recovery, injury resilience, and physical labor."), ECountyNeedRpgStat::Strength,     ECountyNeedRpgStat::Endurance);
	AddSkill(ECountySkillType::Finance,     TEXT("skill.finance"),     TEXT("Finance"),     TEXT("Bookkeeping, pricing models, lending discipline, and investment timing."), ECountyNeedRpgStat::Intelligence, ECountyNeedRpgStat::Luck);
}

void UCountyPlayerProgressionSubsystem::RegisterPerkDefinitions()
{
	PerkDefinitions.Reset();
	PerkOrder.Reset();

	auto Add = [this](const FCountyPerkDefinition& Def)
	{
		PerkDefinitions.Add(Def.PerkId, Def);
		PerkOrder.Add(Def.PerkId);
	};

	// --- 1. Driving (4 perks) ---
	{
		FCountyPerkModifiers M; M.FuelEfficiencyBps = 500;
		Add(MakePerk(TEXT("perk.drv.eco_throttle"), TEXT("Eco Throttle"), TEXT("-5% fuel burn while driving."), ECountySkillType::Driving, 1, 2, nullptr, 1, M));
	}
	{
		FCountyPerkModifiers M; M.WorkDurationReductionBps = 350; M.FuelEfficiencyBps = 400;
		Add(MakePerk(TEXT("perk.drv.route_reader"), TEXT("Route Reader"), TEXT("-3.5% haul/delivery time and -4% fuel burn."), ECountySkillType::Driving, 2, 6, TEXT("perk.drv.eco_throttle"), 1, M));
	}
	{
		FCountyPerkModifiers M; M.NeedDecayReductionBps = 400; M.SalePriceBonusBps = 200;
		Add(MakePerk(TEXT("perk.drv.highway_zen"), TEXT("Highway Zen"), TEXT("-4% need decay and +2% freight payout bonus."), ECountySkillType::Driving, 3, 11, TEXT("perk.drv.route_reader"), 2, M));
	}
	{
		FCountyPerkModifiers M; M.FuelEfficiencyBps = 800; M.WorkDurationReductionBps = 500; M.XpGainBonusBps = 400;
		Add(MakePerk(TEXT("perk.drv.county_ace"), TEXT("County Ace"), TEXT("-8% fuel burn, -5% driving job duration, +4% XP gain."), ECountySkillType::Driving, 4, 16, TEXT("perk.drv.highway_zen"), 2, M));
	}

	// --- 2. Wrenching (5 perks) ---
	{
		FCountyPerkModifiers M; M.RepairBonusBps = 600;
		Add(MakePerk(TEXT("perk.wrn.steady_torque"), TEXT("Steady Torque"), TEXT("+6% repair condition restoration."), ECountySkillType::Wrenching, 1, 2, nullptr, 1, M));
	}
	{
		FCountyPerkModifiers M; M.MaterialSavingsBps = 500;
		Add(MakePerk(TEXT("perk.wrn.scrap_saver"), TEXT("Scrap Saver"), TEXT("5% material savings across bench crafting."), ECountySkillType::Wrenching, 2, 5, TEXT("perk.wrn.steady_torque"), 1, M));
	}
	{
		FCountyPerkModifiers M; M.WorkDurationReductionBps = 450; M.RepairBonusBps = 700;
		Add(MakePerk(TEXT("perk.wrn.quick_bay"), TEXT("Quick Bay"), TEXT("-4.5% repair/assembly time and +7% repair bonus."), ECountySkillType::Wrenching, 2, 9, TEXT("perk.wrn.scrap_saver"), 1, M));
	}
	{
		FCountyPerkModifiers M; M.QualityBonusBps = 500; M.CritQualityChanceBps = 600;
		Add(MakePerk(TEXT("perk.wrn.micrometer_eye"), TEXT("Micrometer Eye"), TEXT("+5% crafted quality and +6% masterwork chance."), ECountySkillType::Wrenching, 3, 13, TEXT("perk.wrn.quick_bay"), 2, M));
	}
	{
		FCountyPerkModifiers M; M.RepairBonusBps = 1200; M.MaterialSavingsBps = 700; M.QualityBonusBps = 500;
		Add(MakePerk(TEXT("perk.wrn.master_machinist"), TEXT("Master Machinist"), TEXT("+12% repair bonus, +7% material savings, +5% quality."), ECountySkillType::Wrenching, 4, 18, TEXT("perk.wrn.micrometer_eye"), 3, M));
	}

	// --- 3. Sales (4 perks) ---
	{
		FCountyPerkModifiers M; M.SalePriceBonusBps = 300;
		Add(MakePerk(TEXT("perk.sls.warm_opener"), TEXT("Warm Opener"), TEXT("+3% sale price on customer transactions."), ECountySkillType::Sales, 1, 2, nullptr, 1, M));
	}
	{
		FCountyPerkModifiers M; M.PurchaseDiscountBps = 400;
		Add(MakePerk(TEXT("perk.sls.wholesale_eye"), TEXT("Wholesale Eye"), TEXT("4% discount on supplier purchases."), ECountySkillType::Sales, 2, 6, TEXT("perk.sls.warm_opener"), 1, M));
	}
	{
		FCountyPerkModifiers M; M.SalePriceBonusBps = 500; M.XpGainBonusBps = 300;
		Add(MakePerk(TEXT("perk.sls.lot_closer"), TEXT("Lot Closer"), TEXT("+5% sale price bonus and +3% XP gain."), ECountySkillType::Sales, 3, 11, TEXT("perk.sls.wholesale_eye"), 2, M));
	}
	{
		FCountyPerkModifiers M; M.SalePriceBonusBps = 700; M.PurchaseDiscountBps = 500;
		Add(MakePerk(TEXT("perk.sls.rainmaker"), TEXT("Rainmaker"), TEXT("+7% sale price and 5% wholesale discount."), ECountySkillType::Sales, 4, 16, TEXT("perk.sls.lot_closer"), 2, M));
	}

	// --- 4. Culinary (4 perks) ---
	{
		FCountyPerkModifiers M; M.QualityBonusBps = 400;
		Add(MakePerk(TEXT("perk.cul.knife_work"), TEXT("Clean Knife Work"), TEXT("+4% kitchen dish quality."), ECountySkillType::Culinary, 1, 2, nullptr, 1, M));
	}
	{
		FCountyPerkModifiers M; M.MaterialSavingsBps = 500; M.WorkDurationReductionBps = 300;
		Add(MakePerk(TEXT("perk.cul.zero_waste"), TEXT("Zero-Waste Pantry"), TEXT("5% ingredient savings and -3% prep time."), ECountySkillType::Culinary, 2, 6, TEXT("perk.cul.knife_work"), 1, M));
	}
	{
		FCountyPerkModifiers M; M.CritQualityChanceBps = 800; M.HospitalityTipBonusBps = 350;
		Add(MakePerk(TEXT("perk.cul.signature_sauce"), TEXT("Signature Sauce"), TEXT("+8% fine-dish chance and +3.5% diner tips."), ECountySkillType::Culinary, 3, 11, TEXT("perk.cul.zero_waste"), 2, M));
	}
	{
		FCountyPerkModifiers M; M.QualityBonusBps = 800; M.WorkDurationReductionBps = 400; M.SalePriceBonusBps = 400;
		Add(MakePerk(TEXT("perk.cul.blue_ribbon_chef"), TEXT("Blue Ribbon Chef"), TEXT("+8% quality, -4% prep time, +4% menu price."), ECountySkillType::Culinary, 4, 16, TEXT("perk.cul.signature_sauce"), 2, M));
	}

	// --- 5. Hospitality (4 perks) ---
	{
		FCountyPerkModifiers M; M.HospitalityTipBonusBps = 500;
		Add(MakePerk(TEXT("perk.hsp.first_impression"), TEXT("First Impression"), TEXT("+5% hospitality tips."), ECountySkillType::Hospitality, 1, 2, nullptr, 1, M));
	}
	{
		FCountyPerkModifiers M; M.NeedDecayReductionBps = 350; M.HospitalityTipBonusBps = 400;
		Add(MakePerk(TEXT("perk.hsp.calm_counter"), TEXT("Calm Counter"), TEXT("-3.5% stress/need decay and +4% tips."), ECountySkillType::Hospitality, 2, 6, TEXT("perk.hsp.first_impression"), 1, M));
	}
	{
		FCountyPerkModifiers M; M.WorkDurationReductionBps = 400; M.PurchaseDiscountBps = 300;
		Add(MakePerk(TEXT("perk.hsp.swift_turnover"), TEXT("Swift Turnover"), TEXT("-4% room/service turnover and 3% linen discount."), ECountySkillType::Hospitality, 3, 11, TEXT("perk.hsp.calm_counter"), 2, M));
	}
	{
		FCountyPerkModifiers M; M.HospitalityTipBonusBps = 1000; M.SalePriceBonusBps = 400;
		Add(MakePerk(TEXT("perk.hsp.five_star_host"), TEXT("Five-Star Host"), TEXT("+10% tips and +4% booking rates."), ECountySkillType::Hospitality, 4, 16, TEXT("perk.hsp.swift_turnover"), 2, M));
	}

	// --- 6. Farming (4 perks) ---
	{
		FCountyPerkModifiers M; M.FarmingYieldBonusBps = 600;
		Add(MakePerk(TEXT("perk.frm.rich_compost"), TEXT("Rich Compost"), TEXT("+6% harvest yield."), ECountySkillType::Farming, 1, 2, nullptr, 1, M));
	}
	{
		FCountyPerkModifiers M; M.MaterialSavingsBps = 500; M.FarmingYieldBonusBps = 500;
		Add(MakePerk(TEXT("perk.frm.seed_keeper"), TEXT("Seed Keeper"), TEXT("5% seed/supply savings and +5% harvest yield."), ECountySkillType::Farming, 2, 6, TEXT("perk.frm.rich_compost"), 1, M));
	}
	{
		FCountyPerkModifiers M; M.QualityBonusBps = 600; M.WorkDurationReductionBps = 350;
		Add(MakePerk(TEXT("perk.frm.orchard_timing"), TEXT("Orchard Timing"), TEXT("+6% produce quality and -3.5% chore duration."), ECountySkillType::Farming, 3, 11, TEXT("perk.frm.seed_keeper"), 2, M));
	}
	{
		FCountyPerkModifiers M; M.FarmingYieldBonusBps = 1200; M.CarryWeightBonusGrams = 5000;
		Add(MakePerk(TEXT("perk.frm.greenvalley_steward"), TEXT("Greenvalley Steward"), TEXT("+12% harvest yield and +5 kg carry capacity."), ECountySkillType::Farming, 4, 16, TEXT("perk.frm.orchard_timing"), 2, M));
	}

	// --- 7. Law (4 perks) ---
	{
		FCountyPerkModifiers M; M.LegalFeeReductionBps = 600;
		Add(MakePerk(TEXT("perk.law.fine_print"), TEXT("Fine Print"), TEXT("-6% legal filing and permit fees."), ECountySkillType::Law, 1, 2, nullptr, 1, M));
	}
	{
		FCountyPerkModifiers M; M.PurchaseDiscountBps = 300; M.LegalFeeReductionBps = 500;
		Add(MakePerk(TEXT("perk.law.contract_clause"), TEXT("Contract Clause"), TEXT("3% contract discount and -5% legal fees."), ECountySkillType::Law, 2, 6, TEXT("perk.law.fine_print"), 1, M));
	}
	{
		FCountyPerkModifiers M; M.WorkDurationReductionBps = 300; M.XpGainBonusBps = 500;
		Add(MakePerk(TEXT("perk.law.clean_docket"), TEXT("Clean Docket"), TEXT("-3% filing time and +5% XP gain."), ECountySkillType::Law, 3, 11, TEXT("perk.law.contract_clause"), 2, M));
	}
	{
		FCountyPerkModifiers M; M.LegalFeeReductionBps = 1400; M.SalePriceBonusBps = 300;
		Add(MakePerk(TEXT("perk.law.county_counsel"), TEXT("County Counsel"), TEXT("-14% legal fees and +3% negotiated contract value."), ECountySkillType::Law, 4, 16, TEXT("perk.law.clean_docket"), 2, M));
	}

	// --- 8. Rhetoric (4 perks) ---
	{
		FCountyPerkModifiers M; M.SalePriceBonusBps = 250; M.HospitalityTipBonusBps = 250;
		Add(MakePerk(TEXT("perk.rhe.clear_voice"), TEXT("Clear Voice"), TEXT("+2.5% sale prices and +2.5% tips."), ECountySkillType::Rhetoric, 1, 2, nullptr, 1, M));
	}
	{
		FCountyPerkModifiers M; M.LegalFeeReductionBps = 400; M.XpGainBonusBps = 400;
		Add(MakePerk(TEXT("perk.rhe.town_hall_regular"), TEXT("Town Hall Regular"), TEXT("-4% legal penalties and +4% XP gain."), ECountySkillType::Rhetoric, 2, 6, TEXT("perk.rhe.clear_voice"), 1, M));
	}
	{
		FCountyPerkModifiers M; M.PurchaseDiscountBps = 500; M.NeedDecayReductionBps = 300;
		Add(MakePerk(TEXT("perk.rhe.cool_mediator"), TEXT("Cool Mediator"), TEXT("5% vendor discount and -3% social stress decay."), ECountySkillType::Rhetoric, 3, 11, TEXT("perk.rhe.town_hall_regular"), 2, M));
	}
	{
		FCountyPerkModifiers M; M.SalePriceBonusBps = 500; M.HospitalityTipBonusBps = 500; M.LegalFeeReductionBps = 600;
		Add(MakePerk(TEXT("perk.rhe.silver_tongue"), TEXT("Silver Tongue"), TEXT("+5% sales, +5% tips, and -6% legal fees."), ECountySkillType::Rhetoric, 4, 16, TEXT("perk.rhe.cool_mediator"), 2, M));
	}

	// --- 9. Athletics (5 perks) ---
	{
		FCountyPerkModifiers M; M.MaxStaminaBonus = 10.0f;
		Add(MakePerk(TEXT("perk.ath.second_wind"), TEXT("Second Wind"), TEXT("+10 max stamina."), ECountySkillType::Athletics, 1, 2, nullptr, 1, M));
	}
	{
		FCountyPerkModifiers M; M.CarryWeightBonusGrams = 5000;
		Add(MakePerk(TEXT("perk.ath.strong_back"), TEXT("Strong Back"), TEXT("+5 kg personal backpack carry capacity."), ECountySkillType::Athletics, 2, 5, TEXT("perk.ath.second_wind"), 1, M));
	}
	{
		FCountyPerkModifiers M; M.NeedDecayReductionBps = 600;
		Add(MakePerk(TEXT("perk.ath.pace_keeper"), TEXT("Pace Keeper"), TEXT("-6% energy, hunger, and thirst decay."), ECountySkillType::Athletics, 2, 9, TEXT("perk.ath.strong_back"), 1, M));
	}
	{
		FCountyPerkModifiers M; M.HealthRegenBonusPerHour = 2.5f; M.MaxStaminaBonus = 15.0f;
		Add(MakePerk(TEXT("perk.ath.resilient"), TEXT("Resilient Frame"), TEXT("+2.5 HP/hr passive recovery and +15 max stamina."), ECountySkillType::Athletics, 3, 13, TEXT("perk.ath.pace_keeper"), 2, M));
	}
	{
		FCountyPerkModifiers M; M.CarryWeightBonusGrams = 10000; M.HealthRegenBonusPerHour = 3.0f; M.NeedDecayReductionBps = 500;
		Add(MakePerk(TEXT("perk.ath.workhorse"), TEXT("County Workhorse"), TEXT("+10 kg carry limit, +3 HP/hr recovery, -5% need decay."), ECountySkillType::Athletics, 4, 18, TEXT("perk.ath.resilient"), 3, M));
	}

	// --- 10. Finance (4 perks) ---
	{
		FCountyPerkModifiers M; M.InterestRateBonusBps = 50;
		Add(MakePerk(TEXT("perk.fin.compound_habit"), TEXT("Compound Habit"), TEXT("+0.50% savings interest rate bonus."), ECountySkillType::Finance, 1, 2, nullptr, 1, M));
	}
	{
		FCountyPerkModifiers M; M.PurchaseDiscountBps = 400; M.InterestRateBonusBps = 75;
		Add(MakePerk(TEXT("perk.fin.ledger_hawk"), TEXT("Ledger Hawk"), TEXT("4% procurement discount and +0.75% interest bonus."), ECountySkillType::Finance, 2, 6, TEXT("perk.fin.compound_habit"), 1, M));
	}
	{
		FCountyPerkModifiers M; M.LegalFeeReductionBps = 500; M.MaterialSavingsBps = 400;
		Add(MakePerk(TEXT("perk.fin.lean_ops"), TEXT("Lean Operations"), TEXT("-5% overhead/filing fees and 4% material savings."), ECountySkillType::Finance, 3, 11, TEXT("perk.fin.ledger_hawk"), 2, M));
	}
	{
		FCountyPerkModifiers M; M.InterestRateBonusBps = 150; M.SalePriceBonusBps = 400; M.PurchaseDiscountBps = 400;
		Add(MakePerk(TEXT("perk.fin.county_magnate"), TEXT("County Magnate"), TEXT("+1.50% APY bonus, +4% sales, 4% purchase discount."), ECountySkillType::Finance, 4, 16, TEXT("perk.fin.lean_ops"), 2, M));
	}

	// --- Cross-Skill Capstone Perks (4 perks -> 46 total!) ---
	{
		FCountyPerkModifiers M; M.XpGainBonusBps = 800;
		Add(MakePerk(TEXT("perk.cap.polymath"), TEXT("County Polymath"), TEXT("+8% XP gain across every skill."), ECountySkillType::Rhetoric, 4, 12, nullptr, 2, M));
	}
	{
		FCountyPerkModifiers M; M.CarryWeightBonusGrams = 8000; M.FuelEfficiencyBps = 500;
		Add(MakePerk(TEXT("perk.cap.logistics_pro"), TEXT("Logistics Pro"), TEXT("+8 kg backpack limit and -5% fuel burn."), ECountySkillType::Driving, 3, 10, nullptr, 2, M));
	}
	{
		FCountyPerkModifiers M; M.QualityBonusBps = 700; M.CritQualityChanceBps = 700;
		Add(MakePerk(TEXT("perk.cap.artisan_mark"), TEXT("Artisan's Mark"), TEXT("+7% quality and +7% masterwork chance on all crafts."), ECountySkillType::Culinary, 4, 12, nullptr, 2, M));
	}
	{
		FCountyPerkModifiers M; M.NeedDecayReductionBps = 700; M.HealthRegenBonusPerHour = 2.0f;
		Add(MakePerk(TEXT("perk.cap.balanced_life"), TEXT("Balanced Life"), TEXT("-7% need decay and +2 HP/hr passive recovery."), ECountySkillType::Hospitality, 4, 12, nullptr, 2, M));
	}
}

void UCountyPlayerProgressionSubsystem::RegisterAchievementDefinitions()
{
	AchievementDefinitions.Reset();
	AchievementOrder.Reset();

	auto Add = [this](const FCountyAchievementDefinition& Def)
	{
		AchievementDefinitions.Add(Def.AchievementId, Def);
		AchievementOrder.Add(Def.AchievementId);
	};

	// Career (6)
	Add(MakeAchievement(TEXT("ach.career.clock_in"),        TEXT("First Shift"),           TEXT("Complete your very first work shift in Enterprise County."), ECountyAchievementCategory::Career, 1, 10, 1, 25000, TEXT("NewHire")));
	Add(MakeAchievement(TEXT("ach.career.first_wrench"),    TEXT("Grease Under Nails"),    TEXT("Reach Wrenching skill level 8 (Journeyman)."),              ECountyAchievementCategory::Career, 8, 20, 1, 0, nullptr));
	Add(MakeAchievement(TEXT("ach.career.master_wrench"),   TEXT("Golden Wrench"),         TEXT("Reach Wrenching skill level 20 (Grandmaster)."),            ECountyAchievementCategory::Career, 20, 50, 2, 100000, TEXT("MasterMechanic")));
	Add(MakeAchievement(TEXT("ach.career.executive_chef"),  TEXT("Executive Chef"),        TEXT("Reach Culinary skill level 20 (Grandmaster)."),             ECountyAchievementCategory::Career, 20, 50, 2, 100000, TEXT("ExecChef")));
	Add(MakeAchievement(TEXT("ach.career.craft_100"),       TEXT("Busy Hands"),            TEXT("Complete 100 crafting or prep jobs."),                        ECountyAchievementCategory::Career, 100, 35, 1, 50000, TEXT("Maker")));
	Add(MakeAchievement(TEXT("ach.career.jack_of_trades"),  TEXT("Jack of All Trades"),    TEXT("Reach 75 combined skill levels across all 10 skills."),       ECountyAchievementCategory::Career, 75, 45, 2, 75000, TEXT("Polymath")));

	// Driving (5)
	Add(MakeAchievement(TEXT("ach.drive.first_mile"),       TEXT("Open Road"),             TEXT("Drive 10 kilometers across Enterprise County."),              ECountyAchievementCategory::Driving, 10, 10, 0, 0, nullptr));
	Add(MakeAchievement(TEXT("ach.drive.road_warrior"),     TEXT("Road Warrior"),          TEXT("Drive 500 kilometers across Enterprise County."),             ECountyAchievementCategory::Driving, 500, 30, 1, 50000, TEXT("RoadWarrior")));
	Add(MakeAchievement(TEXT("ach.drive.journeyman"),       TEXT("Licensed Hauler"),       TEXT("Reach Driving skill level 8 (Journeyman)."),                ECountyAchievementCategory::Driving, 8, 20, 1, 0, nullptr));
	Add(MakeAchievement(TEXT("ach.drive.grandmaster"),      TEXT("Legend of Route 9"),     TEXT("Reach Driving skill level 20 (Grandmaster)."),              ECountyAchievementCategory::Driving, 20, 50, 2, 120000, TEXT("HighwayLegend")));
	Add(MakeAchievement(TEXT("ach.drive.no_scratch"),       TEXT("Clean Manifest"),        TEXT("Complete 25 deliveries with zero cargo damage."),             ECountyAchievementCategory::Driving, 25, 30, 1, 40000, nullptr));

	// Business (6)
	Add(MakeAchievement(TEXT("ach.biz.first_sale"),         TEXT("First Handshake"),       TEXT("Reach Sales skill level 8 or close your first deal."),        ECountyAchievementCategory::Business, 8, 20, 1, 25000, nullptr));
	Add(MakeAchievement(TEXT("ach.biz.closer_pro"),         TEXT("Top Closer"),            TEXT("Reach Sales skill level 20 (Grandmaster)."),                ECountyAchievementCategory::Business, 20, 50, 2, 150000, TEXT("TopCloser")));
	Add(MakeAchievement(TEXT("ach.biz.cfo_rank"),           TEXT("County CFO"),            TEXT("Reach Finance skill level 20 (Grandmaster)."),              ECountyAchievementCategory::Business, 20, 50, 2, 150000, TEXT("Financier")));
	Add(MakeAchievement(TEXT("ach.biz.revenue_100k"),       TEXT("Six Figures"),           TEXT("Generate EC 100,000 in gross business revenue."),             ECountyAchievementCategory::Business, 10000000, 40, 2, 100000, TEXT("Entrepreneur")));
	Add(MakeAchievement(TEXT("ach.biz.employer"),           TEXT("Job Creator"),           TEXT("Hire 5 county residents across your businesses."),            ECountyAchievementCategory::Business, 5, 25, 1, 50000, nullptr));
	Add(MakeAchievement(TEXT("ach.biz.five_star"),          TEXT("Five-Star Reputation"),  TEXT("Earn 50 positive customer reviews."),                         ECountyAchievementCategory::Business, 50, 35, 1, 60000, TEXT("TrustedBrand")));

	// Social (5)
	Add(MakeAchievement(TEXT("ach.soc.good_neighbor"),      TEXT("Good Neighbor"),         TEXT("Build friendly rapport with 5 county locals."),               ECountyAchievementCategory::Social, 5, 15, 0, 15000, nullptr));
	Add(MakeAchievement(TEXT("ach.soc.town_favorite"),      TEXT("Town Favorite"),         TEXT("Build friendly rapport with 20 county locals."),              ECountyAchievementCategory::Social, 20, 35, 1, 50000, TEXT("Beloved")));
	Add(MakeAchievement(TEXT("ach.soc.big_tipper"),         TEXT("Generous Patron"),       TEXT("Dine out at the diner 10 times."),                            ECountyAchievementCategory::Social, 10, 15, 0, 0, nullptr));
	Add(MakeAchievement(TEXT("ach.soc.key_holder"),         TEXT("Trusted Keyholder"),     TEXT("Share a residence or garage key with a friend."),             ECountyAchievementCategory::Social, 1, 15, 0, 0, nullptr));
	Add(MakeAchievement(TEXT("ach.soc.peacemaker"),         TEXT("Peacemaker"),            TEXT("Resolve 5 disputes peacefully using Rhetoric."),              ECountyAchievementCategory::Social, 5, 25, 1, 30000, nullptr));

	// Civic (5)
	Add(MakeAchievement(TEXT("ach.civic.tax_payer"),        TEXT("Square With the County"),TEXT("Pay your first quarterly tax filing on time."),               ECountyAchievementCategory::Civic, 1, 15, 0, 10000, nullptr));
	Add(MakeAchievement(TEXT("ach.civic.licensed"),         TEXT("Fully Permitted"),       TEXT("Hold 5 active business or professional permits."),            ECountyAchievementCategory::Civic, 5, 25, 1, 25000, nullptr));
	Add(MakeAchievement(TEXT("ach.civic.counselor"),        TEXT("County Counselor"),      TEXT("Reach Law skill level 20 (Grandmaster)."),                  ECountyAchievementCategory::Civic, 20, 50, 2, 100000, TEXT("Esquire")));
	Add(MakeAchievement(TEXT("ach.civic.town_hall"),        TEXT("Voice of the District"), TEXT("Complete 10 civic petitions or town hall motions."),          ECountyAchievementCategory::Civic, 10, 35, 1, 60000, TEXT("CivicLeader")));
	Add(MakeAchievement(TEXT("ach.civic.spotless"),         TEXT("Spotless Record"),       TEXT("Complete 30 consecutive days with zero citations."),          ECountyAchievementCategory::Civic, 30, 30, 1, 40000, nullptr));

	// Survival (5)
	Add(MakeAchievement(TEXT("ach.surv.well_rested_week"),  TEXT("Healthy Routine"),       TEXT("Sleep a full 8-hour cycle 7 times."),                         ECountyAchievementCategory::Survival, 7, 15, 0, 0, nullptr));
	Add(MakeAchievement(TEXT("ach.surv.iron_body"),         TEXT("Iron Body"),             TEXT("Reach Athletics skill level 20 (Grandmaster)."),            ECountyAchievementCategory::Survival, 20, 50, 2, 80000, TEXT("IronBody")));
	Add(MakeAchievement(TEXT("ach.surv.cold_snap"),         TEXT("Winter Survivor"),       TEXT("Recover from the Cold status without clinic care."),          ECountyAchievementCategory::Survival, 1, 15, 0, 0, nullptr, true));
	Add(MakeAchievement(TEXT("ach.surv.checkup_regular"),   TEXT("Preventative Care"),     TEXT("Complete 3 clinic checkups."),                                ECountyAchievementCategory::Survival, 3, 15, 0, 0, nullptr));
	Add(MakeAchievement(TEXT("ach.surv.home_cook"),         TEXT("Home Cooked"),           TEXT("Prepare and eat 20 kitchen-crafted meals."),                  ECountyAchievementCategory::Survival, 20, 25, 1, 20000, nullptr));

	// Dynasty (4)
	Add(MakeAchievement(TEXT("ach.dyn.gen_two"),            TEXT("Second Generation"),     TEXT("Continue a bloodline into Dynasty Generation 2."),            ECountyAchievementCategory::Dynasty, 2, 35, 1, 100000, TEXT("Heir")));
	Add(MakeAchievement(TEXT("ach.dyn.gen_five"),           TEXT("Old Money"),             TEXT("Reach Dynasty Generation 5."),                                ECountyAchievementCategory::Dynasty, 5, 75, 3, 500000, TEXT("Founder")));
	Add(MakeAchievement(TEXT("ach.dyn.millionaire"),        TEXT("County Millionaire"),    TEXT("Accumulate EC 1,000,000 in personal or dynasty net worth."),  ECountyAchievementCategory::Dynasty, 100000000, 60, 2, 250000, TEXT("Millionaire")));
	Add(MakeAchievement(TEXT("ach.dyn.perk_master"),        TEXT("Specialized Mind"),      TEXT("Unlock 15 perks in any combination of skill trees."),         ECountyAchievementCategory::Dynasty, 15, 40, 2, 75000, TEXT("Specialist")));
}

// =============================================================================
// Personal Needs & Wellness
// =============================================================================

float UCountyPlayerProgressionSubsystem::GetNeedValue(ECountyNeedType Type) const
{
	return NeedState.GetValue(Type);
}

void UCountyPlayerProgressionSubsystem::SetNeedValue(ECountyNeedType Type, float NewValue)
{
	EnsureInitialized();
	const float OldVal = NeedState.GetValue(Type);
	NeedState.SetValue(Type, NewValue);
	const float ClampedNew = NeedState.GetValue(Type);
	if (!FMath::IsNearlyEqual(OldVal, ClampedNew, 0.001f))
	{
		OnNeedChanged.Broadcast(Type, OldVal, ClampedNew);
	}
	EvaluateThresholdStatuses();
}

void UCountyPlayerProgressionSubsystem::SetCurrentActivity(ECountyNeedActivity Activity)
{
	EnsureInitialized();
	NeedState.CurrentActivity = Activity;
}

void UCountyPlayerProgressionSubsystem::SetEnvironmentState(float AmbientTempCelsius, float ClothingInsulation, bool bIndoors)
{
	EnsureInitialized();
	NeedState.AmbientTempCelsius = FMath::Clamp(AmbientTempCelsius, -30.0f, 55.0f);
	NeedState.ClothingInsulation = FMath::Clamp(ClothingInsulation, 0.0f, 1.0f);
	NeedState.bIndoors = bIndoors;
}

FCountyNeedActivityRates UCountyPlayerProgressionSubsystem::GetActivityRates(ECountyNeedActivity Activity) const
{
	if (const FCountyNeedActivityRates* Found = ActivityRates.Find(Activity))
	{
		return *Found;
	}
	return FCountyNeedActivityRates();
}

void UCountyPlayerProgressionSubsystem::TickNeeds(float DeltaSimSeconds)
{
	EnsureInitialized();
	if (DeltaSimSeconds <= 0.0f)
	{
		return;
	}

	const float DeltaHours = DeltaSimSeconds / 3600.0f;
	TotalSimSecondsPlayed += static_cast<int64>(FMath::RoundToInt(DeltaSimSeconds));
	NeedState.SecondsSinceLastCheckup += static_cast<int64>(FMath::RoundToInt(DeltaSimSeconds));
	NeedState.CheckupCooldownSeconds = FMath::Max(0.0f, NeedState.CheckupCooldownSeconds - DeltaSimSeconds);
	RespecCooldownRemainingSec = FMath::Max(0.0f, RespecCooldownRemainingSec - DeltaSimSeconds);

	// 1. Tick down active timed status effects before evaluating modifiers.
	TArray<ECountyNeedStatusEffect> ExpiredEffects;
	for (int32 i = ActiveStatuses.Num() - 1; i >= 0; --i)
	{
		FCountyNeedStatusInstance& Inst = ActiveStatuses[i];
		if (!Inst.bThresholdDriven && Inst.RemainingSeconds >= 0.0f)
		{
			Inst.RemainingSeconds -= DeltaSimSeconds;
			if (Inst.RemainingSeconds <= 0.0f)
			{
				ExpiredEffects.Add(Inst.Effect);
				ActiveStatuses.RemoveAtSwap(i);
			}
		}
	}
	for (ECountyNeedStatusEffect Expired : ExpiredEffects)
	{
		OnStatusEffectChanged.Broadcast(Expired, false);
	}

	const FCountyNeedStatusModifiers StatusMods = GetAggregatedStatusModifiers();
	const FCountyNeedActivityRates Rates = GetActivityRates(NeedState.CurrentActivity);

	// Decay reduction scalar from perks (only dampens negative drains & positive stress spikes).
	const float DecayFactor = FMath::Clamp(1.0f - (static_cast<float>(CachedPerkModifiers.NeedDecayReductionBps) / 10000.0f), 0.50f, 1.0f);

	auto ApplyNeedDelta = [this, DecayFactor](ECountyNeedType Type, float RawDelta, bool bIsInvertedStress)
	{
		float Adjusted = RawDelta;
		if (!bIsInvertedStress && RawDelta < 0.0f)
		{
			Adjusted *= DecayFactor;
		}
		else if (bIsInvertedStress && RawDelta > 0.0f)
		{
			Adjusted *= DecayFactor;
		}
		const float OldVal = NeedState.GetValue(Type);
		NeedState.AddDelta(Type, Adjusted);
		const float NewVal = NeedState.GetValue(Type);
		if (!FMath::IsNearlyEqual(OldVal, NewVal, 0.001f))
		{
			OnNeedChanged.Broadcast(Type, OldVal, NewVal);
		}
	};

	ApplyNeedDelta(ECountyNeedType::Hunger,  Rates.HungerPerHour  * DeltaHours, false);
	ApplyNeedDelta(ECountyNeedType::Thirst,  Rates.ThirstPerHour  * DeltaHours, false);
	ApplyNeedDelta(ECountyNeedType::Energy,  Rates.EnergyPerHour  * DeltaHours, false);
	ApplyNeedDelta(ECountyNeedType::Hygiene, Rates.HygienePerHour * DeltaHours, false);

	const float EffectiveStressDelta = (Rates.StressPerHour > 0.0f)
		? Rates.StressPerHour * StatusMods.StressGainMultiplier * DeltaHours
		: Rates.StressPerHour * DeltaHours;
	ApplyNeedDelta(ECountyNeedType::Stress, EffectiveStressDelta, true);

	ApplyNeedDelta(ECountyNeedType::Fitness, Rates.FitnessPerHour * DeltaHours, false);

	// Morale drifts gently based on activity + wellness balance.
	float MoraleBias = 0.0f;
	if (NeedState.Hunger < 25.0f || NeedState.Thirst < 25.0f || NeedState.Energy < 20.0f)
	{
		MoraleBias -= 3.5f;
	}
	if (NeedState.Stress > 70.0f)
	{
		MoraleBias -= 4.0f;
	}
	if (NeedState.Hygiene > 75.0f && NeedState.Hunger > 65.0f && NeedState.Stress < 30.0f)
	{
		MoraleBias += 1.5f;
	}
	ApplyNeedDelta(ECountyNeedType::Morale, (Rates.MoralePerHour + MoraleBias) * DeltaHours, false);

	// 2. Ambient temperature -> Warmth equilibrium model.
	const float EffectiveAmbient = NeedState.bIndoors ? 21.0f : NeedState.AmbientTempCelsius;
	float TargetWarmth = 68.0f + (EffectiveAmbient - 20.0f) * 2.2f + Rates.ActivityWarmthOffset;
	if (EffectiveAmbient < 18.0f)
	{
		// Insulation pulls cold outdoor target warmth back up toward comfortable 66.
		const float ColdDrop = 66.0f - TargetWarmth;
		TargetWarmth += ColdDrop * (NeedState.ClothingInsulation * 0.85f);
	}
	else if (EffectiveAmbient > 26.0f)
	{
		// Heavy clothing makes hot outdoor temps feel warmer.
		TargetWarmth += NeedState.ClothingInsulation * 8.0f;
	}
	TargetWarmth = FMath::Clamp(TargetWarmth, 0.0f, 100.0f);

	const float WarmthLerpAlpha = FMath::Clamp(DeltaHours * 1.4f, 0.0f, 1.0f);
	const float OldWarmth = NeedState.Warmth;
	NeedState.Warmth = FMath::Clamp(FMath::Lerp(OldWarmth, TargetWarmth, WarmthLerpAlpha), 0.0f, 100.0f);
	if (!FMath::IsNearlyEqual(OldWarmth, NeedState.Warmth, 0.001f))
	{
		OnNeedChanged.Broadcast(ECountyNeedType::Warmth, OldWarmth, NeedState.Warmth);
	}

	// 3. Health regeneration / critical dehydration drain.
	const float HealthRegen = (StatusMods.HealthRegenPerHour + CachedPerkModifiers.HealthRegenBonusPerHour) * DeltaHours;
	if (!FMath::IsNearlyZero(HealthRegen))
	{
		NeedState.WellnessHealth = FMath::Clamp(NeedState.WellnessHealth + HealthRegen, 0.0f, 100.0f);
	}

	// 4. Refresh threshold-driven status effects.
	EvaluateThresholdStatuses();
}

FCountyNeedSleepReport UCountyPlayerProgressionSubsystem::SimulateSleep(float DurationHours, int32 BedQualityTier)
{
	EnsureInitialized();
	FCountyNeedSleepReport Report;
	const float ClampedHours = FMath::Clamp(DurationHours, 0.0f, 14.0f);
	const int32 ClampedBedTier = FMath::Clamp(BedQualityTier, 1, 5);
	Report.HoursSlept = ClampedHours;

	if (ClampedHours <= 0.0f)
	{
		return Report;
	}

	// Bed quality gives 0.85 .. 1.35 recovery efficiency.
	const float BedFactor = 0.75f + static_cast<float>(ClampedBedTier) * 0.12f;

	// Sleep curve: short naps (<2h) recover briskly per hour; 6..8.5h unlocks REM full-cycle bonus.
	float CurveMultiplier = 1.0f;
	if (ClampedHours < 2.0f)
	{
		CurveMultiplier = 0.90f;
	}
	else if (ClampedHours >= 6.0f && ClampedHours <= 9.0f)
	{
		CurveMultiplier = 1.20f;
		Report.bWasFullCycle = true;
	}
	else if (ClampedHours > 9.0f)
	{
		CurveMultiplier = 1.05f;
		Report.bWasFullCycle = true;
	}
	Report.EfficiencyMultiplier = BedFactor * CurveMultiplier;

	const float OldEnergy = NeedState.Energy;
	const float OldStress = NeedState.Stress;
	const float OldHealth = NeedState.WellnessHealth;

	const float EnergyGain = ClampedHours * 11.5f * Report.EfficiencyMultiplier;
	const float StressDrop = ClampedHours * 7.5f * Report.EfficiencyMultiplier;
	const float HealthGain = ClampedHours * (Report.bWasFullCycle ? 3.5f : 1.5f) * BedFactor;

	NeedState.AddDelta(ECountyNeedType::Energy, EnergyGain);
	NeedState.AddDelta(ECountyNeedType::Stress, -StressDrop);
	NeedState.AddDelta(ECountyNeedType::Morale, ClampedHours * 2.5f * BedFactor);
	// Light passive metabolism during sleep.
	NeedState.AddDelta(ECountyNeedType::Hunger, -ClampedHours * 1.4f);
	NeedState.AddDelta(ECountyNeedType::Thirst, -ClampedHours * 1.9f);
	NeedState.AddDelta(ECountyNeedType::Hygiene, -ClampedHours * 0.6f);
	NeedState.Warmth = FMath::Lerp(NeedState.Warmth, 68.0f, 0.75f);
	NeedState.WellnessHealth = FMath::Clamp(NeedState.WellnessHealth + HealthGain, 0.0f, 100.0f);

	Report.EnergyRecovered = NeedState.Energy - OldEnergy;
	Report.StressReduced = OldStress - NeedState.Stress;
	Report.HealthRecovered = NeedState.WellnessHealth - OldHealth;

	if (NeedState.Energy >= 85.0f && ClampedHours >= 6.0f)
	{
		ApplyTimedStatusEffect(ECountyNeedStatusEffect::WellRested, 14400.0f + ClampedBedTier * 1800.0f, TEXT("sleep.full_cycle"));
		Report.bGrantedWellRested = true;
		AdvanceAchievement(TEXT("ach.surv.well_rested_week"), 1);
	}

	OnNeedChanged.Broadcast(ECountyNeedType::Energy, OldEnergy, NeedState.Energy);
	OnNeedChanged.Broadcast(ECountyNeedType::Stress, OldStress, NeedState.Stress);
	EvaluateThresholdStatuses();
	return Report;
}

bool UCountyPlayerProgressionSubsystem::ApplyConsumableEffectById(FName EffectId)
{
	EnsureInitialized();
	const FCountyNeedConsumableEffect* Found = ConsumableEffects.Find(EffectId);
	if (!Found)
	{
		return false;
	}
	ApplyConsumableEffect(*Found);
	return true;
}

void UCountyPlayerProgressionSubsystem::ApplyConsumableEffect(const FCountyNeedConsumableEffect& Effect)
{
	EnsureInitialized();

	auto Apply = [this](ECountyNeedType Type, float Delta)
	{
		if (!FMath::IsNearlyZero(Delta))
		{
			const float OldVal = NeedState.GetValue(Type);
			NeedState.AddDelta(Type, Delta);
			OnNeedChanged.Broadcast(Type, OldVal, NeedState.GetValue(Type));
		}
	};

	Apply(ECountyNeedType::Hunger,  Effect.HungerDelta);
	Apply(ECountyNeedType::Thirst,  Effect.ThirstDelta);
	Apply(ECountyNeedType::Energy,  Effect.EnergyDelta);
	Apply(ECountyNeedType::Hygiene, Effect.HygieneDelta);
	Apply(ECountyNeedType::Stress,  Effect.StressDelta);
	Apply(ECountyNeedType::Fitness, Effect.FitnessDelta);
	Apply(ECountyNeedType::Morale,  Effect.MoraleDelta);
	Apply(ECountyNeedType::Warmth,  Effect.WarmthDelta);

	if (!FMath::IsNearlyZero(Effect.HealthDelta))
	{
		NeedState.WellnessHealth = FMath::Clamp(NeedState.WellnessHealth + Effect.HealthDelta, 0.0f, 100.0f);
	}

	if (Effect.bClearsInjured)
	{
		ClearStatusEffect(ECountyNeedStatusEffect::Injured);
	}

	if (Effect.bGrantsStatus)
	{
		ApplyTimedStatusEffect(Effect.GrantedStatus, Effect.StatusDurationSeconds > 0.0f ? Effect.StatusDurationSeconds : 3600.0f, Effect.EffectId);
	}

	if (Effect.EffectId == FName(TEXT("consume.meal")) || Effect.EffectId == FName(TEXT("consume.steak")))
	{
		AdvanceAchievement(TEXT("ach.surv.home_cook"), 1);
	}

	EvaluateThresholdStatuses();
}

bool UCountyPlayerProgressionSubsystem::GetConsumableEffect(FName EffectId, FCountyNeedConsumableEffect& OutEffect) const
{
	if (const FCountyNeedConsumableEffect* Found = ConsumableEffects.Find(EffectId))
	{
		OutEffect = *Found;
		return true;
	}
	return false;
}

TArray<FName> UCountyPlayerProgressionSubsystem::GetAllConsumableEffectIds() const
{
	TArray<FName> Keys;
	ConsumableEffects.GetKeys(Keys);
	Keys.Sort([](const FName& A, const FName& B) { return A.LexicalLess(B); });
	return Keys;
}

FCountyNeedMedicalReceipt UCountyPlayerProgressionSubsystem::PerformMedicalCheckup(int64 AvailableCashCents, bool bHardshipWaiver)
{
	EnsureInitialized();
	FCountyNeedMedicalReceipt Receipt;

	const int64 Fee = bHardshipWaiver ? 0 : BaseCheckupFeeCents;
	if (!bHardshipWaiver && AvailableCashCents < Fee)
	{
		Receipt.bSuccess = false;
		Receipt.FeeCents = Fee;
		Receipt.Message = TEXT("Insufficient funds for clinic checkup (EC 50.00 required, or request hardship care).");
		return Receipt;
	}

	const float OldHealth = NeedState.WellnessHealth;
	NeedState.WellnessHealth = 100.0f;
	NeedState.Stress = FMath::Min(NeedState.Stress, 20.0f);
	NeedState.Energy = FMath::Max(NeedState.Energy, 70.0f);
	NeedState.Thirst = FMath::Max(NeedState.Thirst, 70.0f);
	NeedState.Warmth = FMath::Clamp(NeedState.Warmth, 58.0f, 76.0f);
	NeedState.SecondsSinceLastCheckup = 0;
	NeedState.CheckupCooldownSeconds = CheckupCooldownDurationSec;

	const bool bClearedInj = ClearStatusEffect(ECountyNeedStatusEffect::Injured);
	ClearStatusEffect(ECountyNeedStatusEffect::Dehydrated);
	ClearStatusEffect(ECountyNeedStatusEffect::Cold);
	ClearStatusEffect(ECountyNeedStatusEffect::Overheated);

	Receipt.bSuccess = true;
	Receipt.FeeCents = Fee;
	Receipt.bHardshipWaived = bHardshipWaiver;
	Receipt.HealthRestored = NeedState.WellnessHealth - OldHealth;
	Receipt.bClearedInjured = bClearedInj;
	Receipt.Message = bHardshipWaiver
		? TEXT("Checkup complete under county hardship care. Baseline wellness restored.")
		: TEXT("Checkup complete. Baseline wellness restored (EC 50.00 billed).");

	AdvanceAchievement(TEXT("ach.surv.checkup_regular"), 1);
	EvaluateThresholdStatuses();
	return Receipt;
}

void UCountyPlayerProgressionSubsystem::SetWellnessHealth(float NewHealth)
{
	EnsureInitialized();
	NeedState.WellnessHealth = FMath::Clamp(NewHealth, 0.0f, 100.0f);
	EvaluateThresholdStatuses();
}

float UCountyPlayerProgressionSubsystem::GetOverallWellnessScore() const
{
	const float CalmScore = 100.0f - NeedState.Stress;
	const float WarmthComfort = 100.0f - FMath::Clamp(FMath::Abs(NeedState.Warmth - 68.0f) * 2.0f, 0.0f, 100.0f);
	const float Weighted =
		NeedState.Hunger  * 0.16f +
		NeedState.Thirst  * 0.16f +
		NeedState.Energy  * 0.16f +
		NeedState.Hygiene * 0.08f +
		CalmScore         * 0.14f +
		NeedState.Fitness * 0.08f +
		NeedState.Morale  * 0.12f +
		WarmthComfort     * 0.10f;
	return FMath::Clamp(Weighted, 0.0f, 100.0f);
}

// =============================================================================
// Status Effects
// =============================================================================

bool UCountyPlayerProgressionSubsystem::HasStatusEffect(ECountyNeedStatusEffect Effect) const
{
	for (const FCountyNeedStatusInstance& Inst : ActiveStatuses)
	{
		if (Inst.Effect == Effect)
		{
			return true;
		}
	}
	return false;
}

bool UCountyPlayerProgressionSubsystem::AreStatusEffectsConflicting(ECountyNeedStatusEffect A, ECountyNeedStatusEffect B)
{
	if (A == B)
	{
		return false;
	}
	auto PairMatches = [A, B](ECountyNeedStatusEffect X, ECountyNeedStatusEffect Y)
	{
		return (A == X && B == Y) || (A == Y && B == X);
	};

	return PairMatches(ECountyNeedStatusEffect::Cold, ECountyNeedStatusEffect::Overheated)
		|| PairMatches(ECountyNeedStatusEffect::Exhausted, ECountyNeedStatusEffect::WellRested);
}

FText UCountyPlayerProgressionSubsystem::GetStatusEffectDisplayName(ECountyNeedStatusEffect Effect)
{
	switch (Effect)
	{
	case ECountyNeedStatusEffect::WellFed:     return FText::FromString(TEXT("Well Fed"));
	case ECountyNeedStatusEffect::Caffeinated: return FText::FromString(TEXT("Caffeinated"));
	case ECountyNeedStatusEffect::Exhausted:   return FText::FromString(TEXT("Exhausted"));
	case ECountyNeedStatusEffect::Dehydrated:  return FText::FromString(TEXT("Dehydrated"));
	case ECountyNeedStatusEffect::Stressed:    return FText::FromString(TEXT("Stressed"));
	case ECountyNeedStatusEffect::WellRested:  return FText::FromString(TEXT("Well Rested"));
	case ECountyNeedStatusEffect::Focused:     return FText::FromString(TEXT("Focused"));
	case ECountyNeedStatusEffect::Injured:     return FText::FromString(TEXT("Injured"));
	case ECountyNeedStatusEffect::Cold:        return FText::FromString(TEXT("Cold"));
	case ECountyNeedStatusEffect::Overheated:  return FText::FromString(TEXT("Overheated"));
	case ECountyNeedStatusEffect::Inspired:    return FText::FromString(TEXT("Inspired"));
	default:                                   return FText::FromString(TEXT("Unknown"));
	}
}

void UCountyPlayerProgressionSubsystem::RemoveConflictingStatuses(ECountyNeedStatusEffect Incoming)
{
	for (int32 i = ActiveStatuses.Num() - 1; i >= 0; --i)
	{
		if (AreStatusEffectsConflicting(ActiveStatuses[i].Effect, Incoming))
		{
			const ECountyNeedStatusEffect Removed = ActiveStatuses[i].Effect;
			ActiveStatuses.RemoveAtSwap(i);
			OnStatusEffectChanged.Broadcast(Removed, false);
		}
	}
}

void UCountyPlayerProgressionSubsystem::ApplyTimedStatusEffect(ECountyNeedStatusEffect Effect, float DurationSeconds, FName SourceId, int32 AddStacks)
{
	EnsureInitialized();
	RemoveConflictingStatuses(Effect);

	const int32 MaxStacks = GetMaxStacksForEffect(Effect);
	for (FCountyNeedStatusInstance& Inst : ActiveStatuses)
	{
		if (Inst.Effect == Effect)
		{
			Inst.RemainingSeconds = FMath::Max(Inst.RemainingSeconds, DurationSeconds);
			Inst.Stacks = FMath::Clamp(Inst.Stacks + FMath::Max(1, AddStacks), 1, MaxStacks);
			Inst.bThresholdDriven = false;
			if (!SourceId.IsNone())
			{
				Inst.SourceId = SourceId;
			}
			return;
		}
	}

	FCountyNeedStatusInstance NewInst;
	NewInst.Effect = Effect;
	NewInst.RemainingSeconds = FMath::Max(1.0f, DurationSeconds);
	NewInst.Stacks = FMath::Clamp(AddStacks, 1, MaxStacks);
	NewInst.bThresholdDriven = false;
	NewInst.SourceId = SourceId;
	ActiveStatuses.Add(NewInst);
	OnStatusEffectChanged.Broadcast(Effect, true);
}

bool UCountyPlayerProgressionSubsystem::ClearStatusEffect(ECountyNeedStatusEffect Effect)
{
	for (int32 i = ActiveStatuses.Num() - 1; i >= 0; --i)
	{
		if (ActiveStatuses[i].Effect == Effect)
		{
			ActiveStatuses.RemoveAtSwap(i);
			OnStatusEffectChanged.Broadcast(Effect, false);
			return true;
		}
	}
	return false;
}

void UCountyPlayerProgressionSubsystem::SetThresholdStatus(ECountyNeedStatusEffect Effect, bool bShouldBeActive, FName SourceId)
{
	int32 FoundIdx = INDEX_NONE;
	for (int32 i = 0; i < ActiveStatuses.Num(); ++i)
	{
		if (ActiveStatuses[i].Effect == Effect)
		{
			FoundIdx = i;
			break;
		}
	}

	if (bShouldBeActive)
	{
		if (FoundIdx == INDEX_NONE)
		{
			RemoveConflictingStatuses(Effect);
			FCountyNeedStatusInstance Inst;
			Inst.Effect = Effect;
			Inst.RemainingSeconds = -1.0f;
			Inst.Stacks = 1;
			Inst.bThresholdDriven = true;
			Inst.SourceId = SourceId;
			ActiveStatuses.Add(Inst);
			OnStatusEffectChanged.Broadcast(Effect, true);
		}
	}
	else if (FoundIdx != INDEX_NONE && ActiveStatuses[FoundIdx].bThresholdDriven)
	{
		const bool bWasCold = (Effect == ECountyNeedStatusEffect::Cold);
		ActiveStatuses.RemoveAtSwap(FoundIdx);
		OnStatusEffectChanged.Broadcast(Effect, false);
		if (bWasCold && NeedState.SecondsSinceLastCheckup > 30)
		{
			AdvanceAchievement(TEXT("ach.surv.cold_snap"), 1);
		}
	}
}

void UCountyPlayerProgressionSubsystem::EvaluateThresholdStatuses()
{
	const bool bWellFed = NeedState.Hunger >= 85.0f && NeedState.Thirst >= 60.0f;
	const bool bExhausted = NeedState.Energy <= 15.0f;
	const bool bDehydrated = NeedState.Thirst <= 15.0f;
	const bool bStressed = NeedState.Stress >= 75.0f;
	const bool bCold = NeedState.Warmth <= 25.0f;
	const bool bOverheated = NeedState.Warmth >= 92.0f;
	const bool bInjured = NeedState.WellnessHealth <= 55.0f;
	const bool bInspired = NeedState.Morale >= 90.0f && NeedState.Stress <= 25.0f && !bExhausted;

	SetThresholdStatus(ECountyNeedStatusEffect::WellFed,    bWellFed,    TEXT("threshold.well_fed"));
	SetThresholdStatus(ECountyNeedStatusEffect::Exhausted,  bExhausted,  TEXT("threshold.exhausted"));
	SetThresholdStatus(ECountyNeedStatusEffect::Dehydrated, bDehydrated, TEXT("threshold.dehydrated"));
	SetThresholdStatus(ECountyNeedStatusEffect::Stressed,   bStressed,   TEXT("threshold.stressed"));
	SetThresholdStatus(ECountyNeedStatusEffect::Cold,       bCold,       TEXT("threshold.cold"));
	SetThresholdStatus(ECountyNeedStatusEffect::Overheated, bOverheated, TEXT("threshold.overheated"));
	SetThresholdStatus(ECountyNeedStatusEffect::Injured,    bInjured,    TEXT("threshold.injured"));
	SetThresholdStatus(ECountyNeedStatusEffect::Inspired,   bInspired,   TEXT("threshold.inspired"));
}

FCountyNeedStatusModifiers UCountyPlayerProgressionSubsystem::GetAggregatedStatusModifiers() const
{
	FCountyNeedStatusModifiers Mods;
	for (const FCountyNeedStatusInstance& Inst : ActiveStatuses)
	{
		const float StackScale = static_cast<float>(FMath::Max(1, Inst.Stacks));
		if (IsDebuffEffect(Inst.Effect))
		{
			++Mods.ActiveDebuffCount;
		}
		else
		{
			++Mods.ActiveBuffCount;
		}

		switch (Inst.Effect)
		{
		case ECountyNeedStatusEffect::WellFed:
			Mods.HealthRegenPerHour += 2.0f;
			Mods.StaminaRegenMultiplier *= 1.12f;
			break;
		case ECountyNeedStatusEffect::Caffeinated:
			Mods.MoveSpeedMultiplier *= (1.0f + 0.06f * StackScale);
			Mods.WorkSpeedMultiplier *= (1.0f + 0.08f * StackScale);
			Mods.StressGainMultiplier *= (1.0f + 0.12f * StackScale);
			break;
		case ECountyNeedStatusEffect::Exhausted:
			Mods.MoveSpeedMultiplier *= 0.80f;
			Mods.StaminaRegenMultiplier *= 0.50f;
			Mods.WorkSpeedMultiplier *= 0.80f;
			Mods.XpGainMultiplier *= 0.85f;
			Mods.bCanSprint = false;
			break;
		case ECountyNeedStatusEffect::Dehydrated:
			Mods.StaminaRegenMultiplier *= 0.65f;
			Mods.HealthRegenPerHour -= 3.0f;
			Mods.WorkSpeedMultiplier *= 0.88f;
			break;
		case ECountyNeedStatusEffect::Stressed:
			Mods.SalesCharmMultiplier *= 0.85f;
			Mods.XpGainMultiplier *= 0.90f;
			Mods.WorkSpeedMultiplier *= 0.92f;
			break;
		case ECountyNeedStatusEffect::WellRested:
			Mods.XpGainMultiplier *= 1.15f;
			Mods.StaminaRegenMultiplier *= 1.15f;
			Mods.StressGainMultiplier *= 0.85f;
			break;
		case ECountyNeedStatusEffect::Focused:
			Mods.WorkSpeedMultiplier *= (1.0f + 0.08f * StackScale);
			Mods.XpGainMultiplier *= (1.0f + 0.10f * StackScale);
			break;
		case ECountyNeedStatusEffect::Injured:
			Mods.MoveSpeedMultiplier *= 0.82f;
			Mods.WorkSpeedMultiplier *= 0.85f;
			Mods.bCanSprint = false;
			break;
		case ECountyNeedStatusEffect::Cold:
			Mods.MoveSpeedMultiplier *= 0.92f;
			Mods.StaminaRegenMultiplier *= 0.80f;
			Mods.StressGainMultiplier *= 1.15f;
			break;
		case ECountyNeedStatusEffect::Overheated:
			Mods.StaminaRegenMultiplier *= 0.72f;
			Mods.WorkSpeedMultiplier *= 0.90f;
			Mods.StressGainMultiplier *= 1.18f;
			break;
		case ECountyNeedStatusEffect::Inspired:
			Mods.SalesCharmMultiplier *= (1.0f + 0.10f * StackScale);
			Mods.XpGainMultiplier *= (1.0f + 0.12f * StackScale);
			Mods.WorkSpeedMultiplier *= (1.0f + 0.06f * StackScale);
			break;
		default:
			break;
		}
	}

	Mods.MoveSpeedMultiplier = FMath::Clamp(Mods.MoveSpeedMultiplier, 0.55f, 1.35f);
	Mods.StaminaRegenMultiplier = FMath::Clamp(Mods.StaminaRegenMultiplier, 0.30f, 1.75f);
	Mods.WorkSpeedMultiplier = FMath::Clamp(Mods.WorkSpeedMultiplier, 0.55f, 1.45f);
	Mods.XpGainMultiplier = FMath::Clamp(Mods.XpGainMultiplier, 0.50f, 1.85f);
	Mods.SalesCharmMultiplier = FMath::Clamp(Mods.SalesCharmMultiplier, 0.65f, 1.40f);
	return Mods;
}

// =============================================================================
// RPG Stats & 10 Skills
// =============================================================================

void UCountyPlayerProgressionSubsystem::SetRpgStats(const FCountyPlayerStatsRecord& InStats)
{
	EnsureInitialized();
	RpgStats = InStats;
}

int32 UCountyPlayerProgressionSubsystem::GetRpgStatValue(ECountyNeedRpgStat Stat) const
{
	switch (Stat)
	{
	case ECountyNeedRpgStat::Strength:     return RpgStats.Strength;
	case ECountyNeedRpgStat::Intelligence: return RpgStats.Intelligence;
	case ECountyNeedRpgStat::Charm:        return RpgStats.Charm;
	case ECountyNeedRpgStat::Luck:         return RpgStats.Luck;
	case ECountyNeedRpgStat::Dexterity:    return RpgStats.Dexterity;
	case ECountyNeedRpgStat::Endurance:    return RpgStats.Endurance;
	default:                               return 5;
	}
}

bool UCountyPlayerProgressionSubsystem::GetSkillDefinition(ECountySkillType Skill, FCountySkillDefinition& OutDef) const
{
	if (const FCountySkillDefinition* Found = SkillDefinitions.Find(Skill))
	{
		OutDef = *Found;
		return true;
	}
	return false;
}

TArray<FCountySkillDefinition> UCountyPlayerProgressionSubsystem::GetAllSkillDefinitions() const
{
	TArray<FCountySkillDefinition> Result;
	SkillDefinitions.GenerateValueArray(Result);
	Result.Sort([](const FCountySkillDefinition& A, const FCountySkillDefinition& B)
	{
		return static_cast<uint8>(A.Skill) < static_cast<uint8>(B.Skill);
	});
	return Result;
}

FCountySkillProgress UCountyPlayerProgressionSubsystem::GetSkillProgress(ECountySkillType Skill) const
{
	if (const FCountySkillProgress* Found = SkillProgress.Find(Skill))
	{
		return *Found;
	}
	FCountySkillProgress Fallback;
	Fallback.Skill = Skill;
	return Fallback;
}

int32 UCountyPlayerProgressionSubsystem::GetSkillLevel(ECountySkillType Skill) const
{
	return GetSkillProgress(Skill).Level;
}

int64 UCountyPlayerProgressionSubsystem::GetXpRequiredForNextLevel(int32 CurrentLevel)
{
	if (CurrentLevel < MinSkillLevel || CurrentLevel >= MaxSkillLevel)
	{
		return 0;
	}
	return GSkillXpCurve[CurrentLevel];
}

int64 UCountyPlayerProgressionSubsystem::GetCumulativeXpForLevel(int32 TargetLevel)
{
	const int32 ClampedTarget = FMath::Clamp(TargetLevel, MinSkillLevel, MaxSkillLevel);
	int64 Sum = 0;
	for (int32 L = MinSkillLevel; L < ClampedTarget; ++L)
	{
		Sum += GSkillXpCurve[L];
	}
	return Sum;
}

ECountySkillMasteryRank UCountyPlayerProgressionSubsystem::ComputeMasteryRank(int32 Level)
{
	if (Level >= 20) return ECountySkillMasteryRank::Grandmaster;
	if (Level >= 16) return ECountySkillMasteryRank::Master;
	if (Level >= 12) return ECountySkillMasteryRank::Expert;
	if (Level >= 8)  return ECountySkillMasteryRank::Journeyman;
	if (Level >= 4)  return ECountySkillMasteryRank::Apprentice;
	return ECountySkillMasteryRank::Novice;
}

float UCountyPlayerProgressionSubsystem::GetSkillSynergyMultiplier(ECountySkillType Skill) const
{
	const FCountySkillDefinition* Def = SkillDefinitions.Find(Skill);
	if (!Def)
	{
		return 1.0f;
	}
	const int32 Primary = FMath::Clamp(GetRpgStatValue(Def->PrimaryStat), 1, 20);
	const int32 Secondary = FMath::Clamp(GetRpgStatValue(Def->SecondaryStat), 1, 20);
	// Baseline 5/5 gives 1.00x; each point above/below 5 scales primary +3.5%, secondary +1.8%.
	const float Mult = 1.0f + (Primary - 5) * 0.035f + (Secondary - 5) * 0.018f;
	return FMath::Clamp(Mult, 0.75f, 1.85f);
}

int64 UCountyPlayerProgressionSubsystem::AddSkillXp(ECountySkillType Skill, int64 BaseXp, FName SourceActionKey, bool bApplyMultipliers)
{
	EnsureInitialized();
	if (BaseXp <= 0)
	{
		return 0;
	}

	if (!SourceActionKey.IsNone())
	{
		if (ConsumedXpActionKeys.Contains(SourceActionKey))
		{
			return 0;
		}
		ConsumedXpActionKeys.Add(SourceActionKey);
	}

	FCountySkillProgress* Prog = SkillProgress.Find(Skill);
	if (!Prog)
	{
		return 0;
	}

	float Multiplier = 1.0f;
	if (bApplyMultipliers)
	{
		const FCountyNeedStatusModifiers StatusMods = GetAggregatedStatusModifiers();
		const float PerkXpMult = 1.0f + (static_cast<float>(CachedPerkModifiers.XpGainBonusBps) / 10000.0f);
		const float SynergyMult = GetSkillSynergyMultiplier(Skill);
		Multiplier = FMath::Clamp(StatusMods.XpGainMultiplier * PerkXpMult * SynergyMult, 0.50f, 3.00f);
	}

	const int64 EffectiveXp = FMath::Max<int64>(1, FMath::RoundToInt(static_cast<double>(BaseXp) * Multiplier));
	Prog->TotalXpEarned += EffectiveXp;
	Prog->TimesUsed += 1;

	if (Prog->Level >= MaxSkillLevel)
	{
		Prog->CurrentLevelXp = 0;
		return EffectiveXp;
	}

	Prog->CurrentLevelXp += EffectiveXp;
	while (Prog->Level < MaxSkillLevel)
	{
		const int64 Needed = GetXpRequiredForNextLevel(Prog->Level);
		if (Prog->CurrentLevelXp < Needed)
		{
			break;
		}
		Prog->CurrentLevelXp -= Needed;
		Prog->Level += 1;
		Prog->MasteryRank = ComputeMasteryRank(Prog->Level);
		// Grant 1 perk point on every even level up to cap (plus bonus on rank breakpoints).
		if (Prog->Level % 2 == 0 || Prog->Level == MaxSkillLevel)
		{
			AvailablePerkPoints += 1;
		}
		OnSkillLevelUp.Broadcast(Skill, Prog->Level, Prog->MasteryRank);
		CheckAutoSkillAchievements(Skill, Prog->Level);
	}

	if (Prog->Level >= MaxSkillLevel)
	{
		Prog->CurrentLevelXp = 0;
	}

	SetAchievementProgress(TEXT("ach.career.jack_of_trades"), GetTotalSkillLevels());
	return EffectiveXp;
}

float UCountyPlayerProgressionSubsystem::GetSkillWorkDurationMultiplier(ECountySkillType Skill) const
{
	const int32 Level = GetSkillLevel(Skill);
	const int32 SkillBps = FMath::RoundToInt((static_cast<float>(Level - 1) / static_cast<float>(MaxSkillLevel - 1)) * 1200.0f);
	const int32 TotalBps = FMath::Clamp(SkillBps + CachedPerkModifiers.WorkDurationReductionBps, 0, MaxWorkDurationReductionBpsCap);
	return 1.0f - (static_cast<float>(TotalBps) / 10000.0f);
}

int32 UCountyPlayerProgressionSubsystem::GetSkillQualityBonusBps(ECountySkillType Skill) const
{
	const int32 Level = GetSkillLevel(Skill);
	const int32 LevelBonus = (Level - 1) * 85; // Up to +1615 bps at level 20
	return FMath::Clamp(LevelBonus + CachedPerkModifiers.QualityBonusBps, 0, 3500);
}

int32 UCountyPlayerProgressionSubsystem::GetTotalSkillLevels() const
{
	int32 Total = 0;
	for (const TPair<ECountySkillType, FCountySkillProgress>& Pair : SkillProgress)
	{
		Total += Pair.Value.Level;
	}
	return Total;
}

void UCountyPlayerProgressionSubsystem::CheckAutoSkillAchievements(ECountySkillType Skill, int32 NewLevel)
{
	if (NewLevel >= 8)
	{
		const FName JourneymanAch = MakeSkillAchievId(Skill, false);
		if (!JourneymanAch.IsNone())
		{
			SetAchievementProgress(JourneymanAch, NewLevel);
		}
	}
	if (NewLevel >= 20)
	{
		const FName GrandmasterAch = MakeSkillAchievId(Skill, true);
		if (!GrandmasterAch.IsNone())
		{
			SetAchievementProgress(GrandmasterAch, NewLevel);
		}
	}
}

// =============================================================================
// Perks & Respec
// =============================================================================

void UCountyPlayerProgressionSubsystem::GrantPerkPoints(int32 Points)
{
	EnsureInitialized();
	if (Points > 0)
	{
		AvailablePerkPoints += Points;
	}
}

bool UCountyPlayerProgressionSubsystem::GetPerkDefinition(FName PerkId, FCountyPerkDefinition& OutDef) const
{
	if (const FCountyPerkDefinition* Found = PerkDefinitions.Find(PerkId))
	{
		OutDef = *Found;
		return true;
	}
	return false;
}

TArray<FCountyPerkDefinition> UCountyPlayerProgressionSubsystem::GetAllPerkDefinitions() const
{
	TArray<FCountyPerkDefinition> Result;
	Result.Reserve(PerkOrder.Num());
	for (const FName& Id : PerkOrder)
	{
		if (const FCountyPerkDefinition* Found = PerkDefinitions.Find(Id))
		{
			Result.Add(*Found);
		}
	}
	return Result;
}

TArray<FCountyPerkDefinition> UCountyPlayerProgressionSubsystem::GetPerksForSkill(ECountySkillType Skill) const
{
	TArray<FCountyPerkDefinition> Result;
	for (const FName& Id : PerkOrder)
	{
		if (const FCountyPerkDefinition* Found = PerkDefinitions.Find(Id))
		{
			if (Found->PrimarySkill == Skill)
			{
				Result.Add(*Found);
			}
		}
	}
	return Result;
}

TArray<FName> UCountyPlayerProgressionSubsystem::GetUnlockedPerkIds() const
{
	TArray<FName> Result = UnlockedPerks.Array();
	Result.Sort([](const FName& A, const FName& B) { return A.LexicalLess(B); });
	return Result;
}

bool UCountyPlayerProgressionSubsystem::IsPerkUnlocked(FName PerkId) const
{
	return UnlockedPerks.Contains(PerkId);
}

bool UCountyPlayerProgressionSubsystem::CanUnlockPerk(FName PerkId, FString& OutFailureReason) const
{
	const FCountyPerkDefinition* Def = PerkDefinitions.Find(PerkId);
	if (!Def)
	{
		OutFailureReason = TEXT("Perk definition not found.");
		return false;
	}
	if (UnlockedPerks.Contains(PerkId))
	{
		OutFailureReason = TEXT("Perk is already unlocked.");
		return false;
	}
	if (GetSkillLevel(Def->PrimarySkill) < Def->RequiredSkillLevel)
	{
		OutFailureReason = FString::Printf(TEXT("Requires skill level %d."), Def->RequiredSkillLevel);
		return false;
	}
	if (!Def->PrerequisitePerkId.IsNone() && !UnlockedPerks.Contains(Def->PrerequisitePerkId))
	{
		OutFailureReason = FString::Printf(TEXT("Requires prerequisite perk '%s'."), *Def->PrerequisitePerkId.ToString());
		return false;
	}
	if (AvailablePerkPoints < Def->PerkPointCost)
	{
		OutFailureReason = FString::Printf(TEXT("Requires %d perk point(s); %d available."), Def->PerkPointCost, AvailablePerkPoints);
		return false;
	}
	OutFailureReason.Reset();
	return true;
}

bool UCountyPlayerProgressionSubsystem::UnlockPerk(FName PerkId, FString& OutFailureReason)
{
	EnsureInitialized();
	if (!CanUnlockPerk(PerkId, OutFailureReason))
	{
		return false;
	}
	const FCountyPerkDefinition* Def = PerkDefinitions.Find(PerkId);
	AvailablePerkPoints -= Def->PerkPointCost;
	SpentPerkPoints += Def->PerkPointCost;
	UnlockedPerks.Add(PerkId);
	RebuildPerkModifierCache();
	OnPerkUnlocked.Broadcast(PerkId);
	SetAchievementProgress(TEXT("ach.dyn.perk_master"), UnlockedPerks.Num());
	return true;
}

FCountyPerkModifiers UCountyPlayerProgressionSubsystem::GetAggregatedPerkModifiers() const
{
	return CachedPerkModifiers;
}

void UCountyPlayerProgressionSubsystem::RebuildPerkModifierCache()
{
	CachedPerkModifiers = FCountyPerkModifiers();
	for (const FName& Id : UnlockedPerks)
	{
		if (const FCountyPerkDefinition* Def = PerkDefinitions.Find(Id))
		{
			CachedPerkModifiers.AddFrom(Def->Modifiers);
		}
	}
	CachedPerkModifiers.ClampToDesignBounds();
}

int64 UCountyPlayerProgressionSubsystem::ComputeRespecFeeCents(bool bSingleSkillOnly) const
{
	const int64 PerPoint = bSingleSkillOnly ? 15000 : 10000; // EC 150/pt single branch, EC 100/pt full
	const int64 Base = bSingleSkillOnly ? 25000 : 50000;
	return Base + static_cast<int64>(SpentPerkPoints) * PerPoint;
}

bool UCountyPlayerProgressionSubsystem::CanRespecPerks(FString& OutFailureReason) const
{
	if (UnlockedPerks.Num() == 0)
	{
		OutFailureReason = TEXT("No unlocked perks to refund.");
		return false;
	}
	if (RespecCooldownRemainingSec > 0.0f)
	{
		OutFailureReason = FString::Printf(TEXT("Respec on cooldown (%.0f simulated minutes remaining)."), RespecCooldownRemainingSec / 60.0f);
		return false;
	}
	OutFailureReason.Reset();
	return true;
}

FCountyPerkRespecResult UCountyPlayerProgressionSubsystem::RespecAllPerks(int64 AvailableCashCents, bool bBypassCooldown)
{
	EnsureInitialized();
	FCountyPerkRespecResult Result;

	if (UnlockedPerks.Num() == 0)
	{
		Result.FailureReason = TEXT("No unlocked perks to refund.");
		return Result;
	}
	if (!bBypassCooldown && RespecCooldownRemainingSec > 0.0f)
	{
		Result.FailureReason = TEXT("Respec is currently on cooldown.");
		return Result;
	}

	const int64 Fee = ComputeRespecFeeCents(false);
	if (AvailableCashCents < Fee)
	{
		Result.FeeCents = Fee;
		Result.FailureReason = TEXT("Insufficient funds for full perk respec.");
		return Result;
	}

	int32 RefundedPts = 0;
	int32 RemovedCount = 0;
	for (const FName& Id : UnlockedPerks)
	{
		if (const FCountyPerkDefinition* Def = PerkDefinitions.Find(Id))
		{
			RefundedPts += Def->PerkPointCost;
			++RemovedCount;
		}
	}

	UnlockedPerks.Reset();
	AvailablePerkPoints += RefundedPts;
	SpentPerkPoints = FMath::Max(0, SpentPerkPoints - RefundedPts);
	RespecCooldownRemainingSec = RespecCooldownDurationSec;
	RebuildPerkModifierCache();

	Result.bSuccess = true;
	Result.PerksRemoved = RemovedCount;
	Result.PerkPointsRefunded = RefundedPts;
	Result.FeeCents = Fee;
	return Result;
}

FCountyPerkRespecResult UCountyPlayerProgressionSubsystem::RespecSkillPerks(ECountySkillType Skill, int64 AvailableCashCents, bool bBypassCooldown)
{
	EnsureInitialized();
	FCountyPerkRespecResult Result;

	TArray<FName> ToRemove;
	int32 RefundedPts = 0;
	for (const FName& Id : UnlockedPerks)
	{
		if (const FCountyPerkDefinition* Def = PerkDefinitions.Find(Id))
		{
			if (Def->PrimarySkill == Skill)
			{
				ToRemove.Add(Id);
				RefundedPts += Def->PerkPointCost;
			}
		}
	}

	if (ToRemove.Num() == 0)
	{
		Result.FailureReason = TEXT("No unlocked perks found in the selected skill branch.");
		return Result;
	}
	if (!bBypassCooldown && RespecCooldownRemainingSec > 0.0f)
	{
		Result.FailureReason = TEXT("Respec is currently on cooldown.");
		return Result;
	}

	// Ensure no other branch perk depends on one we're removing.
	for (const FName& UnlockedId : UnlockedPerks)
	{
		if (ToRemove.Contains(UnlockedId))
		{
			continue;
		}
		if (const FCountyPerkDefinition* Def = PerkDefinitions.Find(UnlockedId))
		{
			if (!Def->PrerequisitePerkId.IsNone() && ToRemove.Contains(Def->PrerequisitePerkId))
			{
				Result.FailureReason = TEXT("Another unlocked perk depends on a perk in this branch.");
				return Result;
			}
		}
	}

	const int64 Fee = 25000 + static_cast<int64>(RefundedPts) * 15000;
	if (AvailableCashCents < Fee)
	{
		Result.FeeCents = Fee;
		Result.FailureReason = TEXT("Insufficient funds for branch perk respec.");
		return Result;
	}

	for (const FName& Id : ToRemove)
	{
		UnlockedPerks.Remove(Id);
	}
	AvailablePerkPoints += RefundedPts;
	SpentPerkPoints = FMath::Max(0, SpentPerkPoints - RefundedPts);
	RespecCooldownRemainingSec = RespecCooldownDurationSec * 0.5f;
	RebuildPerkModifierCache();

	Result.bSuccess = true;
	Result.PerksRemoved = ToRemove.Num();
	Result.PerkPointsRefunded = RefundedPts;
	Result.FeeCents = Fee;
	return Result;
}

// =============================================================================
// Achievements & Milestones
// =============================================================================

bool UCountyPlayerProgressionSubsystem::GetAchievementDefinition(FName AchievementId, FCountyAchievementDefinition& OutDef) const
{
	if (const FCountyAchievementDefinition* Found = AchievementDefinitions.Find(AchievementId))
	{
		OutDef = *Found;
		return true;
	}
	return false;
}

TArray<FCountyAchievementDefinition> UCountyPlayerProgressionSubsystem::GetAllAchievementDefinitions() const
{
	TArray<FCountyAchievementDefinition> Result;
	Result.Reserve(AchievementOrder.Num());
	for (const FName& Id : AchievementOrder)
	{
		if (const FCountyAchievementDefinition* Found = AchievementDefinitions.Find(Id))
		{
			Result.Add(*Found);
		}
	}
	return Result;
}

TArray<FCountyAchievementDefinition> UCountyPlayerProgressionSubsystem::GetAchievementsByCategory(ECountyAchievementCategory Category) const
{
	TArray<FCountyAchievementDefinition> Result;
	for (const FName& Id : AchievementOrder)
	{
		if (const FCountyAchievementDefinition* Found = AchievementDefinitions.Find(Id))
		{
			if (Found->Category == Category)
			{
				Result.Add(*Found);
			}
		}
	}
	return Result;
}

FCountyAchievementProgress UCountyPlayerProgressionSubsystem::GetAchievementProgress(FName AchievementId) const
{
	if (const FCountyAchievementProgress* Found = AchievementProgress.Find(AchievementId))
	{
		return *Found;
	}
	FCountyAchievementProgress Empty;
	Empty.AchievementId = AchievementId;
	return Empty;
}

bool UCountyPlayerProgressionSubsystem::IsAchievementUnlocked(FName AchievementId) const
{
	if (const FCountyAchievementProgress* Found = AchievementProgress.Find(AchievementId))
	{
		return Found->bUnlocked;
	}
	return false;
}

bool UCountyPlayerProgressionSubsystem::AdvanceAchievement(FName AchievementId, int64 DeltaAmount)
{
	EnsureInitialized();
	if (DeltaAmount <= 0)
	{
		return false;
	}
	const FCountyAchievementProgress* Cur = AchievementProgress.Find(AchievementId);
	const int64 NewVal = (Cur ? Cur->CurrentValue : 0) + DeltaAmount;
	return SetAchievementProgress(AchievementId, NewVal);
}

bool UCountyPlayerProgressionSubsystem::SetAchievementProgress(FName AchievementId, int64 AbsoluteValue)
{
	EnsureInitialized();
	const FCountyAchievementDefinition* Def = AchievementDefinitions.Find(AchievementId);
	FCountyAchievementProgress* Prog = AchievementProgress.Find(AchievementId);
	if (!Def || !Prog || Prog->bUnlocked)
	{
		return false;
	}

	if (AbsoluteValue > Prog->CurrentValue)
	{
		Prog->CurrentValue = FMath::Min(AbsoluteValue, Def->TargetValue);
	}

	if (Prog->CurrentValue >= Def->TargetValue)
	{
		Prog->bUnlocked = true;
		Prog->UnlockedUtcIso = FDateTime::UtcNow().ToIso8601();
		if (Def->RewardPerkPoints > 0)
		{
			AvailablePerkPoints += Def->RewardPerkPoints;
		}
		RecentUnlockedAchievements.Insert(AchievementId, 0);
		if (RecentUnlockedAchievements.Num() > 16)
		{
			RecentUnlockedAchievements.SetNum(16);
		}
		OnAchievementUnlocked.Broadcast(AchievementId, Def->RewardPoints);
		return true;
	}
	return false;
}

int32 UCountyPlayerProgressionSubsystem::GetUnlockedAchievementCount() const
{
	int32 Count = 0;
	for (const TPair<FName, FCountyAchievementProgress>& Pair : AchievementProgress)
	{
		if (Pair.Value.bUnlocked)
		{
			++Count;
		}
	}
	return Count;
}

int32 UCountyPlayerProgressionSubsystem::GetTotalAchievementPointsEarned() const
{
	int32 Total = 0;
	for (const TPair<FName, FCountyAchievementProgress>& Pair : AchievementProgress)
	{
		if (Pair.Value.bUnlocked)
		{
			if (const FCountyAchievementDefinition* Def = AchievementDefinitions.Find(Pair.Key))
			{
				Total += Def->RewardPoints;
			}
		}
	}
	return Total;
}

float UCountyPlayerProgressionSubsystem::GetCategoryCompletionFraction(ECountyAchievementCategory Category) const
{
	int32 Total = 0;
	int32 Unlocked = 0;
	for (const FName& Id : AchievementOrder)
	{
		if (const FCountyAchievementDefinition* Def = AchievementDefinitions.Find(Id))
		{
			if (Def->Category == Category)
			{
				++Total;
				if (IsAchievementUnlocked(Id))
				{
					++Unlocked;
				}
			}
		}
	}
	return (Total > 0) ? static_cast<float>(Unlocked) / static_cast<float>(Total) : 0.0f;
}

// =============================================================================
// Snapshot Export / Import
// =============================================================================

FCountyPlayerProgressionSnapshot UCountyPlayerProgressionSubsystem::ExportSnapshot() const
{
	FCountyPlayerProgressionSnapshot Snap;
	Snap.Needs = NeedState;
	Snap.ActiveStatuses = ActiveStatuses;
	SkillProgress.GenerateValueArray(Snap.Skills);
	Snap.UnlockedPerks = GetUnlockedPerkIds();
	Snap.AvailablePerkPoints = AvailablePerkPoints;
	Snap.SpentPerkPoints = SpentPerkPoints;
	AchievementProgress.GenerateValueArray(Snap.Achievements);
	Snap.RpgStats = RpgStats;
	Snap.TotalSimSecondsPlayed = TotalSimSecondsPlayed;
	return Snap;
}

void UCountyPlayerProgressionSubsystem::ImportSnapshot(const FCountyPlayerProgressionSnapshot& Snapshot)
{
	EnsureInitialized();
	NeedState = Snapshot.Needs;
	NeedState.ClampAll();
	ActiveStatuses = Snapshot.ActiveStatuses;
	RpgStats = Snapshot.RpgStats;
	AvailablePerkPoints = FMath::Max(0, Snapshot.AvailablePerkPoints);
	SpentPerkPoints = FMath::Max(0, Snapshot.SpentPerkPoints);
	TotalSimSecondsPlayed = FMath::Max<int64>(0, Snapshot.TotalSimSecondsPlayed);

	for (const FCountySkillProgress& P : Snapshot.Skills)
	{
		if (SkillDefinitions.Contains(P.Skill))
		{
			FCountySkillProgress Clean = P;
			Clean.Level = FMath::Clamp(Clean.Level, MinSkillLevel, MaxSkillLevel);
			Clean.MasteryRank = ComputeMasteryRank(Clean.Level);
			SkillProgress.Add(Clean.Skill, Clean);
		}
	}

	UnlockedPerks.Reset();
	for (const FName& Id : Snapshot.UnlockedPerks)
	{
		if (PerkDefinitions.Contains(Id))
		{
			UnlockedPerks.Add(Id);
		}
	}
	RebuildPerkModifierCache();

	for (const FCountyAchievementProgress& A : Snapshot.Achievements)
	{
		if (AchievementDefinitions.Contains(A.AchievementId))
		{
			AchievementProgress.Add(A.AchievementId, A);
		}
	}

	EvaluateThresholdStatuses();
}
