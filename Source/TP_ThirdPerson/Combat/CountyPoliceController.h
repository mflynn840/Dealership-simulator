// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "CountyPoliceController.generated.h"

class ACountyFirearm;

/** Lightweight pursuit and engagement AI controller for dispatched county Sheriff deputies. */
UCLASS()
class TP_THIRDPERSON_API ACountyPoliceController : public AAIController
{
	GENERATED_BODY()

public:
	ACountyPoliceController();

	void SetTargetSuspect(AActor* InSuspect);
	void SetAssignedWeapon(ACountyFirearm* InWeapon);
	void ReleaseAssignedWeapon();
	AActor* GetTargetSuspect() const { return TargetSuspect.Get(); }

	virtual void Tick(float DeltaSeconds) override;

private:
	TWeakObjectPtr<AActor> TargetSuspect;
	TWeakObjectPtr<ACountyFirearm> AssignedWeapon;
	float FireCooldownRemaining = 0.6f;
	float StrafeSign = 1.0f;
	float StrafeSwitchTimer = 0.0f;

	ACountyFirearm* ResolveWeapon();
};
