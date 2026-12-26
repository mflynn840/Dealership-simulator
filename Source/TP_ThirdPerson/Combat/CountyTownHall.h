// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Combat/CountyInteractable.h"
#include "GameFramework/Actor.h"
#include "CountyTownHall.generated.h"

class UBoxComponent;
class USoundBase;
class UStaticMeshComponent;
class UTextRenderComponent;

/** Interactable Enterprise County Town Hall reception desk, automatic entrance doors, and working roof clock. */
UCLASS()
class TP_THIRDPERSON_API ACountyTownHall : public AActor, public ICountyInteractable
{
	GENERATED_BODY()

public:
	ACountyTownHall();

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|TownHall")
	bool IsResidentRegistered() const { return bResidentRegistered; }

	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|TownHall")
	void SetResidentRegisteredVisual(bool bRegistered);

	/** Force all Town Hall entrance sliding doors open (e.g. Mayor walk-out cutscene). */
	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|TownHall")
	void SetForceDoorsOpen(bool bForceOpen);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|TownHall")
	bool AreDoorsForcedOpen() const { return bForceDoorsOpen; }

	/** Manual [E] fallback toggle to hold all Town Hall doors open or return to auto mode. */
	UFUNCTION(BlueprintCallable, Category="EnterpriseCounty|TownHall")
	bool ToggleManualDoorsOpen();

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|TownHall")
	bool IsAnyDoorOpen() const;

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|TownHall")
	float GetDoorOpenAlpha() const { return DoorOpenAlpha; }

	/** Live 24-hour clock time currently displayed on the Town Hall tower clock hands. */
	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|TownHall")
	float GetDisplayedClockHours() const { return DisplayedClockHours; }

	/** Exact Town Hall East facade portal center coordinates from fit_out_town_hall.py. */
	static constexpr float DoorPortalWorldX = -24942.0f;
	static constexpr float DoorPortalFloorZ = 704.0f;
	static constexpr int32 NumDoorPortals = 3;
	static constexpr float DoorTriggerRadiusCm = 560.0f;
	static constexpr float DoorManualInteractRadiusCm = 340.0f;

	/** Town Hall clock tower mounting coordinates above Facade_Stone_Sign_Surround (fit_out_town_hall.py). */
	static constexpr float ClockTowerWorldX = -24922.0f;
	static constexpr float ClockTowerWorldY = -393.25f;
	static constexpr float ClockTowerBaseZ = 1248.0f;

	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool Interact_Implementation(AActor* Interactor) override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	struct FSlidingDoorPortal
	{
		FVector WorldCenter = FVector::ZeroVector;
		TObjectPtr<USceneComponent> PortalRoot = nullptr;
		TObjectPtr<USceneComponent> LeftLeafPivot = nullptr;
		TObjectPtr<USceneComponent> RightLeafPivot = nullptr;
		TObjectPtr<UStaticMeshComponent> LeftCollisionPanel = nullptr;
		TObjectPtr<UStaticMeshComponent> RightCollisionPanel = nullptr;
		float OpenAlpha = 0.0f;
		bool bWasOpening = false;
	};

	void BuildDoorPortal(
		int32 PortalIndex,
		float PortalWorldY,
		class UStaticMesh* CubeMesh,
		class UMaterialInterface* WalnutMat,
		class UMaterialInterface* BronzeMat,
		class UMaterialInterface* GlassMat,
		class UMaterialInterface* BrassMat);

	void BuildSlidingLeaf(
		const FString& LeafTag,
		USceneComponent* ParentPivot,
		float HandleSideSign,
		class UStaticMesh* CubeMesh,
		class UMaterialInterface* WalnutMat,
		class UMaterialInterface* GlassMat,
		class UMaterialInterface* BrassMat,
		TObjectPtr<UStaticMeshComponent>& OutCollisionPanel);

	UStaticMeshComponent* CreateDoorPart(
		const FString& PartName,
		USceneComponent* Parent,
		class UStaticMesh* Mesh,
		const FVector& RelLocation,
		const FVector& RelScale,
		class UMaterialInterface* Material,
		bool bBlockingPanel);

	void BuildClockTower(
		class UStaticMesh* CubeMesh,
		class UStaticMesh* CylinderMesh,
		class UStaticMesh* SphereMesh,
		class UMaterialInterface* StoneMat,
		class UMaterialInterface* DialMat,
		class UMaterialInterface* BrassMat,
		class UMaterialInterface* HandMat,
		class UMaterialInterface* BronzeMat);

	UStaticMeshComponent* CreateClockPart(
		const FString& PartName,
		USceneComponent* Parent,
		class UStaticMesh* Mesh,
		const FVector& RelLocation,
		const FRotator& RelRotation,
		const FVector& RelScale,
		class UMaterialInterface* Material);

	void ApplyPortalWorldTransforms();
	void ApplyClockTowerWorldTransform();
	void UpdateClockHands();
	void UpdateDoorPortalState(FSlidingDoorPortal& Portal, bool bShouldOpen, float DeltaSeconds);
	bool IsInteractorAtDoorway(const AActor* Interactor) const;
	static float GetPortalWorldY(int32 PortalIndex);

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> DeskMesh;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> SignPlaqueMesh;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UBoxComponent> InteractionVolume;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UTextRenderComponent> ClerkSignText;

	// Legacy named references bound to the Center Portal (Portal 1) sliding leaves.
	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> AutoDoorLeft;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> AutoDoorRight;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<USceneComponent> ClockTowerRoot;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> ClockDialFaceMesh;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<USceneComponent> ClockHourHandPivot;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<USceneComponent> ClockMinuteHandPivot;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> DoorOpenSound;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> DoorCloseSound;

	FSlidingDoorPortal DoorPortals[NumDoorPortals];

	float DoorOpenAlpha = 0.0f;

	UPROPERTY(VisibleAnywhere, Category="EnterpriseCounty|TownHall")
	float DisplayedClockHours = 10.5f;

	UPROPERTY(VisibleAnywhere, Category="EnterpriseCounty|TownHall")
	bool bForceDoorsOpen = false;

	UPROPERTY(VisibleAnywhere, Category="EnterpriseCounty|TownHall")
	bool bManualDoorsOpen = false;

	UPROPERTY(VisibleAnywhere, Category="EnterpriseCounty|TownHall")
	bool bResidentRegistered = false;
};