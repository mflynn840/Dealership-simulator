// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Lifecycle/CountyPlayerProgressionAndNeeds.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CountyInventoryAndCrafting.generated.h"

/** Static item catalog categories covering everyday, industrial, and county life items. */
UENUM(BlueprintType)
enum class ECountyItemCategory : uint8
{
	Food         UMETA(DisplayName = "Food"),
	Drink        UMETA(DisplayName = "Drink"),
	Tools        UMETA(DisplayName = "Tools"),
	Parts        UMETA(DisplayName = "Parts"),
	Electronics  UMETA(DisplayName = "Electronics"),
	Apparel      UMETA(DisplayName = "Apparel"),
	RawMaterials UMETA(DisplayName = "Raw Materials"),
	FarmProduce  UMETA(DisplayName = "Farm Produce"),
	Medical      UMETA(DisplayName = "Medical"),
	Furniture    UMETA(DisplayName = "Furniture"),
	Collectibles UMETA(DisplayName = "Collectibles"),
	Documents    UMETA(DisplayName = "Documents"),
	Keys         UMETA(DisplayName = "Keys"),
	SafetyGear   UMETA(DisplayName = "Safety Gear")
};

/** Discrete quality tier mapped from integer basis points (0..10000). */
UENUM(BlueprintType)
enum class ECountyItemQualityTier : uint8
{
	Scrap      UMETA(DisplayName = "Scrap"),      // 0..3499
	Standard   UMETA(DisplayName = "Standard"),   // 3500..6499
	Good       UMETA(DisplayName = "Good"),       // 6500..8299
	Fine       UMETA(DisplayName = "Fine"),       // 8300..9499
	Masterwork UMETA(DisplayName = "Masterwork")  // 9500..10000
};

/** Supported equipment slots aligned with PLAYER_LIFE_DESIGN.md LIFE-03. */
UENUM(BlueprintType)
enum class ECountyItemEquipSlot : uint8
{
	None      UMETA(DisplayName = "None"),
	Head      UMETA(DisplayName = "Head"),
	Torso     UMETA(DisplayName = "Torso"),
	Legs      UMETA(DisplayName = "Legs"),
	Feet      UMETA(DisplayName = "Feet"),
	Accessory UMETA(DisplayName = "Accessory"),
	Tool      UMETA(DisplayName = "Tool"),
	Carry     UMETA(DisplayName = "Carry"),
	QuickSlot UMETA(DisplayName = "Quick Slot")
};

/** Container archetypes with distinct capacity, refrigeration, and lock semantics. */
UENUM(BlueprintType)
enum class ECountyContainerType : uint8
{
	Backpack        UMETA(DisplayName = "Backpack"),
	Pockets         UMETA(DisplayName = "Pockets"),
	VehicleTrunk    UMETA(DisplayName = "Vehicle Trunk"),
	HomeCloset      UMETA(DisplayName = "Home Closet"),
	BusinessStorage UMETA(DisplayName = "Business Storage"),
	Fridge          UMETA(DisplayName = "Fridge"),
	Safe            UMETA(DisplayName = "Safe")
};

/** Encumbrance band derived from container mass and volume fill ratios. */
UENUM(BlueprintType)
enum class ECountyEncumbranceState : uint8
{
	Light          UMETA(DisplayName = "Light"),          // <= 40%
	Normal         UMETA(DisplayName = "Normal"),         // 40..75%
	Heavy          UMETA(DisplayName = "Heavy"),          // 75..100%
	OverEncumbered UMETA(DisplayName = "Over-Encumbered"),// 100..125%
	Immobilized    UMETA(DisplayName = "Immobilized")     // > 125%
};

/** Six crafting and preparation station types. */
UENUM(BlueprintType)
enum class ECountyCraftStation : uint8
{
	Workbench   UMETA(DisplayName = "Workbench"),
	Kitchen     UMETA(DisplayName = "Kitchen"),
	RepairBench UMETA(DisplayName = "Repair Bench"),
	FarmPress   UMETA(DisplayName = "Farm Press"),
	SewingTable UMETA(DisplayName = "Sewing Table"),
	OfficeDesk  UMETA(DisplayName = "Office Desk")
};

/** Status of an entry in the crafting queue. */
UENUM(BlueprintType)
enum class ECountyCraftJobStatus : uint8
{
	Queued    UMETA(DisplayName = "Queued"),
	InProgress UMETA(DisplayName = "In Progress"),
	Paused    UMETA(DisplayName = "Paused"),
	Completed UMETA(DisplayName = "Completed"),
	Cancelled UMETA(DisplayName = "Cancelled")
};

/** Static immutable item catalog definition (ITEM_CATALOG.md CAT-01/CAT-02 aligned). */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyItemDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
	FName ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
	ECountyItemCategory Category = ECountyItemCategory::RawMaterials;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
	TArray<FName> Tags;

	/** Mass per discrete base unit in integer grams. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
	int32 MassGrams = 500;

	/** Volume per discrete base unit in integer milliliters. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
	int32 VolumeMl = 1000;

	/** Reference unit price in exact integer cents (EC 1.00 = 100). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
	int64 BasePriceCents = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
	int32 StackLimit = 20;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
	bool bHasDurability = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
	int32 MaxDurabilityBps = 10000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
	bool bPerishable = false;

	/** Base shelf life at room temperature in simulated seconds (0 if non-perishable). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
	int64 ShelfLifeSimSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
	ECountyItemEquipSlot EquipSlot = ECountyItemEquipSlot::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
	ECountyItemQualityTier DefaultQualityTier = ECountyItemQualityTier::Standard;

	/** Warmth insulation contribution when equipped (0.0..0.6). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
	float WarmthRating = 0.0f;

	/** Optional consumable effect ID handled by UCountyPlayerProgressionSubsystem. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
	FName ConsumeEffectId;

	/** If true, item cannot be placed inside personal backpack/pockets (e.g. bulk fuel). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
	bool bTankOnly = false;

	/** If true, restricted or permit-gated item flagged for legal checks. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
	bool bLegalRestricted = false;
};

/** Runtime inventory stack / unique instance stored inside a container or equipment slot. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyItemInstance
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Inventory")
	int64 InstanceId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Inventory")
	FName ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Inventory")
	int32 Quantity = 1;

	/** Basis points 0..10000 (default 5000 Standard, crafted 3500..10000). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Inventory")
	int32 QualityBps = 5000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Inventory")
	ECountyItemQualityTier QualityTier = ECountyItemQualityTier::Standard;

	/** Remaining durability in basis points 0..10000 (only meaningful if bHasDurability). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Inventory")
	int32 DurabilityBps = 10000;

	/** Remaining simulated seconds until spoilage (only meaningful if bPerishable). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Inventory")
	int64 RemainingShelfLifeSeconds = 0;

	/** Quantity locked by active orders, jobs, or crafting queue reservations. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Inventory")
	int32 ReservedQuantity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Inventory")
	FName ReservationTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Inventory")
	int64 AcquiredSimSeconds = 0;

	int32 GetAvailableQuantity() const { return FMath::Max(0, Quantity - ReservedQuantity); }
};

/** Inventory container instance with physical limits, cold-storage modifier, and lock state. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyContainer
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	FName ContainerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	ECountyContainerType Type = ECountyContainerType::Backpack;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	int32 MaxMassGrams = 30000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	int32 MaxVolumeMl = 40000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	int32 MaxSlots = 24;

	/** Spoilage speed multiplier (Fridge = 0.25f slows spoilage 4x; ambient = 1.0f). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	float SpoilageRateMultiplier = 1.0f;

	/** If true, transfers and removals are rejected until unlocked with the matching PIN. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	bool bLocked = false;

	/** Optional owner key / PIN hash (stored internally as simple salted hash string). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	FString LockPinHash;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	TArray<FCountyItemInstance> Items;
};

/** Encumbrance diagnostic report for a container. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyContainerEncumbranceReport
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	int32 UsedMassGrams = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	int32 MaxMassGrams = 30000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	int32 UsedVolumeMl = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	int32 MaxVolumeMl = 40000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	int32 UsedSlots = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	int32 MaxSlots = 24;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	float MassRatio = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	float VolumeRatio = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	ECountyEncumbranceState State = ECountyEncumbranceState::Light;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	float MoveSpeedMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	bool bCanSprint = true;
};

/** Emitted when perishable items expire during a spoilage tick. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyItemSpoilageEvent
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	FName ContainerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	int64 InstanceId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	FName ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	int32 QuantityExpired = 0;

	/** True if expired stock was locked by a reservation (flagged instead of silently deleted). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	bool bExpiredWhileReserved = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	FName ReservationTag;
};

/** Result of an atomic item transfer operation. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyContainerTransferResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	bool bSuccess = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	int32 QuantityTransferred = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	int64 DestinationInstanceId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	FString FailureReason;
};

/** Result of an equipment repair attempt. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyItemRepairResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	bool bSuccess = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	int32 DurabilityBeforeBps = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	int32 DurabilityAfterBps = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	int64 ServiceFeeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Container")
	FString Message;
};

/** Recipe ingredient or output item entry. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyRecipeItemAmount
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	FName ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	int32 Quantity = 1;
};

/** Static crafting or prep recipe definition. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyRecipeDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	FName RecipeId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	ECountyCraftStation Station = ECountyCraftStation::Workbench;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	TArray<FCountyRecipeItemAmount> Inputs;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	TArray<FCountyRecipeItemAmount> Outputs;

	/** Optional tool item ID required (not consumed, takes optional durability wear). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	FName RequiredToolItemId;

	/** Durability wear in bps applied to the required tool per crafted unit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	int32 ToolWearBpsPerUnit = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	ECountySkillType GoverningSkill = ECountySkillType::Wrenching;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	int32 RequiredSkillLevel = 1;

	/** Base craft duration per unit in simulated seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	float DurationSeconds = 60.0f;

	/** Skill XP granted per completed unit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	int32 XpReward = 15;

	/** Fraction (0..1) of ingredients refunded if cancelled after 25% progress. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	float LateCancelRefundRatio = 0.75f;
};

/** Active or historical crafting job stored in the subsystem queue. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyCraftingJob
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	int64 JobId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	FName RecipeId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	ECountyCraftStation Station = ECountyCraftStation::Workbench;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	FName SourceContainerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	FName OutputContainerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	int32 BatchTotal = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	int32 BatchCompleted = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	float UnitDurationSeconds = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	float ElapsedUnitSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	int32 SkillLevelSnapshot = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	int32 PerkQualityBonusBps = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	int32 StationTier = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	ECountyCraftJobStatus Status = ECountyCraftJobStatus::Queued;

	/** Exact consumed/reserved input amounts recorded for deterministic cancel refunds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	TArray<FCountyRecipeItemAmount> ReservedInputsPerUnit;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	FName ReservationTag;
};

/** Receipt summarizing a cancel/refund outcome on a crafting job. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyCraftingCancelReceipt
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	bool bSuccess = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	int64 JobId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	int32 UnitsRefunded = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	float RefundRatioApplied = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	TArray<FCountyRecipeItemAmount> ItemsRefunded;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
	FString Message;
};

/** Snapshot of all containers, equipped slots, and active crafting queue. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyInventorySnapshot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Save")
	TArray<FCountyContainer> Containers;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Save")
	TArray<FCountyItemInstance> EquippedItems;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Save")
	TArray<FCountyCraftingJob> CraftQueue;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Save")
	int64 NextInstanceId = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Save")
	int64 NextJobId = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Save")
	int64 TotalSimSeconds = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnCountyContainerChanged, FName, ContainerId, FName, ItemId, int32, NewTotalQuantity);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCountyItemSpoiled, const FCountyItemSpoilageEvent&, Event);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnCountyCraftJobCompleted, int64, JobId, FName, RecipeId, int32, QualityBps);

/**
 * GameInstanceSubsystem owning:
 * - Static Item Catalog (80 items across 14 categories, CAT-01/CAT-02 aligned)
 * - Container & Inventory Engine (Backpack, Pockets, VehicleTrunk, HomeCloset, BusinessStorage, Fridge, Safe)
 *   with atomic transfers, stack split/merge, encumbrance, spoilage/fridge slowdown, durability/repair,
 *   PIN-locked safes, and order reservations
 * - Crafting & Prep Engine (38 recipes across 6 stations) with tool requirements, skill quality scaling,
 *   batch execution, crafting queue, and deterministic cancel/refund receipts.
 */
UCLASS()
class TP_THIRDPERSON_API UCountyInventoryAndCraftingSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr float FridgeSpoilageRate = 0.25f;
	static constexpr int32 DefaultBackpackMassGrams = 30000;  // 30 kg per LIFE-03/CAT-02
	static constexpr int32 DefaultBackpackVolumeMl = 40000;   // 40 L per LIFE-03/CAT-02

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Safe idempotent initializer usable directly in headless automation tests. */
	UFUNCTION(BlueprintCallable, Category="Inventory")
	void EnsureInitialized();

	// -------------------------------------------------------------------------
	// Delegates
	// -------------------------------------------------------------------------
	UPROPERTY(BlueprintAssignable, Category="Inventory|Events")
	FOnCountyContainerChanged OnContainerChanged;

	UPROPERTY(BlueprintAssignable, Category="Inventory|Events")
	FOnCountyItemSpoiled OnItemSpoiled;

	UPROPERTY(BlueprintAssignable, Category="Crafting|Events")
	FOnCountyCraftJobCompleted OnCraftJobCompleted;

	// -------------------------------------------------------------------------
	// Item Catalog
	// -------------------------------------------------------------------------
	UFUNCTION(BlueprintPure, Category="ItemCatalog")
	bool GetItemDef(FName ItemId, FCountyItemDef& OutDef) const;

	UFUNCTION(BlueprintPure, Category="ItemCatalog")
	bool HasItemDef(FName ItemId) const;

	UFUNCTION(BlueprintPure, Category="ItemCatalog")
	TArray<FCountyItemDef> GetAllItemDefs() const;

	UFUNCTION(BlueprintPure, Category="ItemCatalog")
	TArray<FCountyItemDef> GetItemDefsByCategory(ECountyItemCategory Category) const;

	UFUNCTION(BlueprintPure, Category="ItemCatalog")
	int32 GetItemCatalogCount() const { return ItemCatalog.Num(); }

	UFUNCTION(BlueprintPure, Category="ItemCatalog")
	static ECountyItemQualityTier ComputeQualityTier(int32 QualityBps);

	// -------------------------------------------------------------------------
	// Containers & Inventory Operations
	// -------------------------------------------------------------------------
	UFUNCTION(BlueprintCallable, Category="Container")
	bool RegisterContainer(const FCountyContainer& NewContainer);

	UFUNCTION(BlueprintPure, Category="Container")
	bool GetContainer(FName ContainerId, FCountyContainer& OutContainer) const;

	UFUNCTION(BlueprintPure, Category="Container")
	TArray<FName> GetAllContainerIds() const;

	/** Creates a standard pre-sized container matching the requested type archetype. */
	UFUNCTION(BlueprintCallable, Category="Container")
	bool CreateStandardContainer(FName ContainerId, ECountyContainerType Type, const FText& DisplayName, const FString& OptionalPin = TEXT(""));

	/** Locks or unlocks a Safe (or lockable container) using its PIN. */
	UFUNCTION(BlueprintCallable, Category="Container|Lock")
	bool SetContainerPin(FName ContainerId, const FString& NewPin, bool bLockNow);

	UFUNCTION(BlueprintCallable, Category="Container|Lock")
	bool UnlockContainer(FName ContainerId, const FString& Pin);

	UFUNCTION(BlueprintCallable, Category="Container|Lock")
	bool LockContainer(FName ContainerId);

	/** Adds items into a container respecting lock, tank-only, capacity, and stack merge rules. */
	UFUNCTION(BlueprintCallable, Category="Inventory")
	bool AddItem(FName ContainerId, FName ItemId, int32 Quantity, int32 QualityBps, int64& OutInstanceId, FString& OutFailureReason, int32 DurabilityBps = 10000);

	/** Removes unreserved units of an ItemId from a container (returns false if insufficient). */
	UFUNCTION(BlueprintCallable, Category="Inventory")
	bool RemoveItemById(FName ContainerId, FName ItemId, int32 Quantity, FString& OutFailureReason);

	/** Removes unreserved units from a specific stack instance. */
	UFUNCTION(BlueprintCallable, Category="Inventory")
	bool RemoveItemByInstance(FName ContainerId, int64 InstanceId, int32 Quantity, FString& OutFailureReason);

	/** Total quantity (including reserved) of an ItemId in a container. */
	UFUNCTION(BlueprintPure, Category="Inventory")
	int32 GetItemCount(FName ContainerId, FName ItemId, bool bUnreservedOnly = false) const;

	/** Total unreserved/all valuation of a container in exact integer cents. */
	UFUNCTION(BlueprintPure, Category="Inventory")
	int64 ComputeContainerValueCents(FName ContainerId) const;

	/**
	 * Atomically transfers Quantity units of an item instance from Source to Dest.
	 * Enforces lock checks, unreserved count, tank-only restriction, mass/volume limits,
	 * and rolls back safely on any error (never duplicates or drops items).
	 */
	UFUNCTION(BlueprintCallable, Category="Inventory")
	FCountyContainerTransferResult TransferItemAtomic(FName SourceContainerId, int64 SourceInstanceId, FName DestContainerId, int32 Quantity);

	/** Splits a stack into two stacks inside the same container. */
	UFUNCTION(BlueprintCallable, Category="Inventory")
	bool SplitStack(FName ContainerId, int64 InstanceId, int32 SplitQuantity, int64& OutNewInstanceId, FString& OutFailureReason);

	/** Merges SourceInstanceId into DestInstanceId when compatible. */
	UFUNCTION(BlueprintCallable, Category="Inventory")
	bool MergeStacks(FName ContainerId, int64 SourceInstanceId, int64 DestInstanceId, FString& OutFailureReason);

	/** Auto-merges all compatible stacks inside a container. */
	UFUNCTION(BlueprintCallable, Category="Inventory")
	int32 CompactContainer(FName ContainerId);

	/** Computes mass/volume/slot fill ratios and encumbrance speed multiplier. */
	UFUNCTION(BlueprintPure, Category="Container")
	FCountyContainerEncumbranceReport GetEncumbranceReport(FName ContainerId, int32 BonusCarryGrams = 0) const;

	/** Reserves unreserved units of an ItemId in a container under ReservationTag. */
	UFUNCTION(BlueprintCallable, Category="Inventory|Reservation")
	bool ReserveItems(FName ContainerId, FName ItemId, int32 Quantity, FName ReservationTag, FString& OutFailureReason);

	/** Releases units previously locked under ReservationTag. */
	UFUNCTION(BlueprintCallable, Category="Inventory|Reservation")
	int32 ReleaseReservation(FName ContainerId, FName ItemId, FName ReservationTag, int32 Quantity = 0);

	/** Consumes reserved units permanently (e.g. order dispatch or craft completion). */
	UFUNCTION(BlueprintCallable, Category="Inventory|Reservation")
	bool CommitReservation(FName ContainerId, FName ItemId, FName ReservationTag, int32 Quantity, FString& OutFailureReason);

	/**
	 * Advances perishability timers across all containers, applying each container's
	 * SpoilageRateMultiplier (e.g. Fridge = 0.25x). Emits events for expired lots and
	 * flags reserved stock rather than silently deleting it.
	 */
	UFUNCTION(BlueprintCallable, Category="Inventory|Spoilage")
	TArray<FCountyItemSpoilageEvent> TickSpoilage(int64 DeltaSimSeconds, float AmbientTempMultiplier = 1.0f);

	// -------------------------------------------------------------------------
	// Equipment, Durability & Repair
	// -------------------------------------------------------------------------
	UFUNCTION(BlueprintCallable, Category="Equipment")
	bool EquipItemFromContainer(FName ContainerId, int64 InstanceId, FString& OutFailureReason);

	UFUNCTION(BlueprintCallable, Category="Equipment")
	bool UnequipToContainer(ECountyItemEquipSlot Slot, FName DestContainerId, FString& OutFailureReason);

	UFUNCTION(BlueprintPure, Category="Equipment")
	bool GetEquippedItem(ECountyItemEquipSlot Slot, FCountyItemInstance& OutItem) const;

	UFUNCTION(BlueprintPure, Category="Equipment")
	float GetTotalEquippedWarmthRating() const;

	UFUNCTION(BlueprintCallable, Category="Equipment")
	bool DamageEquippedDurability(ECountyItemEquipSlot Slot, int32 DamageBps);

	/** Repairs an item inside a container (or equipped) using a repair_kit or paid bench service. */
	UFUNCTION(BlueprintCallable, Category="Equipment|Repair")
	FCountyItemRepairResult RepairItemInContainer(FName ContainerId, int64 InstanceId, bool bConsumeRepairKit, int32 SkillLevel = 1, int32 PerkRepairBonusBps = 0);

	// -------------------------------------------------------------------------
	// Crafting & Prep Engine (38 Recipes)
	// -------------------------------------------------------------------------
	UFUNCTION(BlueprintPure, Category="Crafting")
	bool GetRecipeDef(FName RecipeId, FCountyRecipeDef& OutDef) const;

	UFUNCTION(BlueprintPure, Category="Crafting")
	TArray<FCountyRecipeDef> GetAllRecipeDefs() const;

	UFUNCTION(BlueprintPure, Category="Crafting")
	TArray<FCountyRecipeDef> GetRecipesForStation(ECountyCraftStation Station) const;

	UFUNCTION(BlueprintPure, Category="Crafting")
	int32 GetRecipeCount() const { return RecipeCatalog.Num(); }

	/** Deterministic quality estimator combining skill level, RPG bonus, perk bonus, and station tier. */
	UFUNCTION(BlueprintPure, Category="Crafting")
	static int32 ComputeCraftedQualityBps(int32 SkillLevel, int32 StationTier, int32 PerkQualityBonusBps);

	/** Validates ingredients, tool requirement, skill level, and container locks without mutating state. */
	UFUNCTION(BlueprintPure, Category="Crafting")
	bool CanCraftRecipe(FName RecipeId, int32 BatchCount, FName SourceContainerId, int32 SkillLevel, FString& OutFailureReason) const;

	/** Enqueues a single or batch crafting job, reserving all required inputs atomically upfront. */
	UFUNCTION(BlueprintCallable, Category="Crafting")
	bool QueueBatchCraft(FName RecipeId, int32 BatchCount, FName SourceContainerId, FName OutputContainerId, int32 SkillLevel, int32 StationTier, int32 PerkQualityBonusBps, int64& OutJobId, FString& OutFailureReason);

	UFUNCTION(BlueprintCallable, Category="Crafting")
	bool SetCraftJobPaused(int64 JobId, bool bPaused);

	/** Cancels a queued or active job and refunds remaining units per recipe refund policy. */
	UFUNCTION(BlueprintCallable, Category="Crafting")
	FCountyCraftingCancelReceipt CancelCraftJob(int64 JobId);

	/** Advances active crafting jobs (one active job per station simultaneously). */
	UFUNCTION(BlueprintCallable, Category="Crafting")
	TArray<int64> TickCraftingQueue(float DeltaSimSeconds);

	UFUNCTION(BlueprintPure, Category="Crafting")
	const TArray<FCountyCraftingJob>& GetCraftQueue() const { return CraftQueue; }

	UFUNCTION(BlueprintPure, Category="Crafting")
	bool GetCraftJob(int64 JobId, FCountyCraftingJob& OutJob) const;

	// -------------------------------------------------------------------------
	// Snapshot Export / Import & Reset
	// -------------------------------------------------------------------------
	UFUNCTION(BlueprintPure, Category="Inventory|Save")
	FCountyInventorySnapshot ExportSnapshot() const;

	UFUNCTION(BlueprintCallable, Category="Inventory|Save")
	void ImportSnapshot(const FCountyInventorySnapshot& Snapshot);

	UFUNCTION(BlueprintCallable, Category="Inventory")
	void ResetRuntimeState();

private:
	void RegisterItemCatalog();
	void RegisterRecipeCatalog();
	void RegisterDefaultContainers();

	bool CanFitItemDelta(const FCountyContainer& Container, const FCountyItemDef& Def, int32 Quantity, int32 QualityBps, int32 DurabilityBps, int64 ShelfLifeSec, bool bNeedsNewSlot) const;
	bool AreStacksCompatible(const FCountyItemInstance& A, const FCountyItemInstance& B, const FCountyItemDef& Def) const;
	bool HasRequiredToolAvailable(const FCountyContainer& Source, FName ToolItemId) const;
	void ApplyToolWear(FCountyContainer& Source, FName ToolItemId, int32 WearBps);
	static FString HashPin(const FString& RawPin);
	int32 CountUnreservedInContainer(const FCountyContainer& Container, FName ItemId) const;
	void BroadcastContainerCount(FName ContainerId, FName ItemId);

	bool bInitialized = false;

	TMap<FName, FCountyItemDef> ItemCatalog;
	TArray<FName> ItemOrder;

	TMap<FName, FCountyRecipeDef> RecipeCatalog;
	TArray<FName> RecipeOrder;

	TMap<FName, FCountyContainer> Containers;
	TMap<ECountyItemEquipSlot, FCountyItemInstance> EquippedItems;
	TArray<FCountyCraftingJob> CraftQueue;

	int64 NextInstanceId = 1;
	int64 NextJobId = 1;
	int64 TotalSimSeconds = 0;
};
