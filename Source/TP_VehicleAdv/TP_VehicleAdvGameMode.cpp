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

void ATP_VehicleAdvGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	// One tutorial guide per world: Alex Morgan greets new arrivals.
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
	TActorIterator<ATP_VehicleAdvPawn> VehicleIt(GetWorld());
	if (VehicleIt)
	{
		ReferenceVehicle = *VehicleIt;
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
