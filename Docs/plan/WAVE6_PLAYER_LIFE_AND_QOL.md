# Wave 6 Pillar 3 — Personal Life, Progression, Inventory/Crafting & QoL Suite

## Overview

Wave 6 Pillar 3 adds three standalone, Blueprint-accessible `UGameInstanceSubsystem` modules exported with `TP_THIRDPERSON_API`, a headless automation test suite, and clean save-snapshot serialization structs. No existing source files were modified.

## New Source Files

| File | Primary Export / Role |
|---|---|
| `Source/TP_ThirdPerson/Lifecycle/CountyPlayerProgressionAndNeeds.h/.cpp` | `UCountyPlayerProgressionSubsystem` — 8 needs, 8 activity decay curves, 11 status effects, sleep/nap curve, clinic checkup reset, 10 skills (levels 1–20 + RPG synergies), 46 perks with respec, 36 achievements |
| `Source/TP_ThirdPerson/Construction/CountyInventoryAndCrafting.h/.cpp` | `UCountyInventoryAndCraftingSubsystem` — 80 items across 14 categories, 7 container archetypes (incl. Fridge 0.25x spoilage & PIN-locked Safe), atomic transfer, split/merge/compact, reservations, durability/repair, 38 crafting recipes across 6 stations |
| `Source/TP_ThirdPerson/Lifecycle/CountyQoLDirectorSubsystem.h/.cpp` | `UCountyQoLDirectorSubsystem` — GPS waypoints/route queue/favorites, toast bus (priority/dedupe/mute/history), contextual input hints (KBM & Gamepad across 8 contexts), accessibility & colorblind transforms, photo mode camera (8 filters), save slot metadata & autosave rotation |
| `Source/TP_ThirdPerson/Lifecycle/CountyPlayerLifeAndQoLTests.cpp` | `EnterpriseCounty.Wave6.Life.*` & `EnterpriseCounty.Wave6.QoL.*` automation tests |

## 1. `UCountyPlayerProgressionSubsystem`

- **Needs (`ECountyNeedType`, 0..100)**: `Hunger`, `Thirst`, `Energy`, `Hygiene`, `Stress` *(inverted: 0 = calm, 100 = maxed)*, `Fitness`, `Morale`, `Warmth`.
- **Activity Profiles (`ECountyNeedActivity`)**: `Idle`, `Walking`, `Sprinting`, `Working`, `Driving`, `Sleeping`, `Cooking`, `Combat`.
- **Status Effects (`ECountyNeedStatusEffect`)**: `WellFed`, `Caffeinated`, `Exhausted`, `Dehydrated`, `Stressed`, `WellRested`, `Focused`, `Injured`, `Cold`, `Overheated`, `Inspired`. Mutual exclusion enforced between `Cold`/`Overheated` and `Exhausted`/`WellRested`.
- **Sleep / Checkup**: `SimulateSleep(DurationHours, BedQualityTier)` grants full REM cycle recovery & `WellRested` at ≥6h. `PerformMedicalCheckup(AvailableCashCents, bHardshipWaiver)` enforces the EC 50 cap (`LIFE-04`), clears `Injured`, and sets cooldown.
- **10 Skills (`ECountySkillType`, Levels 1–20)**: `Driving`, `Wrenching`, `Sales`, `Culinary`, `Hospitality`, `Farming`, `Law`, `Rhetoric`, `Athletics`, `Finance`. Ranks: `Novice` (1–3), `Apprentice` (4–7), `Journeyman` (8–11), `Expert` (12–15), `Master` (16–19), `Grandmaster` (20). Each skill binds a Primary & Secondary RPG stat from `FCountyPlayerStatsRecord`. Global work duration reduction is hard-capped at `2000 bps` (20%, per `LIFE-05`).
- **46 Perks & Respec**: 4–5 tiered perks per skill + 4 cross-skill capstones, prerequisite validation, cached `FCountyPerkModifiers`, full or single-branch respec with fee calculation and cooldown.
- **36 Achievements**: Across `Career`, `Driving`, `Business`, `Social`, `Civic`, `Survival`, and `Dynasty`.
- **UI Events**: `OnNeedChanged`, `OnStatusEffectChanged`, `OnSkillLevelUp`, `OnPerkUnlocked`, `OnAchievementUnlocked`.

## 2. `UCountyInventoryAndCraftingSubsystem`

- **Item Catalog (80 items, 14 categories)**: `Food`, `Drink`, `Tools`, `Parts`, `Electronics`, `Apparel`, `RawMaterials`, `FarmProduce`, `Medical`, `Furniture`, `Collectibles`, `Documents`, `Keys`, `SafetyGear`. Aligned with `ITEM_CATALOG.md` CAT-02 canonical IDs (`item.raw_food`, `item.packaged_food`, `item.meal`, `item.lumber`, `item.cut_board`, `item.fasteners`, `item.furniture`, `item.repair_kit`, etc.). Bulk fuel (`item.fuel_bulk`) enforces `bTankOnly`.
- **Containers (7 archetypes)**:
  - `player.backpack`: 30 kg / 40 L / 24 slots (`LIFE-03`)
  - `player.pockets`: 3 kg / 4 L / 6 slots
  - `vehicle.trunk`: 250 kg / 450 L / 40 slots
  - `home.closet`: 120 kg / 350 L / 48 slots
  - `business.storage`: 500 kg / 1200 L / 96 slots
  - `home.fridge`: 80 kg / 180 L / 32 slots (**`SpoilageRateMultiplier = 0.25f`**)
  - `home.safe`: 40 kg / 60 L / 16 slots (**salted MD5 PIN lock**)
- **Core Operations**: `TransferItemAtomic`, `SplitStack`, `MergeStacks`, `CompactContainer`, `GetEncumbranceReport`, `ReserveItems`/`ReleaseReservation`/`CommitReservation`, `TickSpoilage` (flags reserved expired stock instead of silently deleting it), `EquipItemFromContainer`, `UnequipToContainer`, `RepairItemInContainer`.
- **Crafting & Prep (38 recipes, 6 stations)**: `Workbench` (8), `Kitchen` (8), `RepairBench` (7), `FarmPress` (5), `SewingTable` (5), `OfficeDesk` (5).
  - `QueueBatchCraft` atomically reserves all inputs upfront.
  - `TickCraftingQueue` runs one active job per station simultaneously, applies tool durability wear, and outputs items at `ComputeCraftedQualityBps(SkillLevel, StationTier, PerkQualityBonusBps)`.
  - `CancelCraftJob` refunds 100% of remaining units if cancelled at ≤25% progress of the active unit; otherwise 100% of unstarted units + recipe `LateCancelRefundRatio` on the active unit.
- **UI Events**: `OnContainerChanged`, `OnItemSpoiled`, `OnCraftJobCompleted`.

## 3. `UCountyQoLDirectorSubsystem`

- **GPS**: `AddOrUpdateWaypoint`, `CycleNextWaypoint`, `ComputeActiveNavReadout` (meters, compass bearing 0..360° with +Y = North, relative bearing, cardinal direction, ETA), `UpdateViewerPositionForArrival` (auto-clear), `PinFavoriteAsWaypoint`.
- **Toast Bus**: 7 categories (`Info`, `Success`, `Warning`, `Error`, `Mission`, `Money`, `Police`), max 4 visible + pending queue, priority sorting, deduplication window (default 3.0s, increments `RepeatCount`), 64-entry history log, per-category mute toggles (`Critical` bypasses mute).
- **Input Hints**: 8 contexts (`OnFoot`, `Driving`, `BuildMode`, `Dialogue`, `Shop`, `Combat`, `Court`, `Kitchen`), KBM + Gamepad glyph tags, dynamic priority sorting, hold-vs-toggle accessibility label adaptation in `FormatHintPrompt`.
- **Accessibility**: `Standard`, `HighVisibility`, `MotionSensitive`, `OneHandedFriendly`, `Custom` presets; `UI Scale` clamped 0.80–1.50 (`UX-03`); `HeadBobScale` default 0.0 (`LIFE-02`); LMS Daltonization approximation via `SimulateColorblindColor`; `ComputeContrastRatio` WCAG 2.1 helper.
- **Photo Mode**: Focal length 16–200mm (with 36mm horizontal FOV formula), aperture f/1.4–f/22 (with DoF scalar), exposure EV −4..+4, roll −45..+45°, 18m orbit radius clamp, 8 color grading presets (`Natural`, `GoldenHour`, `Noir`, `VintageFilm`, `CrispCinema`, `WarmAutumn`, `CoolTwilight`, `HighContrast`), rule-of-thirds grid, hide HUD, time freeze request.
- **Save Slot Metadata**: Sorted listing, `RegisterAutosaveAndRotate` (keeps newest `MaxAutosaves`), `FormatPlaytimeHHMMSS`, `FormatCurrencyEC`.
- **UI Events**: `OnWaypointChanged`, `OnWaypointArrived`, `OnToastPosted`, `OnAccessibilityChanged`, `OnPhotoModeToggled`.

## Automation Tests

All tests run headlessly via `NewObject<...>(GetTransientPackage())` + `EnsureInitialized()`:

- `EnterpriseCounty.Wave6.Life.NeedsDecayAndRecovery`
- `EnterpriseCounty.Wave6.Life.StatusEffectsAndBuffs`
- `EnterpriseCounty.Wave6.Life.SkillsXPCurveAndSynergy`
- `EnterpriseCounty.Wave6.Life.PerksUnlockModifiersAndRespec`
- `EnterpriseCounty.Wave6.Life.AchievementsMilestones`
- `EnterpriseCounty.Wave6.Life.InventoryCatalogAndEncumbrance`
- `EnterpriseCounty.Wave6.Life.AtomicTransferSplitMergeAndSafeLock`
- `EnterpriseCounty.Wave6.Life.FridgeSpoilageAndReservedStock`
- `EnterpriseCounty.Wave6.Life.EquipmentDurabilityAndRepair`
- `EnterpriseCounty.Wave6.Life.CraftingBatchQualityAndCancelRefund`
- `EnterpriseCounty.Wave6.QoL.GPSBearingETAAutoClearAndFavorites`
- `EnterpriseCounty.Wave6.QoL.ToastPriorityDedupeMuteAndHistory`
- `EnterpriseCounty.Wave6.QoL.AccessibilityPresetsAndColorblind`
- `EnterpriseCounty.Wave6.QoL.PhotoModeBoundsAndFilters`
