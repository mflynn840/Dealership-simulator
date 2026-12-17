#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CountyQuestSubsystem.generated.h"

class ACountyQuestContact;

struct FCountyQuestEntry
{
	FName Id;
	FString Title;
	FString Objective;
	bool bSide = false;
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
class UCountyQuestSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& World) override;

	TArray<FCountyQuestEntry> GetJournal() const;
	TArray<FCountyQuestMarker> GetMarkers() const;
	FString GetSubtitle() const;
	FString GetTrackedObjective() const;
	const TArray<FString>& GetConversationLog() const { return ConversationLog; }
	FName GetTracked() const { return Tracked; }
	void ToggleTracking(FName Id);
	int32 GetRevision() const { return Revision; }
	bool Talk(ACountyQuestContact& Contact, AActor* Interactor);

private:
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
