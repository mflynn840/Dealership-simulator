// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CountySimCore/Bank.h"
#include "CountySimCore/BusinessOperations.h"
#include "CountySimCore/Construction.h"
#include "CountySimCore/CountyDomains.h"
#include "CountySimCore/Dealership.h"
#include "Construction/CountyConstructionTypes.h"
#include "Construction/CountyMarketplaceTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include <memory>
#include "CountyConstructionSubsystem.generated.h"

class ACountyBuildModuleActor;
class ACountyBuildPlot;
class ACountyBusinessCounter;
class ACountyBusinessMentorNPC;
class ACountyCustomerNPC;
class ACountyDealershipShowroom;
class ACountyDeliveryTruck;
class ACountyPlacedMachine;
class ACountyTrainingRange;
class APlayerController;
class UCountyArcadeMinigameWidget;
class UCountyWorldSaveGame;

DECLARE_MULTICAST_DELEGATE_ThreeParams(FCountyVehiclePurchasedDelegate, const FCountyDealershipCarSpec& /*Spec*/, const FVector& /*SpawnLoc*/, const FRotator& /*SpawnRot*/);

/**
 * Owns player $1,000,000 bank account, buyable $10k plots, covered delivery bay upgrades,
 * BuildMart truck dispatches, multi-stage construction, functional machines & blueprints.
 */
UCLASS()
class TP_THIRDPERSON_API UCountyConstructionSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	// ---- Bank / Economy ($1,000,000 Start, $10,000 Plots) ----------------
	double GetSimulationSeconds() const;
	int64 GetPlayerBalanceCents() const;
	FString GetFormattedBalance() const;
	bool DebitPlayer(int64 AmountCents, const FString& Reason);
	void CreditPlayerRevenue(int64 AmountCents, const FString& Reason);
	const TArray<FString>& GetTransactionLog() const { return TransactionLog; }
	FString GetLastStatusBanner() const { return LastStatusBanner; }

	// ---- Plots & Delivery Bays --------------------------------------------
	bool PurchasePlot(const FString& PlotId);
	bool PurchasePlotAsBusiness(const FString& PlotId, ECountyBusinessType BusinessType);
	bool SetPlotPendingBusinessType(const FString& PlotId, ECountyBusinessType BusinessType);
	bool SetPlotBusinessType(const FString& PlotId, ECountyBusinessType BusinessType);
	bool UpgradeDeliveryBay(const FString& PlotId);
	const TArray<FCountyPlotState>& GetPlots() const { return Plots; }
	const FCountyPlotState* FindPlotById(const FString& PlotId) const;
	FString FindPlotAtLocation(const FVector& WorldPos) const;
	FString GetFirstOwnedPlotId() const;

	// ---- Businesses & Gameplay Loops (BUS-01 .. BUS-19) -------------------
	static FString GetBusinessDisplayName(ECountyBusinessType Type);
	static FString GetBusinessCategoryName(ECountyBusinessType Type);
	static FString GetBusinessMentorOverview(ECountyBusinessType Type);
	static FString GetBusinessLoopStepLabel(ECountyBusinessType Type, int32 StepIndex, int64& OutCostCents, int64& OutRewardCents);
	static FString GetBusinessSignatureDetails(ECountyBusinessType Type);

	bool ToggleBusinessOpen(const FString& PlotId);
	bool AdjustBusinessPriceMultiplier(const FString& PlotId, float Delta);
	bool UpgradeBusinessTier(const FString& PlotId);
	bool RunBusinessMarketingCampaign(const FString& PlotId);
	bool ToggleBusinessAutoRestock(const FString& PlotId);
	int32 GetPlotMachineSynergyBonusPercent(const FString& PlotId) const;
	bool AdvanceBusinessLoopStep(const FString& PlotId, bool bManualPlayerAction,
		TOptional<ECountyMachineKind> AtMachine = {});
	bool GetBusinessMachinePrompt(const FString& PlotId, ECountyMachineKind Kind, FText& OutPrompt) const;
	bool SummonBusinessMentor(const FString& PlotId, bool bStartTour = true);
	FString GetActiveMentorSubtitle() const;

	// ---- Company Wallets, Permissions & Customer Simulation ---------------
	bool DepositToCompanyWallet(const FString& PlotId, int64 AmountCents);
	bool WithdrawFromCompanyWallet(const FString& PlotId, int64 AmountCents, bool bRequesterIsOwner = true);
	bool PromoteEmployeeToManager(const FString& EmployeeId);
	void NotifyCustomerAbandoned(const FString& PlotId);
	int32 GetActiveCustomerCount() const;

	// ---- Specialized Business Workflows (Gas, Repair, Landlord/RE, Contractor, Clinic, Arcade, Warehouse, Policy/Public) ----
	bool DeliverFuelTanker(const FString& PlotId, int64 Liters);
	bool DispenseFuelToVehicle(const FString& PlotId, int64 RequestedLiters, bool bStopEarlyHalfFill = false);
	bool SignRentalLease(const FString& PlotId, const FString& TenantName, int64 RentCents, int64 DepositCents);
	bool CollectScheduledRent(const FString& PlotId, int64 PeriodIndex);
	bool CompleteRentalMaintenance(const FString& PlotId);
	bool ListPropertyOnBrokerage(const FString& PlotId, int64 AskingPriceCents, int32 CommissionBps = 500);
	bool ClosePropertyBrokerageSale(const FString& PlotId, const FString& BuyerName);
	bool AcceptConstructionBid(const FString& PlotId, const FString& PlanId, int64 MilestonePayoutCents);
	bool RunContractorCodeInspection(const FString& PlotId, bool bPassInspection);
	bool CompleteContractorMilestone(const FString& PlotId);
	bool CompleteClinicVisit(const FString& PlotId, AActor* PatientActor, bool bConsentGranted, bool bUsePublicCoverage);
	bool OpenArcadeCabinetGame(const FString& PlotId, APlayerController* PC);
	void RecordArcadeScore(const FString& PlotId, int32 Score);
	bool CreateAndCompleteVehicleRepair(const FString& PlotId, const FString& ServiceName, bool bWarrantyCovered);
	bool ReceiveWarehouseStock(const FString& ItemId, int32 Quantity);
	bool DispatchWarehouseManifest(const FString& DestPlotId, const FString& ItemId, int32 Quantity);
	bool OriginateBusinessLoan(int64 PrincipalCents, int32 RateBps = 500);
	bool RepayBusinessLoan(const FString& LoanId, int64 AmountCents);
	bool RunPublicServiceAction(const FString& AgencyKind, const FString& SubjectPlotId, bool bIndependentReview = true);
	bool RunOptInScenarioAction(bool bIsCrisisResponse, bool bOptedIn);
	void SetWorldPolicy(const FCountyWorldPolicyState& NewPolicy);
	const FCountyWorldPolicyState& GetWorldPolicy() const { return WorldPolicy; }
	const TArray<FCountyBankLoanView>& GetActiveLoans() const { return ActiveLoans; }
	const TArray<FCountyRepairTicketView>& GetRepairTickets() const { return RepairTickets; }
	const TArray<FCountyAgencyCaseView>& GetAgencyCases() const { return AgencyCases; }
	const TMap<FString, int32>& GetWarehouseBins() const { return WarehouseBins; }

	// ---- Durable World Save & Load ----------------------------------------
	bool SaveCountyWorld(const FString& SlotName = TEXT("CountyWorldState"));
	bool LoadCountyWorld(const FString& SlotName = TEXT("CountyWorldState"));
	bool CaptureCountyWorld(UCountyWorldSaveGame& Save) const;
	bool RestoreCountyWorld(const UCountyWorldSaveGame& Save);
	bool IsWorldPopulated() const { return bWorldPopulated; }

	// ---- NPC-Run Town Businesses (Active Whenever Player Owns 0 Sites of That Type) ----
	void SyncNpcTownFirmsWithPlayerOwnership();
	void StepNpcTownFirms(float SimSeconds = 5.0f);
	bool FulfillNpcFirmSupplyContract(const FString& FirmId);
	FString GetNpcFirmSupplyPrompt(const FCountyNpcTownFirm& Firm) const;
	FString GetBusinessOrderSummary(const FString& PlotId) const;
	const TArray<FCountyNpcTownFirm>& GetNpcTownFirms() const { return NpcTownFirms; }

	// ---- Employee Roles & HR Phone App (All 24 Roles) ---------------------
	static FString GetEmployeeRoleDisplayName(ECountyEmployeeRole Role);
	static FString GetEmployeeRankDisplayName(ECountyEmployeeRank Rank);
	static int64 GetBaseHourlyWageForRoleCents(ECountyEmployeeRole Role, ECountyEmployeeRank Rank);

	const TArray<FCountyEmployeeRecord>& GetHiredEmployees() const { return HiredEmployees; }
	const TArray<FCountyEmployeeRecord>& GetCandidatePool() const { return CandidatePool; }
	void RefreshCandidatePool();
	bool HireEmployee(const FString& CandidateId, const FString& PlotId);
	bool HireEmployeeByRole(ECountyEmployeeRole Role, const FString& PlotId);
	bool FireEmployee(const FString& EmployeeId);
	bool PraiseEmployee(const FString& EmployeeId);
	bool PromoteEmployee(const FString& EmployeeId);
	bool DemoteEmployee(const FString& EmployeeId);
	bool AdjustEmployeeWage(const FString& EmployeeId, int64 DeltaCents);
	bool MatchEmployeeFairWage(const FString& EmployeeId);
	void StepEmployeeMoraleAndPayroll(float SimHours = 1.0f);

	static void PlayCountySFX(UWorld* World, const TCHAR* AssetPath, const FVector& WorldLoc = FVector::ZeroVector, float Volume = 0.7f);

	// ---- Car Dealership (10+ Cars) & Full Product Catalog (ITEM_CATALOG) --
	FCountyVehiclePurchasedDelegate OnVehiclePurchaseSpawnRequested;

	const TArray<FCountyDealershipCarSpec>& GetDealershipCatalog() const { return DealershipCars; }
	const TArray<FCountyCatalogItemSpec>& GetFullProductCatalog() const { return ProductCatalog; }
	const TMap<FString, int32>& GetOwnedCatalogInventory() const { return PlayerCatalogStock; }
	const TArray<FString>& GetOwnedVehicleIds() const { return OwnedVehicleIds; }

	bool PurchaseDealershipVehicle(const FString& CarId);
	bool ConfirmPurchasedVehicleDelivery(const FGuid& InstanceId, APawn* DeliveredPawn = nullptr);
	void TrackDealerTestDrive(const FGuid& InstanceId, const APawn* DrivenPawn, float DeltaSeconds);
	const county::sim::DealerVehicle* FindPurchasedVehicle(const FGuid& InstanceId) const;
	bool PurchaseCatalogItem(const FString& ItemId, int32 Quantity, const FString& OptionalPlotId = FString());
	FVector GetDealershipDeliveryPadLocation() const;

	FCountyMarketplaceQuote QuoteMarketplacePurchase(const APlayerController* Requester,
		const FCountyMarketplaceRequest& Request) const;
	FCountyMarketplaceReceipt CheckoutMarketplacePurchase(APlayerController* Requester,
		const FCountyMarketplaceRequest& Request, int64 ExpectedTotalCents, FGuid CheckoutId);
	const TMap<FGuid, FCountyMarketplaceCompletedOrder>& GetMarketplaceOrderHistory() const { return MarketplaceOrders; }
	static bool IsMarketplaceDeliveryMaterial(const FString& ItemId);

	// ---- BuildMart Phone Store & Truck Dispatch ---------------------------
	static int64 GetMaterialUnitPriceCents(ECountyMaterialType Type);
	static FString GetMaterialDisplayName(ECountyMaterialType Type);
	static FCountyMaterialCost GetPieceMaterialCost(ECountyBuildPieceKind Kind);
	static FString GetPieceDisplayName(ECountyBuildPieceKind Kind);
	static FString GetFinishDisplayName(ECountyBuildFinishStyle Style);

	bool OrderMaterialsAndEquipment(
		const FString& PlotId,
		const FCountyMaterialCost& Materials,
		const TArray<ECountyMachineKind>& Machines);

	void UpdateDeliveryOrderProgress(const FString& OrderId, float ProgressAlpha);
	void CompleteDeliveryOrder(const FString& OrderId);
	const TArray<FCountyDeliveryOrder>& GetActiveAndRecentOrders() const { return Orders; }

	// ---- Detailed Build Mode (Ghost, Snap, Framing, Machines, Blueprints) -
	void ToggleBuildMode(APlayerController* PC);
	bool IsBuildModeActive() const { return bBuildModeActive; }
	void SetBuildModeActive(bool bActive, APlayerController* PC);

	void SelectPieceKind(ECountyBuildPieceKind Kind);
	void SelectMachineKind(ECountyMachineKind Kind);
	void SetPlacingMachineMode(bool bMachineMode);
	void RotateGhost(int32 StepDegrees);
	void StepFloorLevel(int32 Delta);
	void CycleFinishStyle();
	void SetFinishStyle(ECountyBuildFinishStyle Style);

	ECountyBuildPieceKind GetSelectedPieceKind() const { return SelectedPieceKind; }
	ECountyMachineKind GetSelectedMachineKind() const { return SelectedMachineKind; }
	ECountyBuildFinishStyle GetSelectedFinishStyle() const { return SelectedFinishStyle; }
	bool IsPlacingMachine() const { return bPlacingMachine; }
	int32 GetCurrentFloorLevel() const { return CurrentFloorLevel; }
	int32 GetCurrentRotationDeg() const { return CurrentRotationDeg; }
	FString GetGhostReason() const { return LastGhostReason; }
	bool IsGhostValid() const { return bLastGhostValid; }
	FString GetActiveBuildPlotId() const { return ActiveBuildPlotId; }

	bool TryPlaceAtGhost(APlayerController* PC);
	bool TryUpgradeAimedModule(APlayerController* PC);
	bool TryDemolishAimedModule(APlayerController* PC);
	bool UpgradeOrCustomizeModule(ACountyBuildModuleActor* Module);

	// Direct programmatic placement (used by Blueprints & Automation tests)
	bool PlaceModuleOnPlot(
		const FString& PlotId,
		ECountyBuildPieceKind Kind,
		int32 GridX,
		int32 GridY,
		int32 FloorLevel,
		int32 RotationDeg,
		ECountyBuildFinishStyle Finish,
		FString& OutReason);

	bool PlaceMachineOnPlot(
		const FString& PlotId,
		ECountyMachineKind Kind,
		const FVector& WorldPos,
		float YawDeg,
		FString& OutReason);

	// ---- Blueprints (CON-04) ----------------------------------------------
	const TArray<FCountyBuildingTemplate>& GetBlueprints() const { return Blueprints; }
	bool SavePlotAsBlueprint(const FString& PlotId, const FString& Name);
	bool ApplyBlueprintToPlot(const FString& PlotId, const FString& TemplateId, FString& OutReason);
	static FCountyMaterialCost ComputeTemplateMaterialCost(const FCountyBuildingTemplate& Template);

	// ---- Utilities & Illicit Op Risk --------------------------------------
	bool CheckPlotHasUtilitiesForMachine(const FString& PlotId, ECountyMachineKind Kind) const;
	void HandleIllicitMachineCycleCompleted(const FString& PlotId, const FVector& WorldLoc);

	// ---- Minimap Queries --------------------------------------------------
	FVector GetTownHallArmoryLocation() const;
	TArray<FVector> GetActiveDeliveryTruckLocations() const;

private:
	void InitStarterPlots();
	void InitStarterBlueprints();
	void InitExtendedBusinessTemplates();
	void InitNpcTownFirms();
	void SpawnWorldPropsAndDoors(UWorld& InWorld);
	void SpawnBusinessEntitiesForPlot(FCountyPlotState& Plot);
	void TickBusinessesAndEmployees(float DeltaTime);
	void RefreshGhostTransformAndValidity(APlayerController* PC);
	void DestroyGhostActors();
	void PostBanner(const FString& Text);
	bool ValidateModuleSupport(const FCountyPlotState& Plot, ECountyBuildPieceKind Kind, int32 GX, int32 GY, int32 FloorLevel) const;
	bool ValidateModuleOverlap(const FCountyPlotState& Plot, ECountyBuildPieceKind Kind, int32 GX, int32 GY, int32 FloorLevel) const;
	FCountyPlotState* FindPlotMutable(const FString& PlotId);

	bool AdvanceDealerLot(FCountyPlotState& Plot, bool bManualPlayerAction);
	bool AdvanceStockedBusiness(FCountyPlotState& Plot, county::sim::BusinessActivity Activity,
		bool bManualPlayerAction, TOptional<ECountyMachineKind> AtMachine);
	bool AdvanceSpecializedBusiness(FCountyPlotState& Plot, bool bManualPlayerAction,
		TOptional<ECountyMachineKind> AtMachine);
	void StepCustomerSimulation(float DeltaTime);
	void EnsurePlotDomainInitialized(FCountyPlotState& Plot);
	bool CanUseMarketplace(const APlayerController* Requester) const;
	bool ValidateBuildMartOrder(const FString& PlotId, const FCountyMaterialCost& Materials,
		const TArray<ECountyMachineKind>& Machines, int64& OutTotal, FString& OutError) const;
	bool ValidateCatalogStockPurchase(const FCountyCatalogItemSpec& Item, int32 Quantity, FString& OutError) const;
	void SpawnDeliveryTruck(const FCountyDeliveryOrder& Order, const FCountyPlotState& Plot);

	county::sim::Bank Bank;
	std::unique_ptr<county::sim::BusinessOperations> BusinessOperations;
	std::unique_ptr<county::sim::CountyDomains> CountyDomains;
	std::unique_ptr<county::sim::Dealership> PurchasedVehicles;
	std::unique_ptr<county::sim::ConstructionRegistry> Construction;
	county::sim::EntityId PlayerOwnerId;
	county::sim::EntityId PlayerWalletId;
	county::sim::EntityId TreasuryWalletId;
	county::sim::EntityId DomainEscrowWalletId;
	county::sim::EntityId DomainPublicWalletId;
	county::sim::EntityId DomainLenderWalletId;
	county::sim::EntityId DomainWarrantyWalletId;
	county::sim::SimTime CurrentSimTime() const;
	double SimulationOffsetSeconds = 0.0;
	uint64 CommandCounter = 1;
	uint64 EmployeeCounter = 1;

	TArray<FCountyPlotState> Plots;
	TArray<FCountyDeliveryOrder> Orders;
	TMap<FGuid, FCountyMarketplaceCompletedOrder> MarketplaceOrders;
	TArray<FCountyBuildingTemplate> Blueprints;
	TArray<FCountyEmployeeRecord> CandidatePool;
	TArray<FCountyEmployeeRecord> HiredEmployees;
	TArray<FCountyDealershipCarSpec> DealershipCars;
	TArray<FCountyCatalogItemSpec> ProductCatalog;
	TArray<FCountyNpcTownFirm> NpcTownFirms;
	TMap<FString, int32> PlayerCatalogStock;
	TArray<FString> OwnedVehicleIds;
	TArray<FString> TransactionLog;
	FCountyWorldPolicyState WorldPolicy;
	TArray<FCountyBankLoanView> ActiveLoans;
	TArray<FCountyRepairTicketView> RepairTickets;
	TArray<FCountyAgencyCaseView> AgencyCases;
	TMap<FString, int32> WarehouseBins;

	void InitDealershipAndProductCatalog();
	void SpawnDealershipShowroom(UWorld& InWorld);

	UPROPERTY(Transient)
	TObjectPtr<ACountyDealershipShowroom> DealershipShowroomActor;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ACountyCustomerNPC>> ActiveCustomers;

	UPROPERTY(Transient)
	TObjectPtr<UCountyArcadeMinigameWidget> ActiveArcadeWidget;

	float EmployeePayrollAccum = 0.0f;
	float NpcTownSimAccum = 0.0f;
	float CustomerSpawnAccum = 0.0f;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ACountyDeliveryTruck>> ActiveTrucks;

	UPROPERTY(Transient)
	TObjectPtr<ACountyBuildModuleActor> GhostModuleActor;

	UPROPERTY(Transient)
	TObjectPtr<ACountyPlacedMachine> GhostMachineActor;

	UPROPERTY(Transient)
	TObjectPtr<ACountyTrainingRange> TownHallArmoryActor;

	bool bWorldPopulated = false;
	bool bBuildModeActive = false;
	bool bPlacingMachine = false;
	bool bLastGhostValid = false;
	ECountyBuildPieceKind SelectedPieceKind = ECountyBuildPieceKind::Foundation;
	ECountyMachineKind SelectedMachineKind = ECountyMachineKind::UtilityPanel;
	ECountyBuildFinishStyle SelectedFinishStyle = ECountyBuildFinishStyle::ClassicPlaster;
	int32 CurrentFloorLevel = 0;
	int32 CurrentRotationDeg = 0;
	int32 GhostGridX = 0;
	int32 GhostGridY = 0;
	FVector GhostMachineWorld = FVector::ZeroVector;
	FString ActiveBuildPlotId;
	FString LastGhostReason;
	FString LastStatusBanner;
	float BannerTimer = 0.0f;
};
