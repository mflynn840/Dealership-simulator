---
noteId: "227ac590f1d711f18435fb84ebc98e6c"
tags: []

---

# Pine Ridge Motors — Progress Tracker

## Environment
- Unity Editor 6000.0.85f2 (Unity 6) installed via unity CLI.
- Project: URP blank template at repo root (Assets/, Packages/, ProjectSettings/).
- Packages: URP 17.0.4, Input System 1.20, uGUI 2.0, AI Navigation 2.0.15.

## Milestones
- [x] M0 Preproduction: environment + vertical slice spec (this repo, URP, Input System, JsonUtility saves, first-person + driving).
- [x] Create URP project + move into repo root.
- [x] M1 Foundation: bootstrap services, player controller, clock, save/load, inventory spawn, interaction, drivable car, notifications.
  - Fixed missing-script warnings: removed SimpleInteractable components from scene (interface-first file caused Unity to resolve the wrong type); console clean on play.
  - Verified play mode runs clean: GameManager, GameClock, InventoryService, CustomerService, SaveSystem, VehicleSpawner, VehicleController, PlayerController, PlayerInteraction, DealDesk, EconomyManager, TestDriveManager.
- [~] M2 Vertical slice: tiny dealership, 3 cars, customer state machine, full sale loop, day summary.
  - Scene wiring complete: VehicleSpawner (3 VehicleDefinition SOs: Venture/Hearth/Courier), LotSystem (3 slots), TestDriveManager, LotCarBinder, GameHUD fully wired, EventSystem present.
  - LotCarBinder fix: serialized [Serializable] instance fields deserialize as empty objects (not null), so binder now treats empty stockNumber as unbound. Verified at runtime: LotCar1-3 bind STK-001..003 with correct definitions and settle on the floor.
  - Full sale loop verified at runtime: spawn customer -> AttemptSale -> success; vehicle status DeliveredToBuyer, customer Completed, cash 82000 -> 85500.
  - EditMode tests: 32/32 passing via Unity MCP run_tests.
  - Layout fixes: floor scaled 4x (40x40) so cars stay on it; TestCar/Player repositioned off origin.
  - NOTE: Unity runs in batch mode with no GPU ("No graphic device"), so screenshots render flat gray and visual verification requires a headed Editor run or the WebGL demo.
- [~] M3 Management core: inventory lifecycle, lot slots, orders, computer UI, employees basics, economy, décor.
- [x] M4 Employees & progression: hiring, payroll, tasks, XP/levels.
  - EmployeeRoleDef ScriptableObject (9 roles: Lot Attendant, Detailer, Sales Associate, Technician, Finance Manager, Buyer/Appraiser, Marketing Coordinator, Delivery Specialist, General Manager) with speed/care/knowledge/leadership stats and daily wages.
  - EmployeeInstance: pure data + XP/level math (AddXp with level/fatigue modifiers, level-up events), ProcessDayEnd morale drift (fair pay +, underpay -, workload, overnight fatigue recovery), TaskQuality roll.
  - EmployeeService MonoBehaviour singleton: Hire/Fire, AssignTask/UnassignTask, TickTasks per-frame progress, ApplyTaskEffect (detail/refuel/greet/campaign effects on vehicles & reputation), day-end payroll via GameEvents.DayEnded, DailyPayroll, built-in DefaultRoleDefs fallback. Wired into Bootstrap.
  - EmployeeUI: job-board dropdown hire, roster rows with morale/XP summary, assign-task buttons, payroll text; standalone-safe.
  - EmployeeTests EditMode: 11 tests (XP thresholds/multi-level, morale drift, fatigue recovery, task quality bounds & modifiers, role defs). Full suite 43/43 green via Unity MCP run_tests.
- [x] M5 Content/world: more cars, map zones, weather, marketing, auctions.
  - 6 new vehicle ScriptableObjects (Summit SUV, Metro Hatchback, Ridge Pickup, Zephyr Sedan, Terra Electric SUV, Volt Electric Sedan) -> 9 total models; generator kept in Tools/gen_vehicles.py.
  - WeatherManager: cycles Clear/Overcast/Rain/Fog on a timer, adjusts sun intensity and FootTrafficModifier for customer flow.
  - AuctionManager: daily AuctionLot rolls (estimated value, current bid, days left), CanBid/ExpectedProfit pure logic, Bid spends cash via GameManager.
  - WorldZones: named box zones (Showroom/Lot/Service Bay/Office) with ZoneAt lookup for HUD hints.
  - MarketingManager: 3 campaigns (Radio/Social/Car Show) with cost, arrival boost, reputation gain; resets each day.
  - TutorialSystem: 5-step guided intro (move/inspect/customer/computer/sale) advancing on game events, skippable, restartable.
  - WorldTests (5) + TutorialTests (4) EditMode; full suite 52/52 green via Unity MCP run_tests.
- [~] M6 Polish: tutorial done (TutorialSystem); balance, audio/lighting, accessibility, QA remaining.
- [~] M7 Testing: Playwright regression (E2E on WebGL demo) + unit tests (pure game logic), CI-friendly scripts.
  - EditMode tests written and verified green: 43/43 passing (CustomerServiceTests 5, DealDeskTests 9, EconomyManagerTests 6, InventoryServiceTests 4, ResultTests 4, VehicleInstanceTests 4) via `unity command test run --mode editor` (Assets/_Project/Tests/EditMode/, asmdef PineRidge.Tests.EditMode).
  - Playwright E2E scaffolding written: Tests/e2e/ (boot, movement, interaction specs; baseURL via DEMO_URL env) + Tests/run-e2e.sh.
  - Remaining: run E2E against a served WebGL build via Tests/run-e2e.sh (needs a WebGL demo build first).
- [ ] Demo delivery: playable build + launch instructions.

## How to Play
_TBD until demo works._

## M3 Management Core (in progress)
- Day summary popup: DaySummaryPopup.cs + HUDCanvas/DaySummaryPanel wired; verified E2E (event -> popup -> continue deducts $500 expenses, 82000 -> 81500).
- EconomyManager: LastDayProfit tracking, ResetCash, added to _Services + Bootstrap; StartingCash public (CS0414 cleared).
- CustomerArchetypeDef ScriptableObject + 5 archetype assets (Practical Family, Budget Commuter, Outdoors Enthusiast, Contractor, Luxury Shopper) with budgets, classes, needs, trust, patience; CustomerSpawner picks weighted-random; CustomerService applies def stats (verified all 5 spawn with correct budget/class).
- PricingEngine.cs: MarketValue (condition/mileage/age/market mult), RecommendedListPrice, MinAcceptablePrice, SuggestedProfitMargin, WillingnessToPay (budget fit + class bonus + trust), AcceptanceChance (patience-scaled decay). Verified live: STK-001 market=22673 rec=23807 min=17100; WTP=24487; accept 0.95/0.95/0.69 at 90/100/125%.
- VehicleController: SteerSpeed now used (speed-scaled steering).

## M3 Negotiation Loop (done, verified E2E)
- DealDesk.AttemptSale now uses PricingEngine.AcceptanceChance + patience-based threshold instead of flat budget check. Verified: fair price $10,759 accepted; steep $16,988 rejected with "Customer balks (acceptance 31%)"; cash updated 80,759 after sale.
- EconomyManager.MarketMultiplier public property added.
- Archetype assets populated with needs[] and patience variety (family 1.2, commuter 0.8, etc.).
- Committed as "M3 progress: archetype-driven customers, PricingEngine, day summary E2E verified".
