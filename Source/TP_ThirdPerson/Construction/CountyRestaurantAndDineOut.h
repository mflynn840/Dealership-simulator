// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Combat/CountyInteractable.h"
#include "GameFramework/Actor.h"
#include "CountyRestaurantAndDineOut.generated.h"

class UBoxComponent;
class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

UENUM(BlueprintType)
enum class ECountyRestaurantRole : uint8
{
	Owner,
	Hostess,
	Waiter,
	Chef
};

UENUM(BlueprintType)
enum class ECountyRestaurantMenuTier : uint8
{
	DinerClassics,
	Steakhouse,
	ArtisanBistro,
	ChefsTasting
};

UENUM(BlueprintType)
enum class ECountyRestaurantTableStatus : uint8
{
	Clean,
	Seated,
	Ordered,
	FoodReady,
	Dirty
};

/** Persistent snapshot of a single dining booth/table module (decoupled from CountyDurableStore). */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyRestaurantTableRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	int32 TableNumber = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	int32 Seats = 4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	ECountyRestaurantTableStatus Status = ECountyRestaurantTableStatus::Clean;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	int32 PartySize = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	int32 DishQuality = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	int32 OrderValueCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	float Satisfaction = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	FString ActiveDish;
};

/** Kitchen inventory split across four perishable categories with spoilage risk tracking. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyRestaurantSupplyStock
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	int32 Produce = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	int32 Protein = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	int32 Dairy = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	int32 Beverage = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	int32 SpoilageRiskPercent = 8;

	int32 GetTotalUnits() const { return Produce + Protein + Dairy + Beverage; }
	bool CanCookDish() const { return Produce > 0 && Protein > 0 && Dairy > 0 && Beverage > 0; }
};

/** Balancing profile for each restaurant menu tier. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyRestaurantMenuSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	ECountyRestaurantMenuTier Tier = ECountyRestaurantMenuTier::DinerClassics;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	FString TierName = TEXT("DinerClassics");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	int32 BaseQuality = 68;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	float PrepTimeSeconds = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	float TierPriceMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	float SatisfactionImpact = 0.04f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	int64 BasePlatePriceCents = 2400;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	FString SignatureDish = TEXT("Blue-Plate Pot Roast");
};

/**
 * Physical, modular "Sims Dine Out"-style Enterprise Diner & Kitchen actor.
 * Supports expanding 2 -> 10 dining booths/tables, four menu tiers, perishable food stock
 * with spoilage risk, and full Hostess / Waiter / Chef / Bus / Owner gameplay loops scaled
 * by player Charm, Intelligence, and Dexterity stats.
 */
UCLASS()
class TP_THIRDPERSON_API ACountyRestaurantBuilding : public AActor, public ICountyInteractable
{
	GENERATED_BODY()

public:
	ACountyRestaurantBuilding();
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category="Restaurant")
	bool OrderFoodSupplies(int32 CrateCount = 1);

	UFUNCTION(BlueprintCallable, Category="Restaurant")
	bool SetMenuTier(const FString& NewTier);

	UFUNCTION(BlueprintCallable, Category="Restaurant")
	bool SetPriceMultiplier(float Mult);

	UFUNCTION(BlueprintCallable, Category="Restaurant")
	bool ExpandAddTable();

	UFUNCTION(BlueprintCallable, Category="Restaurant")
	bool SeatWaitingGuest();

	UFUNCTION(BlueprintCallable, Category="Restaurant")
	bool TakeGuestOrder();

	UFUNCTION(BlueprintCallable, Category="Restaurant")
	bool CookNextTicket();

	UFUNCTION(BlueprintCallable, Category="Restaurant")
	bool ServeHotPlate();

	UFUNCTION(BlueprintCallable, Category="Restaurant")
	bool ClearDirtyTable();

	UFUNCTION(BlueprintCallable, Category="Restaurant")
	int32 ApplySpoilageCheck();

	UFUNCTION(BlueprintCallable, Category="Restaurant")
	void SetActiveRole(ECountyRestaurantRole NewRole);

	UFUNCTION(BlueprintPure, Category="Restaurant")
	TArray<FCountyRestaurantTableRecord> GetTableRecords() const { return Tables; }

	UFUNCTION(BlueprintCallable, Category="Restaurant")
	void ApplyTableRecords(const TArray<FCountyRestaurantTableRecord>& InTables);

	UFUNCTION(BlueprintPure, Category="Restaurant")
	int32 GetTableCount() const { return Tables.Num(); }

	UFUNCTION(BlueprintPure, Category="Restaurant")
	int32 GetTotalSupplies() const { return Supplies.GetTotalUnits(); }

	UFUNCTION(BlueprintPure, Category="Restaurant")
	FCountyRestaurantSupplyStock GetSupplyStock() const { return Supplies; }

	UFUNCTION(BlueprintPure, Category="Restaurant")
	FString GetMenuTierName() const;

	UFUNCTION(BlueprintPure, Category="Restaurant")
	ECountyRestaurantMenuTier GetMenuTier() const { return ActiveMenuTier; }

	UFUNCTION(BlueprintPure, Category="Restaurant")
	float GetPriceMultiplier() const { return PriceMultiplier; }

	UFUNCTION(BlueprintPure, Category="Restaurant")
	float GetCleanlinessScore() const { return CleanlinessScore; }

	UFUNCTION(BlueprintPure, Category="Restaurant")
	float GetAverageSatisfaction() const { return AverageSatisfaction; }

	UFUNCTION(BlueprintPure, Category="Restaurant")
	ECountyRestaurantRole GetActiveRole() const { return ActiveRole; }

	UFUNCTION(BlueprintPure, Category="Restaurant")
	int32 GetMealsServedTotal() const { return MealsServedTotal; }

	UFUNCTION(BlueprintPure, Category="Restaurant")
	static FCountyRestaurantMenuSpec GetMenuSpecForTier(ECountyRestaurantMenuTier Tier);

	UFUNCTION(BlueprintPure, Category="Restaurant")
	static bool ParseMenuTier(const FString& TierName, ECountyRestaurantMenuTier& OutTier);

	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool Interact_Implementation(AActor* Interactor) override;

	static constexpr int32 MinTables = 2;
	static constexpr int32 MaxTables = 10;
	static constexpr int64 TableExpandCostCents = 450000;
	static constexpr int64 SupplyCrateCostCents = 18500;
	static constexpr int32 UnitsPerSupplyCrate = 6;
	static constexpr int32 MaxStoragePerCategory = 48;

private:
	void RebuildVisualModules();
	void RefreshSignText();
	void RecalculateSatisfactionAndHealth();
	void GetPlayerStatMultipliers(float& OutCharmMult, float& OutIntelMult, float& OutDexMult) const;
	FLinearColor StatusToColor(ECountyRestaurantTableStatus Status) const;
	FLinearColor MenuTierAccentColor(ECountyRestaurantMenuTier Tier) const;
	static FString StatusToLabel(ECountyRestaurantTableStatus Status);
	bool TryDebit(int64 AmountCents, const FString& Reason) const;
	void CreditRevenue(int64 AmountCents, const FString& Reason) const;
	void EnsureStarterTables();

	UPROPERTY(VisibleAnywhere, Category="Restaurant")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category="Restaurant")
	TObjectPtr<UBoxComponent> InteractVolume;

	UPROPERTY(VisibleAnywhere, Category="Restaurant")
	TObjectPtr<UTextRenderComponent> SignText;

	UPROPERTY(VisibleAnywhere, Category="Restaurant")
	TObjectPtr<UTextRenderComponent> StatusSignText;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> DynamicParts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextRenderComponent>> TableLabels;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> DynamicLights;

	UPROPERTY(EditAnywhere, Category="Restaurant")
	TArray<FCountyRestaurantTableRecord> Tables;

	UPROPERTY(EditAnywhere, Category="Restaurant")
	FCountyRestaurantSupplyStock Supplies;

	UPROPERTY(EditAnywhere, Category="Restaurant")
	ECountyRestaurantMenuTier ActiveMenuTier = ECountyRestaurantMenuTier::DinerClassics;

	UPROPERTY(EditAnywhere, Category="Restaurant")
	ECountyRestaurantRole ActiveRole = ECountyRestaurantRole::Owner;

	UPROPERTY(EditAnywhere, Category="Restaurant")
	float PriceMultiplier = 1.0f;

	UPROPERTY(VisibleAnywhere, Category="Restaurant")
	float CleanlinessScore = 0.88f;

	UPROPERTY(VisibleAnywhere, Category="Restaurant")
	float AverageSatisfaction = 0.84f;

	UPROPERTY(VisibleAnywhere, Category="Restaurant")
	int32 MealsServedTotal = 0;

	UPROPERTY(VisibleAnywhere, Category="Restaurant")
	int32 TicketsSinceSpoilageCheck = 0;
};
