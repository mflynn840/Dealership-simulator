// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyGasAndGarage.h"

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
#include "Math/UnrealMathUtility.h"

namespace CountyGasGarageMeshHelpers
{
	UStaticMeshComponent* AddProceduralPart(
		AActor* Owner,
		USceneComponent* Parent,
		TArray<TObjectPtr<UStaticMeshComponent>>& OutParts,
		UStaticMesh* Mesh,
		UMaterialInterface* BaseMat,
		const FVector& RelLocation,
		const FVector& RelScale,
		const FLinearColor& Color,
		const bool bBlockCollision,
		const FRotator& RelRotation = FRotator::ZeroRotator)
	{
		if (!Owner || !Parent || !Mesh)
		{
			return nullptr;
		}

		UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(Owner);
		if (!Comp)
		{
			return nullptr;
		}

		Comp->SetStaticMesh(Mesh);
		Comp->SetupAttachment(Parent);
		Comp->SetRelativeLocation(RelLocation);
		Comp->SetRelativeRotation(RelRotation);
		Comp->SetRelativeScale3D(RelScale);
		Comp->SetCollisionEnabled(bBlockCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		Comp->SetCollisionResponseToAllChannels(bBlockCollision ? ECR_Block : ECR_Ignore);

		if (BaseMat)
		{
			if (UMaterialInstanceDynamic* DynMat = UMaterialInstanceDynamic::Create(BaseMat, Owner))
			{
				DynMat->SetVectorParameterValue(TEXT("Color"), Color);
				Comp->SetMaterial(0, DynMat);
			}
		}

		Comp->RegisterComponent();
		OutParts.Add(Comp);
		return Comp;
	}

	UPointLightComponent* AddProceduralLight(
		AActor* Owner,
		USceneComponent* Parent,
		TArray<TObjectPtr<UPointLightComponent>>& OutLights,
		const FVector& RelLocation,
		const FLinearColor& Color,
		const float Intensity,
		const float AttenuationRadius)
	{
		if (!Owner || !Parent)
		{
			return nullptr;
		}

		UPointLightComponent* Light = NewObject<UPointLightComponent>(Owner);
		if (!Light)
		{
			return nullptr;
		}

		Light->SetupAttachment(Parent);
		Light->SetRelativeLocation(RelLocation);
		Light->SetLightColor(Color);
		Light->SetIntensity(Intensity);
		Light->SetAttenuationRadius(AttenuationRadius);
		Light->SetCastShadows(false);
		Light->RegisterComponent();
		OutLights.Add(Light);
		return Light;
	}

	UTextRenderComponent* AddProceduralLabel(
		AActor* Owner,
		USceneComponent* Parent,
		TArray<TObjectPtr<UTextRenderComponent>>& OutLabels,
		const FVector& RelLocation,
		const FRotator& RelRotation,
		const FString& Text,
		const float WorldSize,
		const FColor& Color)
	{
		if (!Owner || !Parent)
		{
			return nullptr;
		}

		UTextRenderComponent* Label = NewObject<UTextRenderComponent>(Owner);
		if (!Label)
		{
			return nullptr;
		}

		Label->SetupAttachment(Parent);
		Label->SetRelativeLocationAndRotation(RelLocation, RelRotation);
		Label->SetHorizontalAlignment(EHTA_Center);
		Label->SetWorldSize(WorldSize);
		Label->SetTextRenderColor(Color);
		Label->SetText(FText::FromString(Text));
		Label->RegisterComponent();
		OutLabels.Add(Label);
		return Label;
	}

	void ClearDynamicVisuals(
		TArray<TObjectPtr<UStaticMeshComponent>>& Parts,
		TArray<TObjectPtr<UTextRenderComponent>>& Labels,
		TArray<TObjectPtr<UPointLightComponent>>& Lights)
	{
		for (UStaticMeshComponent* Comp : Parts)
		{
			if (Comp)
			{
				Comp->DestroyComponent();
			}
		}
		Parts.Empty();

		for (UTextRenderComponent* Label : Labels)
		{
			if (Label)
			{
				Label->DestroyComponent();
			}
		}
		Labels.Empty();

		for (UPointLightComponent* Light : Lights)
		{
			if (Light)
			{
				Light->DestroyComponent();
			}
		}
		Lights.Empty();
	}

	FString FormatDollars(const int64 Cents)
	{
		const bool bNeg = Cents < 0;
		const int64 AbsCents = FMath::Abs(Cents);
		return FString::Printf(
			TEXT("%s$%lld.%02lld"),
			bNeg ? TEXT("-") : TEXT(""),
			AbsCents / 100,
			AbsCents % 100);
	}
}

// ============================================================================
// ACountyGasStationBuilding
// ============================================================================

ACountyGasStationBuilding::ACountyGasStationBuilding()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("GasStationRoot"));
	SetRootComponent(Root);

	InteractVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("GasStationInteractVolume"));
	InteractVolume->SetupAttachment(Root);
	InteractVolume->SetBoxExtent(FVector(520.f, 420.f, 200.f));
	InteractVolume->SetRelativeLocation(FVector(0.f, 0.f, 160.f));
	InteractVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractVolume->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	SignText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("GasStationSignText"));
	SignText->SetupAttachment(Root);
	SignText->SetRelativeLocation(FVector(0.f, -540.f, 520.f));
	SignText->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
	SignText->SetHorizontalAlignment(EHTA_Center);
	SignText->SetWorldSize(38.f);
	SignText->SetTextRenderColor(FColor(255, 224, 128));
	SignText->SetText(FText::FromString(TEXT("MILE MARKER FUEL & WASH")));

	PriceBoardText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("GasStationPriceBoard"));
	PriceBoardText->SetupAttachment(Root);
	PriceBoardText->SetRelativeLocation(FVector(-660.f, -490.f, 340.f));
	PriceBoardText->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
	PriceBoardText->SetHorizontalAlignment(EHTA_Center);
	PriceBoardText->SetWorldSize(20.f);
	PriceBoardText->SetTextRenderColor(FColor(142, 255, 164));
	PriceBoardText->SetText(FText::FromString(TEXT("87: $1.08/L | 89: $1.18/L | 93: $1.31/L | DSL: $1.22/L")));

	StatusSignText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("GasStationStatusText"));
	StatusSignText->SetupAttachment(Root);
	StatusSignText->SetRelativeLocation(FVector(0.f, -540.f, 472.f));
	StatusSignText->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
	StatusSignText->SetHorizontalAlignment(EHTA_Center);
	StatusSignText->SetWorldSize(18.f);
	StatusSignText->SetTextRenderColor(FColor(240, 240, 232));
	StatusSignText->SetText(FText::FromString(TEXT("[E] Serve Queue / Settle Pump / Advance Deliveries")));
}

void ACountyGasStationBuilding::BeginPlay()
{
	Super::BeginPlay();
	EnsureInitialized();
	RebuildVisualModules();
}

void ACountyGasStationBuilding::EnsureInitialized()
{
	EnsureDefaultTanks();
	EnsureDefaultPumps();
	EnsureDefaultStoreInventory();
	EnsureDefaultStaff();
	RecalculateStationRating();
	RefreshSignText();
}

void ACountyGasStationBuilding::EnsureDefaultTanks()
{
	if (!Tanks.IsEmpty())
	{
		return;
	}

	auto AddTank = [this](ECountyFuelGrade Grade, float CurrentLiters, int32 WholesaleCents, int32 RetailCents, float Reserve)
	{
		FCountyFuelTankRecord Tank;
		Tank.Grade = Grade;
		Tank.CapacityLiters = DefaultTankCapacityLiters;
		Tank.CurrentLiters = CurrentLiters;
		Tank.EssentialReserveLiters = Reserve;
		Tank.LastDipstickLiters = CurrentLiters;
		Tank.LastDipstickDay = CurrentDay;
		Tank.WholesaleRackCentsPerLiter = WholesaleCents;
		Tank.RetailPriceCentsPerLiter = RetailCents;
		Tank.LeakSensorHealth = 100.0f;
		Tank.bVaporRecoveryHealthy = true;
		Tanks.Add(Tank);
	};

	AddTank(ECountyFuelGrade::Regular87, 12000.0f, 78, 108, DefaultEssentialReserveLiters);
	AddTank(ECountyFuelGrade::Mid89, 8000.0f, 86, 118, 400.0f);
	AddTank(ECountyFuelGrade::Premium93, 6500.0f, 96, 131, 350.0f);
	AddTank(ECountyFuelGrade::Diesel, 9500.0f, 88, 122, 800.0f);
}

void ACountyGasStationBuilding::EnsureDefaultPumps()
{
	if (!Pumps.IsEmpty())
	{
		return;
	}

	for (int32 i = 1; i <= MinFuelPumps; ++i)
	{
		FCountyFuelPumpRecord Pump;
		Pump.PumpIndex = i;
		Pump.IslandNumber = ((i - 1) / 2) + 1;
		Pump.Label = FString::Printf(TEXT("Pump %d"), i);
		Pump.State = ECountyGasPumpState::Idle;
		Pump.ActiveGrade = ECountyFuelGrade::Regular87;
		Pump.LockedPriceCentsPerLiter = GetTankRetailPrice(ECountyFuelGrade::Regular87);
		Pump.FlowRateLitersPerSec = 0.78f;
		Pump.LastCalibrationDay = CurrentDay;
		Pumps.Add(Pump);
	}
}

void ACountyGasStationBuilding::EnsureDefaultStoreInventory()
{
	if (!StoreInventory.IsEmpty())
	{
		return;
	}

	auto AddItem = [this](ECountyConvenienceItem Item, const FString& Name, int32 Stock, int32 MaxCap, int32 Wholesale, int32 Retail, float Shrink, bool bPower, bool bSafety)
	{
		FCountyConvenienceStockRecord Rec;
		Rec.ItemType = Item;
		Rec.DisplayName = Name;
		Rec.StockCount = Stock;
		Rec.MaxCapacity = MaxCap;
		Rec.WholesaleCostCents = Wholesale;
		Rec.RetailPriceCents = Retail;
		Rec.ShrinkRiskPercent = Shrink;
		Rec.bRequiresPower = bPower;
		Rec.bIsSafetyRestricted = bSafety;
		StoreInventory.Add(Rec);
	};

	AddItem(ECountyConvenienceItem::Snacks, TEXT("Roadside Snacks"), 36, 80, 125, 349, 2.5f, false, false);
	AddItem(ECountyConvenienceItem::ColdDrinks, TEXT("Cold Drinks"), 42, 96, 110, 299, 2.0f, true, false);
	AddItem(ECountyConvenienceItem::Coffee, TEXT("Hot Coffee"), 30, 60, 65, 249, 4.0f, true, false);
	AddItem(ECountyConvenienceItem::IceBag, TEXT("Ice Bag (10 lb)"), 18, 40, 140, 399, 3.0f, true, false);
	AddItem(ECountyConvenienceItem::PropaneTank, TEXT("Propane Exchange Tank"), 12, 24, PropaneWholesaleCostCents, PropaneExchangePriceCents, 0.5f, false, true);
	AddItem(ECountyConvenienceItem::WasherFluid, TEXT("Windshield Washer Fluid"), 20, 48, 225, 599, 1.0f, false, false);
	AddItem(ECountyConvenienceItem::MotorOilBottle, TEXT("5W-30 Motor Oil (1 qt)"), 16, 36, 480, 1099, 1.5f, false, false);
	AddItem(ECountyConvenienceItem::AirVacToken, TEXT("Air & Vac Token"), 50, 100, 25, 250, 0.5f, true, false);
}

void ACountyGasStationBuilding::EnsureDefaultStaff()
{
	if (!Staff.IsEmpty())
	{
		return;
	}

	FCountyGasStaffMember Earl;
	Earl.StaffId = NextId(TEXT("GST"));
	Earl.Name = TEXT("Earl Henderson");
	Earl.Role = ECountyGasStaffRole::Attendant;
	Earl.ShiftIndex = 0;
	Earl.HourlyWageCents = DefaultWageForRole(ECountyGasStaffRole::Attendant);
	Earl.Morale = 0.88f;
	Earl.Skill = 0.78f;
	Earl.bOnDuty = true;
	Earl.bCertifiedHazmat = true;
	Staff.Add(Earl);

	FCountyGasStaffMember Penny;
	Penny.StaffId = NextId(TEXT("GST"));
	Penny.Name = TEXT("Penny Vasquez");
	Penny.Role = ECountyGasStaffRole::Cashier;
	Penny.ShiftIndex = 0;
	Penny.HourlyWageCents = DefaultWageForRole(ECountyGasStaffRole::Cashier);
	Penny.Morale = 0.85f;
	Penny.Skill = 0.72f;
	Penny.bOnDuty = true;
	Penny.bCertifiedHazmat = false;
	Staff.Add(Penny);
}

FString ACountyGasStationBuilding::NextId(const FString& Prefix)
{
	const int32 Seq = NextSequenceNumber++;
	return FString::Printf(TEXT("%s-%04d"), *Prefix, Seq);
}

FCountyGasStationSnapshot ACountyGasStationBuilding::GetStationSnapshot() const
{
	FCountyGasStationSnapshot Snap;
	Snap.SchemaVersion = 1;
	Snap.StationId = StationId;
	Snap.StationName = StationName;
	Snap.CurrentDay = CurrentDay;
	Snap.ActiveShiftIndex = ActiveShiftIndex;
	Snap.ActiveRole = ActiveRole;
	Snap.bEssentialReservePolicyEnabled = bEssentialReservePolicyEnabled;
	Snap.bFuelPermitActive = bFuelPermitActive;
	Snap.MaxSiteGridLoadKW = MaxSiteGridLoadKW;
	Snap.BaseSiteLoadKW = BaseSiteLoadKW;
	Snap.LastFireExtinguisherCheckDay = LastFireExtinguisherCheckDay;
	Snap.bFireExtinguisherCompliant = bFireExtinguisherCompliant;
	Snap.StationRating = StationRating;
	Snap.AverageCustomerSatisfaction = AverageCustomerSatisfaction;
	Snap.TotalCustomersServed = TotalCustomersServed;
	Snap.TotalWalkOuts = TotalWalkOuts;
	Snap.NextSequenceNumber = NextSequenceNumber;
	Snap.TotalFuelRevenueCents = TotalFuelRevenueCents;
	Snap.TotalEVRevenueCents = TotalEVRevenueCents;
	Snap.TotalStoreRevenueCents = TotalStoreRevenueCents;
	Snap.TotalCarWashRevenueCents = TotalCarWashRevenueCents;
	Snap.TotalWholesaleCostCents = TotalWholesaleCostCents;
	Snap.TotalUtilityCostCents = TotalUtilityCostCents;
	Snap.TotalWageExpenseCents = TotalWageExpenseCents;
	Snap.TotalMaintenanceExpenseCents = TotalMaintenanceExpenseCents;
	Snap.TotalSpillAndFineCents = TotalSpillAndFineCents;
	Snap.Tanks = Tanks;
	Snap.Deliveries = Deliveries;
	Snap.Pumps = Pumps;
	Snap.EVChargers = EVChargers;
	Snap.StoreInventory = StoreInventory;
	Snap.CarWash = CarWash;
	Snap.Staff = Staff;
	Snap.CustomerQueue = CustomerQueue;
	Snap.SafetyIncidents = SafetyIncidents;
	return Snap;
}

bool ACountyGasStationBuilding::ApplyStationSnapshot(const FCountyGasStationSnapshot& Snapshot)
{
	if (Snapshot.SchemaVersion <= 0 || Snapshot.Tanks.IsEmpty() || Snapshot.Pumps.Num() < MinFuelPumps || Snapshot.Pumps.Num() > MaxFuelPumps)
	{
		return false;
	}
	if (Snapshot.EVChargers.Num() > MaxEVChargers)
	{
		return false;
	}

	StationId = Snapshot.StationId;
	StationName = Snapshot.StationName;
	CurrentDay = FMath::Max(1, Snapshot.CurrentDay);
	ActiveShiftIndex = FMath::Clamp(Snapshot.ActiveShiftIndex, 0, 2);
	ActiveRole = Snapshot.ActiveRole;
	bEssentialReservePolicyEnabled = Snapshot.bEssentialReservePolicyEnabled;
	bFuelPermitActive = Snapshot.bFuelPermitActive;
	MaxSiteGridLoadKW = FMath::Max(100.0f, Snapshot.MaxSiteGridLoadKW);
	BaseSiteLoadKW = FMath::Clamp(Snapshot.BaseSiteLoadKW, 0.0f, MaxSiteGridLoadKW);
	LastFireExtinguisherCheckDay = FMath::Max(1, Snapshot.LastFireExtinguisherCheckDay);
	bFireExtinguisherCompliant = Snapshot.bFireExtinguisherCompliant;
	StationRating = FMath::Clamp(Snapshot.StationRating, 0.0f, 1.0f);
	AverageCustomerSatisfaction = FMath::Clamp(Snapshot.AverageCustomerSatisfaction, 0.0f, 1.0f);
	TotalCustomersServed = FMath::Max(0, Snapshot.TotalCustomersServed);
	TotalWalkOuts = FMath::Max(0, Snapshot.TotalWalkOuts);
	NextSequenceNumber = FMath::Max(1, Snapshot.NextSequenceNumber);
	TotalFuelRevenueCents = Snapshot.TotalFuelRevenueCents;
	TotalEVRevenueCents = Snapshot.TotalEVRevenueCents;
	TotalStoreRevenueCents = Snapshot.TotalStoreRevenueCents;
	TotalCarWashRevenueCents = Snapshot.TotalCarWashRevenueCents;
	TotalWholesaleCostCents = Snapshot.TotalWholesaleCostCents;
	TotalUtilityCostCents = Snapshot.TotalUtilityCostCents;
	TotalWageExpenseCents = Snapshot.TotalWageExpenseCents;
	TotalMaintenanceExpenseCents = Snapshot.TotalMaintenanceExpenseCents;
	TotalSpillAndFineCents = Snapshot.TotalSpillAndFineCents;
	Tanks = Snapshot.Tanks;
	Deliveries = Snapshot.Deliveries;
	Pumps = Snapshot.Pumps;
	EVChargers = Snapshot.EVChargers;
	StoreInventory = Snapshot.StoreInventory;
	CarWash = Snapshot.CarWash;
	Staff = Snapshot.Staff;
	CustomerQueue = Snapshot.CustomerQueue;
	SafetyIncidents = Snapshot.SafetyIncidents;

	if (GetWorld())
	{
		RebuildVisualModules();
	}
	else
	{
		RefreshSignText();
	}
	return true;
}

// ============================================================================
// Modular Expansion
// ============================================================================

bool ACountyGasStationBuilding::ExpandAddFuelPump()
{
	EnsureInitialized();
	if (Pumps.Num() >= MaxFuelPumps)
	{
		return false;
	}

	if (!TryDebit(FuelPumpExpandCostCents, FString::Printf(TEXT("Add Fuel Pump %d"), Pumps.Num() + 1)))
	{
		return false;
	}

	const int32 NewIdx = Pumps.Num() + 1;
	FCountyFuelPumpRecord Pump;
	Pump.PumpIndex = NewIdx;
	Pump.IslandNumber = ((NewIdx - 1) / 2) + 1;
	Pump.Label = FString::Printf(TEXT("Pump %d"), NewIdx);
	Pump.State = ECountyGasPumpState::Idle;
	Pump.ActiveGrade = ECountyFuelGrade::Regular87;
	Pump.LockedPriceCentsPerLiter = GetTankRetailPrice(ECountyFuelGrade::Regular87);
	Pump.FlowRateLitersPerSec = 0.80f;
	Pump.LastCalibrationDay = CurrentDay;
	Pumps.Add(Pump);

	TotalMaintenanceExpenseCents += FuelPumpExpandCostCents;
	RecalculateStationRating();
	if (GetWorld())
	{
		RebuildVisualModules();
	}
	else
	{
		RefreshSignText();
	}
	return true;
}

bool ACountyGasStationBuilding::ExpandAddEVCharger(const float MaxPowerKW)
{
	EnsureInitialized();
	if (EVChargers.Num() >= MaxEVChargers)
	{
		return false;
	}

	const float ClampedKW = FMath::Clamp(MaxPowerKW, 50.0f, 350.0f);
	if (!TryDebit(EVChargerExpandCostCents, FString::Printf(TEXT("Install EV Charger %d (%.0f kW)"), EVChargers.Num() + 1, ClampedKW)))
	{
		return false;
	}

	const int32 NewIdx = EVChargers.Num() + 1;
	FCountyEVChargerRecord Stall;
	Stall.StallIndex = NewIdx;
	Stall.Label = FString::Printf(TEXT("EV Stall %d"), NewIdx);
	Stall.State = ECountyEVChargerState::Idle;
	Stall.MaxPowerKW = ClampedKW;
	Stall.ActivePowerKW = 0.0f;
	Stall.PriceCentsPerKWh = 42;
	Stall.WholesaleUtilityCentsPerKWh = 19;
	Stall.CableTempCelsius = 24.0f;
	EVChargers.Add(Stall);

	TotalMaintenanceExpenseCents += EVChargerExpandCostCents;
	RecalculateStationRating();
	if (GetWorld())
	{
		RebuildVisualModules();
	}
	else
	{
		RefreshSignText();
	}
	return true;
}

bool ACountyGasStationBuilding::InstallOrUpgradeCarWash(const ECountyCarWashTier TargetTier)
{
	EnsureInitialized();
	int64 CostCents = 0;
	if (!CarWash.bInstalled)
	{
		CostCents = CarWashInstallBasicCostCents;
		if (TargetTier == ECountyCarWashTier::Deluxe)
		{
			CostCents += CarWashUpgradeDeluxeCostCents;
		}
		else if (TargetTier == ECountyCarWashTier::Ceramic)
		{
			CostCents += CarWashUpgradeDeluxeCostCents + CarWashUpgradeCeramicCostCents;
		}
	}
	else
	{
		if (static_cast<uint8>(TargetTier) <= static_cast<uint8>(CarWash.MaxUnlockedTier))
		{
			return false;
		}
		if (TargetTier == ECountyCarWashTier::Deluxe)
		{
			CostCents = CarWashUpgradeDeluxeCostCents;
		}
		else if (TargetTier == ECountyCarWashTier::Ceramic)
		{
			CostCents = (CarWash.MaxUnlockedTier == ECountyCarWashTier::Basic)
				? (CarWashUpgradeDeluxeCostCents + CarWashUpgradeCeramicCostCents)
				: CarWashUpgradeCeramicCostCents;
		}
	}

	if (!TryDebit(CostCents, FString::Printf(TEXT("Car Wash Install/Upgrade -> %s"), *CarWashTierToString(TargetTier))))
	{
		return false;
	}

	CarWash.bInstalled = true;
	CarWash.MaxUnlockedTier = TargetTier;
	CarWash.ActiveTier = TargetTier;
	if (CarWash.State == ECountyCarWashState::Maintenance)
	{
		CarWash.State = ECountyCarWashState::Idle;
	}
	// Higher wash tiers include upgraded water filtration / reclamation loops.
	if (TargetTier == ECountyCarWashTier::Basic)
	{
		CarWash.WaterRecyclingRate = 0.60f;
	}
	else if (TargetTier == ECountyCarWashTier::Deluxe)
	{
		CarWash.WaterRecyclingRate = 0.72f;
	}
	else
	{
		CarWash.WaterRecyclingRate = 0.82f;
	}
	CarWash.WaterTankLiters = CarWash.MaxWaterTankLiters;
	CarWash.SoapLiters = CarWash.MaxSoapLiters;
	CarWash.WaxLiters = CarWash.MaxWaxLiters;
	CarWash.CeramicSealantLiters = CarWash.MaxCeramicLiters;

	TotalMaintenanceExpenseCents += CostCents;
	RecalculateStationRating();
	if (GetWorld())
	{
		RebuildVisualModules();
	}
	else
	{
		RefreshSignText();
	}
	return true;
}

// ============================================================================
// Underground Tanks, Dynamic Rack Pricing & Tanker Deliveries
// ============================================================================

bool ACountyGasStationBuilding::SetFuelRetailPrice(const ECountyFuelGrade Grade, const int32 CentsPerLiter)
{
	EnsureInitialized();
	FCountyFuelTankRecord* Tank = FindTankMutable(Grade);
	if (!Tank || CentsPerLiter < 30 || CentsPerLiter > 500)
	{
		return false;
	}
	Tank->RetailPriceCentsPerLiter = CentsPerLiter;
	RecalculateStationRating();
	RefreshSignText();
	return true;
}

bool ACountyGasStationBuilding::SetWholesaleRackPrice(const ECountyFuelGrade Grade, const int32 CentsPerLiter)
{
	EnsureInitialized();
	FCountyFuelTankRecord* Tank = FindTankMutable(Grade);
	if (!Tank || CentsPerLiter < 20 || CentsPerLiter > 400)
	{
		return false;
	}
	Tank->WholesaleRackCentsPerLiter = CentsPerLiter;
	return true;
}

void ACountyGasStationBuilding::UpdateDynamicRackPrices(const float RegionalDemandMultiplier, const float CrudeVolatilityDelta)
{
	EnsureInitialized();
	const float DemandClamped = FMath::Clamp(RegionalDemandMultiplier, 0.75f, 1.45f);
	const float DeltaClamped = FMath::Clamp(CrudeVolatilityDelta, -0.25f, 0.30f);

	for (FCountyFuelTankRecord& Tank : Tanks)
	{
		int32 BaseRack = 78;
		switch (Tank.Grade)
		{
		case ECountyFuelGrade::Mid89: BaseRack = 86; break;
		case ECountyFuelGrade::Premium93: BaseRack = 96; break;
		case ECountyFuelGrade::Diesel: BaseRack = 88; break;
		case ECountyFuelGrade::Regular87:
		default: BaseRack = 78; break;
		}
		const float Computed = static_cast<float>(BaseRack) * (DemandClamped + DeltaClamped);
		Tank.WholesaleRackCentsPerLiter = FMath::Clamp(FMath::RoundToInt(Computed), 40, 260);
	}
	RefreshSignText();
}

void ACountyGasStationBuilding::SetEssentialReservePolicy(const bool bEnabled, const float ReserveLitersPerTank)
{
	EnsureInitialized();
	bEssentialReservePolicyEnabled = bEnabled;
	const float SafeReserve = FMath::Clamp(ReserveLitersPerTank, 0.0f, 3000.0f);
	for (FCountyFuelTankRecord& Tank : Tanks)
	{
		Tank.EssentialReserveLiters = FMath::Min(SafeReserve, Tank.CapacityLiters * 0.25f);
	}
	RefreshSignText();
}

FCountyGasStationPriceQuote ACountyGasStationBuilding::QuoteFuelDelivery(
	const ECountyFuelGrade PrimaryGrade,
	const float PrimaryLiters,
	const ECountyFuelDeliveryType DeliveryType,
	const bool bHasSplitSecondary,
	const ECountyFuelGrade SecondaryGrade,
	const float SecondaryLiters) const
{
	FCountyGasStationPriceQuote Quote;
	Quote.Grade = PrimaryGrade;
	Quote.Liters = FMath::Max(0.0f, PrimaryLiters);

	const FCountyFuelTankRecord* PrimaryTank = FindTank(PrimaryGrade);
	const int32 PrimaryWholesale = PrimaryTank ? PrimaryTank->WholesaleRackCentsPerLiter : 80;
	const int32 PrimaryRetail = PrimaryTank ? PrimaryTank->RetailPriceCentsPerLiter : 110;
	Quote.UnitPriceCentsPerLiter = PrimaryWholesale;
	Quote.MarginCentsPerLiter = PrimaryRetail - PrimaryWholesale;

	int64 Subtotal = FMath::RoundToInt64(static_cast<double>(Quote.Liters) * static_cast<double>(PrimaryWholesale));

	const bool bUseSplit = (bHasSplitSecondary || DeliveryType == ECountyFuelDeliveryType::SplitLoad) && SecondaryLiters > 0.0f;
	if (bUseSplit)
	{
		const FCountyFuelTankRecord* SecTank = FindTank(SecondaryGrade);
		const int32 SecWholesale = SecTank ? SecTank->WholesaleRackCentsPerLiter : 88;
		Subtotal += FMath::RoundToInt64(static_cast<double>(SecondaryLiters) * static_cast<double>(SecWholesale));
	}

	Quote.FuelSubtotalCents = Subtotal;
	Quote.FreightFeeCents = bUseSplit ? SplitLoadFreightFeeCents : StandardFreightFeeCents;
	Quote.RushSurchargeCents = (DeliveryType == ECountyFuelDeliveryType::Rush) ? RushDeliverySurchargeCents : 0;
	Quote.TotalCents = Quote.FuelSubtotalCents + Quote.FreightFeeCents + Quote.RushSurchargeCents;
	return Quote;
}

FString ACountyGasStationBuilding::OrderFuelDelivery(
	const ECountyFuelGrade PrimaryGrade,
	const float PrimaryLiters,
	const ECountyFuelDeliveryType DeliveryType,
	const bool bHasSplitSecondary,
	const ECountyFuelGrade SecondaryGrade,
	const float SecondaryLiters)
{
	EnsureInitialized();
	if (!bFuelPermitActive || PrimaryLiters <= 0.0f || !FindTank(PrimaryGrade))
	{
		return FString();
	}

	const bool bUseSplit = (bHasSplitSecondary || DeliveryType == ECountyFuelDeliveryType::SplitLoad)
		&& SecondaryLiters > 0.0f
		&& SecondaryGrade != PrimaryGrade
		&& FindTank(SecondaryGrade) != nullptr;

	const FCountyGasStationPriceQuote Quote = QuoteFuelDelivery(
		PrimaryGrade,
		PrimaryLiters,
		DeliveryType,
		bUseSplit,
		SecondaryGrade,
		bUseSplit ? SecondaryLiters : 0.0f);

	if (!TryDebit(Quote.TotalCents, FString::Printf(TEXT("Fuel Tanker Delivery (%s %.0fL)"), *FuelGradeToString(PrimaryGrade), PrimaryLiters)))
	{
		return FString();
	}

	FCountyFuelDeliveryOrder Order;
	Order.OrderId = NextId(TEXT("DLV"));
	Order.PrimaryGrade = PrimaryGrade;
	Order.PrimaryRequestedLiters = PrimaryLiters;
	Order.bHasSplitSecondary = bUseSplit;
	Order.SecondaryGrade = SecondaryGrade;
	Order.SecondaryRequestedLiters = bUseSplit ? SecondaryLiters : 0.0f;
	Order.DeliveryType = bUseSplit ? ECountyFuelDeliveryType::SplitLoad : DeliveryType;
	Order.Status = ECountyFuelDeliveryStatus::EnRoute;
	Order.PrimaryUnitWholesaleCents = GetTankWholesalePrice(PrimaryGrade);
	Order.SecondaryUnitWholesaleCents = bUseSplit ? GetTankWholesalePrice(SecondaryGrade) : 0;
	Order.FreightFeeCents = Quote.FreightFeeCents;
	Order.RushSurchargeCents = Quote.RushSurchargeCents;
	Order.TotalPaidCents = Quote.TotalCents;
	Order.EtaMinutes = (DeliveryType == ECountyFuelDeliveryType::Rush) ? 12.0f : (bUseSplit ? 38.0f : 28.0f);
	Order.RemainingMinutes = Order.EtaMinutes;
	Order.DriverName = TEXT("Sal Morales");
	Order.bVaporRecoveryPassed = false;
	Order.bManifestSealVerified = true;
	Order.CreatedDay = CurrentDay;
	Order.Notes = bUseSplit ? TEXT("Split-load compartment manifest") : TEXT("Single-grade bulk tanker load");

	TotalWholesaleCostCents += Quote.TotalCents;
	Deliveries.Add(Order);
	RefreshSignText();
	return Order.OrderId;
}

bool ACountyGasStationBuilding::CompleteVaporRecoveryCheck(const FString& OrderId, const bool bPassed)
{
	EnsureInitialized();
	FCountyFuelDeliveryOrder* Order = FindDeliveryMutable(OrderId);
	if (!Order)
	{
		return false;
	}
	if (Order->Status == ECountyFuelDeliveryStatus::Completed || Order->Status == ECountyFuelDeliveryStatus::Cancelled)
	{
		return false;
	}

	Order->bVaporRecoveryPassed = bPassed;
	if (bPassed)
	{
		if (Order->Status == ECountyFuelDeliveryStatus::VaporCheck || Order->RemainingMinutes <= 0.0f)
		{
			Order->Status = ECountyFuelDeliveryStatus::Unloading;
		}
		Order->Notes = TEXT("Vapor recovery check passed — cleared to drop load.");
	}
	else
	{
		Order->Status = ECountyFuelDeliveryStatus::SpillHalted;
		Order->Notes = TEXT("Vapor recovery fault — drop halted pending inspection.");
		ReportSafetyIncident(
			ECountyGasSafetyIncidentType::VaporRecoveryFault,
			3,
			FString::Printf(TEXT("Delivery %s failed vapor recovery check."), *OrderId),
			22000,
			5000);
	}
	return true;
}

int32 ACountyGasStationBuilding::AdvanceFuelDeliveries(const float ElapsedMinutes, const bool bForceSpillForCheck)
{
	EnsureInitialized();
	if (ElapsedMinutes < 0.0f)
	{
		return 0;
	}

	int32 CompletedCount = 0;
	for (FCountyFuelDeliveryOrder& Order : Deliveries)
	{
		if (Order.Status == ECountyFuelDeliveryStatus::Completed
			|| Order.Status == ECountyFuelDeliveryStatus::Cancelled
			|| Order.Status == ECountyFuelDeliveryStatus::SpillHalted)
		{
			continue;
		}

		Order.RemainingMinutes = FMath::Max(0.0f, Order.RemainingMinutes - ElapsedMinutes);
		if (Order.RemainingMinutes > 0.0f)
		{
			continue;
		}

		if (Order.Status == ECountyFuelDeliveryStatus::EnRoute)
		{
			if (!Order.bVaporRecoveryPassed)
			{
				Order.Status = ECountyFuelDeliveryStatus::VaporCheck;
				Order.Notes = TEXT("Tanker arrived — awaiting vapor recovery check.");
				continue;
			}
			Order.Status = ECountyFuelDeliveryStatus::Unloading;
		}

		if (Order.Status == ECountyFuelDeliveryStatus::VaporCheck)
		{
			if (!Order.bVaporRecoveryPassed)
			{
				continue;
			}
			Order.Status = ECountyFuelDeliveryStatus::Unloading;
		}

		if (Order.Status == ECountyFuelDeliveryStatus::Unloading)
		{
			FCountyFuelTankRecord* PrimaryTank = FindTankMutable(Order.PrimaryGrade);
			if (!PrimaryTank)
			{
				Order.Status = ECountyFuelDeliveryStatus::Cancelled;
				continue;
			}

			// Clamp strictly to tank headspace (never overflows past CapacityLiters!).
			const float PrimaryHeadspace = FMath::Max(0.0f, PrimaryTank->CapacityLiters - PrimaryTank->CurrentLiters);
			float PrimaryAccepted = FMath::Min(Order.PrimaryRequestedLiters, PrimaryHeadspace);
			float PrimaryUnused = FMath::Max(0.0f, Order.PrimaryRequestedLiters - PrimaryAccepted);

			const bool bTankHealthy = PrimaryTank->bVaporRecoveryHealthy && !PrimaryTank->bLeakAlarmActive;
			const float SpillChance = ComputeSpillChanceForOrder(Order, bTankHealthy);
			const bool bSpillHappened = bForceSpillForCheck || (SpillChance >= 0.40f);
			if (bSpillHappened)
			{
				const float SpillLiters = FMath::Min(PrimaryAccepted, FMath::Max(12.0f, PrimaryAccepted * 0.02f));
				PrimaryAccepted = FMath::Max(0.0f, PrimaryAccepted - SpillLiters);
				Order.bSpillOccurred = true;
				Order.SpillLiters = SpillLiters;
				Order.SpillCleanupCostCents = FMath::Max<int64>(18000, FMath::RoundToInt64(SpillLiters * 450.0f));
				PrimaryTank->LifetimeSpilledLiters += SpillLiters;
				ReportSafetyIncident(
					ECountyGasSafetyIncidentType::FuelSpill,
					3,
					FString::Printf(TEXT("Delivery %s spilled %.1f L of %s on forecourt."), *Order.OrderId, SpillLiters, *FuelGradeToString(Order.PrimaryGrade)),
					Order.SpillCleanupCostCents,
					0);
			}

			PrimaryTank->CurrentLiters += PrimaryAccepted;
			PrimaryTank->LifetimeDeliveredLiters += PrimaryAccepted;
			Order.PrimaryDeliveredLiters = PrimaryAccepted;

			int64 RefundCents = FMath::RoundToInt64(static_cast<double>(PrimaryUnused) * static_cast<double>(Order.PrimaryUnitWholesaleCents));

			if (Order.bHasSplitSecondary && Order.SecondaryRequestedLiters > 0.0f)
			{
				if (FCountyFuelTankRecord* SecTank = FindTankMutable(Order.SecondaryGrade))
				{
					const float SecHeadspace = FMath::Max(0.0f, SecTank->CapacityLiters - SecTank->CurrentLiters);
					const float SecAccepted = FMath::Min(Order.SecondaryRequestedLiters, SecHeadspace);
					const float SecUnused = FMath::Max(0.0f, Order.SecondaryRequestedLiters - SecAccepted);
					SecTank->CurrentLiters += SecAccepted;
					SecTank->LifetimeDeliveredLiters += SecAccepted;
					Order.SecondaryDeliveredLiters = SecAccepted;
					RefundCents += FMath::RoundToInt64(static_cast<double>(SecUnused) * static_cast<double>(Order.SecondaryUnitWholesaleCents));
				}
			}

			if (RefundCents > 0)
			{
				Order.RefundedCents = RefundCents;
				TotalWholesaleCostCents = FMath::Max<int64>(0, TotalWholesaleCostCents - RefundCents);
				CreditRevenue(RefundCents, FString::Printf(TEXT("Tanker Headspace Refund (%s)"), *Order.OrderId));
			}

			Order.Status = ECountyFuelDeliveryStatus::Completed;
			Order.Notes = bSpillHappened
				? TEXT("Completed with spill incident logged for cleanup.")
				: TEXT("Drop reconciled and sealed.");
			++CompletedCount;
		}
	}

	RecalculateStationRating();
	RefreshSignText();
	return CompletedCount;
}

float ACountyGasStationBuilding::PerformDipstickReconciliation(const ECountyFuelGrade Grade)
{
	EnsureInitialized();
	FCountyFuelTankRecord* Tank = FindTankMutable(Grade);
	if (!Tank)
	{
		return 0.0f;
	}

	// Physical stick reading reflects true tank level minus unaccounted physical loss.
	const float MeasuredLiters = FMath::Max(0.0f, Tank->CurrentLiters - Tank->PhysicalVarianceLiters);
	const float Variance = Tank->CurrentLiters - MeasuredLiters;
	Tank->LastDipstickLiters = MeasuredLiters;
	Tank->LastDipstickVarianceLiters = Variance;
	Tank->LastDipstickDay = CurrentDay;

	if (FMath::Abs(Variance) >= DipstickAlertThresholdLiters)
	{
		Tank->bLeakAlarmActive = true;
		Tank->LeakSensorHealth = FMath::Max(15.0f, Tank->LeakSensorHealth - 20.0f);
		ReportSafetyIncident(
			ECountyGasSafetyIncidentType::TankLeakDetected,
			4,
			FString::Printf(TEXT("%s tank dipstick variance %.1f L exceeds %.0f L threshold."),
				*FuelGradeToString(Grade), Variance, DipstickAlertThresholdLiters),
			42000,
			15000);
	}
	if (Tank->WaterContaminationPpm >= 50.0f)
	{
		ReportSafetyIncident(
			ECountyGasSafetyIncidentType::TankWaterAlert,
			3,
			FString::Printf(TEXT("%s tank water reading %.0f ppm requires phase-separation pump-out."),
				*FuelGradeToString(Grade), Tank->WaterContaminationPpm),
			24000,
			0);
	}

	return Variance;
}

bool ACountyGasStationBuilding::InspectTankLeakSensors(const bool bRepairIfFaulted)
{
	EnsureInitialized();
	bool bAllHealthy = true;
	for (FCountyFuelTankRecord& Tank : Tanks)
	{
		const bool bNeedsService = Tank.bLeakAlarmActive || Tank.LeakSensorHealth < 85.0f || !Tank.bVaporRecoveryHealthy || Tank.WaterContaminationPpm >= 50.0f;
		if (bNeedsService)
		{
			bAllHealthy = false;
			if (bRepairIfFaulted && TryDebit(LeakSensorRepairCostCents, FString::Printf(TEXT("Repair Leak/Vapor Sensor (%s)"), *FuelGradeToString(Tank.Grade))))
			{
				TotalMaintenanceExpenseCents += LeakSensorRepairCostCents;
				Tank.bLeakAlarmActive = false;
				Tank.bVaporRecoveryHealthy = true;
				Tank.LeakSensorHealth = 100.0f;
				Tank.PhysicalVarianceLiters = 0.0f;
				Tank.WaterContaminationPpm = 2.0f;
				Tank.LastDipstickLiters = Tank.CurrentLiters;
				Tank.LastDipstickVarianceLiters = 0.0f;
				bAllHealthy = true;
			}
		}
	}
	RecalculateStationRating();
	return bAllHealthy;
}

bool ACountyGasStationBuilding::InjectTankVarianceForSimulation(const ECountyFuelGrade Grade, const float VarianceLiters, const float WaterPpm)
{
	EnsureInitialized();
	FCountyFuelTankRecord* Tank = FindTankMutable(Grade);
	if (!Tank)
	{
		return false;
	}
	Tank->PhysicalVarianceLiters = FMath::Max(0.0f, VarianceLiters);
	Tank->WaterContaminationPpm = FMath::Max(0.0f, WaterPpm);
	return true;
}

// ============================================================================
// Fuel Pumps, Preauth Escrow, Drive-Off Prevention & Calibration
// ============================================================================

bool ACountyGasStationBuilding::StartPumpPreauth(
	const int32 PumpIndex,
	const ECountyFuelGrade Grade,
	const float RequestedLiters,
	const int64 PreauthEscrowCents,
	const FString& VehicleId,
	const bool bVehicleStationary,
	const bool bVehicleAccessible,
	const bool bIsEssentialRoute)
{
	EnsureInitialized();
	if (!bFuelPermitActive || !bVehicleStationary || !bVehicleAccessible || RequestedLiters <= 0.0f || PreauthEscrowCents <= 0)
	{
		return false;
	}

	FCountyFuelPumpRecord* Pump = FindPumpMutable(PumpIndex);
	FCountyFuelTankRecord* Tank = FindTankMutable(Grade);
	if (!Pump || !Tank)
	{
		return false;
	}
	if (Pump->State != ECountyGasPumpState::Idle)
	{
		return false;
	}

	const int32 UnitPrice = Tank->RetailPriceCentsPerLiter;
	if (UnitPrice <= 0)
	{
		return false;
	}

	// Finite fuel check — BUS-04 invariant: never mint fuel!
	// Essential routes may draw down into the bounded reserve; public vehicles stop at the reserve floor.
	const float MaxFromTank = bIsEssentialRoute
		? FMath::Max(0.0f, Tank->CurrentLiters)
		: Tank->GetAvailablePublicLiters(bEssentialReservePolicyEnabled);
	if (MaxFromTank <= KINDA_SMALL_NUMBER)
	{
		return false;
	}

	// Cap requested volume by escrow affordability and real tank inventory.
	const float MaxByEscrow = static_cast<float>(PreauthEscrowCents) / static_cast<float>(UnitPrice);
	const float ReservedLiters = FMath::Min(RequestedLiters, FMath::Min(MaxFromTank, MaxByEscrow));
	if (ReservedLiters <= KINDA_SMALL_NUMBER)
	{
		return false;
	}

	// Atomically reserve fuel out of underground tank so two pumps CANNOT double-sell the last liters.
	Tank->CurrentLiters = FMath::Max(0.0f, Tank->CurrentLiters - ReservedLiters);

	Pump->State = ECountyGasPumpState::Preauthorized;
	Pump->ActiveGrade = Grade;
	Pump->ConnectedVehicleId = VehicleId;
	Pump->bVehicleStationary = bVehicleStationary;
	Pump->bVehicleAccessible = bVehicleAccessible;
	Pump->bIsEssentialRoute = bIsEssentialRoute;
	Pump->PreauthEscrowCents = PreauthEscrowCents;
	Pump->LockedPriceCentsPerLiter = UnitPrice;
	Pump->RequestedLiters = RequestedLiters;
	Pump->ReservedLiters = ReservedLiters;
	Pump->DispensedLiters = 0.0f;
	Pump->SettledAmountCents = 0;
	Pump->RefundedEscrowCents = 0;
	Pump->bDriveOffAlert = false;
	Pump->DriveOffUnpaidCents = 0;
	Pump->PoliceReportId.Empty();

	RefreshSignText();
	return true;
}

float ACountyGasStationBuilding::TickPumpDispense(const int32 PumpIndex, const float DeltaSeconds)
{
	EnsureInitialized();
	if (DeltaSeconds <= 0.0f)
	{
		return 0.0f;
	}

	FCountyFuelPumpRecord* Pump = FindPumpMutable(PumpIndex);
	if (!Pump)
	{
		return 0.0f;
	}
	if (Pump->State != ECountyGasPumpState::Preauthorized && Pump->State != ECountyGasPumpState::Dispensing)
	{
		return 0.0f;
	}
	if (!Pump->bVehicleStationary || !Pump->bVehicleAccessible)
	{
		return 0.0f;
	}

	Pump->State = ECountyGasPumpState::Dispensing;
	const float RemainingReserved = FMath::Max(0.0f, Pump->ReservedLiters - Pump->DispensedLiters);
	const float WearPenalty = FMath::Lerp(1.0f, 0.72f, FMath::Clamp(Pump->NozzleWear / 100.0f, 0.0f, 1.0f));
	const float Added = FMath::Min(RemainingReserved, Pump->FlowRateLitersPerSec * WearPenalty * DeltaSeconds);

	Pump->DispensedLiters += Added;
	Pump->NozzleWear = FMath::Clamp(Pump->NozzleWear + Added * 0.015f, 0.0f, 100.0f);
	Pump->CalibrationDriftPercent = FMath::Clamp(Pump->CalibrationDriftPercent + Added * 0.0008f, -2.5f, 2.5f);

	if (Pump->DispensedLiters >= Pump->ReservedLiters - KINDA_SMALL_NUMBER)
	{
		Pump->DispensedLiters = Pump->ReservedLiters;
		Pump->State = ECountyGasPumpState::Settling;
	}
	return Added;
}

bool ACountyGasStationBuilding::StopAndSettlePump(const int32 PumpIndex, int64& OutSettledCents, int64& OutRefundedCents)
{
	EnsureInitialized();
	OutSettledCents = 0;
	OutRefundedCents = 0;

	FCountyFuelPumpRecord* Pump = FindPumpMutable(PumpIndex);
	if (!Pump)
	{
		return false;
	}
	if (Pump->State != ECountyGasPumpState::Preauthorized
		&& Pump->State != ECountyGasPumpState::Dispensing
		&& Pump->State != ECountyGasPumpState::Settling)
	{
		return false;
	}

	FCountyFuelTankRecord* Tank = FindTankMutable(Pump->ActiveGrade);
	const float UnpumpedReserved = FMath::Max(0.0f, Pump->ReservedLiters - Pump->DispensedLiters);
	if (Tank && UnpumpedReserved > 0.0f)
	{
		// Return unused reserved liters back into underground tank (strict fuel conservation!).
		Tank->CurrentLiters = FMath::Min(Tank->CapacityLiters, Tank->CurrentLiters + UnpumpedReserved);
	}
	if (Tank)
	{
		Tank->LifetimeDispensedLiters += Pump->DispensedLiters;
	}

	const int64 ExactCostCents = FMath::RoundToInt64(
		static_cast<double>(Pump->DispensedLiters) * static_cast<double>(Pump->LockedPriceCentsPerLiter));
	const int64 Settled = FMath::Clamp<int64>(ExactCostCents, 0, Pump->PreauthEscrowCents);
	const int64 Refund = FMath::Max<int64>(0, Pump->PreauthEscrowCents - Settled);

	Pump->SettledAmountCents = Settled;
	Pump->RefundedEscrowCents = Refund;
	Pump->LifetimeTransactions += 1;
	Pump->LifetimeLiters += Pump->DispensedLiters;

	OutSettledCents = Settled;
	OutRefundedCents = Refund;

	if (Settled > 0)
	{
		TotalFuelRevenueCents += Settled;
		CreditRevenue(Settled, FString::Printf(TEXT("Fuel Sale (%s, %.1f L)"), *FuelGradeToString(Pump->ActiveGrade), Pump->DispensedLiters));
	}

	Pump->ReservedLiters = 0.0f;
	Pump->RequestedLiters = 0.0f;
	Pump->DispensedLiters = 0.0f;
	Pump->PreauthEscrowCents = 0;
	Pump->ConnectedVehicleId.Empty();
	Pump->State = (Pump->NozzleWear >= 98.0f) ? ECountyGasPumpState::Maintenance : ECountyGasPumpState::Idle;
	Pump->bIsEssentialRoute = false;

	TotalCustomersServed += 1;
	RecalculateStationRating();
	RefreshSignText();
	return true;
}

bool ACountyGasStationBuilding::TriggerDriveOffAlert(const int32 PumpIndex)
{
	EnsureInitialized();
	FCountyFuelPumpRecord* Pump = FindPumpMutable(PumpIndex);
	if (!Pump)
	{
		return false;
	}
	if (Pump->State != ECountyGasPumpState::Dispensing && Pump->State != ECountyGasPumpState::Settling)
	{
		return false;
	}

	// Return any unpumped reserved fuel; unpaid portion is strictly what was actually dispensed.
	if (FCountyFuelTankRecord* Tank = FindTankMutable(Pump->ActiveGrade))
	{
		const float Unpumped = FMath::Max(0.0f, Pump->ReservedLiters - Pump->DispensedLiters);
		Tank->CurrentLiters = FMath::Min(Tank->CapacityLiters, Tank->CurrentLiters + Unpumped);
		Tank->LifetimeDispensedLiters += Pump->DispensedLiters;
	}

	const int64 UnpaidCents = FMath::RoundToInt64(
		static_cast<double>(Pump->DispensedLiters) * static_cast<double>(Pump->LockedPriceCentsPerLiter));

	Pump->State = ECountyGasPumpState::DriveOffAlert;
	Pump->bDriveOffAlert = true;
	Pump->DriveOffUnpaidCents = FMath::Max<int64>(0, UnpaidCents - Pump->PreauthEscrowCents);
	Pump->ReservedLiters = 0.0f;
	Pump->PreauthEscrowCents = 0;
	Pump->bVehicleStationary = false;

	ReportSafetyIncident(
		ECountyGasSafetyIncidentType::DriveOffTheft,
		2,
		FString::Printf(TEXT("Drive-off at %s (vehicle %s) — unpaid %s"),
			*Pump->Label, *Pump->ConnectedVehicleId, *CountyGasGarageMeshHelpers::FormatDollars(Pump->DriveOffUnpaidCents)),
		0,
		0);
	RecalculateStationRating();
	RefreshSignText();
	return true;
}

FString ACountyGasStationBuilding::FileDriveOffPoliceReport(const int32 PumpIndex, const FString& ReporterName)
{
	EnsureInitialized();
	FCountyFuelPumpRecord* Pump = FindPumpMutable(PumpIndex);
	if (!Pump || !Pump->bDriveOffAlert)
	{
		return FString();
	}

	const FString ReportId = NextId(TEXT("PD"));
	Pump->PoliceReportId = ReportId;
	Pump->bDriveOffAlert = false;
	Pump->DriveOffUnpaidCents = 0;
	Pump->DispensedLiters = 0.0f;
	Pump->ConnectedVehicleId.Empty();
	Pump->State = ECountyGasPumpState::Idle;

	for (FCountyGasSafetyIncident& Incident : SafetyIncidents)
	{
		if (!Incident.bResolved && Incident.Type == ECountyGasSafetyIncidentType::DriveOffTheft && Incident.Description.Contains(Pump->Label))
		{
			Incident.bResolved = true;
			Incident.ResolvedDay = CurrentDay;
			Incident.ResponderName = ReporterName;
		}
	}

	RecalculateStationRating();
	RefreshSignText();
	return ReportId;
}

bool ACountyGasStationBuilding::CalibratePumpNozzle(const int32 PumpIndex)
{
	EnsureInitialized();
	FCountyFuelPumpRecord* Pump = FindPumpMutable(PumpIndex);
	if (!Pump)
	{
		return false;
	}
	if (!TryDebit(PumpCalibrationCostCents, FString::Printf(TEXT("Calibrate %s Meter"), *Pump->Label)))
	{
		return false;
	}
	TotalMaintenanceExpenseCents += PumpCalibrationCostCents;
	Pump->CalibrationDriftPercent = 0.0f;
	Pump->LastCalibrationDay = CurrentDay;
	return true;
}

bool ACountyGasStationBuilding::ServicePumpNozzle(const int32 PumpIndex)
{
	EnsureInitialized();
	FCountyFuelPumpRecord* Pump = FindPumpMutable(PumpIndex);
	if (!Pump)
	{
		return false;
	}
	if (!TryDebit(PumpNozzleServiceCostCents, FString::Printf(TEXT("Service %s Nozzle"), *Pump->Label)))
	{
		return false;
	}
	TotalMaintenanceExpenseCents += PumpNozzleServiceCostCents;
	Pump->NozzleWear = 0.0f;
	Pump->CalibrationDriftPercent = 0.0f;
	Pump->LastCalibrationDay = CurrentDay;
	if (Pump->State == ECountyGasPumpState::Maintenance || Pump->State == ECountyGasPumpState::OutOfService)
	{
		Pump->State = ECountyGasPumpState::Idle;
	}
	RefreshSignText();
	return true;
}

// ============================================================================
// EV DC Fast Charging
// ============================================================================

float ACountyGasStationBuilding::GetTotalActiveEVLoadKW() const
{
	float Sum = 0.0f;
	for (const FCountyEVChargerRecord& Stall : EVChargers)
	{
		if (Stall.State == ECountyEVChargerState::Charging || Stall.State == ECountyEVChargerState::Handshake)
		{
			Sum += Stall.ActivePowerKW;
		}
	}
	return Sum;
}

float ACountyGasStationBuilding::GetTotalSiteLoadKW() const
{
	return BaseSiteLoadKW + GetTotalActiveEVLoadKW();
}

bool ACountyGasStationBuilding::StartEVChargeSession(
	const int32 StallIndex,
	const float TargetKWh,
	const int64 PreauthEscrowCents,
	const FString& VehicleId)
{
	EnsureInitialized();
	FCountyEVChargerRecord* Stall = FindEVChargerMutable(StallIndex);
	if (!Stall || Stall->State != ECountyEVChargerState::Idle || TargetKWh <= 0.0f || PreauthEscrowCents <= 0)
	{
		return false;
	}

	const float AvailableKW = FMath::Max(0.0f, MaxSiteGridLoadKW - GetTotalSiteLoadKW());
	if (AvailableKW < 15.0f)
	{
		ReportSafetyIncident(
			ECountyGasSafetyIncidentType::ElectricalLoadTrip,
			2,
			FString::Printf(TEXT("Grid load limit reached (%.0f/%.0f kW) while starting %s."), GetTotalSiteLoadKW(), MaxSiteGridLoadKW, *Stall->Label),
			0,
			0);
		return false;
	}

	const float MaxAffordableKWh = static_cast<float>(PreauthEscrowCents) / static_cast<float>(FMath::Max(1, Stall->PriceCentsPerKWh));
	Stall->State = ECountyEVChargerState::Charging;
	Stall->ConnectedVehicleId = VehicleId;
	Stall->TargetKWh = FMath::Min(TargetKWh, MaxAffordableKWh);
	Stall->DeliveredKWh = 0.0f;
	Stall->PreauthEscrowCents = PreauthEscrowCents;
	Stall->SettledAmountCents = 0;
	Stall->RefundedEscrowCents = 0;
	Stall->ActivePowerKW = FMath::Min(Stall->MaxPowerKW, AvailableKW);
	return true;
}

float ACountyGasStationBuilding::TickEVChargeSession(const int32 StallIndex, const float DeltaSeconds)
{
	EnsureInitialized();
	if (DeltaSeconds <= 0.0f)
	{
		return 0.0f;
	}

	FCountyEVChargerRecord* Stall = FindEVChargerMutable(StallIndex);
	if (!Stall || Stall->State != ECountyEVChargerState::Charging)
	{
		return 0.0f;
	}

	const float DeliveredNow = (Stall->ActivePowerKW * DeltaSeconds) / 3600.0f;
	const float Remaining = FMath::Max(0.0f, Stall->TargetKWh - Stall->DeliveredKWh);
	const float Clamped = FMath::Min(Remaining, DeliveredNow);

	Stall->DeliveredKWh += Clamped;
	Stall->CableTempCelsius = FMath::Clamp(24.0f + Stall->ActivePowerKW * 0.22f, 20.0f, 68.0f);
	Stall->ConnectorWear = FMath::Clamp(Stall->ConnectorWear + Clamped * 0.03f, 0.0f, 100.0f);

	if (Stall->DeliveredKWh >= Stall->TargetKWh - KINDA_SMALL_NUMBER)
	{
		Stall->DeliveredKWh = Stall->TargetKWh;
		Stall->State = ECountyEVChargerState::Complete;
		Stall->ActivePowerKW = 0.0f;
	}
	return Clamped;
}

bool ACountyGasStationBuilding::StopAndSettleEVCharge(const int32 StallIndex, int64& OutSettledCents, int64& OutRefundedCents)
{
	EnsureInitialized();
	OutSettledCents = 0;
	OutRefundedCents = 0;

	FCountyEVChargerRecord* Stall = FindEVChargerMutable(StallIndex);
	if (!Stall || (Stall->State != ECountyEVChargerState::Charging && Stall->State != ECountyEVChargerState::Complete))
	{
		return false;
	}

	const int64 GrossCents = FMath::RoundToInt64(static_cast<double>(Stall->DeliveredKWh) * static_cast<double>(Stall->PriceCentsPerKWh));
	const int64 Settled = FMath::Clamp<int64>(GrossCents, 0, Stall->PreauthEscrowCents);
	const int64 Refund = FMath::Max<int64>(0, Stall->PreauthEscrowCents - Settled);
	const int64 UtilityCost = FMath::RoundToInt64(static_cast<double>(Stall->DeliveredKWh) * static_cast<double>(Stall->WholesaleUtilityCentsPerKWh));

	Stall->SettledAmountCents = Settled;
	Stall->RefundedEscrowCents = Refund;
	Stall->LifetimeKWh += Stall->DeliveredKWh;
	Stall->LifetimeSessions += 1;

	TotalEVRevenueCents += Settled;
	TotalUtilityCostCents += UtilityCost;
	if (Settled > 0)
	{
		CreditRevenue(Settled, FString::Printf(TEXT("EV Charge Settlement (%s, %.1f kWh)"), *Stall->Label, Stall->DeliveredKWh));
	}

	OutSettledCents = Settled;
	OutRefundedCents = Refund;

	Stall->State = ECountyEVChargerState::Idle;
	Stall->ActivePowerKW = 0.0f;
	Stall->TargetKWh = 0.0f;
	Stall->DeliveredKWh = 0.0f;
	Stall->PreauthEscrowCents = 0;
	Stall->ConnectedVehicleId.Empty();
	Stall->CableTempCelsius = 24.0f;

	TotalCustomersServed += 1;
	RecalculateStationRating();
	return true;
}

// ============================================================================
// Convenience Store & Impulse Counter
// ============================================================================

bool ACountyGasStationBuilding::RestockConvenienceItem(const ECountyConvenienceItem Item, const int32 Quantity)
{
	EnsureInitialized();
	if (Quantity <= 0)
	{
		return false;
	}

	FCountyConvenienceStockRecord* Rec = FindStoreItemMutable(Item);
	if (!Rec)
	{
		return false;
	}
	const int32 AddQty = FMath::Min(Quantity, FMath::Max(0, Rec->MaxCapacity - Rec->StockCount));
	if (AddQty <= 0)
	{
		return false;
	}

	const int64 CostCents = static_cast<int64>(AddQty) * static_cast<int64>(Rec->WholesaleCostCents);
	if (!TryDebit(CostCents, FString::Printf(TEXT("Restock %s x%d"), *Rec->DisplayName, AddQty)))
	{
		return false;
	}
	Rec->StockCount += AddQty;
	TotalWholesaleCostCents += CostCents;
	return true;
}

bool ACountyGasStationBuilding::SetConvenienceItemPrice(const ECountyConvenienceItem Item, const int32 RetailPriceCents)
{
	EnsureInitialized();
	FCountyConvenienceStockRecord* Rec = FindStoreItemMutable(Item);
	if (!Rec || RetailPriceCents < 25 || RetailPriceCents > 25000)
	{
		return false;
	}
	Rec->RetailPriceCents = RetailPriceCents;
	return true;
}

bool ACountyGasStationBuilding::PurchaseConvenienceItems(const ECountyConvenienceItem Item, const int32 Quantity, int64& OutRevenueCents)
{
	EnsureInitialized();
	OutRevenueCents = 0;
	if (Quantity <= 0)
	{
		return false;
	}
	FCountyConvenienceStockRecord* Rec = FindStoreItemMutable(Item);
	if (!Rec || Rec->StockCount < Quantity)
	{
		return false;
	}

	float CharmMult = 1.0f;
	float IntelMult = 1.0f;
	float DexMult = 1.0f;
	GetPlayerStatMultipliers(CharmMult, IntelMult, DexMult);

	Rec->StockCount -= Quantity;
	Rec->UnitsSoldLifetime += Quantity;

	const int64 BaseRev = static_cast<int64>(Quantity) * static_cast<int64>(Rec->RetailPriceCents);
	// High charm boosts impulse-counter upsell tip revenue slightly (capped cleanly).
	const int64 ImpulseBonus = FMath::Max<int64>(0, FMath::RoundToInt64(BaseRev * FMath::Clamp(CharmMult - 1.0f, 0.0f, 0.15f)));
	OutRevenueCents = BaseRev + ImpulseBonus;
	TotalStoreRevenueCents += OutRevenueCents;
	CreditRevenue(OutRevenueCents, FString::Printf(TEXT("Store Sale: %s x%d"), *Rec->DisplayName, Quantity));
	TotalCustomersServed += 1;
	return true;
}

int32 ACountyGasStationBuilding::ApplyStoreShrinkCheck()
{
	EnsureInitialized();
	int32 TotalLost = 0;
	const float StaffDeterrence = HasActiveStaffForRole(ECountyGasStaffRole::Cashier) ? 0.5f : 1.0f;
	for (FCountyConvenienceStockRecord& Rec : StoreInventory)
	{
		if (Rec.StockCount <= 0)
		{
			continue;
		}
		const float ExpectedLoss = static_cast<float>(Rec.StockCount) * (Rec.ShrinkRiskPercent / 100.0f) * StaffDeterrence;
		const int32 Lost = FMath::Min(Rec.StockCount, FMath::FloorToInt(ExpectedLoss));
		if (Lost > 0)
		{
			Rec.StockCount -= Lost;
			TotalLost += Lost;
		}
	}
	return TotalLost;
}

bool ACountyGasStationBuilding::UseAirVacStation(int64& OutRevenueCents)
{
	EnsureInitialized();
	OutRevenueCents = AirVacPriceCents;
	TotalStoreRevenueCents += OutRevenueCents;
	TotalUtilityCostCents += 30;
	CreditRevenue(OutRevenueCents, TEXT("Air & Vac Station Fee"));
	return true;
}

bool ACountyGasStationBuilding::ExchangePropaneTank(int64& OutRevenueCents)
{
	return PurchaseConvenienceItems(ECountyConvenienceItem::PropaneTank, 1, OutRevenueCents);
}

// ============================================================================
// Automated Car Wash Tunnel
// ============================================================================

bool ACountyGasStationBuilding::StartCarWashCycle(const ECountyCarWashTier Tier, const FString& VehicleId)
{
	EnsureInitialized();
	if (!CarWash.bInstalled || CarWash.State != ECountyCarWashState::Idle)
	{
		return false;
	}
	if (static_cast<uint8>(Tier) > static_cast<uint8>(CarWash.MaxUnlockedTier))
	{
		return false;
	}

	const float WaterNeeded = (Tier == ECountyCarWashTier::Basic) ? 140.0f : (Tier == ECountyCarWashTier::Deluxe ? 190.0f : 230.0f);
	const float SoapNeeded = (Tier == ECountyCarWashTier::Basic) ? 0.6f : 0.9f;
	const float WaxNeeded = (Tier == ECountyCarWashTier::Basic) ? 0.0f : 0.45f;
	const float CeramicNeeded = (Tier == ECountyCarWashTier::Ceramic) ? 0.35f : 0.0f;

	if (CarWash.WaterTankLiters < WaterNeeded)
	{
		CarWash.State = ECountyCarWashState::OutOfWater;
		return false;
	}
	if (CarWash.SoapLiters < SoapNeeded || CarWash.WaxLiters < WaxNeeded || CarWash.CeramicSealantLiters < CeramicNeeded)
	{
		CarWash.State = ECountyCarWashState::OutOfChemicals;
		return false;
	}

	// Deduct water (recycling loop recovers WaterRecyclingRate immediately back to tank!).
	const float RecycledBack = WaterNeeded * FMath::Clamp(CarWash.WaterRecyclingRate, 0.0f, 0.85f);
	const float NetWaterConsumed = WaterNeeded - RecycledBack;
	CarWash.WaterTankLiters = FMath::Max(0.0f, CarWash.WaterTankLiters - NetWaterConsumed);
	CarWash.LifetimeWaterRecycledLiters += RecycledBack;

	CarWash.SoapLiters = FMath::Max(0.0f, CarWash.SoapLiters - SoapNeeded);
	CarWash.WaxLiters = FMath::Max(0.0f, CarWash.WaxLiters - WaxNeeded);
	CarWash.CeramicSealantLiters = FMath::Max(0.0f, CarWash.CeramicSealantLiters - CeramicNeeded);

	CarWash.ActiveTier = Tier;
	CarWash.ActiveVehicleId = VehicleId;
	CarWash.CycleProgress = 0.0f;
	CarWash.ElapsedSeconds = 0.0f;
	CarWash.CycleDurationSeconds = (Tier == ECountyCarWashTier::Basic) ? 40.0f : (Tier == ECountyCarWashTier::Deluxe ? 55.0f : 70.0f);
	CarWash.ActivePriceCents = GetCarWashTierPriceCents(Tier);
	CarWash.State = ECountyCarWashState::PreSoak;
	return true;
}

bool ACountyGasStationBuilding::TickCarWash(const float DeltaSeconds)
{
	EnsureInitialized();
	if (!CarWash.bInstalled || DeltaSeconds <= 0.0f)
	{
		return false;
	}
	if (CarWash.State == ECountyCarWashState::Idle
		|| CarWash.State == ECountyCarWashState::OutOfWater
		|| CarWash.State == ECountyCarWashState::OutOfChemicals
		|| CarWash.State == ECountyCarWashState::Maintenance)
	{
		return false;
	}

	CarWash.ElapsedSeconds += DeltaSeconds;
	CarWash.CycleProgress = FMath::Clamp(CarWash.ElapsedSeconds / FMath::Max(1.0f, CarWash.CycleDurationSeconds), 0.0f, 1.0f);

	if (CarWash.CycleProgress < 0.18f)
	{
		CarWash.State = ECountyCarWashState::PreSoak;
	}
	else if (CarWash.CycleProgress < 0.36f)
	{
		CarWash.State = ECountyCarWashState::Soap;
	}
	else if (CarWash.CycleProgress < 0.58f)
	{
		CarWash.State = ECountyCarWashState::Scrub;
	}
	else if (CarWash.CycleProgress < 0.75f)
	{
		CarWash.State = ECountyCarWashState::Rinse;
	}
	else if (CarWash.CycleProgress < 0.88f && CarWash.ActiveTier == ECountyCarWashTier::Ceramic)
	{
		CarWash.State = ECountyCarWashState::CeramicCoat;
	}
	else if (CarWash.CycleProgress < 1.0f)
	{
		CarWash.State = ECountyCarWashState::Dry;
	}
	else
	{
		// Complete wash cycle & settle revenue!
		TotalCarWashRevenueCents += CarWash.ActivePriceCents;
		CarWash.LifetimeRevenueCents += CarWash.ActivePriceCents;
		CarWash.LifetimeWashes += 1;
		CarWash.BrushWear = FMath::Clamp(CarWash.BrushWear + 1.25f, 0.0f, 100.0f);
		CreditRevenue(CarWash.ActivePriceCents, FString::Printf(TEXT("Car Wash (%s)"), *CarWashTierToString(CarWash.ActiveTier)));

		CarWash.ActiveVehicleId.Empty();
		CarWash.ElapsedSeconds = 0.0f;
		CarWash.CycleProgress = 0.0f;
		CarWash.State = (CarWash.BrushWear >= 98.0f) ? ECountyCarWashState::Maintenance : ECountyCarWashState::Idle;
		TotalCustomersServed += 1;
		RecalculateStationRating();
		return true;
	}
	return false;
}

bool ACountyGasStationBuilding::RefillCarWashWaterAndChemicals()
{
	EnsureInitialized();
	if (!CarWash.bInstalled)
	{
		return false;
	}
	if (!TryDebit(CarWashRefillCostCents, TEXT("Car Wash Water & Chemical Refill")))
	{
		return false;
	}
	TotalMaintenanceExpenseCents += CarWashRefillCostCents;
	CarWash.WaterTankLiters = CarWash.MaxWaterTankLiters;
	CarWash.SoapLiters = CarWash.MaxSoapLiters;
	CarWash.WaxLiters = CarWash.MaxWaxLiters;
	CarWash.CeramicSealantLiters = CarWash.MaxCeramicLiters;
	if (CarWash.State == ECountyCarWashState::OutOfWater || CarWash.State == ECountyCarWashState::OutOfChemicals)
	{
		CarWash.State = ECountyCarWashState::Idle;
	}
	return true;
}

bool ACountyGasStationBuilding::ServiceCarWashBrushes()
{
	EnsureInitialized();
	if (!CarWash.bInstalled)
	{
		return false;
	}
	if (!TryDebit(CarWashBrushServiceCostCents, TEXT("Car Wash Brush & Nozzle Service")))
	{
		return false;
	}
	TotalMaintenanceExpenseCents += CarWashBrushServiceCostCents;
	CarWash.BrushWear = 0.0f;
	if (CarWash.State == ECountyCarWashState::Maintenance)
	{
		CarWash.State = ECountyCarWashState::Idle;
	}
	return true;
}

// ============================================================================
// Staffing, Shifts, Customer Queue & Safety Incidents
// ============================================================================

FString ACountyGasStationBuilding::HireStaff(const FString& Name, const ECountyGasStaffRole InRole, const int32 ShiftIndex, const int64 HourlyWageCents)
{
	EnsureInitialized();
	if (Name.TrimStartAndEnd().IsEmpty())
	{
		return FString();
	}

	FCountyGasStaffMember Member;
	Member.StaffId = NextId(TEXT("GST"));
	Member.Name = Name.TrimStartAndEnd();
	Member.Role = InRole;
	Member.ShiftIndex = FMath::Clamp(ShiftIndex, 0, 2);
	Member.HourlyWageCents = (HourlyWageCents > 0) ? HourlyWageCents : DefaultWageForRole(InRole);
	Member.Morale = 0.86f;
	Member.Skill = (InRole == ECountyGasStaffRole::Manager) ? 0.85f : 0.65f;
	Member.bOnDuty = (Member.ShiftIndex == ActiveShiftIndex);
	Member.bCertifiedHazmat = (InRole == ECountyGasStaffRole::Manager || InRole == ECountyGasStaffRole::Attendant || InRole == ECountyGasStaffRole::Owner);
	Staff.Add(Member);
	return Member.StaffId;
}

bool ACountyGasStationBuilding::FireStaff(const FString& StaffId)
{
	EnsureInitialized();
	const int32 Removed = Staff.RemoveAll([&StaffId](const FCountyGasStaffMember& M) { return M.StaffId == StaffId; });
	return Removed > 0;
}

bool ACountyGasStationBuilding::AssignStaffShift(const FString& StaffId, const int32 NewShiftIndex)
{
	EnsureInitialized();
	FCountyGasStaffMember* Member = FindStaffMutable(StaffId);
	if (!Member)
	{
		return false;
	}
	Member->ShiftIndex = FMath::Clamp(NewShiftIndex, 0, 2);
	Member->bOnDuty = (Member->ShiftIndex == ActiveShiftIndex);
	return true;
}

bool ACountyGasStationBuilding::SetStaffOnDuty(const FString& StaffId, const bool bOnDuty)
{
	EnsureInitialized();
	FCountyGasStaffMember* Member = FindStaffMutable(StaffId);
	if (!Member)
	{
		return false;
	}
	Member->bOnDuty = bOnDuty;
	return true;
}

int64 ACountyGasStationBuilding::ProcessPayrollShift(const float ShiftHours)
{
	EnsureInitialized();
	if (ShiftHours <= 0.0f)
	{
		return 0;
	}

	int64 TotalPaid = 0;
	for (FCountyGasStaffMember& Member : Staff)
	{
		if (!Member.bOnDuty || Member.Role == ECountyGasStaffRole::Owner)
		{
			continue;
		}
		const int64 WageDue = FMath::RoundToInt64(static_cast<double>(Member.HourlyWageCents) * static_cast<double>(ShiftHours));
		Member.HoursLogged += ShiftHours;
		Member.ShiftsWorked += 1;
		if (TryDebit(WageDue, FString::Printf(TEXT("Gas Staff Payroll (%s)"), *Member.Name)))
		{
			Member.LifetimePaidWageCents += WageDue;
			Member.Morale = FMath::Clamp(Member.Morale + 0.02f, 0.0f, 1.0f);
			TotalPaid += WageDue;
		}
		else
		{
			Member.UnpaidWageCents += WageDue;
			Member.Morale = FMath::Clamp(Member.Morale - 0.12f, 0.0f, 1.0f);
		}
	}

	TotalWageExpenseCents += TotalPaid;
	return TotalPaid;
}

void ACountyGasStationBuilding::SetActiveRole(const ECountyGasStaffRole NewRole)
{
	ActiveRole = NewRole;
	RefreshSignText();
}

FString ACountyGasStationBuilding::EnqueueCustomer(
	const FString& DisplayName,
	const ECountyGasCustomerNeed Need,
	const ECountyFuelGrade DesiredGrade,
	const float RequestedLiters,
	const bool bEssentialRoute,
	const bool bPotentialDriveOff)
{
	EnsureInitialized();
	if (CustomerQueue.Num() >= MaxQueueLength)
	{
		return FString();
	}

	FCountyGasCustomerQueueEntry Entry;
	Entry.CustomerId = NextId(TEXT("GCU"));
	Entry.DisplayName = DisplayName.IsEmpty() ? TEXT("Passing Motorist") : DisplayName;
	Entry.Need = Need;
	Entry.DesiredGrade = DesiredGrade;
	Entry.RequestedLiters = FMath::Max(1.0f, RequestedLiters);
	Entry.RequestedKWh = 35.0f;
	Entry.MaxPatienceSeconds = bEssentialRoute ? 180.0f : 90.0f;
	Entry.Patience = 1.0f;
	Entry.Satisfaction = 0.85f;
	Entry.bEssentialRoute = bEssentialRoute;
	Entry.bPotentialDriveOff = bPotentialDriveOff;
	Entry.BudgetCents = 15000;
	CustomerQueue.Add(Entry);
	return Entry.CustomerId;
}

int32 ACountyGasStationBuilding::AdvanceCustomerQueue(const float DeltaSeconds)
{
	EnsureInitialized();
	if (DeltaSeconds <= 0.0f)
	{
		return 0;
	}

	const float StaffSpeedBonus = 1.0f - FMath::Clamp(ResolveOnDutySkillBonus(ECountyGasStaffRole::Cashier) * 0.2f, 0.0f, 0.25f);
	int32 WalkOuts = 0;

	for (int32 i = CustomerQueue.Num() - 1; i >= 0; --i)
	{
		FCountyGasCustomerQueueEntry& Entry = CustomerQueue[i];
		Entry.WaitedSeconds += DeltaSeconds * StaffSpeedBonus;
		Entry.Patience = FMath::Clamp(1.0f - (Entry.WaitedSeconds / FMath::Max(1.0f, Entry.MaxPatienceSeconds)), 0.0f, 1.0f);
		Entry.Satisfaction = FMath::Lerp(0.30f, 0.95f, Entry.Patience);

		if (Entry.Patience <= 0.0f)
		{
			Entry.bWalkedOut = true;
			++WalkOuts;
			++TotalWalkOuts;
			CustomerQueue.RemoveAt(i);
		}
	}

	if (WalkOuts > 0)
	{
		AverageCustomerSatisfaction = FMath::Clamp(AverageCustomerSatisfaction - 0.03f * WalkOuts, 0.0f, 1.0f);
		RecalculateStationRating();
	}
	return WalkOuts;
}

bool ACountyGasStationBuilding::ServeNextQueuedCustomer()
{
	EnsureInitialized();
	if (CustomerQueue.IsEmpty())
	{
		return false;
	}

	const FCountyGasCustomerQueueEntry Entry = CustomerQueue[0];
	CustomerQueue.RemoveAt(0);

	if (Entry.Need == ECountyGasCustomerNeed::Fuel)
	{
		// Find first idle pump and perform immediate full service flow.
		for (FCountyFuelPumpRecord& Pump : Pumps)
		{
			if (Pump.State == ECountyGasPumpState::Idle)
			{
				const int64 Escrow = FMath::Max<int64>(Entry.BudgetCents, 2000);
				if (!StartPumpPreauth(Pump.PumpIndex, Entry.DesiredGrade, Entry.RequestedLiters, Escrow, Entry.CustomerId, true, true, Entry.bEssentialRoute))
				{
					return false;
				}
				TickPumpDispense(Pump.PumpIndex, 240.0f);
				if (Entry.bPotentialDriveOff)
				{
					TriggerDriveOffAlert(Pump.PumpIndex);
					return true;
				}
				int64 Settled = 0;
				int64 Refund = 0;
				return StopAndSettlePump(Pump.PumpIndex, Settled, Refund);
			}
		}
		return false;
	}
	if (Entry.Need == ECountyGasCustomerNeed::EVCharge)
	{
		for (FCountyEVChargerRecord& Stall : EVChargers)
		{
			if (Stall.State == ECountyEVChargerState::Idle)
			{
				if (!StartEVChargeSession(Stall.StallIndex, Entry.RequestedKWh, Entry.BudgetCents, Entry.CustomerId))
				{
					return false;
				}
				TickEVChargeSession(Stall.StallIndex, 3600.0f);
				int64 Settled = 0;
				int64 Refund = 0;
				return StopAndSettleEVCharge(Stall.StallIndex, Settled, Refund);
			}
		}
		return false;
	}
	if (Entry.Need == ECountyGasCustomerNeed::CarWash)
	{
		return StartCarWashCycle(Entry.DesiredWashTier, Entry.CustomerId);
	}
	if (Entry.Need == ECountyGasCustomerNeed::AirVac)
	{
		int64 Rev = 0;
		return UseAirVacStation(Rev);
	}
	if (Entry.Need == ECountyGasCustomerNeed::PropaneExchange)
	{
		int64 Rev = 0;
		return ExchangePropaneTank(Rev);
	}

	int64 StoreRev = 0;
	return PurchaseConvenienceItems(Entry.DesiredStoreItem, 1, StoreRev);
}

FString ACountyGasStationBuilding::ReportSafetyIncident(
	const ECountyGasSafetyIncidentType Type,
	const int32 Severity,
	const FString& Description,
	const int64 CleanupCostCents,
	const int64 ComplianceFineCents)
{
	EnsureInitialized();
	FCountyGasSafetyIncident Incident;
	Incident.IncidentId = NextId(TEXT("SAF"));
	Incident.Type = Type;
	Incident.Severity = FMath::Clamp(Severity, 1, 5);
	Incident.Description = Description;
	Incident.CleanupCostCents = FMath::Max<int64>(0, CleanupCostCents);
	Incident.ComplianceFineCents = FMath::Max<int64>(0, ComplianceFineCents);
	Incident.bResolved = false;
	Incident.ReportedDay = CurrentDay;
	SafetyIncidents.Add(Incident);
	RecalculateStationRating();
	return Incident.IncidentId;
}

bool ACountyGasStationBuilding::CleanFuelSpill(const FString& IncidentId, const FString& ResponderName)
{
	return ResolveSafetyIncident(IncidentId, ResponderName);
}

bool ACountyGasStationBuilding::RunFireExtinguisherInspection(const FString& InspectorName)
{
	EnsureInitialized();
	if (!TryDebit(FireExtinguisherServiceCostCents, TEXT("Fire Extinguisher Inspection & Tagging")))
	{
		return false;
	}
	TotalMaintenanceExpenseCents += FireExtinguisherServiceCostCents;
	LastFireExtinguisherCheckDay = CurrentDay;
	bFireExtinguisherCompliant = true;

	for (FCountyGasSafetyIncident& Incident : SafetyIncidents)
	{
		if (!Incident.bResolved && Incident.Type == ECountyGasSafetyIncidentType::FireExtinguisherDue)
		{
			Incident.bResolved = true;
			Incident.ResolvedDay = CurrentDay;
			Incident.ResponderName = InspectorName;
		}
	}
	RecalculateStationRating();
	return true;
}

bool ACountyGasStationBuilding::ResolveSafetyIncident(const FString& IncidentId, const FString& ResponderName)
{
	EnsureInitialized();
	FCountyGasSafetyIncident* Incident = FindIncidentMutable(IncidentId);
	if (!Incident || Incident->bResolved)
	{
		return false;
	}

	const int64 TotalCost = Incident->CleanupCostCents + Incident->ComplianceFineCents;
	if (TotalCost > 0)
	{
		if (!TryDebit(TotalCost, FString::Printf(TEXT("Resolve Safety Incident %s"), *IncidentId)))
		{
			return false;
		}
		TotalSpillAndFineCents += TotalCost;
	}

	Incident->bResolved = true;
	Incident->ResolvedDay = CurrentDay;
	Incident->ResponderName = ResponderName;
	RecalculateStationRating();
	return true;
}

void ACountyGasStationBuilding::SimulateStationTick(const float DeltaMinutes)
{
	EnsureInitialized();
	if (DeltaMinutes <= 0.0f)
	{
		return;
	}
	const float DeltaSeconds = DeltaMinutes * 60.0f;
	AdvanceFuelDeliveries(DeltaMinutes, false);
	AdvanceCustomerQueue(DeltaSeconds);
	for (FCountyFuelPumpRecord& Pump : Pumps)
	{
		if (Pump.State == ECountyGasPumpState::Dispensing || Pump.State == ECountyGasPumpState::Preauthorized)
		{
			TickPumpDispense(Pump.PumpIndex, DeltaSeconds);
		}
	}
	for (FCountyEVChargerRecord& Stall : EVChargers)
	{
		if (Stall.State == ECountyEVChargerState::Charging)
		{
			TickEVChargeSession(Stall.StallIndex, DeltaSeconds);
		}
	}
	if (CarWash.bInstalled)
	{
		TickCarWash(DeltaSeconds);
	}
}

void ACountyGasStationBuilding::AdvanceDay()
{
	EnsureInitialized();
	++CurrentDay;
	ApplyStoreShrinkCheck();

	// Fire extinguisher compliance check due every 30 days.
	if ((CurrentDay - LastFireExtinguisherCheckDay) > 30 && bFireExtinguisherCompliant)
	{
		bFireExtinguisherCompliant = false;
		ReportSafetyIncident(
			ECountyGasSafetyIncidentType::FireExtinguisherDue,
			2,
			TEXT("Forecourt fire extinguisher inspection tag expired."),
			FireExtinguisherServiceCostCents,
			10000);
	}

	RecalculateStationRating();
	RefreshSignText();
}

// ============================================================================
// Pure Getters & Static Label Helpers
// ============================================================================

float ACountyGasStationBuilding::GetTankCurrentLiters(const ECountyFuelGrade Grade) const
{
	const FCountyFuelTankRecord* Tank = FindTank(Grade);
	return Tank ? Tank->CurrentLiters : 0.0f;
}

float ACountyGasStationBuilding::GetTankAvailablePublicLiters(const ECountyFuelGrade Grade) const
{
	const FCountyFuelTankRecord* Tank = FindTank(Grade);
	return Tank ? Tank->GetAvailablePublicLiters(bEssentialReservePolicyEnabled) : 0.0f;
}

int32 ACountyGasStationBuilding::GetTankRetailPrice(const ECountyFuelGrade Grade) const
{
	const FCountyFuelTankRecord* Tank = FindTank(Grade);
	return Tank ? Tank->RetailPriceCentsPerLiter : 108;
}

int32 ACountyGasStationBuilding::GetTankWholesalePrice(const ECountyFuelGrade Grade) const
{
	const FCountyFuelTankRecord* Tank = FindTank(Grade);
	return Tank ? Tank->WholesaleRackCentsPerLiter : 78;
}

int32 ACountyGasStationBuilding::GetStoreItemStock(const ECountyConvenienceItem Item) const
{
	const FCountyConvenienceStockRecord* Rec = FindStoreItem(Item);
	return Rec ? Rec->StockCount : 0;
}

int32 ACountyGasStationBuilding::GetOpenSafetyIncidentCount() const
{
	int32 Count = 0;
	for (const FCountyGasSafetyIncident& Inc : SafetyIncidents)
	{
		if (!Inc.bResolved)
		{
			++Count;
		}
	}
	return Count;
}

FString ACountyGasStationBuilding::FuelGradeToString(const ECountyFuelGrade Grade)
{
	switch (Grade)
	{
	case ECountyFuelGrade::Mid89: return TEXT("Mid89");
	case ECountyFuelGrade::Premium93: return TEXT("Premium93");
	case ECountyFuelGrade::Diesel: return TEXT("Diesel");
	case ECountyFuelGrade::Regular87:
	default: return TEXT("Regular87");
	}
}

FString ACountyGasStationBuilding::ConvenienceItemToString(const ECountyConvenienceItem Item)
{
	switch (Item)
	{
	case ECountyConvenienceItem::ColdDrinks: return TEXT("ColdDrinks");
	case ECountyConvenienceItem::Coffee: return TEXT("Coffee");
	case ECountyConvenienceItem::IceBag: return TEXT("IceBag");
	case ECountyConvenienceItem::PropaneTank: return TEXT("PropaneTank");
	case ECountyConvenienceItem::WasherFluid: return TEXT("WasherFluid");
	case ECountyConvenienceItem::MotorOilBottle: return TEXT("MotorOilBottle");
	case ECountyConvenienceItem::AirVacToken: return TEXT("AirVacToken");
	case ECountyConvenienceItem::Snacks:
	default: return TEXT("Snacks");
	}
}

FString ACountyGasStationBuilding::GasRoleToString(const ECountyGasStaffRole Role)
{
	switch (Role)
	{
	case ECountyGasStaffRole::Manager: return TEXT("Manager");
	case ECountyGasStaffRole::Attendant: return TEXT("Attendant");
	case ECountyGasStaffRole::Cashier: return TEXT("Cashier");
	case ECountyGasStaffRole::CarWashTech: return TEXT("CarWashTech");
	case ECountyGasStaffRole::Owner:
	default: return TEXT("Owner");
	}
}

FString ACountyGasStationBuilding::CarWashTierToString(const ECountyCarWashTier Tier)
{
	switch (Tier)
	{
	case ECountyCarWashTier::Deluxe: return TEXT("Deluxe");
	case ECountyCarWashTier::Ceramic: return TEXT("Ceramic");
	case ECountyCarWashTier::Basic:
	default: return TEXT("Basic");
	}
}

int64 ACountyGasStationBuilding::GetCarWashTierPriceCents(const ECountyCarWashTier Tier)
{
	switch (Tier)
	{
	case ECountyCarWashTier::Deluxe: return 1900;
	case ECountyCarWashTier::Ceramic: return 2900;
	case ECountyCarWashTier::Basic:
	default: return 1200;
	}
}

// ============================================================================
// Private Helpers & Procedural Meshes
// ============================================================================

FCountyFuelTankRecord* ACountyGasStationBuilding::FindTankMutable(const ECountyFuelGrade Grade)
{
	for (FCountyFuelTankRecord& Tank : Tanks)
	{
		if (Tank.Grade == Grade)
		{
			return &Tank;
		}
	}
	return nullptr;
}

const FCountyFuelTankRecord* ACountyGasStationBuilding::FindTank(const ECountyFuelGrade Grade) const
{
	for (const FCountyFuelTankRecord& Tank : Tanks)
	{
		if (Tank.Grade == Grade)
		{
			return &Tank;
		}
	}
	return nullptr;
}

FCountyFuelPumpRecord* ACountyGasStationBuilding::FindPumpMutable(const int32 PumpIndex)
{
	for (FCountyFuelPumpRecord& Pump : Pumps)
	{
		if (Pump.PumpIndex == PumpIndex)
		{
			return &Pump;
		}
	}
	return nullptr;
}

const FCountyFuelPumpRecord* ACountyGasStationBuilding::FindPump(const int32 PumpIndex) const
{
	for (const FCountyFuelPumpRecord& Pump : Pumps)
	{
		if (Pump.PumpIndex == PumpIndex)
		{
			return &Pump;
		}
	}
	return nullptr;
}

FCountyEVChargerRecord* ACountyGasStationBuilding::FindEVChargerMutable(const int32 StallIndex)
{
	for (FCountyEVChargerRecord& Stall : EVChargers)
	{
		if (Stall.StallIndex == StallIndex)
		{
			return &Stall;
		}
	}
	return nullptr;
}

const FCountyEVChargerRecord* ACountyGasStationBuilding::FindEVCharger(const int32 StallIndex) const
{
	for (const FCountyEVChargerRecord& Stall : EVChargers)
	{
		if (Stall.StallIndex == StallIndex)
		{
			return &Stall;
		}
	}
	return nullptr;
}

FCountyConvenienceStockRecord* ACountyGasStationBuilding::FindStoreItemMutable(const ECountyConvenienceItem Item)
{
	for (FCountyConvenienceStockRecord& Rec : StoreInventory)
	{
		if (Rec.ItemType == Item)
		{
			return &Rec;
		}
	}
	return nullptr;
}

const FCountyConvenienceStockRecord* ACountyGasStationBuilding::FindStoreItem(const ECountyConvenienceItem Item) const
{
	for (const FCountyConvenienceStockRecord& Rec : StoreInventory)
	{
		if (Rec.ItemType == Item)
		{
			return &Rec;
		}
	}
	return nullptr;
}

FCountyFuelDeliveryOrder* ACountyGasStationBuilding::FindDeliveryMutable(const FString& OrderId)
{
	for (FCountyFuelDeliveryOrder& Order : Deliveries)
	{
		if (Order.OrderId == OrderId)
		{
			return &Order;
		}
	}
	return nullptr;
}

FCountyGasSafetyIncident* ACountyGasStationBuilding::FindIncidentMutable(const FString& IncidentId)
{
	for (FCountyGasSafetyIncident& Incident : SafetyIncidents)
	{
		if (Incident.IncidentId == IncidentId)
		{
			return &Incident;
		}
	}
	return nullptr;
}

FCountyGasStaffMember* ACountyGasStationBuilding::FindStaffMutable(const FString& StaffId)
{
	for (FCountyGasStaffMember& Member : Staff)
	{
		if (Member.StaffId == StaffId)
		{
			return &Member;
		}
	}
	return nullptr;
}

int64 ACountyGasStationBuilding::DefaultWageForRole(const ECountyGasStaffRole Role)
{
	switch (Role)
	{
	case ECountyGasStaffRole::Manager: return 2600;
	case ECountyGasStaffRole::CarWashTech: return 1900;
	case ECountyGasStaffRole::Attendant: return 1750;
	case ECountyGasStaffRole::Cashier: return 1650;
	case ECountyGasStaffRole::Owner:
	default: return 0;
	}
}

float ACountyGasStationBuilding::ComputeSpillChanceForOrder(const FCountyFuelDeliveryOrder& Order, const bool bTankHealthy)
{
	float Chance = SpillRiskBaseProbability;
	if (!bTankHealthy)
	{
		Chance += 0.25f;
	}
	if (Order.DeliveryType == ECountyFuelDeliveryType::Rush)
	{
		Chance += 0.08f;
	}
	if (Order.bHasSplitSecondary)
	{
		Chance += 0.05f;
	}
	return FMath::Clamp(Chance, 0.0f, 0.90f);
}

float ACountyGasStationBuilding::ResolveOnDutySkillBonus(const ECountyGasStaffRole PreferredRole) const
{
	float Best = 0.0f;
	for (const FCountyGasStaffMember& Member : Staff)
	{
		if (Member.bOnDuty && (Member.Role == PreferredRole || Member.Role == ECountyGasStaffRole::Manager))
		{
			Best = FMath::Max(Best, Member.Skill * Member.Morale);
		}
	}
	return Best;
}

bool ACountyGasStationBuilding::HasActiveStaffForRole(const ECountyGasStaffRole InRole) const
{
	for (const FCountyGasStaffMember& Member : Staff)
	{
		if (Member.bOnDuty && Member.Role == InRole)
		{
			return true;
		}
	}
	return false;
}

void ACountyGasStationBuilding::RecalculateStationRating()
{
	const int32 OpenIncidents = GetOpenSafetyIncidentCount();
	float Score = 0.78f + (AverageCustomerSatisfaction - 0.75f) * 0.45f;
	Score += (Pumps.Num() - MinFuelPumps) * 0.01f;
	Score += EVChargers.Num() * 0.02f;
	if (CarWash.bInstalled)
	{
		Score += 0.04f;
	}
	if (!bFireExtinguisherCompliant)
	{
		Score -= 0.08f;
	}
	Score -= OpenIncidents * 0.06f;
	StationRating = FMath::Clamp(Score, 0.10f, 1.0f);
}

void ACountyGasStationBuilding::GetPlayerStatMultipliers(float& OutCharmMult, float& OutIntelMult, float& OutDexMult) const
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

bool ACountyGasStationBuilding::TryDebit(const int64 AmountCents, const FString& Reason) const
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

void ACountyGasStationBuilding::CreditRevenue(const int64 AmountCents, const FString& Reason) const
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

FLinearColor ACountyGasStationBuilding::PumpStateToColor(const ECountyGasPumpState State) const
{
	switch (State)
	{
	case ECountyGasPumpState::Dispensing: return FLinearColor(0.20f, 0.90f, 0.35f);
	case ECountyGasPumpState::Preauthorized: return FLinearColor(0.20f, 0.65f, 1.0f);
	case ECountyGasPumpState::Settling: return FLinearColor(1.0f, 0.82f, 0.18f);
	case ECountyGasPumpState::DriveOffAlert: return FLinearColor(1.0f, 0.12f, 0.12f);
	case ECountyGasPumpState::Maintenance:
	case ECountyGasPumpState::OutOfService: return FLinearColor(0.95f, 0.45f, 0.12f);
	case ECountyGasPumpState::Idle:
	default: return FLinearColor(0.82f, 0.90f, 0.95f);
	}
}

FLinearColor ACountyGasStationBuilding::EVStateToColor(const ECountyEVChargerState State) const
{
	switch (State)
	{
	case ECountyEVChargerState::Charging: return FLinearColor(0.15f, 0.95f, 0.72f);
	case ECountyEVChargerState::Complete: return FLinearColor(0.30f, 0.85f, 1.0f);
	case ECountyEVChargerState::Faulted: return FLinearColor(1.0f, 0.22f, 0.15f);
	case ECountyEVChargerState::Offline: return FLinearColor(0.35f, 0.35f, 0.38f);
	case ECountyEVChargerState::Idle:
	default: return FLinearColor(0.20f, 0.65f, 0.95f);
	}
}

void ACountyGasStationBuilding::RefreshSignText()
{
	if (SignText)
	{
		SignText->SetText(FText::FromString(StationName.ToUpper()));
	}
	if (PriceBoardText)
	{
		const FString Line = FString::Printf(
			TEXT("87: %s/L | 89: %s/L | 93: %s/L | DSL: %s/L"),
			*CountyGasGarageMeshHelpers::FormatDollars(GetTankRetailPrice(ECountyFuelGrade::Regular87)),
			*CountyGasGarageMeshHelpers::FormatDollars(GetTankRetailPrice(ECountyFuelGrade::Mid89)),
			*CountyGasGarageMeshHelpers::FormatDollars(GetTankRetailPrice(ECountyFuelGrade::Premium93)),
			*CountyGasGarageMeshHelpers::FormatDollars(GetTankRetailPrice(ECountyFuelGrade::Diesel)));
		PriceBoardText->SetText(FText::FromString(Line));
	}
	if (StatusSignText)
	{
		const FString Status = FString::Printf(
			TEXT("Pumps %d/%d | EV %d/%d | Reg87 %.0fL | Queue %d | Rating %.0f%% | [E] Action"),
			Pumps.Num(), MaxFuelPumps,
			EVChargers.Num(), MaxEVChargers,
			GetTankCurrentLiters(ECountyFuelGrade::Regular87),
			CustomerQueue.Num(),
			StationRating * 100.0f);
		StatusSignText->SetText(FText::FromString(Status));
	}
}

void ACountyGasStationBuilding::RebuildVisualModules()
{
	if (!GetWorld())
	{
		RefreshSignText();
		return;
	}
	CountyGasGarageMeshHelpers::ClearDynamicVisuals(DynamicParts, ModuleLabels, DynamicLights);

	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!Cube)
	{
		RefreshSignText();
		return;
	}

	const FLinearColor ConcreteColor(0.32f, 0.33f, 0.35f);
	const FLinearColor CanopyWhite(0.92f, 0.93f, 0.94f);
	const FLinearColor AccentRed(0.78f, 0.14f, 0.12f);
	const FLinearColor AccentTeal(0.10f, 0.56f, 0.62f);
	const FLinearColor StoreWall(0.84f, 0.80f, 0.72f);

	// Forecourt concrete apron slab
	CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
		FVector(0.f, 0.f, -8.f), FVector(18.0f, 14.0f, 0.16f), ConcreteColor, true);

	// Overhead canopy scaled cleanly with active pump count
	const int32 IslandCount = FMath::Max(1, (Pumps.Num() + 1) / 2);
	const float CanopyWidthScale = 4.0f + IslandCount * 2.8f;
	CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
		FVector(0.f, -120.f, 440.f), FVector(CanopyWidthScale, 6.2f, 0.45f), CanopyWhite, false);
	// Canopy brand stripe fascia
	CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
		FVector(0.f, -430.f, 448.f), FVector(CanopyWidthScale + 0.08f, 0.14f, 0.60f), AccentRed, false);

	// Structural canopy pillars & modular fuel islands + pumps
	for (int32 i = 0; i < Pumps.Num(); ++i)
	{
		const FCountyFuelPumpRecord& Pump = Pumps[i];
		const int32 IslandIdx = i / 2;
		const float OffsetInIsland = (i % 2 == 0) ? -90.f : 90.f;
		const float IslandX = -((IslandCount - 1) * 140.f) + IslandIdx * 280.f;
		const FVector PumpBase(IslandX + OffsetInIsland, -120.f, 0.f);

		if (i % 2 == 0)
		{
			// Concrete island curb
			CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
				FVector(IslandX, -120.f, 10.f), FVector(2.8f, 1.15f, 0.22f), ConcreteColor * 1.2f, true);
			// Canopy support pillar
			CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
				FVector(IslandX, -120.f, 225.f), FVector(0.42f, 0.42f, 4.30f), CanopyWhite, true);
			// Canopy underside warm LED light
			CountyGasGarageMeshHelpers::AddProceduralLight(this, Root, DynamicLights,
				FVector(IslandX, -120.f, 405.f), FLinearColor(1.0f, 0.96f, 0.88f), 4200.f, 700.f);
		}

		// Fuel dispenser body
		CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
			PumpBase + FVector(0.f, 0.f, 88.f), FVector(0.75f, 0.56f, 1.56f), CanopyWhite, true);
		// Dispenser top valance status beacon
		CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
			PumpBase + FVector(0.f, 0.f, 174.f), FVector(0.82f, 0.62f, 0.20f), PumpStateToColor(Pump.State), false);

		CountyGasGarageMeshHelpers::AddProceduralLabel(this, Root, ModuleLabels,
			PumpBase + FVector(0.f, -34.f, 198.f), FRotator(0.f, 90.f, 0.f),
			FString::Printf(TEXT("P%d"), Pump.PumpIndex), 15.f, FColor::White);
	}

	// Convenience Store shell + counter + ice box + propane cage
	CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
		FVector(-140.f, 360.f, 190.f), FVector(8.5f, 5.2f, 3.8f), StoreWall, true);
	CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
		FVector(-140.f, 96.f, 290.f), FVector(8.7f, 0.3f, 0.55f), AccentRed, false);
	// Ice chest outside store
	CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
		FVector(-420.f, 70.f, 65.f), FVector(1.6f, 0.85f, 1.3f), FLinearColor(0.88f, 0.94f, 0.98f), true);
	// Propane exchange safety cage
	CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
		FVector(180.f, 70.f, 72.f), FVector(1.4f, 0.85f, 1.44f), FLinearColor(0.75f, 0.78f, 0.82f), true);
	// Air / Vac station pedestal
	CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
		FVector(-580.f, -20.f, 75.f), FVector(0.55f, 0.55f, 1.5f), AccentTeal, true);

	// Roadside price pylon sign
	CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
		FVector(-660.f, -490.f, 210.f), FVector(1.9f, 0.45f, 4.2f), FLinearColor(0.12f, 0.14f, 0.16f), true);

	// EV DC Fast-Charge stalls (0..4)
	for (int32 i = 0; i < EVChargers.Num(); ++i)
	{
		const FCountyEVChargerRecord& Stall = EVChargers[i];
		const FVector StallPos(420.f + i * 165.f, -120.f, 0.f);
		CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
			StallPos + FVector(0.f, 0.f, 105.f), FVector(0.70f, 0.52f, 2.10f), FLinearColor(0.90f, 0.95f, 0.98f), true);
		CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
			StallPos + FVector(0.f, -28.f, 190.f), FVector(0.74f, 0.12f, 0.28f), EVStateToColor(Stall.State), false);
		CountyGasGarageMeshHelpers::AddProceduralLabel(this, Root, ModuleLabels,
			StallPos + FVector(0.f, -34.f, 224.f), FRotator(0.f, 90.f, 0.f),
			FString::Printf(TEXT("EV%d"), Stall.StallIndex), 15.f, FColor(128, 255, 220));
	}

	// Automated Car Wash tunnel module (when installed)
	if (CarWash.bInstalled)
	{
		const FVector WashPos(540.f, 360.f, 0.f);
		CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
			WashPos + FVector(-180.f, 0.f, 190.f), FVector(0.35f, 5.4f, 3.8f), AccentTeal, true);
		CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
			WashPos + FVector(180.f, 0.f, 190.f), FVector(0.35f, 5.4f, 3.8f), AccentTeal, true);
		CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
			WashPos + FVector(0.f, 0.f, 385.f), FVector(4.0f, 5.6f, 0.35f), CanopyWhite, true);
		CountyGasGarageMeshHelpers::AddProceduralLabel(this, Root, ModuleLabels,
			WashPos + FVector(0.f, -285.f, 355.f), FRotator(0.f, 90.f, 0.f),
			FString::Printf(TEXT("CAR WASH · %s"), *CarWashTierToString(CarWash.MaxUnlockedTier).ToUpper()), 20.f, FColor(168, 245, 255));
	}

	RefreshSignText();
}

FText ACountyGasStationBuilding::GetInteractionPrompt_Implementation(AActor* /*Interactor*/) const
{
	if (!CustomerQueue.IsEmpty())
	{
		return FText::FromString(FString::Printf(TEXT("[E] Serve next customer (%d waiting) at %s"), CustomerQueue.Num(), *StationName));
	}
	for (const FCountyFuelPumpRecord& Pump : Pumps)
	{
		if (Pump.bDriveOffAlert)
		{
			return FText::FromString(FString::Printf(TEXT("[E] File police report for %s drive-off"), *Pump.Label));
		}
		if (Pump.State == ECountyGasPumpState::Dispensing || Pump.State == ECountyGasPumpState::Settling)
		{
			return FText::FromString(FString::Printf(TEXT("[E] Settle %s escrow"), *Pump.Label));
		}
	}
	if (GetOpenSafetyIncidentCount() > 0)
	{
		return FText::FromString(TEXT("[E] Resolve open safety incident"));
	}
	if (GetTankCurrentLiters(ECountyFuelGrade::Regular87) < 2500.0f)
	{
		return FText::FromString(TEXT("[E] Order Regular87 fuel tanker delivery"));
	}
	return FText::FromString(FString::Printf(TEXT("[E] Check %s status (Day %d, %.0f%% rating)"), *StationName, CurrentDay, StationRating * 100.0f));
}

bool ACountyGasStationBuilding::Interact_Implementation(AActor* /*Interactor*/)
{
	EnsureInitialized();

	// Priority 1: Drive-off alerts -> file police report.
	for (FCountyFuelPumpRecord& Pump : Pumps)
	{
		if (Pump.bDriveOffAlert)
		{
			return !FileDriveOffPoliceReport(Pump.PumpIndex).IsEmpty();
		}
	}

	// Priority 2: Settle active pumps.
	for (FCountyFuelPumpRecord& Pump : Pumps)
	{
		if (Pump.State == ECountyGasPumpState::Settling || Pump.State == ECountyGasPumpState::Dispensing)
		{
			int64 Settled = 0;
			int64 Refund = 0;
			return StopAndSettlePump(Pump.PumpIndex, Settled, Refund);
		}
	}

	// Priority 3: Serve next queued customer.
	if (!CustomerQueue.IsEmpty())
	{
		return ServeNextQueuedCustomer();
	}

	// Priority 4: Resolve oldest open safety incident.
	for (const FCountyGasSafetyIncident& Inc : SafetyIncidents)
	{
		if (!Inc.bResolved)
		{
			return ResolveSafetyIncident(Inc.IncidentId, TEXT("Owner"));
		}
	}

	// Priority 5: Restock low Regular87 tank automatically.
	if (GetTankCurrentLiters(ECountyFuelGrade::Regular87) < 2500.0f)
	{
		return !OrderFuelDelivery(ECountyFuelGrade::Regular87, 6000.0f, ECountyFuelDeliveryType::Scheduled).IsEmpty();
	}

	// Priority 6: Advance waiting deliveries slightly.
	if (AdvanceFuelDeliveries(15.0f, false) > 0)
	{
		return true;
	}

	RefreshSignText();
	return true;
}

// ============================================================================
// ACountyAutoGarageBuilding
// ============================================================================

ACountyAutoGarageBuilding::ACountyAutoGarageBuilding()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("AutoGarageRoot"));
	SetRootComponent(Root);

	InteractVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("AutoGarageInteractVolume"));
	InteractVolume->SetupAttachment(Root);
	InteractVolume->SetBoxExtent(FVector(560.f, 440.f, 220.f));
	InteractVolume->SetRelativeLocation(FVector(0.f, 0.f, 180.f));
	InteractVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractVolume->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	SignText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("AutoGarageSignText"));
	SignText->SetupAttachment(Root);
	SignText->SetRelativeLocation(FVector(0.f, -430.f, 510.f));
	SignText->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
	SignText->SetHorizontalAlignment(EHTA_Center);
	SignText->SetWorldSize(36.f);
	SignText->SetTextRenderColor(FColor(255, 206, 102));
	SignText->SetText(FText::FromString(TEXT("MILE MARKER AUTO SERVICE")));

	StatusSignText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("AutoGarageStatusText"));
	StatusSignText->SetupAttachment(Root);
	StatusSignText->SetRelativeLocation(FVector(0.f, -430.f, 462.f));
	StatusSignText->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
	StatusSignText->SetHorizontalAlignment(EHTA_Center);
	StatusSignText->SetWorldSize(18.f);
	StatusSignText->SetTextRenderColor(FColor(236, 240, 246));
	StatusSignText->SetText(FText::FromString(TEXT("[E] Scan / Estimate / Parts / Wrench / Road Test / Invoice")));
}

void ACountyAutoGarageBuilding::BeginPlay()
{
	Super::BeginPlay();
	EnsureInitialized();
	RebuildVisualModules();
}

void ACountyAutoGarageBuilding::EnsureInitialized()
{
	static thread_local bool bInGarageEnsureInit = false;
	if (bInGarageEnsureInit)
	{
		return;
	}
	TGuardValue<bool> InitGuard(bInGarageEnsureInit, true);
	EnsureDefaultBays();
	EnsureDefaultStaff();
	EnsureStarterOrders();
	RecalculateShopRating();
	RefreshSignText();
}

void ACountyAutoGarageBuilding::EnsureDefaultBays()
{
	if (!Bays.IsEmpty())
	{
		return;
	}

	for (int32 i = 1; i <= MinServiceLifts; ++i)
	{
		FCountyGarageBayRecord Bay;
		Bay.BayIndex = i;
		Bay.Label = FString::Printf(TEXT("Lift Bay %d"), i);
		Bay.BayType = ECountyGarageBayType::StandardLift;
		Bay.Status = ECountyGarageBayStatus::Empty;
		Bay.LiftLoadRatingKg = 4000.0f;
		Bay.EquipmentHealth = 100.0f;
		Bay.ToolCalibration = 100.0f;
		Bay.bInstalled = true;
		Bays.Add(Bay);
	}
}

void ACountyAutoGarageBuilding::EnsureDefaultStaff()
{
	if (!Staff.IsEmpty())
	{
		return;
	}

	FCountyGarageStaffMember Nina;
	Nina.StaffId = NextId(TEXT("GRG"));
	Nina.Name = TEXT("Nina Kowalski");
	Nina.Role = ECountyGarageRole::MasterTech;
	Nina.ShiftIndex = 0;
	Nina.HourlyWageCents = DefaultWageForGarageRole(ECountyGarageRole::MasterTech);
	Nina.EfficiencyMultiplier = DefaultEfficiencyForGarageRole(ECountyGarageRole::MasterTech);
	Nina.Skill = 0.92f;
	Nina.CertificationLevel = 5;
	Nina.Morale = 0.90f;
	Nina.bOnDuty = true;
	Nina.bEvCertified = true;
	Staff.Add(Nina);

	FCountyGarageStaffMember Devon;
	Devon.StaffId = NextId(TEXT("GRG"));
	Devon.Name = TEXT("Devon Brooks");
	Devon.Role = ECountyGarageRole::Mechanic;
	Devon.ShiftIndex = 0;
	Devon.HourlyWageCents = DefaultWageForGarageRole(ECountyGarageRole::Mechanic);
	Devon.EfficiencyMultiplier = DefaultEfficiencyForGarageRole(ECountyGarageRole::Mechanic);
	Devon.Skill = 0.72f;
	Devon.CertificationLevel = 2;
	Devon.Morale = 0.85f;
	Devon.bOnDuty = true;
	Devon.bEvCertified = false;
	Staff.Add(Devon);

	FCountyGarageStaffMember Marcus;
	Marcus.StaffId = NextId(TEXT("GRG"));
	Marcus.Name = TEXT("Marcus Reid");
	Marcus.Role = ECountyGarageRole::ServiceAdvisor;
	Marcus.ShiftIndex = 0;
	Marcus.HourlyWageCents = DefaultWageForGarageRole(ECountyGarageRole::ServiceAdvisor);
	Marcus.EfficiencyMultiplier = DefaultEfficiencyForGarageRole(ECountyGarageRole::ServiceAdvisor);
	Marcus.Skill = 0.80f;
	Marcus.CertificationLevel = 3;
	Marcus.Morale = 0.87f;
	Marcus.bOnDuty = true;
	Staff.Add(Marcus);
}

void ACountyAutoGarageBuilding::EnsureStarterOrders()
{
	if (!RepairOrders.IsEmpty())
	{
		return;
	}

	CreateRepairOrder(
		TEXT("VEH-STARTER-01"),
		TEXT("2021 Heartland Ranger XLT"),
		TEXT("Clara Jensen"),
		ECountyRepairJobType::BrakePads,
		180000,
		true,
		ECountyRepairJobType::Rotors,
		TEXT(""),
		false,
		ECountyTowPriority::Standard,
		0.0f);
}

FString ACountyAutoGarageBuilding::NextId(const FString& Prefix)
{
	const int32 Seq = NextSequenceNumber++;
	return FString::Printf(TEXT("%s-%04d"), *Prefix, Seq);
}

FCountyAutoGarageSnapshot ACountyAutoGarageBuilding::GetGarageSnapshot() const
{
	FCountyAutoGarageSnapshot Snap;
	Snap.SchemaVersion = 1;
	Snap.GarageId = GarageId;
	Snap.GarageName = GarageName;
	Snap.CurrentDay = CurrentDay;
	Snap.ActiveRole = ActiveRole;
	Snap.ShopLaborRateCentsPerHour = ShopLaborRateCentsPerHour;
	Snap.TaxRate = TaxRate;
	Snap.ShopSuppliesRate = ShopSuppliesRate;
	Snap.ShopRating = ShopRating;
	Snap.TotalJobsCompleted = TotalJobsCompleted;
	Snap.TotalHiddenFaultsCaught = TotalHiddenFaultsCaught;
	Snap.TotalComebacks = TotalComebacks;
	Snap.NextSequenceNumber = NextSequenceNumber;
	Snap.TotalRepairRevenueCents = TotalRepairRevenueCents;
	Snap.TotalWarrantyRevenueCents = TotalWarrantyRevenueCents;
	Snap.TotalTowRevenueCents = TotalTowRevenueCents;
	Snap.TotalPartsExpenseCents = TotalPartsExpenseCents;
	Snap.TotalWageExpenseCents = TotalWageExpenseCents;
	Snap.TotalMaintenanceExpenseCents = TotalMaintenanceExpenseCents;
	Snap.Lounge = Lounge;
	Snap.Bays = Bays;
	Snap.RepairOrders = RepairOrders;
	Snap.PartOrders = PartOrders;
	Snap.Staff = Staff;
	Snap.TowQueue = TowQueue;
	Snap.WarrantyClaims = WarrantyClaims;
	return Snap;
}

bool ACountyAutoGarageBuilding::ApplyGarageSnapshot(const FCountyAutoGarageSnapshot& Snapshot)
{
	if (Snapshot.SchemaVersion <= 0 || Snapshot.Bays.IsEmpty())
	{
		return false;
	}

	int32 LiftCount = 0;
	for (const FCountyGarageBayRecord& Bay : Snapshot.Bays)
	{
		if (Bay.BayType == ECountyGarageBayType::StandardLift || Bay.BayType == ECountyGarageBayType::HeavyDutyLift)
		{
			++LiftCount;
		}
	}
	if (LiftCount < MinServiceLifts || LiftCount > MaxServiceLifts)
	{
		return false;
	}

	GarageId = Snapshot.GarageId;
	GarageName = Snapshot.GarageName;
	CurrentDay = FMath::Max(1, Snapshot.CurrentDay);
	ActiveRole = Snapshot.ActiveRole;
	ShopLaborRateCentsPerHour = FMath::Clamp(Snapshot.ShopLaborRateCentsPerHour, MinLaborRateCents, MaxLaborRateCents);
	TaxRate = FMath::Clamp(Snapshot.TaxRate, 0.0f, 0.25f);
	ShopSuppliesRate = FMath::Clamp(Snapshot.ShopSuppliesRate, 0.0f, 0.20f);
	ShopRating = FMath::Clamp(Snapshot.ShopRating, 0.0f, 1.0f);
	TotalJobsCompleted = FMath::Max(0, Snapshot.TotalJobsCompleted);
	TotalHiddenFaultsCaught = FMath::Max(0, Snapshot.TotalHiddenFaultsCaught);
	TotalComebacks = FMath::Max(0, Snapshot.TotalComebacks);
	NextSequenceNumber = FMath::Max(1, Snapshot.NextSequenceNumber);
	TotalRepairRevenueCents = Snapshot.TotalRepairRevenueCents;
	TotalWarrantyRevenueCents = Snapshot.TotalWarrantyRevenueCents;
	TotalTowRevenueCents = Snapshot.TotalTowRevenueCents;
	TotalPartsExpenseCents = Snapshot.TotalPartsExpenseCents;
	TotalWageExpenseCents = Snapshot.TotalWageExpenseCents;
	TotalMaintenanceExpenseCents = Snapshot.TotalMaintenanceExpenseCents;
	Lounge = Snapshot.Lounge;
	Bays = Snapshot.Bays;
	RepairOrders = Snapshot.RepairOrders;
	PartOrders = Snapshot.PartOrders;
	Staff = Snapshot.Staff;
	TowQueue = Snapshot.TowQueue;
	WarrantyClaims = Snapshot.WarrantyClaims;

	if (GetWorld())
	{
		RebuildVisualModules();
	}
	else
	{
		RefreshSignText();
	}
	return true;
}

// ============================================================================
// Modular Expansion
// ============================================================================

int32 ACountyAutoGarageBuilding::GetServiceLiftCount() const
{
	int32 Count = 0;
	for (const FCountyGarageBayRecord& Bay : Bays)
	{
		if (Bay.bInstalled && (Bay.BayType == ECountyGarageBayType::StandardLift || Bay.BayType == ECountyGarageBayType::HeavyDutyLift))
		{
			++Count;
		}
	}
	return Count;
}

int32 ACountyAutoGarageBuilding::GetTotalInstalledBayCount() const
{
	int32 Count = 0;
	for (const FCountyGarageBayRecord& Bay : Bays)
	{
		if (Bay.bInstalled)
		{
			++Count;
		}
	}
	return Count;
}

bool ACountyAutoGarageBuilding::HasSpecialtyBay(const ECountyGarageBayType BayType) const
{
	for (const FCountyGarageBayRecord& Bay : Bays)
	{
		if (Bay.bInstalled && Bay.BayType == BayType)
		{
			return true;
		}
	}
	return false;
}

bool ACountyAutoGarageBuilding::ExpandAddServiceBay(const bool bHeavyDuty)
{
	EnsureInitialized();
	if (GetServiceLiftCount() >= MaxServiceLifts)
	{
		return false;
	}

	const int64 Cost = bHeavyDuty ? HeavyDutyBayExpandCostCents : ServiceBayExpandCostCents;
	if (!TryDebit(Cost, FString::Printf(TEXT("Expand Garage %s Bay"), bHeavyDuty ? TEXT("Heavy-Duty Lift") : TEXT("Standard Lift"))))
	{
		return false;
	}

	FCountyGarageBayRecord Bay;
	Bay.BayIndex = Bays.Num() + 1;
	Bay.BayType = bHeavyDuty ? ECountyGarageBayType::HeavyDutyLift : ECountyGarageBayType::StandardLift;
	Bay.Label = FString::Printf(TEXT("%s %d"), bHeavyDuty ? TEXT("HD Lift Bay") : TEXT("Lift Bay"), GetServiceLiftCount() + 1);
	Bay.Status = ECountyGarageBayStatus::Empty;
	Bay.LiftLoadRatingKg = bHeavyDuty ? 8200.0f : 4000.0f;
	Bay.EquipmentHealth = 100.0f;
	Bay.ToolCalibration = 100.0f;
	Bay.bInstalled = true;
	Bays.Add(Bay);

	TotalMaintenanceExpenseCents += Cost;
	RecalculateShopRating();
	if (GetWorld())
	{
		RebuildVisualModules();
	}
	else
	{
		RefreshSignText();
	}
	return true;
}

bool ACountyAutoGarageBuilding::TryInstallSpecialtyBay(
	const ECountyGarageBayType BayType,
	const FString& Label,
	const int64 CostCents,
	const float LoadKg)
{
	EnsureInitialized();
	if (HasSpecialtyBay(BayType))
	{
		return false;
	}
	if (!TryDebit(CostCents, FString::Printf(TEXT("Install Garage %s"), *Label)))
	{
		return false;
	}

	FCountyGarageBayRecord Bay;
	Bay.BayIndex = Bays.Num() + 1;
	Bay.BayType = BayType;
	Bay.Label = Label;
	Bay.Status = ECountyGarageBayStatus::Empty;
	Bay.LiftLoadRatingKg = LoadKg;
	Bay.EquipmentHealth = 100.0f;
	Bay.ToolCalibration = 100.0f;
	Bay.BoothFilterHealth = 100.0f;
	Bay.bInstalled = true;
	Bays.Add(Bay);

	TotalMaintenanceExpenseCents += CostCents;
	RecalculateShopRating();
	if (GetWorld())
	{
		RebuildVisualModules();
	}
	else
	{
		RefreshSignText();
	}
	return true;
}

bool ACountyAutoGarageBuilding::InstallDiagnosticBay()
{
	return TryInstallSpecialtyBay(ECountyGarageBayType::DiagnosticBay, TEXT("OBD Diagnostic Bay"), DiagnosticBayInstallCostCents, 3500.0f);
}

bool ACountyAutoGarageBuilding::InstallPaintBooth()
{
	return TryInstallSpecialtyBay(ECountyGarageBayType::PaintBooth, TEXT("Downdraft Paint Booth"), PaintBoothInstallCostCents, 3500.0f);
}

bool ACountyAutoGarageBuilding::InstallAlignmentRack()
{
	return TryInstallSpecialtyBay(ECountyGarageBayType::AlignmentRack, TEXT("Laser Alignment Rack"), AlignmentRackInstallCostCents, 4800.0f);
}

bool ACountyAutoGarageBuilding::InstallTireBalancer()
{
	return TryInstallSpecialtyBay(ECountyGarageBayType::TireBalancer, TEXT("Tire & Balancer Station"), TireBalancerInstallCostCents, 1500.0f);
}

bool ACountyAutoGarageBuilding::UpgradeWaitingLounge()
{
	EnsureInitialized();
	if (Lounge.TierLevel >= MaxLoungeTier)
	{
		return false;
	}

	const int64 Cost = (Lounge.TierLevel == 1) ? LoungeUpgradeTier2CostCents : LoungeUpgradeTier3CostCents;
	if (!TryDebit(Cost, FString::Printf(TEXT("Upgrade Waiting Lounge to Tier %d"), Lounge.TierLevel + 1)))
	{
		return false;
	}

	Lounge.TierLevel += 1;
	if (Lounge.TierLevel == 2)
	{
		Lounge.SeatCapacity = 10;
		Lounge.bHasWifiAndTv = true;
		Lounge.ComfortScore = 0.82f;
	}
	else
	{
		Lounge.SeatCapacity = 16;
		Lounge.bHasQuietWorkPods = true;
		Lounge.ComfortScore = 0.96f;
	}

	TotalMaintenanceExpenseCents += Cost;
	RecalculateShopRating();
	return true;
}

// ============================================================================
// Repair Job Catalog (All 20 Job Types)
// ============================================================================

FCountyRepairJobSpec ACountyAutoGarageBuilding::GetRepairJobSpec(const ECountyRepairJobType JobType)
{
	FCountyRepairJobSpec Spec;
	Spec.JobType = JobType;

	switch (JobType)
	{
	case ECountyRepairJobType::OilChange:
		Spec.DisplayName = TEXT("Oil Change");
		Spec.BaseLaborHours = 0.6f;
		Spec.BasePartsCostCents = 4200;
		Spec.RequiredBayType = ECountyGarageBayType::StandardLift;
		Spec.DiagnosticDifficulty = 1;
		Spec.bWarrantyEligible = false;
		Spec.bSafetyCritical = false;
		Spec.TypicalHiddenFault = ECountyRepairJobType::AirFilter;
		Spec.Description = TEXT("Drain old oil, replace spin-on filter, refill synthetic blend, inspect pan gasket.");
		break;
	case ECountyRepairJobType::AirFilter:
		Spec.DisplayName = TEXT("Air Filter");
		Spec.BaseLaborHours = 0.35f;
		Spec.BasePartsCostCents = 2400;
		Spec.RequiredBayType = ECountyGarageBayType::StandardLift;
		Spec.DiagnosticDifficulty = 1;
		Spec.bWarrantyEligible = false;
		Spec.bSafetyCritical = false;
		Spec.TypicalHiddenFault = ECountyRepairJobType::SparkPlugs;
		Spec.Description = TEXT("Replace clogged intake air filter element and clean mass-airflow housing.");
		break;
	case ECountyRepairJobType::BrakePads:
		Spec.DisplayName = TEXT("Brake Pads");
		Spec.BaseLaborHours = 1.4f;
		Spec.BasePartsCostCents = 11500;
		Spec.RequiredBayType = ECountyGarageBayType::StandardLift;
		Spec.DiagnosticDifficulty = 2;
		Spec.bWarrantyEligible = true;
		Spec.bSafetyCritical = true;
		Spec.TypicalHiddenFault = ECountyRepairJobType::Rotors;
		Spec.Description = TEXT("Install ceramic front/rear brake pads, lubricate slide pins, measure rotor lip.");
		break;
	case ECountyRepairJobType::Rotors:
		Spec.DisplayName = TEXT("Rotors");
		Spec.BaseLaborHours = 1.8f;
		Spec.BasePartsCostCents = 21000;
		Spec.RequiredBayType = ECountyGarageBayType::StandardLift;
		Spec.DiagnosticDifficulty = 2;
		Spec.bWarrantyEligible = true;
		Spec.bSafetyCritical = true;
		Spec.TypicalHiddenFault = ECountyRepairJobType::SuspensionStruts;
		Spec.Description = TEXT("Replace warped vented brake rotors and bed in mating pad surfaces.");
		break;
	case ECountyRepairJobType::TireSet:
		Spec.DisplayName = TEXT("Tire Set");
		Spec.BaseLaborHours = 1.5f;
		Spec.BasePartsCostCents = 54000;
		Spec.RequiredBayType = ECountyGarageBayType::TireBalancer;
		Spec.DiagnosticDifficulty = 1;
		Spec.bWarrantyEligible = false;
		Spec.bSafetyCritical = true;
		Spec.TypicalHiddenFault = ECountyRepairJobType::Alignment;
		Spec.Description = TEXT("Mount and road-force balance four all-season tires with fresh valve stems.");
		break;
	case ECountyRepairJobType::Alignment:
		Spec.DisplayName = TEXT("Alignment");
		Spec.BaseLaborHours = 1.1f;
		Spec.BasePartsCostCents = 1500;
		Spec.RequiredBayType = ECountyGarageBayType::AlignmentRack;
		Spec.DiagnosticDifficulty = 2;
		Spec.bWarrantyEligible = false;
		Spec.bSafetyCritical = true;
		Spec.TypicalHiddenFault = ECountyRepairJobType::SuspensionStruts;
		Spec.Description = TEXT("Four-wheel laser alignment correcting camber, caster, and toe angles.");
		break;
	case ECountyRepairJobType::Battery:
		Spec.DisplayName = TEXT("Battery");
		Spec.BaseLaborHours = 0.5f;
		Spec.BasePartsCostCents = 17500;
		Spec.RequiredBayType = ECountyGarageBayType::DiagnosticBay;
		Spec.DiagnosticDifficulty = 1;
		Spec.bWarrantyEligible = true;
		Spec.bSafetyCritical = false;
		Spec.TypicalHiddenFault = ECountyRepairJobType::Alternator;
		Spec.Description = TEXT("Load-test starting battery, clean terminals, install AGM replacement.");
		break;
	case ECountyRepairJobType::Alternator:
		Spec.DisplayName = TEXT("Alternator");
		Spec.BaseLaborHours = 2.4f;
		Spec.BasePartsCostCents = 34000;
		Spec.RequiredBayType = ECountyGarageBayType::DiagnosticBay;
		Spec.DiagnosticDifficulty = 3;
		Spec.bWarrantyEligible = true;
		Spec.bSafetyCritical = true;
		Spec.TypicalHiddenFault = ECountyRepairJobType::Battery;
		Spec.Description = TEXT("Replace failed charging alternator and verify regulated 14.2V ripple output.");
		break;
	case ECountyRepairJobType::Radiator:
		Spec.DisplayName = TEXT("Radiator");
		Spec.BaseLaborHours = 3.0f;
		Spec.BasePartsCostCents = 36500;
		Spec.RequiredBayType = ECountyGarageBayType::StandardLift;
		Spec.DiagnosticDifficulty = 3;
		Spec.bWarrantyEligible = true;
		Spec.bSafetyCritical = true;
		Spec.TypicalHiddenFault = ECountyRepairJobType::CoolantFlush;
		Spec.Description = TEXT("Swap leaking aluminum-core radiator, pressure-test hoses, bleed air pockets.");
		break;
	case ECountyRepairJobType::CoolantFlush:
		Spec.DisplayName = TEXT("Coolant Flush");
		Spec.BaseLaborHours = 0.9f;
		Spec.BasePartsCostCents = 5800;
		Spec.RequiredBayType = ECountyGarageBayType::StandardLift;
		Spec.DiagnosticDifficulty = 1;
		Spec.bWarrantyEligible = false;
		Spec.bSafetyCritical = false;
		Spec.TypicalHiddenFault = ECountyRepairJobType::Radiator;
		Spec.Description = TEXT("Power-flush cooling jackets and refill with OEM-spec extended-life coolant.");
		break;
	case ECountyRepairJobType::SparkPlugs:
		Spec.DisplayName = TEXT("Spark Plugs");
		Spec.BaseLaborHours = 1.6f;
		Spec.BasePartsCostCents = 8800;
		Spec.RequiredBayType = ECountyGarageBayType::DiagnosticBay;
		Spec.DiagnosticDifficulty = 2;
		Spec.bWarrantyEligible = true;
		Spec.bSafetyCritical = false;
		Spec.TypicalHiddenFault = ECountyRepairJobType::AirFilter;
		Spec.Description = TEXT("Replace iridium spark plugs, torque to spec, inspect ignition coil boots.");
		break;
	case ECountyRepairJobType::TimingBelt:
		Spec.DisplayName = TEXT("Timing Belt");
		Spec.BaseLaborHours = 5.2f;
		Spec.BasePartsCostCents = 42000;
		Spec.RequiredBayType = ECountyGarageBayType::StandardLift;
		Spec.DiagnosticDifficulty = 4;
		Spec.bWarrantyEligible = true;
		Spec.bSafetyCritical = true;
		Spec.TypicalHiddenFault = ECountyRepairJobType::CoolantFlush;
		Spec.Description = TEXT("Replace timing belt, hydraulic tensioner, idlers, and front water pump.");
		break;
	case ECountyRepairJobType::TransmissionService:
		Spec.DisplayName = TEXT("Transmission Service");
		Spec.BaseLaborHours = 2.8f;
		Spec.BasePartsCostCents = 29500;
		Spec.RequiredBayType = ECountyGarageBayType::HeavyDutyLift;
		Spec.DiagnosticDifficulty = 4;
		Spec.bWarrantyEligible = true;
		Spec.bSafetyCritical = true;
		Spec.TypicalHiddenFault = ECountyRepairJobType::Exhaust;
		Spec.Description = TEXT("Drain fluid, replace internal pan filter and gasket, perform TCM relearn.");
		break;
	case ECountyRepairJobType::SuspensionStruts:
		Spec.DisplayName = TEXT("Suspension Struts");
		Spec.BaseLaborHours = 3.4f;
		Spec.BasePartsCostCents = 48000;
		Spec.RequiredBayType = ECountyGarageBayType::StandardLift;
		Spec.DiagnosticDifficulty = 3;
		Spec.bWarrantyEligible = true;
		Spec.bSafetyCritical = true;
		Spec.TypicalHiddenFault = ECountyRepairJobType::Alignment;
		Spec.Description = TEXT("Replace worn quick-strut assemblies, sway-bar links, and bump stops.");
		break;
	case ECountyRepairJobType::Exhaust:
		Spec.DisplayName = TEXT("Exhaust");
		Spec.BaseLaborHours = 2.1f;
		Spec.BasePartsCostCents = 31000;
		Spec.RequiredBayType = ECountyGarageBayType::StandardLift;
		Spec.DiagnosticDifficulty = 2;
		Spec.bWarrantyEligible = false;
		Spec.bSafetyCritical = true;
		Spec.TypicalHiddenFault = ECountyRepairJobType::SparkPlugs;
		Spec.Description = TEXT("Replace rusted mid-pipe/muffler section, gaskets, and verify O2 sensor readings.");
		break;
	case ECountyRepairJobType::Windshield:
		Spec.DisplayName = TEXT("Windshield");
		Spec.BaseLaborHours = 1.6f;
		Spec.BasePartsCostCents = 38500;
		Spec.RequiredBayType = ECountyGarageBayType::DetailingBay;
		Spec.DiagnosticDifficulty = 2;
		Spec.bWarrantyEligible = false;
		Spec.bSafetyCritical = true;
		Spec.TypicalHiddenFault = ECountyRepairJobType::BodyPanel;
		Spec.Description = TEXT("Cut out cracked laminated glass, prime pinch weld, cure acoustic urethane.");
		break;
	case ECountyRepairJobType::BodyPanel:
		Spec.DisplayName = TEXT("Body Panel");
		Spec.BaseLaborHours = 3.8f;
		Spec.BasePartsCostCents = 56000;
		Spec.RequiredBayType = ECountyGarageBayType::StandardLift;
		Spec.DiagnosticDifficulty = 3;
		Spec.bWarrantyEligible = false;
		Spec.bSafetyCritical = false;
		Spec.TypicalHiddenFault = ECountyRepairJobType::PaintRespray;
		Spec.Description = TEXT("Straighten frame tabs, replace dented fender or door shell, verify panel gaps.");
		break;
	case ECountyRepairJobType::PaintRespray:
		Spec.DisplayName = TEXT("Paint Respray");
		Spec.BaseLaborHours = 6.0f;
		Spec.BasePartsCostCents = 62000;
		Spec.RequiredBayType = ECountyGarageBayType::PaintBooth;
		Spec.DiagnosticDifficulty = 3;
		Spec.bWarrantyEligible = false;
		Spec.bSafetyCritical = false;
		Spec.TypicalHiddenFault = ECountyRepairJobType::Detailing;
		Spec.Description = TEXT("Color-match base coat, bake multi-stage clear coat inside downdraft booth.");
		break;
	case ECountyRepairJobType::EngineRebuild:
		Spec.DisplayName = TEXT("Engine Rebuild");
		Spec.BaseLaborHours = 16.5f;
		Spec.BasePartsCostCents = 245000;
		Spec.RequiredBayType = ECountyGarageBayType::HeavyDutyLift;
		Spec.DiagnosticDifficulty = 5;
		Spec.bWarrantyEligible = true;
		Spec.bSafetyCritical = true;
		Spec.TypicalHiddenFault = ECountyRepairJobType::TimingBelt;
		Spec.Description = TEXT("Full top-and-bottom end teardown, hone cylinders, rings, bearings, gaskets.");
		break;
	case ECountyRepairJobType::Detailing:
	default:
		Spec.JobType = ECountyRepairJobType::Detailing;
		Spec.DisplayName = TEXT("Detailing");
		Spec.BaseLaborHours = 2.5f;
		Spec.BasePartsCostCents = 6500;
		Spec.RequiredBayType = ECountyGarageBayType::DetailingBay;
		Spec.DiagnosticDifficulty = 1;
		Spec.bWarrantyEligible = false;
		Spec.bSafetyCritical = false;
		Spec.TypicalHiddenFault = ECountyRepairJobType::Windshield;
		Spec.Description = TEXT("Interior steam extraction, clay-bar decontamination, machine polish and sealant.");
		break;
	}

	return Spec;
}

TArray<FCountyRepairJobSpec> ACountyAutoGarageBuilding::GetAllRepairJobSpecs()
{
	TArray<FCountyRepairJobSpec> Out;
	Out.Reserve(20);
	for (int32 i = 0; i <= static_cast<int32>(ECountyRepairJobType::Detailing); ++i)
	{
		Out.Add(GetRepairJobSpec(static_cast<ECountyRepairJobType>(i)));
	}
	return Out;
}

bool ACountyAutoGarageBuilding::ParseRepairJobType(const FString& JobName, ECountyRepairJobType& OutJobType)
{
	const FString Norm = JobName.TrimStartAndEnd();
	for (int32 i = 0; i <= static_cast<int32>(ECountyRepairJobType::Detailing); ++i)
	{
		const ECountyRepairJobType Candidate = static_cast<ECountyRepairJobType>(i);
		const FCountyRepairJobSpec Spec = GetRepairJobSpec(Candidate);
		if (Norm.Equals(Spec.DisplayName, ESearchCase::IgnoreCase)
			|| Norm.Equals(Spec.DisplayName.Replace(TEXT(" "), TEXT("")), ESearchCase::IgnoreCase))
		{
			OutJobType = Candidate;
			return true;
		}
	}
	return false;
}

FString ACountyAutoGarageBuilding::GarageRoleToString(const ECountyGarageRole Role)
{
	switch (Role)
	{
	case ECountyGarageRole::ServiceAdvisor: return TEXT("ServiceAdvisor");
	case ECountyGarageRole::Mechanic: return TEXT("Mechanic");
	case ECountyGarageRole::MasterTech: return TEXT("MasterTech");
	case ECountyGarageRole::Painter: return TEXT("Painter");
	case ECountyGarageRole::Detailer: return TEXT("Detailer");
	case ECountyGarageRole::Owner:
	default: return TEXT("Owner");
	}
}

FString ACountyAutoGarageBuilding::OrderStageToString(const ECountyRepairOrderStage Stage)
{
	switch (Stage)
	{
	case ECountyRepairOrderStage::DiagnosticScan: return TEXT("DiagnosticScan");
	case ECountyRepairOrderStage::EstimateReady: return TEXT("EstimateReady");
	case ECountyRepairOrderStage::CustomerApproved: return TEXT("CustomerApproved");
	case ECountyRepairOrderStage::WaitingParts: return TEXT("WaitingParts");
	case ECountyRepairOrderStage::Wrenching: return TEXT("Wrenching");
	case ECountyRepairOrderStage::QualityRoadTest: return TEXT("QualityRoadTest");
	case ECountyRepairOrderStage::WarrantyFiling: return TEXT("WarrantyFiling");
	case ECountyRepairOrderStage::Invoiced: return TEXT("Invoiced");
	case ECountyRepairOrderStage::PickedUp: return TEXT("PickedUp");
	case ECountyRepairOrderStage::Declined: return TEXT("Declined");
	case ECountyRepairOrderStage::Cancelled: return TEXT("Cancelled");
	case ECountyRepairOrderStage::CheckedIn:
	default: return TEXT("CheckedIn");
	}
}

FString ACountyAutoGarageBuilding::BayTypeToString(const ECountyGarageBayType BayType)
{
	switch (BayType)
	{
	case ECountyGarageBayType::HeavyDutyLift: return TEXT("HeavyDutyLift");
	case ECountyGarageBayType::DiagnosticBay: return TEXT("DiagnosticBay");
	case ECountyGarageBayType::PaintBooth: return TEXT("PaintBooth");
	case ECountyGarageBayType::AlignmentRack: return TEXT("AlignmentRack");
	case ECountyGarageBayType::TireBalancer: return TEXT("TireBalancer");
	case ECountyGarageBayType::DetailingBay: return TEXT("DetailingBay");
	case ECountyGarageBayType::StandardLift:
	default: return TEXT("StandardLift");
	}
}

// ============================================================================
// End-to-End Repair Order Pipeline
// ============================================================================

FString ACountyAutoGarageBuilding::CreateRepairOrder(
	const FString& VehicleId,
	const FString& VehicleLabel,
	const FString& CustomerName,
	const ECountyRepairJobType PrimaryJob,
	const int64 CustomerMaxBudgetCents,
	const bool bHasHiddenFault,
	const ECountyRepairJobType HiddenFaultJob,
	const FString& DealershipTicketId,
	const bool bTowIn,
	const ECountyTowPriority TowPriority,
	const float TowDistanceKm)
{
	EnsureInitialized();
	const FCountyRepairJobSpec Spec = GetRepairJobSpec(PrimaryJob);

	FCountyRepairOrderRecord Order;
	Order.OrderId = NextId(TEXT("RO"));
	Order.Stage = ECountyRepairOrderStage::CheckedIn;
	Order.VehicleId = VehicleId.IsEmpty() ? NextId(TEXT("VEH")) : VehicleId;
	Order.VehicleLabel = VehicleLabel.IsEmpty() ? TEXT("County Sedan") : VehicleLabel;
	Order.CustomerName = CustomerName.IsEmpty() ? TEXT("Walk-In Driver") : CustomerName;
	Order.PrimaryJob = PrimaryJob;
	Order.bHiddenFaultPresent = bHasHiddenFault;
	Order.HiddenFaultJob = HiddenFaultJob;
	Order.RequiredLaborHours = Spec.BaseLaborHours;
	Order.PartsCostCents = Spec.BasePartsCostCents;
	Order.LaborCostCents = FMath::RoundToInt64(static_cast<double>(Spec.BaseLaborHours) * static_cast<double>(ShopLaborRateCentsPerHour));
	Order.CustomerMaxBudgetCents = FMath::Max<int64>(10000, CustomerMaxBudgetCents);
	Order.DealershipTicketId = DealershipTicketId;
	Order.WarrantyStatus = (Spec.bWarrantyEligible || !DealershipTicketId.IsEmpty())
		? ECountyWarrantyStatus::Eligible
		: ECountyWarrantyStatus::None;
	Order.bTowIn = bTowIn;
	Order.TowPriority = TowPriority;
	Order.TowDistanceKm = bTowIn ? FMath::Max(0.5f, TowDistanceKm) : 0.0f;
	Order.TowFeeCents = bTowIn ? CalculateTowFeeCents(TowPriority, Order.TowDistanceKm) : 0;
	Order.CreatedDay = CurrentDay;
	Order.CustomerPatience = 0.92f;
	Order.CustomerSatisfaction = 0.85f;
	Order.Notes = Spec.Description;

	Order.ShopSuppliesFeeCents = FMath::RoundToInt64(static_cast<double>(Order.LaborCostCents) * static_cast<double>(ShopSuppliesRate));
	const int64 PreTax = Order.LaborCostCents + Order.PartsCostCents + Order.ShopSuppliesFeeCents + Order.TowFeeCents;
	Order.TaxCents = FMath::RoundToInt64(static_cast<double>(PreTax) * static_cast<double>(TaxRate));
	Order.EstimateTotalCents = PreTax + Order.TaxCents;

	RepairOrders.Add(Order);
	RefreshSignText();
	return Order.OrderId;
}

bool ACountyAutoGarageBuilding::RunObdDiagnosticScan(const FString& OrderId, const bool bForceDiscoverHidden)
{
	EnsureInitialized();
	FCountyRepairOrderRecord* Order = FindOrderMutable(OrderId);
	if (!Order)
	{
		return false;
	}
	if (Order->Stage != ECountyRepairOrderStage::CheckedIn && Order->Stage != ECountyRepairOrderStage::DiagnosticScan)
	{
		return false;
	}

	float CharmMult = 1.0f;
	float IntelMult = 1.0f;
	float DexMult = 1.0f;
	GetPlayerStatMultipliers(CharmMult, IntelMult, DexMult);

	const FCountyRepairJobSpec PrimarySpec = GetRepairJobSpec(Order->PrimaryJob);
	Order->bDiagnosticScanned = true;
	Order->ObdTroubleCode = TroubleCodeForJob(Order->PrimaryJob);

	// Discovery check benefits from Diagnostic Bay, MasterTech on duty, and player Intelligence.
	float DiscoveryScore = 0.52f + (IntelMult - 1.0f) * 0.8f;
	if (HasSpecialtyBay(ECountyGarageBayType::DiagnosticBay))
	{
		DiscoveryScore += 0.28f;
	}
	for (const FCountyGarageStaffMember& Member : Staff)
	{
		if (Member.bOnDuty && Member.Role == ECountyGarageRole::MasterTech)
		{
			DiscoveryScore += 0.20f;
			break;
		}
	}
	DiscoveryScore -= PrimarySpec.DiagnosticDifficulty * 0.06f;

	if (Order->bHiddenFaultPresent && !Order->bHiddenFaultDiscovered && (bForceDiscoverHidden || DiscoveryScore >= 0.48f))
	{
		const FCountyRepairJobSpec HiddenSpec = GetRepairJobSpec(Order->HiddenFaultJob);
		Order->bHiddenFaultDiscovered = true;
		Order->AdditionalJobs.AddUnique(Order->HiddenFaultJob);
		Order->HiddenFaultDescription = FString::Printf(TEXT("OBD scan revealed secondary fault: %s (%s)."), *HiddenSpec.DisplayName, *TroubleCodeForJob(Order->HiddenFaultJob));
		Order->RequiredLaborHours += HiddenSpec.BaseLaborHours;
		Order->PartsCostCents += HiddenSpec.BasePartsCostCents;
		TotalHiddenFaultsCaught += 1;
	}

	Order->LaborCostCents = FMath::RoundToInt64(static_cast<double>(Order->RequiredLaborHours) * static_cast<double>(ShopLaborRateCentsPerHour));
	Order->ShopSuppliesFeeCents = FMath::RoundToInt64(static_cast<double>(Order->LaborCostCents) * static_cast<double>(ShopSuppliesRate));
	const int64 PreTax = Order->LaborCostCents + Order->PartsCostCents + Order->ShopSuppliesFeeCents + Order->TowFeeCents;
	Order->TaxCents = FMath::RoundToInt64(static_cast<double>(PreTax) * static_cast<double>(TaxRate));
	Order->EstimateTotalCents = PreTax + Order->TaxCents;
	Order->Stage = ECountyRepairOrderStage::EstimateReady;

	RefreshSignText();
	return true;
}

FCountyGarageEstimateBreakdown ACountyAutoGarageBuilding::BuildRepairEstimate(
	const FString& OrderId,
	const float CharmRhetoricBonus,
	const int64 OptionalManualDiscountCents) const
{
	FCountyGarageEstimateBreakdown B;
	B.RepairOrderId = OrderId;
	B.LaborRateCentsPerHour = ShopLaborRateCentsPerHour;

	const FCountyRepairOrderRecord* Order = FindOrder(OrderId);
	if (!Order)
	{
		return B;
	}

	B.LaborHours = Order->RequiredLaborHours;
	B.LaborCostCents = FMath::RoundToInt64(static_cast<double>(Order->RequiredLaborHours) * static_cast<double>(ShopLaborRateCentsPerHour));
	B.PartsCostCents = Order->PartsCostCents;
	B.ShopSuppliesFeeCents = FMath::RoundToInt64(static_cast<double>(B.LaborCostCents) * static_cast<double>(ShopSuppliesRate));
	B.TowFeeCents = Order->TowFeeCents;
	B.SubtotalCents = B.LaborCostCents + B.PartsCostCents + B.ShopSuppliesFeeCents + B.TowFeeCents;

	const float EffectiveCharm = GetEffectiveCharmBonus(CharmRhetoricBonus);
	B.NegotiationDiscountCents = FMath::Clamp<int64>(OptionalManualDiscountCents, 0, B.SubtotalCents / 3);
	const int64 Taxable = FMath::Max<int64>(0, B.SubtotalCents - B.NegotiationDiscountCents);
	B.TaxCents = FMath::RoundToInt64(static_cast<double>(Taxable) * static_cast<double>(TaxRate));
	B.GrandTotalCents = Taxable + B.TaxCents;

	// Approval probability scales cleanly with budget headroom, lounge comfort, shop rating, and Charm/Rhetoric!
	const float BudgetRatio = static_cast<float>(Order->CustomerMaxBudgetCents) / static_cast<float>(FMath::Max<int64>(1, B.GrandTotalCents));
	float Prob = 0.50f + (BudgetRatio - 0.85f) * 0.60f;
	Prob += EffectiveCharm * 0.25f;
	Prob += (Lounge.ComfortScore - 0.60f) * 0.20f;
	Prob += (ShopRating - 0.70f) * 0.25f;
	if (OptionalManualDiscountCents > 0)
	{
		Prob += FMath::Min(0.20f, static_cast<float>(OptionalManualDiscountCents) / static_cast<float>(FMath::Max<int64>(1, B.SubtotalCents)));
	}
	if (Order->bHiddenFaultDiscovered && Order->bDiagnosticScanned)
	{
		// Transparent OBD proof boosts customer trust!
		Prob += 0.08f;
	}
	B.ApprovalProbability = FMath::Clamp(Prob, 0.05f, 0.99f);
	return B;
}

bool ACountyAutoGarageBuilding::PresentEstimateForApproval(
	const FString& OrderId,
	const float CharmRhetoricBonus,
	const int64 OptionalManualDiscountCents,
	const bool bForceApprove)
{
	EnsureInitialized();
	FCountyRepairOrderRecord* Order = FindOrderMutable(OrderId);
	if (!Order)
	{
		return false;
	}
	if (Order->Stage != ECountyRepairOrderStage::EstimateReady && Order->Stage != ECountyRepairOrderStage::CheckedIn)
	{
		return false;
	}

	const FCountyGarageEstimateBreakdown Estimate = BuildRepairEstimate(OrderId, CharmRhetoricBonus, OptionalManualDiscountCents);
	UpdateOrderTotalsFromBreakdown(*Order, Estimate);
	Order->bCharmModifierApplied = (GetEffectiveCharmBonus(CharmRhetoricBonus) > 0.0f);

	// High Charm/Rhetoric unlocks up to +18% budget stretch tolerance when pitching fair work.
	const float StretchMult = 1.0f + FMath::Clamp(GetEffectiveCharmBonus(CharmRhetoricBonus) * 0.35f, 0.0f, 0.22f);
	const int64 EffectiveMaxBudget = FMath::RoundToInt64(static_cast<double>(Order->CustomerMaxBudgetCents) * static_cast<double>(StretchMult));

	const bool bApproved = bForceApprove || (Estimate.GrandTotalCents <= EffectiveMaxBudget && Estimate.ApprovalProbability >= 0.45f);
	if (bApproved)
	{
		Order->Stage = ECountyRepairOrderStage::CustomerApproved;
		Order->CustomerSatisfaction = FMath::Clamp(Order->CustomerSatisfaction + (Estimate.NegotiationDiscountCents > 0 ? 0.06f : 0.02f), 0.0f, 1.0f);
		RefreshSignText();
		return true;
	}

	Order->Stage = ECountyRepairOrderStage::Declined;
	Order->CustomerSatisfaction = FMath::Clamp(Order->CustomerSatisfaction - 0.12f, 0.0f, 1.0f);
	RecalculateShopRating();
	RefreshSignText();
	return false;
}

bool ACountyAutoGarageBuilding::ReserveOrOrderParts(
	const FString& OrderId,
	const bool bForceBackorder,
	const float BackorderEtaHours,
	const bool bOemParts)
{
	EnsureInitialized();
	FCountyRepairOrderRecord* Order = FindOrderMutable(OrderId);
	if (!Order)
	{
		return false;
	}
	if (Order->Stage != ECountyRepairOrderStage::CustomerApproved && Order->Stage != ECountyRepairOrderStage::WaitingParts)
	{
		return false;
	}

	auto CreatePartOrder = [this, Order, bForceBackorder, BackorderEtaHours, bOemParts](const ECountyRepairJobType JobType)
	{
		const FCountyRepairJobSpec Spec = GetRepairJobSpec(JobType);
		const int64 AdjustedCost = bOemParts ? Spec.BasePartsCostCents : FMath::RoundToInt64(Spec.BasePartsCostCents * 0.78);
		if (AdjustedCost > 0)
		{
			if (!TryDebit(AdjustedCost, FString::Printf(TEXT("Garage Parts Order (%s for %s)"), *Spec.DisplayName, *Order->OrderId)))
			{
				return false;
			}
			TotalPartsExpenseCents += AdjustedCost;
		}

		FCountyRepairPartOrder PO;
		PO.PartOrderId = NextId(TEXT("PRT"));
		PO.RepairOrderId = Order->OrderId;
		PO.JobType = JobType;
		PO.PartName = FString::Printf(TEXT("%s Kit (%s)"), *Spec.DisplayName, bOemParts ? TEXT("OEM") : TEXT("Aftermarket"));
		PO.Quantity = 1;
		PO.UnitCostCents = AdjustedCost;
		PO.TotalCostCents = AdjustedCost;
		PO.bOemPart = bOemParts;

		const bool bNeedsBackorder = bForceBackorder || (JobType == ECountyRepairJobType::EngineRebuild && BackorderEtaHours > 0.0f);
		PO.Status = bNeedsBackorder ? ECountyRepairPartStatus::Backordered : ECountyRepairPartStatus::Reserved;
		PO.EtaHours = bNeedsBackorder ? FMath::Max(1.0f, BackorderEtaHours) : 0.0f;
		PO.RemainingHours = PO.EtaHours;
		PartOrders.Add(PO);
		return true;
	};

	if (!CreatePartOrder(Order->PrimaryJob))
	{
		return false;
	}
	for (const ECountyRepairJobType ExtraJob : Order->AdditionalJobs)
	{
		CreatePartOrder(ExtraJob);
	}

	Order->bPartsReady = AreAllPartsReadyForOrder(Order->OrderId);
	Order->Stage = Order->bPartsReady ? ECountyRepairOrderStage::Wrenching : ECountyRepairOrderStage::WaitingParts;
	RefreshSignText();
	return true;
}

int32 ACountyAutoGarageBuilding::AdvancePartDeliveries(const float ElapsedHours)
{
	EnsureInitialized();
	if (ElapsedHours <= 0.0f)
	{
		return 0;
	}

	int32 DeliveredCount = 0;
	for (FCountyRepairPartOrder& PO : PartOrders)
	{
		if (PO.Status != ECountyRepairPartStatus::Backordered && PO.Status != ECountyRepairPartStatus::Ordered)
		{
			continue;
		}
		PO.RemainingHours = FMath::Max(0.0f, PO.RemainingHours - ElapsedHours);
		if (PO.RemainingHours <= 0.0f)
		{
			PO.Status = ECountyRepairPartStatus::Delivered;
			++DeliveredCount;
		}
	}

	for (FCountyRepairOrderRecord& Order : RepairOrders)
	{
		if (Order.Stage == ECountyRepairOrderStage::WaitingParts && AreAllPartsReadyForOrder(Order.OrderId))
		{
			Order.bPartsReady = true;
			Order.Stage = ECountyRepairOrderStage::Wrenching;
			if (FCountyGarageBayRecord* Bay = FindBayMutable(Order.AssignedBayIndex))
			{
				Bay->Status = ECountyGarageBayStatus::RepairInProgress;
			}
		}
	}
	return DeliveredCount;
}

bool ACountyAutoGarageBuilding::AssignOrderToBay(const FString& OrderId, const int32 PreferredBayIndex, const FString& PreferredTechId)
{
	EnsureInitialized();
	FCountyRepairOrderRecord* Order = FindOrderMutable(OrderId);
	if (!Order)
	{
		return false;
	}

	const FCountyRepairJobSpec Spec = GetRepairJobSpec(Order->PrimaryJob);
	int32 BayIdx = PreferredBayIndex;
	if (BayIdx <= 0)
	{
		BayIdx = FindBestOpenBayIndex(Spec.RequiredBayType);
	}
	FCountyGarageBayRecord* Bay = FindBayMutable(BayIdx);
	if (!Bay || !Bay->bInstalled || (Bay->Status != ECountyGarageBayStatus::Empty && Bay->ActiveOrderId != OrderId))
	{
		return false;
	}

	if (Order->AssignedBayIndex > 0 && Order->AssignedBayIndex != BayIdx)
	{
		ReleaseBayForOrder(Order->OrderId);
	}

	Order->AssignedBayIndex = BayIdx;
	Order->AssignedTechId = PreferredTechId.IsEmpty() ? FindBestAvailableTechId(Order->PrimaryJob) : PreferredTechId;
	Bay->ActiveOrderId = OrderId;
	Bay->Status = (Order->Stage == ECountyRepairOrderStage::WaitingParts)
		? ECountyGarageBayStatus::WaitingParts
		: ECountyGarageBayStatus::RepairInProgress;
	RefreshSignText();
	return true;
}

float ACountyAutoGarageBuilding::PerformWrenchingStep(const FString& OrderId, const float LaborHoursWorked)
{
	EnsureInitialized();
	if (LaborHoursWorked <= 0.0f)
	{
		return 0.0f;
	}

	FCountyRepairOrderRecord* Order = FindOrderMutable(OrderId);
	if (!Order || Order->Stage != ECountyRepairOrderStage::Wrenching || !Order->bPartsReady)
	{
		return 0.0f;
	}

	if (Order->AssignedBayIndex <= 0)
	{
		AssignOrderToBay(OrderId);
	}

	float CharmMult = 1.0f;
	float IntelMult = 1.0f;
	float DexMult = 1.0f;
	GetPlayerStatMultipliers(CharmMult, IntelMult, DexMult);

	float TechEff = 1.0f;
	if (const FCountyGarageStaffMember* Tech = FindStaff(Order->AssignedTechId))
	{
		TechEff = Tech->EfficiencyMultiplier * FMath::Lerp(0.85f, 1.10f, Tech->Morale);
	}

	const float EffectiveWork = LaborHoursWorked * TechEff * FMath::Clamp(DexMult, 0.85f, 1.35f);
	const float Remaining = FMath::Max(0.0f, Order->RequiredLaborHours - Order->CompletedLaborHours);
	const float Applied = FMath::Min(Remaining, EffectiveWork);
	Order->CompletedLaborHours += Applied;

	if (FCountyGarageBayRecord* Bay = FindBayMutable(Order->AssignedBayIndex))
	{
		Bay->EquipmentHealth = FMath::Clamp(Bay->EquipmentHealth - Applied * 0.65f, 0.0f, 100.0f);
		Bay->ToolCalibration = FMath::Clamp(Bay->ToolCalibration - Applied * 0.45f, 0.0f, 100.0f);
		if (Bay->BayType == ECountyGarageBayType::PaintBooth)
		{
			Bay->BoothFilterHealth = FMath::Clamp(Bay->BoothFilterHealth - Applied * 1.25f, 0.0f, 100.0f);
		}
	}

	for (FCountyRepairPartOrder& PO : PartOrders)
	{
		if (PO.RepairOrderId == OrderId && (PO.Status == ECountyRepairPartStatus::Reserved || PO.Status == ECountyRepairPartStatus::Delivered))
		{
			PO.Status = ECountyRepairPartStatus::Installed;
		}
	}

	if (Order->CompletedLaborHours >= Order->RequiredLaborHours - KINDA_SMALL_NUMBER)
	{
		Order->CompletedLaborHours = Order->RequiredLaborHours;
		Order->Stage = ECountyRepairOrderStage::QualityRoadTest;
		if (FCountyGarageBayRecord* Bay = FindBayMutable(Order->AssignedBayIndex))
		{
			Bay->Status = ECountyGarageBayStatus::QualityCheck;
		}
	}
	RefreshSignText();
	return Applied;
}

bool ACountyAutoGarageBuilding::RunQualityRoadTest(const FString& OrderId, const bool bForcePass)
{
	EnsureInitialized();
	FCountyRepairOrderRecord* Order = FindOrderMutable(OrderId);
	if (!Order || Order->Stage != ECountyRepairOrderStage::QualityRoadTest)
	{
		return false;
	}

	float PassScore = 0.85f;
	if (const FCountyGarageBayRecord* Bay = FindBay(Order->AssignedBayIndex))
	{
		if (Bay->EquipmentHealth < 40.0f || Bay->ToolCalibration < 45.0f)
		{
			PassScore -= 0.35f;
		}
	}
	if (Order->bHiddenFaultPresent && !Order->bHiddenFaultDiscovered)
	{
		PassScore -= 0.45f;
	}

	if (bForcePass || PassScore >= 0.50f)
	{
		Order->bRoadTestPassed = true;
		Order->RoadTestNotes = TEXT("Road test clean: braking straight, charging nominal, no rattles.");
		Order->Stage = (Order->WarrantyStatus == ECountyWarrantyStatus::Eligible)
			? ECountyRepairOrderStage::WarrantyFiling
			: ECountyRepairOrderStage::Invoiced;
		RefreshSignText();
		return true;
	}

	// Failed QC sends the vehicle back for a brief rework pass.
	Order->bRoadTestPassed = false;
	Order->RoadTestNotes = TEXT("Road test flagged issue — returning to lift bay for rework.");
	Order->RequiredLaborHours += 0.5f;
	Order->Stage = ECountyRepairOrderStage::Wrenching;
	TotalComebacks += 1;
	Order->CustomerSatisfaction = FMath::Clamp(Order->CustomerSatisfaction - 0.10f, 0.0f, 1.0f);
	RecalculateShopRating();
	return false;
}

FString ACountyAutoGarageBuilding::FileDealershipWarrantyClaim(const FString& OrderId, const FString& DealershipTicketId)
{
	EnsureInitialized();
	FCountyRepairOrderRecord* Order = FindOrderMutable(OrderId);
	if (!Order)
	{
		return FString();
	}
	if (Order->WarrantyStatus != ECountyWarrantyStatus::Eligible)
	{
		return FString();
	}

	const FString TicketRef = !DealershipTicketId.IsEmpty()
		? DealershipTicketId
		: (!Order->DealershipTicketId.IsEmpty() ? Order->DealershipTicketId : NextId(TEXT("DWT")));

	FCountyWarrantyTicketBridge Claim;
	Claim.ClaimId = NextId(TEXT("WCL"));
	Claim.DealershipTicketId = TicketRef;
	Claim.RepairOrderId = Order->OrderId;
	Claim.VehicleId = Order->VehicleId;
	Claim.JobType = Order->PrimaryJob;
	Claim.ClaimedCents = FMath::Max<int64>(0, Order->LaborCostCents + Order->PartsCostCents);
	Claim.Status = ECountyWarrantyStatus::Submitted;
	Claim.SubmittedDay = CurrentDay;
	WarrantyClaims.Add(Claim);

	Order->DealershipTicketId = TicketRef;
	Order->WarrantyClaimId = Claim.ClaimId;
	Order->WarrantyStatus = ECountyWarrantyStatus::Submitted;
	if (Order->Stage == ECountyRepairOrderStage::WarrantyFiling)
	{
		Order->Stage = ECountyRepairOrderStage::Invoiced;
	}
	return Claim.ClaimId;
}

bool ACountyAutoGarageBuilding::ResolveWarrantyClaim(
	const FString& ClaimId,
	const bool bApproved,
	const float PayoutFraction,
	const FString& ReviewerNote)
{
	EnsureInitialized();
	FCountyWarrantyTicketBridge* Claim = FindClaimMutable(ClaimId);
	if (!Claim || Claim->Status != ECountyWarrantyStatus::Submitted)
	{
		return false;
	}

	const float ClampedFrac = FMath::Clamp(PayoutFraction, 0.0f, 1.0f);
	Claim->ResolvedDay = CurrentDay;
	Claim->ReviewerNote = ReviewerNote;

	if (bApproved && ClampedFrac > 0.0f)
	{
		Claim->ApprovedCents = FMath::RoundToInt64(static_cast<double>(Claim->ClaimedCents) * static_cast<double>(ClampedFrac));
		Claim->Status = (ClampedFrac >= 0.999f) ? ECountyWarrantyStatus::Approved : ECountyWarrantyStatus::PartialApproval;
		TotalWarrantyRevenueCents += Claim->ApprovedCents;
		CreditRevenue(Claim->ApprovedCents, FString::Printf(TEXT("Dealership Warranty Payout (%s)"), *Claim->DealershipTicketId));
	}
	else
	{
		Claim->ApprovedCents = 0;
		Claim->Status = ECountyWarrantyStatus::Denied;
	}

	if (FCountyRepairOrderRecord* Order = FindOrderMutable(Claim->RepairOrderId))
	{
		Order->WarrantyStatus = Claim->Status;
		Order->WarrantyPayoutCents = Claim->ApprovedCents;
	}
	return true;
}

bool ACountyAutoGarageBuilding::SettleFinalInvoice(const FString& OrderId, int64& OutInvoiceCents)
{
	EnsureInitialized();
	OutInvoiceCents = 0;
	FCountyRepairOrderRecord* Order = FindOrderMutable(OrderId);
	if (!Order)
	{
		return false;
	}
	if (Order->Stage != ECountyRepairOrderStage::Invoiced && Order->Stage != ECountyRepairOrderStage::WarrantyFiling)
	{
		return false;
	}

	const int64 Subtotal = Order->LaborCostCents + Order->PartsCostCents + Order->ShopSuppliesFeeCents + Order->TowFeeCents;
	const int64 AfterDiscount = FMath::Max<int64>(0, Subtotal - Order->DiscountCents);
	const int64 Tax = FMath::RoundToInt64(static_cast<double>(AfterDiscount) * static_cast<double>(TaxRate));
	const int64 GrossInvoice = AfterDiscount + Tax;

	// Subtract any warranty payout already credited by Heartland Auto Mall so the customer is NEVER double-charged!
	const int64 CustomerOwes = FMath::Max<int64>(0, GrossInvoice - Order->WarrantyPayoutCents);
	Order->TaxCents = Tax;
	Order->FinalInvoiceCents = GrossInvoice;
	Order->PaidCents = CustomerOwes;

	const int64 RepairPortion = FMath::Max<int64>(0, CustomerOwes - Order->TowFeeCents);
	if (Order->TowFeeCents > 0)
	{
		TotalTowRevenueCents += Order->TowFeeCents;
	}
	TotalRepairRevenueCents += RepairPortion;
	if (CustomerOwes > 0)
	{
		CreditRevenue(CustomerOwes, FString::Printf(TEXT("Repair Invoice Settlement (%s)"), *Order->OrderId));
	}

	OutInvoiceCents = GrossInvoice;
	Order->Stage = ECountyRepairOrderStage::Invoiced;
	RefreshSignText();
	return true;
}

bool ACountyAutoGarageBuilding::ReleaseVehiclePickup(const FString& OrderId)
{
	EnsureInitialized();
	FCountyRepairOrderRecord* Order = FindOrderMutable(OrderId);
	if (!Order || Order->Stage != ECountyRepairOrderStage::Invoiced)
	{
		return false;
	}

	if (Order->AssignedBayIndex > 0)
	{
		if (FCountyGarageBayRecord* Bay = FindBayMutable(Order->AssignedBayIndex))
		{
			Bay->LifetimeJobs += 1;
		}
		ReleaseBayForOrder(Order->OrderId);
	}
	if (FCountyGarageStaffMember* Tech = FindStaffMutable(Order->AssignedTechId))
	{
		Tech->JobsCompleted += 1;
		Tech->HoursLogged += Order->CompletedLaborHours;
		Tech->Skill = FMath::Clamp(Tech->Skill + 0.005f, 0.0f, 1.0f);
	}

	Order->Stage = ECountyRepairOrderStage::PickedUp;
	Order->CompletedDay = CurrentDay;
	TotalJobsCompleted += 1;
	RecalculateShopRating();
	RefreshSignText();
	return true;
}

bool ACountyAutoGarageBuilding::CancelRepairOrder(const FString& OrderId, const FString& Reason)
{
	EnsureInitialized();
	FCountyRepairOrderRecord* Order = FindOrderMutable(OrderId);
	if (!Order || Order->Stage == ECountyRepairOrderStage::PickedUp || Order->Stage == ECountyRepairOrderStage::Cancelled)
	{
		return false;
	}
	ReleaseBayForOrder(Order->OrderId);
	Order->Stage = ECountyRepairOrderStage::Cancelled;
	Order->Notes = Reason;
	for (FCountyRepairPartOrder& PO : PartOrders)
	{
		if (PO.RepairOrderId == OrderId && PO.Status != ECountyRepairPartStatus::Installed)
		{
			PO.Status = ECountyRepairPartStatus::Cancelled;
		}
	}
	RefreshSignText();
	return true;
}

// ============================================================================
// Roadside Tow-In Queue
// ============================================================================

FString ACountyAutoGarageBuilding::EnqueueTowInRequest(
	const FString& VehicleId,
	const FString& VehicleLabel,
	const FString& CustomerName,
	const ECountyTowPriority Priority,
	const ECountyRepairJobType SuspectedJob,
	const FString& ReportedSymptom,
	const float DistanceKm,
	const int64 CustomerMaxBudgetCents)
{
	EnsureInitialized();
	FCountyTowIntakeEntry Entry;
	Entry.TowId = NextId(TEXT("TOW"));
	Entry.VehicleId = VehicleId.IsEmpty() ? NextId(TEXT("VEH")) : VehicleId;
	Entry.VehicleLabel = VehicleLabel.IsEmpty() ? TEXT("Stranded Vehicle") : VehicleLabel;
	Entry.CustomerName = CustomerName.IsEmpty() ? TEXT("Roadside Caller") : CustomerName;
	Entry.Priority = Priority;
	Entry.SuspectedJob = SuspectedJob;
	Entry.ReportedSymptom = ReportedSymptom;
	Entry.DistanceKm = FMath::Max(0.5f, DistanceKm);
	Entry.EstimatedTowFeeCents = CalculateTowFeeCents(Priority, Entry.DistanceKm);
	Entry.CustomerMaxBudgetCents = FMath::Max<int64>(25000, CustomerMaxBudgetCents);
	TowQueue.Add(Entry);
	return Entry.TowId;
}

FString ACountyAutoGarageBuilding::AcceptTowInToOrder(const FString& TowId)
{
	EnsureInitialized();
	FCountyTowIntakeEntry* Entry = FindTowMutable(TowId);
	if (!Entry || Entry->bAccepted || Entry->bDeclined)
	{
		return FString();
	}

	const FCountyRepairJobSpec Spec = GetRepairJobSpec(Entry->SuspectedJob);
	const FString OrderId = CreateRepairOrder(
		Entry->VehicleId,
		Entry->VehicleLabel,
		Entry->CustomerName,
		Entry->SuspectedJob,
		Entry->CustomerMaxBudgetCents,
		true,
		Spec.TypicalHiddenFault,
		TEXT(""),
		true,
		Entry->Priority,
		Entry->DistanceKm);

	Entry->bAccepted = true;
	Entry->AssignedOrderId = OrderId;
	return OrderId;
}

bool ACountyAutoGarageBuilding::DeclineTowIn(const FString& TowId)
{
	EnsureInitialized();
	FCountyTowIntakeEntry* Entry = FindTowMutable(TowId);
	if (!Entry || Entry->bAccepted || Entry->bDeclined)
	{
		return false;
	}
	Entry->bDeclined = true;
	return true;
}

// ============================================================================
// Staffing, Bay Maintenance & Simulation
// ============================================================================

FString ACountyAutoGarageBuilding::HireGarageStaff(const FString& Name, const ECountyGarageRole InRole, const int32 ShiftIndex, const int64 HourlyWageCents)
{
	EnsureInitialized();
	if (Name.TrimStartAndEnd().IsEmpty())
	{
		return FString();
	}

	FCountyGarageStaffMember Member;
	Member.StaffId = NextId(TEXT("GRG"));
	Member.Name = Name.TrimStartAndEnd();
	Member.Role = InRole;
	Member.ShiftIndex = FMath::Clamp(ShiftIndex, 0, 2);
	Member.HourlyWageCents = (HourlyWageCents > 0) ? HourlyWageCents : DefaultWageForGarageRole(InRole);
	Member.EfficiencyMultiplier = DefaultEfficiencyForGarageRole(InRole);
	Member.Skill = (InRole == ECountyGarageRole::MasterTech) ? 0.90f : 0.72f;
	Member.CertificationLevel = (InRole == ECountyGarageRole::MasterTech) ? 5 : 2;
	Member.Morale = 0.86f;
	Member.bOnDuty = true;
	Member.bEvCertified = (InRole == ECountyGarageRole::MasterTech);
	Staff.Add(Member);
	return Member.StaffId;
}

bool ACountyAutoGarageBuilding::FireGarageStaff(const FString& StaffId)
{
	EnsureInitialized();
	const int32 Removed = Staff.RemoveAll([&StaffId](const FCountyGarageStaffMember& M) { return M.StaffId == StaffId; });
	return Removed > 0;
}

bool ACountyAutoGarageBuilding::AssignGarageStaffShift(const FString& StaffId, const int32 ShiftIndex)
{
	EnsureInitialized();
	FCountyGarageStaffMember* Member = FindStaffMutable(StaffId);
	if (!Member)
	{
		return false;
	}
	Member->ShiftIndex = FMath::Clamp(ShiftIndex, 0, 2);
	return true;
}

int64 ACountyAutoGarageBuilding::ProcessGaragePayroll(const float ShiftHours)
{
	EnsureInitialized();
	if (ShiftHours <= 0.0f)
	{
		return 0;
	}

	int64 TotalPaid = 0;
	for (FCountyGarageStaffMember& Member : Staff)
	{
		if (!Member.bOnDuty || Member.Role == ECountyGarageRole::Owner)
		{
			continue;
		}
		const int64 Due = FMath::RoundToInt64(static_cast<double>(Member.HourlyWageCents) * static_cast<double>(ShiftHours));
		Member.HoursLogged += ShiftHours;
		if (TryDebit(Due, FString::Printf(TEXT("Garage Payroll (%s)"), *Member.Name)))
		{
			Member.LifetimePaidWageCents += Due;
			Member.Morale = FMath::Clamp(Member.Morale + 0.02f, 0.0f, 1.0f);
			TotalPaid += Due;
		}
		else
		{
			Member.UnpaidWageCents += Due;
			Member.Morale = FMath::Clamp(Member.Morale - 0.12f, 0.0f, 1.0f);
		}
	}
	TotalWageExpenseCents += TotalPaid;
	return TotalPaid;
}

bool ACountyAutoGarageBuilding::ServiceGarageBay(const int32 BayIndex)
{
	EnsureInitialized();
	FCountyGarageBayRecord* Bay = FindBayMutable(BayIndex);
	if (!Bay || !Bay->bInstalled)
	{
		return false;
	}
	if (!TryDebit(BayMaintenanceCostCents, FString::Printf(TEXT("Service %s Equipment"), *Bay->Label)))
	{
		return false;
	}
	TotalMaintenanceExpenseCents += BayMaintenanceCostCents;
	Bay->EquipmentHealth = 100.0f;
	Bay->ToolCalibration = 100.0f;
	Bay->BoothFilterHealth = 100.0f;
	if (Bay->Status == ECountyGarageBayStatus::Maintenance || Bay->Status == ECountyGarageBayStatus::OutOfService)
	{
		Bay->Status = ECountyGarageBayStatus::Empty;
	}
	return true;
}

bool ACountyAutoGarageBuilding::SetShopLaborRate(const int64 CentsPerHour)
{
	if (CentsPerHour < MinLaborRateCents || CentsPerHour > MaxLaborRateCents)
	{
		return false;
	}
	ShopLaborRateCentsPerHour = CentsPerHour;
	RefreshSignText();
	return true;
}

void ACountyAutoGarageBuilding::SetActiveRole(const ECountyGarageRole NewRole)
{
	ActiveRole = NewRole;
	RefreshSignText();
}

void ACountyAutoGarageBuilding::AdvanceGarageTick(const float ElapsedHours)
{
	EnsureInitialized();
	if (ElapsedHours <= 0.0f)
	{
		return;
	}
	AdvancePartDeliveries(ElapsedHours);
	for (FCountyRepairOrderRecord& Order : RepairOrders)
	{
		if (Order.Stage == ECountyRepairOrderStage::Wrenching && Order.bPartsReady && !Order.AssignedTechId.IsEmpty())
		{
			PerformWrenchingStep(Order.OrderId, ElapsedHours);
		}
	}
}

void ACountyAutoGarageBuilding::AdvanceDay()
{
	EnsureInitialized();
	++CurrentDay;
	RecalculateShopRating();
	RefreshSignText();
}

// ============================================================================
// Pure Getters
// ============================================================================

bool ACountyAutoGarageBuilding::GetRepairOrder(const FString& OrderId, FCountyRepairOrderRecord& OutOrder) const
{
	if (const FCountyRepairOrderRecord* Found = FindOrder(OrderId))
	{
		OutOrder = *Found;
		return true;
	}
	return false;
}

bool ACountyAutoGarageBuilding::GetWarrantyClaim(const FString& ClaimId, FCountyWarrantyTicketBridge& OutClaim) const
{
	if (const FCountyWarrantyTicketBridge* Found = FindClaim(ClaimId))
	{
		OutClaim = *Found;
		return true;
	}
	return false;
}

int32 ACountyAutoGarageBuilding::GetOpenRepairOrderCount() const
{
	int32 Count = 0;
	for (const FCountyRepairOrderRecord& Order : RepairOrders)
	{
		if (Order.Stage != ECountyRepairOrderStage::PickedUp
			&& Order.Stage != ECountyRepairOrderStage::Declined
			&& Order.Stage != ECountyRepairOrderStage::Cancelled)
		{
			++Count;
		}
	}
	return Count;
}

int32 ACountyAutoGarageBuilding::GetPendingTowCount() const
{
	int32 Count = 0;
	for (const FCountyTowIntakeEntry& Entry : TowQueue)
	{
		if (!Entry.bAccepted && !Entry.bDeclined)
		{
			++Count;
		}
	}
	return Count;
}

// ============================================================================
// Private Helpers & Procedural Meshes
// ============================================================================

FCountyRepairOrderRecord* ACountyAutoGarageBuilding::FindOrderMutable(const FString& OrderId)
{
	for (FCountyRepairOrderRecord& Order : RepairOrders)
	{
		if (Order.OrderId == OrderId)
		{
			return &Order;
		}
	}
	return nullptr;
}

const FCountyRepairOrderRecord* ACountyAutoGarageBuilding::FindOrder(const FString& OrderId) const
{
	for (const FCountyRepairOrderRecord& Order : RepairOrders)
	{
		if (Order.OrderId == OrderId)
		{
			return &Order;
		}
	}
	return nullptr;
}

FCountyGarageBayRecord* ACountyAutoGarageBuilding::FindBayMutable(const int32 BayIndex)
{
	for (FCountyGarageBayRecord& Bay : Bays)
	{
		if (Bay.BayIndex == BayIndex)
		{
			return &Bay;
		}
	}
	return nullptr;
}

const FCountyGarageBayRecord* ACountyAutoGarageBuilding::FindBay(const int32 BayIndex) const
{
	for (const FCountyGarageBayRecord& Bay : Bays)
	{
		if (Bay.BayIndex == BayIndex)
		{
			return &Bay;
		}
	}
	return nullptr;
}

FCountyGarageStaffMember* ACountyAutoGarageBuilding::FindStaffMutable(const FString& StaffId)
{
	for (FCountyGarageStaffMember& Member : Staff)
	{
		if (Member.StaffId == StaffId)
		{
			return &Member;
		}
	}
	return nullptr;
}

const FCountyGarageStaffMember* ACountyAutoGarageBuilding::FindStaff(const FString& StaffId) const
{
	for (const FCountyGarageStaffMember& Member : Staff)
	{
		if (Member.StaffId == StaffId)
		{
			return &Member;
		}
	}
	return nullptr;
}

FCountyTowIntakeEntry* ACountyAutoGarageBuilding::FindTowMutable(const FString& TowId)
{
	for (FCountyTowIntakeEntry& Entry : TowQueue)
	{
		if (Entry.TowId == TowId)
		{
			return &Entry;
		}
	}
	return nullptr;
}

FCountyWarrantyTicketBridge* ACountyAutoGarageBuilding::FindClaimMutable(const FString& ClaimId)
{
	for (FCountyWarrantyTicketBridge& Claim : WarrantyClaims)
	{
		if (Claim.ClaimId == ClaimId)
		{
			return &Claim;
		}
	}
	return nullptr;
}

const FCountyWarrantyTicketBridge* ACountyAutoGarageBuilding::FindClaim(const FString& ClaimId) const
{
	for (const FCountyWarrantyTicketBridge& Claim : WarrantyClaims)
	{
		if (Claim.ClaimId == ClaimId)
		{
			return &Claim;
		}
	}
	return nullptr;
}

int32 ACountyAutoGarageBuilding::FindBestOpenBayIndex(const ECountyGarageBayType RequiredType) const
{
	// First pass: exact specialty bay match.
	for (const FCountyGarageBayRecord& Bay : Bays)
	{
		if (Bay.bInstalled && Bay.Status == ECountyGarageBayStatus::Empty && Bay.BayType == RequiredType)
		{
			return Bay.BayIndex;
		}
	}
	// Second pass: fall back to any open lift bay.
	for (const FCountyGarageBayRecord& Bay : Bays)
	{
		if (Bay.bInstalled && Bay.Status == ECountyGarageBayStatus::Empty)
		{
			return Bay.BayIndex;
		}
	}
	return -1;
}

FString ACountyAutoGarageBuilding::FindBestAvailableTechId(const ECountyRepairJobType JobType) const
{
	ECountyGarageRole IdealRole = ECountyGarageRole::Mechanic;
	if (JobType == ECountyRepairJobType::PaintRespray)
	{
		IdealRole = ECountyGarageRole::Painter;
	}
	else if (JobType == ECountyRepairJobType::Detailing)
	{
		IdealRole = ECountyGarageRole::Detailer;
	}
	else if (JobType == ECountyRepairJobType::EngineRebuild || JobType == ECountyRepairJobType::TransmissionService)
	{
		IdealRole = ECountyGarageRole::MasterTech;
	}

	FString FallbackId;
	for (const FCountyGarageStaffMember& Member : Staff)
	{
		if (!Member.bOnDuty)
		{
			continue;
		}
		if (Member.Role == IdealRole)
		{
			return Member.StaffId;
		}
		if (FallbackId.IsEmpty() && (Member.Role == ECountyGarageRole::MasterTech || Member.Role == ECountyGarageRole::Mechanic))
		{
			FallbackId = Member.StaffId;
		}
	}
	return FallbackId;
}

bool ACountyAutoGarageBuilding::AreAllPartsReadyForOrder(const FString& OrderId) const
{
	bool bFoundAny = false;
	for (const FCountyRepairPartOrder& PO : PartOrders)
	{
		if (PO.RepairOrderId != OrderId || PO.Status == ECountyRepairPartStatus::Cancelled)
		{
			continue;
		}
		bFoundAny = true;
		if (PO.Status != ECountyRepairPartStatus::Reserved
			&& PO.Status != ECountyRepairPartStatus::InStock
			&& PO.Status != ECountyRepairPartStatus::Delivered
			&& PO.Status != ECountyRepairPartStatus::Installed)
		{
			return false;
		}
	}
	return bFoundAny;
}

void ACountyAutoGarageBuilding::UpdateOrderTotalsFromBreakdown(FCountyRepairOrderRecord& Order, const FCountyGarageEstimateBreakdown& Breakdown) const
{
	Order.LaborCostCents = Breakdown.LaborCostCents;
	Order.PartsCostCents = Breakdown.PartsCostCents;
	Order.ShopSuppliesFeeCents = Breakdown.ShopSuppliesFeeCents;
	Order.TowFeeCents = Breakdown.TowFeeCents;
	Order.DiscountCents = Breakdown.NegotiationDiscountCents;
	Order.TaxCents = Breakdown.TaxCents;
	Order.EstimateTotalCents = Breakdown.GrandTotalCents;
}

void ACountyAutoGarageBuilding::ReleaseBayForOrder(const FString& OrderId)
{
	for (FCountyGarageBayRecord& Bay : Bays)
	{
		if (Bay.ActiveOrderId == OrderId)
		{
			Bay.ActiveOrderId.Empty();
			Bay.Status = (Bay.EquipmentHealth < 25.0f) ? ECountyGarageBayStatus::Maintenance : ECountyGarageBayStatus::Empty;
		}
	}
}

void ACountyAutoGarageBuilding::RecalculateShopRating()
{
	float Score = 0.80f;
	if (HasSpecialtyBay(ECountyGarageBayType::DiagnosticBay)) Score += 0.03f;
	if (HasSpecialtyBay(ECountyGarageBayType::PaintBooth)) Score += 0.03f;
	if (HasSpecialtyBay(ECountyGarageBayType::AlignmentRack)) Score += 0.02f;
	if (HasSpecialtyBay(ECountyGarageBayType::TireBalancer)) Score += 0.02f;
	Score += (Lounge.ComfortScore - 0.65f) * 0.15f;
	Score += FMath::Min(0.06f, TotalHiddenFaultsCaught * 0.005f);
	Score -= FMath::Min(0.25f, TotalComebacks * 0.04f);
	ShopRating = FMath::Clamp(Score, 0.10f, 1.0f);
}

void ACountyAutoGarageBuilding::GetPlayerStatMultipliers(float& OutCharmMult, float& OutIntelMult, float& OutDexMult) const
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

float ACountyAutoGarageBuilding::GetEffectiveCharmBonus(const float ExplicitBonus) const
{
	float CharmMult = 1.0f;
	float IntelMult = 1.0f;
	float DexMult = 1.0f;
	GetPlayerStatMultipliers(CharmMult, IntelMult, DexMult);
	return FMath::Max(0.0f, ExplicitBonus + FMath::Max(0.0f, CharmMult - 1.0f));
}

int64 ACountyAutoGarageBuilding::DefaultWageForGarageRole(const ECountyGarageRole Role)
{
	switch (Role)
	{
	case ECountyGarageRole::MasterTech: return 3800;
	case ECountyGarageRole::Painter: return 3100;
	case ECountyGarageRole::ServiceAdvisor: return 2600;
	case ECountyGarageRole::Mechanic: return 2450;
	case ECountyGarageRole::Detailer: return 1950;
	case ECountyGarageRole::Owner:
	default: return 0;
	}
}

float ACountyAutoGarageBuilding::DefaultEfficiencyForGarageRole(const ECountyGarageRole Role)
{
	switch (Role)
	{
	case ECountyGarageRole::MasterTech: return 1.35f;
	case ECountyGarageRole::Painter: return 1.15f;
	case ECountyGarageRole::ServiceAdvisor: return 1.00f;
	case ECountyGarageRole::Mechanic: return 1.05f;
	case ECountyGarageRole::Detailer: return 1.10f;
	case ECountyGarageRole::Owner:
	default: return 1.00f;
	}
}

FString ACountyAutoGarageBuilding::TroubleCodeForJob(const ECountyRepairJobType JobType)
{
	switch (JobType)
	{
	case ECountyRepairJobType::Alternator: return TEXT("P0562");
	case ECountyRepairJobType::Battery: return TEXT("P0560");
	case ECountyRepairJobType::SparkPlugs: return TEXT("P0300");
	case ECountyRepairJobType::TimingBelt: return TEXT("P0016");
	case ECountyRepairJobType::TransmissionService: return TEXT("P0730");
	case ECountyRepairJobType::Radiator:
	case ECountyRepairJobType::CoolantFlush: return TEXT("P0128");
	case ECountyRepairJobType::Exhaust: return TEXT("P0420");
	case ECountyRepairJobType::EngineRebuild: return TEXT("P0301");
	case ECountyRepairJobType::BrakePads:
	case ECountyRepairJobType::Rotors: return TEXT("C0035");
	case ECountyRepairJobType::Alignment:
	case ECountyRepairJobType::SuspensionStruts: return TEXT("C0550");
	case ECountyRepairJobType::AirFilter: return TEXT("P0101");
	default: return TEXT("U0100");
	}
}

int64 ACountyAutoGarageBuilding::CalculateTowFeeCents(const ECountyTowPriority Priority, const float DistanceKm)
{
	float PriorityMult = 1.0f;
	switch (Priority)
	{
	case ECountyTowPriority::Urgent: PriorityMult = 1.35f; break;
	case ECountyTowPriority::RoadsideStranded: PriorityMult = 1.50f; break;
	case ECountyTowPriority::FleetContract: PriorityMult = 0.85f; break;
	case ECountyTowPriority::Standard:
	default: PriorityMult = 1.0f; break;
	}
	const double Raw = (static_cast<double>(TowBaseFeeCents) + static_cast<double>(DistanceKm) * static_cast<double>(TowPerKmCents)) * PriorityMult;
	return FMath::Max<int64>(TowBaseFeeCents, FMath::RoundToInt64(Raw));
}

bool ACountyAutoGarageBuilding::TryDebit(const int64 AmountCents, const FString& Reason) const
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

void ACountyAutoGarageBuilding::CreditRevenue(const int64 AmountCents, const FString& Reason) const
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

FLinearColor ACountyAutoGarageBuilding::BayStatusToColor(const ECountyGarageBayStatus Status) const
{
	switch (Status)
	{
	case ECountyGarageBayStatus::RepairInProgress: return FLinearColor(0.20f, 0.72f, 1.0f);
	case ECountyGarageBayStatus::WaitingParts: return FLinearColor(1.0f, 0.72f, 0.16f);
	case ECountyGarageBayStatus::QualityCheck: return FLinearColor(0.82f, 0.45f, 1.0f);
	case ECountyGarageBayStatus::Maintenance:
	case ECountyGarageBayStatus::OutOfService: return FLinearColor(1.0f, 0.20f, 0.15f);
	case ECountyGarageBayStatus::Occupied: return FLinearColor(0.95f, 0.90f, 0.30f);
	case ECountyGarageBayStatus::Empty:
	default: return FLinearColor(0.22f, 0.92f, 0.42f);
	}
}

void ACountyAutoGarageBuilding::RefreshSignText()
{
	if (SignText)
	{
		SignText->SetText(FText::FromString(GarageName.ToUpper()));
	}
	if (StatusSignText)
	{
		const FString Line = FString::Printf(
			TEXT("Lifts %d/%d | Open ROs %d | Tows %d | Rate %s/hr | Rating %.0f%% | [E] Action"),
			GetServiceLiftCount(), MaxServiceLifts,
			GetOpenRepairOrderCount(),
			GetPendingTowCount(),
			*CountyGasGarageMeshHelpers::FormatDollars(ShopLaborRateCentsPerHour),
			ShopRating * 100.0f);
		StatusSignText->SetText(FText::FromString(Line));
	}
}

void ACountyAutoGarageBuilding::RebuildVisualModules()
{
	if (!GetWorld())
	{
		RefreshSignText();
		return;
	}
	CountyGasGarageMeshHelpers::ClearDynamicVisuals(DynamicParts, BayLabels, DynamicLights);

	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!Cube)
	{
		RefreshSignText();
		return;
	}

	const FLinearColor SlabColor(0.28f, 0.29f, 0.31f);
	const FLinearColor WallColor(0.76f, 0.78f, 0.80f);
	const FLinearColor TrimAmber(0.88f, 0.56f, 0.12f);
	const FLinearColor LiftBlue(0.14f, 0.42f, 0.78f);
	const FLinearColor BoothWhite(0.93f, 0.95f, 0.97f);

	const int32 BayCount = FMath::Max(2, Bays.Num());
	const float ShopWidthScale = 4.0f + BayCount * 2.9f;

	// Workshop concrete slab & rear wall + roofline
	CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
		FVector(0.f, 0.f, -8.f), FVector(ShopWidthScale, 10.5f, 0.16f), SlabColor, true);
	CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
		FVector(0.f, 440.f, 220.f), FVector(ShopWidthScale, 0.35f, 4.4f), WallColor, true);
	CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
		FVector(0.f, 0.f, 445.f), FVector(ShopWidthScale + 0.2f, 9.6f, 0.35f), WallColor * 0.92f, false);
	CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
		FVector(0.f, -430.f, 440.f), FVector(ShopWidthScale + 0.3f, 0.16f, 0.55f), TrimAmber, false);

	// Modular bays (lifts, diagnostic bay, paint booth, alignment rack, tire balancer)
	for (int32 i = 0; i < Bays.Num(); ++i)
	{
		const FCountyGarageBayRecord& Bay = Bays[i];
		const float BayX = -((Bays.Num() - 1) * 145.f) + i * 290.f;
		const FVector Origin(BayX, 40.f, 0.f);

		// Status beacon above bay door opening
		CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
			FVector(BayX, -415.f, 365.f), FVector(0.65f, 0.16f, 0.26f), BayStatusToColor(Bay.Status), false);

		// Overhead fluorescent/LED work light
		CountyGasGarageMeshHelpers::AddProceduralLight(this, Root, DynamicLights,
			Origin + FVector(0.f, 0.f, 390.f), FLinearColor(0.95f, 0.97f, 1.0f), 4600.f, 650.f);

		if (Bay.BayType == ECountyGarageBayType::StandardLift || Bay.BayType == ECountyGarageBayType::HeavyDutyLift)
		{
			const FLinearColor PostColor = (Bay.BayType == ECountyGarageBayType::HeavyDutyLift) ? TrimAmber : LiftBlue;
			CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
				Origin + FVector(-95.f, 0.f, 175.f), FVector(0.24f, 0.24f, 3.5f), PostColor, true);
			CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
				Origin + FVector(95.f, 0.f, 175.f), FVector(0.24f, 0.24f, 3.5f), PostColor, true);
		}
		else if (Bay.BayType == ECountyGarageBayType::PaintBooth)
		{
			CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
				Origin + FVector(-125.f, 20.f, 190.f), FVector(0.18f, 6.2f, 3.8f), BoothWhite, true);
			CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
				Origin + FVector(125.f, 20.f, 190.f), FVector(0.18f, 6.2f, 3.8f), BoothWhite, true);
		}
		else if (Bay.BayType == ECountyGarageBayType::AlignmentRack)
		{
			CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
				Origin + FVector(-75.f, 0.f, 24.f), FVector(0.45f, 5.2f, 0.22f), TrimAmber, true);
			CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
				Origin + FVector(75.f, 0.f, 24.f), FVector(0.45f, 5.2f, 0.22f), TrimAmber, true);
		}
		else if (Bay.BayType == ECountyGarageBayType::DiagnosticBay)
		{
			// Rolling OBD diagnostic console cart
			CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
				Origin + FVector(-80.f, -80.f, 70.f), FVector(0.65f, 0.45f, 1.4f), FLinearColor(0.18f, 0.22f, 0.26f), true);
		}
		else if (Bay.BayType == ECountyGarageBayType::TireBalancer)
		{
			CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
				Origin + FVector(0.f, 0.f, 60.f), FVector(0.9f, 0.9f, 1.2f), FLinearColor(0.76f, 0.16f, 0.16f), true);
		}

		CountyGasGarageMeshHelpers::AddProceduralLabel(this, Root, BayLabels,
			FVector(BayX, -425.f, 398.f), FRotator(0.f, 90.f, 0.f),
			Bay.Label, 14.f, FColor::White);
	}

	// Waiting Lounge wing on the left side
	const float LoungeX = -(ShopWidthScale * 50.f + 160.f);
	CountyGasGarageMeshHelpers::AddProceduralPart(this, Root, DynamicParts, Cube, BaseMat,
		FVector(LoungeX, 120.f, 150.f), FVector(3.4f, 4.4f, 3.0f), FLinearColor(0.84f, 0.80f, 0.72f), true);
	CountyGasGarageMeshHelpers::AddProceduralLabel(this, Root, BayLabels,
		FVector(LoungeX, -108.f, 240.f), FRotator(0.f, 90.f, 0.f),
		FString::Printf(TEXT("LOUNGE T%d"), Lounge.TierLevel), 16.f, FColor(255, 232, 175));

	RefreshSignText();
}

FText ACountyAutoGarageBuilding::GetInteractionPrompt_Implementation(AActor* /*Interactor*/) const
{
	for (const FCountyRepairOrderRecord& Order : RepairOrders)
	{
		switch (Order.Stage)
		{
		case ECountyRepairOrderStage::CheckedIn:
			return FText::FromString(FString::Printf(TEXT("[E] Run OBD scan on %s (%s)"), *Order.VehicleLabel, *Order.OrderId));
		case ECountyRepairOrderStage::EstimateReady:
			return FText::FromString(FString::Printf(TEXT("[E] Present repair estimate for %s"), *Order.OrderId));
		case ECountyRepairOrderStage::CustomerApproved:
			return FText::FromString(FString::Printf(TEXT("[E] Reserve parts for %s"), *Order.OrderId));
		case ECountyRepairOrderStage::Wrenching:
			return FText::FromString(FString::Printf(TEXT("[E] Wrench on %s (%.1f/%.1f hr)"), *Order.OrderId, Order.CompletedLaborHours, Order.RequiredLaborHours));
		case ECountyRepairOrderStage::QualityRoadTest:
			return FText::FromString(FString::Printf(TEXT("[E] Road-test %s"), *Order.OrderId));
		case ECountyRepairOrderStage::WarrantyFiling:
			return FText::FromString(FString::Printf(TEXT("[E] File dealership warranty claim for %s"), *Order.OrderId));
		case ECountyRepairOrderStage::Invoiced:
			return FText::FromString(FString::Printf(TEXT("[E] Settle invoice & release %s"), *Order.OrderId));
		default:
			break;
		}
	}
	if (GetPendingTowCount() > 0)
	{
		return FText::FromString(FString::Printf(TEXT("[E] Accept next roadside tow-in (%d queued)"), GetPendingTowCount()));
	}
	return FText::FromString(FString::Printf(TEXT("[E] Check %s status (Day %d, %.0f%% rating)"), *GarageName, CurrentDay, ShopRating * 100.0f));
}

bool ACountyAutoGarageBuilding::Interact_Implementation(AActor* /*Interactor*/)
{
	EnsureInitialized();

	for (FCountyRepairOrderRecord& Order : RepairOrders)
	{
		switch (Order.Stage)
		{
		case ECountyRepairOrderStage::CheckedIn:
			return RunObdDiagnosticScan(Order.OrderId);
		case ECountyRepairOrderStage::EstimateReady:
			return PresentEstimateForApproval(Order.OrderId, 0.1f, 0, true);
		case ECountyRepairOrderStage::CustomerApproved:
			return ReserveOrOrderParts(Order.OrderId);
		case ECountyRepairOrderStage::WaitingParts:
			return AdvancePartDeliveries(6.0f) > 0;
		case ECountyRepairOrderStage::Wrenching:
			return PerformWrenchingStep(Order.OrderId, 1.5f) > 0.0f;
		case ECountyRepairOrderStage::QualityRoadTest:
			return RunQualityRoadTest(Order.OrderId, true);
		case ECountyRepairOrderStage::WarrantyFiling:
			return !FileDealershipWarrantyClaim(Order.OrderId).IsEmpty();
		case ECountyRepairOrderStage::Invoiced:
		{
			int64 Invoice = 0;
			SettleFinalInvoice(Order.OrderId, Invoice);
			return ReleaseVehiclePickup(Order.OrderId);
		}
		default:
			break;
		}
	}

	for (const FCountyTowIntakeEntry& Entry : TowQueue)
	{
		if (!Entry.bAccepted && !Entry.bDeclined)
		{
			return !AcceptTowInToOrder(Entry.TowId).IsEmpty();
		}
	}

	RefreshSignText();
	return true;
}
