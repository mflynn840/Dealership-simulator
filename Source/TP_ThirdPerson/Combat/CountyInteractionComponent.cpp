// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyInteractionComponent.h"

#include "Combat/CountyInteractable.h"
#include "CountyGameplayContracts/CountyVehicleInterfaces.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"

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
	AActor* ValidatedTarget = nullptr;
	if (!IsValid(RequestedTarget) || !TraceForInteractable(ValidatedTarget) || ValidatedTarget != RequestedTarget)
	{
		return;
	}
	APlayerController* PlayerController = Cast<APlayerController>(GetOwner());
	AActor* Interactor = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (Interactor && ValidatedTarget->Implements<UCountyInteractable>())
	{
		ICountyInteractable::Execute_Interact(ValidatedTarget, Interactor);
	}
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
	const FVector End = ViewLocation + ViewRotation.Vector() * InteractionRangeCm;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CountyInteraction), true, PlayerController->GetPawn());
	FHitResult Hit;
	if (!GetWorld()->LineTraceSingleByChannel(Hit, ViewLocation, End, ECC_Visibility, QueryParams)
		|| !Hit.GetActor() || !Hit.GetActor()->Implements<UCountyInteractable>())
	{
		return false;
	}
	OutTarget = Hit.GetActor();
	return true;
}

bool UCountyInteractionComponent::FindNearbyVehicle(AActor*& OutVehicle) const
{
	OutVehicle = nullptr;
	const APlayerController* PlayerController = Cast<APlayerController>(GetOwner());
	const APawn* CurrentPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!PlayerController || !CurrentPawn)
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

