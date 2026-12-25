// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Combat/CountyInteractable.h"
#include "GameFramework/Actor.h"
#include "CountyTownHall.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/** Interactable Enterprise County Town Hall reception desk for resident registration. */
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

	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool Interact_Implementation(AActor* Interactor) override;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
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

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> AutoDoorLeft;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> AutoDoorRight;

	float DoorOpenAlpha = 0.0f;

	UPROPERTY(VisibleAnywhere, Category="EnterpriseCounty|TownHall")
	bool bResidentRegistered = false;
};
