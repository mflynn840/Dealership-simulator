// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountySaveSubsystem.h"

#include "Async/Async.h"
#include "Combat/CountyCombatSubsystem.h"
#include "Combat/CountyEquipmentComponent.h"
#include "Combat/CountyFirearm.h"
#include "Combat/CountyHealthComponent.h"
#include "Combat/CountyRadioBroadcastSubsystem.h"
#include "Construction/CountyCheckpointFiles.h"
#include "Construction/CountyConstructionSubsystem.h"
#include "Construction/CountyWorldSaveGame.h"
#include "NPC/CountyPopulationSubsystem.h"
#include "Containers/Ticker.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"
#include "Quests/CountyQuestSubsystem.h"
#include "TP_ThirdPersonCharacter.h"
#include "UObject/Package.h"

#define LOCTEXT_NAMESPACE "CountyCheckpoints"

DEFINE_LOG_CATEGORY_STATIC(LogCountyCheckpoints, Log, All);

namespace
{
	struct FSlotDefinition
	{
		ECountySaveSlot Slot;
		const TCHAR* FileName;
		FText Label;
	};

	const TArray<FSlotDefinition>& SlotDefinitions()
	{
		static const TArray<FSlotDefinition> Slots = {
			{ECountySaveSlot::Manual1, TEXT("Manual1.checkpoint"), LOCTEXT("Manual1", "Manual Save 1")},
			{ECountySaveSlot::Manual2, TEXT("Manual2.checkpoint"), LOCTEXT("Manual2", "Manual Save 2")},
			{ECountySaveSlot::Manual3, TEXT("Manual3.checkpoint"), LOCTEXT("Manual3", "Manual Save 3")},
			{ECountySaveSlot::Autosave, TEXT("Autosave.checkpoint"), LOCTEXT("Autosave", "Autosave")}
		};
		return Slots;
	}

	const FSlotDefinition* FindSlot(ECountySaveSlot Slot)
	{
		return SlotDefinitions().FindByPredicate([Slot](const FSlotDefinition& Entry) { return Entry.Slot == Slot; });
	}

	bool IsPIE(const UWorld* World)
	{
		return World && World->WorldType == EWorldType::PIE;
	}

	FString GetSlotPath(const FSlotDefinition& Slot, const UWorld* World)
	{
		const FString Directory = IsPIE(World)
			? FString::Printf(TEXT("CountyCheckpoints/PIE/%d"), World->GetOutermost()->GetPIEInstanceID())
			: FString(TEXT("CountyCheckpoints"));
		return FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("SaveGames"), Directory, Slot.FileName));
	}

	UCountyWorldSaveGame* ReadSlot(const FSlotDefinition& Slot, const UWorld* World, bool& bRecovered)
	{
		TArray<uint8> Payload;
		const FString Path = GetSlotPath(Slot, World);
		const auto ReadResult = CountyCheckpointFiles::Read(Path, Payload);
		bRecovered = ReadResult == CountyCheckpointFiles::EReadResult::Backup;
		if (ReadResult != CountyCheckpointFiles::EReadResult::MissingOrCorrupt)
		{
			UCountyWorldSaveGame* Save = Cast<UCountyWorldSaveGame>(UGameplayStatics::LoadGameFromMemory(Payload));
			if (Save && Save->MigrateToCurrentVersion())
			{
				return Save;
			}
			if (ReadResult == CountyCheckpointFiles::EReadResult::Primary && CountyCheckpointFiles::ReadRecovery(Path, Payload))
			{
				Save = Cast<UCountyWorldSaveGame>(UGameplayStatics::LoadGameFromMemory(Payload));
				if (Save && Save->MigrateToCurrentVersion())
				{
					bRecovered = true;
					return Save;
				}
			}
		}

		// The old world-only checkpoint is exposed through Manual Save 1 until replaced.
		if (Slot.Slot == ECountySaveSlot::Manual1 && !IsPIE(World)
			&& UGameplayStatics::DoesSaveGameExist(UCountyWorldSaveGame::DefaultSlotName, UCountyWorldSaveGame::DefaultUserIndex))
		{
			UCountyWorldSaveGame* Legacy = Cast<UCountyWorldSaveGame>(UGameplayStatics::LoadGameFromSlot(
				UCountyWorldSaveGame::DefaultSlotName, UCountyWorldSaveGame::DefaultUserIndex));
			if (Legacy && Legacy->MigrateToCurrentVersion())
			{
				bRecovered = false;
				return Legacy;
			}
		}
		return nullptr;
	}

	bool IsCountyPlayWorld(const UWorld* World)
	{
		return World && World->IsGameWorld() && World->GetNetMode() != NM_Client
			&& !World->bIsTearingDown && !World->URL.HasOption(TEXT("CountyTitle"))
			&& World->GetMapName().EndsWith(TEXT("Lvl_CountyDrivingSandbox"));
	}

	bool HasLivingPawn(const APlayerController* Player)
	{
		if (!IsValid(Player) || !Player->IsLocalController() || !Player->HasAuthority() || !IsValid(Player->GetPawn()))
		{
			return false;
		}
		const UCountyHealthComponent* Health = Player->GetPawn()->FindComponentByClass<UCountyHealthComponent>();
		return !Health || !Health->IsDead();
	}

	FString GetCurrentMission(const UCountyQuestSubsystem& Quests)
	{
		const TArray<FCountyQuestEntry> Journal = Quests.GetJournal();
		const FName Tracked = Quests.GetTracked();
		const FCountyQuestEntry* Entry = Journal.FindByPredicate([Tracked](const FCountyQuestEntry& Candidate)
		{
			return Candidate.Id == Tracked && !Candidate.bComplete;
		});
		if (!Entry)
		{
			Entry = Journal.FindByPredicate([](const FCountyQuestEntry& Candidate)
			{
				return Candidate.bDiscovered && !Candidate.bComplete && Candidate.Category == ECountyQuestJournalCategory::MainStory;
			});
		}
		return Entry ? Entry->Title : FString();
	}

	FString NormalizeResidentName(const FString& Input)
	{
		FString Name = Input;
		Name.ReplaceInline(TEXT("\r"), TEXT(" "));
		Name.ReplaceInline(TEXT("\n"), TEXT(" "));
		Name.ReplaceInline(TEXT("\t"), TEXT(" "));
		Name.TrimStartAndEndInline();
		return Name.Left(32);
	}
}

void UCountySaveSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UCountySaveSubsystem::Tick));
}

void UCountySaveSubsystem::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
	CancelPendingTravel();
	Super::Deinitialize();
}

TArray<FCountySaveSlotInfo> UCountySaveSubsystem::GetSlots() const
{
	TArray<FCountySaveSlotInfo> Result;
	Result.Reserve(SlotDefinitions().Num());
	for (const FSlotDefinition& Slot : SlotDefinitions())
	{
		FCountySaveSlotInfo& Info = Result.AddDefaulted_GetRef();
		Info.Slot = Slot.Slot;
		Info.DisplayName = Slot.Label;
		if (CanManageSlots())
		{
			if (const UCountyWorldSaveGame* Save = ReadSlot(Slot, GetWorld(), Info.bRecovered))
			{
				Info.bValid = true;
				Info.SavedAtUtc = Save->SavedAtUtc;
				Info.PlaytimeSeconds = Save->PlaytimeSeconds;
				Info.CharacterName = Save->CharacterName;
				Info.Location = Save->Location;
				Info.Mission = Save->Mission;
			}
		}
	}
	return Result;
}

bool UCountySaveSubsystem::FindLatestValidSlot(ECountySaveSlot& OutSlot) const
{
	bool bFound = false;
	FDateTime Latest = FDateTime::MinValue();
	for (const FCountySaveSlotInfo& Info : GetSlots())
	{
		if (Info.bValid && (!bFound || Info.SavedAtUtc > Latest))
		{
			bFound = true;
			Latest = Info.SavedAtUtc;
			OutSlot = Info.Slot;
		}
	}
	return bFound;
}

bool UCountySaveSubsystem::CanManageSlots() const
{
	const UWorld* World = GetWorld();
	return World && World->GetNetMode() != NM_Client && World->GetNetMode() != NM_DedicatedServer;
}

bool UCountySaveSubsystem::IsManagedWorld(const UWorld* World) const
{
	return IsCountyPlayWorld(World) && ((ActiveWorld.Get() == World)
		|| ((bPendingNewGame || PendingLoad) && TravelOrigin.Get() != World));
}

bool UCountySaveSubsystem::CanSave(const APlayerController* Player) const
{
	const UWorld* World = GetWorld();
	return !NeedsOpeningAppearance(World) && !HasPendingOpeningFilm(World) && CanCaptureCheckpoint(Player);
}

bool UCountySaveSubsystem::NeedsOpeningAppearance(const UWorld* World) const
{
	return IsManagedWorld(World) && World->GetNetMode() == NM_Standalone
		&& ((ActiveWorld.Get() == World && bAwaitingOpeningAppearance)
			|| (bPendingOpeningAppearance && TravelOrigin.Get() != World));
}

bool UCountySaveSubsystem::HasConfirmedOpeningAppearance(const UWorld* World) const
{
	return World && ActiveWorld.Get() == World && bConfirmedOpeningAppearance;
}

bool UCountySaveSubsystem::HasPendingOpeningFilm(const UWorld* World) const
{
	return HasConfirmedOpeningAppearance(World) && World->GetNetMode() == NM_Standalone && bOpeningFilmPending;
}

bool UCountySaveSubsystem::BeginOpeningFilmTravel(const UWorld* World)
{
	if (!HasPendingOpeningFilm(World) || !IsCountyPlayWorld(World) || bOpeningFilmTravelPending)
	{
		return false;
	}

	bOpeningFilmTravelPending = true;
	bOpeningFilmReturnQueued = false;
	return true;
}

bool UCountySaveSubsystem::StageOpeningFilmReturn()
{
	if (!bOpeningFilmTravelPending || !bOpeningFilmPending || !bConfirmedOpeningAppearance)
	{
		return false;
	}

	// Queue the handoff even if the save file was removed or became unreadable while
	// the movie played. The live GameInstance state still knows this is the same
	// one-time opening, so the player can return to the county instead of looping.
	bOpeningFilmReturnQueued = true;
	if (!StageLoad(ECountySaveSlot::Autosave))
	{
		UE_LOG(LogCountyCheckpoints, Error,
			TEXT("Opening film return could not stage the Autosave checkpoint: %s"), *LastError.ToString());
		return false;
	}
	return true;
}

void UCountySaveSubsystem::ConsumeOpeningFilm(const UWorld* World)
{
	if (HasPendingOpeningFilm(World))
	{
		bOpeningFilmPending = false;
		bOpeningFilmTravelPending = false;
		bOpeningFilmReturnQueued = false;
		RequestAutosave(World);
	}
}

bool UCountySaveSubsystem::CanCaptureCheckpoint(const APlayerController* Player, bool bOpeningAppearance) const
{
	const UWorld* World = GetWorld();
	if (!IsCountyPlayWorld(World) || !World->HasBegunPlay() || PendingLoad || (bPendingNewGame && !bOpeningAppearance)
		|| bSaving || bRestoreFailed
		|| !HasLivingPawn(Player) || Player->GetWorld() != World)
	{
		return false;
	}
	const ATP_ThirdPersonCharacter* Character = Cast<ATP_ThirdPersonCharacter>(Player->GetPawn());
	const UCountyEquipmentComponent* Equipment = Player->FindComponentByClass<UCountyEquipmentComponent>();
	if (!Character || !Character->HasActorBegunPlay() || !Character->GetHealthComponent()
		|| !Character->GetAppearanceComponent() || !Equipment || Equipment->GetSprintState() == ECountySprintState::Holstering)
	{
		return false;
	}
	if (const ACountyFirearm* Weapon = Equipment->GetCurrentWeapon();
		Weapon && Weapon->GetFirearmState() == ECountyFirearmState::Reloading)
	{
		return false;
	}
	const UCountyConstructionSubsystem* Construction = World->GetSubsystem<UCountyConstructionSubsystem>();
	const UCountyRadioBroadcastSubsystem* Radio = World->GetSubsystem<UCountyRadioBroadcastSubsystem>();
	return Construction && Construction->IsWorldPopulated() && !Construction->IsBuildModeActive()
		&& (bOpeningAppearance || !Radio || (!Radio->IsCinematicIntroActive() && !Radio->IsArrivalHandoffActive()));
}

bool UCountySaveSubsystem::RequestManualSave(APlayerController* Player, ECountySaveSlot Slot)
{
	if (Slot == ECountySaveSlot::Autosave || !CanSave(Player))
	{
		LastError = LOCTEXT("ManualUnavailable", "Saving is unavailable here. Try again while safely on foot.");
		return false;
	}
	return BeginSave(Player, Slot);
}

bool UCountySaveSubsystem::SaveOpeningAppearance(APlayerController* Player, const FString& CharacterName)
{
	if (!NeedsOpeningAppearance(GetWorld()))
	{
		LastError = LOCTEXT("OpeningUnavailable", "Appearance confirmation is unavailable in this session.");
		UE_LOG(LogCountyCheckpoints, Warning, TEXT("Rejected opening appearance confirmation outside a staged solo opening"));
		return false;
	}

	const FString NormalizedName = NormalizeResidentName(CharacterName);
	if (NormalizedName.IsEmpty())
	{
		LastError = LOCTEXT("OpeningNameRequired", "Enter your name before creating the save.");
		return false;
	}
	APlayerState* PlayerState = Player ? Player->GetPlayerState<APlayerState>() : nullptr;
	if (!PlayerState)
	{
		LastError = LOCTEXT("OpeningNameUnavailable", "Your player profile is not ready yet. Try again in a moment.");
		return false;
	}
	PlayerState->SetPlayerName(NormalizedName);
	return BeginSave(Player, ECountySaveSlot::Autosave, true);
}

bool UCountySaveSubsystem::DeleteManualSave(ECountySaveSlot Slot)
{
	const FSlotDefinition* Definition = FindSlot(Slot);
	if (!Definition || Slot == ECountySaveSlot::Autosave || !CanManageSlots() || bSaving || PendingLoad || bPendingNewGame)
	{
		LastError = LOCTEXT("DeleteUnavailable", "This save cannot be deleted right now.");
		return false;
	}
	// Remove the legacy alias before deleting the replacement so it cannot reappear.
	if (Slot == ECountySaveSlot::Manual1 && !IsPIE(GetWorld())
		&& UGameplayStatics::DoesSaveGameExist(UCountyWorldSaveGame::DefaultSlotName, UCountyWorldSaveGame::DefaultUserIndex)
		&& !UGameplayStatics::DeleteGameInSlot(UCountyWorldSaveGame::DefaultSlotName, UCountyWorldSaveGame::DefaultUserIndex))
	{
		LastError = LOCTEXT("LegacyDeleteFailed", "The previous world save could not be deleted.");
		return false;
	}
	if (!CountyCheckpointFiles::Delete(GetSlotPath(*Definition, GetWorld())))
	{
		LastError = LOCTEXT("DeleteFailed", "The save file could not be deleted.");
		return false;
	}
	LastError = FText::GetEmpty();
	return true;
}

bool UCountySaveSubsystem::StageLoad(ECountySaveSlot Slot)
{
	const FSlotDefinition* Definition = FindSlot(Slot);
	// A connected host can load at session startup. It cannot rewind an active LAN world.
	if (!Definition || !CanManageSlots() || bSaving || (GetWorld()->GetNetMode() == NM_ListenServer && IsCountyPlayWorld(GetWorld())))
	{
		LastError = LOCTEXT("LoadUnavailable", "Loading is unavailable in the current session.");
		return false;
	}
	bool bRecovered = false;
	UCountyWorldSaveGame* Save = ReadSlot(*Definition, GetWorld(), bRecovered);
	if (!Save)
	{
		LastError = LOCTEXT("InvalidSave", "This slot has no readable save.");
		UE_LOG(LogCountyCheckpoints, Warning, TEXT("No compatible checkpoint in %s"), Definition->FileName);
		return false;
	}
	PendingLoad = Save;
	bPendingNewGame = false;
	bPendingOpeningAppearance = false;
	TravelOrigin = GetWorld();
	LastError = FText::GetEmpty();
	UE_LOG(LogCountyCheckpoints, Log, TEXT("Staged %s for fresh county travel (backup %d)"), Definition->FileName, bRecovered);
	return true;
}

void UCountySaveSubsystem::StageNewGame(bool bRequireOpeningAppearance)
{
	if (CanManageSlots())
	{
		PendingLoad = nullptr;
		bPendingNewGame = true;
		bPendingOpeningAppearance = bRequireOpeningAppearance;
		TravelOrigin = GetWorld();
		LastError = FText::GetEmpty();
	}
}

void UCountySaveSubsystem::CancelPendingTravel()
{
	PendingLoad = nullptr;
	bPendingNewGame = false;
	bPendingOpeningAppearance = false;
	TravelOrigin.Reset();
}

void UCountySaveSubsystem::RequestAutosave(const UWorld* SourceWorld)
{
	if (IsManagedWorld(SourceWorld))
	{
		bAutosaveRequested = true;
	}
}

bool UCountySaveSubsystem::BeginSave(APlayerController* Player, ECountySaveSlot Slot, bool bConfirmOpeningAppearance)
{
	const FSlotDefinition* Definition = FindSlot(Slot);
	if (!Definition || !CanCaptureCheckpoint(Player, bConfirmOpeningAppearance))
	{
		LastError = LOCTEXT("SnapshotUnavailable", "The county is not ready to save.");
		if (bConfirmOpeningAppearance)
		{
			const UWorld* World = GetWorld();
			const UCountyConstructionSubsystem* Construction = World ? World->GetSubsystem<UCountyConstructionSubsystem>() : nullptr;
			const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
			const ATP_ThirdPersonCharacter* Character = Cast<ATP_ThirdPersonCharacter>(Pawn);
			const UCountyEquipmentComponent* Equipment = Player ? Player->FindComponentByClass<UCountyEquipmentComponent>() : nullptr;
			UE_LOG(LogCountyCheckpoints, Warning, TEXT("Opening snapshot rejected. World ready %d, construction ready %d, build mode %d, living local authority pawn %d, player pawn %s, equipment %d, save/load active %d, previous restore failed %d"),
				World && World->HasBegunPlay(), Construction && Construction->IsWorldPopulated(),
				Construction && Construction->IsBuildModeActive(), HasLivingPawn(Player), *GetNameSafe(Character), Equipment != nullptr,
				bSaving || PendingLoad != nullptr, bRestoreFailed);
		}
		return false;
	}

	UWorld* World = GetWorld();
	UCountyWorldSaveGame* Save = NewObject<UCountyWorldSaveGame>();
	if (!World->GetSubsystem<UCountyConstructionSubsystem>()->CaptureCountyWorld(*Save))
	{
		LastError = LOCTEXT("SnapshotFailed", "The county state could not be captured.");
		UE_LOG(LogCountyCheckpoints, Warning, TEXT("County world snapshot capture failed"));
		return false;
	}
	Save->SchemaVersion = UCountyWorldSaveGame::CurrentSchemaVersion;
	Save->SavedAtUtc = FDateTime::UtcNow();
	Save->PlaytimeSeconds = PlaytimeSeconds;
	const APlayerState* PlayerState = Player->GetPlayerState<APlayerState>();
	Save->CharacterName = PlayerState ? PlayerState->GetPlayerName() : FString();
	if (Save->CharacterName.IsEmpty())
	{
		Save->CharacterName = LOCTEXT("Resident", "County Resident").ToString();
	}
	Save->Location = LOCTEXT("CountyLocation", "Enterprise County").ToString();
	if (const UCountyQuestSubsystem* Quests = World->GetSubsystem<UCountyQuestSubsystem>())
	{
		Save->Mission = GetCurrentMission(*Quests);
	}

	const ATP_ThirdPersonCharacter& Character = *CastChecked<ATP_ThirdPersonCharacter>(Player->GetPawn());
	Save->bHasPlayerSnapshot = true;
	Save->PlayerPosition = Character.GetActorLocation();
	Save->PlayerRotation = Character.GetActorRotation();
	Save->ControlRotation = Player->GetControlRotation();
	Save->PlayerHealth = Character.GetHealthComponent()->GetCurrentHealth();
	Save->Appearance = Character.GetAppearanceComponent()->GetSavedAppearance();
	Save->bOpeningAppearanceConfirmed = bConfirmOpeningAppearance || bConfirmedOpeningAppearance;
	Save->bOpeningFilmPending = bConfirmOpeningAppearance || bOpeningFilmPending;
	Player->FindComponentByClass<UCountyEquipmentComponent>()->CaptureSaveState(Save->Equipment);
	if (const UCountyRadioBroadcastSubsystem* Radio = World->GetSubsystem<UCountyRadioBroadcastSubsystem>(); Radio && !bConfirmOpeningAppearance)
	{
		Radio->CaptureCheckpointState(Save->bIntroCompleted, Save->bIntroSkipped, Save->bResidentRegistered);
	}

	if (const UCountyCombatSubsystem* Combat = World->GetSubsystem<UCountyCombatSubsystem>())
	{
		Combat->CaptureDeceasedNpcIds(Save->DeceasedNpcIds);
	}
	if (const UCountyPopulationSubsystem* Population = World->GetSubsystem<UCountyPopulationSubsystem>())
	{
		Population->CaptureCheckpoint(Save->PopulationCheckpoint);
	}

	TArray<uint8> Bytes;
	if (!Save->IsCompatible() || !UGameplayStatics::SaveGameToMemory(Save, Bytes))
	{
		LastError = LOCTEXT("SerializationFailed", "The county state could not be serialized.");
		UE_LOG(LogCountyCheckpoints, Warning, TEXT("Checkpoint validation or serialization failed. Ledger bytes %d, business bytes %d, population bytes %d, weapons %d, appearance version %d"),
			Save->BankLedger.Num(), Save->BusinessCheckpoint.Num(), Save->PopulationCheckpoint.Num(),
			Save->Equipment.Weapons.Num(), Save->Appearance.Version);
		return false;
	}

	bSaving = true;
	LastError = FText::GetEmpty();
	const FString Path = GetSlotPath(*Definition, World);
	const TWeakObjectPtr<UCountySaveSubsystem> WeakThis(this);
	const TWeakObjectPtr<UWorld> SaveWorld(World);
	Async(EAsyncExecution::ThreadPool, [WeakThis, SaveWorld, Slot, Path, bConfirmOpeningAppearance, Bytes = MoveTemp(Bytes)]()
	{
		const bool bSuccess = CountyCheckpointFiles::Write(Path, Bytes);
		AsyncTask(ENamedThreads::GameThread, [WeakThis, SaveWorld, Slot, Path, bConfirmOpeningAppearance, bSuccess]()
		{
			if (UCountySaveSubsystem* Self = WeakThis.Get())
			{
				Self->bSaving = false;
				if (!bSuccess)
				{
					Self->LastError = LOCTEXT("WriteFailed", "The checkpoint could not be written. The previous save is still available if one exists.");
					UE_LOG(LogCountyCheckpoints, Error, TEXT("Failed writing checkpoint %s"), *Path);
					if (Slot == ECountySaveSlot::Autosave && !bConfirmOpeningAppearance && Self->ActiveWorld == SaveWorld)
					{
						Self->bAutosaveRequested = true;
						Self->RetryAutosaveAt = FPlatformTime::Seconds() + 10.0;
					}
				}
				else
				{
					if (bConfirmOpeningAppearance && Self->ActiveWorld == SaveWorld)
					{
						Self->CancelPendingTravel();
						Self->bAwaitingOpeningAppearance = false;
						Self->bConfirmedOpeningAppearance = true;
						Self->bOpeningFilmPending = true;
						Self->bAutosaveRequested = false;
						Self->ActiveSecondsSinceAutosave = 0.0;
					}
					UE_LOG(LogCountyCheckpoints, Log, TEXT("Wrote checkpoint %s"), *Path);
				}
				Self->OnSaveFinished.Broadcast(Slot, bSuccess);
			}
		});
	});
	return true;
}

bool UCountySaveSubsystem::ApplyPendingLoad(APlayerController& Player, UCountyWorldSaveGame& Save)
{
	ATP_ThirdPersonCharacter* Character = Cast<ATP_ThirdPersonCharacter>(Player.GetPawn());
	UCountyConstructionSubsystem* Construction = GetWorld()->GetSubsystem<UCountyConstructionSubsystem>();
	UCountyEquipmentComponent* Equipment = Player.FindComponentByClass<UCountyEquipmentComponent>();
	if (!Character || !Construction || !Character->GetAppearanceComponent() || !Character->GetHealthComponent() || !Equipment)
	{
		return false;
	}
	if (Save.bHasPlayerSnapshot)
	{
		if (!Character->GetAppearanceComponent()->RestoreSavedAppearance(Save.Appearance)
			|| !Character->GetHealthComponent()->RestoreSavedHealth(Save.PlayerHealth)
			|| !Equipment->RestoreSaveState(Save.Equipment)
			|| !Character->SetActorLocationAndRotation(Save.PlayerPosition, Save.PlayerRotation, false, nullptr, ETeleportType::TeleportPhysics))
		{
			return false;
		}
		Player.SetControlRotation(Save.ControlRotation);
		Character->ForceNetUpdate();
		if (UCountyRadioBroadcastSubsystem* Radio = GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>())
		{
			Radio->RestoreCheckpointState(Save.bIntroCompleted, Save.bIntroSkipped, Save.bResidentRegistered);
		}
	}
	if (!Construction->RestoreCountyWorld(Save))
	{
		return false;
	}
	if (UCountyCombatSubsystem* Combat = GetWorld()->GetSubsystem<UCountyCombatSubsystem>())
	{
		Combat->RestoreDeceasedNpcIds(Save.DeceasedNpcIds);
	}
	if (!Save.PopulationCheckpoint.IsEmpty())
	{
		UCountyPopulationSubsystem* Population = GetWorld()->GetSubsystem<UCountyPopulationSubsystem>();
		if (!Population || !Population->RestoreCheckpoint(Save.PopulationCheckpoint))
		{
			return false;
		}
	}
	if (APlayerState* PlayerState = Player.GetPlayerState<APlayerState>())
	{
		const FString RestoredName = NormalizeResidentName(Save.CharacterName);
		PlayerState->SetPlayerName(RestoredName.IsEmpty()
			? LOCTEXT("RestoredResident", "County Resident").ToString()
			: RestoredName);
		PlayerState->ForceNetUpdate();
	}
	PlaytimeSeconds = Save.PlaytimeSeconds;
	bConfirmedOpeningAppearance = Save.bOpeningAppearanceConfirmed;
	bOpeningFilmPending = Save.bOpeningFilmPending;
	return true;
}

bool UCountySaveSubsystem::Tick(float DeltaSeconds)
{
	UWorld* World = GetWorld();
	if (!IsCountyPlayWorld(World) || !World->HasBegunPlay() || TravelOrigin.Get() == World)
	{
		return true;
	}

	if (ActiveWorld.Get() != World)
	{
		const bool bReturningFromOpeningFilm = bOpeningFilmReturnQueued;
		ActiveWorld = World;
		PlaytimeSeconds = 0.0;
		ActiveSecondsSinceAutosave = 0.0;
		RetryAutosaveAt = 0.0;
		bAutosaveRequested = false;
		bRestoreFailed = false;
		bAwaitingOpeningAppearance = bPendingOpeningAppearance && World->GetNetMode() == NM_Standalone;
		if (!bReturningFromOpeningFilm)
		{
			bConfirmedOpeningAppearance = false;
			bOpeningFilmPending = false;
			bOpeningFilmTravelPending = false;
		}
	}
	APlayerController* Player = GetGameInstance()->GetFirstLocalPlayerController(World);
	if (!HasLivingPawn(Player) || World->IsPaused())
	{
		return true;
	}

	if (PendingLoad || bPendingNewGame)
	{
		const ATP_ThirdPersonCharacter* Character = Cast<ATP_ThirdPersonCharacter>(Player->GetPawn());
		const UCountyConstructionSubsystem* Construction = World->GetSubsystem<UCountyConstructionSubsystem>();
		if (!Character || !Character->HasActorBegunPlay() || !Construction || !Construction->IsWorldPopulated())
		{
			return true;
		}
		const bool bLoading = PendingLoad != nullptr;
		const bool bSuccess = !bLoading || ApplyPendingLoad(*Player, *PendingLoad);
		bAutosaveRequested = bSuccess && bPendingNewGame && !bAwaitingOpeningAppearance;
		CancelPendingTravel();
		if (bLoading)
		{
			if (!bSuccess)
			{
				bRestoreFailed = true;
				LastError = LOCTEXT("RestoreFailed", "The checkpoint could not be restored in this world.");
				UE_LOG(LogCountyCheckpoints, Error, TEXT("Checkpoint data did not restore in %s"), *World->GetName());
			}
			OnLoadFinished.Broadcast(bSuccess);
			return true;
		}
	}

	PlaytimeSeconds += FMath::Max(0.0f, DeltaSeconds);
	ActiveSecondsSinceAutosave += FMath::Max(0.0f, DeltaSeconds);
	bAutosaveRequested |= ActiveSecondsSinceAutosave >= AutosaveIntervalSeconds;
	if (bAutosaveRequested && CanSave(Player) && FPlatformTime::Seconds() >= RetryAutosaveAt)
	{
		if (BeginSave(Player, ECountySaveSlot::Autosave))
		{
			bAutosaveRequested = false;
			ActiveSecondsSinceAutosave = 0.0;
		}
		else
		{
			RetryAutosaveAt = FPlatformTime::Seconds() + 10.0;
		}
	}
	return true;
}

#undef LOCTEXT_NAMESPACE
