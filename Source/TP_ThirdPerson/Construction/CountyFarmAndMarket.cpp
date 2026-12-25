// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyFarmAndMarket.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Construction/CountyConstructionSubsystem.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Lifecycle/CountyPlayerLifeSubsystem.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
	constexpr int32 SeasonBit(const ECountyFarmSeason S)
	{
		return 1 << static_cast<int32>(S);
	}

	uint32 HashDeterministic(uint32 X)
	{
		X ^= X >> 16;
		X *= 0x7feb352dU;
		X ^= X >> 15;
		X *= 0x846ca68bU;
		X ^= X >> 16;
		return X;
	}

	int64 MulBpsFarm(const int64 Value, const int32 Bps)
	{
		const bool bNeg = (Value < 0) ^ (Bps < 0);
		const int64 AbsVal = FMath::Abs(Value);
		const int64 AbsBps = FMath::Abs(static_cast<int64>(Bps));
		const int64 Res = (AbsVal * AbsBps + 5000) / 10000;
		return bNeg ? -Res : Res;
	}
}

ACountyFarmEstate::ACountyFarmEstate()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("FarmEstateRoot"));
	SetRootComponent(Root);

	InteractVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("FarmInteractVolume"));
	InteractVolume->SetupAttachment(Root);
	InteractVolume->SetBoxExtent(FVector(380.f, 340.f, 160.f));
	InteractVolume->SetRelativeLocation(FVector(0.f, 0.f, 120.f));
	InteractVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractVolume->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	SignText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("FarmSignText"));
	SignText->SetupAttachment(Root);
	SignText->SetRelativeLocation(FVector(0.f, -460.f, 390.f));
	SignText->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
	SignText->SetHorizontalAlignment(EHTA_Center);
	SignText->SetWorldSize(32.f);
	SignText->SetTextRenderColor(FColor(255, 224, 132));
	SignText->SetText(FText::FromString(TEXT("GREENVALLEY FARM & FARMERS MARKET")));

	StatusSignText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("FarmStatusSignText"));
	StatusSignText->SetupAttachment(Root);
	StatusSignText->SetRelativeLocation(FVector(0.f, -460.f, 348.f));
	StatusSignText->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
	StatusSignText->SetHorizontalAlignment(EHTA_Center);
	StatusSignText->SetWorldSize(18.f);
	StatusSignText->SetTextRenderColor(FColor(235, 244, 226));
	StatusSignText->SetText(FText::FromString(TEXT("[E] Till · Plant · Irrigate · Harvest · Market")));
}

void ACountyFarmEstate::BeginPlay()
{
	Super::BeginPlay();
	EnsureFarmInitialized();
	RebuildVisualModules();
}

void ACountyFarmEstate::EnsureFarmInitialized()
{
	if (CropPlots.IsEmpty())
	{
		SeedStarterFarm();
	}
	RefreshSignText();
}

FString ACountyFarmEstate::MakeNextId(const FString& Prefix)
{
	++NextSequenceId;
	return FString::Printf(TEXT("%s-%04d"), *Prefix, NextSequenceId);
}

void ACountyFarmEstate::SetActiveRole(const ECountyFarmRole NewRole)
{
	ActiveRole = NewRole;
	RefreshSignText();
}

void ACountyFarmEstate::SetSeasonAndDay(const ECountyFarmSeason NewSeason, const int32 NewDay)
{
	CurrentSeason = NewSeason;
	CurrentDay = FMath::Max(1, NewDay);
	LastWeather = RollDeterministicWeather(CurrentDay, CurrentSeason);
	RefreshSignText();
}

void ACountyFarmEstate::SeedStarterFarm()
{
	CropPlots.Reset();
	LivestockPens.Reset();

	// Starter 8 modular crop plots (expandable up to 16).
	for (int32 i = 0; i < 8; ++i)
	{
		FCountyCropPlotRecord Plot;
		Plot.PlotId = i + 1;
		Plot.Row = i / 4;
		Plot.Column = i % 4;
		Plot.State = ECountyCropPlotState::Empty;
		Plot.Soil.Moisture = 58.0f;
		Plot.Soil.Nitrogen = 68.0f;
		Plot.Soil.Phosphorus = 62.0f;
		Plot.Soil.Potassium = 64.0f;
		Plot.Soil.PH = 6.5f;
		Plot.Soil.OrganicMatter = 50.0f;
		Plot.Soil.WeedPressure = 10.0f;
		Plot.Soil.PestBlightRisk = 8.0f;
		Plot.Soil.bOrganicCompliant = true;
		CropPlots.Add(Plot);
	}

	// Pre-seed first two plots so player sees immediate growing loop on Day 1.
	CropPlots[0].State = ECountyCropPlotState::Ready;
	CropPlots[0].Variety = ECountyCropVariety::Strawberries;
	CropPlots[0].PlantedDay = 1;
	CropPlots[0].AccumulatedGDD = GetCropSpec(ECountyCropVariety::Strawberries).RequiredGDD;
	CropPlots[0].GrowthProgress = 1.0f;
	CropPlots[0].CropHealth = 94;
	CropPlots[0].PredictedQuality = 88;

	CropPlots[1].State = ECountyCropPlotState::Growing;
	CropPlots[1].Variety = ECountyCropVariety::SweetCorn;
	CropPlots[1].PlantedDay = 1;
	CropPlots[1].AccumulatedGDD = 95.0f;
	CropPlots[1].GrowthProgress = 0.50f;
	CropPlots[1].CropHealth = 92;
	CropPlots[1].PredictedQuality = 84;

	CropPlots[2].State = ECountyCropPlotState::Tilled;

	// Starter livestock pens (all 6 species represented with starter flocks on Chickens/Dairy/Bees).
	auto AddPen = [this](const int32 PenId, const ECountyLivestockSpecies Species, const int32 InitialHead)
	{
		const FCountyLivestockSpec Spec = GetLivestockSpec(Species);
		FCountyLivestockPenRecord Pen;
		Pen.PenId = PenId;
		Pen.Species = Species;
		Pen.HeadCount = InitialHead;
		Pen.MaxCapacity = Spec.DefaultMaxCapacity;
		Pen.FeedLevel = 82.0f;
		Pen.WaterLevel = 88.0f;
		Pen.ShelterHealth = 92.0f;
		Pen.Hygiene = 86.0f;
		Pen.LastVetCheckDay = CurrentDay;
		Pen.GeneticsScore = 68;
		LivestockPens.Add(Pen);
	};

	AddPen(1, ECountyLivestockSpecies::Chickens, 12);
	AddPen(2, ECountyLivestockSpecies::DairyCows, 4);
	AddPen(3, ECountyLivestockSpecies::BeefCattle, 0);
	AddPen(4, ECountyLivestockSpecies::Goats, 0);
	AddPen(5, ECountyLivestockSpecies::Sheep, 0);
	AddPen(6, ECountyLivestockSpecies::Honeybees, 3);

	LastWeather = RollDeterministicWeather(CurrentDay, CurrentSeason);
}

// =========================================================================
// Static Agronomic Catalog: 14 Crops & 6 Livestock Species
// =========================================================================

FCountyCropSpec ACountyFarmEstate::GetCropSpec(const ECountyCropVariety Variety)
{
	FCountyCropSpec S;
	S.Variety = Variety;
	switch (Variety)
	{
	case ECountyCropVariety::SweetCorn:
		S.DisplayName = TEXT("Sweet Corn");
		S.Family = ECountyCropFamily::Grain;
		S.ProductType = ECountyFarmProductType::SweetCorn;
		S.SeedCostCents = 2400; S.RequiredGDD = 190.0f;
		S.PlantingSeasonMask = SeasonBit(ECountyFarmSeason::Spring) | SeasonBit(ECountyFarmSeason::Summer);
		S.BaseYieldUnits = 32; S.YieldVarianceUnits = 6; S.BasePricePerUnitCents = 220;
		S.SpoilageDaysAmbient = 6; S.IdealStorage = ECountyFarmStorageZone::ColdStorage;
		S.NitrogenDemand = 24.0f; S.PhosphorusDemand = 12.0f; S.PotassiumDemand = 14.0f;
		S.IdealMoistureMin = 50.0f; S.IdealMoistureMax = 76.0f; S.IdealPHMin = 5.8f; S.IdealPHMax = 7.0f;
		S.OrganicPremiumBps = 2200;
		break;

	case ECountyCropVariety::WinterWheat:
		S.DisplayName = TEXT("Winter Wheat");
		S.Family = ECountyCropFamily::Grain;
		S.ProductType = ECountyFarmProductType::WinterWheat;
		S.SeedCostCents = 1900; S.RequiredGDD = 210.0f;
		S.PlantingSeasonMask = SeasonBit(ECountyFarmSeason::Fall) | SeasonBit(ECountyFarmSeason::Winter);
		S.BaseYieldUnits = 40; S.YieldVarianceUnits = 8; S.BasePricePerUnitCents = 165;
		S.SpoilageDaysAmbient = 90; S.IdealStorage = ECountyFarmStorageZone::GrainSilo;
		S.NitrogenDemand = 20.0f; S.PhosphorusDemand = 10.0f; S.PotassiumDemand = 10.0f;
		S.IdealMoistureMin = 38.0f; S.IdealMoistureMax = 65.0f; S.IdealPHMin = 6.0f; S.IdealPHMax = 7.2f;
		S.OrganicPremiumBps = 1800;
		break;

	case ECountyCropVariety::Soybeans:
		S.DisplayName = TEXT("Soybeans");
		S.Family = ECountyCropFamily::Legume;
		S.ProductType = ECountyFarmProductType::Soybeans;
		S.SeedCostCents = 2100; S.RequiredGDD = 175.0f;
		S.PlantingSeasonMask = SeasonBit(ECountyFarmSeason::Spring) | SeasonBit(ECountyFarmSeason::Summer);
		S.BaseYieldUnits = 30; S.YieldVarianceUnits = 5; S.BasePricePerUnitCents = 210;
		S.SpoilageDaysAmbient = 75; S.IdealStorage = ECountyFarmStorageZone::GrainSilo;
		S.NitrogenDemand = 4.0f; S.PhosphorusDemand = 14.0f; S.PotassiumDemand = 15.0f;
		S.IdealMoistureMin = 45.0f; S.IdealMoistureMax = 72.0f; S.IdealPHMin = 6.0f; S.IdealPHMax = 7.0f;
		S.OrganicPremiumBps = 2400; S.bNitrogenFixer = true;
		break;

	case ECountyCropVariety::Tomatoes:
		S.DisplayName = TEXT("Heirloom Tomatoes");
		S.Family = ECountyCropFamily::Nightshade;
		S.ProductType = ECountyFarmProductType::Tomatoes;
		S.SeedCostCents = 3100; S.RequiredGDD = 165.0f;
		S.PlantingSeasonMask = SeasonBit(ECountyFarmSeason::Spring) | SeasonBit(ECountyFarmSeason::Summer);
		S.BaseYieldUnits = 28; S.YieldVarianceUnits = 7; S.BasePricePerUnitCents = 340;
		S.SpoilageDaysAmbient = 7; S.IdealStorage = ECountyFarmStorageZone::ColdStorage;
		S.NitrogenDemand = 18.0f; S.PhosphorusDemand = 16.0f; S.PotassiumDemand = 20.0f;
		S.IdealMoistureMin = 52.0f; S.IdealMoistureMax = 75.0f; S.IdealPHMin = 6.0f; S.IdealPHMax = 6.8f;
		S.OrganicPremiumBps = 3000;
		break;

	case ECountyCropVariety::Strawberries:
		S.DisplayName = TEXT("Strawberries");
		S.Family = ECountyCropFamily::Berry;
		S.ProductType = ECountyFarmProductType::Strawberries;
		S.SeedCostCents = 3800; S.RequiredGDD = 135.0f;
		S.PlantingSeasonMask = SeasonBit(ECountyFarmSeason::Spring);
		S.BaseYieldUnits = 22; S.YieldVarianceUnits = 5; S.BasePricePerUnitCents = 480;
		S.SpoilageDaysAmbient = 4; S.IdealStorage = ECountyFarmStorageZone::ColdStorage;
		S.NitrogenDemand = 14.0f; S.PhosphorusDemand = 12.0f; S.PotassiumDemand = 16.0f;
		S.IdealMoistureMin = 55.0f; S.IdealMoistureMax = 78.0f; S.IdealPHMin = 5.5f; S.IdealPHMax = 6.5f;
		S.OrganicPremiumBps = 3200; S.bPerennial = true;
		break;

	case ECountyCropVariety::Apples:
		S.DisplayName = TEXT("Honeycrisp Apples");
		S.Family = ECountyCropFamily::Orchard;
		S.ProductType = ECountyFarmProductType::Apples;
		S.SeedCostCents = 6200; S.RequiredGDD = 240.0f;
		S.PlantingSeasonMask = SeasonBit(ECountyFarmSeason::Spring) | SeasonBit(ECountyFarmSeason::Fall);
		S.BaseYieldUnits = 34; S.YieldVarianceUnits = 6; S.BasePricePerUnitCents = 310;
		S.SpoilageDaysAmbient = 24; S.IdealStorage = ECountyFarmStorageZone::ColdStorage;
		S.NitrogenDemand = 12.0f; S.PhosphorusDemand = 10.0f; S.PotassiumDemand = 15.0f;
		S.IdealMoistureMin = 42.0f; S.IdealMoistureMax = 68.0f; S.IdealPHMin = 6.0f; S.IdealPHMax = 7.0f;
		S.OrganicPremiumBps = 2800; S.bPerennial = true;
		break;

	case ECountyCropVariety::Pumpkins:
		S.DisplayName = TEXT("Sugar Pumpkins");
		S.Family = ECountyCropFamily::Cucurbit;
		S.ProductType = ECountyFarmProductType::Pumpkins;
		S.SeedCostCents = 2600; S.RequiredGDD = 185.0f;
		S.PlantingSeasonMask = SeasonBit(ECountyFarmSeason::Summer) | SeasonBit(ECountyFarmSeason::Fall);
		S.BaseYieldUnits = 18; S.YieldVarianceUnits = 4; S.BasePricePerUnitCents = 540;
		S.SpoilageDaysAmbient = 42; S.IdealStorage = ECountyFarmStorageZone::RootCellar;
		S.NitrogenDemand = 16.0f; S.PhosphorusDemand = 14.0f; S.PotassiumDemand = 18.0f;
		S.IdealMoistureMin = 48.0f; S.IdealMoistureMax = 72.0f; S.IdealPHMin = 6.0f; S.IdealPHMax = 7.0f;
		S.OrganicPremiumBps = 2200;
		break;

	case ECountyCropVariety::Potatoes:
		S.DisplayName = TEXT("Yukon Potatoes");
		S.Family = ECountyCropFamily::Nightshade;
		S.ProductType = ECountyFarmProductType::Potatoes;
		S.SeedCostCents = 2200; S.RequiredGDD = 160.0f;
		S.PlantingSeasonMask = SeasonBit(ECountyFarmSeason::Spring) | SeasonBit(ECountyFarmSeason::Fall);
		S.BaseYieldUnits = 38; S.YieldVarianceUnits = 8; S.BasePricePerUnitCents = 195;
		S.SpoilageDaysAmbient = 45; S.IdealStorage = ECountyFarmStorageZone::RootCellar;
		S.NitrogenDemand = 15.0f; S.PhosphorusDemand = 16.0f; S.PotassiumDemand = 22.0f;
		S.IdealMoistureMin = 46.0f; S.IdealMoistureMax = 70.0f; S.IdealPHMin = 5.2f; S.IdealPHMax = 6.4f;
		S.OrganicPremiumBps = 2200;
		break;

	case ECountyCropVariety::Lavender:
		S.DisplayName = TEXT("Highland Lavender");
		S.Family = ECountyCropFamily::Aromatic;
		S.ProductType = ECountyFarmProductType::Lavender;
		S.SeedCostCents = 3400; S.RequiredGDD = 155.0f;
		S.PlantingSeasonMask = SeasonBit(ECountyFarmSeason::Spring) | SeasonBit(ECountyFarmSeason::Summer);
		S.BaseYieldUnits = 16; S.YieldVarianceUnits = 3; S.BasePricePerUnitCents = 690;
		S.SpoilageDaysAmbient = 60; S.IdealStorage = ECountyFarmStorageZone::AmbientBarn;
		S.NitrogenDemand = 8.0f; S.PhosphorusDemand = 8.0f; S.PotassiumDemand = 10.0f;
		S.IdealMoistureMin = 28.0f; S.IdealMoistureMax = 52.0f; S.IdealPHMin = 6.5f; S.IdealPHMax = 7.6f;
		S.OrganicPremiumBps = 3500; S.bPerennial = true;
		break;

	case ECountyCropVariety::Sunflowers:
		S.DisplayName = TEXT("Sunflowers");
		S.Family = ECountyCropFamily::Oilseed;
		S.ProductType = ECountyFarmProductType::Sunflowers;
		S.SeedCostCents = 1800; S.RequiredGDD = 150.0f;
		S.PlantingSeasonMask = SeasonBit(ECountyFarmSeason::Spring) | SeasonBit(ECountyFarmSeason::Summer);
		S.BaseYieldUnits = 26; S.YieldVarianceUnits = 5; S.BasePricePerUnitCents = 275;
		S.SpoilageDaysAmbient = 35; S.IdealStorage = ECountyFarmStorageZone::GrainSilo;
		S.NitrogenDemand = 12.0f; S.PhosphorusDemand = 10.0f; S.PotassiumDemand = 12.0f;
		S.IdealMoistureMin = 35.0f; S.IdealMoistureMax = 62.0f; S.IdealPHMin = 6.0f; S.IdealPHMax = 7.5f;
		S.OrganicPremiumBps = 2000;
		break;

	case ECountyCropVariety::Garlic:
		S.DisplayName = TEXT("Hardneck Garlic");
		S.Family = ECountyCropFamily::Allium;
		S.ProductType = ECountyFarmProductType::Garlic;
		S.SeedCostCents = 2900; S.RequiredGDD = 170.0f;
		S.PlantingSeasonMask = SeasonBit(ECountyFarmSeason::Fall) | SeasonBit(ECountyFarmSeason::Winter);
		S.BaseYieldUnits = 20; S.YieldVarianceUnits = 4; S.BasePricePerUnitCents = 420;
		S.SpoilageDaysAmbient = 65; S.IdealStorage = ECountyFarmStorageZone::RootCellar;
		S.NitrogenDemand = 13.0f; S.PhosphorusDemand = 11.0f; S.PotassiumDemand = 12.0f;
		S.IdealMoistureMin = 40.0f; S.IdealMoistureMax = 64.0f; S.IdealPHMin = 6.0f; S.IdealPHMax = 7.0f;
		S.OrganicPremiumBps = 2800;
		break;

	case ECountyCropVariety::Blueberries:
		S.DisplayName = TEXT("Blueberries");
		S.Family = ECountyCropFamily::Berry;
		S.ProductType = ECountyFarmProductType::Blueberries;
		S.SeedCostCents = 4600; S.RequiredGDD = 165.0f;
		S.PlantingSeasonMask = SeasonBit(ECountyFarmSeason::Spring) | SeasonBit(ECountyFarmSeason::Summer);
		S.BaseYieldUnits = 20; S.YieldVarianceUnits = 4; S.BasePricePerUnitCents = 560;
		S.SpoilageDaysAmbient = 6; S.IdealStorage = ECountyFarmStorageZone::ColdStorage;
		S.NitrogenDemand = 12.0f; S.PhosphorusDemand = 10.0f; S.PotassiumDemand = 14.0f;
		S.IdealMoistureMin = 50.0f; S.IdealMoistureMax = 74.0f; S.IdealPHMin = 4.6f; S.IdealPHMax = 5.6f;
		S.OrganicPremiumBps = 3400; S.bPerennial = true;
		break;

	case ECountyCropVariety::Alfalfa:
		S.DisplayName = TEXT("Alfalfa");
		S.Family = ECountyCropFamily::Legume;
		S.ProductType = ECountyFarmProductType::Alfalfa;
		S.SeedCostCents = 1500; S.RequiredGDD = 125.0f;
		S.PlantingSeasonMask = SeasonBit(ECountyFarmSeason::Spring) | SeasonBit(ECountyFarmSeason::Summer) | SeasonBit(ECountyFarmSeason::Fall);
		S.BaseYieldUnits = 42; S.YieldVarianceUnits = 6; S.BasePricePerUnitCents = 140;
		S.SpoilageDaysAmbient = 120; S.IdealStorage = ECountyFarmStorageZone::AmbientBarn;
		S.NitrogenDemand = 2.0f; S.PhosphorusDemand = 12.0f; S.PotassiumDemand = 16.0f;
		S.IdealMoistureMin = 40.0f; S.IdealMoistureMax = 68.0f; S.IdealPHMin = 6.2f; S.IdealPHMax = 7.4f;
		S.OrganicPremiumBps = 1600; S.bNitrogenFixer = true; S.bPerennial = true;
		break;

	case ECountyCropVariety::Hay:
	default:
		S.DisplayName = TEXT("Timothy Hay");
		S.Family = ECountyCropFamily::Forage;
		S.ProductType = ECountyFarmProductType::Hay;
		S.SeedCostCents = 1200; S.RequiredGDD = 110.0f;
		S.PlantingSeasonMask = SeasonBit(ECountyFarmSeason::Spring) | SeasonBit(ECountyFarmSeason::Summer) | SeasonBit(ECountyFarmSeason::Fall);
		S.BaseYieldUnits = 46; S.YieldVarianceUnits = 8; S.BasePricePerUnitCents = 115;
		S.SpoilageDaysAmbient = 150; S.IdealStorage = ECountyFarmStorageZone::AmbientBarn;
		S.NitrogenDemand = 10.0f; S.PhosphorusDemand = 6.0f; S.PotassiumDemand = 10.0f;
		S.IdealMoistureMin = 36.0f; S.IdealMoistureMax = 66.0f; S.IdealPHMin = 5.8f; S.IdealPHMax = 7.0f;
		S.OrganicPremiumBps = 1500; S.bPerennial = true;
		break;
	}
	return S;
}

FCountyLivestockSpec ACountyFarmEstate::GetLivestockSpec(const ECountyLivestockSpecies Species)
{
	FCountyLivestockSpec S;
	S.Species = Species;
	switch (Species)
	{
	case ECountyLivestockSpecies::Chickens:
		S.DisplayName = TEXT("Pasture Chickens");
		S.HeadPurchaseCostCents = 3200;
		S.BaseAuctionValueCents = 2800;
		S.DefaultMaxCapacity = 48;
		S.DailyFeedPerHead = 0.25f;
		S.DailyWaterPerHead = 0.25f;
		S.PrimaryProduct = ECountyFarmProductType::Eggs;
		S.DailyPrimaryYieldPerHead = 0.85f;
		S.DailyCompostPerHead = 0.12f;
		S.BreedingCycleDays = 10;
		S.VetCheckCostCents = 4500;
		break;

	case ECountyLivestockSpecies::DairyCows:
		S.DisplayName = TEXT("Holstein Dairy Cows");
		S.HeadPurchaseCostCents = 185000;
		S.BaseAuctionValueCents = 162000;
		S.DefaultMaxCapacity = 16;
		S.DailyFeedPerHead = 2.8f;
		S.DailyWaterPerHead = 3.5f;
		S.PrimaryProduct = ECountyFarmProductType::Milk;
		S.DailyPrimaryYieldPerHead = 4.2f;
		S.DailyCompostPerHead = 1.4f;
		S.BreedingCycleDays = 28;
		S.VetCheckCostCents = 14500;
		break;

	case ECountyLivestockSpecies::BeefCattle:
		S.DisplayName = TEXT("Angus Beef Cattle");
		S.HeadPurchaseCostCents = 142000;
		S.BaseAuctionValueCents = 198000;
		S.DefaultMaxCapacity = 18;
		S.DailyFeedPerHead = 2.6f;
		S.DailyWaterPerHead = 3.0f;
		S.PrimaryProduct = ECountyFarmProductType::Beef;
		S.DailyPrimaryYieldPerHead = 0.55f;
		S.DailyCompostPerHead = 1.3f;
		S.BreedingCycleDays = 26;
		S.VetCheckCostCents = 13500;
		break;

	case ECountyLivestockSpecies::Goats:
		S.DisplayName = TEXT("Alpine Dairy Goats");
		S.HeadPurchaseCostCents = 42000;
		S.BaseAuctionValueCents = 39000;
		S.DefaultMaxCapacity = 24;
		S.DailyFeedPerHead = 1.1f;
		S.DailyWaterPerHead = 1.2f;
		S.PrimaryProduct = ECountyFarmProductType::GoatMilk;
		S.DailyPrimaryYieldPerHead = 1.6f;
		S.DailyCompostPerHead = 0.45f;
		S.BreedingCycleDays = 18;
		S.VetCheckCostCents = 7500;
		break;

	case ECountyLivestockSpecies::Sheep:
		S.DisplayName = TEXT("Merino Wool Sheep");
		S.HeadPurchaseCostCents = 38000;
		S.BaseAuctionValueCents = 35000;
		S.DefaultMaxCapacity = 28;
		S.DailyFeedPerHead = 1.0f;
		S.DailyWaterPerHead = 1.0f;
		S.PrimaryProduct = ECountyFarmProductType::Wool;
		S.DailyPrimaryYieldPerHead = 0.65f;
		S.DailyCompostPerHead = 0.40f;
		S.BreedingCycleDays = 18;
		S.VetCheckCostCents = 6800;
		break;

	case ECountyLivestockSpecies::Honeybees:
	default:
		S.DisplayName = TEXT("Apiary Honeybee Hives");
		S.HeadPurchaseCostCents = 24000;
		S.BaseAuctionValueCents = 22000;
		S.DefaultMaxCapacity = 20;
		S.DailyFeedPerHead = 0.15f;
		S.DailyWaterPerHead = 0.20f;
		S.PrimaryProduct = ECountyFarmProductType::Honey;
		S.DailyPrimaryYieldPerHead = 1.25f;
		S.DailyCompostPerHead = 0.0f;
		S.BreedingCycleDays = 14;
		S.VetCheckCostCents = 5200;
		break;
	}
	return S;
}

int64 ACountyFarmEstate::GetProductBasePriceCents(const ECountyFarmProductType ProductType)
{
	switch (ProductType)
	{
	case ECountyFarmProductType::SweetCorn:     return 220;
	case ECountyFarmProductType::WinterWheat:   return 165;
	case ECountyFarmProductType::Soybeans:      return 210;
	case ECountyFarmProductType::Tomatoes:      return 340;
	case ECountyFarmProductType::Strawberries:  return 480;
	case ECountyFarmProductType::Apples:        return 310;
	case ECountyFarmProductType::Pumpkins:      return 540;
	case ECountyFarmProductType::Potatoes:      return 195;
	case ECountyFarmProductType::Lavender:      return 690;
	case ECountyFarmProductType::Sunflowers:    return 275;
	case ECountyFarmProductType::Garlic:        return 420;
	case ECountyFarmProductType::Blueberries:   return 560;
	case ECountyFarmProductType::Alfalfa:       return 140;
	case ECountyFarmProductType::Hay:           return 115;
	case ECountyFarmProductType::Eggs:          return 420;
	case ECountyFarmProductType::Milk:          return 380;
	case ECountyFarmProductType::Beef:          return 890;
	case ECountyFarmProductType::GoatMilk:      return 520;
	case ECountyFarmProductType::Wool:          return 740;
	case ECountyFarmProductType::Honey:         return 980;
	case ECountyFarmProductType::ManureCompost: return 180;
	default:                                    return 200;
	}
}

int32 ACountyFarmEstate::GetProductAmbientSpoilageDays(const ECountyFarmProductType ProductType)
{
	switch (ProductType)
	{
	case ECountyFarmProductType::Strawberries:  return 4;
	case ECountyFarmProductType::Blueberries:   return 6;
	case ECountyFarmProductType::SweetCorn:     return 6;
	case ECountyFarmProductType::Milk:          return 5;
	case ECountyFarmProductType::GoatMilk:      return 6;
	case ECountyFarmProductType::Tomatoes:      return 7;
	case ECountyFarmProductType::Beef:          return 4;
	case ECountyFarmProductType::Eggs:          return 18;
	case ECountyFarmProductType::Apples:        return 24;
	case ECountyFarmProductType::Sunflowers:    return 35;
	case ECountyFarmProductType::Pumpkins:      return 42;
	case ECountyFarmProductType::Potatoes:      return 45;
	case ECountyFarmProductType::Lavender:      return 60;
	case ECountyFarmProductType::Garlic:        return 65;
	case ECountyFarmProductType::Soybeans:      return 75;
	case ECountyFarmProductType::WinterWheat:   return 90;
	case ECountyFarmProductType::Alfalfa:       return 120;
	case ECountyFarmProductType::Hay:           return 150;
	case ECountyFarmProductType::Wool:          return 365;
	case ECountyFarmProductType::Honey:         return 365;
	case ECountyFarmProductType::ManureCompost: return 365;
	default:                                    return 14;
	}
}

// =========================================================================
// Crop Fields & Agronomy Engine
// =========================================================================

bool ACountyFarmEstate::ExpandAddCropPlot()
{
	EnsureFarmInitialized();
	if (CropPlots.Num() >= MaxCropPlots)
	{
		return false;
	}
	if (!TryDebit(PlotExpandCostCents, TEXT("Expand Greenvalley Crop Plot")))
	{
		return false;
	}
	LifetimeExpensesCents += PlotExpandCostCents;

	const int32 Idx = CropPlots.Num();
	FCountyCropPlotRecord Plot;
	Plot.PlotId = Idx + 1;
	Plot.Row = Idx / 4;
	Plot.Column = Idx % 4;
	Plot.State = ECountyCropPlotState::Empty;
	CropPlots.Add(Plot);
	RebuildVisualModules();
	return true;
}

bool ACountyFarmEstate::TillPlot(const int32 PlotId)
{
	FCountyCropPlotRecord* Plot = FindPlotMutable(PlotId);
	if (!Plot)
	{
		return false;
	}
	if (Plot->State != ECountyCropPlotState::Empty
		&& Plot->State != ECountyCropPlotState::Harvested
		&& Plot->State != ECountyCropPlotState::Resting
		&& Plot->State != ECountyCropPlotState::Blighted)
	{
		return false;
	}

	const float TillMult = Equipment.GetTillageEfficiencyMultiplier();
	Plot->State = ECountyCropPlotState::Tilled;
	Plot->AccumulatedGDD = 0.0f;
	Plot->GrowthProgress = 0.0f;
	Plot->bHarvestClaimed = false;
	Plot->CropHealth = 100;
	Plot->Soil.WeedPressure = FMath::Max(0.0f, Plot->Soil.WeedPressure - 18.0f * TillMult);
	Plot->Soil.PestBlightRisk = FMath::Max(0.0f, Plot->Soil.PestBlightRisk - 8.0f);
	Plot->Soil.LastActionDay = CurrentDay;
	Equipment.FuelLevel = FMath::Max(0.0f, Equipment.FuelLevel - 2.0f);
	Equipment.ConditionHealth = FMath::Max(20.0f, Equipment.ConditionHealth - 0.6f);
	RefreshSignText();
	return true;
}

void ACountyFarmEstate::UpdatePlotRotationBonus(FCountyCropPlotRecord& Plot, const ECountyCropVariety NextVariety) const
{
	const FCountyCropSpec Spec = GetCropSpec(NextVariety);
	const ECountyCropFamily Prev = Plot.Soil.LastCropFamily;

	if (Prev == ECountyCropFamily::None)
	{
		Plot.RotationBonusBps = 0;
		Plot.Soil.ConsecutiveSameFamilyCount = 0;
		return;
	}

	if (Prev == Spec.Family)
	{
		Plot.Soil.ConsecutiveSameFamilyCount += 1;
		// Monoculture penalty increases each repeat season
		Plot.RotationBonusBps = -FMath::Min(2500, Plot.Soil.ConsecutiveSameFamilyCount * 900);
		Plot.Soil.PestBlightRisk = FMath::Clamp(Plot.Soil.PestBlightRisk + 12.0f, 0.0f, 100.0f);
	}
	else
	{
		Plot.Soil.ConsecutiveSameFamilyCount = 0;
		// Following a nitrogen-fixing legume gives an extra strong rotation bonus!
		if (Prev == ECountyCropFamily::Legume && Spec.Family == ECountyCropFamily::Grain)
		{
			Plot.RotationBonusBps = 2200;
		}
		else if (Prev == ECountyCropFamily::Legume)
		{
			Plot.RotationBonusBps = 1800;
		}
		else
		{
			Plot.RotationBonusBps = 1200;
		}
		Plot.Soil.PestBlightRisk = FMath::Max(0.0f, Plot.Soil.PestBlightRisk - 6.0f);
	}
}

void ACountyFarmEstate::RecalculatePlotQuality(FCountyCropPlotRecord& Plot) const
{
	const FCountyCropSpec Spec = GetCropSpec(Plot.Variety);
	float Score = 78.0f;

	// Moisture window check
	if (Plot.Soil.Moisture >= Spec.IdealMoistureMin && Plot.Soil.Moisture <= Spec.IdealMoistureMax)
	{
		Score += 6.0f;
	}
	else
	{
		Score -= FMath::Min(18.0f, FMath::Abs(Plot.Soil.Moisture - (Spec.IdealMoistureMin + Spec.IdealMoistureMax) * 0.5f) * 0.45f);
	}

	// pH window check
	if (Plot.Soil.PH >= Spec.IdealPHMin && Plot.Soil.PH <= Spec.IdealPHMax)
	{
		Score += 5.0f;
	}
	else
	{
		Score -= 10.0f;
	}

	// Organic matter & NPK support
	Score += FMath::Clamp((Plot.Soil.OrganicMatter - 40.0f) * 0.18f, -6.0f, 10.0f);
	Score += static_cast<float>(Plot.RotationBonusBps) / 250.0f;

	// Weed & blight drag
	Score -= Plot.Soil.WeedPressure * 0.16f;
	Score -= Plot.Soil.PestBlightRisk * 0.22f;

	// Health adjustment
	Score += (static_cast<float>(Plot.CropHealth) - 85.0f) * 0.25f;
	Plot.PredictedQuality = FMath::Clamp(FMath::RoundToInt(Score), 25, 100);
}

bool ACountyFarmEstate::PlantCrop(
	const int32 PlotId,
	const ECountyCropVariety Variety,
	const bool bEnforceSeasonWindow)
{
	FCountyCropPlotRecord* Plot = FindPlotMutable(PlotId);
	if (!Plot || (Plot->State != ECountyCropPlotState::Tilled && Plot->State != ECountyCropPlotState::Empty))
	{
		return false;
	}

	const FCountyCropSpec Spec = GetCropSpec(Variety);
	if (bEnforceSeasonWindow && !Spec.CanPlantInSeason(CurrentSeason))
	{
		return false;
	}

	if (!TryDebit(Spec.SeedCostCents, FString::Printf(TEXT("Plant %s (Plot %d)"), *Spec.DisplayName, PlotId)))
	{
		return false;
	}
	LifetimeExpensesCents += Spec.SeedCostCents;

	UpdatePlotRotationBonus(*Plot, Variety);

	Plot->Variety = Variety;
	Plot->State = ECountyCropPlotState::Planted;
	Plot->PlantedDay = CurrentDay;
	Plot->AccumulatedGDD = 0.0f;
	Plot->GrowthProgress = 0.0f;
	Plot->CropHealth = 96;
	Plot->bHarvestClaimed = false;
	Plot->Soil.DaysFallow = 0;
	Plot->Soil.LastActionDay = CurrentDay;

	RecalculatePlotQuality(*Plot);
	RebuildVisualModules();
	return true;
}

bool ACountyFarmEstate::ApplySoilAction(const int32 PlotId, const ECountySoilAction Action)
{
	FCountyCropPlotRecord* Plot = FindPlotMutable(PlotId);
	if (!Plot)
	{
		return false;
	}

	FCountyCropSoilState& Soil = Plot->Soil;
	Soil.LastActionDay = CurrentDay;

	switch (Action)
	{
	case ECountySoilAction::Irrigate:
	{
		const int32 WaterCost = FMath::Max(2, 10 - Equipment.IrrigationTier * 2);
		if (WaterTankUnits < WaterCost)
		{
			return false;
		}
		WaterTankUnits -= WaterCost;
		Soil.Moisture = FMath::Clamp(Soil.Moisture + 22.0f + Equipment.IrrigationTier * 4.0f, 0.0f, 100.0f);
		break;
	}
	case ECountySoilAction::FertilizeSyntheticNPK:
	{
		if (!TryDebit(3800, TEXT("Synthetic NPK Fertilizer"))) return false;
		LifetimeExpensesCents += 3800;
		Soil.Nitrogen = FMath::Clamp(Soil.Nitrogen + 26.0f, 0.0f, 100.0f);
		Soil.Phosphorus = FMath::Clamp(Soil.Phosphorus + 18.0f, 0.0f, 100.0f);
		Soil.Potassium = FMath::Clamp(Soil.Potassium + 18.0f, 0.0f, 100.0f);
		Soil.PH = FMath::Clamp(Soil.PH - 0.12f, 4.5f, 8.5f);
		// Breaks organic compliance streak!
		Soil.bOrganicCompliant = false;
		OrganicTracker.bCertified = false;
		OrganicTracker.CompliantDays = 0;
		++OrganicTracker.ViolationCount;
		OrganicTracker.LastViolationReason = FString::Printf(TEXT("Synthetic NPK applied to Plot %d on Day %d"), PlotId, CurrentDay);
		break;
	}
	case ECountySoilAction::FertilizeOrganicCompost:
	{
		if (CompostStockUnits < 4)
		{
			return false;
		}
		CompostStockUnits -= 4;
		Soil.Nitrogen = FMath::Clamp(Soil.Nitrogen + 16.0f, 0.0f, 100.0f);
		Soil.Phosphorus = FMath::Clamp(Soil.Phosphorus + 12.0f, 0.0f, 100.0f);
		Soil.Potassium = FMath::Clamp(Soil.Potassium + 14.0f, 0.0f, 100.0f);
		Soil.OrganicMatter = FMath::Clamp(Soil.OrganicMatter + 12.0f, 0.0f, 100.0f);
		Soil.Moisture = FMath::Clamp(Soil.Moisture + 4.0f, 0.0f, 100.0f);
		break;
	}
	case ECountySoilAction::ApplyLime:
	{
		if (!TryDebit(1900, TEXT("Agricultural Lime"))) return false;
		LifetimeExpensesCents += 1900;
		Soil.PH = FMath::Clamp(Soil.PH + 0.55f, 4.5f, 8.5f);
		break;
	}
	case ECountySoilAction::ManualWeedControl:
	{
		Soil.WeedPressure = FMath::Max(0.0f, Soil.WeedPressure - 35.0f);
		break;
	}
	case ECountySoilAction::OrganicPestTreatment:
	{
		if (!TryDebit(2900, TEXT("Organic Neem/Beneficial Insect Treatment"))) return false;
		LifetimeExpensesCents += 2900;
		Soil.PestBlightRisk = FMath::Max(0.0f, Soil.PestBlightRisk - 28.0f);
		Plot->CropHealth = FMath::Clamp(Plot->CropHealth + 8, 10, 100);
		break;
	}
	case ECountySoilAction::SyntheticPesticide:
	{
		if (!TryDebit(2200, TEXT("Synthetic Pesticide"))) return false;
		LifetimeExpensesCents += 2200;
		Soil.PestBlightRisk = FMath::Max(0.0f, Soil.PestBlightRisk - 48.0f);
		Plot->CropHealth = FMath::Clamp(Plot->CropHealth + 12, 10, 100);
		Soil.bOrganicCompliant = false;
		OrganicTracker.bCertified = false;
		OrganicTracker.CompliantDays = 0;
		++OrganicTracker.ViolationCount;
		OrganicTracker.LastViolationReason = FString::Printf(TEXT("Synthetic pesticide applied to Plot %d on Day %d"), PlotId, CurrentDay);
		break;
	}
	case ECountySoilAction::SowCoverCrop:
	{
		if (!TryDebit(1400, TEXT("Clover Cover Crop Seed"))) return false;
		LifetimeExpensesCents += 1400;
		Soil.Nitrogen = FMath::Clamp(Soil.Nitrogen + 18.0f, 0.0f, 100.0f);
		Soil.OrganicMatter = FMath::Clamp(Soil.OrganicMatter + 10.0f, 0.0f, 100.0f);
		Soil.WeedPressure = FMath::Max(0.0f, Soil.WeedPressure - 20.0f);
		Soil.LastCropFamily = ECountyCropFamily::Legume;
		break;
	}
	default:
		return false;
	}

	RecalculatePlotQuality(*Plot);
	return true;
}

bool ACountyFarmEstate::HarvestPlot(const int32 PlotId, FCountyFarmStorageLot& OutLot)
{
	FCountyCropPlotRecord* Plot = FindPlotMutable(PlotId);
	if (!Plot || Plot->State != ECountyCropPlotState::Ready || Plot->bHarvestClaimed)
	{
		return false;
	}

	const FCountyCropSpec Spec = GetCropSpec(Plot->Variety);
	const float RotationMult = 1.0f + static_cast<float>(Plot->RotationBonusBps) / 10000.0f;
	const float HealthMult = 0.55f + (static_cast<float>(Plot->CropHealth) / 100.0f) * 0.50f;
	const float HarvestEff = Equipment.GetHarvestEfficiencyMultiplier();

	const float RawYield = static_cast<float>(Spec.BaseYieldUnits) * RotationMult * HealthMult * FMath::Min(1.35f, HarvestEff);
	const int32 FinalUnits = FMath::Max(4, FMath::RoundToInt(RawYield));

	RecalculatePlotQuality(*Plot);

	// Update soil NPK depletion or legume nitrogen fixation!
	if (Spec.bNitrogenFixer)
	{
		Plot->Soil.Nitrogen = FMath::Clamp(Plot->Soil.Nitrogen + 18.0f, 0.0f, 100.0f);
	}
	else
	{
		Plot->Soil.Nitrogen = FMath::Max(5.0f, Plot->Soil.Nitrogen - Spec.NitrogenDemand);
	}
	Plot->Soil.Phosphorus = FMath::Max(5.0f, Plot->Soil.Phosphorus - Spec.PhosphorusDemand);
	Plot->Soil.Potassium = FMath::Max(5.0f, Plot->Soil.Potassium - Spec.PotassiumDemand);
	Plot->Soil.LastCropFamily = Spec.Family;

	// Create stored lot in ideal/best storage zone
	const ECountyFarmStorageZone Zone = SelectBestAvailableZone(Spec.ProductType);
	FCountyFarmStorageLot Lot;
	Lot.LotId = MakeNextId(TEXT("LOT"));
	Lot.ProductType = Spec.ProductType;
	Lot.InitialUnits = FinalUnits;
	Lot.RemainingUnits = FinalUnits;
	Lot.QualityScore = Plot->PredictedQuality;
	Lot.HarvestedDay = CurrentDay;
	Lot.Zone = Zone;
	Lot.EffectiveSpoilageDays = ComputeEffectiveSpoilageDays(Spec.ProductType, Zone);
	Lot.Freshness = 1.0f;
	Lot.bOrganicCertified = OrganicTracker.bCertified && Plot->Soil.bOrganicCompliant;
	Lot.UnitCostBasisCents = FMath::Max<int64>(20, Spec.SeedCostCents / FMath::Max(1, FinalUnits));

	StorageLots.Add(Lot);
	OutLot = Lot;

	// Guard against double harvest
	Plot->bHarvestClaimed = true;
	Plot->LifetimeHarvestUnits += FinalUnits;
	LifetimeUnitsHarvested += FinalUnits;
	Plot->State = ECountyCropPlotState::Harvested;
	Plot->GrowthProgress = 0.0f;
	Plot->AccumulatedGDD = 0.0f;

	RebuildVisualModules();
	return true;
}

bool ACountyFarmEstate::RestPlot(const int32 PlotId)
{
	FCountyCropPlotRecord* Plot = FindPlotMutable(PlotId);
	if (!Plot)
	{
		return false;
	}
	if (Plot->State != ECountyCropPlotState::Harvested && Plot->State != ECountyCropPlotState::Empty)
	{
		return false;
	}
	Plot->State = ECountyCropPlotState::Resting;
	Plot->Soil.DaysFallow += 1;
	Plot->Soil.OrganicMatter = FMath::Clamp(Plot->Soil.OrganicMatter + 2.5f, 0.0f, 100.0f);
	Plot->Soil.PestBlightRisk = FMath::Max(0.0f, Plot->Soil.PestBlightRisk - 4.0f);
	return true;
}

FCountyFarmWeatherSnapshot ACountyFarmEstate::RollDeterministicWeather(const int32 Day, const ECountyFarmSeason Season) const
{
	const uint32 Hash = HashDeterministic(static_cast<uint32>(WeatherSeed) ^ (static_cast<uint32>(Day) * 2654435761U));
	const int32 Roll = static_cast<int32>(Hash % 100);

	FCountyFarmWeatherSnapshot W;
	W.Day = Day;
	W.Season = Season;

	switch (Season)
	{
	case ECountyFarmSeason::Spring: W.HighTempC = 19.0f; W.LowTempC = 9.0f;  W.GDDGained = 13.0f; W.HumidityPercent = 62.0f; break;
	case ECountyFarmSeason::Summer: W.HighTempC = 29.0f; W.LowTempC = 17.0f; W.GDDGained = 22.0f; W.HumidityPercent = 54.0f; break;
	case ECountyFarmSeason::Fall:   W.HighTempC = 17.0f; W.LowTempC = 8.0f;  W.GDDGained = 11.0f; W.HumidityPercent = 60.0f; break;
	case ECountyFarmSeason::Winter:
	default:                        W.HighTempC = 6.0f;  W.LowTempC = -2.0f; W.GDDGained = 4.0f;  W.HumidityPercent = 68.0f; break;
	}

	if (Roll < 18)
	{
		W.Event = ECountyFarmWeatherEvent::IdealSun;
		W.GDDGained *= 1.25f;
		W.RainfallMm = 0.0f;
	}
	else if (Roll < 42)
	{
		W.Event = ECountyFarmWeatherEvent::LightRain;
		W.RainfallMm = 8.0f;
		W.HumidityPercent += 14.0f;
	}
	else if (Roll < 52)
	{
		W.Event = ECountyFarmWeatherEvent::HeavyStorm;
		W.RainfallMm = 26.0f;
		W.GDDGained *= 0.80f;
		W.HumidityPercent += 24.0f;
	}
	else if (Roll < 60 && Season == ECountyFarmSeason::Summer)
	{
		W.Event = ECountyFarmWeatherEvent::Heatwave;
		W.HighTempC += 6.0f;
		W.GDDGained *= 1.15f;
		W.HumidityPercent = 34.0f;
	}
	else if (Roll < 66 && Season == ECountyFarmSeason::Spring)
	{
		W.Event = ECountyFarmWeatherEvent::LateFrost;
		W.LowTempC = -1.0f;
		W.GDDGained *= 0.45f;
	}
	else if (Roll < 74 && (Season == ECountyFarmSeason::Summer || Season == ECountyFarmSeason::Fall))
	{
		W.Event = ECountyFarmWeatherEvent::Drought;
		W.RainfallMm = 0.0f;
		W.HumidityPercent = 30.0f;
	}
	else
	{
		W.Event = ECountyFarmWeatherEvent::Clear;
		W.RainfallMm = 1.0f;
	}

	W.HumidityPercent = FMath::Clamp(W.HumidityPercent, 20.0f, 96.0f);
	return W;
}

void ACountyFarmEstate::AdvanceFarmDays(const int32 DaysElapsed, const bool bApplyOfflineCap)
{
	EnsureFarmInitialized();
	const int32 SafeDays = bApplyOfflineCap
		? FMath::Clamp(DaysElapsed, 0, MaxOfflineCatchupDays)
		: FMath::Clamp(DaysElapsed, 0, 120);

	for (int32 i = 0; i < SafeDays; ++i)
	{
		SimulateSingleDay();
	}
	RebuildVisualModules();
}

void ACountyFarmEstate::SimulateSingleDay()
{
	++CurrentDay;
	const int32 SeasonIdx = ((CurrentDay - 1) / DaysPerSeason) % 4;
	CurrentSeason = static_cast<ECountyFarmSeason>(SeasonIdx);
	LastWeather = RollDeterministicWeather(CurrentDay, CurrentSeason);

	// Track organic compliance streak across all plots
	bool bAllCompliant = true;
	for (const FCountyCropPlotRecord& Plot : CropPlots)
	{
		if (!Plot.Soil.bOrganicCompliant)
		{
			bAllCompliant = false;
			break;
		}
	}
	if (bAllCompliant)
	{
		++OrganicTracker.CompliantDays;
	}

	// Refill small rainwater reserve naturally
	WaterTankUnits = FMath::Min(400, WaterTankUnits + FMath::RoundToInt(LastWeather.RainfallMm * 1.5f));

	// Update every crop plot
	for (FCountyCropPlotRecord& Plot : CropPlots)
	{
		FCountyCropSoilState& Soil = Plot.Soil;
		Soil.Moisture = FMath::Clamp(Soil.Moisture + LastWeather.RainfallMm * 0.9f - (LastWeather.HighTempC * 0.25f), 5.0f, 100.0f);
		Soil.WeedPressure = FMath::Clamp(Soil.WeedPressure + 2.2f, 0.0f, 100.0f);

		if (LastWeather.HumidityPercent > 75.0f)
		{
			Soil.PestBlightRisk = FMath::Clamp(Soil.PestBlightRisk + 3.5f, 0.0f, 100.0f);
		}
		else
		{
			Soil.PestBlightRisk = FMath::Max(0.0f, Soil.PestBlightRisk - 0.6f);
		}

		if (Plot.State == ECountyCropPlotState::Resting)
		{
			++Soil.DaysFallow;
			Soil.OrganicMatter = FMath::Clamp(Soil.OrganicMatter + 0.8f, 0.0f, 100.0f);
		}

		if (Plot.State == ECountyCropPlotState::Planted || Plot.State == ECountyCropPlotState::Growing)
		{
			const FCountyCropSpec Spec = GetCropSpec(Plot.Variety);
			float StressFactor = 1.0f;

			if (Soil.Moisture < Spec.IdealMoistureMin)
			{
				StressFactor *= 0.65f;
				Plot.CropHealth = FMath::Max(15, Plot.CropHealth - 4);
			}
			else if (Soil.Moisture > Spec.IdealMoistureMax + 12.0f)
			{
				StressFactor *= 0.80f;
				Plot.CropHealth = FMath::Max(15, Plot.CropHealth - 2);
			}

			if (LastWeather.Event == ECountyFarmWeatherEvent::LateFrost && !Spec.bPerennial)
			{
				StressFactor *= 0.50f;
				Plot.CropHealth = FMath::Max(15, Plot.CropHealth - 8);
			}
			if (LastWeather.Event == ECountyFarmWeatherEvent::HeavyStorm)
			{
				Plot.CropHealth = FMath::Max(15, Plot.CropHealth - 4);
			}

			if (Soil.PestBlightRisk >= 85.0f)
			{
				Plot.State = ECountyCropPlotState::Blighted;
				Plot.CropHealth = 20;
				continue;
			}

			Plot.AccumulatedGDD += LastWeather.GDDGained * StressFactor;
			Plot.GrowthProgress = FMath::Clamp(Plot.AccumulatedGDD / FMath::Max(1.0f, Spec.RequiredGDD), 0.0f, 1.0f);
			Plot.State = (Plot.GrowthProgress >= 1.0f)
				? ECountyCropPlotState::Ready
				: ECountyCropPlotState::Growing;

			RecalculatePlotQuality(Plot);
		}
	}

	// Update livestock pens: consumption, welfare, output & manure compost generation
	for (FCountyLivestockPenRecord& Pen : LivestockPens)
	{
		if (Pen.HeadCount <= 0)
		{
			continue;
		}
		const FCountyLivestockSpec Spec = GetLivestockSpec(Pen.Species);
		Pen.AverageAgeDays += 1;

		Pen.FeedLevel = FMath::Max(0.0f, Pen.FeedLevel - FMath::Min(18.0f, Spec.DailyFeedPerHead * 4.0f));
		Pen.WaterLevel = FMath::Max(0.0f, Pen.WaterLevel - FMath::Min(20.0f, Spec.DailyWaterPerHead * 4.5f));
		Pen.Hygiene = FMath::Max(10.0f, Pen.Hygiene - 3.5f);
		Pen.ShelterHealth = FMath::Max(20.0f, Pen.ShelterHealth - (LastWeather.Event == ECountyFarmWeatherEvent::HeavyStorm ? 5.0f : 0.6f));

		if (Pen.Hygiene < 35.0f || Pen.FeedLevel < 20.0f || Pen.WaterLevel < 20.0f)
		{
			Pen.bHealthAlert = true;
		}

		const float Welfare =
			((Pen.FeedLevel >= 35.0f) ? 1.0f : 0.55f)
			* ((Pen.WaterLevel >= 35.0f) ? 1.0f : 0.55f)
			* (Pen.bHealthAlert ? 0.65f : 1.0f)
			* (0.75f + (static_cast<float>(Pen.GeneticsScore) / 100.0f) * 0.45f);

		Pen.PendingPrimaryOutput += static_cast<float>(Pen.HeadCount) * Spec.DailyPrimaryYieldPerHead * Welfare;
		Pen.PendingCompostOutput += static_cast<float>(Pen.HeadCount) * Spec.DailyCompostPerHead;
		Pen.BreedingProgress = FMath::Clamp(Pen.BreedingProgress + (1.0f / FMath::Max(1, Spec.BreedingCycleDays)), 0.0f, 1.0f);
	}

	// Daily storage spoilage check
	RunSpoilageCheck(1);
}

bool ACountyFarmEstate::ApplyForOrganicCertification(FString& OutReason)
{
	if (OrganicTracker.bCertified)
	{
		OutReason = TEXT("Farm is already county organic certified.");
		return true;
	}
	if (OrganicTracker.CompliantDays < OrganicTracker.RequiredDaysForCert)
	{
		OutReason = FString::Printf(
			TEXT("Requires %d compliant days (%d/%d complete)."),
			OrganicTracker.RequiredDaysForCert,
			OrganicTracker.CompliantDays,
			OrganicTracker.RequiredDaysForCert);
		return false;
	}
	if (!TryDebit(OrganicTracker.CertificationFeeCents, TEXT("County Organic Certification Fee")))
	{
		OutReason = TEXT("Insufficient funds for certification fee.");
		return false;
	}
	LifetimeExpensesCents += OrganicTracker.CertificationFeeCents;
	OrganicTracker.bCertified = true;
	OrganicTracker.CertificationDay = CurrentDay;
	OutReason = TEXT("Greenvalley Farm achieved County Organic Certification!");
	return true;
}

// =========================================================================
// Equipment Upgrades
// =========================================================================

bool ACountyFarmEstate::UpgradeTractorTier()
{
	if (Equipment.TractorTier >= 4) return false;
	const int64 Cost = 350000LL * Equipment.TractorTier;
	if (!TryDebit(Cost, TEXT("Upgrade Tractor Tier"))) return false;
	LifetimeExpensesCents += Cost;
	++Equipment.TractorTier;
	return true;
}

bool ACountyFarmEstate::UpgradeIrrigationTier()
{
	if (Equipment.IrrigationTier >= 4) return false;
	const int64 Cost = 220000LL * Equipment.IrrigationTier;
	if (!TryDebit(Cost, TEXT("Upgrade Irrigation Tier"))) return false;
	LifetimeExpensesCents += Cost;
	++Equipment.IrrigationTier;
	return true;
}

bool ACountyFarmEstate::UpgradeColdStorageTier()
{
	if (Equipment.ColdStorageTier >= 4) return false;
	const int64 Cost = 280000LL * Equipment.ColdStorageTier;
	if (!TryDebit(Cost, TEXT("Upgrade Cold Storage Tier"))) return false;
	LifetimeExpensesCents += Cost;
	++Equipment.ColdStorageTier;
	return true;
}

bool ACountyFarmEstate::RefuelAndServiceTractor()
{
	if (!TryDebit(12500, TEXT("Tractor Fuel & Maintenance Service"))) return false;
	LifetimeExpensesCents += 12500;
	Equipment.FuelLevel = 100.0f;
	Equipment.ConditionHealth = 100.0f;
	return true;
}

// =========================================================================
// Livestock Pens Engine
// =========================================================================

bool ACountyFarmEstate::BuyLivestock(const ECountyLivestockSpecies Species, const int32 HeadCount)
{
	EnsureFarmInitialized();
	if (HeadCount <= 0) return false;

	FCountyLivestockPenRecord* TargetPen = nullptr;
	for (FCountyLivestockPenRecord& Pen : LivestockPens)
	{
		if (Pen.Species == Species)
		{
			TargetPen = &Pen;
			break;
		}
	}
	if (!TargetPen || (TargetPen->HeadCount + HeadCount) > TargetPen->MaxCapacity)
	{
		return false;
	}

	const FCountyLivestockSpec Spec = GetLivestockSpec(Species);
	const int64 TotalCost = Spec.HeadPurchaseCostCents * HeadCount;
	if (!TryDebit(TotalCost, FString::Printf(TEXT("Purchase %d %s"), HeadCount, *Spec.DisplayName)))
	{
		return false;
	}
	LifetimeExpensesCents += TotalCost;
	TargetPen->HeadCount += HeadCount;
	RebuildVisualModules();
	return true;
}

bool ACountyFarmEstate::RestockAnimalFeed(const int32 Units)
{
	if (Units <= 0) return false;
	const int64 Cost = AnimalFeedUnitCostCents * Units;
	if (!TryDebit(Cost, TEXT("Restock Animal Feed"))) return false;
	LifetimeExpensesCents += Cost;
	AnimalFeedStockUnits += Units;
	return true;
}

bool ACountyFarmEstate::FeedAndWaterPen(const int32 PenId)
{
	FCountyLivestockPenRecord* Pen = FindPenMutable(PenId);
	if (!Pen || Pen->HeadCount <= 0) return false;

	const FCountyLivestockSpec Spec = GetLivestockSpec(Pen->Species);
	const int32 FeedNeeded = FMath::Max(1, FMath::RoundToInt(Spec.DailyFeedPerHead * Pen->HeadCount));
	if (AnimalFeedStockUnits < FeedNeeded)
	{
		return false;
	}

	AnimalFeedStockUnits -= FeedNeeded;
	Pen->FeedLevel = 100.0f;
	Pen->WaterLevel = 100.0f;
	WaterTankUnits = FMath::Max(0, WaterTankUnits - FMath::Max(1, FMath::RoundToInt(Spec.DailyWaterPerHead * Pen->HeadCount)));
	return true;
}

bool ACountyFarmEstate::RepairAndCleanPen(const int32 PenId)
{
	FCountyLivestockPenRecord* Pen = FindPenMutable(PenId);
	if (!Pen) return false;
	Pen->Hygiene = 100.0f;
	Pen->ShelterHealth = 100.0f;
	return true;
}

bool ACountyFarmEstate::RunVetCheck(const int32 PenId)
{
	FCountyLivestockPenRecord* Pen = FindPenMutable(PenId);
	if (!Pen || Pen->HeadCount <= 0) return false;
	const FCountyLivestockSpec Spec = GetLivestockSpec(Pen->Species);
	if (!TryDebit(Spec.VetCheckCostCents, FString::Printf(TEXT("Vet Check: %s"), *Spec.DisplayName)))
	{
		return false;
	}
	LifetimeExpensesCents += Spec.VetCheckCostCents;
	Pen->bHealthAlert = false;
	Pen->LastVetCheckDay = CurrentDay;
	Pen->GeneticsScore = FMath::Clamp(Pen->GeneticsScore + 3, 20, 100);
	return true;
}

bool ACountyFarmEstate::CollectPenOutputs(const int32 PenId, int32& OutPrimaryUnits, int32& OutCompostUnits)
{
	OutPrimaryUnits = 0;
	OutCompostUnits = 0;
	FCountyLivestockPenRecord* Pen = FindPenMutable(PenId);
	if (!Pen) return false;

	OutPrimaryUnits = FMath::FloorToInt(Pen->PendingPrimaryOutput);
	OutCompostUnits = FMath::FloorToInt(Pen->PendingCompostOutput);
	if (OutPrimaryUnits <= 0 && OutCompostUnits <= 0)
	{
		return false;
	}

	const FCountyLivestockSpec Spec = GetLivestockSpec(Pen->Species);
	if (OutPrimaryUnits > 0)
	{
		Pen->PendingPrimaryOutput -= static_cast<float>(OutPrimaryUnits);
		const ECountyFarmStorageZone Zone = SelectBestAvailableZone(Spec.PrimaryProduct);
		FCountyFarmStorageLot Lot;
		Lot.LotId = MakeNextId(TEXT("LOT"));
		Lot.ProductType = Spec.PrimaryProduct;
		Lot.InitialUnits = OutPrimaryUnits;
		Lot.RemainingUnits = OutPrimaryUnits;
		Lot.QualityScore = FMath::Clamp(68 + Pen->GeneticsScore / 4 + (Pen->bHealthAlert ? -15 : 6), 35, 100);
		Lot.HarvestedDay = CurrentDay;
		Lot.Zone = Zone;
		Lot.EffectiveSpoilageDays = ComputeEffectiveSpoilageDays(Spec.PrimaryProduct, Zone);
		Lot.Freshness = 1.0f;
		Lot.bOrganicCertified = OrganicTracker.bCertified;
		Lot.UnitCostBasisCents = AnimalFeedUnitCostCents;
		StorageLots.Add(Lot);
		LifetimeUnitsHarvested += OutPrimaryUnits;
	}

	if (OutCompostUnits > 0)
	{
		Pen->PendingCompostOutput -= static_cast<float>(OutCompostUnits);
		// Feed manure compost right back into the soil fertilizer stockpile!
		CompostStockUnits += OutCompostUnits;
	}
	return true;
}

bool ACountyFarmEstate::BreedLivestockPen(const int32 PenId, int32& OutOffspringBorn)
{
	OutOffspringBorn = 0;
	FCountyLivestockPenRecord* Pen = FindPenMutable(PenId);
	if (!Pen || Pen->HeadCount < 2 || Pen->BreedingProgress < 1.0f || Pen->bHealthAlert)
	{
		return false;
	}
	const int32 SpaceLeft = Pen->MaxCapacity - Pen->HeadCount;
	if (SpaceLeft <= 0)
	{
		return false;
	}

	OutOffspringBorn = FMath::Min(SpaceLeft, FMath::Max(1, Pen->HeadCount / 4));
	Pen->HeadCount += OutOffspringBorn;
	Pen->BreedingProgress = 0.0f;
	Pen->GeneticsScore = FMath::Clamp(Pen->GeneticsScore + 4, 20, 100);
	return true;
}

int64 ACountyFarmEstate::CalculateLivestockAuctionValueCents(const int32 PenId, const int32 HeadCount) const
{
	for (const FCountyLivestockPenRecord& Pen : LivestockPens)
	{
		if (Pen.PenId == PenId && HeadCount > 0 && HeadCount <= Pen.HeadCount)
		{
			const FCountyLivestockSpec Spec = GetLivestockSpec(Pen.Species);
			const int32 GeneticsMultBps = 7500 + Pen.GeneticsScore * 60;
			const int32 HealthMultBps = Pen.bHealthAlert ? 7200 : 10000;
			const int64 PerHead = MulBpsFarm(MulBpsFarm(Spec.BaseAuctionValueCents, GeneticsMultBps), HealthMultBps);
			return PerHead * HeadCount;
		}
	}
	return 0;
}

bool ACountyFarmEstate::SellLivestockAtAuction(const int32 PenId, const int32 HeadCount, int64& OutProceedsCents)
{
	OutProceedsCents = 0;
	FCountyLivestockPenRecord* Pen = FindPenMutable(PenId);
	if (!Pen || HeadCount <= 0 || HeadCount > Pen->HeadCount)
	{
		return false;
	}

	OutProceedsCents = CalculateLivestockAuctionValueCents(PenId, HeadCount);
	if (OutProceedsCents <= 0)
	{
		return false;
	}

	Pen->HeadCount -= HeadCount;
	Pen->LifetimeRevenueCents += OutProceedsCents;
	LifetimeRevenueCents += OutProceedsCents;
	CreditRevenue(OutProceedsCents, FString::Printf(TEXT("Livestock Auction: %d %s"), HeadCount, *LivestockSpeciesToLabel(Pen->Species)));
	RebuildVisualModules();
	return true;
}

// =========================================================================
// Cold Storage, Spoilage & Farmers Market Engine
// =========================================================================

int32 ACountyFarmEstate::ComputeEffectiveSpoilageDays(const ECountyFarmProductType ProductType, const ECountyFarmStorageZone Zone) const
{
	const int32 Base = GetProductAmbientSpoilageDays(ProductType);
	float ZoneMult = 1.0f;
	switch (Zone)
	{
	case ECountyFarmStorageZone::AmbientBarn:   ZoneMult = 1.0f; break;
	case ECountyFarmStorageZone::RootCellar:    ZoneMult = 1.75f; break;
	case ECountyFarmStorageZone::GrainSilo:     ZoneMult = 2.25f; break;
	case ECountyFarmStorageZone::ColdStorage:   ZoneMult = 2.40f * Equipment.GetSpoilageResistanceMultiplier(); break;
	case ECountyFarmStorageZone::WalkInFreezer: ZoneMult = 4.50f * Equipment.GetSpoilageResistanceMultiplier(); break;
	default: break;
	}
	return FMath::Max(2, FMath::RoundToInt(static_cast<float>(Base) * ZoneMult));
}

ECountyFarmStorageZone ACountyFarmEstate::SelectBestAvailableZone(const ECountyFarmProductType ProductType) const
{
	switch (ProductType)
	{
	case ECountyFarmProductType::WinterWheat:
	case ECountyFarmProductType::Soybeans:
	case ECountyFarmProductType::Sunflowers:
		return ECountyFarmStorageZone::GrainSilo;
	case ECountyFarmProductType::Potatoes:
	case ECountyFarmProductType::Pumpkins:
	case ECountyFarmProductType::Garlic:
		return ECountyFarmStorageZone::RootCellar;
	case ECountyFarmProductType::Strawberries:
	case ECountyFarmProductType::Blueberries:
	case ECountyFarmProductType::SweetCorn:
	case ECountyFarmProductType::Tomatoes:
	case ECountyFarmProductType::Apples:
	case ECountyFarmProductType::Milk:
	case ECountyFarmProductType::GoatMilk:
	case ECountyFarmProductType::Beef:
		return ECountyFarmStorageZone::ColdStorage;
	default:
		return ECountyFarmStorageZone::AmbientBarn;
	}
}

int32 ACountyFarmEstate::RunSpoilageCheck(const int32 DaysAged)
{
	const int32 SafeDays = FMath::Max(0, DaysAged);
	int32 TotalSpoiled = 0;

	for (FCountyFarmStorageLot& Lot : StorageLots)
	{
		if (Lot.RemainingUnits <= 0 || SafeDays == 0)
		{
			continue;
		}
		const float Decay = static_cast<float>(SafeDays) / static_cast<float>(FMath::Max(1, Lot.EffectiveSpoilageDays));
		Lot.Freshness = FMath::Clamp(Lot.Freshness - Decay, 0.0f, 1.0f);

		if (Lot.Freshness <= 0.0f)
		{
			TotalSpoiled += Lot.RemainingUnits;
			Lot.SpoiledUnits += Lot.RemainingUnits;
			Lot.RemainingUnits = 0;
		}
		else if (Lot.Freshness < 0.30f)
		{
			const int32 PartialSpoil = FMath::Max(1, Lot.RemainingUnits / 4);
			const int32 Clamped = FMath::Min(PartialSpoil, Lot.RemainingUnits);
			Lot.RemainingUnits -= Clamped;
			Lot.SpoiledUnits += Clamped;
			TotalSpoiled += Clamped;
		}
	}

	LifetimeUnitsSpoiled += TotalSpoiled;
	return TotalSpoiled;
}

void ACountyFarmEstate::GetActiveFestivalInfo(FString& OutFestivalName, float& OutDemandMultiplier) const
{
	const int32 DayOfSeason = ((CurrentDay - 1) % DaysPerSeason) + 1;
	OutFestivalName = TEXT("Regular Market Day");
	OutDemandMultiplier = 1.0f;

	if (CurrentSeason == ECountyFarmSeason::Spring && DayOfSeason >= 18 && DayOfSeason <= 22)
	{
		OutFestivalName = TEXT("Spring Blossom Market");
		OutDemandMultiplier = 1.35f;
	}
	else if (CurrentSeason == ECountyFarmSeason::Summer && DayOfSeason >= 12 && DayOfSeason <= 16)
	{
		OutFestivalName = TEXT("Summer Berry Jubilee");
		OutDemandMultiplier = 1.45f;
	}
	else if (CurrentSeason == ECountyFarmSeason::Fall && DayOfSeason >= 20 && DayOfSeason <= 26)
	{
		OutFestivalName = TEXT("Autumn Harvest & Pumpkin Fest");
		OutDemandMultiplier = 1.65f;
	}
	else if (CurrentSeason == ECountyFarmSeason::Winter && DayOfSeason >= 18 && DayOfSeason <= 22)
	{
		OutFestivalName = TEXT("Winter Solstice Pantry Market");
		OutDemandMultiplier = 1.30f;
	}
}

bool ACountyFarmEstate::SellAtFarmersMarketStall(
	const FString& StorageLotId,
	const int32 OfferUnits,
	const int64 AskingUnitPriceCents,
	FCountyMarketStallRecord& OutRecord)
{
	FCountyFarmStorageLot* Lot = FindLotMutable(StorageLotId);
	if (!Lot || OfferUnits <= 0 || AskingUnitPriceCents <= 0 || Lot->RemainingUnits <= 0)
	{
		return false;
	}

	if (!TryDebit(StallFeeCents, TEXT("Farmers Market Stall Fee")))
	{
		return false;
	}
	LifetimeExpensesCents += StallFeeCents;

	const int32 ActualOffered = FMath::Min(OfferUnits, Lot->RemainingUnits);
	FString FestName;
	float FestMult = 1.0f;
	GetActiveFestivalInfo(FestName, FestMult);

	float CharmMult = 1.0f;
	float IntelMult = 1.0f;
	float DexMult = 1.0f;
	GetPlayerStatMultipliers(CharmMult, IntelMult, DexMult);

	// Direct-to-consumer fair price reflects freshness, quality, and organic certification!
	int64 FairPrice = GetProductBasePriceCents(Lot->ProductType);
	const float QualityMult = 0.72f + (static_cast<float>(Lot->QualityScore) / 100.0f) * 0.55f;
	const float FreshMult = 0.50f + Lot->Freshness * 0.65f;
	const float OrgMult = Lot->bOrganicCertified ? 1.28f : 1.0f;
	FairPrice = FMath::RoundToInt64(static_cast<float>(FairPrice) * QualityMult * FreshMult * OrgMult * 1.22f);

	const float PriceRatio = static_cast<float>(AskingUnitPriceCents) / static_cast<float>(FMath::Max<int64>(50, FairPrice));
	const float PriceElasticity = FMath::Clamp(1.38f - (PriceRatio - 0.85f) * 0.95f, 0.15f, 1.0f);
	const float RepFactor = 0.78f + MarketReputation * 0.35f;
	const float SellThrough = FMath::Clamp(PriceElasticity * FestMult * RepFactor * (0.90f + CharmMult * 0.10f), 0.10f, 1.0f);

	const int32 UnitsSold = FMath::Clamp(FMath::RoundToInt(static_cast<float>(ActualOffered) * SellThrough), 1, ActualOffered);
	const int64 GrossRevenue = AskingUnitPriceCents * UnitsSold;

	Lot->RemainingUnits -= UnitsSold;
	LifetimeRevenueCents += GrossRevenue;
	CreditRevenue(GrossRevenue, FString::Printf(TEXT("Farmers Market Stall (%s x%d)"), *ProductTypeToLabel(Lot->ProductType), UnitsSold));
	MarketReputation = FMath::Clamp(MarketReputation + (PriceRatio <= 1.08f ? 0.02f : -0.01f), 0.25f, 1.0f);

	FCountyMarketStallRecord Rec;
	Rec.StallSessionId = MakeNextId(TEXT("MKT"));
	Rec.Day = CurrentDay;
	Rec.Season = CurrentSeason;
	Rec.FestivalName = FestName;
	Rec.ProductType = Lot->ProductType;
	Rec.UnitsOffered = ActualOffered;
	Rec.UnitsSold = UnitsSold;
	Rec.AskingUnitPriceCents = AskingUnitPriceCents;
	Rec.StallFeeCents = StallFeeCents;
	Rec.GrossRevenueCents = GrossRevenue;
	Rec.DemandMultiplier = FestMult;
	Rec.AvgFreshnessSold = Lot->Freshness;

	MarketStallHistory.Add(Rec);
	OutRecord = Rec;
	return true;
}

bool ACountyFarmEstate::CreateWholesaleContract(
	const FString& BuyerName,
	const ECountyFarmBuyerChannel Channel,
	const ECountyFarmProductType ProductType,
	const int32 Units,
	const int64 UnitPriceCents,
	const int32 MinQuality,
	const bool bOrganicRequired,
	const int32 DurationDays,
	FCountyFarmWholesaleContract& OutContract)
{
	if (BuyerName.TrimStartAndEnd().IsEmpty() || Units <= 0 || UnitPriceCents <= 0)
	{
		return false;
	}

	FCountyFarmWholesaleContract C;
	C.ContractId = MakeNextId(TEXT("B2B"));
	C.BuyerName = BuyerName;
	C.Channel = Channel;
	C.ProductType = ProductType;
	C.ContractedUnits = Units;
	C.DeliveredUnits = 0;
	C.UnitPriceCents = UnitPriceCents;
	C.MinQualityScore = FMath::Clamp(MinQuality, 30, 100);
	C.bOrganicRequired = bOrganicRequired;
	C.StartDay = CurrentDay;
	C.DeadlineDay = CurrentDay + FMath::Clamp(DurationDays, 3, 90);
	C.PenaltyPerShortUnitCents = FMath::Max<int64>(25, UnitPriceCents / 4);
	C.bActive = true;
	C.bFulfilled = false;

	WholesaleContracts.Add(C);
	OutContract = C;
	return true;
}

bool ACountyFarmEstate::DeliverToWholesaleContract(
	const FString& ContractId,
	const FString& StorageLotId,
	const int32 UnitsToDeliver,
	int64& OutPayoutCents)
{
	OutPayoutCents = 0;
	FCountyFarmWholesaleContract* Contract = FindContractMutable(ContractId);
	FCountyFarmStorageLot* Lot = FindLotMutable(StorageLotId);
	if (!Contract || !Lot || !Contract->bActive || Contract->bFulfilled || UnitsToDeliver <= 0)
	{
		return false;
	}
	if (Lot->ProductType != Contract->ProductType || Lot->RemainingUnits <= 0)
	{
		return false;
	}
	if (Lot->QualityScore < Contract->MinQualityScore)
	{
		return false;
	}
	if (Contract->bOrganicRequired && !Lot->bOrganicCertified)
	{
		return false;
	}

	const int32 RemainingNeeded = Contract->ContractedUnits - Contract->DeliveredUnits;
	const int32 Shipped = FMath::Min3(UnitsToDeliver, Lot->RemainingUnits, RemainingNeeded);
	if (Shipped <= 0)
	{
		return false;
	}

	Lot->RemainingUnits -= Shipped;
	Contract->DeliveredUnits += Shipped;
	OutPayoutCents = Contract->UnitPriceCents * Shipped;

	if (Contract->DeliveredUnits >= Contract->ContractedUnits)
	{
		Contract->bFulfilled = true;
		Contract->bActive = false;
		MarketReputation = FMath::Clamp(MarketReputation + 0.04f, 0.25f, 1.0f);
	}

	LifetimeRevenueCents += OutPayoutCents;
	CreditRevenue(OutPayoutCents, FString::Printf(TEXT("B2B Contract %s -> %s (x%d)"), *Contract->ContractId, *Contract->BuyerName, Shipped));
	return true;
}

bool ACountyFarmEstate::EnrollCSASubscription(
	const FString& HouseholdName,
	const int64 WeeklyPriceCents,
	const int32 BoxSizeUnits,
	const int32 Weeks,
	const bool bOrganicPreferred,
	FCountyCSASubscription& OutSub)
{
	if (HouseholdName.TrimStartAndEnd().IsEmpty() || WeeklyPriceCents <= 0 || BoxSizeUnits <= 0 || Weeks <= 0)
	{
		return false;
	}

	FCountyCSASubscription Sub;
	Sub.SubscriptionId = MakeNextId(TEXT("CSA"));
	Sub.HouseholdName = HouseholdName;
	Sub.WeeklyPriceCents = WeeklyPriceCents;
	Sub.BoxSizeUnits = BoxSizeUnits;
	Sub.WeeksRemaining = Weeks;
	Sub.bOrganicPreferred = bOrganicPreferred;
	Sub.Satisfaction = 0.90f;
	Sub.bActive = true;

	CSASubscriptions.Add(Sub);
	OutSub = Sub;
	return true;
}

bool ACountyFarmEstate::FulfillWeeklyCSABox(const FString& SubscriptionId, int64& OutPayoutCents)
{
	OutPayoutCents = 0;
	FCountyCSASubscription* Sub = FindSubscriptionMutable(SubscriptionId);
	if (!Sub || !Sub->bActive || Sub->WeeksRemaining <= 0)
	{
		return false;
	}

	if (GetTotalStoredUnits() < Sub->BoxSizeUnits)
	{
		++Sub->MissedWeeks;
		Sub->Satisfaction = FMath::Clamp(Sub->Satisfaction - 0.14f, 0.10f, 1.0f);
		return false;
	}

	int32 RemainingToPack = Sub->BoxSizeUnits;
	bool bAnyOrganic = false;
	for (FCountyFarmStorageLot& Lot : StorageLots)
	{
		if (RemainingToPack <= 0) break;
		if (Lot.RemainingUnits <= 0 || Lot.ProductType == ECountyFarmProductType::ManureCompost || Lot.ProductType == ECountyFarmProductType::Wool)
		{
			continue;
		}
		const int32 Take = FMath::Min(RemainingToPack, Lot.RemainingUnits);
		Lot.RemainingUnits -= Take;
		RemainingToPack -= Take;
		if (Lot.bOrganicCertified) bAnyOrganic = true;
	}

	if (RemainingToPack > 0)
	{
		return false;
	}

	const int64 OrganicTip = (Sub->bOrganicPreferred && bAnyOrganic) ? 500 : 0;
	OutPayoutCents = Sub->WeeklyPriceCents + OrganicTip;
	Sub->WeeksRemaining -= 1;
	Sub->LastFulfilledDay = CurrentDay;
	Sub->Satisfaction = FMath::Clamp(Sub->Satisfaction + (bAnyOrganic ? 0.05f : 0.02f), 0.10f, 1.0f);
	if (Sub->WeeksRemaining == 0)
	{
		Sub->bActive = false;
	}

	LifetimeRevenueCents += OutPayoutCents;
	CreditRevenue(OutPayoutCents, FString::Printf(TEXT("CSA Box Delivered: %s"), *Sub->HouseholdName));
	return true;
}

// =========================================================================
// Queries, Labels & Snapshots
// =========================================================================

bool ACountyFarmEstate::FindCropPlot(const int32 PlotId, FCountyCropPlotRecord& OutPlot) const
{
	for (const FCountyCropPlotRecord& P : CropPlots)
	{
		if (P.PlotId == PlotId) { OutPlot = P; return true; }
	}
	return false;
}

bool ACountyFarmEstate::FindLivestockPen(const int32 PenId, FCountyLivestockPenRecord& OutPen) const
{
	for (const FCountyLivestockPenRecord& P : LivestockPens)
	{
		if (P.PenId == PenId) { OutPen = P; return true; }
	}
	return false;
}

bool ACountyFarmEstate::FindStorageLot(const FString& LotId, FCountyFarmStorageLot& OutLot) const
{
	for (const FCountyFarmStorageLot& L : StorageLots)
	{
		if (L.LotId == LotId) { OutLot = L; return true; }
	}
	return false;
}

int32 ACountyFarmEstate::GetTotalStoredUnits() const
{
	int32 Total = 0;
	for (const FCountyFarmStorageLot& L : StorageLots)
	{
		Total += L.RemainingUnits;
	}
	return Total;
}

FCountyFarmSnapshot ACountyFarmEstate::CaptureSnapshot() const
{
	FCountyFarmSnapshot Snap;
	Snap.SchemaVersion = 1;
	Snap.CurrentDay = CurrentDay;
	Snap.WeatherSeed = WeatherSeed;
	Snap.CurrentSeason = CurrentSeason;
	Snap.ActiveRole = ActiveRole;
	Snap.NextSequenceId = NextSequenceId;
	Snap.CompostStockUnits = CompostStockUnits;
	Snap.AnimalFeedStockUnits = AnimalFeedStockUnits;
	Snap.WaterTankUnits = WaterTankUnits;
	Snap.LifetimeRevenueCents = LifetimeRevenueCents;
	Snap.LifetimeExpensesCents = LifetimeExpensesCents;
	Snap.LifetimeUnitsHarvested = LifetimeUnitsHarvested;
	Snap.LifetimeUnitsSpoiled = LifetimeUnitsSpoiled;
	Snap.MarketReputation = MarketReputation;
	Snap.LastWeather = LastWeather;
	Snap.Equipment = Equipment;
	Snap.OrganicTracker = OrganicTracker;
	Snap.CropPlots = CropPlots;
	Snap.LivestockPens = LivestockPens;
	Snap.StorageLots = StorageLots;
	Snap.WholesaleContracts = WholesaleContracts;
	Snap.MarketStallHistory = MarketStallHistory;
	Snap.CSASubscriptions = CSASubscriptions;
	return Snap;
}

void ACountyFarmEstate::RestoreSnapshot(const FCountyFarmSnapshot& Snapshot)
{
	CurrentDay = FMath::Max(1, Snapshot.CurrentDay);
	WeatherSeed = Snapshot.WeatherSeed;
	CurrentSeason = Snapshot.CurrentSeason;
	ActiveRole = Snapshot.ActiveRole;
	NextSequenceId = FMath::Max(100, Snapshot.NextSequenceId);
	CompostStockUnits = Snapshot.CompostStockUnits;
	AnimalFeedStockUnits = Snapshot.AnimalFeedStockUnits;
	WaterTankUnits = Snapshot.WaterTankUnits;
	LifetimeRevenueCents = Snapshot.LifetimeRevenueCents;
	LifetimeExpensesCents = Snapshot.LifetimeExpensesCents;
	LifetimeUnitsHarvested = Snapshot.LifetimeUnitsHarvested;
	LifetimeUnitsSpoiled = Snapshot.LifetimeUnitsSpoiled;
	MarketReputation = Snapshot.MarketReputation;
	LastWeather = Snapshot.LastWeather;
	Equipment = Snapshot.Equipment;
	OrganicTracker = Snapshot.OrganicTracker;
	CropPlots = Snapshot.CropPlots;
	LivestockPens = Snapshot.LivestockPens;
	StorageLots = Snapshot.StorageLots;
	WholesaleContracts = Snapshot.WholesaleContracts;
	MarketStallHistory = Snapshot.MarketStallHistory;
	CSASubscriptions = Snapshot.CSASubscriptions;

	if (CropPlots.IsEmpty())
	{
		EnsureFarmInitialized();
	}
	else
	{
		RebuildVisualModules();
	}
}

FString ACountyFarmEstate::ProductTypeToLabel(const ECountyFarmProductType ProductType)
{
	switch (ProductType)
	{
	case ECountyFarmProductType::SweetCorn:     return TEXT("Sweet Corn");
	case ECountyFarmProductType::WinterWheat:   return TEXT("Winter Wheat");
	case ECountyFarmProductType::Soybeans:      return TEXT("Soybeans");
	case ECountyFarmProductType::Tomatoes:      return TEXT("Tomatoes");
	case ECountyFarmProductType::Strawberries:  return TEXT("Strawberries");
	case ECountyFarmProductType::Apples:        return TEXT("Apples");
	case ECountyFarmProductType::Pumpkins:      return TEXT("Pumpkins");
	case ECountyFarmProductType::Potatoes:      return TEXT("Potatoes");
	case ECountyFarmProductType::Lavender:      return TEXT("Lavender");
	case ECountyFarmProductType::Sunflowers:    return TEXT("Sunflowers");
	case ECountyFarmProductType::Garlic:        return TEXT("Garlic");
	case ECountyFarmProductType::Blueberries:   return TEXT("Blueberries");
	case ECountyFarmProductType::Alfalfa:       return TEXT("Alfalfa");
	case ECountyFarmProductType::Hay:           return TEXT("Hay");
	case ECountyFarmProductType::Eggs:          return TEXT("Farm Eggs");
	case ECountyFarmProductType::Milk:          return TEXT("Whole Milk");
	case ECountyFarmProductType::Beef:          return TEXT("Pasture Beef");
	case ECountyFarmProductType::GoatMilk:      return TEXT("Goat Milk");
	case ECountyFarmProductType::Wool:          return TEXT("Merino Wool");
	case ECountyFarmProductType::Honey:         return TEXT("Raw Honey");
	case ECountyFarmProductType::ManureCompost: return TEXT("Manure Compost");
	default:                                    return TEXT("Produce");
	}
}

FString ACountyFarmEstate::SeasonToLabel(const ECountyFarmSeason Season)
{
	switch (Season)
	{
	case ECountyFarmSeason::Spring: return TEXT("Spring");
	case ECountyFarmSeason::Summer: return TEXT("Summer");
	case ECountyFarmSeason::Fall:   return TEXT("Fall");
	case ECountyFarmSeason::Winter: return TEXT("Winter");
	default:                        return TEXT("Spring");
	}
}

FString ACountyFarmEstate::CropFamilyToLabel(const ECountyCropFamily Family)
{
	switch (Family)
	{
	case ECountyCropFamily::Grain:      return TEXT("Grain");
	case ECountyCropFamily::Legume:     return TEXT("Legume");
	case ECountyCropFamily::Nightshade: return TEXT("Nightshade");
	case ECountyCropFamily::Berry:      return TEXT("Berry");
	case ECountyCropFamily::Orchard:    return TEXT("Orchard");
	case ECountyCropFamily::Cucurbit:   return TEXT("Cucurbit");
	case ECountyCropFamily::Aromatic:   return TEXT("Aromatic");
	case ECountyCropFamily::Oilseed:    return TEXT("Oilseed");
	case ECountyCropFamily::Allium:     return TEXT("Allium");
	case ECountyCropFamily::Forage:     return TEXT("Forage");
	default:                            return TEXT("None");
	}
}

FString ACountyFarmEstate::LivestockSpeciesToLabel(const ECountyLivestockSpecies Species)
{
	switch (Species)
	{
	case ECountyLivestockSpecies::Chickens:   return TEXT("Chickens");
	case ECountyLivestockSpecies::DairyCows:  return TEXT("Dairy Cows");
	case ECountyLivestockSpecies::BeefCattle: return TEXT("Beef Cattle");
	case ECountyLivestockSpecies::Goats:      return TEXT("Goats");
	case ECountyLivestockSpecies::Sheep:      return TEXT("Sheep");
	case ECountyLivestockSpecies::Honeybees:  return TEXT("Honeybees");
	default:                                  return TEXT("Livestock");
	}
}

// =========================================================================
// Internal Helpers & Visual Modules
// =========================================================================

FCountyCropPlotRecord* ACountyFarmEstate::FindPlotMutable(const int32 PlotId)
{
	for (FCountyCropPlotRecord& P : CropPlots)
	{
		if (P.PlotId == PlotId) return &P;
	}
	return nullptr;
}

FCountyLivestockPenRecord* ACountyFarmEstate::FindPenMutable(const int32 PenId)
{
	for (FCountyLivestockPenRecord& P : LivestockPens)
	{
		if (P.PenId == PenId) return &P;
	}
	return nullptr;
}

FCountyFarmStorageLot* ACountyFarmEstate::FindLotMutable(const FString& LotId)
{
	for (FCountyFarmStorageLot& L : StorageLots)
	{
		if (L.LotId == LotId) return &L;
	}
	return nullptr;
}

FCountyFarmWholesaleContract* ACountyFarmEstate::FindContractMutable(const FString& ContractId)
{
	for (FCountyFarmWholesaleContract& C : WholesaleContracts)
	{
		if (C.ContractId == ContractId) return &C;
	}
	return nullptr;
}

FCountyCSASubscription* ACountyFarmEstate::FindSubscriptionMutable(const FString& SubscriptionId)
{
	for (FCountyCSASubscription& S : CSASubscriptions)
	{
		if (S.SubscriptionId == SubscriptionId) return &S;
	}
	return nullptr;
}

void ACountyFarmEstate::GetPlayerStatMultipliers(float& OutCharmMult, float& OutIntelMult, float& OutDexMult) const
{
	OutCharmMult = 1.0f;
	OutIntelMult = 1.0f;
	OutDexMult = 1.0f;
	if (UWorld* World = GetWorld())
	{
		if (UCountyPlayerLifeSubsystem* Life = World->GetSubsystem<UCountyPlayerLifeSubsystem>())
		{
			const FCountyPlayerStatsRecord& Stats = Life->GetDynasty().Stats;
			OutCharmMult = Life->GetSalesTipMultiplier();
			OutIntelMult = Life->GetMechanicPayoutMultiplier();
			OutDexMult = 0.82f + Stats.Dexterity * 0.06f;
		}
	}
}

bool ACountyFarmEstate::TryDebit(const int64 AmountCents, const FString& Reason) const
{
	if (AmountCents <= 0) return true;
	if (UWorld* World = GetWorld())
	{
		if (UCountyConstructionSubsystem* Con = World->GetSubsystem<UCountyConstructionSubsystem>())
		{
			return Con->DebitPlayer(AmountCents, Reason);
		}
	}
	return true;
}

void ACountyFarmEstate::CreditRevenue(const int64 AmountCents, const FString& Reason) const
{
	if (AmountCents <= 0) return;
	if (UWorld* World = GetWorld())
	{
		if (UCountyConstructionSubsystem* Con = World->GetSubsystem<UCountyConstructionSubsystem>())
		{
			Con->CreditPlayerRevenue(AmountCents, Reason);
		}
	}
}

void ACountyFarmEstate::RefreshSignText()
{
	if (!StatusSignText) return;
	FString FestName;
	float FestMult = 1.0f;
	GetActiveFestivalInfo(FestName, FestMult);
	StatusSignText->SetText(FText::FromString(FString::Printf(
		TEXT("%s · Day %d · %d Plots · %d Stored · %s"),
		*SeasonToLabel(CurrentSeason),
		CurrentDay,
		CropPlots.Num(),
		GetTotalStoredUnits(),
		*FestName)));
}

void ACountyFarmEstate::RebuildVisualModules()
{
	if (!GetWorld())
	{
		return;
	}
	for (UStaticMeshComponent* Part : DynamicParts)
	{
		if (Part) Part->DestroyComponent();
	}
	DynamicParts.Reset();
	for (UPointLightComponent* Light : DynamicLights)
	{
		if (Light) Light->DestroyComponent();
	}
	DynamicLights.Reset();

	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!CubeMesh || !BaseMat)
	{
		return;
	}

	auto AddBox = [&](const FName Name, const FVector& Loc, const FVector& Scale, const FLinearColor& Color)
	{
		UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this, Name);
		Comp->SetupAttachment(Root);
		Comp->SetStaticMesh(CubeMesh);
		Comp->SetRelativeLocation(Loc);
		Comp->SetRelativeScale3D(Scale);
		if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMat, Comp))
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
			Comp->SetMaterial(0, MID);
		}
		Comp->RegisterComponent();
		DynamicParts.Add(Comp);
	};

	// Red timber barn + cold storage annex + farmers market stall awning.
	AddBox(TEXT("Farm_BarnBody"), FVector(0.f, 260.f, 155.f), FVector(6.8f, 4.4f, 3.0f), FLinearColor(0.58f, 0.14f, 0.12f));
	AddBox(TEXT("Farm_BarnRoof"), FVector(0.f, 260.f, 325.f), FVector(7.3f, 5.0f, 0.45f), FLinearColor(0.24f, 0.22f, 0.20f));
	AddBox(TEXT("Farm_ColdStorage"), FVector(460.f, 260.f, 120.f), FVector(2.8f, 3.6f, 2.3f), FLinearColor(0.76f, 0.80f, 0.84f));
	AddBox(TEXT("Farm_MarketStall"), FVector(-420.f, -260.f, 110.f), FVector(3.2f, 1.8f, 0.25f), FLinearColor(0.18f, 0.48f, 0.24f));

	// Dynamic modular crop plot beds (color reflects plot lifecycle state).
	for (int32 i = 0; i < CropPlots.Num(); ++i)
	{
		const FCountyCropPlotRecord& Plot = CropPlots[i];
		const float X = -300.f + Plot.Column * 200.f;
		const float Y = -80.f - Plot.Row * 165.f;
		FLinearColor Color(0.36f, 0.25f, 0.14f);
		switch (Plot.State)
		{
		case ECountyCropPlotState::Tilled:   Color = FLinearColor(0.28f, 0.19f, 0.11f); break;
		case ECountyCropPlotState::Planted:  Color = FLinearColor(0.32f, 0.34f, 0.16f); break;
		case ECountyCropPlotState::Growing:  Color = FLinearColor(0.20f, 0.56f, 0.18f); break;
		case ECountyCropPlotState::Ready:    Color = FLinearColor(0.86f, 0.72f, 0.14f); break;
		case ECountyCropPlotState::Blighted: Color = FLinearColor(0.45f, 0.24f, 0.18f); break;
		default: break;
		}
		AddBox(*FString::Printf(TEXT("Farm_Plot_%d"), Plot.PlotId), FVector(X, Y, 12.f), FVector(1.7f, 1.3f, 0.24f), Color);
	}

	UPointLightComponent* BarnLight = NewObject<UPointLightComponent>(this, TEXT("Farm_BarnLight"));
	BarnLight->SetupAttachment(Root);
	BarnLight->SetRelativeLocation(FVector(0.f, 0.f, 290.f));
	BarnLight->SetIntensity(3000.f);
	BarnLight->SetLightColor(FLinearColor(1.0f, 0.91f, 0.72f));
	BarnLight->SetAttenuationRadius(900.f);
	BarnLight->RegisterComponent();
	DynamicLights.Add(BarnLight);

	RefreshSignText();
}

FText ACountyFarmEstate::GetInteractionPrompt_Implementation(AActor* /*Interactor*/) const
{
	int32 ReadyCount = 0;
	for (const FCountyCropPlotRecord& P : CropPlots)
	{
		if (P.State == ECountyCropPlotState::Ready) ++ReadyCount;
	}
	return FText::FromString(FString::Printf(
		TEXT("[E] Greenvalley Farm (%s · %d Ready · %d Stored) — Harvest / Tend / Market"),
		*SeasonToLabel(CurrentSeason),
		ReadyCount,
		GetTotalStoredUnits()));
}

bool ACountyFarmEstate::Interact_Implementation(AActor* /*Interactor*/)
{
	EnsureFarmInitialized();

	for (const FCountyCropPlotRecord& P : CropPlots)
	{
		if (P.State == ECountyCropPlotState::Ready)
		{
			FCountyFarmStorageLot Lot;
			return HarvestPlot(P.PlotId, Lot);
		}
	}

	for (const FCountyCropPlotRecord& P : CropPlots)
	{
		if (P.State == ECountyCropPlotState::Empty || P.State == ECountyCropPlotState::Harvested)
		{
			return TillPlot(P.PlotId);
		}
	}

	for (const FCountyLivestockPenRecord& Pen : LivestockPens)
	{
		if (Pen.HeadCount > 0 && Pen.PendingPrimaryOutput >= 1.0f)
		{
			int32 Prim = 0, Comp = 0;
			return CollectPenOutputs(Pen.PenId, Prim, Comp);
		}
	}

	AdvanceFarmDays(1);
	return true;
}
