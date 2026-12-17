// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "Tutorial/TutorialGuide.h"
#include "GameFramework/GameModeBase.h"
#include "TP_VehicleAdvGameMode.generated.h"

class ATP_VehicleAdvPawn;
class ATP_VehicleAdvPlayerController;
class UCountyCharacterAppearanceComponent;

UCLASS(abstract)
class ATP_VehicleAdvGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ATP_VehicleAdvGameMode();
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void BeginPlay() override;
	virtual APawn* SpawnDefaultPawnFor_Implementation(AController* NewPlayer, AActor* StartSpot) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;
	bool IsCountyTitle() const { return bCountyTitle; }
	bool StartCountyLobby(const ATP_VehicleAdvPlayerController* Requester);
	void ApplyStartingAppearance(UCountyCharacterAppearanceComponent* Appearance);
	TSubclassOf<ATP_VehicleAdvPawn> GetAdditionalVehiclePawnClass() const { return AdditionalVehiclePawnClass; }
	FVector GetAdditionalVehicleLocalOffset() const { return FVector(0.0f, AdditionalVehicleOffset, 0.0f); }

protected:
	/** Tutorial guide class spawned once per world for new arrivals. */
	UPROPERTY(EditDefaultsOnly, Category="Sandbox|Tutorial")
	TSubclassOf<ATutorialGuideCharacter> TutorialGuideClass;

	/** Second project-owned vehicle available in the initial driving sandbox. */
	UPROPERTY(EditDefaultsOnly, Category="Sandbox|Vehicles")
	TSubclassOf<ATP_VehicleAdvPawn> AdditionalVehiclePawnClass;

	/** Side clearance from the starter vehicle to park the second model, in centimeters. */
	UPROPERTY(EditDefaultsOnly, Category="Sandbox|Vehicles", meta=(ClampMin="250.0", Units="cm"))
	float AdditionalVehicleOffset = 700.0f;

private:
	void EnsureCountyWorldActors();
	bool bCountyTitle = false;
	bool bCountyLobby = false;
	TArray<int32> StartingAppearance;

	bool bAdditionalVehicleSpawned = false;
	bool bGuideSpawned = false;
};



