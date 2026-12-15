// Copyright Epic Games, Inc. All Rights Reserved.

#include "Tutorial/TutorialGuideAIController.h"

#include "Navigation/PathFollowingComponent.h"

bool ATutorialGuideAIController::LeadToAnchor(AActor* Anchor)
{
    if (!Anchor || Anchor == CurrentAnchor.Get())
    {
        return false;
    }

    CurrentAnchor = Anchor;
    MoveToActor(Anchor, ArrivalToleranceCm / 100.0f);
    return true;
}

bool ATutorialGuideAIController::HasArrivedAtGoal(float ToleranceCm) const
{
    if (!CurrentAnchor.IsValid()) return false;
    const float Distance = FVector::Dist(GetPawn() ? GetPawn()->GetActorLocation()
                                                   : FVector::ZeroVector,
                                         CurrentAnchor->GetActorLocation());
    return Distance <= ToleranceCm;
}

void ATutorialGuideAIController::OnMoveCompleted(FAIRequestID RequestID,
    const FPathFollowingResult& Result)
{
    Super::OnMoveCompleted(RequestID, Result);
}
