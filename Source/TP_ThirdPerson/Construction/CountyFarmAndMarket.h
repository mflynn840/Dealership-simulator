// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Combat/CountyInteractable.h"
#include "GameFramework/Actor.h"
#include "CountyFarmAndMarket.generated.h"

class UBoxComponent;
class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/** Four county agricultural seasons controlling planting windows, weather, and festivals. */
UENUM(BlueprintType)
enum class ECountyFarmSeason : uint8
{
	Spring,
	Summer,
	Fall,
	Winter
};

/** Active player shift role on Greenvalley Farm & Farmers Market. */
UENUM(BlueprintType)
enum class ECountyFarmRole : uint8
{
	Farmer,
	Agronomist,
	RanchHand,
	MarketVendor,
	Manager,
	Owner
};

/** Fourteen supported crop varieties grown in modular farm plots. */
UENUM(BlueprintType)
enum class ECountyCropVariety : uint8
{
	SweetCorn,
	WinterWheat,
	Soybeans,
	Tomatoes,
	Strawberries,
	Apples,
	Pumpkins,
	Potatoes,
	Lavender,
	Sunflowers,
	Garlic,
	Blueberries,
	Alfalfa,
	Hay
};

/** Botanical crop families used for nitrogen fixation and rotation bonus calculation. */
UENUM(BlueprintType)
enum class ECountyCropFamily : uint8
{
	None,
	Grain,
	Legume,
	Nightshade,
	Berry,
	Orchard,
	Cucurbit,
	Aromatic,
	Oilseed,
	Allium,
	Forage
};

/** Lifecycle state machine for an individual crop plot. */
UENUM(BlueprintType)
enum class ECountyCropPlotState : uint8
{
	Empty,
	Tilled,
	Planted,
	Growing,
	Ready,
	Harvested,
	Resting,
	Blighted
};

/** Soil management and agronomic treatments applied to a crop plot. */
UENUM(BlueprintType)
enum class ECountySoilAction : uint8
{
	Irrigate,
	FertilizeSyntheticNPK,
	FertilizeOrganicCompost,
	ApplyLime,
	ManualWeedControl,
	OrganicPestTreatment,
	SyntheticPesticide,
	SowCoverCrop
};

/** Six livestock species managed in modular barn pens. */
UENUM(BlueprintType)
enum class ECountyLivestockSpecies : uint8
{
	Chickens,
	DairyCows,
	BeefCattle,
	Goats,
	Sheep,
	Honeybees
};

/** Unified agricultural product SKU enum spanning crops and livestock outputs. */
UENUM(BlueprintType)
enum class ECountyFarmProductType : uint8
{
	SweetCorn,
	WinterWheat,
	Soybeans,
	Tomatoes,
	Strawberries,
	Apples,
	Pumpkins,
	Potatoes,
	Lavender,
	Sunflowers,
	Garlic,
	Blueberries,
	Alfalfa,
	Hay,
	Eggs,
	Milk,
	Beef,
	GoatMilk,
	Wool,
	Honey,
	ManureCompost
};

/** Storage environment controlling spoilage rate and capacity. */
UENUM(BlueprintType)
enum class ECountyFarmStorageZone : uint8
{
	AmbientBarn,
	RootCellar,
	ColdStorage,
	GrainSilo,
	WalkInFreezer
};

/** Sales channel routing harvest & livestock output into the county economy. */
UENUM(BlueprintType)
enum class ECountyFarmBuyerChannel : uint8
{
	FarmersMarketStall,
	WholesaleRestaurant,
	WholesaleRetail,
	WholesaleGrocer,
	CSASubscription,
	LivestockAuction
};

/** Seeded weather events modifying daily GDD, rainfall, and stress. */
UENUM(BlueprintType)
enum class ECountyFarmWeatherEvent : uint8
{
	Clear,
	IdealSun,
	LightRain,
	HeavyStorm,
	Heatwave,
	LateFrost,
	Drought
};

/** Agronomic specification for each of the 14 crop varieties. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyCropSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	ECountyCropVariety Variety = ECountyCropVariety::SweetCorn;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	ECountyCropFamily Family = ECountyCropFamily::Grain;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	ECountyFarmProductType ProductType = ECountyFarmProductType::SweetCorn;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int64 SeedCostCents = 0;

	/** Growing Degree Days required from planting to harvest readiness. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float RequiredGDD = 180.0f;

	/** Bitmask using (1 << static_cast<uint8>(ECountyFarmSeason)). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 PlantingSeasonMask = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 BaseYieldUnits = 24;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 YieldVarianceUnits = 6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int64 BasePricePerUnitCents = 250;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 SpoilageDaysAmbient = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	ECountyFarmStorageZone IdealStorage = ECountyFarmStorageZone::ColdStorage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float IdealMoistureMin = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float IdealMoistureMax = 75.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float NitrogenDemand = 18.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float PhosphorusDemand = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float PotassiumDemand = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float IdealPHMin = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float IdealPHMax = 7.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 OrganicPremiumBps = 2500;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	bool bNitrogenFixer = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	bool bPerennial = false;

	bool CanPlantInSeason(ECountyFarmSeason Season) const
	{
		return (PlantingSeasonMask & (1 << static_cast<int32>(Season))) != 0;
	}
};

/** Soil chemistry, biology, and compliance state tracked per crop plot. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyCropSoilState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float Moisture = 58.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float Nitrogen = 68.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float Phosphorus = 62.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float Potassium = 64.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float PH = 6.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float OrganicMatter = 48.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float WeedPressure = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float PestBlightRisk = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 DaysFallow = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	ECountyCropFamily LastCropFamily = ECountyCropFamily::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 ConsecutiveSameFamilyCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	bool bOrganicCompliant = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 LastActionDay = 0;
};

/** State snapshot for a single modular crop field plot (4..16 supported). */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyCropPlotRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 PlotId = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 Row = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 Column = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	ECountyCropPlotState State = ECountyCropPlotState::Empty;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	ECountyCropVariety Variety = ECountyCropVariety::SweetCorn;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 PlantedDay = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float AccumulatedGDD = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float GrowthProgress = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 CropHealth = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 PredictedQuality = 82;

	/** Rotation bonus/penalty in bps (positive when alternating families or following legumes). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 RotationBonusBps = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	bool bHarvestClaimed = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 LifetimeHarvestUnits = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	FCountyCropSoilState Soil;
};

/** Production specification for one of the 6 farm livestock species. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyLivestockSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	ECountyLivestockSpecies Species = ECountyLivestockSpecies::Chickens;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int64 HeadPurchaseCostCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int64 BaseAuctionValueCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 DefaultMaxCapacity = 24;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float DailyFeedPerHead = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float DailyWaterPerHead = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	ECountyFarmProductType PrimaryProduct = ECountyFarmProductType::Eggs;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float DailyPrimaryYieldPerHead = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float DailyCompostPerHead = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 BreedingCycleDays = 14;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int64 VetCheckCostCents = 6500;
};

/** Live livestock pen state tracking herd welfare, breeding genetics, and output buffers. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyLivestockPenRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 PenId = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	ECountyLivestockSpecies Species = ECountyLivestockSpecies::Chickens;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 HeadCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 MaxCapacity = 24;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float FeedLevel = 80.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float WaterLevel = 85.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float ShelterHealth = 92.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float Hygiene = 86.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 LastVetCheckDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	bool bHealthAlert = false;

	/** Genetic merit score (0..100) driving yield quality, breeding offspring, and auction price. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 GeneticsScore = 65;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float BreedingProgress = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float PendingPrimaryOutput = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float PendingCompostOutput = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 AverageAgeDays = 90;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int64 LifetimeRevenueCents = 0;
};

/** Machinery, irrigation, and cold-storage upgrade tiers driving farm efficiency multipliers. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyFarmEquipmentState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 TractorTier = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 IrrigationTier = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 ColdStorageTier = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float FuelLevel = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float ConditionHealth = 95.0f;

	float GetTillageEfficiencyMultiplier() const
	{
		const float HealthFactor = 0.70f + (ConditionHealth / 100.0f) * 0.30f;
		return (0.90f + TractorTier * 0.22f) * HealthFactor;
	}

	float GetHarvestEfficiencyMultiplier() const
	{
		const float HealthFactor = 0.75f + (ConditionHealth / 100.0f) * 0.25f;
		return (0.92f + TractorTier * 0.18f) * HealthFactor;
	}

	float GetSpoilageResistanceMultiplier() const
	{
		return 1.0f + (ColdStorageTier - 1) * 0.45f;
	}
};

/** Lot stored in barn, cellar, silo, or cold storage with live freshness decay. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyFarmStorageLot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	FString LotId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	ECountyFarmProductType ProductType = ECountyFarmProductType::SweetCorn;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 InitialUnits = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 RemainingUnits = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 SpoiledUnits = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 QualityScore = 82;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 HarvestedDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 EffectiveSpoilageDays = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float Freshness = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	ECountyFarmStorageZone Zone = ECountyFarmStorageZone::ColdStorage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	bool bOrganicCertified = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int64 UnitCostBasisCents = 0;
};

/** Recurring B2B wholesale supply contract feeding Restaurants, Retail, or Grocers. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyFarmWholesaleContract
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	FString ContractId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	FString BuyerName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	ECountyFarmBuyerChannel Channel = ECountyFarmBuyerChannel::WholesaleRestaurant;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	ECountyFarmProductType ProductType = ECountyFarmProductType::Tomatoes;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	int32 ContractedUnits = 30;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	int32 DeliveredUnits = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	int64 UnitPriceCents = 300;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	int32 MinQualityScore = 70;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	bool bOrganicRequired = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	int32 StartDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	int32 DeadlineDay = 15;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	int64 PenaltyPerShortUnitCents = 75;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	bool bActive = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	bool bFulfilled = false;
};

/** Direct-to-consumer Farmers Market stall sales summary. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyMarketStallRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	FString StallSessionId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	int32 Day = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	ECountyFarmSeason Season = ECountyFarmSeason::Spring;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	FString FestivalName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	ECountyFarmProductType ProductType = ECountyFarmProductType::SweetCorn;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	int32 UnitsOffered = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	int32 UnitsSold = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	int64 AskingUnitPriceCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	int64 StallFeeCents = 3500;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	int64 GrossRevenueCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	float DemandMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	float AvgFreshnessSold = 1.0f;
};

/** Weekly Community-Supported Agriculture (CSA) produce subscription box. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyCSASubscription
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	FString SubscriptionId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	FString HouseholdName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	int64 WeeklyPriceCents = 4200;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	int32 BoxSizeUnits = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	int32 WeeksRemaining = 12;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	int32 LastFulfilledDay = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	bool bOrganicPreferred = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	float Satisfaction = 0.90f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	int32 MissedWeeks = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm|Market")
	bool bActive = true;
};

/** Daily weather snapshot driving GDD accumulation, irrigation demand, and blight risk. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyFarmWeatherSnapshot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 Day = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	ECountyFarmSeason Season = ECountyFarmSeason::Spring;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	ECountyFarmWeatherEvent Event = ECountyFarmWeatherEvent::Clear;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float HighTempC = 21.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float LowTempC = 11.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float RainfallMm = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float GDDGained = 14.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float HumidityPercent = 58.0f;
};

/** County organic certification eligibility & streak tracker. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyFarmOrganicTracker
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	bool bCertified = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 CompliantDays = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 RequiredDaysForCert = 30;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 ViolationCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	FString LastViolationReason;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 CertificationDay = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int64 CertificationFeeCents = 45000;
};

/** SQLite-ready persistent snapshot for Greenvalley Farm & Farmers Market. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyFarmSnapshot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 SchemaVersion = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 CurrentDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 WeatherSeed = 202608;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	ECountyFarmSeason CurrentSeason = ECountyFarmSeason::Spring;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	ECountyFarmRole ActiveRole = ECountyFarmRole::Farmer;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 NextSequenceId = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 CompostStockUnits = 40;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 AnimalFeedStockUnits = 120;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 WaterTankUnits = 200;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int64 LifetimeRevenueCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int64 LifetimeExpensesCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 LifetimeUnitsHarvested = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	int32 LifetimeUnitsSpoiled = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	float MarketReputation = 0.78f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	FCountyFarmWeatherSnapshot LastWeather;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	FCountyFarmEquipmentState Equipment;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	FCountyFarmOrganicTracker OrganicTracker;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	TArray<FCountyCropPlotRecord> CropPlots;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	TArray<FCountyLivestockPenRecord> LivestockPens;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	TArray<FCountyFarmStorageLot> StorageLots;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	TArray<FCountyFarmWholesaleContract> WholesaleContracts;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	TArray<FCountyMarketStallRecord> MarketStallHistory;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farm")
	TArray<FCountyCSASubscription> CSASubscriptions;
};

/**
 * Physical modular Greenvalley Farm & Farmers Market estate actor (BUS-08).
 * Features 4..16 modular crop plots, 14 crop varieties with GDD & seasonal planting windows,
 * soil NPK/pH/organic matter/rotation/blight agronomy, organic certification tracking,
 * 6 livestock species with breeding/genetics/auction/compost loop, cold storage spoilage,
 * Farmers Market stall pricing with seasonal festival surges, B2B wholesale supply contracts,
 * CSA subscription boxes, and SQLite-ready snapshots.
 */
UCLASS()
class TP_THIRDPERSON_API ACountyFarmEstate : public AActor, public ICountyInteractable
{
	GENERATED_BODY()

public:
	ACountyFarmEstate();
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category="Farm")
	void EnsureFarmInitialized();

	UFUNCTION(BlueprintCallable, Category="Farm")
	void SetActiveRole(ECountyFarmRole NewRole);

	UFUNCTION(BlueprintCallable, Category="Farm")
	void SetSeasonAndDay(ECountyFarmSeason NewSeason, int32 NewDay);

	// ---- Crop Fields & Agronomy Engine ----

	UFUNCTION(BlueprintCallable, Category="Farm|Crops")
	bool ExpandAddCropPlot();

	UFUNCTION(BlueprintCallable, Category="Farm|Crops")
	bool TillPlot(int32 PlotId);

	UFUNCTION(BlueprintCallable, Category="Farm|Crops")
	bool PlantCrop(int32 PlotId, ECountyCropVariety Variety, bool bEnforceSeasonWindow = true);

	UFUNCTION(BlueprintCallable, Category="Farm|Crops")
	bool ApplySoilAction(int32 PlotId, ECountySoilAction Action);

	/** Harvests a ready plot once (guarded against double-harvest) into cold/ideal storage. */
	UFUNCTION(BlueprintCallable, Category="Farm|Crops")
	bool HarvestPlot(int32 PlotId, FCountyFarmStorageLot& OutLot);

	UFUNCTION(BlueprintCallable, Category="Farm|Crops")
	bool RestPlot(int32 PlotId);

	/** Advances farm simulation by DaysElapsed (capped at MaxOfflineCatchupDays) updating weather, GDD, soil, livestock, spoilage. */
	UFUNCTION(BlueprintCallable, Category="Farm")
	void AdvanceFarmDays(int32 DaysElapsed, bool bApplyOfflineCap = true);

	/** Attempts county organic certification once required compliant days are reached. */
	UFUNCTION(BlueprintCallable, Category="Farm|Agronomy")
	bool ApplyForOrganicCertification(FString& OutReason);

	UFUNCTION(BlueprintCallable, Category="Farm|Equipment")
	bool UpgradeTractorTier();

	UFUNCTION(BlueprintCallable, Category="Farm|Equipment")
	bool UpgradeIrrigationTier();

	UFUNCTION(BlueprintCallable, Category="Farm|Equipment")
	bool UpgradeColdStorageTier();

	UFUNCTION(BlueprintCallable, Category="Farm|Equipment")
	bool RefuelAndServiceTractor();

	// ---- Livestock Pens Engine ----

	UFUNCTION(BlueprintCallable, Category="Farm|Livestock")
	bool BuyLivestock(ECountyLivestockSpecies Species, int32 HeadCount);

	UFUNCTION(BlueprintCallable, Category="Farm|Livestock")
	bool RestockAnimalFeed(int32 Units);

	UFUNCTION(BlueprintCallable, Category="Farm|Livestock")
	bool FeedAndWaterPen(int32 PenId);

	UFUNCTION(BlueprintCallable, Category="Farm|Livestock")
	bool RepairAndCleanPen(int32 PenId);

	UFUNCTION(BlueprintCallable, Category="Farm|Livestock")
	bool RunVetCheck(int32 PenId);

	UFUNCTION(BlueprintCallable, Category="Farm|Livestock")
	bool CollectPenOutputs(int32 PenId, int32& OutPrimaryUnits, int32& OutCompostUnits);

	UFUNCTION(BlueprintCallable, Category="Farm|Livestock")
	bool BreedLivestockPen(int32 PenId, int32& OutOffspringBorn);

	UFUNCTION(BlueprintPure, Category="Farm|Livestock")
	int64 CalculateLivestockAuctionValueCents(int32 PenId, int32 HeadCount) const;

	UFUNCTION(BlueprintCallable, Category="Farm|Livestock")
	bool SellLivestockAtAuction(int32 PenId, int32 HeadCount, int64& OutProceedsCents);

	// ---- Cold Storage, Spoilage & Farmers Market Engine ----

	UFUNCTION(BlueprintCallable, Category="Farm|Market")
	int32 RunSpoilageCheck(int32 DaysAged = 1);

	UFUNCTION(BlueprintCallable, Category="Farm|Market")
	bool SellAtFarmersMarketStall(
		const FString& StorageLotId,
		int32 OfferUnits,
		int64 AskingUnitPriceCents,
		FCountyMarketStallRecord& OutRecord);

	UFUNCTION(BlueprintCallable, Category="Farm|Market")
	bool CreateWholesaleContract(
		const FString& BuyerName,
		ECountyFarmBuyerChannel Channel,
		ECountyFarmProductType ProductType,
		int32 Units,
		int64 UnitPriceCents,
		int32 MinQuality,
		bool bOrganicRequired,
		int32 DurationDays,
		FCountyFarmWholesaleContract& OutContract);

	UFUNCTION(BlueprintCallable, Category="Farm|Market")
	bool DeliverToWholesaleContract(
		const FString& ContractId,
		const FString& StorageLotId,
		int32 UnitsToDeliver,
		int64& OutPayoutCents);

	UFUNCTION(BlueprintCallable, Category="Farm|Market")
	bool EnrollCSASubscription(
		const FString& HouseholdName,
		int64 WeeklyPriceCents,
		int32 BoxSizeUnits,
		int32 Weeks,
		bool bOrganicPreferred,
		FCountyCSASubscription& OutSub);

	UFUNCTION(BlueprintCallable, Category="Farm|Market")
	bool FulfillWeeklyCSABox(const FString& SubscriptionId, int64& OutPayoutCents);

	/** Returns active festival name and demand multiplier for the current season & day. */
	UFUNCTION(BlueprintPure, Category="Farm|Market")
	void GetActiveFestivalInfo(FString& OutFestivalName, float& OutDemandMultiplier) const;

	// ---- Specs, Queries & Snapshots ----

	UFUNCTION(BlueprintPure, Category="Farm")
	static FCountyCropSpec GetCropSpec(ECountyCropVariety Variety);

	UFUNCTION(BlueprintPure, Category="Farm")
	static FCountyLivestockSpec GetLivestockSpec(ECountyLivestockSpecies Species);

	UFUNCTION(BlueprintPure, Category="Farm")
	static int64 GetProductBasePriceCents(ECountyFarmProductType ProductType);

	UFUNCTION(BlueprintPure, Category="Farm")
	static int32 GetProductAmbientSpoilageDays(ECountyFarmProductType ProductType);

	UFUNCTION(BlueprintPure, Category="Farm")
	static FString ProductTypeToLabel(ECountyFarmProductType ProductType);

	UFUNCTION(BlueprintPure, Category="Farm")
	static FString SeasonToLabel(ECountyFarmSeason Season);

	UFUNCTION(BlueprintPure, Category="Farm")
	static FString CropFamilyToLabel(ECountyCropFamily Family);

	UFUNCTION(BlueprintPure, Category="Farm")
	static FString LivestockSpeciesToLabel(ECountyLivestockSpecies Species);

	UFUNCTION(BlueprintPure, Category="Farm")
	bool FindCropPlot(int32 PlotId, FCountyCropPlotRecord& OutPlot) const;

	UFUNCTION(BlueprintPure, Category="Farm")
	bool FindLivestockPen(int32 PenId, FCountyLivestockPenRecord& OutPen) const;

	UFUNCTION(BlueprintPure, Category="Farm")
	bool FindStorageLot(const FString& LotId, FCountyFarmStorageLot& OutLot) const;

	UFUNCTION(BlueprintPure, Category="Farm")
	int32 GetCropPlotCount() const { return CropPlots.Num(); }

	UFUNCTION(BlueprintPure, Category="Farm")
	int32 GetLivestockPenCount() const { return LivestockPens.Num(); }

	UFUNCTION(BlueprintPure, Category="Farm")
	int32 GetTotalStoredUnits() const;

	UFUNCTION(BlueprintPure, Category="Farm")
	int32 GetCurrentDay() const { return CurrentDay; }

	UFUNCTION(BlueprintPure, Category="Farm")
	ECountyFarmSeason GetCurrentSeason() const { return CurrentSeason; }

	UFUNCTION(BlueprintPure, Category="Farm")
	bool IsOrganicCertified() const { return OrganicTracker.bCertified; }

	UFUNCTION(BlueprintPure, Category="Farm")
	FCountyFarmOrganicTracker GetOrganicTracker() const { return OrganicTracker; }

	UFUNCTION(BlueprintPure, Category="Farm")
	FCountyFarmEquipmentState GetEquipmentState() const { return Equipment; }

	UFUNCTION(BlueprintPure, Category="Farm")
	int64 GetLifetimeRevenueCents() const { return LifetimeRevenueCents; }

	UFUNCTION(BlueprintPure, Category="Farm")
	FCountyFarmSnapshot CaptureSnapshot() const;

	UFUNCTION(BlueprintCallable, Category="Farm")
	void RestoreSnapshot(const FCountyFarmSnapshot& Snapshot);

	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool Interact_Implementation(AActor* Interactor) override;

	static constexpr int32 MinCropPlots = 4;
	static constexpr int32 MaxCropPlots = 16;
	static constexpr int32 DaysPerSeason = 30;
	static constexpr int32 MaxOfflineCatchupDays = 14;
	static constexpr int64 PlotExpandCostCents = 180000;
	static constexpr int64 AnimalFeedUnitCostCents = 150;
	static constexpr int64 StallFeeCents = 3500;

private:
	FString MakeNextId(const FString& Prefix);
	void SeedStarterFarm();
	void SimulateSingleDay();
	FCountyFarmWeatherSnapshot RollDeterministicWeather(int32 Day, ECountyFarmSeason Season) const;
	void UpdatePlotRotationBonus(FCountyCropPlotRecord& Plot, ECountyCropVariety NextVariety) const;
	void RecalculatePlotQuality(FCountyCropPlotRecord& Plot) const;
	int32 ComputeEffectiveSpoilageDays(ECountyFarmProductType ProductType, ECountyFarmStorageZone Zone) const;
	ECountyFarmStorageZone SelectBestAvailableZone(ECountyFarmProductType ProductType) const;
	void RebuildVisualModules();
	void RefreshSignText();
	void GetPlayerStatMultipliers(float& OutCharmMult, float& OutIntelMult, float& OutDexMult) const;
	bool TryDebit(int64 AmountCents, const FString& Reason) const;
	void CreditRevenue(int64 AmountCents, const FString& Reason) const;

	FCountyCropPlotRecord* FindPlotMutable(int32 PlotId);
	FCountyLivestockPenRecord* FindPenMutable(int32 PenId);
	FCountyFarmStorageLot* FindLotMutable(const FString& LotId);
	FCountyFarmWholesaleContract* FindContractMutable(const FString& ContractId);
	FCountyCSASubscription* FindSubscriptionMutable(const FString& SubscriptionId);

	UPROPERTY(VisibleAnywhere, Category="Farm")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category="Farm")
	TObjectPtr<UBoxComponent> InteractVolume;

	UPROPERTY(VisibleAnywhere, Category="Farm")
	TObjectPtr<UTextRenderComponent> SignText;

	UPROPERTY(VisibleAnywhere, Category="Farm")
	TObjectPtr<UTextRenderComponent> StatusSignText;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> DynamicParts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> DynamicLights;

	UPROPERTY(EditAnywhere, Category="Farm")
	int32 CurrentDay = 1;

	UPROPERTY(EditAnywhere, Category="Farm")
	int32 WeatherSeed = 202608;

	UPROPERTY(EditAnywhere, Category="Farm")
	ECountyFarmSeason CurrentSeason = ECountyFarmSeason::Spring;

	UPROPERTY(EditAnywhere, Category="Farm")
	ECountyFarmRole ActiveRole = ECountyFarmRole::Farmer;

	UPROPERTY(VisibleAnywhere, Category="Farm")
	int32 NextSequenceId = 100;

	UPROPERTY(EditAnywhere, Category="Farm")
	int32 CompostStockUnits = 40;

	UPROPERTY(EditAnywhere, Category="Farm")
	int32 AnimalFeedStockUnits = 120;

	UPROPERTY(EditAnywhere, Category="Farm")
	int32 WaterTankUnits = 200;

	UPROPERTY(VisibleAnywhere, Category="Farm")
	int64 LifetimeRevenueCents = 0;

	UPROPERTY(VisibleAnywhere, Category="Farm")
	int64 LifetimeExpensesCents = 0;

	UPROPERTY(VisibleAnywhere, Category="Farm")
	int32 LifetimeUnitsHarvested = 0;

	UPROPERTY(VisibleAnywhere, Category="Farm")
	int32 LifetimeUnitsSpoiled = 0;

	UPROPERTY(VisibleAnywhere, Category="Farm")
	float MarketReputation = 0.78f;

	UPROPERTY(VisibleAnywhere, Category="Farm")
	FCountyFarmWeatherSnapshot LastWeather;

	UPROPERTY(EditAnywhere, Category="Farm")
	FCountyFarmEquipmentState Equipment;

	UPROPERTY(VisibleAnywhere, Category="Farm")
	FCountyFarmOrganicTracker OrganicTracker;

	UPROPERTY(EditAnywhere, Category="Farm")
	TArray<FCountyCropPlotRecord> CropPlots;

	UPROPERTY(EditAnywhere, Category="Farm")
	TArray<FCountyLivestockPenRecord> LivestockPens;

	UPROPERTY(VisibleAnywhere, Category="Farm")
	TArray<FCountyFarmStorageLot> StorageLots;

	UPROPERTY(VisibleAnywhere, Category="Farm")
	TArray<FCountyFarmWholesaleContract> WholesaleContracts;

	UPROPERTY(VisibleAnywhere, Category="Farm")
	TArray<FCountyMarketStallRecord> MarketStallHistory;

	UPROPERTY(VisibleAnywhere, Category="Farm")
	TArray<FCountyCSASubscription> CSASubscriptions;
};
