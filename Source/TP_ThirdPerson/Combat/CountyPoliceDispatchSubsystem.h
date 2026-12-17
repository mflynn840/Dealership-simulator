// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Combat/CountyCombatSubsystem.h"
#include "TimerManager.h"
#include "CountyPoliceDispatchSubsystem.generated.h"

class AActor;
class ACountyFirearm;
class ACountyPoliceController;
class ATP_ThirdPersonCharacter;
class UPointLightComponent;

DECLARE_MULTICAST_DELEGATE_TwoParams(FCountyWantedStateChanged, int32 /*WantedLevel*/, const FText& /*StatusText*/);

/** Dispatches Sheriff deputies and patrol cruisers in response to non-training injury/death incidents. */
UCLASS()
class TP_THIRDPERSON_API UCountyPoliceDispatchSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	FCountyWantedStateChanged OnWantedStateChanged;

	int32 GetWantedLevel() const { return WantedLevel; }
	FText GetWantedStatusText() const { return WantedStatusText; }

	UFUNCTION(BlueprintCallable, Category="Police")
	void ClearWantedState();

	UFUNCTION(BlueprintCallable, Category="Police")
	void TriggerDispatchAlert(const FVector& IncidentLocation, AActor* Suspect);

	TArray<FVector> GetActiveCruiserLocations() const;

private:
	int32 WantedLevel = 0;
	FText WantedStatusText;
	TWeakObjectPtr<AActor> CurrentSuspect;
	TArray<TWeakObjectPtr<ATP_ThirdPersonCharacter>> DispatchedOfficers;
	TArray<TWeakObjectPtr<AActor>> DispatchedCruisers;
	TArray<TWeakObjectPtr<UPointLightComponent>> RedLights;
	TArray<TWeakObjectPtr<UPointLightComponent>> BlueLights;
	bool bBeaconPhaseRed = true;
	float EvasionSeconds = 0.0f;
	FTimerHandle DispatchMonitorTimer;

	UFUNCTION()
	void HandleIncidentReported(const FCountyIncidentEvent& IncidentEvent);

	void DispatchSquadAround(const FVector& IncidentLocation, AActor* Suspect, int32 OfficerCount);
	FVector ResolveGroundLocation(const FVector& ApproxLocation) const;
	void TickDispatchMonitor();
	void BroadcastWantedState();
};
