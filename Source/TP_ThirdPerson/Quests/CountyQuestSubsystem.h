#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Quests/CountyQuestCatalog.h"
#include "CountyQuestSubsystem.generated.h"

class ACountyQuestContact;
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

private:
	void PlayDialogueLine(const FCountyQuestLine& Line, AActor* Source, bool bRecord);
	void ContinueDialogue();
	void QueueDialogue(const TArray<FCountyQuestLine>& FollowUp, APawn& PlayerPawn);

	UPROPERTY()
	TObjectPtr<UCountyQuestCatalog> Catalog;
	TArray<FCountyQuestLine> PendingDialogue;
	TWeakObjectPtr<APawn> DialoguePawn;
	TWeakObjectPtr<UAudioComponent> DialogueAudio;
	FTimerHandle DialogueTimer;
	ACountyQuestContact* FindContact(FName Id) const;
	TArray<TWeakObjectPtr<ACountyQuestContact>> Contacts;
	TMap<FName, int32> SideProgress;
	FString Subtitle;
	TArray<FString> ConversationLog;
	FName Tracked;
	double SubtitleUntil = 0.0;
	int32 MainStep = 0;
	int32 UnderworldStep = 0;
	int32 Revision = 0;
};
