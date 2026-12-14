// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyInteractionComponent.h"

#include "Combat/CountyInteractable.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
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

void UCountyInteractionComponent::SetFocus(AActor* NewTarget)
{
	if (FocusedActor.Get() == NewTarget)
	{
		return;
	}
	FocusedActor = NewTarget;
	CurrentPrompt = NewTarget && NewTarget->Implements<UCountyInteractable>()
		? ICountyInteractable::Execute_GetInteractionPrompt(NewTarget, Cast<APlayerController>(GetOwner()) ? Cast<APlayerController>(GetOwner())->GetPawn() : nullptr)
		: FText::GetEmpty();
	OnPromptChanged.Broadcast(CurrentPrompt, IsValid(NewTarget));
}

