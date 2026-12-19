// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Combat/CountyInteractable.h"
#include "Combat/CountyDamageTypes.h"
#include "Construction/CountyConstructionTypes.h"
#include "GameFramework/Actor.h"
#include "CountyBusinessActors.generated.h"

class UAudioComponent;
class UAnimSequence;
class UBoxComponent;
class UCountyHealthComponent;
class UCountyCombatLifeComponent;
class USkeletalMeshComponent;
class USceneComponent;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class UTextRenderComponent;

/** Interactive physical operations counter on an owned business plot ([E] executes next gameplay loop step). */
UCLASS()
class TP_THIRDPERSON_API ACountyBusinessCounter : public AActor, public ICountyInteractable
{
	GENERATED_BODY()

public:
	ACountyBusinessCounter();
	virtual void OnConstruction(const FTransform& Transform) override;

	void ConfigureCounter(const FString& InPlotId, ECountyBusinessType InBusinessType);
	void RefreshDisplay(const FCountyBusinessOperationState& OpState, const FString& StepPrompt);

	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool Interact_Implementation(AActor* Interactor) override;

	FString GetPlotId() const { return PlotId; }

private:
	void BuildVisuals();
	UStaticMeshComponent* AddPart(const FVector& RelLoc, const FVector& Scale, const FLinearColor& Color, bool bBlock = true);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> InteractBox;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UTextRenderComponent> CounterText;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;

	FString PlotId;
	ECountyBusinessType BusinessType = ECountyBusinessType::CarDealership;
	FString CurrentPrompt = TEXT("[E] Operate Business Counter");
};

/** Physically spawned Employee NPC working on an owned business plot. */
UCLASS()
class TP_THIRDPERSON_API ACountyEmployeeCharacter : public AActor, public ICountyInteractable
{
	GENERATED_BODY()

public:
	ACountyEmployeeCharacter();
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaTime) override;

	UCountyHealthComponent* GetHealthComponent() const { return HealthComponent; }
	bool IsDeceased() const { return bDeceased; }

	void ConfigureEmployee(const FCountyEmployeeRecord& Record, const FVector& PlotCenterWorld, const FVector& CounterWorld);
	void UpdateFromRecord(const FCountyEmployeeRecord& Record);
	void ShowSpeechReaction(const FString& Line, float DurationSec = 3.5f);

	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool Interact_Implementation(AActor* Interactor) override;

	FString GetEmployeeId() const { return EmployeeId; }

private:

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> InteractBox;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UTextRenderComponent> OverheadLabel;

	UPROPERTY(VisibleAnywhere, Category="Health")
	TObjectPtr<UCountyHealthComponent> HealthComponent;

	UFUNCTION()
	void HandleShotDamage(const FCountyDamageEvent& DamageEvent);

	UFUNCTION()
	void HandleDeath(const FCountyDamageEvent& FatalDamageEvent);

	UPROPERTY(VisibleAnywhere, Category="Health")
	TObjectPtr<UCountyCombatLifeComponent> CombatLifeComponent;

	UPROPERTY(VisibleAnywhere, Category="Mesh")
	TObjectPtr<USkeletalMeshComponent> BodyMesh;

	UPROPERTY()
	TObjectPtr<UAnimSequence> BodyIdle;

	UPROPERTY()
	TObjectPtr<UAnimSequence> BodyWalk;

	bool bDeceased = false;
	FVector PreviousAnimatedLocation = FVector::ZeroVector;
	void UpdateLocomotion();

	FString EmployeeId;
	FString AssignedPlotId;
	UPROPERTY(ReplicatedUsing=OnRep_Presentation)
	FString CachedPrompt = TEXT("[E] Praise Employee");
	UPROPERTY(ReplicatedUsing=OnRep_Presentation)
	FText LabelText;

	UFUNCTION()
	void OnRep_Presentation();

	FVector PatrolCenter = FVector::ZeroVector;
	FVector TargetPoint = FVector::ZeroVector;
	float WaitTimer = 0.0f;
	float SpeechTimer = 0.0f;
	FString SpeechLine;
};

/**
 * Interactive Walking & Talking Business Tutorial NPC ("Coach Jordan")
 * Guides the player physically from Delivery Bay -> Counter -> Staff Area
 * with neural TTS spoken lines + live subtitles tailored to each Business Type.
 */
UCLASS()
class TP_THIRDPERSON_API ACountyBusinessMentorNPC : public AActor, public ICountyInteractable
{
	GENERATED_BODY()

public:
	ACountyBusinessMentorNPC();
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaTime) override;

	void ConfigureForPlot(
		const FString& InPlotId,
		ECountyBusinessType InBusinessType,
		const FVector& PlotCenterWorld,
		const FVector& DeliveryBayWorld,
		const FVector& CounterWorld);

	void StartGuidedWalkthrough(bool bWithVoice = true);
	void AdvanceWalkthroughStep(bool bWithVoice = true);
	bool IsTourActive() const { return bTourActive; }
	int32 GetCurrentStep() const { return TourStep; }
	FString GetCurrentSubtitle() const { return SubtitleTimer > 0.0f ? ActiveSubtitle : FString(); }

	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool Interact_Implementation(AActor* Interactor) override;

private:
	void BuildMentorVisuals();
	void TriggerStepSpeechAndMove(int32 StepIndex, bool bWithVoice);
	UStaticMeshComponent* AddMentorPart(const FVector& RelLoc, const FVector& Scale, const FLinearColor& Color);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> InteractBox;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UTextRenderComponent> NameplateText;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UAudioComponent> VoiceAudio;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;

	FString PlotId;
	ECountyBusinessType BusinessType = ECountyBusinessType::CarDealership;
	TArray<FVector> TourStops;
	int32 TourStep = 0;
	bool bTourActive = false;
	bool bReachedCurrentStop = false;
	float StepDwellTimer = 0.0f;
	float WalkBobAccum = 0.0f;
	float SubtitleTimer = 0.0f;
	FString ActiveSubtitle;
};

/**
 * Physical dealership lot grouping public sport and utility stock into labeled sections,
 * with county fleet bodies kept as contract special orders.
 */
UCLASS()
class TP_THIRDPERSON_API ACountyDealershipShowroom : public AActor, public ICountyInteractable
{
	GENERATED_BODY()

public:
	ACountyDealershipShowroom();
	virtual void OnConstruction(const FTransform& Transform) override;

	void BuildShowroom(const TArray<FCountyDealershipCarSpec>& Cars);

	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool Interact_Implementation(AActor* Interactor) override;

	int32 GetSelectedCarIndex() const { return SelectedIndex; }

private:
	UStaticMeshComponent* AddPart(const FVector& RelLoc, const FRotator& RelRot, const FVector& Scale, const FLinearColor& Color, bool bBlock = true, UStaticMesh* OverrideMesh = nullptr);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> InteractBox;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UTextRenderComponent> KioskText;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USkeletalMeshComponent>> SkeletalDisplayParts;

	TArray<FCountyDealershipCarSpec> CachedCars;
	int32 SpecialOrderCount = 0;
	int32 SelectedIndex = 0;
};

/** Physical Customer NPC visiting open businesses, queuing at counters, and reacting to service/stock. */
UCLASS()
class TP_THIRDPERSON_API ACountyCustomerNPC : public AActor, public ICountyInteractable
{
	GENERATED_BODY()

public:
	ACountyCustomerNPC();
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaTime) override;

	UCountyHealthComponent* GetHealthComponent() const { return HealthComponent; }
	bool IsDeceased() const { return bDeceased; }

	void ConfigureCustomer(const FString& InCustomerName, const FString& InPlotId,
		const FVector& InEntryPoint, const FVector& InQueuePoint, int32 InBudgetCents);
	void MarkServed(const FString& FeedbackLine);
	void MarkFrustrated(const FString& ReasonLine);

	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool Interact_Implementation(AActor* Interactor) override;

	FString GetTargetPlotId() const { return TargetPlotId; }
	bool IsLeaving() const { return bLeaving; }
	bool HasReachedQueue() const { return bAtQueue; }

private:

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> InteractBox;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UTextRenderComponent> StatusLabel;

	UPROPERTY(VisibleAnywhere, Category="Health")
	TObjectPtr<UCountyHealthComponent> HealthComponent;

	UFUNCTION()
	void HandleShotDamage(const FCountyDamageEvent& DamageEvent);

	UFUNCTION()
	void HandleDeath(const FCountyDamageEvent& FatalDamageEvent);

	UPROPERTY(VisibleAnywhere, Category="Health")
	TObjectPtr<UCountyCombatLifeComponent> CombatLifeComponent;

	UPROPERTY(VisibleAnywhere, Category="Mesh")
	TObjectPtr<USkeletalMeshComponent> BodyMesh;

	UPROPERTY()
	TObjectPtr<UAnimSequence> BodyIdle;

	UPROPERTY()
	TObjectPtr<UAnimSequence> BodyWalk;

	bool bDeceased = false;
	FVector PreviousAnimatedLocation = FVector::ZeroVector;
	void UpdateLocomotion();

	UPROPERTY(ReplicatedUsing=OnRep_Presentation)
	FString CustomerName = TEXT("County Customer");
	FString TargetPlotId;
	FVector EntryPoint = FVector::ZeroVector;
	FVector QueuePoint = FVector::ZeroVector;
	UPROPERTY(ReplicatedUsing=OnRep_Presentation)
	int32 BudgetCents = 25000;
	float PatienceRemaining = 32.0f;
	UPROPERTY(ReplicatedUsing=OnRep_Presentation)
	bool bAtQueue = false;
	bool bServed = false;
	UPROPERTY(ReplicatedUsing=OnRep_Presentation)
	bool bLeaving = false;
	UFUNCTION()
	void OnRep_Presentation();

	float LeaveDestroyTimer = 0.0f;
};

/**
 * Physical Mile Marker Gas Station canopy, dual fuel pumps, and NPC station attendant.
 * Services both drive-in vehicles automatically when stopped at the bay and on-foot [E] pump interaction.
 */
UCLASS()
class TP_THIRDPERSON_API ACountyGasStationPump : public AActor, public ICountyInteractable
{
	GENERATED_BODY()

public:
	ACountyGasStationPump();
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaTime) override;

	void ConfigureStation(const FString& InPlotId);
	bool RefuelVehicleImmediate(AActor* VehicleActor, float RequestedLiters = 100.0f);

	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool Interact_Implementation(AActor* Interactor) override;

private:
	void BuildStationVisuals();
	UStaticMeshComponent* AddStationPart(const FVector& RelLoc, const FVector& Scale, const FLinearColor& Color, bool bBlock = true);
	AActor* FindNearestVehicle(float MaxRadiusCm) const;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> InteractBox;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UTextRenderComponent> StationSignText;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UTextRenderComponent> PumpStatusText;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;

	FString LinkedPlotId = TEXT("Plot_RoadsideFuel");
	float PumpCheckAccumulator = 0.0f;
	float ActiveBillRemainderLiters = 0.0f;
};
