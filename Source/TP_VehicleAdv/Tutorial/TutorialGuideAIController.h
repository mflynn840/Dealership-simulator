// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "TutorialGuideAIController.generated.h"

/**
 * Deterministic anchor-to-anchor navigation for the tutorial guide. Moves the
 * guide between the stop anchors of the authored tour and reports arrival.
 * Navigation is authored-only: the guide cannot be directed to arbitrary
 * coordinates by player text or external input.
 */
UCLASS()
class TP_VEHICLEADV_API ATutorialGuideAIController : public AAIController
{
	GENERATED_BODY()

public:
	/** Sends the guide to an anchor actor; returns false when already there. */
	bool LeadToAnchor(AActor* Anchor);

	/** True once the guide reached the current move goal within tolerance. */
	bool HasArrivedAtGoal(float ToleranceCm = 150.0f) const;

protected:
	virtual void OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result) override;

	/** Acceptable arrival distance from the anchor, in centimeters. */
	UPROPERTY(EditDefaultsOnly, Category="Guide|Navigation", meta=(ClampMin="50.0", ClampMax="500.0", Units="cm"))
	float ArrivalToleranceCm = 150.0f;

private:
	TWeakObjectPtr<AActor> CurrentAnchor;
};
