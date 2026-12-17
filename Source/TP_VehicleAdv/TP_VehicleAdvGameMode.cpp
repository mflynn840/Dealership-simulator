// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "TP_VehicleAdvGameMode.h"
#include "TP_VehicleAdvPlayerController.h"
#include "County/CountyCargoVanPawn.h"
#include "Tutorial/TutorialGuide.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "TP_VehicleAdvPawn.h"

ATP_VehicleAdvGameMode::ATP_VehicleAdvGameMode()
{
	PlayerControllerClass = ATP_VehicleAdvPlayerController::StaticClass();
	AdditionalVehiclePawnClass = ACountyCargoVanPawn::StaticClass();
	TutorialGuideClass = ATutorialGuideCharacter::StaticClass();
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
