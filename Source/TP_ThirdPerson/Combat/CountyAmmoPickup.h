// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Combat/CountyInteractable.h"
#include "CountyAmmoPickup.generated.h"

class USphereComponent;
class UStaticMeshComponent;

UCLASS()
class TP_THIRDPERSON_API ACountyAmmoPickup : public AActor, public ICountyInteractable
{
	GENERATED_BODY()

public:
	ACountyAmmoPickup();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ammunition")
	FName AmmunitionType = TEXT("training.standard");

	UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category="Ammunition", meta=(ClampMin="1", ClampMax="1000"))
	int32 RoundCount = 30;

	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool Interact_Implementation(AActor* Interactor) override;

private:
	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<USphereComponent> PickupCollision;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> ContainerMesh;
};

