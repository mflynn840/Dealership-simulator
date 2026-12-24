// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "TP_VehicleAdvGameMode.h"
#include "TP_VehicleAdvPlayerController.h"
#include "County/CountyCargoVanPawn.h"
#include "Tutorial/TutorialGuide.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "TP_VehicleAdvPawn.h"
#include "Character/CountyCharacterAppearanceComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Lifecycle/CountyLanSessionSubsystem.h"
#include "Opening/CountyRegionalAirport.h"
#include "Opening/CountyTitleCamera.h"
#include "String/LexFromString.h"

ATP_VehicleAdvGameMode::ATP_VehicleAdvGameMode()
{
	PlayerControllerClass = ATP_VehicleAdvPlayerController::StaticClass();
	AdditionalVehiclePawnClass = ACountyCargoVanPawn::StaticClass();
	TutorialGuideClass = ATutorialGuideCharacter::StaticClass();
}

void ATP_VehicleAdvGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	bCountyTitle = GetNetMode() == NM_Standalone && UGameplayStatics::HasOption(Options, TEXT("CountyTitle"));
	bCountyLobby = UGameplayStatics::HasOption(Options, TEXT("CountyLobby"));
	TArray<FString> Indices;
	UGameplayStatics::ParseOption(Options, TEXT("CountyAppearance")).ParseIntoArray(Indices, TEXT(","), false);
	if (Indices.Num() == 8)
	{
		for (const FString& Index : Indices)
		{
			int32 Value = 0;
			if (!LexTryParseString(Value, *Index))
			{
				StartingAppearance.Reset();
				break;
			}
			StartingAppearance.Add(Value);
		}
	}
}

void ATP_VehicleAdvGameMode::ApplyStartingAppearance(UCountyCharacterAppearanceComponent* Appearance)
{
	if (Appearance && StartingAppearance.Num() == 8)
	{
		Appearance->ApplyCustomizationIndices(StartingAppearance[0], StartingAppearance[1], StartingAppearance[2],
			StartingAppearance[3], StartingAppearance[4], StartingAppearance[5], StartingAppearance[6], false, StartingAppearance[7]);
		StartingAppearance.Reset();
	}
}

void ATP_VehicleAdvGameMode::BeginPlay()
{
	Super::BeginPlay();
	if (bCountyLobby && GetNetMode() == NM_ListenServer)
	{
		if (UCountyLanSessionSubsystem* LAN = GetGameInstance()->GetSubsystem<UCountyLanSessionSubsystem>())
		{
			LAN->AdvertiseLobby();
		}
	}
}

void ATP_VehicleAdvGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
	if (bCountyTitle)
	{
		if (NewPlayer && NewPlayer->IsLocalController())
		{
			FActorSpawnParameters Params;
			Params.Owner = NewPlayer;
			if (ACountyTitleCamera* Camera = GetWorld()->SpawnActor<ACountyTitleCamera>(
				ACountyTitleCamera::StaticClass(), ACountyTitleCamera::GetScenicTransform(0.0), Params))
			{
				NewPlayer->SetViewTarget(Camera);
			}
		}
		return;
	}
	if (bCountyLobby)
	{
		if (ATP_VehicleAdvPlayerController* CountyPlayer = Cast<ATP_VehicleAdvPlayerController>(NewPlayer))
		{
			CountyPlayer->ClientSetCountyLobby(true);
		}
		return;
	}
	Super::HandleStartingNewPlayer_Implementation(NewPlayer);
}

bool ATP_VehicleAdvGameMode::StartCountyLobby(const ATP_VehicleAdvPlayerController* Requester)
{
	if (!bCountyLobby || GetNetMode() != NM_ListenServer || !Requester || !Requester->IsLocalController())
	{
		return false;
	}
	bCountyLobby = false;
	if (UCountyLanSessionSubsystem* LAN = GetGameInstance()->GetSubsystem<UCountyLanSessionSubsystem>())
	{
		LAN->MarkSessionStarted();
	}
	EnsureCountyWorldActors();
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (ATP_VehicleAdvPlayerController* CountyPlayer = Cast<ATP_VehicleAdvPlayerController>(It->Get()))
		{
			RestartPlayer(CountyPlayer);
			CountyPlayer->ClientSetCountyLobby(false);
		}
	}
	return true;
}

APawn* ATP_VehicleAdvGameMode::SpawnDefaultPawnFor_Implementation(AController* NewPlayer, AActor* StartSpot)
{
	UClass* PawnClass = GetDefaultPawnClassForController(NewPlayer);
	if (PawnClass && GetWorld())
	{
		for (TActorIterator<ATP_VehicleAdvPawn> VehicleIt(GetWorld()); VehicleIt; ++VehicleIt)
		{
			ATP_VehicleAdvPawn* ExistingVehicle = *VehicleIt;
			if (IsValid(ExistingVehicle) && ExistingVehicle->IsA(PawnClass) && !ExistingVehicle->IsPlayerControlled())
			{
				if (ExistingVehicle->GetController())
				{
					ExistingVehicle->DetachFromControllerPendingDestroy();
				}
				return ExistingVehicle;
			}
		}
	}
	return Super::SpawnDefaultPawnFor_Implementation(NewPlayer, StartSpot);
}

void ATP_VehicleAdvGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	if (!bCountyTitle && !bCountyLobby)
	{
		EnsureCountyWorldActors();
	}
}

void ATP_VehicleAdvGameMode::EnsureCountyWorldActors()
{
	if (GetWorld() && GetWorld()->GetMapName().EndsWith(TEXT("Lvl_OpeningCinematic")))
	{
		// The opening film owns its background actors and builds only its staged
		// props. Do not drop the gameplay van or tutorial guide into the crash set.
		return;
	}

	if (!GIsAutomationTesting && GetNetMode() == NM_Standalone
		&& GetWorld()->GetMapName().EndsWith(TEXT("Lvl_CountyDrivingSandbox")))
	{
		ACountyRegionalAirport::FindOrCreate(*GetWorld());
	}

	// One tutorial guide per world: Alex Morgan greets new arrivals.
	if (!bGuideSpawned && TutorialGuideClass && GetWorld())
	{
		for (TActorIterator<ATutorialGuideCharacter> GuideIt(GetWorld()); GuideIt; ++GuideIt)
		{
			if (IsValid(*GuideIt))
			{
				bGuideSpawned = true;
				break;
			}
		}
	}
	if (!bGuideSpawned && TutorialGuideClass && GetWorld())
	{
		FActorSpawnParameters GuideSpawnParameters;
		GuideSpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		if (GetWorld()->SpawnActor<ATutorialGuideCharacter>(
			TutorialGuideClass, FVector(300.0f, -400.0f, 92.0f), FRotator::ZeroRotator, GuideSpawnParameters))
		{
			bGuideSpawned = true;
		}
	}

	if (bAdditionalVehicleSpawned || !AdditionalVehiclePawnClass || !GetWorld())
	{
		return;
	}

	ATP_VehicleAdvPawn* ReferenceVehicle = nullptr;
	int32 AdditionalClassCount = 0;
	for (TActorIterator<ATP_VehicleAdvPawn> VehicleIt(GetWorld()); VehicleIt; ++VehicleIt)
	{
		ATP_VehicleAdvPawn* Candidate = *VehicleIt;
		if (!IsValid(Candidate))
		{
			continue;
		}
		if (Candidate->IsA(AdditionalVehiclePawnClass))
		{
			++AdditionalClassCount;
			if (!DefaultPawnClass || !Candidate->IsA(DefaultPawnClass) || AdditionalClassCount >= 2)
			{
				bAdditionalVehicleSpawned = true;
				return;
			}
		}
		if (!ReferenceVehicle)
		{
			ReferenceVehicle = Candidate;
		}
	}

	FTransform SpawnTransform = ReferenceVehicle ? ReferenceVehicle->GetActorTransform() : FTransform::Identity;
	if (!ReferenceVehicle)
	{
		TActorIterator<APlayerStart> PlayerStartIt(GetWorld());
		if (PlayerStartIt)
		{
			SpawnTransform = PlayerStartIt->GetActorTransform();
		}
	}
	SpawnTransform.AddToTranslation(SpawnTransform.GetRotation().RotateVector(GetAdditionalVehicleLocalOffset()));
	SpawnTransform.AddToTranslation(FVector::UpVector * 30.0f);

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	if (GetWorld()->SpawnActor<ATP_VehicleAdvPawn>(AdditionalVehiclePawnClass, SpawnTransform, SpawnParameters))
	{
		bAdditionalVehicleSpawned = true;
	}
}
