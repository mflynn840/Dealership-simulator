// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CountySaveSubsystem.generated.h"

class APlayerController;
class UCountyWorldSaveGame;
class UWorld;

UENUM()
enum class ECountySaveSlot : uint8
{
	Manual1,
	Manual2,
	Manual3,
	Autosave
};

struct TP_THIRDPERSON_API FCountySaveSlotInfo
{
	ECountySaveSlot Slot = ECountySaveSlot::Manual1;
	FText DisplayName;
	bool bValid = false;
	bool bRecovered = false;
	FDateTime SavedAtUtc;
	double PlaytimeSeconds = 0.0;
	FString CharacterName;
	FString Location;
	FString Mission;
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnCountySaveFinished, ECountySaveSlot, bool);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnCountyLoadFinished, bool);

/** Owns user-facing slot I/O and carries validated checkpoints across world travel. */
UCLASS()
class TP_THIRDPERSON_API UCountySaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr double AutosaveIntervalSeconds = 15.0 * 60.0;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	TArray<FCountySaveSlotInfo> GetSlots() const;
	bool FindLatestValidSlot(ECountySaveSlot& OutSlot) const;
	bool CanSave(const APlayerController* Player) const;
	bool RequestManualSave(APlayerController* Player, ECountySaveSlot Slot);
	bool SaveOpeningAppearance(APlayerController* Player, const FString& CharacterName);
	bool NeedsOpeningAppearance(const UWorld* World) const;
	bool HasConfirmedOpeningAppearance(const UWorld* World) const;
	bool HasPendingOpeningFilm(const UWorld* World) const;
	/** Keep the opening checkpoint alive while the standalone intro loads its dedicated cinematic map. */
	bool BeginOpeningFilmTravel(const UWorld* World);
	bool HasOpeningFilmTravelPending() const { return bOpeningFilmTravelPending; }
	/** Stage the confirmed autosave before returning from the cinematic map to the playable county. */
	bool StageOpeningFilmReturn();
	bool IsOpeningFilmReturnQueued() const { return bOpeningFilmReturnQueued; }
	void ConsumeOpeningFilm(const UWorld* World);
	bool DeleteManualSave(ECountySaveSlot Slot);
	bool StageLoad(ECountySaveSlot Slot);
	void StageNewGame(bool bRequireOpeningAppearance = false);
	void CancelPendingTravel();
	void RequestAutosave(const UWorld* SourceWorld);
	bool HasStagedLoad() const { return PendingLoad != nullptr; }
	bool HasStagedNewGame() const { return bPendingNewGame; }
	bool IsSaving() const { return bSaving; }
	bool IsManagedWorld(const UWorld* World) const;
	const FText& GetLastError() const { return LastError; }

	FOnCountySaveFinished OnSaveFinished;
	FOnCountyLoadFinished OnLoadFinished;

private:
	bool Tick(float DeltaSeconds);
	bool CanCaptureCheckpoint(const APlayerController* Player, bool bOpeningAppearance = false) const;
	bool BeginSave(APlayerController* Player, ECountySaveSlot Slot, bool bConfirmOpeningAppearance = false);
	bool ApplyPendingLoad(APlayerController& Player, UCountyWorldSaveGame& Save);
	bool CanManageSlots() const;

	UPROPERTY(Transient)
	TObjectPtr<UCountyWorldSaveGame> PendingLoad;

	TWeakObjectPtr<UWorld> TravelOrigin;
	TWeakObjectPtr<UWorld> ActiveWorld;
	FTSTicker::FDelegateHandle TickHandle;
	FText LastError;
	double PlaytimeSeconds = 0.0;
	double ActiveSecondsSinceAutosave = 0.0;
	double RetryAutosaveAt = 0.0;
	bool bPendingNewGame = false;
	bool bPendingOpeningAppearance = false;
	bool bAwaitingOpeningAppearance = false;
	bool bConfirmedOpeningAppearance = false;
	bool bOpeningFilmPending = false;
	bool bOpeningFilmTravelPending = false;
	bool bOpeningFilmReturnQueued = false;
	bool bRestoreFailed = false;
	bool bAutosaveRequested = false;
	bool bSaving = false;
};
