#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Quests/CountyCampaignCatalog.h"
#include "Quests/CountyQuestCatalog.h"
#include "CountyQuestSubsystem.generated.h"

class ACountyQuestContact;
class APlayerController;
class UAudioComponent;

enum class ECountyQuestJournalCategory : uint8
{
	MainStory, Business, SideQuest, Underworld
};

struct FCountyQuestEntry
{
	FName Id;
	FString Title;
	FString Objective;
	ECountyQuestJournalCategory Category = ECountyQuestJournalCategory::MainStory;
	bool bComplete = false;
	bool bDiscovered = false;
};

struct FCountyQuestMarker
{
	FVector Location;
	FString Label;
	bool bDiscovery = false;
};

struct FCountyCampaignChapterEntry
{
	FName ChapterId;
	FString ChapterTitle;
	FString ContactName;
	FString Objective;
	TArray<FCountyQuestLine> Dialogue;
	int32 ChapterIndex = 0;
	bool bUnlocked = false;
	bool bCurrent = false;
	bool bCompleted = false;
	bool bDomainReady = false;
};

struct FCountyCampaignEntry
{
	FName CampaignId;
	FName ActiveChapterId;
	FString CampaignTitle;
	FString ChapterTitle;
	FString ContactName;
	FString Location;
	FString Objective;
	FString ChoiceA;
	FString ChoiceB;
	FString ConsequenceSummary;
	TArray<FCountyQuestLine> Dialogue;
	TArray<FCountyCampaignChapterEntry> Chapters;
	int32 ChapterIndex = 0;
	int32 TotalChapters = 3;
	int32 SelectedChoice = 0; // 0 = undecided, 1 = A, 2 = B
	bool bCompleted = false;
	bool bDomainReady = false;
};

UCLASS()
class TP_THIRDPERSON_API UCountyQuestSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& World) override;
	virtual void Deinitialize() override;

	TArray<FCountyQuestEntry> GetJournal() const;
	TArray<FCountyQuestMarker> GetMarkers() const;
	FString GetSubtitle() const;
	FString GetTrackedObjective() const;
	const TArray<FString>& GetConversationLog() const { return ConversationLog; }
	FName GetTracked() const { return Tracked; }
	void ToggleTracking(FName Id);
	bool CanSkipDialogue(const APlayerController* Player) const;
	void SkipDialogue(const APlayerController* Player);
	int32 GetRevision() const { return Revision; }
	static TSet<FName> GetSandboxContactIds();
	bool Talk(ACountyQuestContact& Contact, AActor* Interactor);
	void StartMentorHandoff();
	void NotifyIntroTaxiArrival();
	void TriggerMayorArrivalGreeting(APlayerController* Player);
	ACountyQuestContact* FindContact(FName Id) const;
	bool IsAwaitingIntroTaxi() const { return StartupMentorStage == EStartupMentorStage::AwaitingTaxi; }
	bool IsAwaitingMayorGreeting() const { return StartupMentorStage == EStartupMentorStage::AwaitingMayor; }
	bool HasIncomingMentorCall(const APlayerController* Player) const;
	bool AnswerMentorCall(APlayerController* Player);
	static bool IsValidStartupMentorStage(uint8 Stage);
	uint8 CaptureStartupMentorStage() const { return static_cast<uint8>(StartupMentorStage); }
	void RestoreStartupMentorStage(uint8 Stage);

	// ---- 27 Business/Service/Scenario Campaigns & Persistence -------------
	TArray<FCountyCampaignEntry> GetCampaignEntries() const;
	/** Play a chapter's authored conversation without changing campaign progression. */
	bool PlayCampaignDialogue(FName CampaignId, FName ExpectedChapterId, APlayerController* Player);
	bool TryAdvanceCampaign(FName CampaignId, FName ExpectedChapterId, int32 ChoiceIndex);
	void ExportPersistenceState(int32& OutMainStep, int32& OutUnderworldStep, FName& OutTracked,
		TMap<FName, int32>& OutSideProgress, TMap<FName, int32>& OutCampaignProgress,
		TMap<FName, int32>& OutCampaignChoices) const;
	void ImportPersistenceState(int32 InMainStep, int32 InUnderworldStep, FName InTracked,
		const TMap<FName, int32>& InSideProgress, const TMap<FName, int32>& InCampaignProgress,
		const TMap<FName, int32>& InCampaignChoices);

private:
	enum class EStartupMentorStage : uint8
	{
		Inactive, AwaitingTaxi, AwaitingMayor, IncomingCall, Accepted
	};
	bool IsStartupMentorHandoffPending() const;
	void RingMentorCall();
	void PlayAutoMaraCall();
	const TArray<FCountyCampaignChapterDef>& GetCampaignChapters() const;
	void LoadCampaignCatalog();

	UPROPERTY()
	TObjectPtr<UCountyCampaignCatalog> CampaignCatalog;
	bool bCampaignCatalogLoaded = false;

	void PlayDialogueLine(const FCountyQuestLine& Line, AActor* Source, bool bRecord,
		const TCHAR* VoiceDirectory = TEXT("QuestVoice"));
	void ContinueDialogue();
	void QueueDialogue(const TArray<FCountyQuestLine>& FollowUp, APawn& PlayerPawn);

	UPROPERTY()
	TObjectPtr<UCountyQuestCatalog> Catalog;
	TArray<FCountyQuestLine> PendingDialogue;
	TWeakObjectPtr<APawn> DialoguePawn;
	TWeakObjectPtr<UAudioComponent> DialogueAudio;
	TWeakObjectPtr<UAudioComponent> MentorRingAudio;
	FTimerHandle DialogueTimer;
	FTimerHandle MentorRingTimer;
	TArray<TWeakObjectPtr<ACountyQuestContact>> Contacts;
	TMap<FName, int32> SideProgress;
	TMap<FName, int32> CampaignProgress;
	TMap<FName, int32> CampaignChoices;
	FString Subtitle;
	TArray<FString> ConversationLog;
	FName Tracked;
	double SubtitleUntil = 0.0;
	int32 MainStep = 0;
	int32 UnderworldStep = 0;
	int32 Revision = 0;
	EStartupMentorStage StartupMentorStage = EStartupMentorStage::Inactive;
};
