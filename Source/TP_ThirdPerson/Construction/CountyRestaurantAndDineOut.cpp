// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyRestaurantAndDineOut.h"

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

ACountyRestaurantBuilding::ACountyRestaurantBuilding()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("RestaurantRoot"));
	SetRootComponent(Root);

	InteractVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("RestaurantInteractVolume"));
	InteractVolume->SetupAttachment(Root);
	InteractVolume->SetBoxExtent(FVector(260.f, 240.f, 160.f));
	InteractVolume->SetRelativeLocation(FVector(120.f, -80.f, 120.f));
	InteractVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractVolume->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	SignText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("RestaurantSignText"));
	SignText->SetupAttachment(Root);
	SignText->SetRelativeLocation(FVector(240.f, -408.f, 430.f));
	SignText->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
	SignText->SetHorizontalAlignment(EHTA_Center);
	SignText->SetWorldSize(32.f);
	SignText->SetTextRenderColor(FColor(255, 212, 118));
	SignText->SetText(FText::FromString(TEXT("ENTERPRISE DINER & KITCHEN")));

	StatusSignText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("RestaurantStatusSignText"));
	StatusSignText->SetupAttachment(Root);
	StatusSignText->SetRelativeLocation(FVector(240.f, -408.f, 386.f));
	StatusSignText->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
	StatusSignText->SetHorizontalAlignment(EHTA_Center);
	StatusSignText->SetWorldSize(18.f);
	StatusSignText->SetTextRenderColor(FColor(240, 232, 210));
	StatusSignText->SetText(FText::FromString(TEXT("[E] Seat / Take Order / Cook / Serve / Clear")));
}

void ACountyRestaurantBuilding::BeginPlay()
{
	Super::BeginPlay();
	EnsureStarterTables();
	RecalculateSatisfactionAndHealth();
	RebuildVisualModules();
}

void ACountyRestaurantBuilding::EnsureStarterTables()
{
	if (!Tables.IsEmpty())
	{
		return;
	}

	const FCountyRestaurantMenuSpec Spec = GetMenuSpecForTier(ActiveMenuTier);

	FCountyRestaurantTableRecord Table1;
	Table1.TableNumber = 1;
	Table1.Seats = 4;
	Table1.Status = ECountyRestaurantTableStatus::Ordered;
	Table1.PartySize = 2;
	Table1.DishQuality = Spec.BaseQuality;
	Table1.OrderValueCents = static_cast<int32>(Spec.BasePlatePriceCents * Table1.PartySize);
	Table1.Satisfaction = 0.88f;
	Table1.ActiveDish = Spec.SignatureDish;
	Tables.Add(Table1);

	FCountyRestaurantTableRecord Table2;
	Table2.TableNumber = 2;
	Table2.Seats = 4;
	Table2.Status = ECountyRestaurantTableStatus::Clean;
	Table2.PartySize = 0;
	Table2.DishQuality = 0;
	Table2.OrderValueCents = 0;
	Table2.Satisfaction = 0.90f;
	Tables.Add(Table2);
}

FCountyRestaurantMenuSpec ACountyRestaurantBuilding::GetMenuSpecForTier(const ECountyRestaurantMenuTier Tier)
{
	FCountyRestaurantMenuSpec Spec;
	Spec.Tier = Tier;
	switch (Tier)
	{
	case ECountyRestaurantMenuTier::Steakhouse:
		Spec.TierName = TEXT("Steakhouse");
		Spec.BaseQuality = 78;
		Spec.PrepTimeSeconds = 11.0f;
		Spec.TierPriceMultiplier = 1.45f;
		Spec.SatisfactionImpact = 0.06f;
		Spec.BasePlatePriceCents = 3800;
		Spec.SignatureDish = TEXT("Cast-Iron Ribeye");
		break;
	case ECountyRestaurantMenuTier::ArtisanBistro:
		Spec.TierName = TEXT("ArtisanBistro");
		Spec.BaseQuality = 86;
		Spec.PrepTimeSeconds = 13.5f;
		Spec.TierPriceMultiplier = 1.85f;
		Spec.SatisfactionImpact = 0.08f;
		Spec.BasePlatePriceCents = 5200;
		Spec.SignatureDish = TEXT("Herb-Crusted Trout");
		break;
	case ECountyRestaurantMenuTier::ChefsTasting:
		Spec.TierName = TEXT("ChefsTasting");
		Spec.BaseQuality = 94;
		Spec.PrepTimeSeconds = 17.0f;
		Spec.TierPriceMultiplier = 2.60f;
		Spec.SatisfactionImpact = 0.11f;
		Spec.BasePlatePriceCents = 8800;
		Spec.SignatureDish = TEXT("Five-Course Harvest Tasting");
		break;
	case ECountyRestaurantMenuTier::DinerClassics:
	default:
		Spec.Tier = ECountyRestaurantMenuTier::DinerClassics;
		Spec.TierName = TEXT("DinerClassics");
		Spec.BaseQuality = 68;
		Spec.PrepTimeSeconds = 8.0f;
		Spec.TierPriceMultiplier = 1.00f;
		Spec.SatisfactionImpact = 0.04f;
		Spec.BasePlatePriceCents = 2400;
		Spec.SignatureDish = TEXT("Blue-Plate Pot Roast");
		break;
	}
	return Spec;
}

bool ACountyRestaurantBuilding::ParseMenuTier(const FString& TierName, ECountyRestaurantMenuTier& OutTier)
{
	const FString Normalized = TierName.TrimStartAndEnd();
	if (Normalized.Equals(TEXT("DinerClassics"), ESearchCase::IgnoreCase) || Normalized.Equals(TEXT("Diner Classics"), ESearchCase::IgnoreCase))
	{
		OutTier = ECountyRestaurantMenuTier::DinerClassics;
		return true;
	}
	if (Normalized.Equals(TEXT("Steakhouse"), ESearchCase::IgnoreCase))
	{
		OutTier = ECountyRestaurantMenuTier::Steakhouse;
		return true;
	}
	if (Normalized.Equals(TEXT("ArtisanBistro"), ESearchCase::IgnoreCase) || Normalized.Equals(TEXT("Artisan Bistro"), ESearchCase::IgnoreCase))
	{
		OutTier = ECountyRestaurantMenuTier::ArtisanBistro;
		return true;
	}
	if (Normalized.Equals(TEXT("ChefsTasting"), ESearchCase::IgnoreCase) || Normalized.Equals(TEXT("Chef's Tasting"), ESearchCase::IgnoreCase) || Normalized.Equals(TEXT("Chefs Tasting"), ESearchCase::IgnoreCase))
	{
		OutTier = ECountyRestaurantMenuTier::ChefsTasting;
		return true;
	}
	return false;
}

FString ACountyRestaurantBuilding::GetMenuTierName() const
{
	return GetMenuSpecForTier(ActiveMenuTier).TierName;
}

FLinearColor ACountyRestaurantBuilding::StatusToColor(const ECountyRestaurantTableStatus Status) const
{
	switch (Status)
	{
	case ECountyRestaurantTableStatus::Clean:     return FLinearColor(0.16f, 0.78f, 0.34f); // Green
	case ECountyRestaurantTableStatus::Seated:    return FLinearColor(0.18f, 0.52f, 0.92f); // Blue
	case ECountyRestaurantTableStatus::Ordered:   return FLinearColor(0.14f, 0.74f, 0.80f); // Cyan
	case ECountyRestaurantTableStatus::FoodReady: return FLinearColor(0.98f, 0.76f, 0.14f); // Gold
	case ECountyRestaurantTableStatus::Dirty:     return FLinearColor(0.92f, 0.42f, 0.08f); // Amber
	default:                                      return FLinearColor(0.75f, 0.75f, 0.75f);
	}
}

FLinearColor ACountyRestaurantBuilding::MenuTierAccentColor(const ECountyRestaurantMenuTier Tier) const
{
	switch (Tier)
	{
	case ECountyRestaurantMenuTier::Steakhouse:    return FLinearColor(0.46f, 0.16f, 0.14f);
	case ECountyRestaurantMenuTier::ArtisanBistro: return FLinearColor(0.20f, 0.40f, 0.36f);
	case ECountyRestaurantMenuTier::ChefsTasting:  return FLinearColor(0.56f, 0.44f, 0.18f);
	case ECountyRestaurantMenuTier::DinerClassics:
	default:                                       return FLinearColor(0.66f, 0.22f, 0.20f);
	}
}

FString ACountyRestaurantBuilding::StatusToLabel(const ECountyRestaurantTableStatus Status)
{
	switch (Status)
	{
	case ECountyRestaurantTableStatus::Clean:     return TEXT("CLEAN");
	case ECountyRestaurantTableStatus::Seated:    return TEXT("SEATED");
	case ECountyRestaurantTableStatus::Ordered:   return TEXT("COOK TICKET");
	case ECountyRestaurantTableStatus::FoodReady: return TEXT("FOOD READY");
	case ECountyRestaurantTableStatus::Dirty:     return TEXT("DIRTY");
	default:                                      return TEXT("UNKNOWN");
	}
}

void ACountyRestaurantBuilding::GetPlayerStatMultipliers(float& OutCharmMult, float& OutIntelMult, float& OutDexMult) const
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

bool ACountyRestaurantBuilding::TryDebit(const int64 AmountCents, const FString& Reason) const
{
	if (AmountCents <= 0)
	{
		return true;
	}
	if (UWorld* World = GetWorld())
	{
		if (UCountyConstructionSubsystem* Con = World->GetSubsystem<UCountyConstructionSubsystem>())
		{
			return Con->DebitPlayer(AmountCents, Reason);
		}
	}
	return true;
}

void ACountyRestaurantBuilding::CreditRevenue(const int64 AmountCents, const FString& Reason) const
{
	if (AmountCents <= 0)
	{
		return;
	}
	if (UWorld* World = GetWorld())
	{
		if (UCountyConstructionSubsystem* Con = World->GetSubsystem<UCountyConstructionSubsystem>())
		{
			Con->CreditPlayerRevenue(AmountCents, Reason);
		}
	}
}

void ACountyRestaurantBuilding::RecalculateSatisfactionAndHealth()
{
	if (Tables.IsEmpty())
	{
		AverageSatisfaction = 0.85f;
		CleanlinessScore = 0.90f;
		return;
	}

	float SatSum = 0.f;
	int32 DirtyCount = 0;
	for (const FCountyRestaurantTableRecord& T : Tables)
	{
		SatSum += FMath::Clamp(T.Satisfaction, 0.0f, 1.0f);
		if (T.Status == ECountyRestaurantTableStatus::Dirty)
		{
			++DirtyCount;
		}
	}

	AverageSatisfaction = FMath::Clamp(SatSum / static_cast<float>(Tables.Num()), 0.0f, 1.0f);
	const float DirtyPenalty = (static_cast<float>(DirtyCount) / static_cast<float>(Tables.Num())) * 0.35f;
	const float SpoilPenalty = (static_cast<float>(Supplies.SpoilageRiskPercent) / 100.0f) * 0.15f;
	CleanlinessScore = FMath::Clamp(CleanlinessScore * 0.7f + (1.0f - DirtyPenalty - SpoilPenalty) * 0.3f, 0.10f, 1.0f);
}

void ACountyRestaurantBuilding::RefreshSignText()
{
	if (SignText)
	{
		SignText->SetText(FText::FromString(TEXT("ENTERPRISE DINER & KITCHEN")));
	}
	if (StatusSignText)
	{
		const FCountyRestaurantMenuSpec Spec = GetMenuSpecForTier(ActiveMenuTier);
		StatusSignText->SetText(FText::FromString(FString::Printf(
			TEXT("%s · %d/%d Tables · Stock %d · Health %d%% · Price %.2fx"),
			*Spec.TierName,
			Tables.Num(),
			MaxTables,
			Supplies.GetTotalUnits(),
			FMath::RoundToInt(CleanlinessScore * 100.f),
			PriceMultiplier)));
	}
}

void ACountyRestaurantBuilding::RebuildVisualModules()
{
	for (UStaticMeshComponent* Comp : DynamicParts)
	{
		if (IsValid(Comp))
		{
			Comp->DestroyComponent();
		}
	}
	for (UTextRenderComponent* Lbl : TableLabels)
	{
		if (IsValid(Lbl))
		{
			Lbl->DestroyComponent();
		}
	}
	for (UPointLightComponent* Light : DynamicLights)
	{
		if (IsValid(Light))
		{
			Light->DestroyComponent();
		}
	}
	DynamicParts.Reset();
	TableLabels.Reset();
	DynamicLights.Reset();

	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!Cube)
	{
		RefreshSignText();
		return;
	}

	auto AddBox = [&](const FVector& Loc, const FVector& Scale, const FLinearColor& Color, const bool bColl = true)
	{
		UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this);
		Comp->SetStaticMesh(Cube);
		Comp->SetCollisionProfileName(bColl ? TEXT("BlockAll") : TEXT("NoCollision"));
		Comp->SetupAttachment(Root);
		Comp->SetRelativeLocation(Loc);
		Comp->SetRelativeScale3D(Scale);
		Comp->RegisterComponent();
		if (BaseMat)
		{
			if (UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(BaseMat, Comp))
			{
				Mat->SetVectorParameterValue(TEXT("Color"), Color);
				Comp->SetMaterial(0, Mat);
			}
		}
		DynamicParts.Add(Comp);
	};

	auto AddWarmLight = [&](const FVector& Loc, const FLinearColor& Color, const float Intensity, const float Radius)
	{
		UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
		Light->SetupAttachment(Root);
		Light->SetRelativeLocation(Loc);
		Light->SetLightColor(Color);
		Light->SetIntensity(Intensity);
		Light->SetAttenuationRadius(Radius);
		Light->SetCastShadows(false);
		Light->RegisterComponent();
		DynamicLights.Add(Light);
	};

	const FLinearColor TierAccent = MenuTierAccentColor(ActiveMenuTier);
	const int32 Columns = FMath::Max(2, FMath::CeilToInt(static_cast<float>(Tables.Num()) / 2.0f));
	const float DiningWidthCm = 420.f + Columns * 290.f;
	const float CenterX = (DiningWidthCm * 0.5f) - 180.f;

	// Foundation floor slab (expands dynamically with table count 2 -> 10)
	AddBox(FVector(CenterX, 80.f, 10.f), FVector(DiningWidthCm / 100.f, 9.6f, 0.22f), FLinearColor(0.32f, 0.26f, 0.21f), true);
	// Warm checkered-accent dining runner strip down center aisle
	AddBox(FVector(CenterX, -75.f, 22.f), FVector((DiningWidthCm - 120.f) / 100.f, 0.72f, 0.04f), TierAccent * 0.85f, false);
	// Exterior rear wall behind kitchen + side end-walls + overhang roof
	AddBox(FVector(CenterX, 548.f, 175.f), FVector(DiningWidthCm / 100.f, 0.24f, 3.3f), FLinearColor(0.84f, 0.79f, 0.71f), true);
	AddBox(FVector(-180.f, 80.f, 175.f), FVector(0.24f, 9.5f, 3.3f), FLinearColor(0.76f, 0.70f, 0.62f), true);
	AddBox(FVector(CenterX + DiningWidthCm * 0.5f, 80.f, 175.f), FVector(0.24f, 9.5f, 3.3f), FLinearColor(0.76f, 0.70f, 0.62f), true);
	AddBox(FVector(CenterX, 75.f, 345.f), FVector((DiningWidthCm + 80.f) / 100.f, 10.2f, 0.28f), FLinearColor(0.20f, 0.14f, 0.12f), true);
	// Roof fascia accent trim + sign backing panel
	AddBox(FVector(CenterX, -412.f, 355.f), FVector((DiningWidthCm + 84.f) / 100.f, 0.28f, 0.36f), TierAccent, false);
	AddBox(FVector(240.f, -400.f, 412.f), FVector(5.4f, 0.18f, 1.05f), FLinearColor(0.14f, 0.12f, 0.11f), false);

	// Hostess podium at entrance (-X, front)
	AddBox(FVector(-40.f, -310.f, 60.f), FVector(1.0f, 0.75f, 1.1f), FLinearColor(0.28f, 0.18f, 0.11f), true);
	AddBox(FVector(-40.f, -310.f, 122.f), FVector(1.08f, 0.82f, 0.10f), FLinearColor(0.84f, 0.68f, 0.30f), false); // Brass rim
	AddBox(FVector(-40.f, -310.f, 134.f), FVector(0.45f, 0.32f, 0.08f), FLinearColor(0.92f, 0.90f, 0.84f), false); // Ledger

	// Kitchen pass window & heat-lamp shelf (rear +Y)
	AddBox(FVector(220.f, 285.f, 62.f), FVector(5.4f, 0.94f, 1.05f), FLinearColor(0.72f, 0.74f, 0.76f), true); // Stainless pass counter
	AddBox(FVector(220.f, 285.f, 196.f), FVector(5.4f, 0.50f, 0.14f), FLinearColor(0.88f, 0.64f, 0.22f), false); // Heat lamp bridge
	// Commercial flat-top grill with warm ember burner bars
	AddBox(FVector(40.f, 460.f, 58.f), FVector(2.0f, 1.0f, 0.98f), FLinearColor(0.48f, 0.50f, 0.52f), true);
	AddBox(FVector(40.f, 460.f, 110.f), FVector(1.7f, 0.72f, 0.08f), FLinearColor(0.95f, 0.36f, 0.08f), false);
	// Prep counter + cutting boards
	AddBox(FVector(270.f, 460.f, 56.f), FVector(2.1f, 0.98f, 0.92f), FLinearColor(0.78f, 0.80f, 0.82f), true);
	AddBox(FVector(250.f, 455.f, 105.f), FVector(0.72f, 0.52f, 0.06f), FLinearColor(0.72f, 0.54f, 0.34f), false);
	// Reach-in cold storage refrigerator + stainless hood vent
	AddBox(FVector(470.f, 460.f, 128.f), FVector(1.35f, 1.0f, 2.35f), FLinearColor(0.66f, 0.70f, 0.74f), true);
	AddBox(FVector(40.f, 460.f, 268.f), FVector(2.4f, 1.25f, 0.56f), FLinearColor(0.58f, 0.60f, 0.64f), false);

	// Warm practical lighting
	AddWarmLight(FVector(-40.f, -290.f, 270.f), FLinearColor(1.0f, 0.82f, 0.54f), 2600.f, 550.f);
	AddWarmLight(FVector(220.f, 350.f, 265.f), FLinearColor(1.0f, 0.68f, 0.32f), 4200.f, 720.f);
	AddWarmLight(FVector(CenterX, -75.f, 285.f), FLinearColor(1.0f, 0.86f, 0.62f), 3600.f, 880.f);
	if (Tables.Num() > 6)
	{
		AddWarmLight(FVector(CenterX + 360.f, -75.f, 285.f), FLinearColor(1.0f, 0.84f, 0.58f), 3200.f, 780.f);
	}

	// Modular dining booths/tables (2..10 across 2 rows x 5 columns)
	for (int32 i = 0; i < Tables.Num(); ++i)
	{
		const FCountyRestaurantTableRecord& Table = Tables[i];
		const int32 Col = i / 2;
		const int32 Row = i % 2;
		const FVector Origin(120.f + Col * 285.f, (Row == 0) ? -215.f : 65.f, 20.f);
		const FLinearColor IndicatorColor = StatusToColor(Table.Status);

		// Table pedestal + tabletop
		AddBox(Origin + FVector(0.f, 0.f, 34.f), FVector(0.32f, 0.32f, 0.66f), FLinearColor(0.22f, 0.19f, 0.17f), true);
		AddBox(Origin + FVector(0.f, 0.f, 72.f), FVector(1.35f, 0.88f, 0.12f), FLinearColor(0.56f, 0.38f, 0.24f), true);
		// Flanking diner booth benches tinted by menu tier
		AddBox(Origin + FVector(0.f, -72.f, 32.f), FVector(1.35f, 0.46f, 0.48f), TierAccent, true);
		AddBox(Origin + FVector(0.f, -94.f, 68.f), FVector(1.35f, 0.12f, 0.66f), TierAccent * 0.78f, true);
		AddBox(Origin + FVector(0.f, 72.f, 32.f), FVector(1.35f, 0.46f, 0.48f), TierAccent, true);
		AddBox(Origin + FVector(0.f, 94.f, 68.f), FVector(1.35f, 0.12f, 0.66f), TierAccent * 0.78f, true);
		// Status beacon above table (Clean=Green, Seated=Blue, Ordered=Cyan, FoodReady=Gold, Dirty=Amber)
		AddBox(Origin + FVector(0.f, 0.f, 152.f), FVector(0.38f, 0.38f, 0.38f), IndicatorColor, false);

		// Subtle hot plate prop when food is ready
		if (Table.Status == ECountyRestaurantTableStatus::FoodReady)
		{
			AddBox(Origin + FVector(-24.f, 0.f, 84.f), FVector(0.34f, 0.34f, 0.08f), FLinearColor(0.96f, 0.95f, 0.90f), false);
			AddBox(Origin + FVector(24.f, 0.f, 84.f), FVector(0.34f, 0.34f, 0.08f), FLinearColor(0.96f, 0.95f, 0.90f), false);
		}
		else if (Table.Status == ECountyRestaurantTableStatus::Dirty)
		{
			AddBox(Origin + FVector(0.f, 0.f, 84.f), FVector(0.50f, 0.36f, 0.10f), FLinearColor(0.56f, 0.44f, 0.28f), false);
		}

		UTextRenderComponent* Lbl = NewObject<UTextRenderComponent>(this);
		Lbl->SetupAttachment(Root);
		Lbl->SetRelativeLocationAndRotation(Origin + FVector(0.f, -20.f, 198.f), FRotator(0.f, 90.f, 0.f));
		Lbl->SetHorizontalAlignment(EHTA_Center);
		Lbl->SetWorldSize(16.f);
		Lbl->SetTextRenderColor(FColor::White);
		Lbl->SetText(FText::FromString(FString::Printf(
			TEXT("T%d · %s%s"),
			Table.TableNumber,
			*StatusToLabel(Table.Status),
			Table.PartySize > 0 ? *FString::Printf(TEXT(" (%d)"), Table.PartySize) : TEXT(""))));
		Lbl->RegisterComponent();
		TableLabels.Add(Lbl);
	}

	RefreshSignText();
}

bool ACountyRestaurantBuilding::OrderFoodSupplies(const int32 CrateCount)
{
	const int32 SafeCrates = FMath::Max(1, CrateCount);
	const int64 Cost = SupplyCrateCostCents * SafeCrates;
	if (!TryDebit(Cost, FString::Printf(TEXT("Restaurant Food Supply Order (%d crates)"), SafeCrates)))
	{
		return false;
	}

	const int32 AddUnits = SafeCrates * UnitsPerSupplyCrate;
	Supplies.Produce = FMath::Min(MaxStoragePerCategory, Supplies.Produce + AddUnits);
	Supplies.Protein = FMath::Min(MaxStoragePerCategory, Supplies.Protein + AddUnits);
	Supplies.Dairy = FMath::Min(MaxStoragePerCategory, Supplies.Dairy + AddUnits);
	Supplies.Beverage = FMath::Min(MaxStoragePerCategory, Supplies.Beverage + AddUnits);

	// Larger bulk stockpiles increase refrigeration load and spoilage risk
	const int32 TotalUnits = Supplies.GetTotalUnits();
	if (TotalUnits > 80)
	{
		Supplies.SpoilageRiskPercent = FMath::Clamp(Supplies.SpoilageRiskPercent + 14, 0, 85);
	}
	else if (TotalUnits > 48)
	{
		Supplies.SpoilageRiskPercent = FMath::Clamp(Supplies.SpoilageRiskPercent + 6, 0, 85);
	}
	else
	{
		Supplies.SpoilageRiskPercent = FMath::Clamp(Supplies.SpoilageRiskPercent - 4, 4, 85);
	}

	RecalculateSatisfactionAndHealth();
	RefreshSignText();
	return true;
}

bool ACountyRestaurantBuilding::SetMenuTier(const FString& NewTier)
{
	ECountyRestaurantMenuTier ParsedTier;
	if (!ParseMenuTier(NewTier, ParsedTier))
	{
		return false;
	}
	ActiveMenuTier = ParsedTier;
	const FCountyRestaurantMenuSpec Spec = GetMenuSpecForTier(ActiveMenuTier);
	PriceMultiplier = FMath::Clamp(Spec.TierPriceMultiplier, 0.70f, 3.00f);
	RecalculateSatisfactionAndHealth();
	RebuildVisualModules();
	return true;
}

bool ACountyRestaurantBuilding::SetPriceMultiplier(const float Mult)
{
	if (!FMath::IsFinite(Mult))
	{
		return false;
	}
	PriceMultiplier = FMath::Clamp(Mult, 0.65f, 3.25f);
	RefreshSignText();
	return true;
}

bool ACountyRestaurantBuilding::ExpandAddTable()
{
	if (Tables.Num() >= MaxTables)
	{
		return false;
	}
	if (!TryDebit(TableExpandCostCents, FString::Printf(TEXT("Restaurant Dining Room Expansion (Table %d)"), Tables.Num() + 1)))
	{
		return false;
	}

	FCountyRestaurantTableRecord NewTable;
	NewTable.TableNumber = Tables.Num() + 1;
	NewTable.Seats = (NewTable.TableNumber % 2 == 0) ? 4 : 6;
	NewTable.Status = ECountyRestaurantTableStatus::Clean;
	NewTable.Satisfaction = 0.92f;
	Tables.Add(NewTable);

	RecalculateSatisfactionAndHealth();
	RebuildVisualModules();
	return true;
}

bool ACountyRestaurantBuilding::SeatWaitingGuest()
{
	float CharmMult = 1.0f;
	float IntelMult = 1.0f;
	float DexMult = 1.0f;
	GetPlayerStatMultipliers(CharmMult, IntelMult, DexMult);

	for (FCountyRestaurantTableRecord& Table : Tables)
	{
		if (Table.Status == ECountyRestaurantTableStatus::Clean)
		{
			Table.Status = ECountyRestaurantTableStatus::Seated;
			Table.PartySize = FMath::Clamp(2 + (Table.TableNumber % 3), 2, Table.Seats);
			Table.DishQuality = 0;
			Table.OrderValueCents = 0;
			Table.ActiveDish.Reset();
			Table.Satisfaction = FMath::Clamp(0.76f + (CharmMult - 0.80f) * 0.25f + CleanlinessScore * 0.14f, 0.35f, 1.0f);

			const int64 HostBonus = FMath::RoundToInt64(800.0f * CharmMult);
			CreditRevenue(HostBonus, FString::Printf(TEXT("Hostess Greeting & Seating T%d (%d guests)"), Table.TableNumber, Table.PartySize));

			RecalculateSatisfactionAndHealth();
			RebuildVisualModules();
			return true;
		}
	}
	return false;
}

bool ACountyRestaurantBuilding::TakeGuestOrder()
{
	float CharmMult = 1.0f;
	float IntelMult = 1.0f;
	float DexMult = 1.0f;
	GetPlayerStatMultipliers(CharmMult, IntelMult, DexMult);

	const FCountyRestaurantMenuSpec Spec = GetMenuSpecForTier(ActiveMenuTier);
	const float FairPriceThreshold = Spec.TierPriceMultiplier * 1.25f;

	for (FCountyRestaurantTableRecord& Table : Tables)
	{
		if (Table.Status == ECountyRestaurantTableStatus::Seated)
		{
			Table.Status = ECountyRestaurantTableStatus::Ordered;
			Table.ActiveDish = Spec.SignatureDish;
			const int32 EffectiveParty = FMath::Max(1, Table.PartySize);
			const float BaseTicket = static_cast<float>(Spec.BasePlatePriceCents) * EffectiveParty;
			Table.OrderValueCents = FMath::RoundToInt(BaseTicket * PriceMultiplier);

			float SatDelta = Spec.SatisfactionImpact * CharmMult;
			if (PriceMultiplier > FairPriceThreshold)
			{
				SatDelta -= (PriceMultiplier - FairPriceThreshold) * 0.16f;
			}
			Table.Satisfaction = FMath::Clamp(Table.Satisfaction + SatDelta, 0.20f, 1.0f);

			RecalculateSatisfactionAndHealth();
			RebuildVisualModules();
			return true;
		}
	}
	return false;
}

int32 ACountyRestaurantBuilding::ApplySpoilageCheck()
{
	int32 SpoiledTotal = 0;
	if (Supplies.SpoilageRiskPercent >= 25)
	{
		const int32 Decay = (Supplies.SpoilageRiskPercent >= 55) ? 2 : 1;
		auto TrimStock = [&](int32& Field)
		{
			const int32 Lost = FMath::Min(Field, Decay);
			Field -= Lost;
			SpoiledTotal += Lost;
		};
		TrimStock(Supplies.Produce);
		TrimStock(Supplies.Dairy);
		if (Supplies.SpoilageRiskPercent >= 45)
		{
			TrimStock(Supplies.Protein);
		}
		Supplies.SpoilageRiskPercent = FMath::Clamp(Supplies.SpoilageRiskPercent - 8, 4, 85);
	}
	RecalculateSatisfactionAndHealth();
	RefreshSignText();
	return SpoiledTotal;
}

bool ACountyRestaurantBuilding::CookNextTicket()
{
	if (!Supplies.CanCookDish())
	{
		return false;
	}

	float CharmMult = 1.0f;
	float IntelMult = 1.0f;
	float DexMult = 1.0f;
	GetPlayerStatMultipliers(CharmMult, IntelMult, DexMult);

	const FCountyRestaurantMenuSpec Spec = GetMenuSpecForTier(ActiveMenuTier);

	for (FCountyRestaurantTableRecord& Table : Tables)
	{
		if (Table.Status == ECountyRestaurantTableStatus::Ordered)
		{
			--Supplies.Produce;
			--Supplies.Protein;
			--Supplies.Dairy;
			--Supplies.Beverage;

			// Chef Intelligence scales dish quality and ticket payout bonus
			const int32 QualityFromIntel = FMath::RoundToInt((IntelMult - 0.80f) * 32.0f);
			const int32 SpoilPenalty = Supplies.SpoilageRiskPercent >= 45 ? 10 : (Supplies.SpoilageRiskPercent >= 25 ? 4 : 0);
			Table.DishQuality = FMath::Clamp(Spec.BaseQuality + QualityFromIntel - SpoilPenalty, 25, 100);
			Table.OrderValueCents = FMath::RoundToInt(static_cast<float>(Table.OrderValueCents) * (0.90f + 0.12f * IntelMult));
			Table.Status = ECountyRestaurantTableStatus::FoodReady;
			Table.Satisfaction = FMath::Clamp(Table.Satisfaction + (Table.DishQuality >= 80 ? 0.08f : 0.02f), 0.20f, 1.0f);

			++TicketsSinceSpoilageCheck;
			if (TicketsSinceSpoilageCheck >= 4)
			{
				TicketsSinceSpoilageCheck = 0;
				ApplySpoilageCheck();
			}

			const int64 ChefLineBonus = FMath::RoundToInt64((900.0f + Table.DishQuality * 18.0f) * IntelMult);
			CreditRevenue(ChefLineBonus, FString::Printf(TEXT("Chef Cooked %s T%d (Q%d)"), *Table.ActiveDish, Table.TableNumber, Table.DishQuality));

			RecalculateSatisfactionAndHealth();
			RebuildVisualModules();
			return true;
		}
	}
	return false;
}

bool ACountyRestaurantBuilding::ServeHotPlate()
{
	float CharmMult = 1.0f;
	float IntelMult = 1.0f;
	float DexMult = 1.0f;
	GetPlayerStatMultipliers(CharmMult, IntelMult, DexMult);

	for (FCountyRestaurantTableRecord& Table : Tables)
	{
		if (Table.Status == ECountyRestaurantTableStatus::FoodReady)
		{
			const float QualityFactor = 0.75f + (static_cast<float>(Table.DishQuality) / 100.0f) * 0.55f;
			const float ServiceFactor = (CharmMult * 0.55f) + (DexMult * 0.45f);
			const int64 BillCents = FMath::RoundToInt64(static_cast<float>(FMath::Max(1200, Table.OrderValueCents)) * QualityFactor * ServiceFactor);

			CreditRevenue(BillCents, FString::Printf(TEXT("Dine-Out Check T%d (%s · Q%d)"), Table.TableNumber, *Table.ActiveDish, Table.DishQuality));

			Table.Status = ECountyRestaurantTableStatus::Dirty;
			Table.Satisfaction = FMath::Clamp(Table.Satisfaction + (QualityFactor - 0.90f) * 0.20f, 0.20f, 1.0f);
			Table.PartySize = 0;
			Table.OrderValueCents = 0;
			++MealsServedTotal;

			RecalculateSatisfactionAndHealth();
			RebuildVisualModules();
			return true;
		}
	}
	return false;
}

bool ACountyRestaurantBuilding::ClearDirtyTable()
{
	float CharmMult = 1.0f;
	float IntelMult = 1.0f;
	float DexMult = 1.0f;
	GetPlayerStatMultipliers(CharmMult, IntelMult, DexMult);

	for (FCountyRestaurantTableRecord& Table : Tables)
	{
		if (Table.Status == ECountyRestaurantTableStatus::Dirty)
		{
			Table.Status = ECountyRestaurantTableStatus::Clean;
			Table.PartySize = 0;
			Table.DishQuality = 0;
			Table.OrderValueCents = 0;
			Table.ActiveDish.Reset();
			Table.Satisfaction = FMath::Clamp(Table.Satisfaction + 0.05f, 0.20f, 1.0f);

			CleanlinessScore = FMath::Clamp(CleanlinessScore + 0.09f * DexMult, 0.10f, 1.0f);
			const int64 BusPay = FMath::RoundToInt64(1400.0f * DexMult);
			CreditRevenue(BusPay, FString::Printf(TEXT("Bus & Sanitize Table T%d"), Table.TableNumber));

			RecalculateSatisfactionAndHealth();
			RebuildVisualModules();
			return true;
		}
	}
	return false;
}

void ACountyRestaurantBuilding::SetActiveRole(const ECountyRestaurantRole NewRole)
{
	ActiveRole = NewRole;
}

void ACountyRestaurantBuilding::ApplyTableRecords(const TArray<FCountyRestaurantTableRecord>& InTables)
{
	if (InTables.IsEmpty())
	{
		EnsureStarterTables();
	}
	else
	{
		Tables.Reset();
		const int32 ClampedCount = FMath::Min(InTables.Num(), MaxTables);
		for (int32 i = 0; i < ClampedCount; ++i)
		{
			FCountyRestaurantTableRecord Copy = InTables[i];
			Copy.TableNumber = (Copy.TableNumber > 0) ? Copy.TableNumber : (i + 1);
			Copy.Seats = FMath::Clamp(Copy.Seats, 2, 8);
			Copy.Satisfaction = FMath::Clamp(Copy.Satisfaction, 0.0f, 1.0f);
			Tables.Add(Copy);
		}
	}
	RecalculateSatisfactionAndHealth();
	RebuildVisualModules();
}

FText ACountyRestaurantBuilding::GetInteractionPrompt_Implementation(AActor* /*Interactor*/) const
{
	int32 Ordered = 0;
	int32 Ready = 0;
	int32 Dirty = 0;
	int32 Seated = 0;
	int32 Clean = 0;
	for (const FCountyRestaurantTableRecord& Table : Tables)
	{
		switch (Table.Status)
		{
		case ECountyRestaurantTableStatus::Ordered:   ++Ordered; break;
		case ECountyRestaurantTableStatus::FoodReady: ++Ready; break;
		case ECountyRestaurantTableStatus::Dirty:     ++Dirty; break;
		case ECountyRestaurantTableStatus::Seated:    ++Seated; break;
		case ECountyRestaurantTableStatus::Clean:     ++Clean; break;
		default: break;
		}
	}

	const FString NextAction =
		(Ordered > 0 && Supplies.CanCookDish()) ? TEXT("Cook Next Ticket")
		: (Ready > 0) ? TEXT("Serve Hot Plate")
		: (Dirty > 0) ? TEXT("Clear Dirty Table")
		: (Seated > 0) ? TEXT("Take Guest Order")
		: (Clean > 0) ? TEXT("Seat Waiting Guest")
		: (!Supplies.CanCookDish()) ? TEXT("Order Food Supplies")
		: (Tables.Num() < MaxTables) ? TEXT("Expand Dining Table")
		: TEXT("Inspect Dining Room");

	return FText::FromString(FString::Printf(
		TEXT("[E] Enterprise Diner & Kitchen (%s · %d/%d tables · stock %d) — %s"),
		*GetMenuTierName(),
		Tables.Num(),
		MaxTables,
		Supplies.GetTotalUnits(),
		*NextAction));
}

bool ACountyRestaurantBuilding::Interact_Implementation(AActor* /*Interactor*/)
{
	// Smart urgent cycle: Cook -> Serve -> Clear -> Take Order -> Seat -> Order Supplies -> Expand
	if (CookNextTicket()) return true;
	if (ServeHotPlate()) return true;
	if (ClearDirtyTable()) return true;
	if (TakeGuestOrder()) return true;
	if (SeatWaitingGuest()) return true;
	if (!Supplies.CanCookDish() || Supplies.GetTotalUnits() <= 4) return OrderFoodSupplies(1);
	if (Tables.Num() < MaxTables) return ExpandAddTable();
	return OrderFoodSupplies(1);
}
