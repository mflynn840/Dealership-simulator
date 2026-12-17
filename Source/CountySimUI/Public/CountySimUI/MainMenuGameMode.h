// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MainMenuGameMode.generated.h"

class UMainMenuWidget;
class APlayerController;

/**
 * Game mode for the main menu.
 * Handles cinematic camera, menu widget, and game startup flow.
 */
UCLASS()
class COUNTYSIMUI_API AMainMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMainMenuGameMode();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Main menu widget class to spawn */
	UPROPERTY(EditDefaultsOnly, Category = "Main Menu", meta = (AllowedClasses = "/Script/CountySimUI.MainMenuWidget"))
	TSubclassOf<UUserWidget> MainMenuWidgetClass;

	/** Cinematic camera actor for the county background view */
	UPROPERTY(EditDefaultsOnly, Category = "Main Menu")
	TSubclassOf<AActor> CinematicCameraActorClass;

	/** Map to load for new game */
	UPROPERTY(EditDefaultsOnly, Category = "Main Menu")
	FString NewGameMapName = TEXT("/Game/County/Maps/Lvl_CountyDrivingSandbox");

	/** Save game slot prefix */
	UPROPERTY(EditDefaultsOnly, Category = "Main Menu")
	FString SaveSlotPrefix = TEXT("SaveSlot_");

protected:
	/** Spawned main menu widget */
	UPROPERTY(Transient)
	TObjectPtr<UMainMenuWidget> MainMenuWidget;

	/** Spawned cinematic camera */
	UPROPERTY(Transient)
	TObjectPtr<AActor> CinematicCamera;

	/** Handle new game request */
	UFUNCTION()
	void HandleStartNewGame();

	/** Handle continue game request */
	UFUNCTION()
	void HandleContinueGame();

	/** Handle load game request */
	UFUNCTION()
	void HandleLoadGame(const FString& SaveSlotName);

	/** Handle host multiplayer request */
	UFUNCTION()
	void HandleHostGame(const FString& ServerAddress);

	/** Handle join multiplayer request */
	UFUNCTION()
	void HandleJoinGame(const FString& ServerAddress);

	/** Handle quit game request */
	UFUNCTION()
	void HandleQuitGame();

	/** Setup cinematic camera for background */
	void SetupCinematicCamera();

	/** Get the most recent save slot */
	FString GetMostRecentSaveSlot() const;

	/** Check if a save slot exists */
	bool DoesSaveSlotExist(const FString& SlotName) const;
};