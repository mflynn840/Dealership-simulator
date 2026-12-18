// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Tickable.h"
#include "CountyPopulationSubsystem.generated.h"

namespace county::sim { class CountyPopulation; }
struct FCountyPopulationRuntime;

/** Authority-owned bridge between the pure population model and nearby resident actors. */
UCLASS()
class TP_THIRDPERSON_API UCountyPopulationSubsystem final : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual ~UCountyPopulationSubsystem() override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override;

	void SetResidentHealth(FName ResidentId, int32 Health);
	void CaptureCheckpoint(TArray<uint8>& OutCheckpoint) const;
	bool RestoreCheckpoint(const TArray<uint8>& Checkpoint);

private:
	bool BuildPopulationFromWorld();
	void ReconcileNearbyResidents();
	TSharedPtr<FCountyPopulationRuntime> Runtime;
};
