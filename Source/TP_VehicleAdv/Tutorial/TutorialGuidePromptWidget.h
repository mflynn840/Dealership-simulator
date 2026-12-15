// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TutorialGuidePromptWidget.generated.h"

/**
 * Subtitle-only guide presentation. Shows the guide's authored tour line and
 * the guideline summary. No text input, no microphone capture, no audio: the
 * tour completes through world interaction and the pause/resume binding.
 */
UCLASS(Abstract)
class TP_VEHICLEADV_API UTutorialGuidePromptWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Shows an authored guide line as a subtitle. */
	UFUNCTION(BlueprintImplementableEvent, Category="Tutorial")
	void ShowGuideLine(const FText& GuideLine);

	/** Shows the one-line tour progress summary. */
	UFUNCTION(BlueprintImplementableEvent, Category="Tutorial")
	void ShowGuidelineSummary(const FText& Summary);

	/** Shows or hides the tour-paused notice. */
	UFUNCTION(BlueprintImplementableEvent, Category="Tutorial")
	void ShowPausedNotice(bool bPaused);
};
