// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "CountySimUI/MainMenuGameMode.h"
#include "CountySimUI/MainMenuWidget.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Kismet/KismetSystemLibrary.h"

AMainMenuGameMode::AMainMenuGameMode()
{
	// No pawn needed for main menu
	DefaultPawnClass = nullptr;
	PlayerControllerClass = APlayerController::StaticClass();
}

void AMainMenuGameMode::BeginPlay()
{
	Super::BeginPlay();

	// Setup cinematic camera
	SetupCinematicCamera();

	// Create and show main menu widget
	if (MainMenuWidgetClass)
	{
		APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
		if (PC)
		{
			MainMenuWidget = Cast<UMainMenuWidget>(CreateWidget(PC, MainMenuWidgetClass));
			if (MainMenuWidget)
			{
				MainMenuWidget->AddToViewport(0);
				
				// Bind delegates
				MainMenuWidget->OnStartNewGame.AddDynamic(this, &AMainMenuGameMode::HandleStartNewGame);
				MainMenuWidget->OnContinueGame.AddDynamic(this, &AMainMenuGameMode::HandleContinueGame);
				MainMenuWidget->OnLoadGame.AddDynamic(this, &AMainMenuGameMode::HandleLoadGame);
				MainMenuWidget->OnHostGame.AddDynamic(this, &AMainMenuGameMode::HandleHostGame);
				MainMenuWidget->OnJoinGame.AddDynamic(this, &AMainMenuGameMode::HandleJoinGame);
				MainMenuWidget->OnQuitGame.AddDynamic(this, &AMainMenuGameMode::HandleQuitGame);

				// Enable mouse cursor for menu navigation
				PC->SetShowMouseCursor(true);
				PC->SetInputMode(FInputModeUIOnly());
			}
		}
	}
}

void AMainMenuGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (MainMenuWidget)
	{
		MainMenuWidget->RemoveFromParent();
		MainMenuWidget = nullptr;
	}

	if (CinematicCamera)
	{
		CinematicCamera->Destroy();
		CinematicCamera = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

void AMainMenuGameMode::SetupCinematicCamera()
{
	if (CinematicCameraActorClass && GetWorld())
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		CinematicCamera = GetWorld()->SpawnActor<AActor>(CinematicCameraActorClass, FTransform::Identity, SpawnParams);
		
		if (CinematicCamera)
		{
			// Set as view target for all players
			for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
			{
				APlayerController* PC = It->Get();
				if (PC)
				{
					PC->SetViewTargetWithBlend(CinematicCamera, 0.0f);
				}
			}
		}
	}
}

void AMainMenuGameMode::HandleStartNewGame()
{
	if (MainMenuWidget)
	{
		MainMenuWidget->RemoveFromParent();
		MainMenuWidget = nullptr;
	}

	// Create a new save slot
	FString NewSlotName = SaveSlotPrefix + FString::FromInt(FMath::RandRange(1000, 9999));
	
	// In a real implementation, this would create a new save game object
	// and initialize the world state
	
	// Load the game map
	if (!NewGameMapName.IsEmpty())
	{
		UGameplayStatics::OpenLevel(GetWorld(), FName(*NewGameMapName), true, TEXT("NewGame=1"));
	}
}

void AMainMenuGameMode::HandleContinueGame()
{
	FString LatestSlot = GetMostRecentSaveSlot();
	if (!LatestSlot.IsEmpty())
	{
		HandleLoadGame(LatestSlot);
	}
	else
	{
		// No saves found, start new game instead
		HandleStartNewGame();
	}
}

void AMainMenuGameMode::HandleLoadGame(const FString& SaveSlotName)
{
	if (MainMenuWidget)
	{
		MainMenuWidget->RemoveFromParent();
		MainMenuWidget = nullptr;
	}

	// Load the save game and then open the map
	// In a real implementation, this would restore the world state from the save
	if (!NewGameMapName.IsEmpty())
	{
		FString Options = FString::Printf(TEXT("LoadGame=1?SaveSlot=%s"), *SaveSlotName);
		UGameplayStatics::OpenLevel(GetWorld(), FName(*NewGameMapName), true, *Options);
	}
}

void AMainMenuGameMode::HandleHostGame(const FString& ServerAddress)
{
	if (MainMenuWidget)
	{
		MainMenuWidget->RemoveFromParent();
		MainMenuWidget = nullptr;
	}

	// Host a multiplayer game
	FString Options = FString::Printf(TEXT("Listen?Port=%s"), *ServerAddress);
	if (!NewGameMapName.IsEmpty())
	{
		UGameplayStatics::OpenLevel(GetWorld(), FName(*NewGameMapName), true, *Options);
	}
}

void AMainMenuGameMode::HandleJoinGame(const FString& ServerAddress)
{
	if (MainMenuWidget)
	{
		MainMenuWidget->RemoveFromParent();
		MainMenuWidget = nullptr;
	}

	// Join a multiplayer game
	if (!ServerAddress.IsEmpty())
	{
		APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
		if (PC)
		{
			PC->ClientTravel(ServerAddress, ETravelType::TRAVEL_Absolute);
		}
	}
}

void AMainMenuGameMode::HandleQuitGame()
{
	UKismetSystemLibrary::QuitGame(GetWorld(), nullptr, EQuitPreference::Quit, true);
}

FString AMainMenuGameMode::GetMostRecentSaveSlot() const
{
	// In a real implementation, this would query the save system
	// For now, return empty to trigger new game
	return TEXT("");
}

bool AMainMenuGameMode::DoesSaveSlotExist(const FString& SlotName) const
{
	// In a real implementation, this would check if save slot exists
	return false;
}