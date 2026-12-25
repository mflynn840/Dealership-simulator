// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CountyExtendedCampaignRuntime.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogCountyExtQuest, Log, All);

// ============================================================================
// EXTENDED CAMPAIGN & FACTION ENUMS
// ============================================================================

UENUM(BlueprintType)
enum class ECountyFactionId : uint8
{
	Citizens UMETA(DisplayName = "Citizens"),
	Merchants UMETA(DisplayName = "Merchants"),
	Police UMETA(DisplayName = "Police"),
	Courts UMETA(DisplayName = "Courts"),
	TownHall UMETA(DisplayName = "Town Hall"),
	Regulators UMETA(DisplayName = "Regulators"),
	Underworld UMETA(DisplayName = "Underworld"),
	Press UMETA(DisplayName = "Press")
};

UENUM(BlueprintType)
enum class ECountyFactionTier : uint8
{
	Hostile UMETA(DisplayName = "Hostile"),
	Unfriendly UMETA(DisplayName = "Unfriendly"),
	Neutral UMETA(DisplayName = "Neutral"),
	Friendly UMETA(DisplayName = "Friendly"),
	Allied UMETA(DisplayName = "Allied"),
	Trusted UMETA(DisplayName = "Trusted")
};

UENUM(BlueprintType)
enum class ECountyExtQuestCategory : uint8
{
	Business UMETA(DisplayName = "Business Campaign"),
	CivicAgency UMETA(DisplayName = "Civic / Agency Campaign"),
	Scenario UMETA(DisplayName = "Scenario / Special Arc")
};

UENUM(BlueprintType)
enum class ECountyExtQuestStatus : uint8
{
	Locked UMETA(DisplayName = "Locked"),
	Available UMETA(DisplayName = "Available"),
	Active UMETA(DisplayName = "Active"),
	Completed UMETA(DisplayName = "Completed")
};

UENUM(BlueprintType)
enum class ECountyExtQuestChoice : uint8
{
	None UMETA(DisplayName = "None"),
	ChoiceA UMETA(DisplayName = "Choice A"),
	ChoiceB UMETA(DisplayName = "Choice B")
};

UENUM(BlueprintType)
enum class ECountyRadiantJobType : uint8
{
	Delivery UMETA(DisplayName = "Delivery"),
	Repair UMETA(DisplayName = "Repair"),
	Towing UMETA(DisplayName = "Towing"),
	Appraisal UMETA(DisplayName = "Appraisal"),
	MysteryShopper UMETA(DisplayName = "Mystery Shopper"),
	Catering UMETA(DisplayName = "Catering"),
	Harvest UMETA(DisplayName = "Harvest"),
	Courier UMETA(DisplayName = "Courier")
};

UENUM(BlueprintType)
enum class ECountyRadiantStatus : uint8
{
	Available UMETA(DisplayName = "Available"),
	Active UMETA(DisplayName = "Active"),
	Completed UMETA(DisplayName = "Completed"),
	Failed UMETA(DisplayName = "Failed"),
	Expired UMETA(DisplayName = "Expired")
};

// ============================================================================
// EXTENDED CAMPAIGN & FACTION STRUCTS
// ============================================================================

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyFactionRepDelta
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFaction")
	ECountyFactionId Faction = ECountyFactionId::Citizens;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFaction")
	int32 Delta = 0;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyFactionStanding
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFaction")
	ECountyFactionId Faction = ECountyFactionId::Citizens;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFaction")
	FString DisplayName;

	/** Clamped strictly to [-1000, +1000]. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFaction")
	int32 Score = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFaction")
	ECountyFactionTier Tier = ECountyFactionTier::Neutral;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFaction")
	int32 TotalPositiveGained = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyFaction")
	int32 TotalNegativeLost = 0;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyExtQuestChapterDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	FName ChapterId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	FName CampaignKey;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	FString CampaignTitle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	ECountyExtQuestCategory Category = ECountyExtQuestCategory::Business;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	int32 ChapterIndex = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	FString ChapterTitle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	FString ContactName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	FString Location;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	FString Objective;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	FString ChoiceAText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	FString ChoiceBText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	FString ConsequenceSummary;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	FName PrerequisiteChapterId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	FName ChoiceAFlag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	FName ChoiceBFlag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	int64 RewardCashCents = 25000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	int32 RewardXp = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	TArray<FCountyFactionRepDelta> ChoiceARepDeltas;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	TArray<FCountyFactionRepDelta> ChoiceBRepDeltas;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyExtQuestChapterState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	FName ChapterId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	ECountyExtQuestStatus Status = ECountyExtQuestStatus::Locked;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	ECountyExtQuestChoice ChosenBranch = ECountyExtQuestChoice::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	int32 ObjectiveStepsDone = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	int32 ObjectiveStepsRequired = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	int32 StartedGameDay = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	int32 CompletedGameDay = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	FString CompletionReceiptId;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyExtQuestCompletionReceipt
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	bool bSuccess = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	bool bDuplicateIdempotentHit = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	FString ReceiptId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	FName ChapterId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	ECountyExtQuestChoice Branch = ECountyExtQuestChoice::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	FName GrantedFlag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	int64 RewardCashCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	int32 RewardXp = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	FString ErrorMessage;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyExtQuestJournalEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	FName ChapterId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	FName CampaignKey;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	FString Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	FString ContactAndLocation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	FString Objective;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	ECountyExtQuestStatus Status = ECountyExtQuestStatus::Available;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyExtQuest")
	ECountyExtQuestChoice Branch = ECountyExtQuestChoice::None;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyRadiantContract
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyRadiant")
	FString ContractId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyRadiant")
	ECountyRadiantJobType JobType = ECountyRadiantJobType::Delivery;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyRadiant")
	ECountyRadiantStatus Status = ECountyRadiantStatus::Available;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyRadiant")
	FString Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyRadiant")
	FString ClientName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyRadiant")
	FString PickupLocation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyRadiant")
	FString DropoffLocation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyRadiant")
	int32 Difficulty = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyRadiant")
	int32 PostedGameDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyRadiant")
	int32 DeadlineGameDay = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyRadiant")
	int64 PayoutCents = 15000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyRadiant")
	int32 RewardXp = 50;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyRadiant")
	ECountyFactionId RewardFaction = ECountyFactionId::Citizens;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyRadiant")
	int32 FactionRepReward = 15;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CountyRadiant")
	FString SettlementReceiptId;
};

// ============================================================================
// SUBSYSTEM
// ============================================================================

/**
 * Extended 28-campaign (84-chapter) quest catalog & runtime state machine
 * covering all documented business, civic/agency, and special-scenario arcs
 * plus the Cafe campaign, 8 county factions, A/B branching persistent flags,
 * idempotent chapter completion receipts, and a deterministic Radiant Odd-Job
 * contract generator.
 */
UCLASS()
class TP_THIRDPERSON_API UCountyExtendedCampaignRuntimeSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "CountyExtQuest")
	void ResetAndSeedCampaigns(int32 Seed = 7772026);

	UFUNCTION(BlueprintCallable, Category = "CountyExtQuest")
	void SetCurrentGameDay(int32 NewGameDay);

	UFUNCTION(BlueprintPure, Category = "CountyExtQuest")
	int32 GetCurrentGameDay() const { return CurrentGameDay; }

	// ---- CATALOG QUERIES ----

	UFUNCTION(BlueprintPure, Category = "CountyExtQuest|Catalog")
	int32 GetCampaignCount() const;

	UFUNCTION(BlueprintPure, Category = "CountyExtQuest|Catalog")
	int32 GetChapterCount() const { return ChapterDefs.Num(); }

	UFUNCTION(BlueprintPure, Category = "CountyExtQuest|Catalog")
	TArray<FName> GetAllCampaignKeys() const;

	UFUNCTION(BlueprintPure, Category = "CountyExtQuest|Catalog")
	bool GetChapterDef(FName ChapterId, FCountyExtQuestChapterDef& OutDef) const;

	UFUNCTION(BlueprintPure, Category = "CountyExtQuest|Catalog")
	TArray<FCountyExtQuestChapterDef> GetChaptersForCampaign(FName CampaignKey) const;

	// ---- STATE MACHINE ----

	UFUNCTION(BlueprintPure, Category = "CountyExtQuest|Runtime")
	bool GetChapterState(FName ChapterId, FCountyExtQuestChapterState& OutState) const;

	UFUNCTION(BlueprintPure, Category = "CountyExtQuest|Runtime")
	bool CanStartChapter(FName ChapterId, FString& OutReason) const;

	UFUNCTION(BlueprintCallable, Category = "CountyExtQuest|Runtime")
	bool StartChapter(FName ChapterId, FString& OutError);

	UFUNCTION(BlueprintCallable, Category = "CountyExtQuest|Runtime")
	bool AdvanceObjectiveProgress(FName ChapterId, int32 DeltaSteps = 1);

	UFUNCTION(BlueprintCallable, Category = "CountyExtQuest|Runtime")
	FCountyExtQuestCompletionReceipt CompleteChapterWithChoice(
		FName ChapterId,
		ECountyExtQuestChoice Choice,
		const FString& IdempotencyKey);

	UFUNCTION(BlueprintPure, Category = "CountyExtQuest|Runtime")
	bool HasStoryFlag(FName Flag) const { return StoryFlags.Contains(Flag); }

	UFUNCTION(BlueprintPure, Category = "CountyExtQuest|Runtime")
	TArray<FName> GetAllStoryFlags() const;

	UFUNCTION(BlueprintPure, Category = "CountyExtQuest|Runtime")
	int64 GetTotalEarnedQuestCashCents() const { return TotalEarnedCashCents; }

	UFUNCTION(BlueprintPure, Category = "CountyExtQuest|Runtime")
	int32 GetTotalEarnedQuestXp() const { return TotalEarnedXp; }

	UFUNCTION(BlueprintPure, Category = "CountyExtQuest|Runtime")
	float GetCampaignCompletionPercent(FName CampaignKey) const;

	UFUNCTION(BlueprintPure, Category = "CountyExtQuest|Runtime")
	TArray<FCountyExtQuestJournalEntry> BuildJournalSummary(bool bOnlyActiveOrAvailable) const;

	// ---- FACTIONS ----

	UFUNCTION(BlueprintPure, Category = "CountyFaction")
	FCountyFactionStanding GetFactionStanding(ECountyFactionId Faction) const;

	UFUNCTION(BlueprintPure, Category = "CountyFaction")
	TArray<FCountyFactionStanding> GetAllFactionStandings() const;

	UFUNCTION(BlueprintCallable, Category = "CountyFaction")
	int32 ApplyFactionRepDelta(ECountyFactionId Faction, int32 Delta, const FString& Reason);

	UFUNCTION(BlueprintPure, Category = "CountyFaction")
	static ECountyFactionTier ClassifyFactionTier(int32 Score);

	// ---- RADIANT SIDE-CONTRACTS ----

	UFUNCTION(BlueprintCallable, Category = "CountyRadiant")
	TArray<FString> GenerateRadiantContracts(int32 Seed, int32 Count, int32 GameDay);

	UFUNCTION(BlueprintPure, Category = "CountyRadiant")
	bool GetRadiantContract(const FString& ContractId, FCountyRadiantContract& OutContract) const;

	UFUNCTION(BlueprintPure, Category = "CountyRadiant")
	TArray<FCountyRadiantContract> GetAvailableRadiantContracts() const;

	UFUNCTION(BlueprintCallable, Category = "CountyRadiant")
	bool AcceptRadiantContract(const FString& ContractId, FString& OutError);

	UFUNCTION(BlueprintCallable, Category = "CountyRadiant")
	bool CompleteRadiantContract(const FString& ContractId, const FString& IdempotencyKey, int64& OutPaidCents, FString& OutError);

	UFUNCTION(BlueprintCallable, Category = "CountyRadiant")
	int32 ExpireOverdueRadiantContracts(int32 GameDay);

private:
	void SeedFactions();
	void SeedAllCampaignChapters();
	void AddChapter(
		FName ChapterId,
		FName CampaignKey,
		const FString& CampaignTitle,
		ECountyExtQuestCategory Category,
		int32 ChapterIndex,
		const FString& ChapterTitle,
		const FString& ContactName,
		const FString& Location,
		const FString& Objective,
		const FString& ChoiceAText,
		const FString& ChoiceBText,
		const FString& ConsequenceSummary,
		FName PrerequisiteChapterId,
		FName ChoiceAFlag,
		FName ChoiceBFlag,
		int64 RewardCashCents,
		int32 RewardXp,
		ECountyFactionId PrimaryFactionA,
		int32 PrimaryDeltaA,
		ECountyFactionId SecondaryFactionA,
		int32 SecondaryDeltaA,
		ECountyFactionId PrimaryFactionB,
		int32 PrimaryDeltaB,
		ECountyFactionId SecondaryFactionB,
		int32 SecondaryDeltaB);
	void RefreshUnlocks();
	FString NextId(const FString& Prefix);

	int32 CurrentGameDay = 1;
	int64 IdSequence = 1;
	int64 TotalEarnedCashCents = 0;
	int32 TotalEarnedXp = 0;

	TArray<FName> OrderedCampaignKeys;
	TMap<FName, FCountyExtQuestChapterDef> ChapterDefs;
	TArray<FName> OrderedChapterIds;
	TMap<FName, FCountyExtQuestChapterState> ChapterStates;
	TMap<FString, FCountyExtQuestCompletionReceipt> CompletionReceipts;
	TSet<FName> StoryFlags;

	TMap<ECountyFactionId, FCountyFactionStanding> Factions;
	TArray<FString> RepLog;

	TMap<FString, FCountyRadiantContract> RadiantContracts;
	TMap<FString, int64> RadiantSettlementReceipts;
};
