// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CountyPhonePresentationComponent.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class UCountyCharacterRetargetAnimInstance;

/** Replicates whether the character is holding their phone. App state remains local. */
UCLASS()
class TP_THIRDPERSON_API UCountyPhonePresentationComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCountyPhonePresentationComponent();
	void SetPhoneRequested(bool bRequested);
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Properties) const override;
	virtual void TickComponent(float Delta, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;

private:
	UFUNCTION(Server, Reliable)
	void ServerSetPhoneRequested(bool bRequested);

	UFUNCTION()
	void OnRep_PhoneHeld();

	void ClearPose();

	UPROPERTY(ReplicatedUsing=OnRep_PhoneHeld)
	bool bPhoneHeld = false;

	UPROPERTY()
	TObjectPtr<UStaticMesh> PhoneMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> PhoneProp;

	TWeakObjectPtr<UCountyCharacterRetargetAnimInstance> BoundPose;
	float RaiseAmount = 0.f;
};
