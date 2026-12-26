// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/Actor.h"
#include "CountyOpeningSequence.generated.h"

class ACameraActor;
class ACountyRegionalAirport;
class APawn;
class APlayerController;
class UNiagaraComponent;
class UNiagaraSystem;
class UAudioComponent;
class UBorder;
class UButton;
class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;
class UTextBlock;

UCLASS()
class UCountyOpeningOverlay final : public UUserWidget
{
	GENERATED_BODY()

public:
	FSimpleDelegate OnSkipAudioClicked;

	UFUNCTION()
	void HandleSkipAudioClicked();
};

/** Local, real-time staging for the one-time opening. It never creates gameplay state. */
UCLASS()
class ACountyOpeningSequence final : public AActor
{
	GENERATED_BODY()

public:
	ACountyOpeningSequence();
	bool Start(APlayerController& Player);
	void ShowHomeBathroom(APlayerController& Player, ACountyRegionalAirport& Airport);
	void SetViewer(APlayerController& Player);
	void ShowObjective(const FText& Goal, const FText& Action = FText());
	void SetSkipAudioVisible(bool bVisible, const FText& ButtonLabel = FText());
	void HideOverlay();
	void FinishFilm();
	FSimpleDelegate OnFilmFinished;
	FSimpleDelegate OnSkipAudioRequested;

protected:
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(EEndPlayReason::Type Reason) override;

private:
	void MakeOverlay(APlayerController& Player);
	void BuildSets();
	void BuildArticulatedDeer(AActor& DeerActor);
	void UpdateDeerAnimation(float ShotFrac, float DeltaSeconds, const FVector& RoadOrigin);
	void StartShot(int32 Index);
	void ApplyLightingMood(bool bDaylight);

	UPROPERTY()
	TObjectPtr<AActor> Sets;
	UPROPERTY()
	TObjectPtr<AActor> LawyerInterior;
	UPROPERTY()
	TObjectPtr<AActor> CoachSet;
	UPROPERTY()
	TObjectPtr<AActor> Coach;
	UPROPERTY()
	TObjectPtr<AActor> AccidentCar;
	UPROPERTY()
	TObjectPtr<AActor> AccidentDeer;
	UPROPERTY()
	TObjectPtr<AActor> AccidentPolice;
	UPROPERTY()
	TObjectPtr<AActor> AccidentRoad;
	UPROPERTY()
	TObjectPtr<AActor> HomeBathroom;
	UPROPERTY()
	TObjectPtr<AActor> LawyerBuilding;
	UPROPERTY()
	TObjectPtr<USceneComponent> DeerBodyPivot;
	UPROPERTY()
	TObjectPtr<USceneComponent> DeerNeckPivot;
	UPROPERTY()
	TObjectPtr<USceneComponent> DeerTailPivot;
	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> DeerHipPivots;
	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> DeerKneePivots;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> BathroomPhone;
	UPROPERTY()
	TObjectPtr<ACountyRegionalAirport> CinematicAirport;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> AccidentCarWheels;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> AccidentPoliceWheels;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> BusWheels;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> ExplosionFlash;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> WreckFire;
	UPROPERTY()
	TObjectPtr<UPointLightComponent> PoliceBeacon;
	UPROPERTY()
	TObjectPtr<UPointLightComponent> NightFillLight;
	UPROPERTY()
	TObjectPtr<UPointLightComponent> NightRimLight;
	UPROPERTY()
	TObjectPtr<UPointLightComponent> ExplosionLight;
	UPROPERTY()
	TObjectPtr<UPointLightComponent> WreckFireLight;
	UPROPERTY()
	TObjectPtr<UNiagaraSystem> CrashImpactVFX;
	UPROPERTY()
	TObjectPtr<UNiagaraComponent> CrashImpactComponent;
	UPROPERTY()
	TObjectPtr<ACameraActor> Camera;
	UPROPERTY()
	TObjectPtr<UAudioComponent> Dialogue;
	UPROPERTY()
	TObjectPtr<UAudioComponent> GriefAudio;
	UPROPERTY()
	TObjectPtr<UUserWidget> Overlay;
	UPROPERTY()
	TObjectPtr<UBorder> CaptionPanel;
	UPROPERTY()
	TObjectPtr<UTextBlock> Caption;
	UPROPERTY()
	TObjectPtr<UTextBlock> Detail;
	UPROPERTY()
	TObjectPtr<UButton> SkipAudioButton;
	UPROPERTY()
	TObjectPtr<UTextBlock> SkipAudioLabel;

	TWeakObjectPtr<APlayerController> Viewer;
	TWeakObjectPtr<APawn> VisitorPawn;
	int32 Shot = INDEX_NONE;
	float ShotTime = 0.f;
	float WheelSpinAngle = 0.f;
	float PoliceWheelSpinAngle = 0.f;
	float DeerStridePhase = 0.f;
	float DeerLastY = 580.f;
	bool bPlayedGrief = false;
	bool bAdvancedSubtitle = false;
	bool bMotherDriveLinePlayed = false;
	bool bFatherDriveLinePlayed = false;
	bool bDeerReactionPlayed = false;
	bool bCrashSkidPlayed = false;
	bool bCrashImpactPlayed = false;
	bool bCrashBurstPlayed = false;
};
