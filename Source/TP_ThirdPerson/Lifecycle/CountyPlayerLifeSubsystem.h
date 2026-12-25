// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Construction/CountyDurableStore.h"
#include "Subsystems/WorldSubsystem.h"
#include "CountyPlayerLifeSubsystem.generated.h"

class AActor;
class APlayerController;
class UButton;
class UTextBlock;

UENUM(BlueprintType)
enum class ECountyDeathPipelineStage : uint8
{
	Alive,
	ParamedicsEnRoute,
	Morgue,
	Funeral,
	DynastyChoice
};

/** Interactive 3-Roll Lawyer Inheritance RNG & Stats panel. */
UCLASS()
class TP_THIRDPERSON_API UCountyLawyerRollWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	FSimpleDelegate OnRollClicked;
	FSimpleDelegate OnAcceptClicked;
	void UpdateDisplay(const FCountyDynastyRecord& Record, const FString& RarityLabel);

protected:
	virtual void NativeOnInitialized() override;

private:
	UPROPERTY() TObjectPtr<UTextBlock> HeaderText;
	UPROPERTY() TObjectPtr<UTextBlock> RollSummaryText;
	UPROPERTY() TObjectPtr<UTextBlock> StatsText;
	UPROPERTY() TObjectPtr<UButton> RollButton;
	UPROPERTY() TObjectPtr<UTextBlock> RollButtonText;
	UPROPERTY() TObjectPtr<UButton> AcceptButton;

	UFUNCTION() void HandleRoll();
	UFUNCTION() void HandleAccept();
};

/** Post-Funeral Dynasty choice: keep old wealth as Heir or Reroll & redo intro. */
UCLASS()
class TP_THIRDPERSON_API UCountyDeathDynastyWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	FSimpleDelegate OnStayDynasty;
	FSimpleDelegate OnRerollBloodline;
	void UpdateDisplay(const FString& Title, const FString& Body, bool bShowChoices);

protected:
	virtual void NativeOnInitialized() override;

private:
	UPROPERTY() TObjectPtr<UTextBlock> TitleText;
	UPROPERTY() TObjectPtr<UTextBlock> BodyText;
	UPROPERTY() TObjectPtr<UButton> HeirButton;
	UPROPERTY() TObjectPtr<UButton> RerollButton;

	UFUNCTION() void HandleHeir();
	UFUNCTION() void HandleReroll();
};

/**
 * Owns player RPG stats (6), 3-roll Lawyer Office inheritance RNG,
 * and the Death -> Paramedics -> Morgue -> Funeral -> Dynasty/Reroll pipeline.
 */
UCLASS()
class TP_THIRDPERSON_API UCountyPlayerLifeSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	UFUNCTION(BlueprintPure, Category="Player|Dynasty")
	const FCountyDynastyRecord& GetDynasty() const { return Dynasty; }
	void SetDynastyForTesting(const FCountyDynastyRecord& InRecord) { Dynasty = InRecord; }

	UFUNCTION(BlueprintPure, Category="Player|Stats")
	float GetMeleeDamageMultiplier() const { return 0.75f + Dynasty.Stats.Strength * 0.08f; }

	UFUNCTION(BlueprintPure, Category="Player|Stats")
	float GetSalesTipMultiplier() const { return 0.80f + Dynasty.Stats.Charm * 0.07f; }

	UFUNCTION(BlueprintPure, Category="Player|Stats")
	float GetMechanicPayoutMultiplier() const { return 0.80f + Dynasty.Stats.Intelligence * 0.07f; }

	UFUNCTION(BlueprintPure, Category="Player|Stats")
	float GetParamedicReviveChance() const;

	UFUNCTION(BlueprintCallable, Category="Player|Lawyer")
	bool RollInheritance();

	UFUNCTION(BlueprintCallable, Category="Player|Lawyer")
	void ConfirmInheritance(APlayerController* PC = nullptr);

	UFUNCTION(BlueprintCallable, Category="Player|Lawyer")
	void OpenLawyerRollUI(APlayerController* PC);

	UFUNCTION(BlueprintCallable, Category="Player|Death")
	void TriggerPlayerDeathPipeline(APlayerController* PC, const FString& CauseOfDeath);

	UFUNCTION(BlueprintPure, Category="Player|Death")
	ECountyDeathPipelineStage GetDeathStage() const { return DeathStage; }

	UFUNCTION(BlueprintCallable, Category="Player|Dynasty")
	void ChooseStayInDynasty(APlayerController* PC);

	UFUNCTION(BlueprintCallable, Category="Player|Dynasty")
	void ChooseRerollBloodline(APlayerController* PC);

	static FString ComputeRarityLabel(int64 InheritanceCents, const FString& Business);
	static FString GetStartingMissionObjectiveForBusiness(const FString& Business);
	static FString GetStartingMissionSpeakerForBusiness(const FString& Business);
	static FString GetStartingMissionCallTextForBusiness(const FString& Business);

private:
	void SpawnAmbulanceAndParamedic(const FVector& NearLocation);
	void CleanupEmergencyActors();
	void AdvanceParamedicOutcome();
	void AdvanceToFuneral();
	void AdvanceToDynastyChoice();
	void PersistDynasty();

	FCountyDynastyRecord Dynasty;
	ECountyDeathPipelineStage DeathStage = ECountyDeathPipelineStage::Alive;
	TWeakObjectPtr<APlayerController> ActivePC;
	TWeakObjectPtr<AActor> AmbulanceProp;
	FTimerHandle PipelineTimer;

	UPROPERTY(Transient) TObjectPtr<UCountyLawyerRollWidget> LawyerWidget;
	UPROPERTY(Transient) TObjectPtr<UCountyDeathDynastyWidget> DeathWidget;
};
