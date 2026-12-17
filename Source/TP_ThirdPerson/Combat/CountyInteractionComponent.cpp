// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyInteractionComponent.h"

#include "Combat/CountyInteractable.h"
#include "Combat/CountyHealthComponent.h"
#include "Combat/CountyTrainingRange.h"
#include "Components/PrimitiveComponent.h"
#include "CountyGameplayContracts/CountyVehicleInterfaces.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"

namespace
{
	bool IsLivingActor(const AActor* Actor)
	{
		if (!IsValid(Actor))
		{
			return false;
		}
		const UCountyHealthComponent* Health = Actor->FindComponentByClass<UCountyHealthComponent>();
		return !Health || !Health->IsDead();
	}

	bool IsInteractableTargetHit(const AActor* Actor, const UPrimitiveComponent* Component)
	{
		if (!IsLivingActor(Actor) || !Actor->Implements<UCountyInteractable>())
		{
			return false;
		}
		if (const ACountyTrainingRange* Range = Cast<ACountyTrainingRange>(Actor))
		{
			return Range->IsResetInteractionComponent(Component);
		}
		return true;
	}
}

UCountyInteractionComponent::UCountyInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.12f;
	SetIsReplicatedByDefault(true);
}

void UCountyInteractionComponent::BeginPlay()
{
	Super::BeginPlay();
	SetComponentTickEnabled(Cast<APlayerController>(GetOwner()) && Cast<APlayerController>(GetOwner())->IsLocalController());
}

void UCountyInteractionComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	AActor* Target = nullptr;
	if (TraceForInteractable(Target))
	{
		SetFocus(Target);
	}
	else if (FindNearbyVehicle(Target))
	{
		SetFocus(Target);
	}
	else
	{
		SetFocus(nullptr);
	}
}

bool UCountyInteractionComponent::TryInteract()
{
	AActor* Target = nullptr;
	if (!TraceForInteractable(Target) || !IsValid(Target))
	{
		return false;
	}

	if (GetOwner() && GetOwner()->HasAuthority())
	{
		ServerInteract_Implementation(Target);
	}
	else
	{
		ServerInteract(Target);
	}
	return true;
}

void UCountyInteractionComponent::ServerInteract_Implementation(AActor* RequestedTarget)
{
	if (!IsLivingActor(RequestedTarget) || !RequestedTarget->Implements<UCountyInteractable>())
	{
		return;
	}
	APlayerController* PlayerController = Cast<APlayerController>(GetOwner());
	APawn* Interactor = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!IsLivingActor(Interactor))
	{
		return;
	}
	AActor* ValidatedTarget = nullptr;
	const bool bTraceMatched = TraceForInteractable(ValidatedTarget) && ValidatedTarget == RequestedTarget;
	const bool bIsRangeActor = Cast<ACountyTrainingRange>(RequestedTarget) != nullptr;
	const bool bWithinAuthoritativeRange = !bIsRangeActor
		&& FVector::Distance(Interactor->GetActorLocation(), RequestedTarget->GetActorLocation()) <= (InteractionRangeCm + 90.0f);
	if (!bTraceMatched && !bWithinAuthoritativeRange)
	{
		return;
	}
	ICountyInteractable::Execute_Interact(RequestedTarget, Interactor);
}

bool UCountyInteractionComponent::TraceForInteractable(AActor*& OutTarget) const
{
	OutTarget = nullptr;
	const APlayerController* PlayerController = Cast<APlayerController>(GetOwner());
	if (!PlayerController || (!PlayerController->IsLocalController() && !PlayerController->HasAuthority()))
	{
		return false;
	}
	FVector ViewLocation;
	FRotator ViewRotation;
	PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FVector ViewDir = ViewRotation.Vector().GetSafeNormal();
	const APawn* Pawn = PlayerController->GetPawn();
	if (!IsLivingActor(Pawn))
	{
		return false;
	}
	// Offset past third-person camera boom distance so InteractionRangeCm measures reach from the character.
	const float CameraToPawnDist = Pawn ? FMath::Max(0.0f, FVector::DotProduct(Pawn->GetActorLocation() - ViewLocation, ViewDir)) : 0.0f;
	const FVector TraceStart = ViewLocation + ViewDir * FMath::Max(0.0f, CameraToPawnDist - 40.0f);
	const FVector TraceEnd = ViewLocation + ViewDir * (CameraToPawnDist + InteractionRangeCm);
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CountyInteraction), true, Pawn);
	if (Pawn)
	{
		TArray<AActor*> AttachedActors;
		Pawn->GetAttachedActors(AttachedActors);
		QueryParams.AddIgnoredActors(AttachedActors);
	}

	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, QueryParams)
		&& IsInteractableTargetHit(Hit.GetActor(), Hit.GetComponent()))
	{
		OutTarget = Hit.GetActor();
		return true;
	}

	const FVector OverlapOrigin = Pawn ? Pawn->GetActorLocation() + FVector(0.0f, 0.0f, 45.0f) : TraceStart;
	TArray<FOverlapResult> Overlaps;
	const FCollisionObjectQueryParams ObjectQuery(FCollisionObjectQueryParams::AllDynamicObjects);
	if (GetWorld()->OverlapMultiByObjectType(
		Overlaps, OverlapOrigin, FQuat::Identity, ObjectQuery,
		FCollisionShape::MakeSphere(InteractionRangeCm), QueryParams))
	{
		AActor* BestActor = nullptr;
		float BestScore = MAX_flt;
		for (const FOverlapResult& Overlap : Overlaps)
		{
			AActor* Candidate = Overlap.GetActor();
			UPrimitiveComponent* CandidateComponent = Overlap.GetComponent();
			if (!IsInteractableTargetHit(Candidate, CandidateComponent))
			{
				continue;
			}
			const FVector CandidateLocation = CandidateComponent
				? CandidateComponent->GetComponentLocation()
				: Candidate->GetActorLocation();
			const float DistFromOrigin = FVector::Distance(OverlapOrigin, CandidateLocation);
			if (DistFromOrigin > InteractionRangeCm)
			{
				continue;
			}
			const FVector ToCandidate = (CandidateLocation - TraceStart).GetSafeNormal();
			const float AimDot = FVector::DotProduct(ViewDir, ToCandidate);
			if (AimDot < 0.50f && DistFromOrigin > 130.0f)
			{
				continue;
			}
			const float PerpDist = FMath::PointDistToLine(CandidateLocation, ViewDir, TraceStart);
			if (PerpDist > 95.0f && DistFromOrigin > 130.0f)
			{
				continue;
			}
			const float Score = PerpDist * 2.0f + DistFromOrigin * 0.25f;
			if (Score < BestScore)
			{
				BestScore = Score;
				BestActor = Candidate;
			}
		}
		if (BestActor)
		{
			OutTarget = BestActor;
			return true;
		}
	}

	return false;
}

bool UCountyInteractionComponent::FindNearbyVehicle(AActor*& OutVehicle) const
{
	OutVehicle = nullptr;
	const APlayerController* PlayerController = Cast<APlayerController>(GetOwner());
	const APawn* CurrentPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!PlayerController || !IsLivingActor(CurrentPawn))
	{
		return false;
	}

	if (CurrentPawn->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass()))
	{
		OutVehicle = const_cast<APawn*>(CurrentPawn);
		return true;
	}

	const ACharacter* Character = Cast<ACharacter>(CurrentPawn);
	if (!Character || !Character->GetClass()->ImplementsInterface(UCountyVehicleOccupantInterface::StaticClass()))
	{
		return false;
	}

	TArray<AActor*> Vehicles;
	UGameplayStatics::GetAllActorsWithInterface(GetWorld(), UCountyVehicleInterface::StaticClass(), Vehicles);
	const float MaximumDistanceSquared = FMath::Square(CountyGameplayContracts::Vehicle::DriverInteractionRangeCm);
	float NearestDistanceSquared = MaximumDistanceSquared;
	for (AActor* Vehicle : Vehicles)
	{
		if (!IsValid(Vehicle) || !CountyGameplayContracts::Vehicle::CanAcceptDriver(Vehicle, const_cast<ACharacter*>(Character)))
		{
			continue;
		}

		const float DistanceSquared = FVector::DistSquared(Character->GetActorLocation(), Vehicle->GetActorLocation());
		if (DistanceSquared < NearestDistanceSquared)
		{
			NearestDistanceSquared = DistanceSquared;
			OutVehicle = Vehicle;
		}
	}
	return IsValid(OutVehicle);
}

void UCountyInteractionComponent::SetFocus(AActor* NewTarget)
{
	const bool bFocusChanged = FocusedActor.Get() != NewTarget;
	if (bFocusChanged)
	{
		FocusedActor = NewTarget;
	}
	APlayerController* PlayerController = Cast<APlayerController>(GetOwner());
	AActor* Interactor = PlayerController ? PlayerController->GetPawn() : nullptr;
	FText NewPrompt = FText::GetEmpty();
	if (NewTarget && NewTarget->Implements<UCountyInteractable>())
	{
		NewPrompt = ICountyInteractable::Execute_GetInteractionPrompt(NewTarget, Interactor);
	}
	else if (NewTarget && NewTarget->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass()))
	{
		if (NewTarget == Interactor)
		{
			const float Speed = FMath::Abs(CountyGameplayContracts::Vehicle::GetForwardSpeedCmPerSecond(NewTarget));
			const float SafeTransitionSpeed = CountyGameplayContracts::Vehicle::GetSeatTransitionSpeedCmPerSecond(NewTarget);
			NewPrompt = Speed > SafeTransitionSpeed
				? FText::FromString(TEXT("E  Brake and exit vehicle"))
				: FText::FromString(TEXT("E  Exit vehicle"));
		}
		else
		{
			NewPrompt = FText::FromString(TEXT("E  Enter vehicle"));
		}
	}

	if (!bFocusChanged && CurrentPrompt.ToString() == NewPrompt.ToString())
	{
		return;
	}
	CurrentPrompt = NewPrompt;
	OnPromptChanged.Broadcast(CurrentPrompt, IsValid(NewTarget));
}

