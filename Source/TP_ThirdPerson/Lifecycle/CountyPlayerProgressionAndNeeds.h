// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Construction/CountyDurableStore.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CountyPlayerProgressionAndNeeds.generated.h"

/**
 * Core personal need channels tracked on a 0..100 scale.
 * For Hunger, Thirst, Energy, Hygiene, Fitness, Morale, and Warmth: 100 is optimal.
 * For Stress: 0 is calm/optimal and 100 is critically overwhelmed.
 */
UENUM(BlueprintType)
enum class ECountyNeedType : uint8
{
	Hunger   UMETA(DisplayName = "Hunger"),
	Thirst   UMETA(DisplayName = "Thirst"),
	Energy   UMETA(DisplayName = "Energy"),
	Hygiene  UMETA(DisplayName = "Hygiene"),
	Stress   UMETA(DisplayName = "Stress"),
	Fitness  UMETA(DisplayName = "Fitness"),
	Morale   UMETA(DisplayName = "Morale"),
	Warmth   UMETA(DisplayName = "Warmth")
};

/** Activity modes that govern per-hour need decay and recovery curves. */
UENUM(BlueprintType)
enum class ECountyNeedActivity : uint8
{
	Idle     UMETA(DisplayName = "Idle"),
	Walking  UMETA(DisplayName = "Walking"),
	Sprinting UMETA(DisplayName = "Sprinting"),
	Working  UMETA(DisplayName = "Working"),
	Driving  UMETA(DisplayName = "Driving"),
	Sleeping UMETA(DisplayName = "Sleeping"),
	Cooking  UMETA(DisplayName = "Cooking"),
	Combat   UMETA(DisplayName = "Combat")
};

/** Timed and threshold-driven physiological/psychological status effects. */
UENUM(BlueprintType)
enum class ECountyNeedStatusEffect : uint8
{
	WellFed     UMETA(DisplayName = "Well Fed"),
	Caffeinated UMETA(DisplayName = "Caffeinated"),
	Exhausted   UMETA(DisplayName = "Exhausted"),
	Dehydrated  UMETA(DisplayName = "Dehydrated"),
	Stressed    UMETA(DisplayName = "Stressed"),
	WellRested  UMETA(DisplayName = "Well Rested"),
	Focused     UMETA(DisplayName = "Focused"),
	Injured     UMETA(DisplayName = "Injured"),
	Cold        UMETA(DisplayName = "Cold"),
	Overheated  UMETA(DisplayName = "Overheated"),
	Inspired    UMETA(DisplayName = "Inspired")
};

/** Ten trainable county occupation and personal life skills (levels 1..20). */
UENUM(BlueprintType)
enum class ECountySkillType : uint8
{
	Driving     UMETA(DisplayName = "Driving"),
	Wrenching   UMETA(DisplayName = "Wrenching"),
	Sales       UMETA(DisplayName = "Sales"),
	Culinary    UMETA(DisplayName = "Culinary"),
	Hospitality UMETA(DisplayName = "Hospitality"),
	Farming     UMETA(DisplayName = "Farming"),
	Law         UMETA(DisplayName = "Law"),
	Rhetoric    UMETA(DisplayName = "Rhetoric"),
	Athletics   UMETA(DisplayName = "Athletics"),
	Finance     UMETA(DisplayName = "Finance")
};

/** Mastery rank labels derived from skill level (1..20). */
UENUM(BlueprintType)
enum class ECountySkillMasteryRank : uint8
{
	Novice      UMETA(DisplayName = "Novice"),       // 1..3
	Apprentice  UMETA(DisplayName = "Apprentice"),   // 4..7
	Journeyman  UMETA(DisplayName = "Journeyman"),   // 8..11
	Expert      UMETA(DisplayName = "Expert"),       // 12..15
	Master      UMETA(DisplayName = "Master"),       // 16..19
	Grandmaster UMETA(DisplayName = "Grandmaster")   // 20
};

/** The 6 RPG stat axes aligned with FCountyPlayerStatsRecord. */
UENUM(BlueprintType)
enum class ECountyNeedRpgStat : uint8
{
	Strength     UMETA(DisplayName = "Strength"),
	Intelligence UMETA(DisplayName = "Intelligence"),
	Charm        UMETA(DisplayName = "Charm"),
	Luck         UMETA(DisplayName = "Luck"),
	Dexterity    UMETA(DisplayName = "Dexterity"),
	Endurance    UMETA(DisplayName = "Endurance")
};

/** Achievement tracking domains. */
UENUM(BlueprintType)
enum class ECountyAchievementCategory : uint8
{
	Career   UMETA(DisplayName = "Career"),
	Driving  UMETA(DisplayName = "Driving"),
	Business UMETA(DisplayName = "Business"),
	Social   UMETA(DisplayName = "Social"),
	Civic    UMETA(DisplayName = "Civic"),
	Survival UMETA(DisplayName = "Survival"),
	Dynasty  UMETA(DisplayName = "Dynasty")
};

/** Current scalar state for all 8 personal needs plus wellness metadata. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyNeedState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs")
	float Hunger = 85.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs")
	float Thirst = 85.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs")
	float Energy = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs")
	float Hygiene = 90.0f;

	/** Inverted polarity: 0 = completely calm, 100 = maxed out stress. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs")
	float Stress = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs")
	float Fitness = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs")
	float Morale = 80.0f;

	/** Comfort target ~50..80. Below 25 triggers Cold; above 92 triggers Overheated. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs")
	float Warmth = 68.0f;

	/** Current simulated body health snapshot (0..100) for medical/injury gating. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs")
	float WellnessHealth = 100.0f;

	/** Cached ambient temperature in Celsius used for Warmth drift. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs")
	float AmbientTempCelsius = 21.0f;

	/** Effective clothing insulation rating (0.0 = none, 1.0 = heavy winter parka). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs")
	float ClothingInsulation = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs")
	bool bIndoors = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs")
	ECountyNeedActivity CurrentActivity = ECountyNeedActivity::Idle;

	/** Total simulated seconds elapsed since last medical clinic checkup. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs")
	int64 SecondsSinceLastCheckup = 86400;

	/** Cooldown remaining before another clinic checkup discount applies. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs")
	float CheckupCooldownSeconds = 0.0f;

	float GetValue(ECountyNeedType Type) const;
	void SetValue(ECountyNeedType Type, float NewValue);
	void AddDelta(ECountyNeedType Type, float Delta);
	void ClampAll();
};

/** Per-hour delta profile for a given activity (negative = drain, positive = recovery). */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyNeedActivityRates
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs")
	ECountyNeedActivity Activity = ECountyNeedActivity::Idle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs")
	float HungerPerHour = -2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs")
	float ThirstPerHour = -3.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs")
	float EnergyPerHour = -2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs")
	float HygienePerHour = -1.5f;

	/** Positive = adds stress, negative = relieves stress. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs")
	float StressPerHour = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs")
	float FitnessPerHour = -0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs")
	float MoralePerHour = -0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs")
	float ActivityWarmthOffset = 0.0f;
};

/** Active status effect instance with remaining duration, stacks, and source metadata. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyNeedStatusInstance
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Status")
	ECountyNeedStatusEffect Effect = ECountyNeedStatusEffect::WellFed;

	/** Remaining duration in simulated seconds. Negative means condition-driven (sticky). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Status")
	float RemainingSeconds = -1.0f;

	/** Stack count (1..MaxStacks). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Status")
	int32 Stacks = 1;

	/** True when currently maintained automatically by a need threshold condition. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Status")
	bool bThresholdDriven = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Status")
	FName SourceId;
};

/** Aggregated gameplay modifiers derived from all active status effects. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyNeedStatusModifiers
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Status")
	float MoveSpeedMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Status")
	float StaminaRegenMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Status")
	float WorkSpeedMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Status")
	float XpGainMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Status")
	float SalesCharmMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Status")
	float HealthRegenPerHour = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Status")
	float StressGainMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Status")
	bool bCanSprint = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Status")
	int32 ActiveDebuffCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Status")
	int32 ActiveBuffCount = 0;
};

/** Static definition of a consumable item's effect on needs and status buffs. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyNeedConsumableEffect
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Consumable")
	FName EffectId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Consumable")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Consumable")
	float HungerDelta = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Consumable")
	float ThirstDelta = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Consumable")
	float EnergyDelta = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Consumable")
	float HygieneDelta = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Consumable")
	float StressDelta = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Consumable")
	float FitnessDelta = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Consumable")
	float MoraleDelta = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Consumable")
	float WarmthDelta = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Consumable")
	float HealthDelta = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Consumable")
	bool bGrantsStatus = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Consumable")
	ECountyNeedStatusEffect GrantedStatus = ECountyNeedStatusEffect::WellFed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Consumable")
	float StatusDurationSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Consumable")
	bool bClearsInjured = false;
};

/** Receipt returned by PerformMedicalCheckup. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyNeedMedicalReceipt
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Medical")
	bool bSuccess = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Medical")
	int64 FeeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Medical")
	bool bHardshipWaived = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Medical")
	float HealthRestored = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Medical")
	bool bClearedInjured = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Medical")
	FString Message;
};

/** Outcome summary returned by SimulateSleep. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyNeedSleepReport
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Sleep")
	float HoursSlept = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Sleep")
	float EnergyRecovered = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Sleep")
	float StressReduced = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Sleep")
	float HealthRecovered = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Sleep")
	bool bGrantedWellRested = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Sleep")
	bool bWasFullCycle = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Needs|Sleep")
	float EfficiencyMultiplier = 1.0f;
};

/** Static metadata for one of the 10 skills and its RPG stat synergies. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountySkillDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skills")
	ECountySkillType Skill = ECountySkillType::Driving;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skills")
	FName SkillId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skills")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skills")
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skills")
	ECountyNeedRpgStat PrimaryStat = ECountyNeedRpgStat::Dexterity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skills")
	ECountyNeedRpgStat SecondaryStat = ECountyNeedRpgStat::Intelligence;

	/** Max work duration reduction at level 20 (design caps at 20% = 2000 bps). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skills")
	int32 MaxDurationReductionBps = 2000;
};

/** Runtime progress record for a single skill. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountySkillProgress
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skills")
	ECountySkillType Skill = ECountySkillType::Driving;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skills")
	int32 Level = 1;

	/** Current XP inside the current level toward the next level. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skills")
	int64 CurrentLevelXp = 0;

	/** Cumulative XP ever earned in this skill. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skills")
	int64 TotalXpEarned = 0;

	/** Number of times this skill reached level 20 or triggered mastery milestones. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skills")
	int32 TimesUsed = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skills")
	ECountySkillMasteryRank MasteryRank = ECountySkillMasteryRank::Novice;
};

/** Numeric stat and economic modifiers contributed by a single perk or aggregated across unlocked perks. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPerkModifiers
{
	GENERATED_BODY()

	/** Basis points (100 bps = 1%). Work duration reduction capped globally at 2000 bps (20%). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	int32 WorkDurationReductionBps = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	int32 MaterialSavingsBps = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	int32 SalePriceBonusBps = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	int32 PurchaseDiscountBps = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	int32 XpGainBonusBps = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	int32 NeedDecayReductionBps = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	int32 CarryWeightBonusGrams = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	int32 RepairBonusBps = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	int32 FuelEfficiencyBps = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	int32 LegalFeeReductionBps = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	int32 CritQualityChanceBps = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	int32 QualityBonusBps = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	int32 InterestRateBonusBps = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	int32 HospitalityTipBonusBps = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	float HealthRegenBonusPerHour = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	float MaxStaminaBonus = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	int32 FarmingYieldBonusBps = 0;

	void AddFrom(const FCountyPerkModifiers& Other);
	void ClampToDesignBounds();
};

/** Static definition of one unlockable perk in the 40+ perk tree. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPerkDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	FName PerkId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	ECountySkillType PrimarySkill = ECountySkillType::Driving;

	/** Tier 1..4 inside the skill tree. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	int32 Tier = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	int32 RequiredSkillLevel = 1;

	/** Optional prerequisite perk ID that must already be unlocked. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	FName PrerequisitePerkId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	int32 PerkPointCost = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	FCountyPerkModifiers Modifiers;
};

/** Result of a full or single-skill perk respec request. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPerkRespecResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	bool bSuccess = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	int32 PerksRemoved = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	int32 PerkPointsRefunded = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	int64 FeeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Perks")
	FString FailureReason;
};

/** Static definition of one trackable achievement/milestone. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyAchievementDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Achievements")
	FName AchievementId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Achievements")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Achievements")
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Achievements")
	ECountyAchievementCategory Category = ECountyAchievementCategory::Career;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Achievements")
	int64 TargetValue = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Achievements")
	int32 RewardPoints = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Achievements")
	int32 RewardPerkPoints = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Achievements")
	int64 RewardCashCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Achievements")
	FName RewardTitleTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Achievements")
	bool bHidden = false;
};

/** Runtime progress state for a single achievement. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyAchievementProgress
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Achievements")
	FName AchievementId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Achievements")
	int64 CurrentValue = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Achievements")
	bool bUnlocked = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Achievements")
	FString UnlockedUtcIso;
};

/** Serializable snapshot capturing all progression & needs state for save integration. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPlayerProgressionSnapshot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Save")
	FCountyNeedState Needs;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Save")
	TArray<FCountyNeedStatusInstance> ActiveStatuses;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Save")
	TArray<FCountySkillProgress> Skills;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Save")
	TArray<FName> UnlockedPerks;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Save")
	int32 AvailablePerkPoints = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Save")
	int32 SpentPerkPoints = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Save")
	TArray<FCountyAchievementProgress> Achievements;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Save")
	FCountyPlayerStatsRecord RpgStats;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Save")
	int64 TotalSimSecondsPlayed = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnCountyNeedChanged, ECountyNeedType, NeedType, float, OldValue, float, NewValue);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCountyNeedStatusChanged, ECountyNeedStatusEffect, Effect, bool, bActive);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnCountySkillLevelUp, ECountySkillType, Skill, int32, NewLevel, ECountySkillMasteryRank, NewRank);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCountyPerkUnlocked, FName, PerkId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCountyAchievementUnlocked, FName, AchievementId, int32, RewardPoints);

/**
 * GameInstanceSubsystem owning personal needs & wellness, timed/threshold status effects,
 * 10 occupation/life skills (levels 1..20 with RPG stat synergies), 44 perks with respec rules,
 * and 36 achievements across 7 categories.
 *
 * Thread-safety: Intended for game-thread simulation and UI queries.
 */
UCLASS()
class TP_THIRDPERSON_API UCountyPlayerProgressionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr int32 MinSkillLevel = 1;
	static constexpr int32 MaxSkillLevel = 20;
	static constexpr int32 MaxWorkDurationReductionBpsCap = 2000; // LIFE-05: 20% hard cap
	static constexpr int64 BaseCheckupFeeCents = 5000;            // EC 50 cap per LIFE-04
	static constexpr float CheckupCooldownDurationSec = 14400.0f; // 4 simulated hours
	static constexpr float RespecCooldownDurationSec = 86400.0f;  // 24 simulated hours

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Safe idempotent initializer usable directly in headless automation tests. */
	UFUNCTION(BlueprintCallable, Category="Progression")
	void EnsureInitialized();

	// -------------------------------------------------------------------------
	// Delegates
	// -------------------------------------------------------------------------
	UPROPERTY(BlueprintAssignable, Category="Progression|Events")
	FOnCountyNeedChanged OnNeedChanged;

	UPROPERTY(BlueprintAssignable, Category="Progression|Events")
	FOnCountyNeedStatusChanged OnStatusEffectChanged;

	UPROPERTY(BlueprintAssignable, Category="Progression|Events")
	FOnCountySkillLevelUp OnSkillLevelUp;

	UPROPERTY(BlueprintAssignable, Category="Progression|Events")
	FOnCountyPerkUnlocked OnPerkUnlocked;

	UPROPERTY(BlueprintAssignable, Category="Progression|Events")
	FOnCountyAchievementUnlocked OnAchievementUnlocked;

	// -------------------------------------------------------------------------
	// Personal Needs & Wellness
	// -------------------------------------------------------------------------
	UFUNCTION(BlueprintPure, Category="Needs")
	const FCountyNeedState& GetNeedState() const { return NeedState; }

	UFUNCTION(BlueprintPure, Category="Needs")
	float GetNeedValue(ECountyNeedType Type) const;

	UFUNCTION(BlueprintCallable, Category="Needs")
	void SetNeedValue(ECountyNeedType Type, float NewValue);

	UFUNCTION(BlueprintCallable, Category="Needs")
	void SetCurrentActivity(ECountyNeedActivity Activity);

	UFUNCTION(BlueprintPure, Category="Needs")
	ECountyNeedActivity GetCurrentActivity() const { return NeedState.CurrentActivity; }

	UFUNCTION(BlueprintCallable, Category="Needs")
	void SetEnvironmentState(float AmbientTempCelsius, float ClothingInsulation, bool bIndoors);

	UFUNCTION(BlueprintPure, Category="Needs")
	FCountyNeedActivityRates GetActivityRates(ECountyNeedActivity Activity) const;

	/** Advances needs, ambient warmth drift, status effect timers, and threshold checks. */
	UFUNCTION(BlueprintCallable, Category="Needs")
	void TickNeeds(float DeltaSimSeconds);

	/** Computes sleep/nap recovery curves based on duration and bed quality tier (1..5). */
	UFUNCTION(BlueprintCallable, Category="Needs")
	FCountyNeedSleepReport SimulateSleep(float DurationHours, int32 BedQualityTier = 2);

	/** Applies a registered consumable effect by ID (e.g. "consume.meal", "consume.coffee"). */
	UFUNCTION(BlueprintCallable, Category="Needs")
	bool ApplyConsumableEffectById(FName EffectId);

	/** Applies an explicit consumable effect definition. */
	UFUNCTION(BlueprintCallable, Category="Needs")
	void ApplyConsumableEffect(const FCountyNeedConsumableEffect& Effect);

	/** Looks up a registered consumable effect definition. */
	UFUNCTION(BlueprintPure, Category="Needs")
	bool GetConsumableEffect(FName EffectId, FCountyNeedConsumableEffect& OutEffect) const;

	/** Returns all registered consumable effect IDs. */
	UFUNCTION(BlueprintPure, Category="Needs")
	TArray<FName> GetAllConsumableEffectIds() const;

	/** Performs a clinic checkup resetting Injured status and restoring baseline wellness. */
	UFUNCTION(BlueprintCallable, Category="Needs|Medical")
	FCountyNeedMedicalReceipt PerformMedicalCheckup(int64 AvailableCashCents, bool bHardshipWaiver = false);

	/** Directly sets wellness health (0..100); values <= 50 may trigger Injured status. */
	UFUNCTION(BlueprintCallable, Category="Needs|Medical")
	void SetWellnessHealth(float NewHealth);

	/** Weighted wellness index 0..100 combining all 8 needs (Stress inverted). */
	UFUNCTION(BlueprintPure, Category="Needs")
	float GetOverallWellnessScore() const;

	// -------------------------------------------------------------------------
	// Status Effects
	// -------------------------------------------------------------------------
	UFUNCTION(BlueprintPure, Category="Needs|Status")
	const TArray<FCountyNeedStatusInstance>& GetActiveStatuses() const { return ActiveStatuses; }

	UFUNCTION(BlueprintPure, Category="Needs|Status")
	bool HasStatusEffect(ECountyNeedStatusEffect Effect) const;

	/** Applies or refreshes a timed status effect, respecting mutual exclusion rules. */
	UFUNCTION(BlueprintCallable, Category="Needs|Status")
	void ApplyTimedStatusEffect(ECountyNeedStatusEffect Effect, float DurationSeconds, FName SourceId = NAME_None, int32 AddStacks = 1);

	/** Clears a status effect immediately (returns true if it was active). */
	UFUNCTION(BlueprintCallable, Category="Needs|Status")
	bool ClearStatusEffect(ECountyNeedStatusEffect Effect);

	/** Evaluates threshold-driven status conditions from current NeedState. */
	UFUNCTION(BlueprintCallable, Category="Needs|Status")
	void EvaluateThresholdStatuses();

	/** Aggregates modifiers across every currently active status effect. */
	UFUNCTION(BlueprintPure, Category="Needs|Status")
	FCountyNeedStatusModifiers GetAggregatedStatusModifiers() const;

	/** Checks whether two status effects are mutually exclusive (e.g., Cold vs Overheated). */
	static bool AreStatusEffectsConflicting(ECountyNeedStatusEffect A, ECountyNeedStatusEffect B);

	static FText GetStatusEffectDisplayName(ECountyNeedStatusEffect Effect);

	// -------------------------------------------------------------------------
	// RPG Stats & 10 Skills
	// -------------------------------------------------------------------------
	UFUNCTION(BlueprintCallable, Category="Skills")
	void SetRpgStats(const FCountyPlayerStatsRecord& InStats);

	UFUNCTION(BlueprintPure, Category="Skills")
	const FCountyPlayerStatsRecord& GetRpgStats() const { return RpgStats; }

	UFUNCTION(BlueprintPure, Category="Skills")
	int32 GetRpgStatValue(ECountyNeedRpgStat Stat) const;

	UFUNCTION(BlueprintPure, Category="Skills")
	bool GetSkillDefinition(ECountySkillType Skill, FCountySkillDefinition& OutDef) const;

	UFUNCTION(BlueprintPure, Category="Skills")
	TArray<FCountySkillDefinition> GetAllSkillDefinitions() const;

	UFUNCTION(BlueprintPure, Category="Skills")
	FCountySkillProgress GetSkillProgress(ECountySkillType Skill) const;

	UFUNCTION(BlueprintPure, Category="Skills")
	int32 GetSkillLevel(ECountySkillType Skill) const;

	/** XP required to advance from CurrentLevel to CurrentLevel + 1 (0 if already level 20). */
	UFUNCTION(BlueprintPure, Category="Skills")
	static int64 GetXpRequiredForNextLevel(int32 CurrentLevel);

	/** Cumulative XP required to reach TargetLevel from level 1. */
	UFUNCTION(BlueprintPure, Category="Skills")
	static int64 GetCumulativeXpForLevel(int32 TargetLevel);

	UFUNCTION(BlueprintPure, Category="Skills")
	static ECountySkillMasteryRank ComputeMasteryRank(int32 Level);

	/** RPG stat synergy multiplier (typically 0.85 .. 1.65) for a skill. */
	UFUNCTION(BlueprintPure, Category="Skills")
	float GetSkillSynergyMultiplier(ECountySkillType Skill) const;

	/**
	 * Awards XP to a skill with status/perk/synergy multipliers.
	 * Pass a non-empty SourceActionKey to prevent duplicate-completion exploits.
	 * Returns total effective XP granted (0 if ignored as duplicate).
	 */
	UFUNCTION(BlueprintCallable, Category="Skills")
	int64 AddSkillXp(ECountySkillType Skill, int64 BaseXp, FName SourceActionKey = NAME_None, bool bApplyMultipliers = true);

	/** Returns normalized work duration multiplier (0.80 .. 1.00, capped at 20% reduction). */
	UFUNCTION(BlueprintPure, Category="Skills")
	float GetSkillWorkDurationMultiplier(ECountySkillType Skill) const;

	/** Returns skill quality bonus in basis points (0..2500 bps). */
	UFUNCTION(BlueprintPure, Category="Skills")
	int32 GetSkillQualityBonusBps(ECountySkillType Skill) const;

	/** Returns sum of all 10 skill levels (10..200). */
	UFUNCTION(BlueprintPure, Category="Skills")
	int32 GetTotalSkillLevels() const;

	// -------------------------------------------------------------------------
	// 40+ Perks & Respec
	// -------------------------------------------------------------------------
	UFUNCTION(BlueprintPure, Category="Perks")
	int32 GetAvailablePerkPoints() const { return AvailablePerkPoints; }

	UFUNCTION(BlueprintPure, Category="Perks")
	int32 GetSpentPerkPoints() const { return SpentPerkPoints; }

	UFUNCTION(BlueprintCallable, Category="Perks")
	void GrantPerkPoints(int32 Points);

	UFUNCTION(BlueprintPure, Category="Perks")
	bool GetPerkDefinition(FName PerkId, FCountyPerkDefinition& OutDef) const;

	UFUNCTION(BlueprintPure, Category="Perks")
	TArray<FCountyPerkDefinition> GetAllPerkDefinitions() const;

	UFUNCTION(BlueprintPure, Category="Perks")
	TArray<FCountyPerkDefinition> GetPerksForSkill(ECountySkillType Skill) const;

	UFUNCTION(BlueprintPure, Category="Perks")
	TArray<FName> GetUnlockedPerkIds() const;

	UFUNCTION(BlueprintPure, Category="Perks")
	bool IsPerkUnlocked(FName PerkId) const;

	UFUNCTION(BlueprintPure, Category="Perks")
	bool CanUnlockPerk(FName PerkId, FString& OutFailureReason) const;

	UFUNCTION(BlueprintCallable, Category="Perks")
	bool UnlockPerk(FName PerkId, FString& OutFailureReason);

	UFUNCTION(BlueprintPure, Category="Perks")
	FCountyPerkModifiers GetAggregatedPerkModifiers() const;

	/** Computes integer-cent fee for full perk respec based on spent perk points. */
	UFUNCTION(BlueprintPure, Category="Perks")
	int64 ComputeRespecFeeCents(bool bSingleSkillOnly) const;

	/** Returns true when respec cooldown has expired. */
	UFUNCTION(BlueprintPure, Category="Perks")
	bool CanRespecPerks(FString& OutFailureReason) const;

	/** Refunds all unlocked perks (or one skill branch) after validating funds and cooldown. */
	UFUNCTION(BlueprintCallable, Category="Perks")
	FCountyPerkRespecResult RespecAllPerks(int64 AvailableCashCents, bool bBypassCooldown = false);

	UFUNCTION(BlueprintCallable, Category="Perks")
	FCountyPerkRespecResult RespecSkillPerks(ECountySkillType Skill, int64 AvailableCashCents, bool bBypassCooldown = false);

	// -------------------------------------------------------------------------
	// 30+ Achievements & Milestones
	// -------------------------------------------------------------------------
	UFUNCTION(BlueprintPure, Category="Achievements")
	bool GetAchievementDefinition(FName AchievementId, FCountyAchievementDefinition& OutDef) const;

	UFUNCTION(BlueprintPure, Category="Achievements")
	TArray<FCountyAchievementDefinition> GetAllAchievementDefinitions() const;

	UFUNCTION(BlueprintPure, Category="Achievements")
	TArray<FCountyAchievementDefinition> GetAchievementsByCategory(ECountyAchievementCategory Category) const;

	UFUNCTION(BlueprintPure, Category="Achievements")
	FCountyAchievementProgress GetAchievementProgress(FName AchievementId) const;

	UFUNCTION(BlueprintPure, Category="Achievements")
	bool IsAchievementUnlocked(FName AchievementId) const;

	/** Adds progress toward an achievement; returns true if this call unlocked it. */
	UFUNCTION(BlueprintCallable, Category="Achievements")
	bool AdvanceAchievement(FName AchievementId, int64 DeltaAmount);

	/** Sets exact progress toward an achievement (monotonic); returns true if newly unlocked. */
	UFUNCTION(BlueprintCallable, Category="Achievements")
	bool SetAchievementProgress(FName AchievementId, int64 AbsoluteValue);

	UFUNCTION(BlueprintPure, Category="Achievements")
	int32 GetUnlockedAchievementCount() const;

	UFUNCTION(BlueprintPure, Category="Achievements")
	int32 GetTotalAchievementPointsEarned() const;

	UFUNCTION(BlueprintPure, Category="Achievements")
	float GetCategoryCompletionFraction(ECountyAchievementCategory Category) const;

	UFUNCTION(BlueprintPure, Category="Achievements")
	TArray<FName> GetRecentUnlockedAchievements() const { return RecentUnlockedAchievements; }

	// -------------------------------------------------------------------------
	// Save Snapshot / Restore
	// -------------------------------------------------------------------------
	UFUNCTION(BlueprintPure, Category="Progression|Save")
	FCountyPlayerProgressionSnapshot ExportSnapshot() const;

	UFUNCTION(BlueprintCallable, Category="Progression|Save")
	void ImportSnapshot(const FCountyPlayerProgressionSnapshot& Snapshot);

	/** Resets runtime progress back to fresh level-1 character defaults while keeping catalogs. */
	UFUNCTION(BlueprintCallable, Category="Progression")
	void ResetRuntimeState();

private:
	void RegisterActivityRates();
	void RegisterConsumableEffects();
	void RegisterSkillDefinitions();
	void RegisterPerkDefinitions();
	void RegisterAchievementDefinitions();
	void RebuildPerkModifierCache();
	void RemoveConflictingStatuses(ECountyNeedStatusEffect Incoming);
	void SetThresholdStatus(ECountyNeedStatusEffect Effect, bool bShouldBeActive, FName SourceId);
	void CheckAutoSkillAchievements(ECountySkillType Skill, int32 NewLevel);

	bool bInitialized = false;

	FCountyNeedState NeedState;
	FCountyPlayerStatsRecord RpgStats;
	TArray<FCountyNeedStatusInstance> ActiveStatuses;

	TMap<ECountyNeedActivity, FCountyNeedActivityRates> ActivityRates;
	TMap<FName, FCountyNeedConsumableEffect> ConsumableEffects;

	TMap<ECountySkillType, FCountySkillDefinition> SkillDefinitions;
	TMap<ECountySkillType, FCountySkillProgress> SkillProgress;
	TSet<FName> ConsumedXpActionKeys;

	TMap<FName, FCountyPerkDefinition> PerkDefinitions;
	TArray<FName> PerkOrder;
	TSet<FName> UnlockedPerks;
	FCountyPerkModifiers CachedPerkModifiers;
	int32 AvailablePerkPoints = 0;
	int32 SpentPerkPoints = 0;
	float RespecCooldownRemainingSec = 0.0f;

	TMap<FName, FCountyAchievementDefinition> AchievementDefinitions;
	TArray<FName> AchievementOrder;
	TMap<FName, FCountyAchievementProgress> AchievementProgress;
	TArray<FName> RecentUnlockedAchievements;

	int64 TotalSimSecondsPlayed = 0;
};
