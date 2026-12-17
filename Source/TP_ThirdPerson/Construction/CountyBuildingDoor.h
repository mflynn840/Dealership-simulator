// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Combat/CountyInteractable.h"
#include "GameFramework/Actor.h"
#include "CountyBuildingDoor.generated.h"

class USceneComponent;
class UStaticMeshComponent;

/** Interactive swinging building door for town buildings and player-built door frames. */
UCLASS()
class TP_THIRDPERSON_API ACountyBuildingDoor : public AActor, public ICountyInteractable
{
	GENERATED_BODY()

public:
	ACountyBuildingDoor();
	virtual void Tick(float DeltaTime) override;

	/** Configures door opening width/height and visual trim style (civic glass-wood vs industrial). */
	void ConfigureDoor(float WidthCm, float HeightCm, bool bCivicStyle, bool bStartOpen = false);

	UFUNCTION(BlueprintPure, Category="EnterpriseCounty|Door")
	bool IsDoorOpen() const { return bIsOpen; }

	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool Interact_Implementation(AActor* Interactor) override;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> HingePivot;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> DoorLeaf;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> GlassInset;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> HandleMesh;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> ThresholdMesh;

	bool bIsOpen = false;
	float CurrentSwingYaw = 0.0f;
	float TargetSwingYaw = 0.0f;
};
