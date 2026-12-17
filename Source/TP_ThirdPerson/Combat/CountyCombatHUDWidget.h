// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CountyCombatHUDWidget.generated.h"

class UBorder;
class UCountyBuildModeWidget;
class UCountyHealthComponent;
class UCountyMinimapWidget;
class UCountyPhoneWidget;
class UProgressBar;
class UTextBlock;

/** Compact runtime HUD for the shooting-range prototype. */
UCLASS()
class TP_THIRDPERSON_API UCountyCombatHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Keeps the on-foot health readout bound while the controller possesses a vehicle. */
	void SetHealthSource(UCountyHealthComponent* InHealthSource);
	void ToggleFullMap();
	bool IsFullMapOpen() const;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> HealthBar;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HealthText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SavingText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> AmmoText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ReticleText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> InteractionText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ObstructionText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HitMarkerText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> WantedText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ObjectiveText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> RadioStatusText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleTopText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleMainText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleSubText;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> TitleBackdrop;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> TopLetterboxBar;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> BottomLetterboxBar;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> BalanceText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> BannerToastText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HotkeysHintText;

	UPROPERTY(Transient)
	TObjectPtr<UCountyMinimapWidget> MinimapWidget;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> QuestObjectiveText;
	int32 QuestObjectiveRevision = INDEX_NONE;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> FuelBar;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> FuelText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SpeedLimitText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TrafficStopText;

	bool bFullMapOpen = false;

	float UpdateAccumulator = 0.0f;
	float HitMarkerRemainingSeconds = 0.0f;
	FDelegateHandle HitFeedbackHandle;
	TWeakObjectPtr<UCountyHealthComponent> BoundHealth;

	void BuildWidgetTree();
	void UpdateDisplayedState();
	void HandleHitFeedback(AActor* HitInstigator, int32 AppliedDamage, bool bKilled);
};
