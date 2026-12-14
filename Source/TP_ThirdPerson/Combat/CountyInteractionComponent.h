// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CountyInteractionComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCountyInteractionPromptChanged, const FText&, Prompt, bool, bVisible);

/** Small shared interaction trace used by the existing E binding on foot. */
UCLASS(ClassGroup=(County), BlueprintType, Blueprintable, meta=(BlueprintSpawnableComponent))
class TP_THIRDPERSON_API UCountyInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCountyInteractionComponent();

	UPROPERTY(BlueprintAssignable, Category="Interaction|Events")
	FCountyInteractionPromptChanged OnPromptChanged;

	UFUNCTION(BlueprintCallable, Category="Interaction")
	bool TryInteract();

	UFUNCTION(BlueprintPure, Category="Interaction")
	FText GetCurrentPrompt() const { return CurrentPrompt; }

	UFUNCTION(BlueprintPure, Category="Interaction")
	AActor* GetFocusedActor() const { return FocusedActor.Get(); }

	UFUNCTION(BlueprintPure, Category="Interaction")
	float GetInteractionRangeCm() const { return InteractionRangeCm; }

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UPROPERTY(EditDefaultsOnly, Category="Interaction", meta=(ClampMin="100.0", ClampMax="500.0"))
	float InteractionRangeCm = 250.0f;

	TWeakObjectPtr<AActor> FocusedActor;
	FText CurrentPrompt;

	UFUNCTION(Server, Reliable)
	void ServerInteract(AActor* RequestedTarget);

	bool TraceForInteractable(AActor*& OutTarget) const;
	bool FindNearbyVehicle(AActor*& OutVehicle) const;
	void SetFocus(AActor* NewTarget);
};

