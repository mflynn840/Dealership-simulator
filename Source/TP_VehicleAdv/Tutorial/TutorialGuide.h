// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Combat/CountyInteractable.h"
#include "CountySimCore/TutorialGraph.h"
#include "TutorialGuide.generated.h"

class UCountyInteractionComponent;
class UTutorialGuidePromptWidget;
class ATutorialGuideAIController;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCountyGuideStopReached, FName, StopAnchor, const FText&, GuideLine);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCountyGuideTourPaused, bool, bPaused);

/**
 * Alex Morgan, the county orientation guide. A world-present NPC that leads
 * the authored arrival tour. Speech is authored subtitle text only in this
 * slice: no microphone capture, no speech synthesis, no LLM dependency. Tour
 * progression derives from authoritative tutorial tour state; the guide never
 * mutates funds, inventory or permissions.
 */
UCLASS(Blueprintable)
class TP_VEHICLEADV_API ATutorialGuideCharacter : public ACharacter, public ICountyInteractable
{
	GENERATED_BODY()

public:
	ATutorialGuideCharacter();

	/** Interactive stop acknowledgement: the player reached the guide's stop. */
	UFUNCTION(BlueprintCallable, Category="Tutorial")
	void ConfirmGuidelineStop(FName StopAnchor);

	/** Pause/resume the guided tour. */
	UFUNCTION(BlueprintCallable, Category="Tutorial")
	void RegisterTourPause(bool bPauseRequested);

	UFUNCTION(BlueprintPure, Category="Tutorial")
	FText GetGuidelineSummary() const;

	UFUNCTION(BlueprintPure, Category="Tutorial")
	bool IsTourPaused() const { return bTourPaused; }

	UFUNCTION(BlueprintPure, Category="Tutorial")
	FName GetActiveStopAnchor() const;

	/** ICountyInteractable */
	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool Interact_Implementation(AActor* Interactor) override;

	UPROPERTY(BlueprintAssignable, Category="Tutorial|Events")
	FCountyGuideStopReached OnGuideStopReached;

	UPROPERTY(BlueprintAssignable, Category="Tutorial|Events")
	FCountyGuideTourPaused OnTourPaused;

	/** Read-only authored route anchors for tests and UI. */
	UFUNCTION(BlueprintPure, Category="Tutorial|Tour")
	const TArray<FName>& GetStopAnchors() const { return StopAnchors; }

	/** Interaction helper shared with the existing E-key flow. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UCountyInteractionComponent> InteractionComponent;

protected:
	virtual void BeginPlay() override;

	/** Authored short-route tour. Indices parallel county::sim stops. */
	UPROPERTY(EditDefaultsOnly, Category="Tutorial")
	TArray<FName> StopAnchors;

	/** Subtitle-only tour widget shown near the guide. */
	UPROPERTY(EditDefaultsOnly, Category="Tutorial|UI")
	TSubclassOf<UTutorialGuidePromptWidget> PromptWidgetClass;

private:
	TUniquePtr<county::sim::TutorialTourController> TourController;
	bool bTourPaused = false;

	UPROPERTY(Transient)
	TObjectPtr<UTutorialGuidePromptWidget> PromptWidget;

	UPROPERTY(Transient)
	TObjectPtr<ATutorialGuideAIController> GuideController;

	void AdvanceToStop(int32 StopIndex);
	void PublishStopLine(int32 StopIndex);
};
