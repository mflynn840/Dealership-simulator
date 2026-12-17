// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Combat/CountyInteractable.h"
#include "Construction/CountyConstructionTypes.h"
#include "GameFramework/Actor.h"
#include "CountyBuildActors.generated.h"

class ACountyBuildingDoor;
class UBoxComponent;
class USceneComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/** Buyable land parcel with visible lot markers and an upgradeable roadside Delivery Bay. */
UCLASS()
class TP_THIRDPERSON_API ACountyBuildPlot : public AActor, public ICountyInteractable
{
	GENERATED_BODY()

public:
	ACountyBuildPlot();

	void ConfigurePlot(
		const FString& InPlotId,
		const FString& InDisplayName,
		const FString& InZoneType,
		const FVector& InSizeCm,
		const FVector& InDeliveryZoneWorld,
		int64 InPriceCents);

	void RefreshVisualState(bool bOwned, bool bDeliveryBayUpgraded, const FCountyMaterialCost& Stock, int32 MachineCount);

	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool Interact_Implementation(AActor* Interactor) override;

	FString GetPlotId() const { return PlotId; }

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> InteractBox;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UTextRenderComponent> PlotSignText;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> SignPost;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> SignBoard;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> DeliveryPad;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> DeliveryBayRoof;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> DeliveryBayPillarL;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> DeliveryBayPillarR;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> StockCrateVisualA;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> StockCrateVisualB;

	UPROPERTY(VisibleAnywhere)
	TArray<TObjectPtr<UStaticMeshComponent>> BoundaryMarkers;

	FString PlotId;
	FString DisplayName;
	FString ZoneType;
	FVector SizeCm = FVector(2000.0f, 2000.0f, 0.0f);
	FVector DeliveryZoneWorld = FVector::ZeroVector;
	int64 PriceCents = 1000000;
	bool bIsOwned = false;
	bool bBayUpgraded = false;
};

/** Detailed modular construction piece supporting Foundations, Timber Framing, Finishes, Doors & Stairs. */
UCLASS()
class TP_THIRDPERSON_API ACountyBuildModuleActor : public AActor, public ICountyInteractable
{
	GENERATED_BODY()

public:
	ACountyBuildModuleActor();
	virtual void Destroyed() override;

	void BuildGeometry(
		const FString& InModuleId,
		const FString& InPlotId,
		int32 InGridX,
		int32 InGridY,
		int32 InFloorLevel,
		ECountyBuildPieceKind InKind,
		int32 InRotationDeg,
		ECountyBuildFinishStyle InFinish,
		bool bIsGhostPreview = false,
		bool bGhostValid = true);

	void SetGhostValidity(bool bValid);

	FString GetModuleId() const { return ModuleId; }
	FString GetPlotId() const { return PlotId; }
	ECountyBuildPieceKind GetPieceKind() const { return PieceKind; }
	ECountyBuildFinishStyle GetFinishStyle() const { return FinishStyle; }
	int32 GetGridX() const { return GridX; }
	int32 GetGridY() const { return GridY; }
	int32 GetFloorLevel() const { return FloorLevel; }
	int32 GetRotationDeg() const { return RotationDeg; }

	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool Interact_Implementation(AActor* Interactor) override;

private:
	UStaticMeshComponent* AddPart(const FVector& RelLoc, const FRotator& RelRot, const FVector& Scale, const FLinearColor& Color, bool bEnableCollision = true);
	void ClearParts();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;

	UPROPERTY(Transient)
	TObjectPtr<ACountyBuildingDoor> SpawnedDoor;

	FString ModuleId;
	FString PlotId;
	int32 GridX = 0;
	int32 GridY = 0;
	int32 FloorLevel = 0;
	int32 RotationDeg = 0;
	ECountyBuildPieceKind PieceKind = ECountyBuildPieceKind::Foundation;
	ECountyBuildFinishStyle FinishStyle = ECountyBuildFinishStyle::ClassicPlaster;
	bool bGhostMode = false;
};

/** Interactive functional equipment & drug-business workstation placed inside constructed buildings. */
UCLASS()
class TP_THIRDPERSON_API ACountyPlacedMachine : public AActor, public ICountyInteractable
{
	GENERATED_BODY()

public:
	ACountyPlacedMachine();
	virtual void Tick(float DeltaTime) override;

	void ConfigureMachine(const FString& InPlotId, ECountyMachineKind InKind, bool bAsGhost = false, bool bGhostValid = true);
	void SetGhostValidity(bool bValid);

	ECountyMachineKind GetMachineKind() const { return MachineKind; }
	FString GetPlotId() const { return PlotId; }
	bool IsRunningCycle() const { return bCycleRunning; }
	bool HasReadyOutput() const { return ReadyBatches > 0; }
	const FGuid& GetPersistentMachineId() const { return PersistentMachineId; }
	float GetCycleProgress() const { return CycleProgress; }
	int32 GetReadyBatches() const { return ReadyBatches; }
	void RestoreCycle(const FGuid& SavedId, bool bRunning, float Progress, int32 SavedReadyBatches);


	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool Interact_Implementation(AActor* Interactor) override;

	static int64 GetMachinePriceCents(ECountyMachineKind Kind);
	static FString GetMachineDisplayName(ECountyMachineKind Kind);
	static int32 GetMachinePowerDraw(ECountyMachineKind Kind);
	static int32 GetMachineWaterDraw(ECountyMachineKind Kind);
	static int64 GetBatchPayoutCents(ECountyMachineKind Kind);

private:
	UStaticMeshComponent* AddPart(const FVector& RelLoc, const FRotator& RelRot, const FVector& Scale, const FLinearColor& Color, bool bEnableCollision = true, bool bIsCylinder = false);
	void UpdateStatusDisplay();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UTextRenderComponent> StatusText;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> IndicatorLed;

	FString PlotId;
	FGuid PersistentMachineId;
	ECountyMachineKind MachineKind = ECountyMachineKind::Workbench;
	bool bGhostMode = false;
	bool bCycleRunning = false;
	float CycleProgress = 0.0f;
	float CycleDuration = 12.0f;
	int32 ReadyBatches = 0;
};

/** Dispatched BuildMart delivery truck that physically drives Ordered Materials to a Plot's Delivery Bay. */
UCLASS()
class TP_THIRDPERSON_API ACountyDeliveryTruck : public AActor
{
	GENERATED_BODY()

public:
	ACountyDeliveryTruck();
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaTime) override;

	void DispatchOrder(
		const FString& InOrderId,
		const FVector& InDestinationWorld,
		bool bFastBayUnload,
		float RoadHeightZ = 585.0f, float RestoredProgress = 0.0f);

	FString GetOrderId() const { return OrderId; }
	bool IsDelivered() const { return bDelivered; }

private:
	void BuildTruckVisuals();
	UStaticMeshComponent* AddTruckBox(const FVector& Loc, const FVector& Scale, const FLinearColor& Color, bool bWheel = false);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UTextRenderComponent> TruckLabel;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> BodyParts;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> BeaconMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> CargoPallets;

	FString OrderId;
	TArray<FVector> Waypoints;
	int32 WaypointIdx = 0;
	bool bUnloading = false;
	float UnloadTimer = 0.0f;
	float UnloadDuration = 2.0f;
	bool bReturning = false;
	bool bDelivered = false;
	float RoadZ = 585.0f;
};
