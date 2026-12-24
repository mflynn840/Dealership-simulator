// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Combat/CountyTownHall.h"
#include "Subsystems/WorldSubsystem.h"
#include "CountyRadioBroadcastSubsystem.generated.h"

class APlayerController;
class APawn;
class UAudioComponent;
class USoundAttenuation;
class USoundWave;

UENUM(BlueprintType)
enum class ECountyIntroBroadcastState : uint8
{
	PendingBoundary,
	PlayingSegments,
	PlayingFinale,
	CompletedMusic,
	Skipped,
	AlreadyCompleted
};

/**
 * Spatialized EC 98.7 FM opening radio broadcast, smooth drive-in cruise assist,
 * arrival title reveal, and persistent Town Hall registration objective coordinator.
 */
UCLASS()
class TP_THIRDPERSON_API UCountyRadioBroadcastSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Radio")
	bool ShouldStartDriveInIntro() const;

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Radio")
	void BeginDriveInIntro(APawn* VehicleHost);
	void BeginPlayerDrivenIntro(APawn* VehicleHost);
	void BeginTaxiIntro(APawn* Taxi);
	void EndTaxiIntro();
	bool HasTaxiReachedTownHall() const;
	void SetArrivalDocumentState(bool bWaiting, bool bIssued);
	bool OwnsDrivingControls() const { return IsCinematicIntroActive() && !bPlayerDrivenIntro; }
	bool IsArrivalHandoffActive() const { return bAwaitingArrivalDocument; }
	static FTransform GetDriveInStartTransform();

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Radio")
	void SkipIntroBroadcast();

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Radio")
	void ResetAndReplayIntro();

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Radio")
	void CompleteResidentRegistration(AActor* Interactor);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Radio")
	bool IsAutoCruiseActive() const { return bAutoCruiseActive; }

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Radio")
	bool IsCinematicIntroActive() const;

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Radio")
	void NotifyManualDrivingInput();

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|Radio")
	void ToggleAutoCruise();

	/** Computes smooth steering, throttle, and braking along the County Entry -> Town Hall route. */
	void UpdateAutoCruiseStep(
		const FVector& CarPos,
		float CarYawDeg,
		float ForwardSpeedCmS,
		float& OutThrottle,
		float& OutSteering,
		float& OutBrake);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Radio")
	ECountyIntroBroadcastState GetBroadcastState() const { return BroadcastState; }

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Radio")
	bool IsResidentRegistered() const { return bResidentRegistered; }

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Radio")
	bool IsIntroCompleted() const { return bIntroBroadcastCompleted; }
	void CaptureCheckpointState(bool& bOutComplete, bool& bOutSkipped, bool& bOutRegistered) const;
	void RestoreCheckpointState(bool bComplete, bool bSkipped, bool bRegistered);

	/** Snapshot consumed by HUD each frame. */
	void GetHUDDisplayState(
		FText& OutObjectiveText,
		FText& OutRadioStatusText,
		bool& bOutShowTitleCard,
		float& OutTitleOpacity,
		bool& bOutCinematicBars) const;

	static FVector GetTownHallDeskLocation();
	static FVector GetTownHallParkingLocation();
	static FVector GetCountyBoundaryGateLocation();

private:
	void StartDriveInIntro(APawn* VehicleHost, bool bPlayerDriven);
	void EnsureRadioAssetsLoaded();
	void EnsureTownHallDeskSpawned();
	void LoadPersistentIntroState();
	void SavePersistentIntroState();

	APawn* ResolveVehicleSpeakerHost(APlayerController* PlayerController) const;
	void EnsureAudioComponentAttached(APawn* VehicleHost);
	void UpdateVehicleSpeakerFilter(APlayerController* PlayerController, APawn* VehicleHost);
	void StartSegment(int32 SegmentIndex);
	void StartRegularRadioMusic();
	void FinishBroadcast(bool bWasSkipped);
	bool HasCrossedCountyBoundary(const FVector& Location) const;
	bool IsNearTownHallArrival(const FVector& Location) const;

	UPROPERTY()
	TArray<TObjectPtr<USoundWave>> SegmentWaves;

	UPROPERTY()
	TObjectPtr<USoundWave> MusicLoopWave;

	UPROPERTY()
	TObjectPtr<USoundAttenuation> VehicleSpeakerAttenuation;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> RadioAudioComponent;

	TWeakObjectPtr<APawn> BoundVehicleHost;
	TWeakObjectPtr<ACountyTownHall> TownHallActor;

	ECountyIntroBroadcastState BroadcastState = ECountyIntroBroadcastState::PendingBoundary;
	int32 CurrentSegmentIndex = -1;
	float CurrentSegmentElapsed = 0.0f;
	float CurrentSegmentDuration = 0.0f;
	float IntroPlayTime = 0.0f;

	bool bIntroBroadcastCompleted = false;
	bool bIntroBroadcastSkipped = false;
	bool bResidentRegistered = false;
	bool bTitleSequenceStarted = false;
	float TitleSequenceTimer = 0.0f;
	float TitleOpacity = 0.0f;
	float RegistrationToastTimer = 0.0f;

	bool bAutoCruiseActive = false;
	bool bPlayerDrivenIntro = false;
	bool bTaxiIntro = false;
	bool bTaxiParkedAtTownHall = false;
	bool bAwaitingArrivalDocument = false;
	bool bArrivalDocumentIssued = false;
	int32 CurrentCruiseWaypointIndex = 0;
};
