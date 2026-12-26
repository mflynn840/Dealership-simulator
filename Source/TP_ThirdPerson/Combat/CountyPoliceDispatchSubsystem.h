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

UENUM(BlueprintType)
enum class ECountyTrafficStopState : uint8
{
	None,
	PullOverOrdered,
	OfficerApproaching,
	CitationIssued,
	Evading,
	HostileShootout
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountySpeedZoneInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category="Traffic")
	FString ZoneName = TEXT("COMMERCIAL CORRIDOR");

	UPROPERTY(BlueprintReadOnly, Category="Traffic")
	float SpeedLimitMPH = 45.0f;
};

/** Dispatches Sheriff deputies and patrol cruisers in response to non-training injury/death incidents and traffic enforcement. */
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

	UFUNCTION(BlueprintPure, Category="Police|Traffic")
	static FCountySpeedZoneInfo GetSpeedZoneAtLocation(const FVector& WorldLocation);

	UFUNCTION(BlueprintPure, Category="Police|Traffic")
	ECountyTrafficStopState GetTrafficStopState() const { return TrafficStopState; }

	UFUNCTION(BlueprintPure, Category="Police|Traffic")
	FText GetTrafficStopStatusText() const { return TrafficStopStatusText; }

	UFUNCTION(BlueprintPure, Category="Police|Traffic")
	float GetActiveTrafficStopLimitMPH() const { return TrafficStopLimitMPH; }

	UFUNCTION(BlueprintPure, Category="Police|Traffic")
	int32 GetLastTicketAmountCents() const { return LastTicketCents; }

	UFUNCTION(BlueprintCallable, Category="Police|Traffic")
	void EvaluateVehicleTrafficStep(AActor* VehicleActor, float SpeedMPH, float DeltaSeconds);

	UFUNCTION(BlueprintCallable, Category="Police")
	void ClearWantedState();

	UFUNCTION(BlueprintCallable, Category="Police")
	void TriggerDispatchAlert(const FVector& IncidentLocation, AActor* Suspect);

	TArray<FVector> GetActiveCruiserLocations() const;

private:
	int32 WantedLevel = 0;
	FText WantedStatusText;
	ECountyTrafficStopState TrafficStopState = ECountyTrafficStopState::None;
	FText TrafficStopStatusText;
	float TrafficStopLimitMPH = 45.0f;
	float RecordedViolationMPH = 0.0f;
	float OverSpeedLimitSeconds = 0.0f;
	float StoppedForStopSeconds = 0.0f;
	float TrafficStopElapsedSeconds = 0.0f;
	float CitationDisplayRemainingSeconds = 0.0f;
	int32 LastTicketCents = 0;
	TWeakObjectPtr<AActor> TrafficStopCruiser;
	TWeakObjectPtr<ATP_ThirdPersonCharacter> TrafficStopOfficer;
	float CruiserWheelSpinDeg = 0.0f;
	float OfficerExitWaitSeconds = 0.0f;
	TWeakObjectPtr<AActor> CurrentSuspect;
	TArray<TWeakObjectPtr<ATP_ThirdPersonCharacter>> DispatchedOfficers;
	TArray<TWeakObjectPtr<AActor>> DispatchedCruisers;
	TArray<TWeakObjectPtr<UPointLightComponent>> RedLights;
	TArray<TWeakObjectPtr<UPointLightComponent>> BlueLights;
	bool bBeaconPhaseRed = true;
	float EvasionSeconds = 0.0f;
	FTimerHandle DispatchMonitorTimer;
	FTimerHandle CruiserDriveTimer;
	FTimerHandle TrafficMonitorTimer;

	struct FCountyActiveCruiser
	{
		TWeakObjectPtr<AActor> Actor;
		int32 PendingOfficers = 0;
		bool bArrived = false;
		float ElapsedSeconds = 0.0f;
		float WheelSpinDeg = 0.0f;
	};
	TArray<FCountyActiveCruiser> ActiveCruisers;

	UFUNCTION()
	void HandleIncidentReported(const FCountyIncidentEvent& IncidentEvent);

	void DispatchSquadAround(const FVector& IncidentLocation, AActor* Suspect, int32 OfficerCount);
	void SpawnOfficersExitingCruiser(AActor* Cruiser, AActor* Suspect, int32 OfficerCount);
	FVector FindGroundedRoadSpawn(const FVector& Anchor, float MinDistCm, float MaxDistCm, const FVector& PreferredDir) const;
	FVector ResolveGroundLocation(const FVector& ApproxLocation) const;
	void TickCruiserDriving();
	void TickDispatchMonitor();
	void TickTrafficMonitor();
	void ClearTrafficStopOnly();
	bool IsPlayerAimingAtPolice(const AActor* PlayerOrVehicle) const;
	void EscalateTrafficStopToShootout(AActor* Suspect, const FText& Reason);
	void GroundAndOrientCruiser(AActor* Cruiser, const FVector& TargetPos, float DeltaSeconds, float MaxSpeedCmS, const AActor* IgnoreActor);
	void BroadcastWantedState();
};
