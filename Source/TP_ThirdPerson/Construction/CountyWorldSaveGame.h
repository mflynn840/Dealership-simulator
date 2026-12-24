// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Character/CountyCharacterAppearanceComponent.h"
#include "Combat/CountyEquipmentSaveData.h"
#include "Construction/CountyConstructionTypes.h"
#include "Construction/CountyMarketplaceTypes.h"
#include "GameFramework/SaveGame.h"
#include "CountyWorldSaveGame.generated.h"

USTRUCT()
struct FCountySavedModuleRecord
{
	GENERATED_BODY()

	UPROPERTY()
	ECountyBuildPieceKind Kind = ECountyBuildPieceKind::Foundation;

	UPROPERTY()
	int32 GridX = 0;

	UPROPERTY()
	int32 GridY = 0;

	UPROPERTY()
	int32 FloorLevel = 0;

	UPROPERTY()
	int32 RotationDeg = 0;

	UPROPERTY()
	ECountyBuildFinishStyle Finish = ECountyBuildFinishStyle::ClassicPlaster;

	UPROPERTY()
	FString ModuleId;
};

USTRUCT()
struct FCountySavedMachineRecord
{
	GENERATED_BODY()

	UPROPERTY()
	ECountyMachineKind Kind = ECountyMachineKind::UtilityPanel;

	UPROPERTY()
	FVector WorldLocation = FVector::ZeroVector;

	UPROPERTY()
	float YawDeg = 0.0f;

	UPROPERTY()
	FGuid MachineId;

	UPROPERTY()
	bool bCycleRunning = false;

	UPROPERTY()
	float CycleProgress = 0.0f;

	UPROPERTY()
	int32 ReadyBatches = 0;
};

USTRUCT()
struct FCountySavedPlotRecord
{
	GENERATED_BODY()

	UPROPERTY()
	FString PlotId;

	UPROPERTY()
	bool bOwned = false;

	UPROPERTY()
	bool bDeliveryBayUpgraded = false;

	UPROPERTY()
	ECountyBusinessType PendingBusinessType = ECountyBusinessType::CarDealership;

	UPROPERTY()
	ECountyBusinessType BusinessType = ECountyBusinessType::CarDealership;

	UPROPERTY()
	FString CompanyName;

	UPROPERTY()
	bool bIsOpen = false;

	UPROPERTY()
	float PriceMultiplier = 1.0f;

	UPROPERTY()
	int32 LoopStepIndex = 0;

	UPROPERTY()
	int32 LoopsCompleted = 0;

	UPROPERTY()
	int32 Reputation = 60;

	UPROPERTY()
	int64 TotalRevenueCents = 0;

	UPROPERTY()
	int64 TotalPayrollCents = 0;

	UPROPERTY()
	int64 OperatingExpensesCents = 0;

	UPROPERTY()
	int32 UpgradeTier = 1;

	UPROPERTY()
	int32 QualityRating = 65;

	UPROPERTY()
	bool bAutoRestock = true;

	UPROPERTY()
	int64 CompanyWalletCents = 0;

	UPROPERTY()
	int64 FuelTankStockMl = 0;

	UPROPERTY()
	int64 FuelPricePerLiterCents = 150;

	UPROPERTY()
	bool bFuelReserveEnabled = true;

	UPROPERTY()
	bool bPropertyLeased = false;

	UPROPERTY()
	FString ActiveTenantName;

	UPROPERTY()
	int32 RentPeriodsCollected = 0;

	UPROPERTY()
	int32 MaintenanceRequestsOpen = 0;

	UPROPERTY()
	bool bListedForSale = false;

	UPROPERTY()
	int64 ListingAskingCents = 0;

	UPROPERTY()
	int32 ContractorMilestonesDone = 0;

	UPROPERTY()
	bool bContractorInspectionPassed = false;

	UPROPERTY()
	int32 ClinicSuppliesRemaining = 8;

	UPROPERTY()
	int32 ClinicVisitsCompleted = 0;

	UPROPERTY()
	int32 ArcadeHighScore = 0;

	UPROPERTY()
	int32 RepairOrdersCompleted = 0;

	UPROPERTY()
	FCountyMaterialCost MaterialStock;

	UPROPERTY()
	TMap<ECountyMachineKind, int32> MachineStock;

	UPROPERTY()
	TArray<FCountySavedModuleRecord> Modules;

	UPROPERTY()
	TArray<FCountySavedMachineRecord> Machines;
};

USTRUCT()
struct FCountySavedEmployeeRecord
{
	GENERATED_BODY()

	UPROPERTY()
	FString EmployeeId;

	UPROPERTY()
	FString FullName;

	UPROPERTY()
	ECountyEmployeeRole Role = ECountyEmployeeRole::Salesperson;

	UPROPERTY()
	ECountyEmployeeRank Rank = ECountyEmployeeRank::Trainee;

	UPROPERTY()
	FString AssignedPlotId;

	UPROPERTY()
	int64 HourlyWageCents = 2200;

	UPROPERTY()
	int64 ExpectedWageCents = 2200;

	UPROPERTY()
	int32 Skill = 35;

	UPROPERTY()
	int32 Happiness = 78;

	UPROPERTY()
	bool bIsManager = false;
};

/** Durable runtime SaveGame storing County economy, businesses, plots, staff, policy, loans, and quests. */
UCLASS()
class TP_THIRDPERSON_API UCountyWorldSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr const TCHAR* DefaultSlotName = TEXT("CountyWorldState");
	static constexpr int32 DefaultUserIndex = 0;

	static constexpr int32 CurrentSchemaVersion = 5;

	bool IsCompatible() const;
	bool MigrateToCurrentVersion();

	UPROPERTY()
	FDateTime SavedAtUtc;

	UPROPERTY()
	double PlaytimeSeconds = 0.0;

	UPROPERTY()
	FString CharacterName;

	UPROPERTY()
	FString Location;

	UPROPERTY()
	FString Mission;

	UPROPERTY()
	bool bHasPlayerSnapshot = false;

	UPROPERTY()
	FVector PlayerPosition = FVector::ZeroVector;

	UPROPERTY()
	FRotator PlayerRotation = FRotator::ZeroRotator;

	UPROPERTY()
	FRotator ControlRotation = FRotator::ZeroRotator;

	UPROPERTY()
	int32 PlayerHealth = 100;

	UPROPERTY()
	FCountyCharacterAppearance Appearance;

	UPROPERTY(SaveGame)
	bool bOpeningAppearanceConfirmed = false;

	UPROPERTY(SaveGame)
	bool bOpeningFilmPending = false;

	UPROPERTY(SaveGame)
	uint8 StartupMentorStage = 0;

	UPROPERTY()
	FCountySavedEquipment Equipment;

	UPROPERTY()
	bool bIntroCompleted = false;

	UPROPERTY()
	bool bIntroSkipped = false;

	UPROPERTY()
	bool bResidentRegistered = false;

	UPROPERTY()
	TArray<FName> DeceasedNpcIds;

	UPROPERTY()
	int32 SchemaVersion = 1;

	// Preserve the default for legacy archives that did not serialize the original opening balance.
	UPROPERTY()
	int64 PlayerBalanceCents = 100000000;

	/** Versioned wallet, journal and command receipt snapshot owned by CountySimCore. */
	UPROPERTY()
	TArray<uint8> BankLedger;

	/** Core jobs, stock, payroll, loans, contracts, and other county service records. */
	UPROPERTY()
	TArray<uint8> BusinessCheckpoint;

	/** Deterministic resident schedules, needs, identity, and health from CountySimCore. */
	UPROPERTY()
	TArray<uint8> PopulationCheckpoint;

	UPROPERTY()
	double SimulationSeconds = 0.0;


	UPROPERTY()
	TArray<FCountySavedPlotRecord> Plots;

	UPROPERTY()
	TArray<FCountySavedEmployeeRecord> Employees;

	UPROPERTY()
	TArray<FCountyDeliveryOrder> Orders;

	UPROPERTY()
	TMap<FGuid, FCountyMarketplaceCompletedOrder> MarketplaceOrderHistory;

	UPROPERTY()
	TArray<FCountyBuildingTemplate> CustomBlueprints;


	UPROPERTY()
	TMap<FString, int32> PlayerCatalogStock;

	UPROPERTY()
	TArray<FString> OwnedVehicleIds;

	UPROPERTY()
	TArray<FString> TransactionLog;

	UPROPERTY()
	FCountyWorldPolicyState WorldPolicy;

	UPROPERTY()
	TArray<FCountyBankLoanView> Loans;

	UPROPERTY()
	TMap<FString, int32> WarehouseBins;

	UPROPERTY()
	int32 QuestMainStep = 0;

	UPROPERTY()
	int32 QuestUnderworldStep = 0;

	UPROPERTY()
	FName QuestTracked;

	UPROPERTY()
	TMap<FName, int32> QuestSideProgress;

	UPROPERTY()
	TMap<FName, int32> CampaignChapterProgress;

	UPROPERTY()
	TMap<FName, int32> CampaignChoices;
};
