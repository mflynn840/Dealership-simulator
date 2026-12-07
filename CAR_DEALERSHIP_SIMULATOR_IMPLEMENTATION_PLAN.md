# Pine Ridge Motors: Totally Honest Dealership Simulator

> **Implementation blueprint for a Unity single-player dealership simulator.**
>
> This is a Qwen-agent-ready production plan. Follow the milestones in order, preserve existing project conventions where they conflict with suggested file names, and favor a working vertical slice over broad unfinished systems.

---

## 1. Vision

### High concept

Build a first-person/third-person car dealership management simulator set in a beautiful fictional forest valley. The player starts with a small, weathered rural lot and grows it into a respected regional auto empire. They personally order and customize cars, receive deliveries, arrange inventory, wash and prepare vehicles, greet customers, conduct walkarounds, hand customers keys, ride with them on test drives, negotiate, sell, decorate the business, manage cash, and hire a staff that automates the operation.

The game should feel **hyper-realistic in its systems**—inventory, demand, vehicle configurations, pricing, condition, customer needs, cash flow, staffing, and dealership reputation—while keeping a **warm, funny, fictional workplace-comedy tone**. The player can make comically questionable, clearly fictional sales choices for short-term gain, but transparent and customer-friendly play must be a strong long-term strategy.

### Design pillars

1. **Hands-on dealership fantasy.** The player physically walks the lot, drives cars, parks them, retrieves keys, sits with customers, and runs the business; it is never just a spreadsheet game.
2. **Credible management simulation.** Cars have options, conditions, costs, demand, depreciation, financing, and customer fit. Business decisions have clear trade-offs.
3. **Living forest-town world.** Test drives take place on highways, pine roads, small-town streets, lakeside roads, and scenic overlooks with weather, traffic, and time of day.
4. **Comedy with consequences.** Humor comes from fictional events, absurd décor, NPCs, and satire—not from real-world fraud instruction. Risky sales actions visibly affect trust, reviews, refunds, and compliance.
5. **Visible growth.** The dealership, lot, lobby, staff, inventory quality, and management capacity visibly improve at every stage.
6. **Player expression.** The player chooses inventory focus, pricing philosophy, lot layout, showroom/lobby look, employees, marketing, and how personally involved to be.

### Tone guardrails

- Use fictional manufacturers, lenders, regulations, towns, and customers; do not copy real brands/logos.
- Make “shady” actions abstract, silly, and explicitly questionable: `Mystery Protection Bundle`, `Executive Key Ceremony Fee`, `Premium Tire Air`, or `Magic Paint Shield`.
- Always show potential outcomes before the player confirms a questionable action: more short-term margin, lower trust, review risk, cancellations, audits, or fines.
- Do not implement real deceptive finance methods, forged documents, identity misuse, concealment instructions, or targeting of vulnerable/protected groups.
- Make ethical operation profitable: good matching, honest disclosures, competent employees, quality reconditioning, and repeat customers should outperform short-term gimmicks over a campaign.

### Player fantasy arc

| Stage | Fantasy | Core activities |
| --- | --- | --- |
| Opening week | Keep a tiny lot alive | Buy inexpensive cars, prep them, close first sales. |
| Local favorite | Learn what Pine Ridge buys | Read demand, arrange the lot, decorate, hire staff. |
| Regional operator | Build a smart dealership machine | Specialize inventory, automate repetitive work, run events. |
| Prestige dealer | Make the dealership an attraction | Handle premium cars, custom orders, staff departments. |
| Sandbox empire | Run the business your way | Master every system, chase rare inventory and legacy goals. |

---

## 2. Core Gameplay Loops

### Daily loop

1. Check the office computer for appointments, leads, deliveries, market shifts, employee tasks, cash, and weather.
2. Walk the dealership: unlock areas, inspect/clean/move stock, prepare scheduled test-drive cars, manage displays.
3. Greet walk-ins or appointments and discover their budget, needs, personality, and trade/finance situation.
4. Match them with an appropriate physical vehicle, present a walkaround, and answer feature questions.
5. Check their fictional license, retrieve a real in-game key/fob, hand it to them, and take a test drive around the map.
6. Return, check vehicle/key condition, negotiate price/trade/finance/accessories, then close or follow up.
7. Reinvest in inventory, repairs, décor, staff, marketing, and expansions.
8. Close the day: process payroll, carrying costs, reviews, weather/events, deliveries, and save.

### Macro loop

`Cash + reputation + XP` → better stock/staff/property → improved matching/throughput → stronger sales/customer loyalty → new unlocks and expansion.

### Failure/recovery

- Default mode has no permanent sudden game over. Low cash creates pressure, bridge-loan options, asset sales, and slower growth.
- Poor reputation means fewer leads and more skepticism; recover with customer care, service, events, fair prices, and resolving complaints.
- High compliance risk results in fictional audits/fines/restrictions; recover through training, refunds, and a clean sales streak.
- Damage or bad inventory is repairable, discountable, auctionable, or saleable at a loss—not deleted without player agency.

---

## 3. World: Pine Ridge Valley

### Setting

The dealership is on a wooded highway outside a compact mountain-lake town. The world must look premium and inviting: tall pines, birch trees, wet asphalt, rolling hills, foggy mornings, autumn color, a lake, warm storefront lights, and bright dealership signage. Aim for **stylized realism**: credible cars and business spaces with a slightly expressive, readable visual style.

### Launch map zones

| Zone | Gameplay role | Required content |
| --- | --- | --- |
| Dealership | Primary management sandbox | Lobby, showroom, sales desks, office, key cabinet, service/detail bay, outdoor lots, delivery lane, staff room. |
| Highway loop | Fast test-drive route | Traffic, intersections, varied speeds, overlook, turn-around. |
| Pine Ridge town | Low-speed, social route | Main street, diner, gas station, town square, pedestrians, bank/shops façades. |
| Forest roads | Handling/utility route | Curves, gravel, wildlife ambience, viewpoint, mud/rain visuals. |
| Lakeside drive | Premium scenic route | Bridge, pull-off, scenic reflection, evening lighting. |
| Auction/import yard | Procurement fiction | Delivery drop-off, auction kiosk, occasional special inventory. |
| Industrial district | Expansion/task zone | Parts vendor, logistics yard, detailing supplier. |

### World rules

- A test-drive loop should take 3–6 minutes, never 20 minutes.
- Open the map after tutorial; use soft progression gates only for specialized routes/events.
- Make time-of-day and weather visible and meaningful, not punitive. Forecasts appear on the computer.
- Launch weather: clear, overcast, rain, fog; add snow only if art/performance budget permits.
- Rain changes road appearance and AWD/accessory demand. Dirt/mud can affect vehicles driven on forest routes; dealership preparation restores presentation.
- Use traffic/pedestrian pooling, LODs, and additive scene loading. The map should feel alive without exhausting performance.

---

## 4. Dealership, Lot Management, and Decoration

### Starting property

- Small lobby/showroom with two display pads and two sales desks.
- Front row with 8 spaces, side lot with 12 spaces, one delivery lane.
- One service/reconditioning bay and a wash/detail area.
- Small manager office with the main computer.
- Starter décor: worn seating, coffee machine, mint bowl, basic banner, and the inexplicably permanent inflatable mascot `Marty Margin`.

### Physical lot system

Every sellable vehicle has a `LotSlot` or approved display zone. Let the player drive into spots, have staff move cars, or unlock assisted placement. The lot overlay shows:

`Available`, `Occupied`, `Reserved`, `Delivery`, `Test Drive`, `Service`, `Sold Awaiting Pickup`, `Blocked`.

Lot placement changes browsing and operations:

- Front-row and showroom placements improve exposure/presentation.
- Obstructed or badly arranged cars are harder to browse/test-drive.
- Larger trucks require compatible slots and turning space.
- The planner warns when a layout traps vehicles or blocks delivery traffic.
- Parking must be forgiving: snap guidance, reverse camera, auto-park accessibility option, and employee delegation.

### Build/decorate mode

Enter from the office computer, a clipboard station, or a menu shortcut. Select item → preview hologram → rotate/snap → show price/validity → buy/place/store/sell. Support undo for the last action before leaving the mode.

Track per-room `Comfort`, `Professionalism`, `BrandStyle`, `Capacity`, and `Clutter`. Décor should primarily enable expression, with small transparent gameplay bonuses.

| Category | Examples | Effects |
| --- | --- | --- |
| Lobby | chairs, couches, rugs, plants, tables | Customer comfort/wait tolerance. |
| Hospitality | coffee, water, vending, snack bar | Mood boost; recurring cost. |
| Entertainment | TV, kids area, arcade, fish tank | Helps families and long finance waits. |
| Display | podiums, lighting, banners, price stands | Browsing and premium presentation. |
| Office | PCs, printers, filing cabinets, whiteboards | Staff efficiency/unlocks. |
| Exterior | flags, lights, benches, landscaping, arches | Drive-by appeal/events. |
| Comedy | giant key, robot greeter, cursed air-freshener wall | Memorability and dialogue reactions. |

### Permanent upgrades

1. Expanded lobby/showroom.
2. Paved and larger outdoor lot.
3. Covered delivery bay.
4. Better detail center.
5. Service department/service lift.
6. Finance office.
7. Premium showroom.
8. Staff room/training center.
9. Digital-signage studio.
10. Late-game annex/second parcel.

---

## 5. Vehicles, Custom Orders, and Inventory

### Data-driven vehicle requirements

Static `VehicleDefinition` data includes manufacturer/model, class, base values, dimensions, drivetrain, power, fuel/range, reliability, maintenance tendency, resale curve, option compatibility, customer tags, prefabs, handling/audio profiles, paint/interior variants, and parking class.

Each physical car is a unique `VehicleInstance` with acquisition source/cost, configuration, odometer, condition, fuel/charge, prior-owner count, damage/inspection notes, list price, days in stock, lot position, and sale state.

### Launch roster: 18 fictional models

| Model | Class | Tier | Gameplay identity |
| --- | --- | --- | --- |
| Alder `Sprig` | Hatchback | Entry | Efficient student/commuter favorite. |
| Alder `Venture` | Compact sedan | Entry | Reliable starter inventory/trade-in. |
| Meridian `Solace` | Midsize sedan | Mid | Broad family/commuter appeal; hybrid option. |
| Meridian `Apex` | Sport sedan | Premium | Performance packages, enthusiast risk/reward. |
| Rook `Comet` | Coupe | Mid | Stylish, volatile-demand used-car draw. |
| Rook `Voltline` | Electric sedan | Premium | Range/charging and tech-focused buyers. |
| Briar `Hearth` | Small crossover | Entry/Mid | High-volume starter SUV. |
| Briar `Northstar` | Midsize SUV | Mid | Family/third-row demand. |
| Briar `Summit` | Luxury SUV | Premium | Premium presentation, high carrying cost. |
| Timber `Trailmark` | Off-road SUV | Mid | AWD/forest-road packages. |
| Timber `Sable` | Hybrid crossover | Mid | Strong resale and eco demand. |
| Ironpeak `Hauler 150` | Full-size pickup | Mid | Contractor/towing needs. |
| Ironpeak `Forge HD` | Heavy-duty truck | Premium | Commercial niche, large footprint. |
| Canyon `Mesa` | Midsize pickup | Mid | Lifestyle/off-road truck. |
| Canyon `Courier` | Compact pickup | Entry | Affordable utility/small-business option. |
| Wayfarer `Nomad` | Minivan | Mid | High utility/family fit. |
| Luxford `Regent` | Luxury sedan | Premium | Executive buyer/reconditioning cost. |
| Vesper `Arcadia` | Sport wagon | Premium | Rare enthusiast, late-game prestige stock. |

### Order configurator

Build an in-game computer app where player selects model, trim, paint, interior, wheels, powertrain, drivetrain, packages, and accessories. Validate combinations using data rather than scattered `if` statements.

**Minimum options**

- Trims: model-appropriate `Base`, `Comfort`, `Sport`, `Luxury`, `Off-Road`, `Work`.
- Exterior: 6–12 colors with premium/limited options.
- Interior: cloth/leatherette/leather and color where supported.
- Wheels: base, sport, premium, off-road, chrome, utility.
- Powertrain/drivetrain: relevant engine, hybrid/EV, FWD/RWD/AWD/4WD choices.
- Packages: towing, cold weather, technology, safety assist, family/third row, appearance, off-road, bed utility.
- Accessories: mats, roof rack, bed liner, running boards, hitch, mud flaps, tint, dashcam, ambient lighting.

Order screen must show acquisition cost, estimated delivery time, predicted demand, lot-space warning, expected market value, and financing/cash impact. Premium/rare configurations may need a level, allocation, deposit, or extra lead time.

### Acquisition and lifecycle

| Channel | Value | Risk |
| --- | --- | --- |
| Factory/new order | Exact configurations | Capital and delivery delay. |
| Regional wholesale | Known used stock | Imperfect condition reports. |
| Auction | High-upside stock | Hidden issue/transport risk. |
| Trade-in | Margin opportunity | Appraisal/reconditioning uncertainty. |
| Consignment | Low capital exposure | Less pricing control. |
| Special lead | Rare/event vehicle | High buyer expectations. |

State machine: `Ordered` → `InTransit` → `Delivered` → `Inspection` → `Reconditioning` → `ReadyForSale` → `Reserved/TestDrive` → `Negotiating` → `SoldAwaitingPickup` → `DeliveredToBuyer`.

Include `Auctioned`, `Returned`, `Damaged`, and `EmployeeUse` branches where needed.

### Reconditioning

Player or employees inspect, detail, repair cosmetics, repair mechanical issues, service tires/brakes/battery, refuel/charge, take listing photos, and prepare price stickers. Simple early hands-on interactions are welcome, but no difficult minigame may gate normal progress.

---

## 6. Economy and Market Simulation

### Dashboard metrics

| Metric | Meaning |
| --- | --- |
| Cash | Spendable funds for stock, payroll, upgrades, ads, and repairs. |
| Dealership value | Long-term score based on assets, profit, reputation, property. |
| Reputation | Trust; controls leads, opening trust, repeat customers. |
| Compliance risk | Increases from questionable tactics; can cause fictional audits/fines. |
| Satisfaction | Per-customer result driving reviews/referrals. |
| Employee morale | Affects speed, errors, retention, and quality. |
| XP/level | Unlocks cars, roles, upgrades, and capabilities. |

### Deal math

```text
GrossVehicleProfit = AgreedVehiclePrice - AcquisitionCost - ReconditioningCost - DeliveryCost
FinanceIncome      = FinanceProductRevenue - ProcessingCost
AccessoryProfit    = AccessorySalePrice - AccessoryCost - InstallationCost
TradeInValueGain   = ExpectedTradeResaleValue - TradeInOffer - ReconEstimate
NetDealProfit      = GrossVehicleProfit + FinanceIncome + AccessoryProfit + TradeInValueGain - Discounts

OperatingProfit = Sum(NetDealProfit) + OtherIncome
                  - Payroll - PropertyCosts - Advertising - Interest
                  - Utilities - InventoryCarryingCosts - Fines
```

Show a simple green/yellow/red deal-health presentation during a sale and detailed math in reports. Every vehicle accrues daily carrying cost; aging stock may depreciate or need a discount. First two in-game weeks must be forgiving enough to teach this system.

### Local market

Weekly demand derives from fixed-seed simulation plus forecastable events. Track body type, price band, fuel preference, AWD/towing/third-row/tech demand, color/style trends, and season.

Example events: rainy month boosts AWD, forestry contract boosts work trucks, fuel cost spike boosts compact/hybrid/EV, festival boosts walk-ins, rival promotion pressures prices, road closure changes test-drive routes. Show market forecasts in the computer before they occur when reasonable.

### Pricing and finance

Each stock car has acquisition cost, market reference price, recommended list price, player price, profitability guide, and customer-specific willingness-to-pay. Price too high and leads fall; price too low and margin/perceived quality change.

Finance uses fictional lenders and generated bands (`Strong`, `Stable`, `Limited`, `Challenged`, `Cash Buyer`). Show term, deposit, estimated payment, total cost, approval confidence, and dealership payout. Never hide total cost. Transparent terms improve reputation; aggressive fictional bundles can create short-term revenue but cancellations/complaints/compliance risk.

---

## 7. Customers, Test Drives, and Negotiation

### Customer profiles

Generate customers from modular appearance, archetype, budget, goals, personality, patience, trust, finance profile, and dialogue components. Use respectful situations—not stereotypes.

Launch archetypes: practical family, budget commuter, outdoors enthusiast, contractor, tech-focused EV researcher, luxury shopper, nervous first-time buyer, expert enthusiast, retiree, small-business owner, impulse shopper, and returning/referral customer.

```text
CustomerProfile
  customerId, archetype, personalityTags, dialogueStyle
  budgetMin, budgetTarget, budgetMax, financeProfile, tradeIn?
  requiredTags, preferredTags, dislikedTags, intendedUseTags
  urgency, patience, trust, stress, excitement, priceSensitivity
  relationshipScore, priorPurchases, referralSource, journeyState
```

Customer journey: `Lead` → `Appointment/WalkIn` → `Browsing` → `Greeting` → `NeedsDiscovery` → `VehicleMatch` → `Walkaround` → `TestDrive` → `Negotiation` → `Finance/AddOns` → `Contract` → `Delivery` → `Review/Referral`.

### Discovery and matching

Conversation discovers budget, passenger/cargo needs, commute/trail/towing use, weather, features, trade, finance, and emotional goal. Good listening reveals more accurate information and builds trust. Surface a qualitative match after enough discovery: `Strong Match`, `Possible Match`, `Risky Match`.

```text
FitScore = NeedsMatch + BudgetMatch + LifestyleMatch + FeatureMatch
           + AvailabilityMatch + PresentationBonus
           - PriceStretch - ReliabilityConcern - DislikePenalty
```

### Walkarounds

Vehicles expose context hotspots: trunk/bed, rear seats, infotainment, tires, engine bay, charging/fuel port, hitch, safety systems, roof rack. NPCs open doors, sit, inspect, ask questions, and react. Knowledge skill unlocks better explanations/comparisons. Permit “I will verify that” instead of making misinformation required.

### Signature test-drive flow

1. Select a sale-ready vehicle and offer the test drive.
2. Verify fictional license in UI.
3. Retrieve matching fob from physical key cabinet or assign staff.
4. Hand the key to customer; save `TestDriveSession` with vehicle/customer/start condition/route.
5. Choose player demonstration or customer driving while player rides passenger.
6. Follow a subtle GPS route through the map, with optional route choices.
7. Trigger commentary about ride, acceleration, visibility, cargo, tech, road noise, scenery, braking, efficiency, or concerns.
8. Return, check odometer/fuel/damage/key, then discuss the experience at the desk.

NPC driver uses waypoint/path following and safe speed profiles; player can take over on recovery failure or scripted demonstration. Test-drive routes have ratings (`Comfort`, `Handling`, `Utility`, `Scenic`, `Efficiency`) that different customers value. Collisions/damage matter but stuck/reset recovery must be painless.

Key cabinet statuses: `Available`, `Checked Out`, `Missing`, `Returned`. A missing key triggers a bounded recovery task, never a softlock. Later staff automate checkout/check-in but the player can always do it manually.

### Negotiation

Use 2–5 understandable decision rounds influenced by fit, trust, market demand, inventory age, budget, appraisal, finance eligibility, accessories, staff skill, reputation, and compliance.

| Action | Reward | Trade-off |
| --- | --- | --- |
| Present transparent offer | Trust and clarity | Can reduce immediate margin. |
| Explain value | Raises perceived value when relevant | Requires discovery/knowledge. |
| Discount price | Improves close odds | Lowers gross profit. |
| Improve trade offer | Helps acceptance | Risks resale margin. |
| Include relevant accessory | Customer value/satisfaction | Cost/labor. |
| Offer finance structure | Improves affordability | Must remain clear. |
| Ask for the sale | Moves decision forward | Backfires with low trust. |
| Give space/follow up | Preserves relationship | Delays/risks sale. |
| Questionable fictional upsell | Short-term possible gain | Trust/compliance/review risk. |

### Trade-ins, delivery, and relationships

Player inspects trade vehicles, reviews simplified reports, optionally drives an appraisal loop after unlock, and makes an offer based on condition/demand/risk. A low offer may be accepted but reduces fairness/referrals.

Sold cars move to delivery bay; the player or delivery specialist prepares the car, gives keys, explains features, chooses presentation, and creates a photo moment. Reviews arrive 1–3 game days later. Customers persist and can return for trade, service, referral, or future purchases.

---

## 8. Employees, XP, and Automation

### Roles

| Role | Responsibilities | Key stats | Tier |
| --- | --- | --- | --- |
| Lot attendant | Park/move, wash, keys, display prep | Speed, care, organization | Early |
| Detailer | Clean, photo, cosmetic prep | Detail quality, speed | Early |
| Sales associate | Greet, discovery, basic deals | Rapport, knowledge, closing | Early/Mid |
| Technician | Inspect/repair/recondition | Diagnosis, repair, speed | Mid |
| Finance manager | Quotes, paperwork, add-ons | Accuracy, compliance, revenue | Mid |
| Buyer/appraiser | Trades, sourcing, market reports | Appraisal, market sense | Mid |
| Marketing coordinator | Ads, events, listings | Reach, creativity, analytics | Mid |
| Delivery specialist | Handover/follow-up | Hospitality, care | Mid |
| General manager | Department rules/morale | Leadership, integrity | Late |

Employees have wage, schedules, XP, traits, morale, fatigue, training, task preferences, and visible task behavior. Maintain a job board and automation policies: `Keep Front Row Full`, `Prep Scheduled Test Drives`, `Prioritize Aging Stock`, `Always Verify Keys`, `Require Manager Discount Approval`, `Auto-Assign Walk-Ins`.

Employees consume travel time and can be blocked; they are not magic. High morale from fair pay, sensible workload, training, good facilities, and recognition improves retention/quality. Underpaying/overworking must be a consistently poor strategy.

### Player skill branches

| Branch | Unlock examples |
| --- | --- |
| Salesmanship | Better discovery, negotiation reads, follow-up actions. |
| Vehicle knowledge | Feature comparisons, specialty-model expertise. |
| Operations | Lot planner, capacity tools, automation efficiency. |
| Finance/appraisal | Better estimates, price research, deal structures. |
| Hospitality/design | Better décor, events, showroom staging. |
| Marketing | Targeted campaigns and higher-quality leads. |
| Questionable tactics | Satirical options paired with escalating risk. |

Dealership level milestones: level 1 basics; level 2 custom orders; level 3 trade-ins/lot attendant; level 4 finance/sales associate; level 5 service/trucks/marketing; level 6 premium showroom/events; level 7 luxury/EV/custom orders; level 8 general manager/advanced automation; level 9 regional prestige; level 10 full sandbox.

Award XP for useful actions only: correct matching, good test drives, satisfying deals, quality prep, training, profitable campaigns, ethical streaks, and weekly objectives. Apply diminishing returns to repetitive low-value actions.

---

## 9. Computer and UI

The office computer is an interactable 3D object and a convenience menu after tutorial. Required apps:

1. Dashboard: cash, appointments, delivery ETAs, task alerts, weather, quick actions.
2. Inventory: filters, condition, age, price, locations, photos, reconditioning.
3. Order builder: configure vehicle, costs, ETA, demand and compatibility.
4. Wholesale/auction: source inventory.
5. CRM: leads, appointments, needs, history, follow-ups, reviews.
6. Deals/finance: breakdown, trades, loans, accessories, contract completion.
7. Employee center: hire, schedule, train, pay, task/automation rules.
8. Lot planner: top-down slots, move tasks, display zones, blocked paths.
9. Build shop: décor/property upgrades.
10. Marketing: campaigns, events, audience, report performance.
11. Market intel: demand, price comparisons, forecasts/news.
12. Reports: P&L, cash flow, payroll, stock age, reputation, compliance.

UI rules: clear financial information, controller support, keyboard/mouse support, tooltips, textual indicators in addition to color, confirmation for irreversible choices, and pause/slow management screens according to difficulty. In-world HUD remains sparse: interaction prompt, objective, test-drive navigation/status, speed/fuel/gear/damage while driving, and a phone/clipboard quick menu.

---

## 10. Tutorial

### Story

The player takes over Pine Ridge Motors after its eccentric previous owner retires to pursue competitive lawn-chair engineering. A friendly bookkeeper introduces the business, bills, and mascot `Marty Margin`.

### First-day sequence

1. Learn movement/interactions in lobby and office.
2. Check dashboard: one delivery, one customer appointment, cash, and optional broken-coffee task.
3. Receive starter sedan, inspect it, and park it in a marked front-row slot.
4. Wash/detail it and create a simple listing/price display.
5. Greet first customer and discover commute/budget needs.
6. Perform walkaround on matching vehicle.
7. Retrieve fob, complete license check, and hand it over.
8. Customer drives a short town/highway route while player rides along.
9. Return and negotiate one transparent concession.
10. Deliver vehicle, receive result, then buy one décor item or place one new order.

The full loop should take 45–60 minutes for a new player. Add replayable help, optional mentor hints after inactivity, subtitles, and the ability to defer noncritical tutorial tasks after the first sale.

---

## 11. Unity Technical Architecture

### Project structure

```text
Assets/_Project/
  Art/ Audio/ Materials/ Prefabs/ Scenes/ ScriptableObjects/
  Scripts/
    Core/ Data/ Save/ Economy/ Vehicles/ Inventory/ Customers/
    Sales/ TestDrives/ Employees/ Building/ World/ UI/ Tutorial/ Debug/
  Tests/EditMode/ Tests/PlayMode/
```

Recommended scenes: `Bootstrap`, `MainMenu`, `PineRidgeValley`, `TestArena`. Stream `Dealership`, `Town`, `Highway`, `Forest`, and `Lakeside` additively as required. Use URP unless the existing project already requires HDRP.

### Assemblies and services

Create assemblies with one-way dependencies: `Core`, `Data`, `Economy`, `Vehicles`, `Customers`, `Sales`, `Employees`, `World`, `UI`, and test assemblies. Core/data must never require UI or scene objects.

Bootstrap persistent services:

```text
IGameClock, ISaveService, IEconomyService, IInventoryService,
ICustomerService, ISalesService, IEmployeeService, IWorldEventService,
IProgressionService, IInteractionService, IAudioService, INotificationService
```

Publish typed events such as `VehicleDelivered`, `CustomerArrived`, `DealClosed`, `TaskCompleted`, `DayEnded`, `LevelUnlocked`, and `ReputationChanged`. UI observes state/events; it should not directly mutate unrelated domain services.

### Data and saving

Use `ScriptableObject` assets for authored static definitions: vehicles, trims, options, handling, customer archetypes, employee roles, décor, upgrades, events, skills, dialogue. Use serializable C# runtime/save records for mutable state: dealership, vehicles, customers, employees, deals, test drives, lot slots, placed décor, and world state.

Do not serialize Unity object references. Save stable IDs and resolve them after load. Autosave at end of day, completed sale, and large purchase; provide manual slots and rolling safe autosave. Version files and build migration support. Do not overwrite the only valid save until a new write validates.

### Interaction and vehicles

Implement a reusable interaction contract:

```csharp
public interface IInteractable
{
    InteractionPrompt GetPrompt(Interactor interactor);
    bool CanInteract(Interactor interactor);
    void Interact(Interactor interactor);
}
```

Use it for cars, doors, NPCs, keys, computers, slots, service equipment, and décor. Vehicle prefab components: `VehicleInstancePresenter`, `VehicleController`, `VehiclePhysicsAdapter`, `VehicleVisualController`, `VehicleConditionController`, `VehicleSeatController`, `VehicleAudioController`, `VehicleInteractable`, and stable `VehicleIdentity`.

Use one reliable vehicle physics solution and tune data profiles per model. Validate every car in `TestArena` before adding it to the production world.

### NPCs, clock, and UI

Use NavMesh for on-foot movement and waypoint/path-following for NPC customer drivers. Keep `CustomerBrain`/`EmployeeBrain` state logic separate from animations and presentation. Define a configurable game clock. At day end, safely resolve active mandatory interactions, process bills/events, save, generate schedules, and show report.

Use UI Toolkit unless existing code uses uGUI. Build reusable cards/tables/badges/tooltips/confirmation dialogs. Pool list rows, markers, NPCs, and distant traffic.

---

## 12. Development Milestones

### M0: Preproduction

- Confirm Unity LTS, render pipeline, input, save approach, source control, art style, and vehicle controller.
- Specify vertical slice: three cars, one dealership corner, one customer, one route, one negotiation, one sale.
- Set acceptance criteria and performance target before content production.

### M1: Foundation

1. Bootstrap/service initialization.
2. Input/on-foot movement/interaction.
3. Game clock and save/load.
4. ScriptableObject definitions and IDs.
5. TestArena plus one vehicle controller.
6. Inventory instance spawn/binding.
7. Notifications and objectives.

**Exit:** game launches, saves/loads, spawns unique car, supports walk/drive/interact/clock.

### M2: Vertical slice

- Tiny dealership, three cars (`Alder Venture`, `Briar Hearth`, `Canyon Courier`), one customer state machine.
- Arrival → discovery → match → walkaround → key handoff → NPC-driven route → negotiation → sale → day summary.

**Exit:** new tester finishes an understandable sale without console commands.

### M3: Management core

- Full inventory lifecycle, lot slots, deliveries, pricing, orders, computer, condition/reconditioning.
- Five customer archetypes, deal desk, basic trade/finance, daily costs, market, 20–30 décor items.

**Exit:** multi-day profitable loop works and player upgrades lobby/inventory.

### M4: Employees and progression

- Hiring, payroll, task board, lot attendant/detailer/sales/technician roles.
- Skills, levels, training, morale, policies, expansions.

**Exit:** player delegates work without losing manual control.

### M5: Content/world expansion

- Full forest map, traffic/weather, 15–18 cars/options, customer variety, events, marketing, auction, rival influence, compliance risk.

### M6: Polish/release candidate

- Tutorial, balancing, animation/audio/lighting, accessibility, save migrations, profiling, critical-path QA. Freeze scope and fix blockers/performance/save bugs before adding extras.

---

## 13. Testing, Balance, and Performance

### Automated tests

Edit-mode test vehicle compatibility, order totals/ETAs, profit/carrying cost/payroll, FitScore, pricing/market modifiers, task priority, XP unlocks, and save serialization/migrations. Play-mode test tutorial, every vehicle enter/exit, test-drive recovery, customer state transitions, day end, décor, employee tasks, and supported save/load states.

### Manual regression checklist

- New-game first 20 minutes.
- Order/deliver/prep/sell one car.
- Drive/park every vehicle class.
- Full trade-in/finance deal.
- Both player and NPC test-drive modes.
- Key checkout/return/missing-key recovery.
- Automation conflict and employee failure recovery.
- Décor placement/property upgrade.
- Day report/reload/low-cash/reputation recovery.

### Instrumentation

Development builds log cash by day, inventory age, sale funnel/loss reasons, average margins/satisfaction, task wait/failures, tutorial drop-off, FPS/memory/load time, and active NPC/vehicle counts. Keep telemetry local/opt-in only if a future release adds it.

### Performance safeguards

Target 60 FPS on recommended PC, 30 FPS minimum on supported low spec. Use LODs, foliage GPU instancing, baked lighting where suitable, additive streaming, culling, pooled traffic/NPCs, and limited real-time reflections. Do not build launch scope around multiplayer, procedural cities, hundreds of cars, real licenses, deep engine rebuilding, full legal documents, or unlimited building physics.

---

## 14. Launch Definition of Done

The launch build has:

- A polished forest-valley open map and satisfying on-foot/driving gameplay.
- At least 15 distinct fictional cars/SUVs/trucks/minivans/luxury/EVs, targeting the 18-model roster above.
- Full configurable ordering with valid trim/color/interior/wheel/powertrain/package/accessory rules.
- Physical inventory, lot placement, prep, keys, test drives, and sales lifecycle.
- Varied customers, negotiations, trade-ins, finance abstraction, reviews, referrals, and repeat business.
- An understandable economy, market demand, inventory aging, profit reports, upgrades, décor, and employee automation.
- XP/levels/skills unlocking vehicles, staff roles, upgrades, events, and management depth.
- Satirical but safe questionable choices with explicit consequences and an excellent ethical path.
- Office computer, tutorial, accessibility, robust saving, automated domain tests, and critical-path play testing.

## 15. First-Agent Execution Checklist

1. Inspect existing project conventions/packages before creating files.
2. Create the architecture/assemblies, preserving current structure when needed.
3. Implement data definitions and the three vertical-slice vehicle assets.
4. Create `Bootstrap`, `TestArena`, and minimal dealership scene.
5. Implement clock, save, economy, inventory, notifications, interaction, player movement, and one vehicle.
6. Implement lot slots, key cabinet, dashboard, and one complete customer sale.
7. Add edit-mode tests for currency, option validity, fit, and save data.
8. Expand only after vertical slice works end-to-end.

**Implementation principles:** Build small complete slices, keep gameplay data-driven, expose consequences before decisions, allow both manual and automated play, make physical spaces meaningful, continuously test saves/day transitions, and put comedy in fictional content rather than harmful real-world tactics.

---

## 16. Detailed Gameplay Specifications

This section turns the high-level systems into implementable rules. Start with the default values below, put every tunable value in data/config assets, and rebalance after representative playtests.

### 16.1 Time, calendar, and business hours

Use a 7-day week, four seasons, and a configurable time scale. Suggested default: one real second equals one in-game minute while free roaming; management UI pauses time in `Casual` difficulty and slows it in `Standard`.

| Game time | Operational behavior |
| --- | --- |
| 07:00–08:30 | Employees arrive, deliveries may be queued, prep tasks execute. |
| 08:30–09:00 | Opening checklist; player can open early after upgrade. |
| 09:00–18:00 | Primary customer, phone, delivery, and test-drive hours. |
| 18:00–20:00 | Appointments and scheduled delivery handovers only. |
| 20:00–22:00 | Optional office/admin time; most new walk-ins stop. |
| Day close | Player chooses close after active critical interactions finish. |

- Do not force the player to sleep. A `Close Business Day` action becomes available once no active customer is in a non-interruptible interaction.
- The first week has a smaller appointment load and one clear primary task at a time.
- Weather forecast, local events, holidays, staff absence, and deliveries are placed on a calendar at least one in-game day ahead when possible.
- Time-sensitive UI must use the same `GameClock` source; do not use `DateTime.Now` for gameplay.

### 16.2 Morning opening checklist

The player may handle this personally or delegate it later. It creates tactile ownership without becoming repetitive.

1. Unlock front door/sign lights or assign opening attendant.
2. Check computer dashboard for appointments and alerts.
3. Ensure scheduled test-drive vehicles are fueled/charged, clean, and accessible.
4. Confirm key cabinet has no overdue checked-out keys.
5. Clear any blocked lot/delivery slots.
6. Optionally select a `Featured Vehicle` and `Daily Offer`.

After the first few days, the checklist is a dashboard summary and only calls attention to exceptions. Never require the player to click six identical buttons every morning.

### 16.3 Vehicle receiving procedure

When a delivery truck arrives, a notification creates a `DeliveryJob`.

1. Choose `Accept Delivery` from the truck/terminal; confirm VIN-like fictional serial, model, configuration, and invoice.
2. A delivery vehicle spawns at the receiving pad with status `DeliveredAwaitingInspection`.
3. Inspect exterior, interior, odometer, fuel/charge, and option compliance using a short checklist. Factory vehicles should almost always match order; the occasional discrepancy is an authored event, not random frustration.
4. Create automatic reconditioning tasks if condition is below sale-ready standards.
5. Assign a lot slot manually, drive the car to it, or create a move task for an attendant.
6. Set list price and choose display treatment: standard, featured, indoor, clearance, reserved, or employee-use.

Delivery failure states must be recoverable: a blocked receiving lane produces a move request, a missing slot suggests open compatible slots, and an order mismatch opens a simple accept/return/discount choice.

### 16.4 Inventory presentation score

Each displayed car has a `PresentationScore` from 0–100, recalculated on condition changes or lot moves.

```text
PresentationScore = BaseCleanliness
                  + CosmeticConditionModifier
                  + DisplayZoneModifier
                  + LightingAndSignageModifier
                  + PhotoAndPriceTagModifier
                  - AccessibilityPenalty
                  - ClutterPenalty
```

Suggested behavior:

- `< 35`: car is visibly neglected; most customers will not browse it without a specific reason.
- `35–59`: acceptable used inventory.
- `60–79`: polished and attractive.
- `80–100`: showroom-ready/featured, with diminishing returns above 90.

Presentation supports customer conversion but cannot override an obviously poor vehicle match or an unfair deal.

### 16.5 Customer spawn, scheduling, and queue rules

Use three sources: appointments, walk-ins, and remote leads. The system selects customers according to dealership reputation, current marketing, weather/event modifiers, inventory availability, and time of day.

- **Appointments:** reserve a sales desk and 30–90 in-game minute arrival window. Appointments have higher purchase intent and more known CRM information.
- **Walk-ins:** spawn at realistic rate based on foot traffic, road appeal, open sign, marketing, and reputation. Avoid a constant stream that makes walking the lot impossible.
- **Remote leads:** arrive as computer/phone notifications. Player can respond immediately, schedule appointment, assign employee, or defer—with decay in lead warmth.
- **Queue capacity:** basic lobby handles three active waiting parties. More than capacity causes wait-time and comfort penalties. Add seating/desks/host staff to scale safely.
- **Customer priority:** appointment at their scheduled window > customer already in a conversation > high-intent warm lead > walk-in > low-intent browser.
- Staff must only auto-assign an interaction if their role/skill allows it and player policy permits it.

### 16.6 Customer patience and mood

Each customer has a visible qualitative mood (`Excited`, `Comfortable`, `Uncertain`, `Frustrated`, `Leaving`) and hidden normalized values. Update mood with explainable events.

| Event | Typical result |
| --- | --- |
| Prompt greeting, clean lobby, relevant car | Trust/excitement increase. |
| Long unexplained wait, wrong vehicle, blocked test drive | Patience/trust decrease. |
| Honest answer or helpful verification | Trust increases, even when answer is unfavorable. |
| Great scenic/relevant test-drive moment | Excitement increases. |
| Pushy or irrelevant sales action | Suspicion increases. |
| Fair deal or useful accessory inclusion | Satisfaction increases. |

Use a grace period before customers become upset. Display the reason for significant mood changes in customer notes, e.g., “Waiting 18m without update” or “Loved rear cargo access.”

### 16.7 Customer departure and follow-up

A customer who does not buy is not automatically a failure.

- `NeedsTime`: add CRM follow-up task and a recommended date.
- `WantsDifferentConfiguration`: create custom-order lead or alert when matching inventory arrives.
- `BudgetMismatch`: retain lead for future clearance/trade-in event.
- `LostTrust`: request feedback; recovery may be possible through manager follow-up.
- `LostToRival`: explain the general reason (price, availability, specialty) without hidden unfairness.

Follow-up actions include phone call, tailored email/text (fictional abstract UI), price alert, vehicle photo, scheduled revisit, or transparent alternative offer. Limit repetitive outreach using a contact cooldown and customer preference setting.

---

## 17. Driving, Test-Drive, and Vehicle Interaction Design

### 17.1 Driving feel requirements

Driving must be enjoyable before it is realistic. Vehicles should communicate weight, traction, acceleration, braking, road surface, and drivetrain personality without demanding sim-racing skill.

- Default controls: WASD/arrow steering, brake/reverse, handbrake, horn, camera switch, indicators, lights, interaction/enter/exit.
- Controller: left stick steering, triggers throttle/brake, face button enter/exit, shoulder camera, D-pad signals/lights as appropriate.
- Offer `Arcade`, `Balanced`, and `Simulation-lite` steering assists. Difficulty does not remove accessibility assists.
- Include automatic transmission at launch; manual shift can be a later optional setting.
- Speeding and collisions affect customer comfort, vehicle condition, and possibly a small fine, but test drive does not become a punitive police simulator.

### 17.2 Handling profile fields

```text
VehicleHandlingDefinition
  mass, wheelbase, centerOfMassOffset, steeringResponse
  accelerationCurve, brakeForce, topSpeed, reverseSpeed
  frontGrip, rearGrip, wetGripModifier, gravelGripModifier
  suspensionStiffness, suspensionTravel, rollResistance
  driveType, tractionControlStrength, stabilityAssistStrength
  engineOrMotorAudioProfile, cameraSpringProfile
```

Use the same physics code path for all vehicles. Individual character comes from data values, audio, camera response, acceleration curves, and suspension—not bespoke code per vehicle.

### 17.3 Vehicle damage and safety

Use accessible damage layers:

- `CosmeticDamage`: scratches/dents; lowers presentation and may need repair.
- `MechanicalWear`: affects condition/reliability and can block a test drive if severe.
- `CriticalSafetyIssue`: rare, authored or accumulated; blocks sale/test drive until repaired.

Minor curb taps should not destroy a session. Significant collisions create a damage report and customer reaction. Put a configurable “reduce driving damage” setting in accessibility. Never strand the player: provide a `Recover Vehicle` option after prolonged stuck detection, with transparent time/cost consequence.

### 17.4 Test-drive route implementation

Create `TestDriveRouteDefinition` assets:

```text
routeId, displayName, startLocation, waypointIds[], durationEstimate,
comfortScore, handlingScore, utilityScore, scenicScore, efficiencyScore,
weatherRestrictions, trafficDensityPreset, unlockRequirement,
customerCommentTriggers[]
```

Initial routes:

1. **Town Loop:** 4 minutes, low speed, comfort/visibility/city maneuvering.
2. **Highway Circle:** 5 minutes, acceleration/road-noise/driver assist.
3. **Lakeside Cruise:** 6 minutes, scenic/premium experience.
4. **Timber Trail:** 5 minutes, AWD/ride height/gravel/towing flavor.
5. **Utility Route:** 5 minutes, loading zone/turning radius/work-truck context.

Each route has a recommended route but allows a small amount of free navigation. If player deviates too long, customer politely requests return or navigation recalculates. Avoid invisible hard walls.

### 17.5 NPC driver behavior

`TestDriveDriver` requires robust state recovery:

`EnterVehicle` → `LeaveLot` → `FollowRoute` → `Yield/TrafficResponse` → `CommentWindow` → `ReturnLot` → `Park` → `ExitVehicle`.

- Drive within believable but safe speed ranges determined by personality and road type.
- Check near-field collision/raycast sensors; brake/yield instead of blindly following spline.
- On route block for N seconds, recalculate next waypoint; after retry limit, ask player to take over and record a neutral outcome rather than failing session.
- Use authored parking endpoints; do not expect generic AI to park perfectly in every arbitrary slot.
- Customer comments fire from cooldowns plus route/vehicle/need contexts, not every few seconds.

### 17.6 Walkaround and cabin interaction

Provide an `InspectionAnchor` component on vehicle prefabs with category, localized name, required option tags, and customer-need tags. Examples: cargo bay, rear-seat latch, towing hitch, screen, seat heater, sunroof, bed tie-down, charging port.

Walkaround flow:

1. Customer stands at a selected anchor.
2. Player approaches highlighted anchor and selects explanation/presentation action.
3. Game validates actual vehicle configuration and customer relevance.
4. Customer reacts; notes update with `PositiveFeature`, `Concern`, or `Question`.

Never let UI claim an uninstalled feature exists. This is a critical data-validation requirement.

---

## 18. Detailed Deal Desk, Appraisal, and Compliance Rules

### 18.1 Deal desk screen layout

The deal desk uses a single clear screen with these panels:

- **Customer:** needs, mood, discovered budget, trade-in, appointment context.
- **Vehicle:** selected stock number, configuration, list price, condition, days in stock, customer fit explanation.
- **Price:** list price, discount, taxable fictional fees, trade allowance, deposit, out-the-door total.
- **Finance:** cash/term options, estimated payment, total cost, approval confidence, selected protection/add-ons.
- **Dealer result:** gross vehicle margin, estimated backend/accessory margin, total deal margin, reputation/compliance forecast.
- **Conversation:** current customer response, contextual actions, and an explicit `Present Offer` button.

Use a confirmation preview that says what the customer will see. The player must not need to infer hidden fees to understand the outcome.

### 18.2 Appraisal model

```text
ExpectedTradeResaleValue = BaseMarketValue
  * ModelDemandMultiplier
  * SeasonalMultiplier
  * ConditionMultiplier
  * MileageMultiplier
  * TitleAndHistoryMultiplier
  - EstimatedReconditioningCost
  - RiskReserve
```

The player sees ranges rather than exact hidden values at low skill. Appraisal skill, vehicle inspection, and appraiser employees narrow uncertainty. Selling a trade-in at auction is an alternate exit when it does not suit dealership inventory.

### 18.3 Finance approval algorithm

Keep it fictional/simple, with no real underwriting imitation:

```text
ApprovalConfidence = CustomerFinanceBand
                   + DepositSupport
                   + VehiclePriceFit
                   + TermRiskModifier
                   - ExistingCommitmentAbstractPenalty
```

Outcomes: `Approved`, `ApprovedWithConditions`, `NeedsAlternative`, `Declined`. If declined, provide respectful alternatives: lower-priced vehicle, larger deposit, shorter/longer term depending on fictional lender, co-buyer abstraction, or follow-up. Never mock customers for affordability constraints.

### 18.4 Compliance/risk system

Maintain `ComplianceRisk` as a dealership metric from 0–100, with audit thresholds configurable in `DifficultyDefinition`.

| Risk band | State | Effect |
| --- | --- | --- |
| 0–24 | Healthy | Normal operation; trust benefits for transparency. |
| 25–49 | Watch list | Warning messages; more review sensitivity. |
| 50–74 | Elevated | Chance of fictional audit/complaint event; staff morale concern. |
| 75–100 | Critical | Fines, restricted add-on options, corrective objective. |

Compliance rises from labeled questionable actions, ignored customer complaints, inconsistent disclosures, and unsafe delivery behavior. It falls through transparent sales, correction/refund events, staff training, resolved complaints, and time. Include an end-of-day explanation breakdown; never change it invisibly.

### 18.5 Example consequences for questionable choices

| Fictional action | Immediate effect | Possible later effect |
| --- | --- | --- |
| Add `Mystery Protection Bundle` | Higher potential margin | Customer challenges it, refund/negative review. |
| Aggressively low trade estimate | Larger trade margin | Lost trust/referral or customer walks. |
| Hide cosmetic flaw until inspection | Faster pitch | Condition discovery, repair/refund, compliance increase. |
| Ceremonial paperwork fee | Small revenue | Comedy audit event; satisfaction penalty. |

Implement these as clearly labeled game choices. Do not phrase UI as instructions for real-world misconduct.

---

## 19. Economy Starting Values and Balance Targets

All figures below use fictional in-game currency (`$`) and are starting tuning targets, not immutable constants.

### 19.1 New game baseline

| Item | Suggested value |
| --- | ---: |
| Starting cash | $82,000 |
| Starting sellable cars | 3 |
| Initial inventory value | $47,000–$55,000 |
| Daily fixed property/utilities | $380 |
| First employee wage | $115–$180/day |
| Basic car carrying cost | $12–$32/day |
| First lobby décor cost range | $150–$2,500 |
| Basic marketing campaign | $750–$3,000 |
| First meaningful property upgrade | $12,000–$28,000 |

The player should be able to make a positive early sale through good play, have enough runway for one mistake, and understand carrying cost by day 3–5. Do not start with debt unless challenge difficulty is selected.

### 19.2 Target sale cadence

| Campaign stage | Target average volume | Target gross profit | Design purpose |
| --- | --- | --- | --- |
| Week 1 | 2–4 sales/week | $1,000–$2,500/sale | Teach loop, avoid starvation. |
| Early growth | 4–7 sales/week | $1,500–$3,500/sale | Support first employees/upgrades. |
| Midgame | 7–12 sales/week | $2,000–$5,000/sale | Encourage specialization. |
| Late game | 10–18 sales/week | varies | Let automation/event strategy matter. |

These are balance telemetry targets, not guarantees. Account for difficulty and player strategy.

### 19.3 Price tiers

| Tier | Typical acquisition | Typical sale list | Examples |
| --- | ---: | ---: | --- |
| Entry | $7k–$20k | $9k–$25k | Hatch, compact sedan, compact truck. |
| Mainstream | $18k–$42k | $22k–$50k | Crossover, midsize sedan, mid pickup. |
| Premium | $38k–$80k | $45k–$96k | Luxury SUV/sedan, EV, HD truck. |
| Specialty | $60k–$120k | $72k–$145k | Rare allocation/performance collectible. |

Balance margins against reconditioning, advertising, finance costs, staffing, carrying costs, and chance of unsold stock. Do not let a single premium sale trivialize all progression.

### 19.4 Event and marketing ROI

- Basic campaigns should be measurable within 2–5 game days through lead count and traffic source.
- Events must generate both immediate traffic and long-term reputation/CRM contacts.
- Avoid guaranteed profit. The player should choose campaign based on current inventory and capacity.
- Add report attribution: `Walk-in`, `Radio`, `Social`, `Referral`, `Event`, `Drive-by`, `Returning Customer`.

---

## 20. Content Production Checklist

### 20.1 Environment asset sets

Build modular kits rather than unique meshes for every building.

- Dealership: exterior walls, glass storefront, roof variants, showroom floor, office walls, service bay, ramps, signage mounts, lot curbs, parking paint, fences, lights, bollards.
- Lobby: desks, chairs, couches, plants, rugs, coffee/vending, kid zone, décor shelves, TV, fish tank, display signs.
- Service/detail: lifts, toolboxes, wash equipment, vacuum, tire rack, parts shelving, floor drains, work lights.
- Town: storefront façades, pavement, curbs, street furniture, gas station, diner, street signs, crosswalks, bus stops.
- Forest: conifers, decididuous trees, rocks, logs, ferns, grass, water, bridges, guardrails, trail signs.
- Road: highway/town/gravel material sets, lane markings, intersections, road decals, puddles, skid marks.

### 20.2 Vehicle asset checklist per model

- Concept/orthographic sheet and legal fictional design review.
- Exterior mesh, simple interior, wheels, doors/hood/trunk/bed, lights, dashboard.
- LOD0/LOD1/LOD2, colliders, occluder setup, shadow settings.
- Paint/interior/wheel/trim material variants.
- Optional mesh anchors and compatibility data.
- Driver/passenger/inspection/fuel/charging/cargo anchor transforms.
- Damage/dirt/wetness material states.
- Engine/motor, horn, door, indicator, tire, wind audio links.
- Handling profile and camera profile.
- TestArena test card signed off for physics, enter/exit, UI labels, parking dimensions, NPC route compatibility, save/load.

### 20.3 Character/content minimums

- 20–30 modular civilian appearance combinations at launch.
- 8–12 voice/bark sets or text-only expandable dialogue sets.
- 10+ customer archetypes with at least 15 needs/personality combinations each.
- 8 employee role visual variants and 3–5 candidate traits per role.
- 60+ décor items across functionality/style/comedy categories.
- 10 launch world events, 8 marketing campaigns, 20 weekly objectives.
- 150+ short contextual barks distributed across browsing, walkarounds, test drives, negotiation, service, and events.

### 20.4 Writing constraints

- Write dialogue in short interchangeable blocks tagged by context, archetype, mood, vehicle class, feature, and outcome.
- Every joke must still communicate gameplay information or character; avoid random noise.
- Give customers a reason for their preferences and use respectful humor.
- Ensure serious customer moments (budget limits, safety concerns, family needs) are handled kindly.
- Review every questionable-tactics line to ensure it reads as fictional satire with visible downside, not real-world advice.

---

## 21. Exact Data Definitions and State Machines

### 21.1 Key enumerations

```csharp
public enum VehicleSaleStatus
{
    Ordered, InTransit, DeliveredAwaitingInspection, InReconditioning,
    ReadyForSale, Reserved, InTestDrive, InNegotiation,
    SoldAwaitingPickup, DeliveredToBuyer, Auctioned, Returned, Damaged
}

public enum CustomerJourneyState
{
    Lead, Scheduled, Arrived, Browsing, Greeting, NeedsDiscovery,
    VehicleMatch, Walkaround, AwaitingTestDrive, TestDrive,
    PostDrive, Negotiating, FinanceReview, Contracting, Delivery,
    FollowUp, Completed, Left
}

public enum EmployeeTaskType
{
    MoveVehicle, WashVehicle, DetailVehicle, RefuelOrCharge,
    InspectVehicle, RepairVehicle, RetrieveKey, ReturnKey,
    GreetCustomer, AssistWalkaround, FollowUpLead,
    PrepareDelivery, RunCampaign, RestockLobby, CleanLobby
}
```

### 21.2 Runtime state requirements

`GameSaveData` must contain a save version, game seed, date/time, difficulty/accessibility settings, cash/metrics, dealership state, all active vehicle/customer/employee/deal records, calendar events, world weather, and completed tutorial/unlock flags.

`DealershipState` must contain property upgrades, lot slot state, room scores, placed décor IDs/transforms, featured vehicles, open/closed state, marketing campaigns, policies, and active job queue.

`DealData` must capture a snapshot of selected vehicle/trade/customer/deal terms at each negotiation round so save/load, cancellation, audit events, and reports remain reliable.

### 21.3 Transaction safety

Every money-changing operation follows this sequence:

1. Validate that required state and funds/options exist.
2. Build a transaction preview/result object.
3. Show confirmation if player initiated and irreversible.
4. Apply state changes as one domain transaction.
5. Publish an event and write audit/report entry.
6. Trigger autosave for major transactions.

Never deduct money before checking configuration validity, lot capacity, unlock requirements, or customer/deal state. Do not let UI button double-clicks create duplicate orders/sales; disable buttons while transaction resolves and guard domain operations with state validation.

### 21.4 State-machine implementation rule

Keep all state transition validation in domain methods, for example:

```text
CanBeginTestDrive(vehicle, customer, key) -> Result
BeginTestDrive(...) -> Result<TestDriveSession>
CompleteTestDrive(session, outcome) -> Result
CanPresentDeal(deal) -> Result
CommitSale(deal) -> Result<SaleReceipt>
```

Scene scripts should request transitions and present outcomes; they must not directly set `vehicle.status = Sold` or `customer.state = Completed`.

---

## 22. Visual Polish and Player Experience Plan

### 22.1 Lighting and weather art pass

- Establish a recognizable dealership “golden hour” look for trailers/screenshots, while gameplay supports all times.
- Use cool forest shadows and warm building/showroom interiors for contrast.
- Make wet asphalt, puddle reflections, and car paint readable without expensive full-scene reflections.
- Ensure all interactive car colors remain distinguishable at night/rain; add contextual lighting near keys, doors, and vehicle inspection points.
- Use weather particles selectively by zone/interior state to avoid particles inside buildings.

### 22.2 Camera and animation polish

- First-person has subtle head movement but no forced bobbing; provide toggle/slider.
- Vehicle camera smoothly follows with per-car spring profile; prevent clipping using camera collision.
- Key handoff, car-door opening, customer sitting, delivery photo, and deal celebration deserve authored animation beats.
- Skip/reduce long repeated animations after the first few times. A player should not wait through identical paperwork animations for hundreds of deals.

### 22.3 Feedback language

Use layered feedback for every important action:

- World feedback: NPC animation, car light/door, key cabinet hook state, receipt printer, signage.
- Audio feedback: key jingle, UI confirmation, engine start, deal-close chime, staff radio call.
- UI feedback: toast, updated task, card state, money/reputation animation.
- Report feedback: clear day-end causality, e.g., “$1,850 profit; +4 reputation from transparent deal; -$80 carrying cost.”

### 22.4 First-hour delight moments

Plan specific authored moments:

1. First vehicle delivery reveals paint in morning sun.
2. First precise parking has assist lines and a satisfying slot confirmation.
3. First customer test drive passes lake overlook and they make a memorable comment.
4. First sale creates a visible delivery bow/photo and office dashboard update.
5. First decoration visibly transforms the bare lobby.
6. First employee gives a small useful autonomous action and personality bark.

These establish the fantasy before management complexity grows.

---

## 23. QA Gates and Acceptance Criteria by System

### Inventory

- Any configured order has correct price, options, delivery ETA, and compatible prefab visuals.
- No car can occupy two lot slots or be sold while in a test drive/service state.
- Lot planner flags blocked paths but never invalidates a previously valid save on load.
- Condition, fuel, damage, price, and slot survive save/load and scene streaming.

### Customers/sales

- Every customer either progresses, waits with explanation, follows up, or exits; no state can remain permanently stuck.
- Customer comments never reference vehicle options that are absent.
- Negotiation outcomes display why trust/mood/profit/reputation changed.
- A sale only commits once and transfers vehicle, money, customer history, and reports atomically.

### Test drives

- Keys cannot be duplicated or lost permanently without recovery state.
- NPC driver can handle every launch route/vehicle or safely hand control to player.
- Session cancellation, crash, stuck recovery, and day close have defined state restoration.
- Returned vehicle receives fuel/condition/odometer updates exactly once.

### Employees

- Workers never accept impossible jobs; they report blocked reason.
- A task is owned by one employee at a time and can be cancelled/reassigned safely.
- Wage, morale, fatigue, task results, and training persist through save/load.
- Automation has visible policies and logs why it took an action.

### UI/accessibility

- Keyboard, mouse, and controller complete full tutorial and sale.
- Every color-coded state has icon/text alternative.
- UI remains functional at supported scale/resolution and does not trap focus.
- Dialogue/tutorial/cinematic sequences can be paused or skipped as appropriate.

### Performance

- Profile dealership during a peak event, town test drive in rain, and full evening lobby.
- Check CPU, GPU, GC allocations, memory, scene load, and save/load time separately.
- Maintain a repeatable benchmark scene and hardware test matrix.

---

## 24. Post-Launch Expansion Ideas (Do Not Block Launch)

- Second dealership location with different climate/market and shared inventory transfer.
- Seasonal map variants and holiday events.
- Service/repair department as a deeper playable business.
- Classic vehicle restoration and collector events.
- Used-car online listings and delivery logistics.
- Additional vehicle packs and specialty categories such as vans, sports cars, and fleet vehicles.
- Photo mode, custom dealership signs, and approved community decoration/mod support.
- Optional challenge scenarios: no-debt run, truck specialist, luxury boutique, ethical-only campaign, winter survival.

These may only begin after the core launch loop is stable, playable for 20+ in-game days, and tested with representative new players.

---

## 25. The `Supermarket Simulator` Feel: Direct Design Translation

The moment-to-moment feel should borrow the satisfying **physical retail rhythm** of a supermarket-management simulator, while making every action authentically car-dealership-specific. The player begins by doing nearly everything themselves, sees their work in the physical space, makes decisions through a computer and supplies, and gradually hires people to handle repetitive labor while retaining high-value choices and customer moments.

### 25.1 What to preserve from the retail-management fantasy

| Supermarket-style feeling | Car-dealership translation |
| --- | --- |
| Ordering products at a computer | Configure/order vehicles, accessories, supplies, furniture, signs, and marketing. |
| Receiving cartons at a loading zone | Accept vehicle carrier deliveries, parts shipments, décor pallets, and office supplies. |
| Stocking shelves manually | Drive/display cars in lot slots, attach price tags, stage interiors, stock accessory displays. |
| Customers browse aisles | Customers walk lot rows/showroom, open doors, inspect cars, compare tags, wait in lobby. |
| Scanning/checkout | Review deal desk, collect trade details, select finance option, print/complete fictional contract, deliver keys. |
| Expanding store and aisles | Pave lots, add showroom wings, service bays, desks, offices, covered display zones. |
| Employees automate restocking/checkout | Attendants move/prep cars, sales staff greet, finance staff process paperwork, managers coordinate. |
| Balancing stock/cash/space | Balance inventory carrying costs, demand, parking capacity, staff wages, upgrades, and cash flow. |

### 25.2 Required tactile actions

The game must provide enough direct, satisfying physical interactions that the dealership feels owned by the player:

- Carry a key ring/fob from cabinet to vehicle; hooks in the cabinet visibly become empty/full.
- Open car doors, hoods, trunks, tailgates, and charge/fuel doors during inspection or customer walkarounds.
- Get into cars, start them, reverse from the delivery pad, align with parking guides, and switch off/lock them.
- Wash a vehicle using an accessible spray/foam/vacuum interaction or delegate it; show dirt visibly disappear.
- Place a tabletop price stand/window sticker on a displayed car; the price appears in the world.
- Move delivery cones, event signs, flags, display stands, and selected lightweight décor in build mode.
- Use office equipment: sit at computer, print a deal folder, pick up a key packet, hand keys to buyer.
- Perform a short delivery presentation: remove cover/bow, point out controls, take optional customer photo.

Do not require lengthy realism rituals after they have been learned. Use contextual shortcuts and employee delegation, and skip repeated animations after first use. A player who wants the cozy hands-on experience can remain manual; a player focused on strategy can progressively automate.

### 25.3 Physical-to-digital loop

Every major computer action must create a visible or actionable world result:

| Computer action | World result |
| --- | --- |
| Place vehicle order | Delivery appears on calendar, then carrier arrives at receiving lane. |
| Raise/list price | Window sticker/lot stand updates and customers react over time. |
| Assign parking move | Employee walks to key cabinet, enters car, moves it, and completes slot state. |
| Purchase couch or sign | Delivery pallet or build preview appears; item is placed in lobby/lot. |
| Start campaign | Billboard/social/radio representation changes; leads reference source. |
| Schedule appointment | Customer arrives at front door, appears in CRM, receives lobby reservation. |
| Hire employee | Candidate arrives for orientation and begins visible shift behavior. |
| Start reconditioning | Car enters bay/task queue, with visible progress and changed presentation. |

Avoid systems that only update numbers without a physical representation unless that representation would be unreasonable (for example, a market index). This is key to the accessible, satisfying simulator feel.

### 25.4 Store-opening pacing model

The first campaign phase should mimic the rewarding cadence of opening, serving customers, restocking, and closing a small store:

1. **Preparation window:** inspect inventory, clean, position featured cars, check appointments.
2. **Open floor window:** greet customers, guide browsing, handle test drives and deals.
3. **Operational interruptions:** deliveries, keys overdue, a vehicle needing fuel, an employee question, event setup.
4. **Close and reflect:** revenue report, expenses, customer review, stock aging, next-day opportunity.
5. **Growth choice:** spend limited cash on one visible improvement, one useful hire, or more inventory.

The player should have 2–4 meaningful decisions in an average early-game day, not an overwhelming stream of emergencies. Midgame increases simultaneous demands through higher customer count and multiple departments, then employees restore manageability.

### 25.5 Simulated retail details that create immersion

Add small non-essential details that make the space feel alive:

- Customers leave coffee cups, brochures, and occasional umbrella props in designated cleanup locations.
- Car window stickers flutter slightly in wind; flags and balloons react to weather.
- Sold vehicles have a temporary `SOLD` tag and move to a delivery area, reducing available browsing stock.
- Staff clock in, get coffee, use computer stations, take breaks, and return keys.
- A delivery carrier may occupy the lane until accepted; it should not vanish instantly.
- Lobby TV cycles fictional ads/local weather/vehicle feature loops.
- Customers take photos of cars they like and later reference them in messages.
- The owner’s office gathers framed customer photos, awards, humorous notices, and sales milestones.

These details must never create hidden maintenance chores. They are optional flavor or are folded into employee tasks such as `Clean Lobby` and `Restock Hospitality`.

---

## 26. Complete Player Interaction, Control, and Camera Specification

### 26.1 Player modes

The player controller has five explicit modes. Entering/exiting any mode must save/restore input maps cleanly.

| Mode | Camera | Movement | Main interactions |
| --- | --- | --- | --- |
| On foot | First person by default; optional close third-person | Walk, sprint, crouch optional | Talk, use, carry keys, enter vehicles, build. |
| Driving | Cockpit and chase cameras | Vehicle physics | Drive, signal, lights, horn, exit. |
| Passenger | Passenger-seat camera | No vehicle steering | Conversation, route selection, emergency player takeover. |
| Computer/desk | Fixed/in-world or fullscreen UI | Cursor/UI navigation | Management apps, reports, orders. |
| Build mode | Elevated orbit/top-down | Pan/rotate/zoom | Preview/place/move/store décor and layout anchors. |

The game must never leave two competing controllers active. For example, opening the computer disables first-person movement and locks the player to an exit prompt; entering passenger mode disables driving input but keeps dialogue interaction active.

### 26.2 Interaction prompt hierarchy

At most one primary interaction prompt appears at a time. Resolve candidates in this order:

1. Active tutorial/objective interaction.
2. Safety-critical action (exit burning/stuck vehicle, return active test-drive key).
3. Current conversation/test-drive action.
4. Direct crosshair target within range.
5. Nearby contextual fallback.

Prompt format:

```text
[E] Retrieve key: Briar Hearth — Stock #014
  Hold [F] to inspect key status
```

Do not show vague prompts such as `Interact` if a specific action can be described. On controller, show the mapped button icon plus action text. Offer a hold-duration setting for accessibility.

### 26.3 On-foot movement values

Suggested starting values, exposed in a `PlayerMovementConfig`:

| Field | Default |
| --- | ---: |
| Walk speed | 3.4 m/s |
| Sprint speed | 5.4 m/s |
| Interaction range | 2.2 m |
| Talk range | 2.8 m |
| Vehicle-enter range | 1.8 m near valid door anchor |
| Item/key pickup range | 1.6 m |
| Default FOV | 80° |

Do not include hunger, thirst, sleep, weapon, or combat systems. This is a workplace/business sim. Sprint is for convenience, not stamina management.

### 26.4 Key and item handling

Keys are important physical props but should not become inventory-management tedium.

- Player may carry one active key ring visually in hand and an abstract secure key pouch with up to 10 fobs.
- Key cabinet remains source of truth. Picking up a key calls `CheckoutKey`; returning calls `CheckinKey`.
- A key icon shows stock number/model, status, and current holder. The physical model updates by vehicle class/brand color.
- While carrying an active key, contextual prompt prioritizes the matching vehicle/customer handover action.
- Prevent dropping keys anywhere in the map in the launch build. `Misplaced` means checked out without a holder/location after an intentional scripted event; resolve through locator/task flow.
- Key packets for completed deals contain the purchased car’s fob, optional accessory key, and delivery checklist; they cannot be confused with test-drive keys.

### 26.5 Vehicle entry/exit

- Show valid door entry highlight only when space/path is clear.
- Entering vehicle plays a short animation once, then blends faster on repeat interactions.
- If customer is driver, player enters passenger seat; if player is driver, customer chooses a valid passenger seat.
- Doors close automatically after a configurable delay unless player manually closes them; avoid vehicles driving with every door open due to animation path edge cases.
- Exiting requires stopped vehicle, valid nearby ground, and unlocked state. If blocked, show a specific reason and choose another door/spot.

### 26.6 Build mode interaction rules

Build mode uses zones rather than fully free construction:

- **Indoor furniture zones:** floor grid/room bounds; collisions and egress constraints checked.
- **Outdoor décor zones:** pavement/landscape anchors; protect driving paths, fire lanes, lot slots, and sidewalks.
- **Functional anchors:** desk, computer, service lift, signage, lighting, display podium; items snap to compatible anchors.
- **Lot slots:** vehicle-specific, not generic décor placement. Cars should use parking slot logic.

Placement validation states: `Valid`, `Blocked`, `Outside Zone`, `Needs Upgrade`, `Obstructs Path`, `Insufficient Funds`, `Duplicate Limit`.

Show why invalid placement fails in text. Store transform, rotation, item ID, and optional color/material selection in saved data.

### 26.7 Map, phone, and pause design

The player has a phone/clipboard shortcut with no immersion-breaking complex smartphone simulation:

- Current tasks and objective tracker.
- Today’s appointments and employee alerts.
- Current customer notes and active test-drive route.
- Quick map, route marker, dealership return button.
- Key status and vehicle lookup.
- Time/weather snapshot.

The full pause menu includes save/load, accessibility, controls, photo mode if unlocked, help glossary, and return to main menu. In standard difficulty, a phone does not pause; pause menu does. Management computer behavior is difficulty configurable.

---

## 27. Deep Vehicle Specification: Every Launch Model

Each model needs a clear mechanical identity, market niche, visual silhouette, customer use cases, stock risk, and available configuration set. These references are fictional; create original body styling and branding.

### 27.1 Alder `Sprig` — compact hatchback

- **Role:** cheapest reliable commuter; first low-risk stock vehicle.
- **Visual language:** short wheelbase, cheerful rounded nose, upright cabin, large greenhouse, playful paint colors.
- **Powertrains:** 1.5L petrol FWD, 1.5L hybrid FWD.
- **Trims:** `Seed`, `Leaf`, `Bloom`.
- **Packages:** city tech, cold weather, cargo organizer, appearance roof accent.
- **Customers:** students, first-time buyers, fuel-conscious commuters, retirees downsizing.
- **Handling:** nimble at low speed, modest acceleration, visible body roll, excellent parking feel.
- **Stock behavior:** low margin but dependable demand, low carrying cost, common trade-in.
- **Walkaround hooks:** fold-flat rear seats, small cargo well, fuel economy display, compact turning radius.

### 27.2 Alder `Venture` — compact sedan

- **Role:** tutorial sedan; safe, broad-demand used-car workhorse.
- **Visual language:** conservative three-box sedan, clean headlights, practical interior, understated colors.
- **Powertrains:** 1.8L petrol FWD, 2.0L hybrid FWD.
- **Trims:** `Base`, `Comfort`, `Touring`.
- **Packages:** driver assist, winter, convenience, fleet appearance.
- **Customers:** commuters, small families, price-sensitive buyers, rideshare/fleet fictional leads.
- **Handling:** predictable, soft suspension, low drama; good vehicle for first test drive.
- **Stock behavior:** quick turnover when fairly priced; low differentiation means price competition.
- **Walkaround hooks:** trunk opening, rear-seat space, safety display, simple infotainment.

### 27.3 Meridian `Solace` — midsize sedan

- **Role:** value-rich mainstream sedan for comfort-conscious families.
- **Visual language:** longer hood, comfortable cabin, tasteful chrome substitute trim, mature colors.
- **Powertrains:** 2.5L petrol FWD/AWD, hybrid FWD.
- **Trims:** `Standard`, `Comfort`, `Grand Touring`.
- **Packages:** premium audio, heated seats, safety suite, panoramic roof.
- **Customers:** families without SUV needs, long-distance commuters, comfort-oriented shoppers.
- **Handling:** stable highway ride; hybrid has smoother low-speed response.
- **Stock behavior:** strong broad demand but competes against crossovers; correct package matters.
- **Walkaround hooks:** rear legroom, trunk, rear vents, quiet cabin, hybrid efficiency.

### 27.4 Meridian `Apex` — sport sedan

- **Role:** accessible performance model that makes demonstration drives exciting.
- **Visual language:** sharp grille, lower stance, contrast wheels, optional spoiler, sporty interior stitching.
- **Powertrains:** turbo 2.0L AWD, turbo 3.0L AWD performance.
- **Trims:** `Sport`, `Trackline`, `Apex RS`.
- **Packages:** adaptive suspension, performance brake, appearance, cold weather.
- **Customers:** enthusiasts, young professionals, return buyers seeking fun.
- **Handling:** quick turn-in, stronger brakes, higher wet/gravel traction sensitivity.
- **Stock behavior:** higher margin/longer aging risk; must have matching route/presentation.
- **Walkaround hooks:** drive-mode selector, bolstered seats, performance wheels, launch/traction explanation.

### 27.5 Rook `Comet` — coupe

- **Role:** style-forward used-car magnet with emotional sales flow.
- **Visual language:** dramatic two-door profile, long doors, compact rear seats, bold paint.
- **Powertrains:** turbo 2.0L RWD, V6 RWD (rare trim).
- **Trims:** `Orbit`, `Comet S`, `Nightfall`.
- **Packages:** appearance, premium audio, handling, black-out trim.
- **Customers:** enthusiasts, image buyers, nostalgic shoppers, impulsive event traffic.
- **Handling:** lively rear-driven feel, requires gentle traction assist in rain.
- **Stock behavior:** broad emotional appeal but weaker practical FitScore; color and wheels matter heavily.
- **Walkaround hooks:** body line, driver seating, trunk opening, sport exhaust, rear-seat honesty.

### 27.6 Rook `Voltline` — electric sedan

- **Role:** tech-forward EV with meaningful charging/range conversations.
- **Visual language:** smooth grille-less front, aerodynamic wheels, glass roof option, digital cabin.
- **Powertrains:** single-motor RWD, dual-motor AWD.
- **Trims:** `Current`, `Long Range`, `Pulse`.
- **Packages:** cold weather battery conditioning, driver-assist, charging bundle, performance.
- **Customers:** tech researchers, commuters, environmentally minded buyers, premium shoppers.
- **Handling:** immediate torque, low center of mass, regenerative braking setting.
- **Stock behavior:** high inquiry count; close rate depends on player explaining range/charging truthfully.
- **Walkaround hooks:** charge port, route/range screen, front storage compartment, home-charge accessory.

### 27.7 Briar `Hearth` — small crossover

- **Role:** high-volume compact SUV; key early/midgame profit engine.
- **Visual language:** friendly upright crossover, practical cladding, light interior option.
- **Powertrains:** 2.0L FWD/AWD, hybrid AWD.
- **Trims:** `Core`, `Trail`, `Comfort`.
- **Packages:** family, cold weather, cargo, appearance.
- **Customers:** small families, commuters, dog owners, first SUV buyers.
- **Handling:** easy visibility, mild body roll, forgiving turning/parking.
- **Stock behavior:** stable demand; should teach that correct color/options increase conversion.
- **Walkaround hooks:** liftgate, rear-seat fold, cargo tie-downs, AWD mode, child-seat anchors.

### 27.8 Briar `Northstar` — midsize SUV

- **Role:** family benchmark with three-row option.
- **Visual language:** wider, polished SUV, roof rails, configurable second-row/third-row cabin.
- **Powertrains:** 2.5L FWD/AWD, hybrid AWD.
- **Trims:** `Base`, `Family`, `Limited`.
- **Packages:** third row, towing, rear entertainment, premium comfort, winter.
- **Customers:** growing families, multi-passenger households, road-trip buyers.
- **Handling:** composed, higher mass, smooth ride; third row affects cargo demonstration.
- **Stock behavior:** good margins and strong seasonal events, but configuration mismatch can cause aging.
- **Walkaround hooks:** third-row access, cupholders, liftgate, towing rating, rear climate.

### 27.9 Briar `Summit` — luxury SUV

- **Role:** premium statement vehicle and showroom centerpiece.
- **Visual language:** refined surfacing, rich interior materials, dramatic lighting signature.
- **Powertrains:** turbo 3.0L AWD, hybrid AWD.
- **Trims:** `Reserve`, `Signature`, `Summit Black`.
- **Packages:** executive rear seat, premium audio, technology, towing, appearance.
- **Customers:** affluent families, executives, status-focused buyers.
- **Handling:** quiet, smooth, stable; camera and audio emphasize cabin calm.
- **Stock behavior:** high carrying cost; requires pristine presentation, good salesperson skill, premium showroom.
- **Walkaround hooks:** ambient lighting, rear comfort, sound system, soft-close fiction, cargo/luxury materials.

### 27.10 Timber `Trailmark` — off-road SUV

- **Role:** rugged forest setting icon; demonstrates terrain and outdoor accessories.
- **Visual language:** boxy stance, visible skid plates, roof rails, all-terrain wheels, removable-looking cargo accessories.
- **Powertrains:** 2.4L AWD, turbo 2.4L AWD.
- **Trims:** `Trail`, `Ridge`, `Overland`.
- **Packages:** off-road, roof camp, towing, cold weather, recovery accessory.
- **Customers:** outdoors enthusiasts, rural residents, adventure families.
- **Handling:** tall body, durable suspension, good gravel grip, louder road noise.
- **Stock behavior:** spikes in rain/autumn/outdoor events; can be oversupplied if player blindly follows theme.
- **Walkaround hooks:** terrain modes, ground clearance, roof rails, rear cargo, towing points.

### 27.11 Timber `Sable` — hybrid crossover

- **Role:** practical eco crossover with low ownership cost narrative.
- **Visual language:** sleek crossover, understated aerodynamics, warm earth-tone palette.
- **Powertrains:** hybrid FWD, hybrid AWD.
- **Trims:** `Eco`, `Touring`, `Woodland`.
- **Packages:** technology, winter, cargo, comfort.
- **Customers:** fuel-conscious families, eco-focused commuters, cautious practical buyers.
- **Handling:** smooth/quiet around town, modest acceleration, stable ride.
- **Stock behavior:** excellent resale and low aging risk but thin margin due to high demand/wholesale price.
- **Walkaround hooks:** consumption display, cargo, drive modes, quiet startup explanation.

### 27.12 Ironpeak `Hauler 150` — full-size pickup

- **Role:** mainstream truck with extensive configuration depth.
- **Visual language:** broad grille, high hood, multiple cab/bed lengths, work/luxury split.
- **Powertrains:** 3.5L petrol RWD/4WD, turbo V6 4WD, hybrid 4WD.
- **Trims:** `Work`, `XLT-equivalent fictional Trail`, `Lariat-equivalent Crest`, `Ranch`.
- **Packages:** towing, bed utility, off-road, luxury, fleet, snow prep.
- **Customers:** contractors, rural families, towing/recreation buyers.
- **Handling:** heavy mass, long braking, high seating, towing capacity UI.
- **Stock behavior:** strong profit potential; large footprint/carrying cost and package complexity create risk.
- **Walkaround hooks:** bed, tie-downs, tailgate, tow hitch, rear-seat cab space, payload/tow display.

### 27.13 Ironpeak `Forge HD` — heavy-duty pickup

- **Role:** expensive commercial/trailer specialist.
- **Visual language:** massive proportions, dual rear wheel rare option, industrial grille, rugged bed.
- **Powertrains:** turbo diesel-like fictional engine 4WD, heavy petrol 4WD.
- **Trims:** `Chassis`, `Work HD`, `Forge Reserve`.
- **Packages:** fifth-wheel, plow prep, contractor, luxury cabin.
- **Customers:** construction, farms, large trailer owners, fleet orders.
- **Handling:** very large turning radius, heavy suspension, dramatic torque/audio.
- **Stock behavior:** limited audience, high payoff, requires trained buyer/salesperson and spacious lot.
- **Walkaround hooks:** tow/haul mode, bed connection, payload chart, mirror extension, storage.

### 27.14 Canyon `Mesa` — midsize pickup

- **Role:** lifestyle truck between compact utility and full-size work truck.
- **Visual language:** athletic proportions, short/long bed, colorful off-road accents.
- **Powertrains:** turbo 2.3L RWD/4WD, hybrid 4WD.
- **Trims:** `Basecamp`, `Mesa`, `Rockline`.
- **Packages:** off-road, sport, towing, bed utility.
- **Customers:** active couples, weekend DIY buyers, light contractors.
- **Handling:** more nimble than full-size, fun forest route character.
- **Stock behavior:** trend-sensitive; sport colors/packages matter.
- **Walkaround hooks:** bed access, tailgate, tie-downs, compact maneuverability, ground clearance.

### 27.15 Canyon `Courier` — compact pickup

- **Role:** affordable utility starter model.
- **Visual language:** city-friendly size, practical squared bed, simple cabin.
- **Powertrains:** 2.0L FWD, AWD hybrid.
- **Trims:** `Utility`, `Active`, `Cargo`.
- **Packages:** city, cargo, appearance, light tow.
- **Customers:** small business, first truck buyers, commuters needing utility.
- **Handling:** easy parking, efficient, less towing/rough-road capability.
- **Stock behavior:** excellent entry demand, low margin, compact-space advantage.
- **Walkaround hooks:** bed divider, fuel economy, parking ease, cargo accessories.

### 27.16 Wayfarer `Nomad` — minivan

- **Role:** unglamorous but highly satisfying family-fit champion.
- **Visual language:** spacious, approachable, sliding-door silhouette, clever storage.
- **Powertrains:** V6 FWD, hybrid FWD/AWD.
- **Trims:** `Family`, `Touring`, `Roadtrip`.
- **Packages:** rear entertainment, family storage, winter, accessible entry fiction.
- **Customers:** larger families, caregivers, road-trip buyers, shuttle small businesses.
- **Handling:** comfortable and stable; smooth doors/cabin animations crucial.
- **Stock behavior:** reliable high-fit sales when player listens; may be overlooked if display is poor.
- **Walkaround hooks:** sliding doors, seating layout, cargo well, rear entertainment, cupholders.

### 27.17 Luxford `Regent` — luxury sedan

- **Role:** refined executive sedan, less practical but prestigious.
- **Visual language:** long hood, elegant grille, premium leather/wood-like cabin, restrained palette.
- **Powertrains:** turbo 3.0L RWD/AWD, hybrid AWD.
- **Trims:** `Executive`, `Regent`, `Premier`.
- **Packages:** rear executive, premium sound, driver assist, cold weather.
- **Customers:** executives, collectors, luxury loyalists, professional drivers.
- **Handling:** composed, quiet, rear-drive sophistication.
- **Stock behavior:** needs clean history and premium presentation; high recon sensitivity.
- **Walkaround hooks:** rear seat, materials, sound system, trunk, ride comfort.

### 27.18 Vesper `Arcadia` — sport wagon

- **Role:** rare late-game enthusiast wagon; memorable collector inventory.
- **Visual language:** low long roofline, muscular rear haunches, premium sport interior.
- **Powertrains:** turbo 3.0L AWD, performance hybrid AWD.
- **Trims:** `Touring`, `Arcadia S`, `Estate RS`.
- **Packages:** performance, cargo, premium tech, appearance.
- **Customers:** enthusiasts needing practicality, collectors, returning premium buyers.
- **Handling:** fast, planted, engaging but usable; ideal lakeside/highway route.
- **Stock behavior:** rare allocation, expensive, major prestige reward when sold well.
- **Walkaround hooks:** cargo depth, folding seats, performance controls, panoramic roof, distinctive styling.

---

## 28. Full Dealership Layout and Space Design

### 28.1 Starting lot spatial plan

Create an authored base property rather than a generic empty rectangle. The player must intuitively understand where each activity happens.

```text
Highway frontage
  ├─ Entrance drive / large sign / front-row display (8 slots)
  ├─ Main showroom and lobby (2 indoor display pads)
  │   ├─ Reception / waiting area / coffee zone
  │   ├─ Two sales desks / finance office locked initially
  │   └─ Manager office + computer + key cabinet
  ├─ Side sales lot (12 slots)
  ├─ Delivery receiving lane (2 temporary slots)
  ├─ Detail wash pad and single service bay
  └─ Staff/service rear exit and future annex boundary
```

Player arrival, customers, staff, delivery vehicles, and test drives must use separate or clearly managed paths. Do not let pedestrian entrance traffic constantly cross a moving delivery lane.

### 28.2 Space rules

- Customers begin at sidewalk/parking entrance, not by spawning inside occupied cars.
- New deliveries appear at carrier lane; vehicle must move before next carrier can use the lane.
- Test drive start/end uses a safe staging area with direct road exit.
- Sold pickup uses delivery bay; sold cars should not remain in regular browsing row after commitment.
- Service bay has an access gate that is unavailable to browsing customers except guided events.
- Employees have a break area and locker/time-clock visual, even if rest mechanics are abstract.

### 28.3 Display archetypes

Each display zone has tags that interact with vehicle/customer content:

| Zone | Capacity | Bonuses | Limitations |
| --- | ---: | --- | --- |
| Front row | 8 | Drive-by visibility, event appeal | Weather/dirt exposure. |
| Showroom pad | 2–6 by upgrade | Premium presentation, lighting, comfort | Limited size; expensive space. |
| Side lot | 12–30 by upgrade | Stock capacity | Lower browsing exposure. |
| Covered canopy | 4–10 | Weather protection, premium highlight | Upgrade required. |
| Truck row | 4–12 | Fits large slots, contractor appeal | Poor fit for compact display. |
| Clearance corner | 2–6 | Signals price focus, moves aging stock | Can reduce premium brand feel if overused. |
| Delivery bay | 1–3 | Customer satisfaction/delivery photo | Not sale browsing inventory. |

### 28.4 Layout scoring

Run a lightweight path/accessibility evaluator whenever car/decor placement changes:

- Validate each slot has a drivable ingress/egress path to road network or is marked storage-only.
- Validate each customer-accessible display has a NavMesh path to at least one door/inspection anchor.
- Count line-of-sight exposure from highway/front entrance for `Featured` vehicles.
- Penalize customer path obstruction, inaccessible doors, or blocked fire/delivery lanes.
- Do not run expensive full path calculations every frame; recalculate only on placement/build changes.

### 28.5 Building expansion presentation

Every major upgrade should have a construction transition:

1. Player purchases upgrade at computer/build board.
2. A temporary construction fence/sign appears for one or more in-game days.
3. Relevant area is partially blocked but alternatives remain available.
4. Completion morning reveals physically changed building, new functional anchors, and a short staff/customer reaction.

Do not instantly teleport entire rooms unless casual mode explicitly enables instant builds. Construction should feel rewarding without causing long inactive periods.

---

## 29. Employee AI, Hiring, and Workday Detail

### 29.1 Hiring flow

1. Open employee center and select open role slot.
2. Review 3–5 generated candidates with wage expectation, role stats, traits, availability, and short humorous bio.
3. Optionally interview with one or two questions that reveal trait/reliability information.
4. Hire, decline, or bookmark candidate; hiring has onboarding cost and start date.
5. On start date employee arrives, receives orientation, and begins a low-priority task until assigned.

Candidate traits should create manageable differences, not hidden traps. Examples: `Meticulous` (higher quality/slower), `Fast Walker` (movement tasks), `People Person` (rapport), `Vehicle Nerd` (knowledge), `Night Owl` (late shift), `Calendar Wizard` (appointment efficiency), `Overconfident` (needs supervision for complex tasks), `Union of One` (humorous morale boundary, not a real labor parody).

### 29.2 Task planning algorithm

At an interval such as every 5–10 in-game minutes or event trigger, calculate candidate jobs:

```text
TaskPriority = BasePriority
             + DeadlineWeight
             + CustomerImpactWeight
             + RevenueProtectionWeight
             + PlayerManualOverrideWeight
             - TravelTimePenalty
             - SkillMismatchPenalty
```

Assign only after checking employee shift, role permissions, capacity, path existence, required key/access, and task state. Log assignment reason in employee UI. Tasks with deadlines include test-drive prep, arrival greeting, delivery clearing, and safety repair.

### 29.3 Employee daily schedules

- Employees spawn through a staff entrance or parking zone before shift, walk to locker/time clock, then acquire task.
- They take abstract breaks based on shift length; player may improve break room to slightly improve morale/recovery.
- At end shift, in-progress noncritical task is paused/reassigned; critical vehicle/customer task finishes if close to completion.
- Absence events are rare and forecastable, creating light contingency planning rather than randomness.

### 29.4 Department boundaries

| Role | Can do without approval | Requires policy/player approval |
| --- | --- | --- |
| Lot attendant | Move/prep/clean/refuel/check keys | Move sold/reserved/high-value vehicle. |
| Detailer | Wash/photo/minor cosmetics | Spend above repair budget. |
| Sales associate | Greet/discover/walkaround/follow-up | Discount, finance finalization, trade offer. |
| Technician | Inspect/approved repair | High-cost repair or safety release override. |
| Finance manager | Draft options/document prep | Final deal if manager approval enabled. |
| Buyer/appraiser | Create estimates/source suggestions | Purchase stock above budget threshold. |
| Marketing | Draft/start approved campaigns | Spend over campaign cap. |
| General manager | Coordinate approved policies | Sell/borrow/expand without player confirmation. |

This preserves player authority as business owner while allowing meaningful automation.

### 29.5 Staff mistakes and recovery

Mistakes add personality but cannot ruin a save:

- Attendant parks featured car in side lot: player moves it back; small exposure loss.
- Detailer uses wrong photo angle: reshoot; reduced listing quality only.
- Salesperson promises a feature they misunderstood: player corrects it; trust choice.
- Technician discovers extra repair: choose approve/decline/auction.
- Marketing campaign targets wrong audience: reduced ROI; learn/report why.

Make causes visible, tied to skill/training/workload, and prevent high-impact mistakes on employees with proper certification unless part of a clearly telegraphed event.

---

## 30. Content Library: Decorations, Supplies, Accessories, and Unlockables

### 30.1 Decoration catalog by tier

**Starter:** folding chairs, basic desk, plastic plant, used coffee machine, small rug, poster frame, price stand, simple flags, fluorescent light upgrade, waiting table.

**Growing:** couch sets, indoor trees, branded floor mats, local-art wall set, coffee bar, vending machine, TV, children’s table, better desk, brochure rack, decorative pendant lights, exterior benches, landscaping planters.

**Premium:** leather lounge chairs, fireplace feature wall, aquarium, espresso bar, digital vehicle display, premium podiums, custom wall signage, ambient light strip, executive desk, covered outdoor canopy.

**Comedic prestige:** giant chrome key sculpture, inflatable `Marty Margin` variants, award wall for “Most Adequate Dealership,” animatronic handshake station, miniature forest diorama, suspiciously motivational neon sign, weather-resistant dancing balloon arch.

Every item defines price, category, placement zone, footprint, comfort/professionalism/style effects, maintenance cost if any, required upgrade, and available material variants.

### 30.2 Dealership supplies

Supplies are intentionally light-management, not a survival inventory grind. Maintain only items that impact customer-ready state:

- Cleaning solution/detailing supplies.
- Printer paper/key packets.
- Coffee/snack supplies.
- Fuel/charging credit abstraction.
- Temporary promotion material (banners/balloons).
- Basic accessories inventory.

Use reorder thresholds and optional auto-purchase after early tutorial. Shortage must create understandable small penalties, not make game impossible: no printer paper means digital contract fallback, no coffee means a tiny comfort penalty, no detailing solution queues wash tasks.

### 30.3 Accessory catalog

Accessories can be ordered for stock or included in deals. They must match vehicle compatibility tags.

| Category | Examples | Customer/gameplay fit |
| --- | --- | --- |
| Protection | all-weather mats, cargo liner, mud flaps | Weather/family/outdoor; small satisfaction. |
| Utility | hitch, roof rack, bed liner, cargo divider | Truck/SUV/work/outdoor; direct use-case match. |
| Comfort | remote starter fiction, seat accessories, sunshade | Cold weather/commute; customer comfort. |
| Technology | dashcam, phone mount, charging kit | Tech/commuter; modest margin. |
| Appearance | wheels, stripes, tint, lighting | Enthusiast/style; inventory differentiation. |
| EV | home charging consultation/bundle abstraction | EV buyer confidence; must be clearly explained. |

Install time and staff skill must be considered. Do not promise an accessory is fitted until a task completes.

### 30.4 Unlock presentation

When player reaches an unlock, show:

- What was unlocked.
- Why it matters in one sentence.
- Where to use/find it.
- Any immediate recommended action.

Example: “**Level 3: Lot Attendant unlocked.** Hire one in Employee Center to automate vehicle moves, washes, and key retrieval. Your current delivery lane is blocked—this is a good first assignment.”

---

## 31. User Interface Screen-by-Screen Specification

### 31.1 Dashboard

Top bar: current date/time/weather, cash, reputation, compliance, XP/level, open/closed state. Main modules: today’s schedule, urgent tasks, active customers, active test drives, deliveries, cash snapshot, market headline, employee exceptions. Show no more than five urgent cards before a `View All` link.

### 31.2 Inventory manager

Columns: thumbnail, stock number, model/trim, acquisition source/cost, list price, market reference, days in stock, condition, cleanliness, fuel/charge, lot position, state, demand tag, assigned employee task. Filters: class, price tier, state, days-in-stock bucket, condition, demand, lot, featured, reserved, custom order. Selecting card opens:

- Configuration and actual installed options.
- Cost/value/history.
- Condition/reconditioning checklist.
- Price adjustment and promotion settings.
- Location/move assignment.
- Customer interactions/test-drive history.
- Photo/listing quality.
- Sell to auction/hold/reserve actions with confirmation.

### 31.3 Order builder

Left: brand/model catalog filtered by unlock/class. Center: trim/options/color/interior/wheels, compatibility warnings, 3D turntable or high-quality render. Right: dealer invoice, suggested retail, cash/floorplan effect, demand outlook, delivery ETA, lot capacity warning, purchase confirmation. Preserve chosen options when player backs out or switches paint. Clearly mark unavailable requirements.

### 31.4 CRM

Tabs: `Today`, `Leads`, `Appointments`, `Active`, `Follow-Up`, `Past Customers`, `Reviews`. Customer detail screen shows portrait, history, sources, discovered needs, notes, selected vehicles, current mood, next task, follow-up preference, relationship score, and active deal summary. Do not expose hidden exact willingness-to-pay values; unlock more qualitative insight through skills.

### 31.5 Employee center

Roster list: current task, shift, morale, fatigue, wage, role, level. Employee detail: traits, stats, task history, training, schedule, performance feedback, task permissions. Candidate tab has compare mode. Automation tab uses plain-language toggles and priority order—not a complex programming interface.

### 31.6 Reports

Provide simple summary first and optional charts/drill-down second:

- Daily/weekly/monthly P&L.
- Cash flow and projected bills.
- Sales by model/class/source.
- Inventory age and estimated margin.
- Customer funnel and lost-sale reasons.
- Employee productivity/morale.
- Marketing campaign attribution/ROI.
- Reputation/reviews and compliance changes.

Each report includes one recommended action, such as “Three midsize SUVs have aged past 45 days. Consider a family campaign or price adjustment.” Recommendations must be explainable and not secretly optimal scripting.

### 31.7 Notification policy

Classify messages:

- **Critical (red):** active test-drive issue, customer stranded, safety repair, insufficient funds for committed transaction.
- **Action needed (amber):** delivery arrived, appointment waiting, employee blocked, key overdue.
- **Informational (blue/neutral):** review posted, market forecast, training complete, new candidate.
- **Positive (green):** sale completed, referral received, upgrade finished.

Never stack modal dialogs for minor events. Use an inbox/history and toast queue. Pause only for critical player decisions in modes where pausing is allowed.

---

## 32. Audio, Music, VFX, and Sensory Detail

### 32.1 Audio priorities

1. Distinct vehicle startup, idle, acceleration, tire, brake, door, indicator, horn, and cabin sounds.
2. Convincing dealership ambience: HVAC, lobby TV, coffee machine, distant conversation, tools, wash bay.
3. Forest/town ambience: birds, wind, rain, highway whoosh, lake water, town bustle.
4. Clear interactive feedback: keys, computer clicks, receipt printer, cash/deal confirmation, task completion.
5. Customer barks/dialogue with subtitles; use text-only fallback where voice budget is insufficient.

### 32.2 Music states

- Main menu: warm, upbeat rural-business theme.
- Dealership daytime: sparse relaxed music with pauses for ambience.
- Test drive: subtle adaptive layer based on route/vehicle, never overpower engine/customer dialogue.
- Negotiation: light tension, reduced if player opens detailed math.
- Sale/delivery: short celebratory sting, not an intrusive full song.
- Rain/night: calmer atmospheric variants.

### 32.3 VFX rules

- Vehicle wash foam/water/dirt removal; avoid expensive persistent fluids.
- Rain, windshield droplets, wet tire spray, but with quality settings.
- Small paper/receipt/balloon/flag motion.
- Sale effects should be tasteful: confetti/bow/photo flash for selected presentation only.
- Use VFX for legibility (delivery highlight, parking guide, build hologram), and allow reducing them in accessibility/performance settings.

---

## 33. Implementation Backlog: Classes, Prefabs, and Order of Work

### 33.1 Core class list

Create these concrete classes or project-equivalent components. Keep methods narrow and unit-test domain logic.

```text
GameBootstrap, GameClockService, GameCalendarService, SaveService,
EconomyService, TransactionService, InventoryService, VehicleFactory,
VehicleInstancePresenter, LotService, LotSlot, KeyCabinetService,
CustomerService, CustomerBrain, CustomerDialogueController,
CustomerQueueService, TestDriveService, TestDriveDriver, RouteService,
DealService, AppraisalService, FinanceQuoteService, ComplianceService,
EmployeeService, EmployeeBrain, EmployeeTaskPlanner, TaskBoardService,
ProgressionService, BuildService, DecorationPresenter, MarketService,
MarketingService, WorldEventService, NotificationService, UIStateRouter.
```

### 33.2 Prefab list

| Prefab | Required components |
| --- | --- |
| `PF_Player` | Character controller, interactor, inventory/key pouch, camera controller. |
| `PF_Vehicle_Base` | Identity, presenter, controller, physics, seats, condition, audio, inspection anchors. |
| `PF_Customer` | Customer brain, navigation, animator, dialogue/presentation, seat adapter. |
| `PF_Employee` | Employee brain, task executor, navigation, animator, role presenter. |
| `PF_LotSlot` | Slot ID, bounds, vehicle class filter, display tags, parking anchor. |
| `PF_KeyCabinet` | Cabinet presenter, interaction, key hooks, service binding. |
| `PF_OfficeComputer` | Interaction, UI entry point, monitor presenter. |
| `PF_DealDesk` | Interaction, seated UI anchor, printable receipt prop. |
| `PF_DeliveryCarrier` | Delivery queue binding, parking anchor, unload presentation. |
| `PF_Decoration_*` | Definition binding, placement/collision metadata, optional functional anchor. |

### 33.3 Recommended task sequencing

**Sprint A: playable movement and physical dealership**

1. Player controller, interaction prompts, doors, office computer shell.
2. Lot slots, basic vehicle spawn, enter/exit/driving.
3. Key cabinet checkout/check-in, vehicle start state.
4. Small dealership art blockout and one test route.

**Sprint B: first buyer-to-sale loop**

1. Customer arrival/browsing/greeting state.
2. Discovery dialogue and simple FitScore.
3. Walkaround anchors and handover.
4. Customer NPC driver route, return/park recovery.
5. Deal desk price concession and sale receipt.

**Sprint C: persist and operate**

1. Save/load all slice state.
2. Day end, overhead, inventory price, reporting.
3. Order/delivery/inspection/reconditioning.
4. Tutorial first day.

**Sprint D: management depth**

1. Build décor and upgrades.
2. Customer variety/CRM/follow-up/trades.
3. First employees/task board.
4. Skills/levels/market events.

**Sprint E: breadth and polish**

1. Additional vehicles/options/routes/world zones.
2. Marketing, advanced finance, events, compliance.
3. Art/audio/animation/performance/accessibility.

### 33.4 Debug tools

Create a development-only debug panel from day one:

- Advance clock/day/weather/season.
- Add/remove cash/XP/reputation/compliance.
- Spawn specific vehicle/customer/employee.
- Force delivery/event/appointment.
- Teleport player/vehicle to named zones.
- Inspect all state-machine current states.
- Complete/cancel active task/test drive/deal safely.
- Save/load named test state.

Guard debug functionality behind development build symbols and do not include it in release UI.

---

## 34. Campaign Flow: First Thirty In-Game Days

### Days 1–3: learning to run the lot

- Tutorial sale establishes parking, key handoff, customer discovery, passenger test drive, deal and delivery.
- Player receives two low-risk stock opportunities and a suggestion to place a small décor upgrade.
- One light operational problem occurs: wash supplies low, a car needs fuel, or front row is blocked. It teaches task prioritization.
- Unlock: basic vehicle ordering, price adjustment, and simple reports.

### Days 4–7: first growth choice

- Weather forecast introduces AWD/hybrid demand implications.
- Player gets first trade-in opportunity and learns basic appraisal range.
- Offer first hire: lot attendant or detailer; explain that staff are optional but useful.
- Add an appointment with specific needs, showing CRM preparation benefit.
- Unlock: small lot expansion, 3 additional models, starter marketing, first staff role.

### Week 2: operating a real business

- Multiple simultaneous customers begin appearing, but only one complex deal at a time.
- One vehicle ages enough to trigger inventory report; player learns markdown/campaign/auction decision.
- Customer asks for a model not in stock, creating first custom order lead.
- First community event introduces décor/event readiness and higher foot traffic.
- Unlock: sales associate, trade-in improvements, finance basic options, more decoration categories.

### Week 3: departments and identity

- Player chooses a soft specialization based on behavior: family, truck, eco, value, premium, or mixed. Do not permanently lock categories.
- Add technician/finance candidate and service/reconditioning decision.
- Rival price event demonstrates market adaptation without making player’s stock worthless.
- First rare/interesting vehicle lead tests inventory risk judgment.
- Unlock: advanced order packages, premium display options, second route, marketing targeting.

### Week 4: autonomy and prestige

- Staffing can cover routine prep/greeting while player runs high-value negotiation and event decisions.
- Customer relationship/referral system brings back a recognizable prior buyer.
- First large property upgrade becomes feasible.
- Local festival/seasonal event asks player to choose featured inventory, décor, staffing, and campaign.
- Unlock: premium/EV/truck specialization options, finance manager or buyer, advanced automation policies.

After day 30, shift from authored onboarding events to systemic weekly cycles, rotating events, goals, seasonal demand, and player-selected objectives.

---

## 35. Final Production Rules for the Implementing Agent

1. **Do not build systems in isolation.** Every sprint ends with a player-visible scenario, not only data classes or menus.
2. **Do not fake state changes in UI.** A sold car, key checkout, car wash, delivery, employee task, and placed couch must all update world, save data, and reports consistently.
3. **Do not use random outcomes without a reason.** Randomness needs a seed, visible inputs, bounded impact, and recovery path.
4. **Do not hide financial or ethical consequences.** The game can surprise through story, but business results must be explainable.
5. **Do not make realism equal friction.** Use realistic context and consequences, then streamline repetitive paperwork, cleaning, and navigation.
6. **Do not overbuild content before testing fun.** Three polished cars and one great test drive are better than 18 incomplete models.
7. **Make every feature controllable by difficulty/accessibility where practical.** Players should decide whether parking, timing, economy, and driving are relaxed or demanding.
8. **Preserve a playable game under failure.** No stuck test drive, missing key, NPC path failure, insufficient-funds edge case, or interrupted day transition may corrupt or softlock the save.
9. **Optimize during development, not after content lock.** Profile the dealership event scene, rainy test drive, dense lot, and large UI inventory list every milestone.
10. **Protect the tone.** The game is a charming, grounded dealership fantasy with absurd fictional comedy. Make players laugh at the world and their choices without teaching or glorifying real consumer harm.

If an implementation decision is not covered by this plan, choose the option that best supports: physical player agency, clear cause-and-effect, charming forest-town atmosphere, credible business depth, accessible driving, and a satisfying small-business-to-empire progression.

---

## 36. Simulation Tuning, Seeded Generation, and Release Operations

### 36.1 Deterministic game seed rules

Every new save generates one `gameSeed`. Use a deterministic random provider owned by the simulation layer, with named streams rather than scattered engine random calls:

```text
WorldSeed      = hash(gameSeed, "world")
MarketSeed     = hash(gameSeed, currentWeek, "market")
CustomerSeed   = hash(gameSeed, currentDay, arrivalSlot, "customer")
CandidateSeed  = hash(gameSeed, currentWeek, "employees")
AuctionSeed    = hash(gameSeed, auctionId, "inventory")
EventSeed      = hash(gameSeed, currentWeek, "events")
```

This permits reproducible bug reports and balancing. A saved game must store outcomes once generated—never regenerate an already-delivered vehicle, a signed deal, an accepted customer, or an employee candidate differently after load. Use deterministic generation for future opportunities only.

### 36.2 Market update pseudocode

At weekly close, update category demand in a bounded range. Do not permit random swings that invalidate all player planning.

```text
for each vehicleCategory:
    trend = previousTrend * 0.65 + seededSmallVariation
    seasonModifier = lookupSeasonModifier(category, currentSeason)
    eventModifier = sum(activeEventModifiers(category))
    dealershipModifier = localCompetitionModifier(category)
    demandIndex = clamp(50 + trend + seasonModifier + eventModifier + dealershipModifier, 15, 90)

for each vehicleInstance:
    marketValue = baseReferenceValue
                  * ageAndMileageMultiplier
                  * categoryDemandMultiplier
                  * configurationDesirabilityMultiplier
                  * conditionMultiplier
```

The market computer should explain the largest components: “Compact hybrids are up because fuel prices increased and winter driving is approaching.” It must not expose every hidden number until advanced market skills are unlocked, but its qualitative advice must always be honest.

### 36.3 Customer generation rules

Generate customers only when a valid content combination exists. Before spawning, validate that their primary need maps to at least one potentially orderable or currently available vehicle class. Do not produce impossible objectives such as a customer insisting on a third-row truck that no game vehicle can offer.

Customer construction sequence:

1. Select arrival source and intent tier based on business state.
2. Select archetype using local demand, current events, and anti-repetition weights.
3. Select required/preferred/disliked feature tags from archetype-safe pools.
4. Generate financial band and budget that supports at least one reasonable recommendation.
5. Select personality and dialogue blocks; prevent repeated phrase blocks in nearby customers.
6. If available stock matches, choose 1–3 candidate vehicles for browsing interest; if not, flag as a custom-order/future-lead opportunity.
7. Create explicit satisfaction opportunities: correct vehicle, fair value, fitting route, accessory, delivery quality, or respectful follow-up.

Maintain an anti-repetition cache for the last 10 customer archetypes, 20 dialogue barks, and recent vehicle-feature requests. The game should feel systemic, not like it is spawning the same buyer every day.

### 36.4 Economy exploit prevention

Before release, simulate thousands of weeks with scripted player strategies and manually test exploit candidates. Add guards without making normal play cumbersome:

- A car cannot be sold repeatedly after a deal has committed.
- Trade-in inventory cannot be counted as both sold and in stock.
- Cancelling a purchase restores money/state exactly once.
- Auction bids reserve funds or validate cash at completion.
- Selling a decorated item returns a reduced resale value and safely removes functional bonuses.
- Employee wages cannot be avoided by changing schedules after a completed shift.
- Save/load cannot duplicate order deliveries, daily costs, reward XP, or marketing payout.
- Date advancement cannot be spammed to generate free market outcomes while bypassing costs; closing days processes all scheduled costs/events atomically.

Treat exploit testing as system correctness, not player punishment. If a strategy is unexpectedly very profitable but makes economic sense, rebalance data rather than adding arbitrary restrictions.

### 36.5 Content authoring workflow

Use an internal content checklist for every authored asset/data item:

1. Assign stable ID and localization keys; never key gameplay data by display string.
2. Create definition asset and validate required fields in editor.
3. Add thumbnail/icon, description, tags, unlock conditions, costs, and references.
4. Link prefab/audio/materials if physical content.
5. Add to correct catalogs, filters, and any relevant customer/market/employee compatibility lists.
6. Test in isolated test scene, then saved campaign state.
7. Add a smoke-test case or editor validator rule for critical assets.

Build editor validation menu items such as `Validate Vehicle Catalog`, `Validate Customer Tags`, `Validate Lot Slots`, `Validate Upgrade Tree`, and `Validate Localization Keys`. Fail CI/build validation if a vehicle option references a missing mesh, a dialogue tag has no compatible vehicle, or an unlock creates no reachable content.

### 36.6 Localization readiness

Use localization keys from the beginning for all player-facing text, including dialogue fragments, vehicle options, objectives, UI values, reports, notifications, and tutorial instructions. Avoid concatenating translated strings in code. Use templates with named tokens:

```text
customer.review.positive = "{customerName} loved the {vehicleName}'s {featureName}."
inventory.daysInStock = "{dayCount} days in stock"
```

Keep UI layouts flexible for longer translations; allow text wrapping, minimum width checks, and scalable fonts. Do not use text embedded in texture assets except decorative nonessential art that has alternate localized versions.

### 36.7 Build and release checklist

Before a candidate build:

1. Run edit-mode and play-mode tests; record failures and known exceptions.
2. Open a fresh save, a 10-day save, and a 30-day staffed save; play each for at least one full day.
3. Confirm all launch vehicles can order, deliver, display, test drive, negotiate, sell, and save/load.
4. Test every difficulty/accessibility preset and keyboard/controller transition.
5. Profile peak conditions: event crowd, rain, dense front lot, employee tasks, active UI list.
6. Verify no development UI, debug commands, placeholder assets, test prices, or missing localization keys ship.
7. Validate builds from a clean workspace and test upgrade from at least previous supported save version.
8. Triage bugs by severity: crash/save corruption/blocker first, economy exploit/performance second, presentation/content third.

### 36.8 Player-facing onboarding documentation

Ship an in-game glossary/help system that explains, in short plain language:

- Vehicle condition, market value, carrying cost, stock age, demand, and list price.
- Customer fit, trust, patience, review, relationship, and follow-up.
- Test-drive keys, route ratings, damage, and recovery.
- Employee roles, morale, task priorities, and automation permissions.
- Cash flow, profit vs. revenue, trade-in risk, financing terms, reputation, and compliance risk.
- Build placement validity, room scores, décor effects, and property upgrades.

Each help page should link directly to the computer screen or world location where player can act on it. Avoid dumping the entire design document into the game; contextual help needs to answer “what does this mean and what can I do now?”

### 36.9 Final experiential bar

Before declaring the game complete, evaluate it with this player-story test:

> A new player can walk into a charming but underfunded forest dealership, make a plan on the office computer, physically prepare a car, help a distinct customer find the right vehicle, hand over keys, enjoy a scenic test drive, understand a negotiation, see a sale change the business, buy one visible improvement, and feel eager to open tomorrow.

> A returning player can read the market, organize a larger lot, trust employees with routine work, intervene in a difficult deal, make meaningful strategic investments, recognize regular customers, and see a unique dealership identity emerge without fighting confusing UI, broken AI, or invisible simulation rules.

If either story is not true, prioritize clarity, feedback, stability, and tactile satisfaction over new feature count.
