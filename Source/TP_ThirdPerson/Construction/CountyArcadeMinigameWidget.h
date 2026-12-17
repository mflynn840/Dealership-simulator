// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CountyArcadeMinigameWidget.generated.h"

class UBorder;
class UButton;
class UTextBlock;

DECLARE_MULTICAST_DELEGATE_OneParam(FCountyArcadeSessionFinished, int32 /*FinalScore*/);

/**
 * Original playable Arcade Cabinet skill minigame ("County Dash Grid").
 * Charges a fixed admission session via BusinessOperations/CountyConstructionSubsystem;
 * score records only to the cabinet high-score table (never mints currency per BUS-17).
 */
UCLASS()
class TP_THIRDPERSON_API UCountyArcadeMinigameWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	FCountyArcadeSessionFinished OnFinished;

	void StartSession(const FString& InPlotId, int32 InPreviousHighScore);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	void BuildUI();
	void RefreshGridVisuals();
	void MovePlayerLane(int32 Delta);
	void FinishGame();

	UFUNCTION()
	void OnLeftClicked();

	UFUNCTION()
	void OnRightClicked();

	UFUNCTION()
	void OnCloseClicked();

	static constexpr int32 NumCols = 5;
	static constexpr int32 NumRows = 5;

	FString PlotId;
	int32 HighScore = 0;
	int32 Score = 0;
	int32 Lives = 3;
	int32 PlayerLane = 2;
	float SessionTimeLeft = 20.0f;
	float TickAccum = 0.0f;
	bool bSessionEnded = false;

	// 0 = empty, 1 = star (+100 pts), 2 = hazard (-1 life)
	TArray<int32> GridCells;

	UPROPERTY()
	TObjectPtr<UTextBlock> HeaderText;

	UPROPERTY()
	TObjectPtr<UTextBlock> StatusText;

	UPROPERTY()
	TArray<TObjectPtr<UBorder>> CellBorders;

	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> CellLabels;
};
