// Copyright Epic Games, Inc. All Rights Reserved.

// Test-only receiver for dynamic combat incident delegates.

#pragma once

#include "CoreMinimal.h"
#include "Combat/CountyCombatSubsystem.h"
#include "CountyIncidentProbe.generated.h"

/** Minimal UObject receiver so the dynamic incident delegate can bind. */
UCLASS()
class TP_THIRDPERSON_API UCountyDelegateProbe : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION()
	void OnIncident(const FCountyIncidentEvent& Incident)
	{
		++Count;
		LastKey = Incident.IncidentKey;
	}

	int32 Count = 0;
	FString LastKey;
};
