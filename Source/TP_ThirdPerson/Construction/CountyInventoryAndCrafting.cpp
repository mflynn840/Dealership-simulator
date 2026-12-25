// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyInventoryAndCrafting.h"

#include <initializer_list>
#include "Math/UnrealMathUtility.h"
#include "Misc/SecureHash.h"

namespace
{
	FCountyItemDef MakeItem(
		const TCHAR* Id,
		const TCHAR* Name,
		const TCHAR* Desc,
		ECountyItemCategory Category,
		int32 MassG,
		int32 VolMl,
		int64 PriceCents,
		int32 StackLim,
		bool bDurability,
		bool bPerish,
		int64 ShelfLifeSec,
		ECountyItemEquipSlot Slot,
		float Warmth,
		const TCHAR* ConsumeId,
		std::initializer_list<const TCHAR*> Tags,
		bool bTankOnly = false,
		bool bRestricted = false)
	{
		FCountyItemDef D;
		D.ItemId = FName(Id);
		D.DisplayName = FText::FromString(Name);
		D.Description = FText::FromString(Desc);
		D.Category = Category;
		D.MassGrams = FMath::Max(1, MassG);
		D.VolumeMl = FMath::Max(1, VolMl);
		D.BasePriceCents = FMath::Max<int64>(0, PriceCents);
		D.StackLimit = FMath::Max(1, StackLim);
		D.bHasDurability = bDurability;
		D.MaxDurabilityBps = bDurability ? 10000 : 0;
		D.bPerishable = bPerish;
		D.ShelfLifeSimSeconds = bPerish ? FMath::Max<int64>(60, ShelfLifeSec) : 0;
		D.EquipSlot = Slot;
		D.WarmthRating = FMath::Clamp(Warmth, 0.0f, 0.6f);
		D.ConsumeEffectId = (ConsumeId && ConsumeId[0] != TEXT('\0')) ? FName(ConsumeId) : NAME_None;
		D.bTankOnly = bTankOnly;
		D.bLegalRestricted = bRestricted;
		for (const TCHAR* Tag : Tags)
		{
			D.Tags.Add(FName(Tag));
		}
		return D;
	}

	FCountyRecipeDef MakeRecipe(
		const TCHAR* Id,
		const TCHAR* Name,
		const TCHAR* Desc,
		ECountyCraftStation Station,
		ECountySkillType Skill,
		int32 ReqSkillLevel,
		float DurationSec,
		int32 Xp,
		const TCHAR* ToolId,
		int32 ToolWearBps,
		std::initializer_list<TPair<const TCHAR*, int32>> Inputs,
		std::initializer_list<TPair<const TCHAR*, int32>> Outputs,
		float LateCancelRatio = 0.75f)
	{
		FCountyRecipeDef R;
		R.RecipeId = FName(Id);
		R.DisplayName = FText::FromString(Name);
		R.Description = FText::FromString(Desc);
		R.Station = Station;
		R.GoverningSkill = Skill;
		R.RequiredSkillLevel = FMath::Clamp(ReqSkillLevel, 1, 20);
		R.DurationSeconds = FMath::Max(1.0f, DurationSec);
		R.XpReward = FMath::Max(0, Xp);
		R.RequiredToolItemId = (ToolId && ToolId[0] != TEXT('\0')) ? FName(ToolId) : NAME_None;
		R.ToolWearBpsPerUnit = FMath::Clamp(ToolWearBps, 0, 2000);
		R.LateCancelRefundRatio = FMath::Clamp(LateCancelRatio, 0.0f, 1.0f);
		for (const TPair<const TCHAR*, int32>& In : Inputs)
		{
			FCountyRecipeItemAmount Amt;
			Amt.ItemId = FName(In.Key);
			Amt.Quantity = FMath::Max(1, In.Value);
			R.Inputs.Add(Amt);
		}
		for (const TPair<const TCHAR*, int32>& Out : Outputs)
		{
			FCountyRecipeItemAmount Amt;
			Amt.ItemId = FName(Out.Key);
			Amt.Quantity = FMath::Max(1, Out.Value);
			R.Outputs.Add(Amt);
		}
		return R;
	}

	constexpr int64 OneHourSec = 3600;
	constexpr int64 OneDaySec  = 86400;
}

// =============================================================================
// Subsystem lifecycle
// =============================================================================

void UCountyInventoryAndCraftingSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	EnsureInitialized();
}

void UCountyInventoryAndCraftingSubsystem::Deinitialize()
{
	Super::Deinitialize();
}

void UCountyInventoryAndCraftingSubsystem::EnsureInitialized()
{
	if (bInitialized)
	{
		return;
	}

	bInitialized = true;
	RegisterItemCatalog();
	RegisterRecipeCatalog();
	ResetRuntimeState();
}

void UCountyInventoryAndCraftingSubsystem::ResetRuntimeState()
{
	Containers.Reset();
	EquippedItems.Reset();
	CraftQueue.Reset();
	NextInstanceId = 1;
	NextJobId = 1;
	TotalSimSeconds = 0;
	RegisterDefaultContainers();
}

void UCountyInventoryAndCraftingSubsystem::RegisterDefaultContainers()
{
	CreateStandardContainer(TEXT("player.backpack"),     ECountyContainerType::Backpack,        FText::FromString(TEXT("Personal Backpack")));
	CreateStandardContainer(TEXT("player.pockets"),      ECountyContainerType::Pockets,         FText::FromString(TEXT("Coat Pockets")));
	CreateStandardContainer(TEXT("vehicle.trunk"),       ECountyContainerType::VehicleTrunk,    FText::FromString(TEXT("Vehicle Trunk")));
	CreateStandardContainer(TEXT("home.closet"),         ECountyContainerType::HomeCloset,      FText::FromString(TEXT("Home Closet")));
	CreateStandardContainer(TEXT("business.storage"),    ECountyContainerType::BusinessStorage, FText::FromString(TEXT("Business Storage")));
	CreateStandardContainer(TEXT("home.fridge"),         ECountyContainerType::Fridge,          FText::FromString(TEXT("Kitchen Fridge")));
	CreateStandardContainer(TEXT("home.safe"),           ECountyContainerType::Safe,            FText::FromString(TEXT("Wall Safe")), TEXT("4821"));
}

// =============================================================================
// 80-Item Static Catalog across 14 Categories
// =============================================================================

void UCountyInventoryAndCraftingSubsystem::RegisterItemCatalog()
{
	ItemCatalog.Reset();
	ItemOrder.Reset();

	auto Reg = [this](const FCountyItemDef& Def)
	{
		ItemCatalog.Add(Def.ItemId, Def);
		ItemOrder.Add(Def.ItemId);
	};

	// 1. Food (8 items)
	Reg(MakeItem(TEXT("item.packaged_food"), TEXT("Packaged Groceries"), TEXT("Shelf-stable boxed pantry food."), ECountyItemCategory::Food, 1000, 2000, 800, 50, false, true, OneDaySec * 7, ECountyItemEquipSlot::None, 0.0f, TEXT("consume.sandwich"), {TEXT("food"), TEXT("grocery")}));
	Reg(MakeItem(TEXT("item.meal"),          TEXT("Hot Diner Meal"),     TEXT("Balanced hot entree prepared at a kitchen station."), ECountyItemCategory::Food, 650, 1200, 1200, 10, false, true, OneDaySec, ECountyItemEquipSlot::QuickSlot, 0.0f, TEXT("consume.meal"), {TEXT("food"), TEXT("restaurant")}));
	Reg(MakeItem(TEXT("item.sandwich"),      TEXT("Deli Sandwich"),      TEXT("Quick grab-and-go lunch sandwich."), ECountyItemCategory::Food, 300, 500, 750, 12, false, true, OneDaySec * 2, ECountyItemEquipSlot::QuickSlot, 0.0f, TEXT("consume.sandwich"), {TEXT("food"), TEXT("quick")}));
	Reg(MakeItem(TEXT("item.steak_plate"),   TEXT("Seared Steak Plate"), TEXT("Prime pan-seared steak dinner with sides."), ECountyItemCategory::Food, 750, 1300, 2400, 6, false, true, OneHourSec * 18, ECountyItemEquipSlot::QuickSlot, 0.0f, TEXT("consume.steak"), {TEXT("food"), TEXT("entree")}));
	Reg(MakeItem(TEXT("item.bread_loaf"),    TEXT("Country Bread Loaf"), TEXT("Fresh-baked bakery loaf."), ECountyItemCategory::Food, 500, 1400, 550, 15, false, true, OneDaySec * 3, ECountyItemEquipSlot::None, 0.0f, TEXT("consume.sandwich"), {TEXT("food"), TEXT("bakery")}));
	Reg(MakeItem(TEXT("item.apple_pie"),     TEXT("Orchard Apple Pie"),  TEXT("Sweet spiced pie baked from county apples."), ECountyItemCategory::Food, 900, 2200, 1800, 6, false, true, OneDaySec * 3, ECountyItemEquipSlot::None, 0.0f, TEXT("consume.meal"), {TEXT("food"), TEXT("dessert")}));
	Reg(MakeItem(TEXT("item.jam_jar"),       TEXT("Berry Preserves"),    TEXT("Sealed glass jar of house-pressed berry jam."), ECountyItemCategory::Food, 450, 500, 1100, 24, false, true, OneDaySec * 45, ECountyItemEquipSlot::None, 0.0f, TEXT("consume.apple"), {TEXT("food"), TEXT("preserved")}));
	Reg(MakeItem(TEXT("item.flour_bag"),     TEXT("Milled Flour Bag"),   TEXT("Five-pound sack of baking flour."), ECountyItemCategory::Food, 2200, 3000, 450, 20, false, true, OneDaySec * 60, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("food"), TEXT("ingredient")}));

	// 2. Drink (6 items)
	Reg(MakeItem(TEXT("item.bottled_water"), TEXT("Bottled Water"),      TEXT("Clean spring water bottle."), ECountyItemCategory::Drink, 500, 550, 250, 24, false, false, 0, ECountyItemEquipSlot::QuickSlot, 0.0f, TEXT("consume.water"), {TEXT("drink"), TEXT("hydration")}));
	Reg(MakeItem(TEXT("item.coffee_cup"),    TEXT("Diner Coffee"),       TEXT("Hot brewed roast in an insulated cup."), ECountyItemCategory::Drink, 350, 400, 400, 10, false, true, OneHourSec * 8, ECountyItemEquipSlot::QuickSlot, 0.05f, TEXT("consume.coffee"), {TEXT("drink"), TEXT("caffeine")}));
	Reg(MakeItem(TEXT("item.energy_drink"),  TEXT("County Spark"),       TEXT("Caffeinated citrus stamina drink."), ECountyItemCategory::Drink, 400, 400, 550, 16, false, false, 0, ECountyItemEquipSlot::QuickSlot, 0.0f, TEXT("consume.energy_drink"), {TEXT("drink"), TEXT("caffeine")}));
	Reg(MakeItem(TEXT("item.herbal_tea"),    TEXT("Herbal Tea"),         TEXT("Calming brewed chamomile blend."), ECountyItemCategory::Drink, 350, 400, 450, 12, false, true, OneHourSec * 10, ECountyItemEquipSlot::QuickSlot, 0.05f, TEXT("consume.tea"), {TEXT("drink"), TEXT("calming")}));
	Reg(MakeItem(TEXT("item.farm_milk"),     TEXT("Cold Farm Milk"),     TEXT("Glass bottle of whole county dairy milk."), ECountyItemCategory::Drink, 1050, 1000, 600, 12, false, true, OneDaySec * 4, ECountyItemEquipSlot::QuickSlot, 0.0f, TEXT("consume.milk"), {TEXT("drink"), TEXT("dairy")}));
	Reg(MakeItem(TEXT("item.apple_cider"),   TEXT("Pressed Apple Cider"),TEXT("Chilled orchard cider pressed fresh."), ECountyItemCategory::Drink, 1000, 1000, 900, 12, false, true, OneDaySec * 10, ECountyItemEquipSlot::QuickSlot, 0.0f, TEXT("consume.water"), {TEXT("drink"), TEXT("orchard")}));

	// 3. Tools (7 items)
	Reg(MakeItem(TEXT("item.wrench_set"),      TEXT("Metric Wrench Set"),  TEXT("Chrome vanadium combo wrenches for auto bays."), ECountyItemCategory::Tools, 1800, 2000, 6500, 1, true, false, 0, ECountyItemEquipSlot::Tool, 0.0f, nullptr, {TEXT("tool"), TEXT("mechanic")}));
	Reg(MakeItem(TEXT("item.socket_set"),      TEXT("Socket Driver Kit"),  TEXT("Ratchet and deep socket tray."), ECountyItemCategory::Tools, 2400, 2800, 8900, 1, true, false, 0, ECountyItemEquipSlot::Tool, 0.0f, nullptr, {TEXT("tool"), TEXT("mechanic")}));
	Reg(MakeItem(TEXT("item.power_drill"),     TEXT("Cordless Drill"),     TEXT("Brushless driver for shop and carpentry builds."), ECountyItemCategory::Tools, 2100, 2600, 12500, 1, true, false, 0, ECountyItemEquipSlot::Tool, 0.0f, nullptr, {TEXT("tool"), TEXT("construction")}));
	Reg(MakeItem(TEXT("item.chef_knife"),      TEXT("Forged Chef Knife"),  TEXT("Balanced 8-inch stainless prep blade."), ECountyItemCategory::Tools, 320, 400, 5800, 1, true, false, 0, ECountyItemEquipSlot::Tool, 0.0f, nullptr, {TEXT("tool"), TEXT("culinary")}));
	Reg(MakeItem(TEXT("item.pruning_shears"),  TEXT("Orchard Shears"),     TEXT("Carbon steel garden and harvest shears."), ECountyItemCategory::Tools, 480, 650, 3200, 1, true, false, 0, ECountyItemEquipSlot::Tool, 0.0f, nullptr, {TEXT("tool"), TEXT("farming")}));
	Reg(MakeItem(TEXT("item.sewing_kit"),      TEXT("Tailor Sewing Kit"),  TEXT("Needles, heavy thread, and fabric scissors."), ECountyItemCategory::Tools, 400, 700, 2900, 1, true, false, 0, ECountyItemEquipSlot::Tool, 0.0f, nullptr, {TEXT("tool"), TEXT("tailor")}));
	Reg(MakeItem(TEXT("item.soldering_iron"),  TEXT("Precision Iron"),     TEXT("Temperature-controlled electronics soldering iron."), ECountyItemCategory::Tools, 650, 900, 7200, 1, true, false, 0, ECountyItemEquipSlot::Tool, 0.0f, nullptr, {TEXT("tool"), TEXT("electronics")}));

	// 4. Parts (7 items)
	Reg(MakeItem(TEXT("item.repair_kit"),   TEXT("Repair Kit"),      TEXT("Standard service kit for machines and gear."), ECountyItemCategory::Parts, 1200, 1800, 2500, 10, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("part"), TEXT("maintenance")}));
	Reg(MakeItem(TEXT("item.arcade_part"),  TEXT("Arcade Part"),     TEXT("Joystick switches, power board, and wiring."), ECountyItemCategory::Parts, 500, 1000, 2000, 20, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("part"), TEXT("arcade")}));
	Reg(MakeItem(TEXT("item.alternator"),   TEXT("Auto Alternator"), TEXT("12V remanufactured alternator unit."), ECountyItemCategory::Parts, 5400, 4200, 14500, 4, true, false, 0, ECountyItemEquipSlot::Carry, 0.0f, nullptr, {TEXT("part"), TEXT("vehicle")}));
	Reg(MakeItem(TEXT("item.brake_pads"),   TEXT("Ceramic Brake Pads"), TEXT("Axle set of low-dust ceramic brake pads."), ECountyItemCategory::Parts, 2200, 2000, 6800, 8, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("part"), TEXT("vehicle")}));
	Reg(MakeItem(TEXT("item.oil_filter"),   TEXT("Spin-On Oil Filter"), TEXT("Synthetic media automotive oil filter."), ECountyItemCategory::Parts, 420, 600, 1400, 20, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("part"), TEXT("vehicle")}));
	Reg(MakeItem(TEXT("item.spark_plug"),   TEXT("Iridium Spark Plug"), TEXT("Long-life ignition plug pack."), ECountyItemCategory::Parts, 180, 250, 1100, 40, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("part"), TEXT("vehicle")}));
	Reg(MakeItem(TEXT("item.car_tire"),     TEXT("All-Season Tire"), TEXT("Standard radial passenger tire."), ECountyItemCategory::Parts, 9500, 24000, 11000, 2, true, false, 0, ECountyItemEquipSlot::Carry, 0.0f, nullptr, {TEXT("part"), TEXT("vehicle"), TEXT("heavy")}));

	// 5. Electronics (5 items)
	Reg(MakeItem(TEXT("item.obd_scanner"),  TEXT("OBD-II Scanner"),   TEXT("Handheld diagnostic code reader."), ECountyItemCategory::Electronics, 450, 800, 16500, 2, true, false, 0, ECountyItemEquipSlot::Tool, 0.0f, nullptr, {TEXT("electronics"), TEXT("mechanic")}));
	Reg(MakeItem(TEXT("item.circuit_board"),TEXT("Control PCB"),      TEXT("Programmable replacement controller board."), ECountyItemCategory::Electronics, 220, 450, 8400, 12, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("electronics"), TEXT("component")}));
	Reg(MakeItem(TEXT("item.work_tablet"),  TEXT("POS Work Tablet"),  TEXT("Ruggedized tablet for inventory and billing."), ECountyItemCategory::Electronics, 680, 900, 32000, 2, true, false, 0, ECountyItemEquipSlot::Accessory, 0.0f, nullptr, {TEXT("electronics"), TEXT("business")}));
	Reg(MakeItem(TEXT("item.smart_lock"),   TEXT("Smart Deadbolt"),   TEXT("Keypad door lock module for properties."), ECountyItemCategory::Electronics, 1100, 1400, 15000, 4, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("electronics"), TEXT("security")}));
	Reg(MakeItem(TEXT("item.security_cam"), TEXT("Exterior Camera"),  TEXT("Weatherproof HD security camera kit."), ECountyItemCategory::Electronics, 950, 1500, 13500, 6, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("electronics"), TEXT("security")}));

	// 6. Apparel (6 items)
	Reg(MakeItem(TEXT("item.denim_jacket"), TEXT("Denim Work Jacket"), TEXT("Durable everyday county jacket."), ECountyItemCategory::Apparel, 900, 2500, 6500, 1, true, false, 0, ECountyItemEquipSlot::Torso, 0.25f, nullptr, {TEXT("apparel"), TEXT("outerwear")}));
	Reg(MakeItem(TEXT("item.winter_parka"), TEXT("Insulated Parka"),   TEXT("Heavy-duty cold-weather coat."), ECountyItemCategory::Apparel, 1600, 4500, 14500, 1, true, false, 0, ECountyItemEquipSlot::Torso, 0.55f, nullptr, {TEXT("apparel"), TEXT("winter")}));
	Reg(MakeItem(TEXT("item.work_boots"),   TEXT("Leather Work Boots"),TEXT("Sturdy ankle-support boots for all terrain."), ECountyItemCategory::Apparel, 1400, 3000, 9200, 1, true, false, 0, ECountyItemEquipSlot::Feet, 0.15f, nullptr, {TEXT("apparel"), TEXT("footwear")}));
	Reg(MakeItem(TEXT("item.chef_apron"),   TEXT("Canvas Chef Apron"), TEXT("Heavy cotton kitchen apron with pockets."), ECountyItemCategory::Apparel, 420, 1000, 2800, 2, true, false, 0, ECountyItemEquipSlot::Legs, 0.05f, nullptr, {TEXT("apparel"), TEXT("culinary")}));
	Reg(MakeItem(TEXT("item.dress_suit"),   TEXT("Tailored Suit"),     TEXT("Pressed two-piece suit for court or sales."), ECountyItemCategory::Apparel, 1200, 3500, 26000, 1, true, false, 0, ECountyItemEquipSlot::Torso, 0.18f, nullptr, {TEXT("apparel"), TEXT("formal")}));
	Reg(MakeItem(TEXT("item.wool_beanie"),  TEXT("Knit Wool Beanie"),  TEXT("Warm cuffed cap for frosty mornings."), ECountyItemCategory::Apparel, 160, 400, 1800, 4, true, false, 0, ECountyItemEquipSlot::Head, 0.20f, nullptr, {TEXT("apparel"), TEXT("winter")}));

	// 7. RawMaterials (9 items) - CAT-02 aligned
	Reg(MakeItem(TEXT("item.lumber"),     TEXT("Lumber Board"),    TEXT("Unfinished kiln-dried framing board."), ECountyItemCategory::RawMaterials, 3000, 6000, 1500, 40, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("raw"), TEXT("construction")}));
	Reg(MakeItem(TEXT("item.cut_board"),  TEXT("Cut Board"),       TEXT("Dimensioned board ready for assembly."), ECountyItemCategory::RawMaterials, 1400, 2800, 2200, 40, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("raw"), TEXT("assembly")}));
	Reg(MakeItem(TEXT("item.fasteners"),  TEXT("Fasteners Pack"),  TEXT("Assorted bolts, screws, and wood nails."), ECountyItemCategory::RawMaterials, 500, 600, 500, 100, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("raw"), TEXT("assembly")}));
	Reg(MakeItem(TEXT("item.steel"),      TEXT("Steel Stock"),     TEXT("Structural steel bar for fabrication."), ECountyItemCategory::RawMaterials, 4500, 3000, 2500, 40, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("raw"), TEXT("metal")}));
	Reg(MakeItem(TEXT("item.concrete"),   TEXT("Concrete Block"),  TEXT("Cured foundation masonry block."), ECountyItemCategory::RawMaterials, 10000, 5000, 1200, 40, false, false, 0, ECountyItemEquipSlot::Carry, 0.0f, nullptr, {TEXT("raw"), TEXT("construction"), TEXT("heavy")}));
	Reg(MakeItem(TEXT("item.glass"),      TEXT("Glass Panel"),     TEXT("Tempered glazing pane for windows."), ECountyItemCategory::RawMaterials, 3500, 4000, 1800, 20, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("raw"), TEXT("construction")}));
	Reg(MakeItem(TEXT("item.packaging"),  TEXT("Packaging Carton"),TEXT("Folded corrugated shipping carton."), ECountyItemCategory::RawMaterials, 250, 800, 200, 100, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("raw"), TEXT("logistics")}));
	Reg(MakeItem(TEXT("item.salvage"),    TEXT("Salvage Scrap"),   TEXT("Mixed recyclable hardware and alloy bits."), ECountyItemCategory::RawMaterials, 1500, 2000, 400, 40, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("raw"), TEXT("recycle")}));
	Reg(MakeItem(TEXT("item.fuel_bulk"),  TEXT("Bulk Fuel (L)"),   TEXT("Tank-only liquid fuel unit (cannot enter backpack)."), ECountyItemCategory::RawMaterials, 750, 1000, 1000, 1000, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("raw"), TEXT("fuel")}, true, false));
	// Also textiles/detergent/office supplies
	Reg(MakeItem(TEXT("item.fabric_bolt"), TEXT("Heavy Fabric Bolt"),TEXT("Woven cotton duck cloth for tailoring."), ECountyItemCategory::RawMaterials, 1200, 2600, 1600, 20, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("raw"), TEXT("tailor")}));
	Reg(MakeItem(TEXT("item.detergent"),   TEXT("Laundry Detergent"),TEXT("Commercial soap pack for washers."), ECountyItemCategory::RawMaterials, 800, 1000, 300, 50, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("raw"), TEXT("laundry")}));
	Reg(MakeItem(TEXT("item.office_supply"),TEXT("Office Supplies"), TEXT("Paper ream, ink, and folders."), ECountyItemCategory::RawMaterials, 500, 1000, 500, 50, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("raw"), TEXT("office")}));

	// 8. FarmProduce (5 items)
	Reg(MakeItem(TEXT("item.raw_food"),   TEXT("Raw Produce Crate"),TEXT("Fresh farm harvest ready for packing or cooking."), ECountyItemCategory::FarmProduce, 1000, 2000, 400, 20, false, true, OneDaySec * 5, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("farm"), TEXT("perishable")}));
	Reg(MakeItem(TEXT("item.seed_food"),  TEXT("Crop Seed Pack"),   TEXT("Certified lawful vegetable seed packet."), ECountyItemCategory::FarmProduce, 150, 250, 200, 100, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("farm"), TEXT("seed")}));
	Reg(MakeItem(TEXT("item.apple"),      TEXT("Orchard Apple"),    TEXT("Crisp locally picked red apple."), ECountyItemCategory::FarmProduce, 180, 220, 150, 30, false, true, OneDaySec * 8, ECountyItemEquipSlot::QuickSlot, 0.0f, TEXT("consume.apple"), {TEXT("farm"), TEXT("fruit")}));
	Reg(MakeItem(TEXT("item.berries"),    TEXT("Fresh Berry Flat"), TEXT("Wild hillside blueberries and blackberries."), ECountyItemCategory::FarmProduce, 400, 650, 650, 20, false, true, OneDaySec * 3, ECountyItemEquipSlot::None, 0.0f, TEXT("consume.apple"), {TEXT("farm"), TEXT("fruit")}));
	Reg(MakeItem(TEXT("item.wheat_bundle"),TEXT("Wheat Sheaf"),     TEXT("Dry golden wheat bundle for milling."), ECountyItemCategory::FarmProduce, 1200, 2400, 320, 30, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("farm"), TEXT("grain")}));

	// 9. Medical (5 items)
	Reg(MakeItem(TEXT("item.medical_supply"),TEXT("Medical Supply"),TEXT("Clinic-grade abstract medical treatment pack."), ECountyItemCategory::Medical, 500, 1000, 1500, 30, false, false, 0, ECountyItemEquipSlot::None, 0.0f, TEXT("consume.bandage"), {TEXT("medical"), TEXT("clinic")}));
	Reg(MakeItem(TEXT("item.medkit"),        TEXT("First Aid Kit"), TEXT("Comprehensive personal injury care kit."), ECountyItemCategory::Medical, 950, 1500, 4800, 4, false, false, 0, ECountyItemEquipSlot::QuickSlot, 0.0f, TEXT("consume.medkit"), {TEXT("medical"), TEXT("healing")}));
	Reg(MakeItem(TEXT("item.pain_reliever"), TEXT("Pain Reliever"), TEXT("Standard over-the-counter comfort tablets."), ECountyItemCategory::Medical, 120, 180, 900, 16, false, false, 0, ECountyItemEquipSlot::QuickSlot, 0.0f, TEXT("consume.pain_relief"), {TEXT("medical"), TEXT("otc")}));
	Reg(MakeItem(TEXT("item.heat_pack"),     TEXT("Thermal Heat Pack"), TEXT("Disposable pocket warmer for winter shifts."), ECountyItemCategory::Medical, 200, 220, 650, 12, false, false, 0, ECountyItemEquipSlot::QuickSlot, 0.0f, TEXT("consume.heat_pack"), {TEXT("medical"), TEXT("warmth")}));
	Reg(MakeItem(TEXT("item.ice_pack"),      TEXT("Cooling Gel Pack"),  TEXT("Reusable cold pack for hot weather relief."), ECountyItemCategory::Medical, 250, 260, 650, 12, false, false, 0, ECountyItemEquipSlot::QuickSlot, 0.0f, TEXT("consume.ice_pack"), {TEXT("medical"), TEXT("cooling")}));

	// 10. Furniture (4 items)
	Reg(MakeItem(TEXT("item.furniture"),     TEXT("Furniture Crate"),   TEXT("Flat-packed county furniture assembly crate."), ECountyItemCategory::Furniture, 30000, 150000, 35000, 4, false, false, 0, ECountyItemEquipSlot::Carry, 0.0f, nullptr, {TEXT("furniture"), TEXT("heavy")}));
	Reg(MakeItem(TEXT("item.decor"),         TEXT("Home Decor Piece"),  TEXT("Framed art or tabletop accent piece."), ECountyItemCategory::Furniture, 2000, 6000, 5000, 10, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("furniture"), TEXT("decor")}));
	Reg(MakeItem(TEXT("item.desk_lamp"),     TEXT("Brass Desk Lamp"),   TEXT("Warm task lamp for study or office desks."), ECountyItemCategory::Furniture, 1600, 3200, 4200, 6, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("furniture"), TEXT("lighting")}));
	Reg(MakeItem(TEXT("item.wood_chair"),    TEXT("Oak Dining Chair"),  TEXT("Hand-joined solid oak chair."), ECountyItemCategory::Furniture, 6500, 18000, 8800, 4, false, false, 0, ECountyItemEquipSlot::Carry, 0.0f, nullptr, {TEXT("furniture"), TEXT("seating")}));

	// 11. Collectibles (4 items)
	Reg(MakeItem(TEXT("item.vintage_coin"),  TEXT("1924 County Coin"),  TEXT("Rare mint silver commemorative coin."), ECountyItemCategory::Collectibles, 35, 25, 45000, 10, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("collectible"), TEXT("rare")}));
	Reg(MakeItem(TEXT("item.model_car"),     TEXT("Diecast Coupe"),     TEXT("Limited-run 1:18 dealership display car."), ECountyItemCategory::Collectibles, 620, 1400, 12000, 6, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("collectible"), TEXT("auto")}));
	Reg(MakeItem(TEXT("item.signed_poster"), TEXT("Signed Rally Poster"),TEXT("Framed Route 9 hillclimb poster."), ECountyItemCategory::Collectibles, 400, 2200, 18500, 4, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("collectible"), TEXT("decor")}));
	Reg(MakeItem(TEXT("item.county_pin"),    TEXT("Founders Lapel Pin"),TEXT("Enamel town hall centennial badge."), ECountyItemCategory::Collectibles, 20, 20, 7500, 10, false, false, 0, ECountyItemEquipSlot::Accessory, 0.0f, nullptr, {TEXT("collectible"), TEXT("civic")}));

	// 12. Documents (4 items)
	Reg(MakeItem(TEXT("item.property_deed"), TEXT("Property Deed"),     TEXT("Notarized county parcel ownership record."), ECountyItemCategory::Documents, 50, 80, 0, 1, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("document"), TEXT("legal")}));
	Reg(MakeItem(TEXT("item.biz_license"),   TEXT("Business License"),  TEXT("Issued commercial operating permit."), ECountyItemCategory::Documents, 50, 80, 15000, 1, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("document"), TEXT("permit")}));
	Reg(MakeItem(TEXT("item.vehicle_title"), TEXT("Vehicle Title"),     TEXT("Official pink slip registration document."), ECountyItemCategory::Documents, 40, 60, 0, 1, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("document"), TEXT("vehicle")}));
	Reg(MakeItem(TEXT("item.contract_folio"),TEXT("Contract Folio"),    TEXT("Bound set of signed business agreements."), ECountyItemCategory::Documents, 260, 450, 3500, 10, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("document"), TEXT("office")}));

	// 13. Keys (3 items)
	Reg(MakeItem(TEXT("item.house_key"),     TEXT("Residence Key"),     TEXT("Brass front-door key for a county home."), ECountyItemCategory::Keys, 30, 15, 1500, 1, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("key"), TEXT("home")}));
	Reg(MakeItem(TEXT("item.truck_key"),     TEXT("Truck Key Fob"),     TEXT("Transponder ignition fob for utility trucks."), ECountyItemCategory::Keys, 45, 25, 4500, 1, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("key"), TEXT("vehicle")}));
	Reg(MakeItem(TEXT("item.safe_key"),      TEXT("Master Safe Key"),   TEXT("Backup mechanical override key for safes."), ECountyItemCategory::Keys, 60, 30, 3000, 1, false, false, 0, ECountyItemEquipSlot::None, 0.0f, nullptr, {TEXT("key"), TEXT("security")}));

	// 14. SafetyGear (4 items) -> 75 total unique items!
	Reg(MakeItem(TEXT("item.hard_hat"),      TEXT("Safety Hard Hat"),   TEXT("ANSI-rated yellow jobsite helmet."), ECountyItemCategory::SafetyGear, 420, 2200, 3400, 1, true, false, 0, ECountyItemEquipSlot::Head, 0.05f, nullptr, {TEXT("safety"), TEXT("construction")}));
	Reg(MakeItem(TEXT("item.hivis_vest"),    TEXT("Hi-Vis Vest"),       TEXT("Reflective mesh vest for road and dock work."), ECountyItemCategory::SafetyGear, 250, 900, 2200, 2, true, false, 0, ECountyItemEquipSlot::Torso, 0.08f, nullptr, {TEXT("safety"), TEXT("logistics")}));
	Reg(MakeItem(TEXT("item.safety_goggles"),TEXT("Safety Goggles"),    TEXT("Anti-fog clear shop eye protection."), ECountyItemCategory::SafetyGear, 140, 350, 1900, 4, true, false, 0, ECountyItemEquipSlot::Accessory, 0.0f, nullptr, {TEXT("safety"), TEXT("shop")}));
	Reg(MakeItem(TEXT("item.work_gloves"),   TEXT("Leather Work Gloves"),TEXT("Abrasion-resistant utility gloves."), ECountyItemCategory::SafetyGear, 220, 450, 2400, 4, true, false, 0, ECountyItemEquipSlot::Accessory, 0.06f, nullptr, {TEXT("safety"), TEXT("shop")}));
}

// =============================================================================
// 38 Crafting & Prep Recipes across 6 Stations
// =============================================================================

void UCountyInventoryAndCraftingSubsystem::RegisterRecipeCatalog()
{
	RecipeCatalog.Reset();
	RecipeOrder.Reset();

	auto Reg = [this](const FCountyRecipeDef& Def)
	{
		RecipeCatalog.Add(Def.RecipeId, Def);
		RecipeOrder.Add(Def.RecipeId);
	};

	// --- 1. Workbench (8 recipes) ---
	Reg(MakeRecipe(TEXT("recipe.wb.cut_boards"),     TEXT("Cut Boards"),          TEXT("Mill raw lumber into dimensioned boards."), ECountyCraftStation::Workbench, ECountySkillType::Wrenching, 1, 30.0f, 12, TEXT("item.power_drill"), 60, {{TEXT("item.lumber"), 1}}, {{TEXT("item.cut_board"), 2}}));
	Reg(MakeRecipe(TEXT("recipe.wb.furniture"),      TEXT("Furniture Crate"),     TEXT("Assemble a boxed furniture crate."), ECountyCraftStation::Workbench, ECountySkillType::Wrenching, 4, 120.0f, 45, TEXT("item.power_drill"), 120, {{TEXT("item.cut_board"), 4}, {TEXT("item.fasteners"), 1}, {TEXT("item.packaging"), 1}}, {{TEXT("item.furniture"), 1}}));
	Reg(MakeRecipe(TEXT("recipe.wb.wood_chair"),     TEXT("Oak Dining Chair"),    TEXT("Join and finish a solid oak chair."), ECountyCraftStation::Workbench, ECountySkillType::Wrenching, 2, 75.0f, 28, TEXT("item.power_drill"), 90, {{TEXT("item.cut_board"), 2}, {TEXT("item.fasteners"), 1}}, {{TEXT("item.wood_chair"), 1}}));
	Reg(MakeRecipe(TEXT("recipe.wb.desk_lamp"),      TEXT("Brass Desk Lamp"),     TEXT("Wire and assemble a warm desk lamp."), ECountyCraftStation::Workbench, ECountySkillType::Wrenching, 3, 55.0f, 22, TEXT("item.soldering_iron"), 80, {{TEXT("item.steel"), 1}, {TEXT("item.glass"), 1}, {TEXT("item.fasteners"), 1}}, {{TEXT("item.desk_lamp"), 1}}));
	Reg(MakeRecipe(TEXT("recipe.wb.decor"),          TEXT("Framed Home Decor"),   TEXT("Craft a finished wall or tabletop decor piece."), ECountyCraftStation::Workbench, ECountySkillType::Wrenching, 2, 45.0f, 18, nullptr, 0, {{TEXT("item.cut_board"), 1}, {TEXT("item.glass"), 1}}, {{TEXT("item.decor"), 1}}));
	Reg(MakeRecipe(TEXT("recipe.wb.food_pack"),      TEXT("Packaged Groceries"),  TEXT("Box raw produce into retail-ready groceries."), ECountyCraftStation::Workbench, ECountySkillType::Farming, 1, 25.0f, 10, nullptr, 0, {{TEXT("item.raw_food"), 2}, {TEXT("item.packaging"), 1}}, {{TEXT("item.packaged_food"), 2}}));
	Reg(MakeRecipe(TEXT("recipe.wb.repair_kit"),     TEXT("Shop Repair Kit"),     TEXT("Bundle steel, fasteners, and salvage into a repair kit."), ECountyCraftStation::Workbench, ECountySkillType::Wrenching, 3, 40.0f, 20, TEXT("item.wrench_set"), 70, {{TEXT("item.steel"), 1}, {TEXT("item.fasteners"), 1}, {TEXT("item.salvage"), 1}}, {{TEXT("item.repair_kit"), 1}}));
	Reg(MakeRecipe(TEXT("recipe.wb.smart_lock"),     TEXT("Smart Deadbolt"),      TEXT("Assemble a keypad smart lock from steel and PCB."), ECountyCraftStation::Workbench, ECountySkillType::Wrenching, 8, 90.0f, 50, TEXT("item.soldering_iron"), 120, {{TEXT("item.steel"), 1}, {TEXT("item.circuit_board"), 1}, {TEXT("item.fasteners"), 1}}, {{TEXT("item.smart_lock"), 1}}));

	// --- 2. Kitchen (8 recipes) ---
	Reg(MakeRecipe(TEXT("recipe.kit.meal"),          TEXT("Hot Diner Meal"),      TEXT("Cook a hearty hot diner plate from raw food."), ECountyCraftStation::Kitchen, ECountySkillType::Culinary, 1, 40.0f, 18, TEXT("item.chef_knife"), 40, {{TEXT("item.raw_food"), 1}}, {{TEXT("item.meal"), 1}}));
	Reg(MakeRecipe(TEXT("recipe.kit.sandwich"),      TEXT("Deli Sandwich"),       TEXT("Assemble two quick sandwiches from bread and produce."), ECountyCraftStation::Kitchen, ECountySkillType::Culinary, 1, 20.0f, 10, TEXT("item.chef_knife"), 25, {{TEXT("item.bread_loaf"), 1}, {TEXT("item.raw_food"), 1}}, {{TEXT("item.sandwich"), 2}}));
	Reg(MakeRecipe(TEXT("recipe.kit.steak_plate"),   TEXT("Seared Steak Plate"),  TEXT("Prepare a high-value seared steak dinner."), ECountyCraftStation::Kitchen, ECountySkillType::Culinary, 5, 65.0f, 35, TEXT("item.chef_knife"), 60, {{TEXT("item.raw_food"), 2}, {TEXT("item.packaged_food"), 1}}, {{TEXT("item.steak_plate"), 1}}));
	Reg(MakeRecipe(TEXT("recipe.kit.bread_loaf"),    TEXT("Country Bread Loaf"),  TEXT("Bake two fresh loaves from milled flour and water."), ECountyCraftStation::Kitchen, ECountySkillType::Culinary, 2, 50.0f, 20, nullptr, 0, {{TEXT("item.flour_bag"), 1}, {TEXT("item.bottled_water"), 1}}, {{TEXT("item.bread_loaf"), 2}}));
	Reg(MakeRecipe(TEXT("recipe.kit.apple_pie"),     TEXT("Orchard Apple Pie"),   TEXT("Bake a golden spiced apple pie."), ECountyCraftStation::Kitchen, ECountySkillType::Culinary, 4, 70.0f, 30, TEXT("item.chef_knife"), 40, {{TEXT("item.apple"), 3}, {TEXT("item.flour_bag"), 1}}, {{TEXT("item.apple_pie"), 1}}));
	Reg(MakeRecipe(TEXT("recipe.kit.coffee"),        TEXT("Diner Coffee"),        TEXT("Brew a fresh insulated coffee cup."), ECountyCraftStation::Kitchen, ECountySkillType::Culinary, 1, 15.0f, 8, nullptr, 0, {{TEXT("item.bottled_water"), 1}, {TEXT("item.packaged_food"), 1}}, {{TEXT("item.coffee_cup"), 2}}));
	Reg(MakeRecipe(TEXT("recipe.kit.herbal_tea"),    TEXT("Herbal Tea"),          TEXT("Steep a calming chamomile blend."), ECountyCraftStation::Kitchen, ECountySkillType::Culinary, 1, 15.0f, 8, nullptr, 0, {{TEXT("item.bottled_water"), 1}, {TEXT("item.berries"), 1}}, {{TEXT("item.herbal_tea"), 2}}));
	Reg(MakeRecipe(TEXT("recipe.kit.meal_batch"),    TEXT("Family Meal Pack"),    TEXT("Prep three hot meals in a single kitchen run."), ECountyCraftStation::Kitchen, ECountySkillType::Culinary, 6, 95.0f, 45, TEXT("item.chef_knife"), 90, {{TEXT("item.raw_food"), 2}, {TEXT("item.flour_bag"), 1}, {TEXT("item.packaging"), 1}}, {{TEXT("item.meal"), 3}}));

	// --- 3. RepairBench (7 recipes) ---
	Reg(MakeRecipe(TEXT("recipe.rep.alternator"),    TEXT("Rebuild Alternator"),  TEXT("Refurbish a 12V alternator using salvage and parts."), ECountyCraftStation::RepairBench, ECountySkillType::Wrenching, 6, 85.0f, 45, TEXT("item.socket_set"), 110, {{TEXT("item.salvage"), 3}, {TEXT("item.steel"), 1}, {TEXT("item.circuit_board"), 1}}, {{TEXT("item.alternator"), 1}}));
	Reg(MakeRecipe(TEXT("recipe.rep.brake_pads"),    TEXT("Brake Pad Set"),       TEXT("Press and finish replacement ceramic pads."), ECountyCraftStation::RepairBench, ECountySkillType::Wrenching, 3, 45.0f, 22, TEXT("item.wrench_set"), 70, {{TEXT("item.salvage"), 2}, {TEXT("item.steel"), 1}}, {{TEXT("item.brake_pads"), 1}}));
	Reg(MakeRecipe(TEXT("recipe.rep.arcade_part"),   TEXT("Arcade Harness"),      TEXT("Solder and test a replacement arcade part."), ECountyCraftStation::RepairBench, ECountySkillType::Wrenching, 4, 40.0f, 24, TEXT("item.soldering_iron"), 85, {{TEXT("item.salvage"), 1}, {TEXT("item.fasteners"), 1}}, {{TEXT("item.arcade_part"), 1}}));
	Reg(MakeRecipe(TEXT("recipe.rep.circuit_board"), TEXT("Refurbish PCB"),       TEXT("Re-solder and verify a controller PCB."), ECountyCraftStation::RepairBench, ECountySkillType::Wrenching, 7, 70.0f, 42, TEXT("item.soldering_iron"), 120, {{TEXT("item.arcade_part"), 1}, {TEXT("item.salvage"), 2}}, {{TEXT("item.circuit_board"), 1}}));
	Reg(MakeRecipe(TEXT("recipe.rep.security_cam"),  TEXT("Security Camera Kit"), TEXT("Assemble weatherproof exterior camera housing."), ECountyCraftStation::RepairBench, ECountySkillType::Wrenching, 9, 80.0f, 52, TEXT("item.soldering_iron"), 100, {{TEXT("item.circuit_board"), 1}, {TEXT("item.glass"), 1}, {TEXT("item.steel"), 1}}, {{TEXT("item.security_cam"), 1}}));
	Reg(MakeRecipe(TEXT("recipe.rep.oil_filter"),    TEXT("Pack Oil Filters"),    TEXT("Refurbish and seal two oil filter canisters."), ECountyCraftStation::RepairBench, ECountySkillType::Wrenching, 2, 30.0f, 14, TEXT("item.wrench_set"), 40, {{TEXT("item.salvage"), 1}, {TEXT("item.packaging"), 1}}, {{TEXT("item.oil_filter"), 2}}));
	Reg(MakeRecipe(TEXT("recipe.rep.salvage_break"), TEXT("Reclaim Salvage"),     TEXT("Sort broken hardware into usable fasteners."), ECountyCraftStation::RepairBench, ECountySkillType::Wrenching, 1, 20.0f, 10, TEXT("item.wrench_set"), 40, {{TEXT("item.salvage"), 1}}, {{TEXT("item.fasteners"), 3}}));

	// --- 4. FarmPress (5 recipes) ---
	Reg(MakeRecipe(TEXT("recipe.fp.apple_cider"),    TEXT("Press Apple Cider"),   TEXT("Cold-press orchard apples into bottled cider."), ECountyCraftStation::FarmPress, ECountySkillType::Farming, 1, 45.0f, 20, nullptr, 0, {{TEXT("item.apple"), 4}}, {{TEXT("item.apple_cider"), 2}}));
	Reg(MakeRecipe(TEXT("recipe.fp.berry_jam"),      TEXT("Cook Berry Preserves"),TEXT("Seal fresh hillside berries into jam jars."), ECountyCraftStation::FarmPress, ECountySkillType::Farming, 2, 50.0f, 22, nullptr, 0, {{TEXT("item.berries"), 2}, {TEXT("item.packaging"), 1}}, {{TEXT("item.jam_jar"), 2}}));
	Reg(MakeRecipe(TEXT("recipe.fp.mill_flour"),     TEXT("Mill Baking Flour"),   TEXT("Stone-mill wheat sheaves into flour sacks."), ECountyCraftStation::FarmPress, ECountySkillType::Farming, 1, 35.0f, 16, nullptr, 0, {{TEXT("item.wheat_bundle"), 2}}, {{TEXT("item.flour_bag"), 2}}));
	Reg(MakeRecipe(TEXT("recipe.fp.seed_pack"),      TEXT("Dry Crop Seeds"),      TEXT("Clean and bag heirloom seed packets."), ECountyCraftStation::FarmPress, ECountySkillType::Farming, 3, 40.0f, 18, TEXT("item.pruning_shears"), 35, {{TEXT("item.raw_food"), 1}}, {{TEXT("item.seed_food"), 4}}));
	Reg(MakeRecipe(TEXT("recipe.fp.produce_crate"),  TEXT("Wash Produce Crate"),  TEXT("Clean and pack orchard fruit into a raw food crate."), ECountyCraftStation::FarmPress, ECountySkillType::Farming, 1, 30.0f, 14, TEXT("item.pruning_shears"), 25, {{TEXT("item.apple"), 3}, {TEXT("item.berries"), 1}}, {{TEXT("item.raw_food"), 2}}));

	// --- 5. SewingTable (5 recipes) ---
	Reg(MakeRecipe(TEXT("recipe.sew.chef_apron"),    TEXT("Tailor Chef Apron"),   TEXT("Cut and stitch a reinforced canvas apron."), ECountyCraftStation::SewingTable, ECountySkillType::Culinary, 2, 45.0f, 20, TEXT("item.sewing_kit"), 70, {{TEXT("item.fabric_bolt"), 1}}, {{TEXT("item.chef_apron"), 1}}));
	Reg(MakeRecipe(TEXT("recipe.sew.hivis_vest"),    TEXT("Stitch Hi-Vis Vest"),  TEXT("Assemble a reflective work safety vest."), ECountyCraftStation::SewingTable, ECountySkillType::Hospitality, 1, 35.0f, 16, TEXT("item.sewing_kit"), 60, {{TEXT("item.fabric_bolt"), 1}, {TEXT("item.packaging"), 1}}, {{TEXT("item.hivis_vest"), 1}}));
	Reg(MakeRecipe(TEXT("recipe.sew.wool_beanie"),   TEXT("Knit Wool Beanie"),    TEXT("Craft a warm cuffed winter hat."), ECountyCraftStation::SewingTable, ECountySkillType::Hospitality, 1, 30.0f, 14, TEXT("item.sewing_kit"), 50, {{TEXT("item.fabric_bolt"), 1}}, {{TEXT("item.wool_beanie"), 2}}));
	Reg(MakeRecipe(TEXT("recipe.sew.denim_jacket"),  TEXT("Sew Denim Jacket"),    TEXT("Construct a heavy-duty utility jacket."), ECountyCraftStation::SewingTable, ECountySkillType::Hospitality, 5, 75.0f, 36, TEXT("item.sewing_kit"), 100, {{TEXT("item.fabric_bolt"), 2}, {TEXT("item.fasteners"), 1}}, {{TEXT("item.denim_jacket"), 1}}));
	Reg(MakeRecipe(TEXT("recipe.sew.winter_parka"),  TEXT("Insulated Parka"),     TEXT("Tailor a lined winter parka for freezing shifts."), ECountyCraftStation::SewingTable, ECountySkillType::Hospitality, 8, 110.0f, 52, TEXT("item.sewing_kit"), 120, {{TEXT("item.fabric_bolt"), 3}, {TEXT("item.fasteners"), 1}}, {{TEXT("item.winter_parka"), 1}}));

	// --- 6. OfficeDesk (5 recipes) ---
	Reg(MakeRecipe(TEXT("recipe.off.contract_folio"),TEXT("Draft Contract Folio"),TEXT("Compile and bind a clean business contract folio."), ECountyCraftStation::OfficeDesk, ECountySkillType::Law, 2, 40.0f, 22, nullptr, 0, {{TEXT("item.office_supply"), 2}}, {{TEXT("item.contract_folio"), 1}}));
	Reg(MakeRecipe(TEXT("recipe.off.medkit"),        TEXT("Assemble First Aid Kit"),TEXT("Organize supplies into a field first aid kit."), ECountyCraftStation::OfficeDesk, ECountySkillType::Hospitality, 3, 45.0f, 24, nullptr, 0, {{TEXT("item.medical_supply"), 2}, {TEXT("item.packaging"), 1}}, {{TEXT("item.medkit"), 1}}));
	Reg(MakeRecipe(TEXT("recipe.off.biz_license"),   TEXT("Prepare License Packet"),TEXT("Prepare complete documentation for a business license."), ECountyCraftStation::OfficeDesk, ECountySkillType::Law, 5, 90.0f, 45, nullptr, 0, {{TEXT("item.office_supply"), 2}, {TEXT("item.contract_folio"), 1}}, {{TEXT("item.biz_license"), 1}}));
	Reg(MakeRecipe(TEXT("recipe.off.heat_pack"),     TEXT("Pack Thermal Warmers"),TEXT("Bundle two pocket heat packs for field crews."), ECountyCraftStation::OfficeDesk, ECountySkillType::Finance, 1, 25.0f, 12, nullptr, 0, {{TEXT("item.packaging"), 1}, {TEXT("item.office_supply"), 1}}, {{TEXT("item.heat_pack"), 2}}));
	Reg(MakeRecipe(TEXT("recipe.off.signed_poster"), TEXT("Frame Rally Poster"),  TEXT("Mount and seal a collectible display poster."), ECountyCraftStation::OfficeDesk, ECountySkillType::Sales, 4, 50.0f, 26, nullptr, 0, {{TEXT("item.glass"), 1}, {TEXT("item.office_supply"), 1}, {TEXT("item.decor"), 1}}, {{TEXT("item.signed_poster"), 1}}));
}

// =============================================================================
// Item Catalog Queries
// =============================================================================

bool UCountyInventoryAndCraftingSubsystem::GetItemDef(FName ItemId, FCountyItemDef& OutDef) const
{
	if (const FCountyItemDef* Found = ItemCatalog.Find(ItemId))
	{
		OutDef = *Found;
		return true;
	}
	return false;
}

bool UCountyInventoryAndCraftingSubsystem::HasItemDef(FName ItemId) const
{
	return ItemCatalog.Contains(ItemId);
}

TArray<FCountyItemDef> UCountyInventoryAndCraftingSubsystem::GetAllItemDefs() const
{
	TArray<FCountyItemDef> Result;
	Result.Reserve(ItemOrder.Num());
	for (const FName& Id : ItemOrder)
	{
		if (const FCountyItemDef* Found = ItemCatalog.Find(Id))
		{
			Result.Add(*Found);
		}
	}
	return Result;
}

TArray<FCountyItemDef> UCountyInventoryAndCraftingSubsystem::GetItemDefsByCategory(ECountyItemCategory Category) const
{
	TArray<FCountyItemDef> Result;
	for (const FName& Id : ItemOrder)
	{
		if (const FCountyItemDef* Found = ItemCatalog.Find(Id))
		{
			if (Found->Category == Category)
			{
				Result.Add(*Found);
			}
		}
	}
	return Result;
}

ECountyItemQualityTier UCountyInventoryAndCraftingSubsystem::ComputeQualityTier(int32 QualityBps)
{
	if (QualityBps >= 9500) return ECountyItemQualityTier::Masterwork;
	if (QualityBps >= 8300) return ECountyItemQualityTier::Fine;
	if (QualityBps >= 6500) return ECountyItemQualityTier::Good;
	if (QualityBps >= 3500) return ECountyItemQualityTier::Standard;
	return ECountyItemQualityTier::Scrap;
}

// =============================================================================
// Containers & Locks
// =============================================================================

FString UCountyInventoryAndCraftingSubsystem::HashPin(const FString& RawPin)
{
	if (RawPin.IsEmpty())
	{
		return FString();
	}
	const FString Salted = FString::Printf(TEXT("EC_SAFE_v1:%s"), *RawPin);
	return FMD5::HashAnsiString(*Salted);
}

bool UCountyInventoryAndCraftingSubsystem::RegisterContainer(const FCountyContainer& NewContainer)
{
	EnsureInitialized();
	if (NewContainer.ContainerId.IsNone())
	{
		return false;
	}
	Containers.Add(NewContainer.ContainerId, NewContainer);
	return true;
}

bool UCountyInventoryAndCraftingSubsystem::GetContainer(FName ContainerId, FCountyContainer& OutContainer) const
{
	if (const FCountyContainer* Found = Containers.Find(ContainerId))
	{
		OutContainer = *Found;
		return true;
	}
	return false;
}

TArray<FName> UCountyInventoryAndCraftingSubsystem::GetAllContainerIds() const
{
	TArray<FName> Keys;
	Containers.GetKeys(Keys);
	Keys.Sort([](const FName& A, const FName& B) { return A.LexicalLess(B); });
	return Keys;
}

bool UCountyInventoryAndCraftingSubsystem::CreateStandardContainer(FName ContainerId, ECountyContainerType Type, const FText& DisplayName, const FString& OptionalPin)
{
	if (ContainerId.IsNone())
	{
		return false;
	}
	FCountyContainer C;
	C.ContainerId = ContainerId;
	C.DisplayName = DisplayName;
	C.Type = Type;
	C.SpoilageRateMultiplier = 1.0f;

	switch (Type)
	{
	case ECountyContainerType::Backpack:
		C.MaxMassGrams = DefaultBackpackMassGrams;
		C.MaxVolumeMl = DefaultBackpackVolumeMl;
		C.MaxSlots = 24;
		break;
	case ECountyContainerType::Pockets:
		C.MaxMassGrams = 3000;
		C.MaxVolumeMl = 4000;
		C.MaxSlots = 6;
		break;
	case ECountyContainerType::VehicleTrunk:
		C.MaxMassGrams = 250000;
		C.MaxVolumeMl = 450000;
		C.MaxSlots = 40;
		break;
	case ECountyContainerType::HomeCloset:
		C.MaxMassGrams = 120000;
		C.MaxVolumeMl = 350000;
		C.MaxSlots = 48;
		break;
	case ECountyContainerType::BusinessStorage:
		C.MaxMassGrams = 500000;
		C.MaxVolumeMl = 1200000;
		C.MaxSlots = 96;
		break;
	case ECountyContainerType::Fridge:
		C.MaxMassGrams = 80000;
		C.MaxVolumeMl = 180000;
		C.MaxSlots = 32;
		C.SpoilageRateMultiplier = FridgeSpoilageRate; // 4x slower spoilage!
		break;
	case ECountyContainerType::Safe:
		C.MaxMassGrams = 40000;
		C.MaxVolumeMl = 60000;
		C.MaxSlots = 16;
		C.bLocked = !OptionalPin.IsEmpty();
		C.LockPinHash = HashPin(OptionalPin);
		break;
	default:
		break;
	}

	Containers.Add(ContainerId, C);
	return true;
}

bool UCountyInventoryAndCraftingSubsystem::SetContainerPin(FName ContainerId, const FString& NewPin, bool bLockNow)
{
	FCountyContainer* C = Containers.Find(ContainerId);
	if (!C)
	{
		return false;
	}
	C->LockPinHash = HashPin(NewPin);
	C->bLocked = bLockNow && !NewPin.IsEmpty();
	return true;
}

bool UCountyInventoryAndCraftingSubsystem::UnlockContainer(FName ContainerId, const FString& Pin)
{
	FCountyContainer* C = Containers.Find(ContainerId);
	if (!C)
	{
		return false;
	}
	if (!C->bLocked)
	{
		return true;
	}
	if (C->LockPinHash.IsEmpty() || C->LockPinHash.Equals(HashPin(Pin), ESearchCase::CaseSensitive))
	{
		C->bLocked = false;
		return true;
	}
	return false;
}

bool UCountyInventoryAndCraftingSubsystem::LockContainer(FName ContainerId)
{
	FCountyContainer* C = Containers.Find(ContainerId);
	if (!C)
	{
		return false;
	}
	C->bLocked = true;
	return true;
}

// =============================================================================
// Inventory Math & Stack Helpers
// =============================================================================

bool UCountyInventoryAndCraftingSubsystem::AreStacksCompatible(const FCountyItemInstance& A, const FCountyItemInstance& B, const FCountyItemDef& Def) const
{
	if (A.ItemId != B.ItemId)
	{
		return false;
	}
	if (A.ReservedQuantity > 0 || B.ReservedQuantity > 0)
	{
		return false;
	}
	if (Def.StackLimit <= 1)
	{
		return false;
	}
	if (A.QualityBps != B.QualityBps)
	{
		return false;
	}
	if (Def.bHasDurability && A.DurabilityBps != B.DurabilityBps)
	{
		return false;
	}
	if (Def.bPerishable)
	{
		// Allow stacking perishables within a 6-hour shelf-life window.
		if (FMath::Abs(A.RemainingShelfLifeSeconds - B.RemainingShelfLifeSeconds) > 21600)
		{
			return false;
		}
	}
	return true;
}

bool UCountyInventoryAndCraftingSubsystem::CanFitItemDelta(const FCountyContainer& Container, const FCountyItemDef& Def, int32 Quantity, int32 QualityBps, int32 DurabilityBps, int64 ShelfLifeSec, bool bNeedsNewSlot) const
{
	if (Quantity <= 0)
	{
		return false;
	}

	if (Def.bTankOnly && (Container.Type == ECountyContainerType::Backpack || Container.Type == ECountyContainerType::Pockets || Container.Type == ECountyContainerType::Fridge))
	{
		return false;
	}

	const FCountyContainerEncumbranceReport Report = GetEncumbranceReport(Container.ContainerId);
	const int64 NewMass = static_cast<int64>(Report.UsedMassGrams) + static_cast<int64>(Def.MassGrams) * Quantity;
	const int64 NewVol  = static_cast<int64>(Report.UsedVolumeMl) + static_cast<int64>(Def.VolumeMl) * Quantity;
	if (NewMass > Container.MaxMassGrams || NewVol > Container.MaxVolumeMl)
	{
		return false;
	}

	if (bNeedsNewSlot)
	{
		// Estimate how many units can merge into existing compatible stacks.
		int32 Remaining = Quantity;
		FCountyItemInstance Probe;
		Probe.ItemId = Def.ItemId;
		Probe.QualityBps = QualityBps;
		Probe.DurabilityBps = DurabilityBps;
		Probe.RemainingShelfLifeSeconds = ShelfLifeSec;

		for (const FCountyItemInstance& Existing : Container.Items)
		{
			if (AreStacksCompatible(Existing, Probe, Def))
			{
				const int32 Space = FMath::Max(0, Def.StackLimit - Existing.Quantity);
				Remaining -= Space;
				if (Remaining <= 0)
				{
					return true;
				}
			}
		}

		const int32 SlotsNeeded = FMath::DivideAndRoundUp(Remaining, Def.StackLimit);
		if (Container.Items.Num() + SlotsNeeded > Container.MaxSlots)
		{
			return false;
		}
	}

	return true;
}

int32 UCountyInventoryAndCraftingSubsystem::CountUnreservedInContainer(const FCountyContainer& Container, FName ItemId) const
{
	int32 Total = 0;
	for (const FCountyItemInstance& Inst : Container.Items)
	{
		if (Inst.ItemId == ItemId)
		{
			Total += Inst.GetAvailableQuantity();
		}
	}
	return Total;
}

void UCountyInventoryAndCraftingSubsystem::BroadcastContainerCount(FName ContainerId, FName ItemId)
{
	OnContainerChanged.Broadcast(ContainerId, ItemId, GetItemCount(ContainerId, ItemId, false));
}

// =============================================================================
// Add / Remove / Query
// =============================================================================

bool UCountyInventoryAndCraftingSubsystem::AddItem(FName ContainerId, FName ItemId, int32 Quantity, int32 QualityBps, int64& OutInstanceId, FString& OutFailureReason, int32 DurabilityBps)
{
	EnsureInitialized();
	OutInstanceId = 0;

	if (Quantity <= 0)
	{
		OutFailureReason = TEXT("Quantity must be greater than zero.");
		return false;
	}
	const FCountyItemDef* Def = ItemCatalog.Find(ItemId);
	if (!Def)
	{
		OutFailureReason = FString::Printf(TEXT("Unknown item ID '%s'."), *ItemId.ToString());
		return false;
	}
	FCountyContainer* Container = Containers.Find(ContainerId);
	if (!Container)
	{
		OutFailureReason = FString::Printf(TEXT("Container '%s' not found."), *ContainerId.ToString());
		return false;
	}
	if (Container->bLocked)
	{
		OutFailureReason = TEXT("Container is locked.");
		return false;
	}
	if (Def->bTankOnly && (Container->Type == ECountyContainerType::Backpack || Container->Type == ECountyContainerType::Pockets || Container->Type == ECountyContainerType::Fridge))
	{
		OutFailureReason = TEXT("Tank-only bulk item cannot enter personal storage.");
		return false;
	}

	const int32 CleanQuality = FMath::Clamp(QualityBps, 0, 10000);
	const int32 CleanDurability = Def->bHasDurability ? FMath::Clamp(DurabilityBps, 1, Def->MaxDurabilityBps) : 0;
	const int64 ShelfLife = Def->bPerishable ? Def->ShelfLifeSimSeconds : 0;

	if (!CanFitItemDelta(*Container, *Def, Quantity, CleanQuality, CleanDurability, ShelfLife, true))
	{
		OutFailureReason = TEXT("Insufficient mass, volume, or slot capacity in target container.");
		return false;
	}

	int32 Remaining = Quantity;
	FCountyItemInstance Probe;
	Probe.ItemId = ItemId;
	Probe.QualityBps = CleanQuality;
	Probe.DurabilityBps = CleanDurability;
	Probe.RemainingShelfLifeSeconds = ShelfLife;

	// First top up existing compatible stacks.
	for (FCountyItemInstance& Existing : Container->Items)
	{
		if (Remaining <= 0)
		{
			break;
		}
		if (AreStacksCompatible(Existing, Probe, *Def))
		{
			const int32 Space = FMath::Max(0, Def->StackLimit - Existing.Quantity);
			if (Space > 0)
			{
				const int32 Add = FMath::Min(Space, Remaining);
				Existing.Quantity += Add;
				Remaining -= Add;
				OutInstanceId = Existing.InstanceId;
			}
		}
	}

	// Create new stacks for remaining units.
	while (Remaining > 0)
	{
		const int32 StackQty = FMath::Min(Remaining, Def->StackLimit);
		FCountyItemInstance NewInst;
		NewInst.InstanceId = NextInstanceId++;
		NewInst.ItemId = ItemId;
		NewInst.Quantity = StackQty;
		NewInst.QualityBps = CleanQuality;
		NewInst.QualityTier = ComputeQualityTier(CleanQuality);
		NewInst.DurabilityBps = CleanDurability;
		NewInst.RemainingShelfLifeSeconds = ShelfLife;
		NewInst.AcquiredSimSeconds = TotalSimSeconds;
		Container->Items.Add(NewInst);
		OutInstanceId = NewInst.InstanceId;
		Remaining -= StackQty;
	}

	OutFailureReason.Reset();
	BroadcastContainerCount(ContainerId, ItemId);
	return true;
}

bool UCountyInventoryAndCraftingSubsystem::RemoveItemById(FName ContainerId, FName ItemId, int32 Quantity, FString& OutFailureReason)
{
	EnsureInitialized();
	if (Quantity <= 0)
	{
		OutFailureReason = TEXT("Quantity must be greater than zero.");
		return false;
	}
	FCountyContainer* Container = Containers.Find(ContainerId);
	if (!Container)
	{
		OutFailureReason = TEXT("Container not found.");
		return false;
	}
	if (Container->bLocked)
	{
		OutFailureReason = TEXT("Container is locked.");
		return false;
	}
	if (CountUnreservedInContainer(*Container, ItemId) < Quantity)
	{
		OutFailureReason = TEXT("Insufficient unreserved quantity in container.");
		return false;
	}

	int32 Remaining = Quantity;
	for (int32 i = Container->Items.Num() - 1; i >= 0 && Remaining > 0; --i)
	{
		FCountyItemInstance& Inst = Container->Items[i];
		if (Inst.ItemId != ItemId)
		{
			continue;
		}
		const int32 Avail = Inst.GetAvailableQuantity();
		if (Avail <= 0)
		{
			continue;
		}
		const int32 Take = FMath::Min(Avail, Remaining);
		Inst.Quantity -= Take;
		Remaining -= Take;
		if (Inst.Quantity <= 0)
		{
			Container->Items.RemoveAt(i);
		}
	}

	OutFailureReason.Reset();
	BroadcastContainerCount(ContainerId, ItemId);
	return true;
}

bool UCountyInventoryAndCraftingSubsystem::RemoveItemByInstance(FName ContainerId, int64 InstanceId, int32 Quantity, FString& OutFailureReason)
{
	EnsureInitialized();
	if (Quantity <= 0)
	{
		OutFailureReason = TEXT("Quantity must be greater than zero.");
		return false;
	}
	FCountyContainer* Container = Containers.Find(ContainerId);
	if (!Container)
	{
		OutFailureReason = TEXT("Container not found.");
		return false;
	}
	if (Container->bLocked)
	{
		OutFailureReason = TEXT("Container is locked.");
		return false;
	}

	for (int32 i = 0; i < Container->Items.Num(); ++i)
	{
		FCountyItemInstance& Inst = Container->Items[i];
		if (Inst.InstanceId == InstanceId)
		{
			if (Inst.GetAvailableQuantity() < Quantity)
			{
				OutFailureReason = TEXT("Insufficient unreserved quantity in stack.");
				return false;
			}
			const FName ItemId = Inst.ItemId;
			Inst.Quantity -= Quantity;
			if (Inst.Quantity <= 0)
			{
				Container->Items.RemoveAt(i);
			}
			OutFailureReason.Reset();
			BroadcastContainerCount(ContainerId, ItemId);
			return true;
		}
	}

	OutFailureReason = TEXT("Item instance not found in container.");
	return false;
}

int32 UCountyInventoryAndCraftingSubsystem::GetItemCount(FName ContainerId, FName ItemId, bool bUnreservedOnly) const
{
	const FCountyContainer* Container = Containers.Find(ContainerId);
	if (!Container)
	{
		return 0;
	}
	int32 Total = 0;
	for (const FCountyItemInstance& Inst : Container->Items)
	{
		if (Inst.ItemId == ItemId)
		{
			Total += bUnreservedOnly ? Inst.GetAvailableQuantity() : Inst.Quantity;
		}
	}
	return Total;
}

int64 UCountyInventoryAndCraftingSubsystem::ComputeContainerValueCents(FName ContainerId) const
{
	const FCountyContainer* Container = Containers.Find(ContainerId);
	if (!Container)
	{
		return 0;
	}
	int64 Total = 0;
	for (const FCountyItemInstance& Inst : Container->Items)
	{
		if (const FCountyItemDef* Def = ItemCatalog.Find(Inst.ItemId))
		{
			const double QualityFactor = 0.70 + (static_cast<double>(Inst.QualityBps) / 10000.0) * 0.65;
			Total += FMath::RoundToInt64(static_cast<double>(Def->BasePriceCents) * Inst.Quantity * QualityFactor);
		}
	}
	return Total;
}

// =============================================================================
// Atomic Transfer, Split, Merge, Compact
// =============================================================================

FCountyContainerTransferResult UCountyInventoryAndCraftingSubsystem::TransferItemAtomic(FName SourceContainerId, int64 SourceInstanceId, FName DestContainerId, int32 Quantity)
{
	EnsureInitialized();
	FCountyContainerTransferResult Result;

	if (Quantity <= 0)
	{
		Result.FailureReason = TEXT("Transfer quantity must be positive.");
		return Result;
	}
	if (SourceContainerId == DestContainerId)
	{
		Result.FailureReason = TEXT("Source and destination containers are identical.");
		return Result;
	}

	FCountyContainer* Source = Containers.Find(SourceContainerId);
	FCountyContainer* Dest = Containers.Find(DestContainerId);
	if (!Source || !Dest)
	{
		Result.FailureReason = TEXT("Source or destination container not found.");
		return Result;
	}
	if (Source->bLocked)
	{
		Result.FailureReason = TEXT("Source container is locked.");
		return Result;
	}
	if (Dest->bLocked)
	{
		Result.FailureReason = TEXT("Destination container is locked.");
		return Result;
	}

	int32 SourceIdx = INDEX_NONE;
	for (int32 i = 0; i < Source->Items.Num(); ++i)
	{
		if (Source->Items[i].InstanceId == SourceInstanceId)
		{
			SourceIdx = i;
			break;
		}
	}
	if (SourceIdx == INDEX_NONE)
	{
		Result.FailureReason = TEXT("Item instance not found in source container.");
		return Result;
	}

	const FCountyItemInstance Snapshot = Source->Items[SourceIdx];
	if (Snapshot.GetAvailableQuantity() < Quantity)
	{
		Result.FailureReason = TEXT("Not enough unreserved units in source stack.");
		return Result;
	}

	const FCountyItemDef* Def = ItemCatalog.Find(Snapshot.ItemId);
	if (!Def)
	{
		Result.FailureReason = TEXT("Unknown item definition.");
		return Result;
	}

	// Pre-validate capacity before mutating either container.
	if (!CanFitItemDelta(*Dest, *Def, Quantity, Snapshot.QualityBps, Snapshot.DurabilityBps, Snapshot.RemainingShelfLifeSeconds, true))
	{
		Result.FailureReason = TEXT("Destination container cannot fit transferred item.");
		return Result;
	}

	// Perform transfer atomically (rollback snapshot reserved in case of unexpected invariant error).
	const TArray<FCountyItemInstance> SourceBackup = Source->Items;
	const TArray<FCountyItemInstance> DestBackup = Dest->Items;

	int32 Remaining = Quantity;
	int64 DestInstId = 0;

	// Merge into compatible destination stacks first.
	for (FCountyItemInstance& DestInst : Dest->Items)
	{
		if (Remaining <= 0)
		{
			break;
		}
		if (AreStacksCompatible(DestInst, Snapshot, *Def))
		{
			const int32 Space = FMath::Max(0, Def->StackLimit - DestInst.Quantity);
			if (Space > 0)
			{
				const int32 Add = FMath::Min(Space, Remaining);
				DestInst.Quantity += Add;
				Remaining -= Add;
				DestInstId = DestInst.InstanceId;
			}
		}
	}

	while (Remaining > 0)
	{
		const int32 Chunk = FMath::Min(Remaining, Def->StackLimit);
		FCountyItemInstance Moved = Snapshot;
		Moved.InstanceId = NextInstanceId++;
		Moved.Quantity = Chunk;
		Moved.ReservedQuantity = 0;
		Moved.ReservationTag = NAME_None;
		Dest->Items.Add(Moved);
		DestInstId = Moved.InstanceId;
		Remaining -= Chunk;
	}

	// Deduct from source.
	Source->Items[SourceIdx].Quantity -= Quantity;
	if (Source->Items[SourceIdx].Quantity <= 0)
	{
		Source->Items.RemoveAt(SourceIdx);
	}

	// Final invariant check (cannot drop or duplicate total qty).
	if (Remaining != 0)
	{
		Source->Items = SourceBackup;
		Dest->Items = DestBackup;
		Result.FailureReason = TEXT("Internal transfer invariant violation; rolled back.");
		return Result;
	}

	Result.bSuccess = true;
	Result.QuantityTransferred = Quantity;
	Result.DestinationInstanceId = DestInstId;
	BroadcastContainerCount(SourceContainerId, Snapshot.ItemId);
	BroadcastContainerCount(DestContainerId, Snapshot.ItemId);
	return Result;
}

bool UCountyInventoryAndCraftingSubsystem::SplitStack(FName ContainerId, int64 InstanceId, int32 SplitQuantity, int64& OutNewInstanceId, FString& OutFailureReason)
{
	EnsureInitialized();
	OutNewInstanceId = 0;

	FCountyContainer* C = Containers.Find(ContainerId);
	if (!C)
	{
		OutFailureReason = TEXT("Container not found.");
		return false;
	}
	if (C->bLocked)
	{
		OutFailureReason = TEXT("Container is locked.");
		return false;
	}
	if (C->Items.Num() >= C->MaxSlots)
	{
		OutFailureReason = TEXT("No free slot available to split stack.");
		return false;
	}

	for (FCountyItemInstance& Inst : C->Items)
	{
		if (Inst.InstanceId == InstanceId)
		{
			if (SplitQuantity <= 0 || SplitQuantity >= Inst.GetAvailableQuantity())
			{
				OutFailureReason = TEXT("Split quantity must leave at least 1 unit in original stack.");
				return false;
			}
			FCountyItemInstance NewInst = Inst;
			NewInst.InstanceId = NextInstanceId++;
			NewInst.Quantity = SplitQuantity;
			NewInst.ReservedQuantity = 0;
			NewInst.ReservationTag = NAME_None;
			Inst.Quantity -= SplitQuantity;
			C->Items.Add(NewInst);
			OutNewInstanceId = NewInst.InstanceId;
			OutFailureReason.Reset();
			return true;
		}
	}

	OutFailureReason = TEXT("Stack instance not found.");
	return false;
}

bool UCountyInventoryAndCraftingSubsystem::MergeStacks(FName ContainerId, int64 SourceInstanceId, int64 DestInstanceId, FString& OutFailureReason)
{
	EnsureInitialized();
	if (SourceInstanceId == DestInstanceId)
	{
		OutFailureReason = TEXT("Cannot merge a stack with itself.");
		return false;
	}
	FCountyContainer* C = Containers.Find(ContainerId);
	if (!C)
	{
		OutFailureReason = TEXT("Container not found.");
		return false;
	}
	if (C->bLocked)
	{
		OutFailureReason = TEXT("Container is locked.");
		return false;
	}

	int32 SrcIdx = INDEX_NONE;
	int32 DstIdx = INDEX_NONE;
	for (int32 i = 0; i < C->Items.Num(); ++i)
	{
		if (C->Items[i].InstanceId == SourceInstanceId) SrcIdx = i;
		if (C->Items[i].InstanceId == DestInstanceId) DstIdx = i;
	}
	if (SrcIdx == INDEX_NONE || DstIdx == INDEX_NONE)
	{
		OutFailureReason = TEXT("Source or destination stack not found.");
		return false;
	}

	const FCountyItemDef* Def = ItemCatalog.Find(C->Items[SrcIdx].ItemId);
	if (!Def || !AreStacksCompatible(C->Items[SrcIdx], C->Items[DstIdx], *Def))
	{
		OutFailureReason = TEXT("Stacks are incompatible for merging.");
		return false;
	}

	const int32 Space = FMath::Max(0, Def->StackLimit - C->Items[DstIdx].Quantity);
	if (Space <= 0)
	{
		OutFailureReason = TEXT("Destination stack is already full.");
		return false;
	}

	const int32 Move = FMath::Min(Space, C->Items[SrcIdx].Quantity);
	C->Items[DstIdx].Quantity += Move;
	C->Items[SrcIdx].Quantity -= Move;
	if (C->Items[SrcIdx].Quantity <= 0)
	{
		C->Items.RemoveAt(SrcIdx);
	}

	OutFailureReason.Reset();
	return true;
}

int32 UCountyInventoryAndCraftingSubsystem::CompactContainer(FName ContainerId)
{
	FCountyContainer* C = Containers.Find(ContainerId);
	if (!C || C->bLocked)
	{
		return 0;
	}

	int32 Merges = 0;
	for (int32 i = 0; i < C->Items.Num(); ++i)
	{
		const FCountyItemDef* Def = ItemCatalog.Find(C->Items[i].ItemId);
		if (!Def || Def->StackLimit <= 1)
		{
			continue;
		}
		for (int32 j = C->Items.Num() - 1; j > i; --j)
		{
			if (AreStacksCompatible(C->Items[i], C->Items[j], *Def))
			{
				const int32 Space = FMath::Max(0, Def->StackLimit - C->Items[i].Quantity);
				if (Space > 0)
				{
					const int32 Move = FMath::Min(Space, C->Items[j].Quantity);
					C->Items[i].Quantity += Move;
					C->Items[j].Quantity -= Move;
					++Merges;
					if (C->Items[j].Quantity <= 0)
					{
						C->Items.RemoveAt(j);
					}
				}
			}
		}
	}
	return Merges;
}

FCountyContainerEncumbranceReport UCountyInventoryAndCraftingSubsystem::GetEncumbranceReport(FName ContainerId, int32 BonusCarryGrams) const
{
	FCountyContainerEncumbranceReport R;
	const FCountyContainer* C = Containers.Find(ContainerId);
	if (!C)
	{
		return R;
	}

	R.MaxMassGrams = C->MaxMassGrams + FMath::Max(0, BonusCarryGrams);
	R.MaxVolumeMl = C->MaxVolumeMl;
	R.MaxSlots = C->MaxSlots;
	R.UsedSlots = C->Items.Num();

	int64 MassSum = 0;
	int64 VolSum = 0;
	for (const FCountyItemInstance& Inst : C->Items)
	{
		if (const FCountyItemDef* Def = ItemCatalog.Find(Inst.ItemId))
		{
			MassSum += static_cast<int64>(Def->MassGrams) * Inst.Quantity;
			VolSum += static_cast<int64>(Def->VolumeMl) * Inst.Quantity;
		}
	}
	R.UsedMassGrams = static_cast<int32>(FMath::Min<int64>(MassSum, INT32_MAX));
	R.UsedVolumeMl = static_cast<int32>(FMath::Min<int64>(VolSum, INT32_MAX));
	R.MassRatio = (R.MaxMassGrams > 0) ? static_cast<float>(R.UsedMassGrams) / static_cast<float>(R.MaxMassGrams) : 0.0f;
	R.VolumeRatio = (R.MaxVolumeMl > 0) ? static_cast<float>(R.UsedVolumeMl) / static_cast<float>(R.MaxVolumeMl) : 0.0f;

	const float PeakRatio = FMath::Max(R.MassRatio, R.VolumeRatio);
	if (PeakRatio > 1.25f)
	{
		R.State = ECountyEncumbranceState::Immobilized;
		R.MoveSpeedMultiplier = 0.25f;
		R.bCanSprint = false;
	}
	else if (PeakRatio > 1.00f)
	{
		R.State = ECountyEncumbranceState::OverEncumbered;
		R.MoveSpeedMultiplier = 0.55f;
		R.bCanSprint = false;
	}
	else if (PeakRatio > 0.75f)
	{
		R.State = ECountyEncumbranceState::Heavy;
		R.MoveSpeedMultiplier = 0.85f;
		R.bCanSprint = true;
	}
	else if (PeakRatio > 0.40f)
	{
		R.State = ECountyEncumbranceState::Normal;
		R.MoveSpeedMultiplier = 0.96f;
		R.bCanSprint = true;
	}
	else
	{
		R.State = ECountyEncumbranceState::Light;
		R.MoveSpeedMultiplier = 1.00f;
		R.bCanSprint = true;
	}
	return R;
}

// =============================================================================
// Reservations & Order Locking
// =============================================================================

bool UCountyInventoryAndCraftingSubsystem::ReserveItems(FName ContainerId, FName ItemId, int32 Quantity, FName ReservationTag, FString& OutFailureReason)
{
	EnsureInitialized();
	if (Quantity <= 0 || ReservationTag.IsNone())
	{
		OutFailureReason = TEXT("Valid positive quantity and reservation tag required.");
		return false;
	}
	FCountyContainer* C = Containers.Find(ContainerId);
	if (!C || C->bLocked)
	{
		OutFailureReason = TEXT("Container unavailable or locked.");
		return false;
	}
	if (CountUnreservedInContainer(*C, ItemId) < Quantity)
	{
		OutFailureReason = TEXT("Not enough unreserved units to lock.");
		return false;
	}

	int32 Remaining = Quantity;
	for (FCountyItemInstance& Inst : C->Items)
	{
		if (Remaining <= 0)
		{
			break;
		}
		if (Inst.ItemId != ItemId)
		{
			continue;
		}
		if (!Inst.ReservationTag.IsNone() && Inst.ReservationTag != ReservationTag)
		{
			continue;
		}
		const int32 Avail = Inst.GetAvailableQuantity();
		if (Avail <= 0)
		{
			continue;
		}
		const int32 Lock = FMath::Min(Avail, Remaining);
		Inst.ReservedQuantity += Lock;
		Inst.ReservationTag = ReservationTag;
		Remaining -= Lock;
	}

	if (Remaining > 0)
	{
		// Rare case where existing reservation tags prevented locking across mixed stacks; release cleanly.
		ReleaseReservation(ContainerId, ItemId, ReservationTag, Quantity - Remaining);
		OutFailureReason = TEXT("Could not acquire unified reservation across tagged stacks.");
		return false;
	}

	OutFailureReason.Reset();
	return true;
}

int32 UCountyInventoryAndCraftingSubsystem::ReleaseReservation(FName ContainerId, FName ItemId, FName ReservationTag, int32 Quantity)
{
	FCountyContainer* C = Containers.Find(ContainerId);
	if (!C)
	{
		return 0;
	}
	const bool bReleaseAll = (Quantity <= 0);
	int32 Remaining = Quantity;
	int32 Released = 0;

	for (FCountyItemInstance& Inst : C->Items)
	{
		if (Inst.ItemId != ItemId || Inst.ReservationTag != ReservationTag || Inst.ReservedQuantity <= 0)
		{
			continue;
		}
		const int32 Unlock = bReleaseAll ? Inst.ReservedQuantity : FMath::Min(Inst.ReservedQuantity, Remaining);
		Inst.ReservedQuantity -= Unlock;
		Released += Unlock;
		if (Inst.ReservedQuantity <= 0)
		{
			Inst.ReservedQuantity = 0;
			Inst.ReservationTag = NAME_None;
		}
		if (!bReleaseAll)
		{
			Remaining -= Unlock;
			if (Remaining <= 0)
			{
				break;
			}
		}
	}
	return Released;
}

bool UCountyInventoryAndCraftingSubsystem::CommitReservation(FName ContainerId, FName ItemId, FName ReservationTag, int32 Quantity, FString& OutFailureReason)
{
	if (Quantity <= 0)
	{
		OutFailureReason = TEXT("Quantity must be positive.");
		return false;
	}
	FCountyContainer* C = Containers.Find(ContainerId);
	if (!C)
	{
		OutFailureReason = TEXT("Container not found.");
		return false;
	}

	int32 AvailableReserved = 0;
	for (const FCountyItemInstance& Inst : C->Items)
	{
		if (Inst.ItemId == ItemId && Inst.ReservationTag == ReservationTag)
		{
			AvailableReserved += Inst.ReservedQuantity;
		}
	}
	if (AvailableReserved < Quantity)
	{
		OutFailureReason = TEXT("Insufficient reserved stock matching reservation tag.");
		return false;
	}

	int32 Remaining = Quantity;
	for (int32 i = C->Items.Num() - 1; i >= 0 && Remaining > 0; --i)
	{
		FCountyItemInstance& Inst = C->Items[i];
		if (Inst.ItemId != ItemId || Inst.ReservationTag != ReservationTag || Inst.ReservedQuantity <= 0)
		{
			continue;
		}
		const int32 Take = FMath::Min(Inst.ReservedQuantity, Remaining);
		Inst.ReservedQuantity -= Take;
		Inst.Quantity -= Take;
		Remaining -= Take;
		if (Inst.ReservedQuantity <= 0)
		{
			Inst.ReservationTag = NAME_None;
		}
		if (Inst.Quantity <= 0)
		{
			C->Items.RemoveAt(i);
		}
	}

	OutFailureReason.Reset();
	BroadcastContainerCount(ContainerId, ItemId);
	return true;
}

// =============================================================================
// Spoilage & Refrigeration
// =============================================================================

TArray<FCountyItemSpoilageEvent> UCountyInventoryAndCraftingSubsystem::TickSpoilage(int64 DeltaSimSeconds, float AmbientTempMultiplier)
{
	EnsureInitialized();
	TArray<FCountyItemSpoilageEvent> Events;
	if (DeltaSimSeconds <= 0)
	{
		return Events;
	}

	TotalSimSeconds += DeltaSimSeconds;
	const float TempMult = FMath::Clamp(AmbientTempMultiplier, 0.1f, 4.0f);

	for (TPair<FName, FCountyContainer>& Pair : Containers)
	{
		FCountyContainer& C = Pair.Value;
		const float EffectiveRate = FMath::Max(0.0f, C.SpoilageRateMultiplier) * TempMult;
		const int64 DecaySec = static_cast<int64>(FMath::RoundToInt(static_cast<double>(DeltaSimSeconds) * EffectiveRate));
		if (DecaySec <= 0)
		{
			continue;
		}

		for (int32 i = C.Items.Num() - 1; i >= 0; --i)
		{
			FCountyItemInstance& Inst = C.Items[i];
			const FCountyItemDef* Def = ItemCatalog.Find(Inst.ItemId);
			if (!Def || !Def->bPerishable)
			{
				continue;
			}

			Inst.RemainingShelfLifeSeconds -= DecaySec;
			if (Inst.RemainingShelfLifeSeconds <= 0)
			{
				Inst.RemainingShelfLifeSeconds = 0;

				FCountyItemSpoilageEvent Evt;
				Evt.ContainerId = Pair.Key;
				Evt.InstanceId = Inst.InstanceId;
				Evt.ItemId = Inst.ItemId;
				Evt.QuantityExpired = Inst.Quantity;
				Evt.bExpiredWhileReserved = (Inst.ReservedQuantity > 0);
				Evt.ReservationTag = Inst.ReservationTag;
				Events.Add(Evt);
				OnItemSpoiled.Broadcast(Evt);

				// Per CAT-02: never silently delete reserved stock; keep reserved portion flagged.
				if (Inst.ReservedQuantity > 0)
				{
					Inst.Quantity = Inst.ReservedQuantity;
					Inst.QualityBps = 0;
					Inst.QualityTier = ECountyItemQualityTier::Scrap;
				}
				else
				{
					const FName SpoiledId = Inst.ItemId;
					C.Items.RemoveAt(i);
					BroadcastContainerCount(Pair.Key, SpoiledId);
				}
			}
		}
	}
	return Events;
}

// =============================================================================
// Equipment, Durability & Repair
// =============================================================================

bool UCountyInventoryAndCraftingSubsystem::EquipItemFromContainer(FName ContainerId, int64 InstanceId, FString& OutFailureReason)
{
	EnsureInitialized();
	FCountyContainer* C = Containers.Find(ContainerId);
	if (!C || C->bLocked)
	{
		OutFailureReason = TEXT("Container unavailable or locked.");
		return false;
	}

	int32 FoundIdx = INDEX_NONE;
	for (int32 i = 0; i < C->Items.Num(); ++i)
	{
		if (C->Items[i].InstanceId == InstanceId)
		{
			FoundIdx = i;
			break;
		}
	}
	if (FoundIdx == INDEX_NONE)
	{
		OutFailureReason = TEXT("Item instance not found.");
		return false;
	}

	const FCountyItemInstance SourceInst = C->Items[FoundIdx];
	if (SourceInst.ReservedQuantity > 0)
	{
		OutFailureReason = TEXT("Cannot equip a reserved item.");
		return false;
	}

	const FCountyItemDef* Def = ItemCatalog.Find(SourceInst.ItemId);
	if (!Def || Def->EquipSlot == ECountyItemEquipSlot::None)
	{
		OutFailureReason = TEXT("Item cannot be equipped.");
		return false;
	}

	// Swap out any existing item in that slot back into the container.
	if (const FCountyItemInstance* Existing = EquippedItems.Find(Def->EquipSlot))
	{
		const FCountyItemInstance Prev = *Existing;
		if (C->Items.Num() >= C->MaxSlots && SourceInst.Quantity > 1)
		{
			OutFailureReason = TEXT("No free slot to return previously equipped item.");
			return false;
		}
		EquippedItems.Remove(Def->EquipSlot);
		C->Items.Add(Prev);
	}

	FCountyItemInstance EquipCopy = SourceInst;
	EquipCopy.Quantity = 1;
	EquippedItems.Add(Def->EquipSlot, EquipCopy);

	C->Items[FoundIdx].Quantity -= 1;
	if (C->Items[FoundIdx].Quantity <= 0)
	{
		C->Items.RemoveAt(FoundIdx);
	}

	OutFailureReason.Reset();
	BroadcastContainerCount(ContainerId, SourceInst.ItemId);
	return true;
}

bool UCountyInventoryAndCraftingSubsystem::UnequipToContainer(ECountyItemEquipSlot Slot, FName DestContainerId, FString& OutFailureReason)
{
	const FCountyItemInstance* Existing = EquippedItems.Find(Slot);
	if (!Existing)
	{
		OutFailureReason = TEXT("No item equipped in that slot.");
		return false;
	}
	FCountyContainer* Dest = Containers.Find(DestContainerId);
	if (!Dest || Dest->bLocked)
	{
		OutFailureReason = TEXT("Destination container unavailable or locked.");
		return false;
	}
	const FCountyItemDef* Def = ItemCatalog.Find(Existing->ItemId);
	if (!Def || !CanFitItemDelta(*Dest, *Def, 1, Existing->QualityBps, Existing->DurabilityBps, Existing->RemainingShelfLifeSeconds, true))
	{
		OutFailureReason = TEXT("Destination container cannot fit unequipped item.");
		return false;
	}

	Dest->Items.Add(*Existing);
	const FName ItemId = Existing->ItemId;
	EquippedItems.Remove(Slot);
	OutFailureReason.Reset();
	BroadcastContainerCount(DestContainerId, ItemId);
	return true;
}

bool UCountyInventoryAndCraftingSubsystem::GetEquippedItem(ECountyItemEquipSlot Slot, FCountyItemInstance& OutItem) const
{
	if (const FCountyItemInstance* Found = EquippedItems.Find(Slot))
	{
		OutItem = *Found;
		return true;
	}
	return false;
}

float UCountyInventoryAndCraftingSubsystem::GetTotalEquippedWarmthRating() const
{
	float Sum = 0.0f;
	for (const TPair<ECountyItemEquipSlot, FCountyItemInstance>& Pair : EquippedItems)
	{
		if (const FCountyItemDef* Def = ItemCatalog.Find(Pair.Value.ItemId))
		{
			Sum += Def->WarmthRating;
		}
	}
	return FMath::Clamp(Sum, 0.0f, 1.0f);
}

bool UCountyInventoryAndCraftingSubsystem::DamageEquippedDurability(ECountyItemEquipSlot Slot, int32 DamageBps)
{
	if (DamageBps <= 0)
	{
		return false;
	}
	FCountyItemInstance* Equipped = EquippedItems.Find(Slot);
	if (!Equipped)
	{
		return false;
	}
	const FCountyItemDef* Def = ItemCatalog.Find(Equipped->ItemId);
	if (!Def || !Def->bHasDurability)
	{
		return false;
	}
	Equipped->DurabilityBps = FMath::Max(0, Equipped->DurabilityBps - DamageBps);
	return true;
}

FCountyItemRepairResult UCountyInventoryAndCraftingSubsystem::RepairItemInContainer(FName ContainerId, int64 InstanceId, bool bConsumeRepairKit, int32 SkillLevel, int32 PerkRepairBonusBps)
{
	EnsureInitialized();
	FCountyItemRepairResult R;

	FCountyContainer* C = Containers.Find(ContainerId);
	if (!C || C->bLocked)
	{
		R.Message = TEXT("Container unavailable or locked.");
		return R;
	}

	FCountyItemInstance* Target = nullptr;
	for (FCountyItemInstance& Inst : C->Items)
	{
		if (Inst.InstanceId == InstanceId)
		{
			Target = &Inst;
			break;
		}
	}
	if (!Target)
	{
		R.Message = TEXT("Item instance not found.");
		return R;
	}
	const FCountyItemDef* Def = ItemCatalog.Find(Target->ItemId);
	if (!Def || !Def->bHasDurability)
	{
		R.Message = TEXT("Item does not use durability.");
		return R;
	}
	if (Target->DurabilityBps >= Def->MaxDurabilityBps)
	{
		R.Message = TEXT("Item is already at full durability.");
		return R;
	}

	R.DurabilityBeforeBps = Target->DurabilityBps;

	// Base repair restores 2500..6500 bps scaled by Wrenching skill & perk bonus (aligned with CAT-04).
	const int32 BaseRestore = bConsumeRepairKit ? 2500 : 4500;
	const int32 SkillBonus = (FMath::Clamp(SkillLevel, 1, 20) - 1) * 150;
	const int32 TotalRestore = BaseRestore + SkillBonus + FMath::Max(0, PerkRepairBonusBps);

	if (bConsumeRepairKit)
	{
		FString RemoveErr;
		if (!RemoveItemById(ContainerId, TEXT("item.repair_kit"), 1, RemoveErr))
		{
			R.Message = TEXT("Repair kit required in container.");
			return R;
		}
		R.ServiceFeeCents = 0;
	}
	else
	{
		const int32 MissingBps = Def->MaxDurabilityBps - Target->DurabilityBps;
		R.ServiceFeeCents = FMath::Max<int64>(500, static_cast<int64>(MissingBps) * 2); // EC 5..200 bench fee
	}

	Target->DurabilityBps = FMath::Min(Def->MaxDurabilityBps, Target->DurabilityBps + TotalRestore);
	R.DurabilityAfterBps = Target->DurabilityBps;
	R.bSuccess = true;
	R.Message = bConsumeRepairKit ? TEXT("Repaired using Repair Kit.") : TEXT("Repaired at service bench.");
	return R;
}

// =============================================================================
// Crafting & Prep Engine
// =============================================================================

bool UCountyInventoryAndCraftingSubsystem::GetRecipeDef(FName RecipeId, FCountyRecipeDef& OutDef) const
{
	if (const FCountyRecipeDef* Found = RecipeCatalog.Find(RecipeId))
	{
		OutDef = *Found;
		return true;
	}
	return false;
}

TArray<FCountyRecipeDef> UCountyInventoryAndCraftingSubsystem::GetAllRecipeDefs() const
{
	TArray<FCountyRecipeDef> Result;
	Result.Reserve(RecipeOrder.Num());
	for (const FName& Id : RecipeOrder)
	{
		if (const FCountyRecipeDef* Found = RecipeCatalog.Find(Id))
		{
			Result.Add(*Found);
		}
	}
	return Result;
}

TArray<FCountyRecipeDef> UCountyInventoryAndCraftingSubsystem::GetRecipesForStation(ECountyCraftStation Station) const
{
	TArray<FCountyRecipeDef> Result;
	for (const FName& Id : RecipeOrder)
	{
		if (const FCountyRecipeDef* Found = RecipeCatalog.Find(Id))
		{
			if (Found->Station == Station)
			{
				Result.Add(*Found);
			}
		}
	}
	return Result;
}

int32 UCountyInventoryAndCraftingSubsystem::ComputeCraftedQualityBps(int32 SkillLevel, int32 StationTier, int32 PerkQualityBonusBps)
{
	const int32 ClampedSkill = FMath::Clamp(SkillLevel, 1, 20);
	const int32 ClampedTier = FMath::Clamp(StationTier, 1, 4);
	// Baseline level 1 tier 1 = 5000 bps (Standard); max level 20 tier 4 + perks -> up to 10000 (Masterwork).
	const int32 SkillTerm = (ClampedSkill - 1) * 185;
	const int32 TierTerm = (ClampedTier - 1) * 400;
	return FMath::Clamp(5000 + SkillTerm + TierTerm + FMath::Max(0, PerkQualityBonusBps), 3500, 10000);
}

bool UCountyInventoryAndCraftingSubsystem::HasRequiredToolAvailable(const FCountyContainer& Source, FName ToolItemId) const
{
	if (ToolItemId.IsNone())
	{
		return true;
	}
	if (const FCountyItemInstance* Equipped = EquippedItems.Find(ECountyItemEquipSlot::Tool))
	{
		if (Equipped->ItemId == ToolItemId)
		{
			const FCountyItemDef* Def = ItemCatalog.Find(ToolItemId);
			if (!Def || !Def->bHasDurability || Equipped->DurabilityBps > 0)
			{
				return true;
			}
		}
	}
	for (const FCountyItemInstance& Inst : Source.Items)
	{
		if (Inst.ItemId == ToolItemId)
		{
			const FCountyItemDef* Def = ItemCatalog.Find(ToolItemId);
			if (!Def || !Def->bHasDurability || Inst.DurabilityBps > 0)
			{
				return true;
			}
		}
	}
	return false;
}

void UCountyInventoryAndCraftingSubsystem::ApplyToolWear(FCountyContainer& Source, FName ToolItemId, int32 WearBps)
{
	if (ToolItemId.IsNone() || WearBps <= 0)
	{
		return;
	}
	if (FCountyItemInstance* Equipped = EquippedItems.Find(ECountyItemEquipSlot::Tool))
	{
		if (Equipped->ItemId == ToolItemId)
		{
			Equipped->DurabilityBps = FMath::Max(0, Equipped->DurabilityBps - WearBps);
			return;
		}
	}
	for (FCountyItemInstance& Inst : Source.Items)
	{
		if (Inst.ItemId == ToolItemId)
		{
			Inst.DurabilityBps = FMath::Max(0, Inst.DurabilityBps - WearBps);
			return;
		}
	}
}

bool UCountyInventoryAndCraftingSubsystem::CanCraftRecipe(FName RecipeId, int32 BatchCount, FName SourceContainerId, int32 SkillLevel, FString& OutFailureReason) const
{
	if (BatchCount <= 0)
	{
		OutFailureReason = TEXT("Batch count must be at least 1.");
		return false;
	}
	const FCountyRecipeDef* Recipe = RecipeCatalog.Find(RecipeId);
	if (!Recipe)
	{
		OutFailureReason = TEXT("Recipe not found.");
		return false;
	}
	if (SkillLevel < Recipe->RequiredSkillLevel)
	{
		OutFailureReason = FString::Printf(TEXT("Requires skill level %d."), Recipe->RequiredSkillLevel);
		return false;
	}
	const FCountyContainer* Source = Containers.Find(SourceContainerId);
	if (!Source || Source->bLocked)
	{
		OutFailureReason = TEXT("Source container unavailable or locked.");
		return false;
	}
	if (!HasRequiredToolAvailable(*Source, Recipe->RequiredToolItemId))
	{
		OutFailureReason = FString::Printf(TEXT("Missing usable required tool '%s'."), *Recipe->RequiredToolItemId.ToString());
		return false;
	}

	for (const FCountyRecipeItemAmount& Input : Recipe->Inputs)
	{
		const int32 Needed = Input.Quantity * BatchCount;
		const int32 Available = CountUnreservedInContainer(*Source, Input.ItemId);
		if (Available < Needed)
		{
			OutFailureReason = FString::Printf(TEXT("Need %d x '%s' (only %d available)."), Needed, *Input.ItemId.ToString(), Available);
			return false;
		}
	}

	OutFailureReason.Reset();
	return true;
}

bool UCountyInventoryAndCraftingSubsystem::QueueBatchCraft(FName RecipeId, int32 BatchCount, FName SourceContainerId, FName OutputContainerId, int32 SkillLevel, int32 StationTier, int32 PerkQualityBonusBps, int64& OutJobId, FString& OutFailureReason)
{
	EnsureInitialized();
	OutJobId = 0;

	if (!CanCraftRecipe(RecipeId, BatchCount, SourceContainerId, SkillLevel, OutFailureReason))
	{
		return false;
	}
	const FCountyContainer* Output = Containers.Find(OutputContainerId);
	if (!Output || Output->bLocked)
	{
		OutFailureReason = TEXT("Output container unavailable or locked.");
		return false;
	}

	const FCountyRecipeDef* Recipe = RecipeCatalog.Find(RecipeId);
	const int64 JobId = NextJobId++;
	const FName ResTag = FName(*FString::Printf(TEXT("craft.job.%lld"), JobId));

	// Atomically reserve every required ingredient upfront; rollback on any failure.
	TArray<FCountyRecipeItemAmount> LockedSoFar;
	for (const FCountyRecipeItemAmount& Input : Recipe->Inputs)
	{
		FString ResErr;
		if (!ReserveItems(SourceContainerId, Input.ItemId, Input.Quantity * BatchCount, ResTag, ResErr))
		{
			for (const FCountyRecipeItemAmount& Prev : LockedSoFar)
			{
				ReleaseReservation(SourceContainerId, Prev.ItemId, ResTag, Prev.Quantity);
			}
			OutFailureReason = ResErr;
			return false;
		}
		FCountyRecipeItemAmount Locked;
		Locked.ItemId = Input.ItemId;
		Locked.Quantity = Input.Quantity * BatchCount;
		LockedSoFar.Add(Locked);
	}

	FCountyCraftingJob Job;
	Job.JobId = JobId;
	Job.RecipeId = RecipeId;
	Job.Station = Recipe->Station;
	Job.SourceContainerId = SourceContainerId;
	Job.OutputContainerId = OutputContainerId;
	Job.BatchTotal = BatchCount;
	Job.BatchCompleted = 0;
	// Skill slightly trims duration (capped at 20% reduction aligned with LIFE-05).
	const float SkillSpeedReduction = FMath::Clamp((FMath::Clamp(SkillLevel, 1, 20) - 1) * 0.0105f, 0.0f, 0.20f);
	Job.UnitDurationSeconds = FMath::Max(1.0f, Recipe->DurationSeconds * (1.0f - SkillSpeedReduction));
	Job.ElapsedUnitSeconds = 0.0f;
	Job.SkillLevelSnapshot = SkillLevel;
	Job.PerkQualityBonusBps = PerkQualityBonusBps;
	Job.StationTier = FMath::Clamp(StationTier, 1, 4);
	Job.Status = ECountyCraftJobStatus::Queued;
	Job.ReservedInputsPerUnit = Recipe->Inputs;
	Job.ReservationTag = ResTag;

	CraftQueue.Add(Job);
	OutJobId = JobId;
	OutFailureReason.Reset();
	return true;
}

bool UCountyInventoryAndCraftingSubsystem::SetCraftJobPaused(int64 JobId, bool bPaused)
{
	for (FCountyCraftingJob& Job : CraftQueue)
	{
		if (Job.JobId == JobId && (Job.Status == ECountyCraftJobStatus::Queued || Job.Status == ECountyCraftJobStatus::InProgress || Job.Status == ECountyCraftJobStatus::Paused))
		{
			Job.Status = bPaused ? ECountyCraftJobStatus::Paused : ECountyCraftJobStatus::Queued;
			return true;
		}
	}
	return false;
}

FCountyCraftingCancelReceipt UCountyInventoryAndCraftingSubsystem::CancelCraftJob(int64 JobId)
{
	EnsureInitialized();
	FCountyCraftingCancelReceipt Receipt;
	Receipt.JobId = JobId;

	for (FCountyCraftingJob& Job : CraftQueue)
	{
		if (Job.JobId != JobId)
		{
			continue;
		}
		if (Job.Status == ECountyCraftJobStatus::Completed || Job.Status == ECountyCraftJobStatus::Cancelled)
		{
			Receipt.Message = TEXT("Job is already finished or cancelled.");
			return Receipt;
		}

		const FCountyRecipeDef* Recipe = RecipeCatalog.Find(Job.RecipeId);
		const int32 RemainingUnits = FMath::Max(0, Job.BatchTotal - Job.BatchCompleted);
		const float ProgressFraction = (Job.UnitDurationSeconds > 0.0f) ? (Job.ElapsedUnitSeconds / Job.UnitDurationSeconds) : 0.0f;
		const bool bEarlyCancel = (ProgressFraction <= 0.25f);
		const float ActiveUnitRefund = bEarlyCancel ? 1.0f : (Recipe ? Recipe->LateCancelRefundRatio : 0.75f);

		Receipt.UnitsRefunded = RemainingUnits;
		Receipt.RefundRatioApplied = (RemainingUnits == 1) ? ActiveUnitRefund : (bEarlyCancel ? 1.0f : ActiveUnitRefund);

		for (const FCountyRecipeItemAmount& PerUnit : Job.ReservedInputsPerUnit)
		{
			const int32 TotalStillReserved = PerUnit.Quantity * RemainingUnits;
			if (TotalStillReserved <= 0)
			{
				continue;
			}
			const int32 UnstartedQty = PerUnit.Quantity * FMath::Max(0, RemainingUnits - 1);
			const int32 ActiveRefundQty = FMath::RoundToInt(static_cast<float>(PerUnit.Quantity) * ActiveUnitRefund);
			const int32 RefundQty = FMath::Clamp(UnstartedQty + ActiveRefundQty, 0, TotalStillReserved);
			const int32 ConsumedLossQty = TotalStillReserved - RefundQty;

			if (RefundQty > 0)
			{
				ReleaseReservation(Job.SourceContainerId, PerUnit.ItemId, Job.ReservationTag, RefundQty);
				FCountyRecipeItemAmount RefundEntry;
				RefundEntry.ItemId = PerUnit.ItemId;
				RefundEntry.Quantity = RefundQty;
				Receipt.ItemsRefunded.Add(RefundEntry);
			}
			if (ConsumedLossQty > 0)
			{
				FString CommitErr;
				CommitReservation(Job.SourceContainerId, PerUnit.ItemId, Job.ReservationTag, ConsumedLossQty, CommitErr);
			}
		}

		Job.Status = ECountyCraftJobStatus::Cancelled;
		Receipt.bSuccess = true;
		Receipt.Message = bEarlyCancel
			? TEXT("Job cancelled early: 100% of remaining reserved ingredients unlocked.")
			: TEXT("Job cancelled mid-craft: unstarted units refunded at 100%, active unit partially refunded.");
		return Receipt;
	}

	Receipt.Message = TEXT("Crafting job ID not found.");
	return Receipt;
}

TArray<int64> UCountyInventoryAndCraftingSubsystem::TickCraftingQueue(float DeltaSimSeconds)
{
	EnsureInitialized();
	TArray<int64> CompletedJobIds;
	if (DeltaSimSeconds <= 0.0f)
	{
		return CompletedJobIds;
	}

	// One active job per station simultaneously.
	TSet<ECountyCraftStation> BusyStations;

	for (FCountyCraftingJob& Job : CraftQueue)
	{
		if (Job.Status == ECountyCraftJobStatus::Completed || Job.Status == ECountyCraftJobStatus::Cancelled || Job.Status == ECountyCraftJobStatus::Paused)
		{
			continue;
		}
		if (BusyStations.Contains(Job.Station))
		{
			continue;
		}
		BusyStations.Add(Job.Station);
		Job.Status = ECountyCraftJobStatus::InProgress;

		const FCountyRecipeDef* Recipe = RecipeCatalog.Find(Job.RecipeId);
		if (!Recipe)
		{
			Job.Status = ECountyCraftJobStatus::Cancelled;
			continue;
		}

		Job.ElapsedUnitSeconds += DeltaSimSeconds;
		while (Job.BatchCompleted < Job.BatchTotal && Job.ElapsedUnitSeconds >= Job.UnitDurationSeconds)
		{
			Job.ElapsedUnitSeconds -= Job.UnitDurationSeconds;

			// Commit one unit of reserved inputs.
			for (const FCountyRecipeItemAmount& Input : Job.ReservedInputsPerUnit)
			{
				FString Err;
				CommitReservation(Job.SourceContainerId, Input.ItemId, Job.ReservationTag, Input.Quantity, Err);
			}

			// Deposit outputs into output container at computed quality.
			const int32 QualityBps = ComputeCraftedQualityBps(Job.SkillLevelSnapshot, Job.StationTier, Job.PerkQualityBonusBps);
			for (const FCountyRecipeItemAmount& Output : Recipe->Outputs)
			{
				int64 OutInstId = 0;
				FString AddErr;
				AddItem(Job.OutputContainerId, Output.ItemId, Output.Quantity, QualityBps, OutInstId, AddErr);
			}

			if (FCountyContainer* Source = Containers.Find(Job.SourceContainerId))
			{
				ApplyToolWear(*Source, Recipe->RequiredToolItemId, Recipe->ToolWearBpsPerUnit);
			}

			Job.BatchCompleted += 1;
			OnCraftJobCompleted.Broadcast(Job.JobId, Job.RecipeId, QualityBps);
		}

		if (Job.BatchCompleted >= Job.BatchTotal)
		{
			Job.Status = ECountyCraftJobStatus::Completed;
			Job.ElapsedUnitSeconds = 0.0f;
			CompletedJobIds.Add(Job.JobId);
		}
	}

	return CompletedJobIds;
}

bool UCountyInventoryAndCraftingSubsystem::GetCraftJob(int64 JobId, FCountyCraftingJob& OutJob) const
{
	for (const FCountyCraftingJob& Job : CraftQueue)
	{
		if (Job.JobId == JobId)
		{
			OutJob = Job;
			return true;
		}
	}
	return false;
}

// =============================================================================
// Snapshot Export / Import
// =============================================================================

FCountyInventorySnapshot UCountyInventoryAndCraftingSubsystem::ExportSnapshot() const
{
	FCountyInventorySnapshot Snap;
	Containers.GenerateValueArray(Snap.Containers);
	EquippedItems.GenerateValueArray(Snap.EquippedItems);
	Snap.CraftQueue = CraftQueue;
	Snap.NextInstanceId = NextInstanceId;
	Snap.NextJobId = NextJobId;
	Snap.TotalSimSeconds = TotalSimSeconds;
	return Snap;
}

void UCountyInventoryAndCraftingSubsystem::ImportSnapshot(const FCountyInventorySnapshot& Snapshot)
{
	EnsureInitialized();
	Containers.Reset();
	for (const FCountyContainer& C : Snapshot.Containers)
	{
		Containers.Add(C.ContainerId, C);
	}
	EquippedItems.Reset();
	for (const FCountyItemInstance& E : Snapshot.EquippedItems)
	{
		if (const FCountyItemDef* Def = ItemCatalog.Find(E.ItemId))
		{
			if (Def->EquipSlot != ECountyItemEquipSlot::None)
			{
				EquippedItems.Add(Def->EquipSlot, E);
			}
		}
	}
	CraftQueue = Snapshot.CraftQueue;
	NextInstanceId = FMath::Max<int64>(1, Snapshot.NextInstanceId);
	NextJobId = FMath::Max<int64>(1, Snapshot.NextJobId);
	TotalSimSeconds = FMath::Max<int64>(0, Snapshot.TotalSimSeconds);
}
