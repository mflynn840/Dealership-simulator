---
noteId: "e750abb0f5dc11f1a30b47a8b5ed7f95"
tags: []

---

# Enterprise County

> **Cross-cutting camera requirement:** The playable character must support switching at runtime between first-person and third-person views while on foot. This applies across all gameplay domains; vehicle camera modes are separate. See `PLAYER_LIFE_DESIGN.md` LIFE-02 for behavior and `TESTING_SPECIFICATION.md` LIFE-02 for acceptance checks.

> **Production architecture guardrail:** Assign behavior to the correct Unreal Gameplay Framework class and small, reusable Actor Components. Decouple with interfaces, delegates, and scoped subsystems; separate data from logic; organize assets by feature; keep Character and Level Blueprints small. Follow [CORE_ARCHITECTURE.md](CORE_ARCHITECTURE.md) and [TESTING_SPECIFICATION.md](TESTING_SPECIFICATION.md).

## Master Game Design Document
Version 0.2 | Business catalog, shared gameplay and living economy | December 2026

**Design status:** Proposed, not implemented. The working title, numerical parameters, detailed rules and architecture are recommendations for review, not approved production requirements.

**Genre:** First-person and third-person open-world business, economy, construction, life and crime simulator, with a runtime view switch on foot. **Modes:** Solo, cooperative, LAN, online and self-hosted dedicated servers. **Engine:** Unreal Engine 5.9, selected for the Phase 0 implementation baseline. **World:** Persistent, continuously running while hosted, no scheduled wipes. **Audience:** Players who enjoy economic sandboxes, physical simulation, cooperative enterprise, roleplay and long-term progression. **Visual target:** Realistic, polished contemporary environments and interactions, with graphics options that scale down for lower-end PCs.

### Executive vision
A living county is the shared game board. Players own businesses, construct their premises, manufacture and distribute goods, invest in homes and personal possessions, cooperate or compete, and choose whether to remain lawful, become involved in fictional criminal activity, or work in law enforcement. Police maintain public order and audit businesses within a rules-based game system. NPCs sustain a complete, functioning economic and public-service network in every town even with zero human players online. Judges and politicians get votes from players and convict criminals to jail (which is real time that they cant play the game and or a fine).  Players enter an existing economy and gradually take over jobs, businesses and market share without disrupting essential services.  Players can go to jail with an elaborate jail system and ability to break out but jail carries real weight, they cant participate in society for IRL days or even weeks 

Every important economic activity should have a physical manifestation in the world: factories contain functional machinery; stock occupies storage; vehicles carry cargo; houses are built and furnished; shops have real inventory; legal consequences affect a character's ability to operate. A player can progress from doing hands-on work in a tiny workshop to running an enterprise that employs others and operates across the county.

### Design pillars
- **Player-built world:** Land, buildings, interiors and businesses are constructed and modified by players. Templates accelerate construction; modular editing supports custom designs.
- **One interconnected economy:** Goods, money, services, property and contracts connect legitimate and underground play, while game rules enforce the distinction between them.
- **Three complementary playstyles:** Lawful citizens, criminals and public-service investigators/officers have rewarding gameplay loops and reciprocal incentives; none requires constant PvP.
- **Physical first, automation later:** Perform a task manually, improve tools and layout, hire help, then automate repeatable work.
- **Persistent consequences without irreversible misery:** The world continues, but players can recover from setbacks and are protected from unbounded offline loss.
- **Quality over breadth:** Every released system must be playable, reliable and visually coherent before the next industry is added.

### Contents
01 Vision and player experience · 02 Roles and permissions · 03 Persistent world · 04 Construction and property · 05 Business lifecycle · 06 Manufacturing and logistics · 07 Economy and finance · 08 Underground economy · 09 Police and justice · 10 Personal life and progression · 11 Multiplayer and community · 12 Simulation architecture · 13 Visual and interaction standards · 14 Development roadmap · 15 Quality gates and decisions.

---
## 01 | Vision and player experience
### Core fantasy
Start with modest resources in a county full of opportunity. Become a shop owner, manufacturer, contractor, transport operator, property developer, underground entrepreneur or law enforcement officer. Your success should be visible in the town, not just in a number on a screen. Buildings, companies, neighborhoods and local prices reflect players' choices.

### Core loops
- **Minute-to-minute:** Walk, drive, interact, handle goods, operate machines, build, serve customers, negotiate, inspect or respond to incidents.
- **Session-to-session:** Complete orders or assignments, earn income, buy supplies, improve a workspace, recruit partners, acquire property, manage legal or commercial risks.
- **Long-term:** Build a company or network of businesses; invest in better equipment, automation and property; diversify; establish a reputation; shape the local economy.

### Three example first sessions
**Citizen:** Rent a small commercial unit, accept a furniture order, buy lumber, assemble a workbench and simple machine, make products, deliver them, and earn enough to expand. A friend can help operate the workshop or run deliveries.

**Criminal:** Enter an optional fictional underground questline, take a risky in-game contract, process invented contraband using abstract game recipes, and face potential investigation or loss. This is an alternative economy with genuine gameplay risk, not a shortcut to unlimited money.

**Police:** Begin a supervised patrol, respond to an NPC incident, review a business's permits against its declared activity, document findings and submit a case for rule-based adjudication. Earn a reliable salary and career progression through lawful performance.

### Cooperative design
A group of friends can share a business, operate distinct companies, play different roles, or run a private cooperative world with NPC police and competitors. A solo player must be able to experience the entire lawful business loop without waiting for another human. Mixed-role play should be opt-in and predictable under each server's rules.

### What this game is not
Not a pure shooter, a menu-only tycoon, an idle clicker, a mandatory PvP survival game or a real-world instructional crime simulator. Realistic graphics do not require simulating every physical process. The focus is economic decisions, tactile interaction, ownership, progression and meaningful consequences.

---
## 02 | Roles, identity and permissions
### Three groups, not permanent classes
| Group | Primary gameplay | Reward model | Main constraints |
|---|---|---|---|
| Lawful citizens | Work, trade, build and run legitimate firms | Profit, wages, property and reputation | Permits, taxes, contracts and operating costs |
| Criminals | Fictional illicit production, trade, heists and underground contracts | Risk-adjusted profit, faction reputation | Investigations, seizures, restitution and sentences |
| Police | Patrol, public safety, audits and casework | Salary, validated service and rank | Evidence, jurisdiction, oversight and due process |
Judge/politician | get the players opinions on what should be law, how long sentences should be (jury) and handle court/jail sentencing | public image, the constitution

A civilian can undertake criminal activities without switching a visible faction label. Criminal status reflects recorded in-game acts, not a magically visible character class. Players may return to lawful activity after resolving penalties. Police service is an explicit duty role with training and restricted permissions. Officers can own ordinary personal property, but conflicts of interest restrict auditing their own businesses or close associates. Corrupt-officer gameplay is deferred until abuse controls have been proven.

### Career and participation model
Every playable occupation has an NPC counterpart using the same authoritative rules for purchases, production, contracts, permits, casework and rewards. A player may be an employee, independent contractor, owner, customer, public official or criminal actor. Employees can change jobs; companies can own multiple sites and operate several licensed activities. Public-service roles require appointment, training and permissions; a player may not hold conflicting enforcement powers simultaneously. NPCs handle vacancies and off-duty coverage without granting players additional authority. Criminal activities are not visible character classes, and ordinary commerce does not imply guilt.

### Identity and ownership
Characters have persistent identities, employment histories, licenses, bank accounts, inventories, owned property and reputations. Account identity is separate from character identity. The server tracks ownership and authorization; clients cannot grant themselves roles or manipulate balances. Avoid allowing alternate characters to transfer confidential case information or evade sanctions.  NPCs act as tutorials and theres an npc for each role/buisness/occupation that shows players the ropes of how that role works.

### Company permissions
- Owner: transfer ownership, set policies and approve major spending.
- Manager: manage orders, schedules and approved budgets.
- Operator: use authorized equipment and assigned stock.
- Driver: access designated vehicles and shipments.
- Accountant: inspect financial reports and prepare transactions; no unrestricted withdrawal by default.
- Guest: limited access only to explicitly shared assets.

### Stock market

- a functional stock market where players can invest in npc or player owned buisnesses, there is a board of directors and it is hyper realistic to real life stock markets

### Role equilibrium
Police should not earn money directly from the value of confiscated assets or number of arrests. Lawful players should not be forced into crime to remain competitive. Criminal gameplay should have a meaningful opportunity cost and uncertain outcomes. NPC staffing substitutes when any group is undersupplied. In small servers, one officer or NPC service can cover the initial district; larger servers may introduce departments and shifts.  Judges/politicians should be beholden to the intrests of their consituants

---
## 03 | World design and persistence
### Geography and world growth
Start with a compact, detailed district inside a larger expandable county. The initial district includes a town center, residential lots, a police station, an industrial estate, road connections, a supplier depot and a few public facilities. Later districts add farms, forest, quarry, port, commercial centers and larger infrastructure. Public roads, protected civic sites and natural resources define development constraints.

| Area | Primary activity |
|---|---|
| Residential | Homes, garages, furnishings, rental properties |
| Commercial | Retail, offices, services, customers |
| Industrial | Workshops, factories, warehouses, freight |
| Rural | Agriculture, forestry, extraction (later) |
| Civic | Police, public contracts, essential NPC services |

### Always-on policy
The intended world has no scheduled resets. A dedicated server advances a persistent world clock while running, even without connected players. Solo worlds pause when closed by default. Maintenance and outages are allowed; persistence means state survives restarts, not literal uninterrupted uptime. Do not promise infinite world history or unlimited server capacity.  Solo GAMES can have the options to use the last played time and take the new played time and roll out changes and a new game state as if the game had been running the entire time the player was away.

Offline businesses operate only through previously configured automation, employees, stock, power and budgets. They cannot earn unbounded money from an absent owner's account. Default initial proposal: at most 24 hours of fully productive offline activity before the firm enters maintenance mode; owners can configure stock, spending and production limits. World events and public services continue independently. During real server downtime, the default is to pause simulation rather than invent days of unsupervised transactions.

### Town as a complete economic unit
Each town begins with an operating population of households, companies, employees, customers, suppliers, landlords, service providers and public agencies. Include sufficient road access, housing, food, fuel, utilities, medical care and lawful employment before admitting players. Towns exchange surplus production, labor and services through county-level transport networks. A new district starts with a balanced seed economy rather than empty storefronts. Players can develop new neighborhoods and businesses over time. Essential infrastructure has backup NPC coverage; specialty businesses can fail or close without making the town unplayable. See Chapter 07 for the transition and balancing rules.

### Land scarcity and retention
Use deed-based parcel ownership, zoning categories and configurable lot limits. Permit selling, leasing and shared ownership. Inactive lots are not summarily deleted: after a proposed 90 days of inactivity with unpaid obligations, notice and a grace period precede any foreclosure or transfer. Archive recoverable contents according to server policy. Introduce new districts or subdivide land as needed instead of wiping the map. Protect new-player access with reserved starter rentals and public facilities.

### World-state boundaries
Persistent: ownership, balances, structures, machine condition, stock, contracts, cases, character progression and configured NPC businesses. Transient: cosmetic debris, temporary effects, nearby pedestrian instances and other reconstructible visual actors. Persist logical state rather than every simulated rigid body transform.

---
## 04 | Construction, property and customization
### Build anything within a governed modular system
Use a Rust-inspired placement experience with snapping, ghost previews, rotation, terrain validation and upgradeable building pieces. A common modular system powers personal homes, garages, warehouses, stores and factories. Separate gameplay construction templates from decorative prefab assets.

**Workflow:** Acquire or lease land → choose template or custom plan → estimate materials and costs → lay foundations → place structural modules → add utilities and interiors → install equipment → inspect requirements → open the building.  Buildings have many stages of building from framing, insulation, drywall,  finishing touches, floors, etc

### Template system
Templates include starter home, apartment interior, garage, workshop, retail storefront, warehouse, factory shell and office. Every template is editable, saveable and shareable locally or on a server. A blueprint stores relative module transforms, dependencies, required materials, supported versions and permissions, not ownership or free items. Applying one consumes the same materials and obeys the same validation as manual construction. Server validates untrusted templates and rejects invalid assets or excessive complexity.

### Custom construction
- Structural modules: foundations, floors, walls, roofs, doors, windows, stairs and supports.
- Utilities: simplified power, water and optional ventilation connections; functional capacity matters, not real wiring procedures.
- Interiors: partitions, lighting, workstations, racks, signs, furniture and decorative objects.
- Exterior: parking, loading zones, fences, landscaping and signage.
- Upgrade: expand an occupied building without destroying valid inventory or equipment; preview relocation and costs before committing.

### Modular equipment, furnishings and item catalog
Buildings and business setups are composed from shared structural, decorative and functional items. Initial content families:
- Structures: multiple foundation sizes, walls, half walls, corners, floors, ceilings, roof shapes, windows, garage doors, shutters, stairs, ramps, railings, pillars and material finishes.
- Site works: asphalt, concrete, gravel, parking bays, loading docks, landscaping, fencing, signs, streetlights and exterior fixtures.
- Interiors: desks, chairs, counters, sofas, beds, cabinets, shelves, lockers, partitions, bathroom and kitchen fixtures, rugs, paint, wall art and lighting.
- Commerce: POS terminals, cash drawers, display cases, refrigerated displays, shopping baskets, registers, price tags, menus and customer queue markers.
- Industry: workbenches, racks, pallets, bins, containers, conveyors, forklifts, cutting and assembly machines, packaging equipment, tanks and generic utility connectors.
- Service equipment: lifts, diagnostic stations, washers, dryers, vending machines, arcade cabinets, exam tables, reception desks and office terminals.
- Functional placement: snap ports, floor anchors, clearance volumes, service access, output/storage links, power and water capacity, customer paths and worker stations.
Each placeable item has a catalog ID, dimensions, material/variant options, price, collision, placement rules, tags, utility requirements, durability, interaction points and compatible upgrades. Templates include fully equipped businesses and unfurnished shells; players may remove, rotate, recolor, upgrade, substitute and rearrange components. Templates never grant free materials or bypass the server. Provide a searchable catalog, favorites, filters, thumbnail previews, cost breakdown, copy/paste layout, undo of uncommitted edits, and reusable blueprints. Use shared functional prefabs with different visual variants so art variety does not require a bespoke simulation for each object.
- drug production equipment and fake recipies/simplified recipies for making various types of drugs

### Functional building simulation
Each module has a material type, durability, mass/structural contribution and cost. Start with a graph-based support check, not a full structural engineering solver. Validate access paths, permitted footprints, utility capacity and equipment clearance. Machinery needs compatible floor space and a valid connection. Navigation meshes and customer access update after construction.

### Property interaction and damage
Buildings are physical spaces with doors, storage, access permissions and furniture. Property owners can lease rooms or commercial units. Default public-server rules disallow unbounded destructive offline raids. Damage and theft in enabled zones use explicit limits and recoverable consequences. Demolition requires authorization, removes dependent pieces safely, and returns a configurable portion of salvage. Never leave duplicated equipment or invisible collisions after removal.

---
## 05 | Business lifecycle and industry design
### Start, operate, expand
1. Select an industry and register a company; choose ownership, name and premises.
2. Obtain appropriate in-game permits, acquire a lease or land, and establish business accounts.
3. Install equipment, arrange utilities and purchase opening inventory.
4. Accept orders or open a storefront, set prices, produce goods and fulfill contracts.
5. Track revenue, inventory, payroll, maintenance, debt and taxes on an in-game terminal.
6. Expand capacity, hire NPCs or players, automate, acquire premises or open new branches.

### Required business and occupation catalog
All 19 requested types are part of the master scope. Each has player and NPC operation, a dedicated functional template or service location, a hands-on loop, a management loop, an income or budget source, and connections to the shared economy. Some entries are careers rather than businesses; illegal activities are optional game-defined systems. The content below describes game abstractions, not real-world criminal procedures.

| Business / occupation | Hands-on activities | Equipment and placeables | Inputs, buyers and progression |
|---|---|---|---|
| Car dealership | Inspect stock, display vehicles, serve customers, complete sales and arrange deliveries | Showroom, office, parking bays, vehicle displays, terminals, optional service lift | Vehicle manufacturers/importers, parts and freight; NPC households, players and company fleets; used lot → multi-brand showroom → fleet contracts |
| Retail store | Receive deliveries, stock shelves, price products, serve checkout queues | Shelves, display cases, carts, POS terminals, fridges, stockroom racks | Wholesale goods, electricity, staff; household and player spending; corner shop → supermarket → multiple branches |
| Restaurant | Take orders, prepare game-defined meals, serve tables, clean and restock | Kitchen counters, ovens, refrigerators, sinks, tables, chairs, menus, POS | Farms, food processors, wholesalers, water/power; NPC diners and players; diner → restaurant → catering chain |
| Gas station | Receive fuel deliveries, manage pumps and shop, assist customers | Fuel storage and pump prefabs, canopy, signage, POS, convenience shelves | Licensed fuel imports/refinery, power and goods; households, fleets, transport firms; single station → truck stop → regional network |
| Landlord | Acquire property, furnish units, arrange leases, collect rent and resolve maintenance | Houses, apartment units, locks, appliances, meters, property terminal | Construction, furnishings, utilities and repair services; NPC and player tenants; room rental → apartments → commercial portfolio |
| Contractor / builder | Bid on jobs, drive equipment, place modules, deliver and inspect completed buildings | Tools, scaffolding, material pallets, trucks, mixers, cranes or lift equipment as expansion | Building materials, machinery, labor; households, firms and government; repairs → homes → industrial and public contracts |
| Factory | Receive stock, configure machines, operate and maintain production lines, pack goods | Workbenches, processing and assembly stations, racks, conveyors, forklifts, packing machines | Raw and intermediate goods, utilities and labor; retail, builders, other factories and exports; workshop → automated factory → industrial campus |
| Farm | Plant and harvest game crops, manage livestock where supported, operate equipment and ship produce | Fields, barns, greenhouses, tractors, harvesters, storage and irrigation prefabs | Seeds, feed, fuel, equipment, water; restaurants, retailers, processors; smallholding → mechanized farm → processing integration |
| Meth lab (fictionalized illicit business) | Operate an abstract production minigame, manage fictional inventory and contracts, face game-defined legal risk | Invented processing station, generic storage, fictional resource tokens and output grades | Invented inputs and finite fictional buyer demand; no real chemical names, synthesis steps, equipment configurations or yields; progression via game-defined capacity and reputation |
| Marijuana farmer (fictionalized regulated/illicit business) | Manage abstract crop timers and quality, inventory and authorized or illicit in-game contracts depending on server policy | Generic greenhouse or farm tiles, abstract growth stations, storage and management UI | Fictional seed/resource tokens, utilities and limited buyers; licensed and illegal variants configurable; no real cultivation or processing instructions |
| Terrorist (fictional antagonist role) | Optional authored crisis-event participation with abstract objective tokens, time limits and consequences; NPC-controlled by default | Scenario-only interfaces, fictional faction markers, event state and restricted locations | No ordinary business, real-world affiliation, attack planning, civilian targeting rewards, operational equipment or instructions. Police/FBI resolve scripted incidents; any player antagonist mode is opt-in and subject to separate approval |
| Thief | Participate in bounded fictional theft and heist minigames with server-authorized targets, inventory recovery and consequences | Generic scenario props, interaction prompts, fictional valuables and evidence markers | Game-defined contracts and recovery events; no real bypass or break-in methods; no repeat offline targeting; progression through authored scenario tiers |
| Police officer / police office | Patrol, drive, respond to incidents, conduct authorized business inspections and submit case reports | Police station, dispatch desk, patrol cars, report terminals, evidence lockers and training area | Public budget, fuel, vehicles, equipment; NPC/player residents and businesses receive services; recruit → officer → supervisor |
| FBI agent (fictional federal investigative service) | Review referred major or multi-town cases, coordinate with local police, validate game evidence and submit cases | Regional office, case terminals, interview rooms, fleet and evidence storage | Public budget and lawful procurement; referrals from police or server events; investigator → specialist → case supervisor; no blanket access or automatic guilt |
| IRS agent (fictional revenue service) | Review company filings and ledger summaries, schedule audits, identify game-defined discrepancies and issue validated notices | Revenue office, audit terminal, secure records UI, meeting rooms | Public budget and office supplies; player and NPC firms submit filings; examiner → auditor → reviewer; no real tax evasion guidance |
| Laundromat | Receive customers, run wash/dry cycles, clean, repair and set service prices | Washers, dryers, folding tables, baskets, seating, vending machines and POS | Water, electricity, detergent item, maintenance; households, tenants, restaurants and hotels; small self-service shop → staffed commercial laundry. This is a legitimate laundry business |
| Arcade | Install cabinets, maintain equipment, serve customers, run optional minigames and events | Arcade cabinets, ticket/reward counters, seating, vending machines, signs and POS | Electricity, parts and refreshments; discretionary NPC/player spending; small arcade → entertainment venue; no real-money gambling |
| Real estate business | List, value, show and broker properties, arrange sales or leases and manage development portfolios | Office, listing boards, terminals, model displays and company vehicles | Property stock, contractor services, marketing; tenants, buyers, landlords and developers; brokerage → multi-town development firm. Distinct from directly collecting rent as a landlord |
| Doctor's office | Check in patients, perform abstract diagnostic minigames, treat game health states and manage appointments | Reception, exam rooms, exam tables, medical supply cabinets, diagnostic prop stations and terminals | Medical supply wholesalers, utilities and staff; NPC/player patients, contracts or public coverage; clinic → multi-practitioner office. No real clinical diagnosis or treatment instruction |
Court | draft laws, handle politics, convict of crimes, players come to pay bounties/fines 

### Additional economic support businesses
NPC or player-operated freight companies, wholesalers, vehicle repair shops, banks, utility providers, food processors, construction-material suppliers and medical supply distributors support the required catalog. Where a local production chain is not yet implemented, model it as a bounded external supplier with explicit price, stock, lead time and fiscal account. These support roles are not intended to replace any of the 19 required entries.

### Business definition and equipment configuration
Every BusinessType definition specifies legal category, compatible zones, minimum equipment, optional equipment and upgrades, staff job roles, customer archetypes, required resources, outputs/services, permits, hours, operating costs, capacity and fulfillment rules. Machines support reusable job queues, input/output slots, utility ports, maintenance, worker assignments and status indicators. Service businesses use appointments, queues and capacity rather than manufacturing inventory for every service. For example, restaurants have seating and kitchen throughput; a laundromat has washer capacity; a clinic has appointment slots; police have dispatch capacity. Customers can see opening hours, availability and price. A business opens only when minimum functional requirements and permits are satisfied, where applicable.

### Staffing and working in your business
Owners may do every ordinary job themselves, invite friends, employ other players or hire NPCs. A worker has a job profile, skills, wage, availability, schedule, assigned workplace and authorized tasks. Employees clock in, reserve tasks, move to interaction points, operate equipment, handle stock, serve customers and take breaks. They consume real payroll and use actual inventory; staffing cannot create goods or funds from nowhere. NPC workers use the same business APIs as human workers; distant workers are aggregated into scheduled jobs. A player can assume an unclaimed shift or buy an existing NPC firm via the transition rules in Chapter 07. Hiring, firing, raises, training and shift coverage are owner-controlled within contract rules. Provide a wage floor and job market as game settings, optional profit sharing, and permissions that prevent employees from draining the company account. Offline operation continues with funded staffing and supplies only. When an owner is present, they can choose hands-on work or supervise through terminals, not both receive credit for the same task. Avoid making all businesses the same progress-bar minigame: each needs a distinct tactile interaction, customer workflow and upgrade choices.

### Progression and content rollout
All catalog entries are long-term requirements, not launch commitments. Start with a retailer, light factory, landlord/builder, vehicle/fuel service and NPC-backed public services as a town-wide economy, with only a small subset implemented at full physical fidelity. Add restaurant/farm, dealership, laundromat, real estate, arcade, clinic and specialized investigative careers incrementally. Expand fictional criminal scenarios independently behind content and server-policy gates. A simulated NPC placeholder is not evidence that a business is fully playable. Each business is complete only after the shared contract tests, its own functional equipment, visual assets, NPC/player operation, economic integration and multiplayer tests pass.

Use a shared data schema for products, recipes, machines and business types. Avoid making each industry a bespoke codebase. Physical interaction minigames should be short, readable and optional once automation is earned. Quality and machine performance can influence returns without requiring tedious repetitive inputs.

### Contracts and competition
Orders specify item, quantity, quality threshold, delivery location, price, deadline and payment terms. Player-to-player contracts may use in-game escrow; NPC contracts fill gaps and stabilize demand. A company can specialize as a supplier without owning retail outlets. Contracts permit subcontracting and partial fulfillment only where terms allow. A failed delivery can trigger a limited penalty or reputation loss, not automatic ruin.

### Interfaces
Business terminals show inventory, orders, machine utilization, financial statements, employee schedules and alerts. Personal phone provides navigation, messages and market summaries. Avoid requiring players to walk across a warehouse just to read a report, while preserving physical gameplay for meaningful operations.

---
## 06 | Production, machines, logistics and automation
### Unified production model
A recipe declares input item IDs and quantities, output IDs and quantities, processing duration, compatible machine type, energy requirement, optional labor, waste and quality parameters. A machine reserves inputs, advances a job while requirements are met, and commits outputs exactly once to a destination. Output capacity limits operation. Power loss pauses the job under a defined policy; cancellation reconciles reserved inputs and consumed resources.

**Example lawful chain:** Timber delivery → storage rack → cutting machine → processed boards → assembly station → furniture → packing → delivery or storefront sale. Each transfer is visible and inventory-backed. Intermediate goods can be traded independently.

### Machine lifecycle
| State | Meaning |
|---|---|
| Idle | Ready for a valid job |
| Reserved | Inputs and output capacity allocated |
| Running | Processing, with power and optional labor |
| Blocked | Missing utility, space or valid inputs |
| Maintenance | Wear or fault requires servicing |
| Completed | Output transaction committed; ready for next job |

Machines have purchase price, throughput, energy use, wear, upgrade slots and maintenance cost. Add machine-specific animations and sound cues; avoid identical timing bars for every activity. Use simplified physical representations where detailed machinery simulation adds no player value.

### Logistics
Suppliers offer prices, quantities and lead times. Orders generate shipments with tracking IDs. Cargo is stored in containers, pallets or slots; vehicles have capacity and access permissions. Players can load goods manually or with forklifts, request NPC delivery, or operate freight companies. A route failure or missing shipment produces a recoverable exception. Inventory follows custody and cannot exist in both a vehicle and warehouse simultaneously.

### Automation progression
Manual handling → improved tools → machine queues → NPC employees → conveyors and automated transfers → scheduled production lines → multi-site coordination. Automation costs money, power, maintenance and working capital. It frees players to make higher-level decisions rather than eliminating the economy. Background machines simulate logically when unobserved; animate actual equipment when players approach.

### Resource abstraction
Use physical units where meaningful, but standardize inventory quantities and packaging. Recipe and transfer operations obey conservation rules, including explicitly modeled consumption, scrap and import/export. Do not simulate every bolt or grain of material as a replicated actor.

---
## 07 | Economy, banking and financial stability
### Economic model
Use a hybrid economy: actual player and NPC production, inventories, trade and demand, plus bounded external import/export markets to prevent a small server from deadlocking. NPC households and firms consume goods based on budgets, preferences and inventories. NPC suppliers cannot create infinite free inputs or purchase unlimited goods at a fixed profitable price.

### Fully populated town economy: NPC-first baseline
Before a human connects, the town must already be a functioning simulation. Seed households with bounded initial balances, employment, housing and consumption preferences; seed NPC firms with property, inventory, working capital, staff, equipment and supplier contracts; seed public agencies with fiscal budgets and staff. NPCs earn wages, pay rent, buy food and fuel, demand services, save, and seek work. Firms pay wages and rent, buy supplies, produce goods, sell to customers and reinvest or exit. Landlords maintain property; banks service defined loans; the public treasury collects taxes and funds public services. NPC customers have actual budgets and unmet needs, not an infinite purchase command. Every required role has an NPC implementation or capacity-equivalent logical service at rollout; fully playable roles use the same rules and interfaces. Illegal demand and authored crime events are bounded and optional; they are not required for essential economic equilibrium.

**Illustrative economic circle:** Farm supplies restaurant and store; factory supplies equipment and packaging; dealership supplies vehicles; gas station supplies transport; contractors build and repair premises; landlords rent homes and shops; real estate brokers facilitate property transactions; clinic, laundromat and arcade serve residents; residents work for firms and spend wages; firms pay taxes; public agencies procure goods, pay salaries and provide services. Regional imports cover missing products and exports sell bounded surplus. Ordinary household savings and inventory changes are stocks, not missing money. A town need not be materially autarkic to be economically complete: its trade and monetary boundary flows must be explicit and measurable.

### NPC buyers, labor and business behavior
Use a deterministic-seed, budget-constrained simulation for reproducible tests (not necessarily deterministic physics). Households generate demand according to needs, income, stock, prices and preferences; firms generate replenishment and investment orders. Choose among available suppliers based on delivered price, stock, quality, travel cost, trust and capacity, with bounded stochastic variation. Customers may defer discretionary spending, substitute a product or leave when nothing affordable is available. NPC firms forecast demand from recent sales, reorder within cash and storage limits, set prices against cost and competition, hire labor within budgets and adjust capacity gradually. Bankruptcy and new firm creation follow explicit rules. NPC agencies respond to service queues and case workloads using the same validation as players. An optional visible pedestrian represents one logical customer, not an extra buyer; if a player visits a shop the detailed interaction consumes the same reserved transaction. Far-away businesses use aggregated workers and customer events, not individually rendered actors. Never run both the physical and aggregate versions of a job simultaneously.

### Player entry and NPC-to-player transition protocol
Players are additional economic participants, not replacements for arbitrary NPC households. They can take a job, purchase/lease an existing NPC operation, start a competing firm, or join public service. All transitions preserve inventories, balances, contracts and essential service capacity.

| Stage | Server behavior |
|---|---|
| 1. Discover | Show vacancies, businesses for sale, starter rentals, unmet demand, estimated running costs and public-service staffing gaps. Reserve starter options without excluding established businesses. |
| 2. Choose entry | Employee inherits an available shift, not the NPC's personal wallet; owner buys or leases enumerated assets and rights at a disclosed price; entrepreneur starts a new business; appointed officer fills a permitted duty slot. |
| 3. Prepare | Validate working capital, required stock, staff, utilities, permits, ownership, active orders and transfer terms. Offer tutorial orders and temporary NPC mentorship. |
| 4. Commit | Apply one atomic, idempotent handover: asset IDs, account funds, contracts and obligations transfer only as explicitly agreed; employee and officer task leases are reassigned at a safe boundary. The NPC cannot continue selling the same stock after handover. |
| 5. Ramp | Retain NPC alternatives and backup service during a configurable probation window. Shift NPC capacity gradually according to measured player output and queue completion, not player headcount alone. Existing customers choose suppliers; no guaranteed monopoly or automatic customer transfer beyond agreed contracts. |
| 6. Operate | Player owns decisions and financial consequences. NPCs remain competitors, employees, suppliers or fallback providers. The town continues simulation with zero, one or many online players. |
| 7. Leave / return | Ordinary logout does not surrender ownership. Funded NPC staff can operate within offline limits. Unfilled essential demand triggers temporary independent NPC service. A voluntary sale, lease expiry or due-process insolvency can transfer a business; rejoining restores the player's rights and outstanding obligations. |

A competing player factory should win market share through production and prices rather than having its NPC competitor deleted. When the player is capable of delivering reliably, the NPC competitor may reduce output, pivot products or close through normal business logic. Agency appointments use shift coverage; an NPC officer can cover a vacant shift without impersonating a player, reading their private case notes or collecting duplicate pay. NPC replacements never mint property or confiscate a player's company simply because the player logged out.

### Economic balancing and control policy
Separate ordinary business behavior from a slow, bounded town-level health controller. The controller observes actual fulfillment and service capacity, not theoretical machine count. It may activate reserve NPC shifts, offer bounded import/export orders, issue public procurement from an existing budget, open starter leases, or permit NPC entry/exit. It must not secretly set player prices, guarantee profit, spawn free stock, or remove valid competitors. Record every intervention in an auditable event log. Use cooldowns, rate limits and hysteresis so fallback suppliers do not oscillate when players connect/disconnect. Prefer pre-existing reserve capacity to emergency external purchases.

For each essential product or service i, estimate demand D_i over a rolling window and reliable local capacity C_i from fulfilled output plus available funded capacity, adjusted for uptime. Let G_i = max(0, D_i - C_i). Reserve coverage may respond to a sustained gap using bounded increments; reduce fallback gradually only after fulfillment is consistently above target. Estimate player contribution from completed orders and shifts, not declared capacity. Separate essential goods (food, housing access, fuel, critical health and public safety) from discretionary goods (arcades, premium vehicles, decor) which may naturally become scarce or unprofitable. Keep customer budgets, material stock, utility capacity and transport limits in the model. Use import/export and agency funding as explicit flows, not hidden money faucets. A player may underprice competitors, fail, or bankrupt a firm without breaking the entire town.

| Metric | Proposed starting acceptance target; tune after simulation |
|---|---|
| Essential order fulfillment | ≥95% over rolling 7 in-game days after warm-up; distinguish deliberately unfilled discretionary demand |
| Critical service availability | ≥95% of scheduled capacity or configured response SLA; emergency fallback bounded |
| Price stability | Essential basket changes within ±15% over 30 in-game days under steady baseline, excluding explicit shocks |
| Employment / housing | Available starter job and affordable rental options for new entrants; track vacancies and household cash exhaustion |
| NPC competition | Finite stock, real wages/costs, no unlimited loss-making price floors; entry/exit tracked |
| Monetary consistency | Zero unexplained currency creation, negative unauthorized balances or unbalanced transactions |
| Material consistency | Zero unexplained duplication/loss; stock changes reconcile with recipes, consumption, imports, exports and waste |
| Transition resilience | After abrupt player arrival/departure, essential fulfillment recovers to target within 7 in-game days under ordinary load |
| Player viability | Starter business can earn positive operating margin under competent play and plausible demand, not guaranteed profits for every strategy |

Use a headless economic simulator and scenario matrix: 0-player baseline, one human entrant per industry, multiple competitors, 2/8/32-player-equivalent demand, all players offline, mass joins/leaves, bankruptcies, supply shocks, wage changes, a major factory closure, service vacancies and restart/replay. Run many seeded simulations over 365 days and multi-year accelerated runs. Report price distributions, shortages, throughput, cash/credit, wealth concentration, queues, capacity, NPC displacement, interventions and entrant payback time. Calibrate against human playtests. Exact economic equilibrium, realistic macroeconomics and a profitable business for every player cannot be guaranteed; these are measurable design goals.

### Price formation
Players choose asking prices; NPCs compare offers, distance, quality and stock. A regional reference price is a signal, not a compulsory player price. Proposed illustrative rule: p_next = clamp(p_now × exp(k × imbalance), p_min, p_max), where imbalance = (demand - supply) / max(demand + supply, epsilon). Smooth updates, account for inventory and substitute goods, and calibrate k, bounds and time windows in headless simulations. This is a starting model, not a validated economic equilibrium.

### Money and ownership
Personal wallets and company accounts are distinct. Money uses integer minor units (cents), not floating point. Each transaction has a unique ID, balanced ledger entries, actor identity and a reason. Transfers conserve currency; explicit fiscal and external-market accounts record issuance or retirement. Inventory and money exchanges commit atomically or not at all.

| Sources of player income | Costs and sinks |
|---|---|
| NPC wages and contract payments | External imports and NPC services |
| Product sales and service fees | Utilities, upkeep and maintenance |
| Rent, dividends and interest | Taxes and bounded fees |
| Export revenue and public contracts | Depreciation and replacement purchases |

Transfers between players do not change money supply. Taxes are a transfer unless actually retired or spent outside the modeled economy. Equipment wear reduces asset value, not currency directly. Track active money supply, credit, price index, wealth concentration, contract completion, availability and player purchasing power.

### Finance
Support cash, bank deposits, company accounts, invoices, escrow, secured loans and lease payments. Loans have explicit repayment schedules and collateral limits; no unlimited borrowing. Bankruptcy supports restructuring, asset sales and a restart path. A player's personal starter essentials remain accessible. Defer speculative stock markets, player banks and complex macroeconomics until the core economy is stable.

### Long-running stability
Tune NPC demand and supply, resource renewal, import/export limits, operating expenses and land availability through configurable server policies. No pay-to-win or real-money trading is assumed. Economic changes should be observable, versioned and tested against old saves. Avoid arbitrary global confiscation or routine wipes as a balance tool.

---
## 08 | Criminal enterprises and underground economy
### Design intent
Crime is an optional fictional business and risk-management playstyle. It should interact with the world and create meaningful police work, without turning the entire server into a griefing contest. Criminals may operate independently, form organizations, own legal property and participate in ordinary commerce. Legal and illicit activity use shared inventory, property, contract and transaction systems with distinct rules and labels.

### Gameplay categories
- Fictional contraband manufacturing: invented substances, invented ingredient tokens, abstract production machines and quality grades. No real chemical recipes, preparation methods or operational drug instructions.
- Underground trade: NPC and opted-in player buyers, fictional contracts, limited demand, reputation and uncertain outcomes.
- Theft and heist scenarios: bounded game events, protected targets, explicit interaction prompts and recoverable losses.
- Organizations: shared resources, ranks, permissions and reputation. No mandatory gang affiliation.
- Consequences: in-game fines, confiscation of specific illicit items, case-based restrictions, temporary detention and rehabilitation paths.

### Optional antagonist and theft scenarios
The requested terrorist role is treated as a fictional crisis-event antagonist, NPC-driven by default; it is not a normal economic occupation. If player-controlled scenarios are approved, use bounded opt-in events, abstract objectives, authored maps, server-defined outcomes, fictional factions and rewards that do not depend on harm to civilians. No real attack tactics, target selection, operational methods, recruitment or ideological promotion. FBI and police careers can investigate and resolve these events even when no human antagonist is online. Theft uses fictional interactions and bounded eligible game assets; no real-world lock bypass, evasion or targeting instructions. Meth lab and marijuana farmer labels refer to fictionalized production/crop mechanics with abstract inputs and no real drug manufacturing or cultivation guidance. A server may disable these roles without removing lawful economic or public-service functionality.

### Business loop
Accept a fictional underground contract → acquire abstract game resources → perform game-specific production interactions → fulfill the contract → receive a reward and risk update → decide whether to reinvest, reduce exposure or return to lawful activity. Use the same machine state and stock reservation model as lawful industry. Illicit demand is finite. Risk and evidence are authored gameplay mechanics rather than real-world evasion techniques.

### Economic integration
Ordinary suppliers sell lawful materials and services. Criminals have normal personal and property expenses. Illicit goods are separate catalog items unavailable through ordinary licensed retail. For mixed businesses, the legal company remains a real operating entity, while any unlawful acts create separate game-defined case events. Do not model actionable real-world laundering, concealment or evasion procedures. NPC and player transactions are logged authoritatively; police access only information allowed by the in-game case system.

### Fairness rules
No guaranteed profit from crime; reward balances against expected losses and legal alternatives. No real-world drug brands or instructional detail. No repeated targeting of the same offline player for profit. Private server operators may disable crime or enable expanded PvP within clear opt-in rules. NPC criminal activity ensures police gameplay exists even in quiet servers. Severe penalties require evidence and independent game-rule validation; roleplay accusations alone are insufficient.

---
## 09 | Police, audits, justice and public services
### Police gameplay
Police are a full career, not server moderators. Their activities include patrol, incident response, traffic interactions, public safety, business inspections, casework, evidence review and helping resolve disputes. NPC dispatch produces assignments when players are offline. Officers receive a salary and performance progression for completed, validated service; not a commission for fines, searches or seizures.

### Three complementary public-service careers
| Agency | Primary jurisdiction and work | Limits and progression |
|---|---|---|
| Local police | Patrol, traffic safety, local incidents, permits, premises inspections, evidence collection | Local jurisdiction, documented scope and independent adjudication; training and supervisory roles |
| Fictional FBI | Referred serious or multi-town incidents, complex game-defined case review, coordination with local police | Case-specific authorization, no universal surveillance or direct economic control; specialist and supervisory roles |
| Fictional IRS | Company tax filings, ledger reconciliation, payroll/declared revenue audits, administrative notices | Financial records limited to authorized audit scope, no police powers by default; examiner, auditor and reviewer roles |

Each agency has NPC and player staff, salary grades, shift rosters, fleet/equipment budgets, office templates, task queues, permissions and escalation rules. Agency funding is sourced from the modeled treasury with a bounded fallback public-service budget, not fine commissions. NPC agencies use identical case validation and due-process rules. Public-service gameplay is not based on maximizing punishment. Players may appeal automated or human decisions; ordinary compliance mistakes receive a correction opportunity. The agencies are fictional gameplay analogues, not a claim about real-world legal jurisdictions or tax procedures.

### Business audit workflow
1. Open a scheduled inspection or case with a game-defined reason and jurisdiction.
2. Verify the company's permit status, declared product categories and authorized inspection scope.
3. Inspect permitted game records, stock categories or premises through dedicated UI and interaction tools.
4. Record validated observations, violations and supporting game-generated evidence.
5. Submit a report; server rules evaluate severity, available evidence and appropriate next actions.
6. Provide notice and a correction window for ordinary administrative issues; escalate severe cases only through defined authorization.

### Evidence and case model
Cases have IDs, subjects, incident references, jurisdiction, evidence records, permissions, status, deadlines and outcomes. Evidence comes from server-generated game events, validated interactions and case records; unverified player allegations cannot trigger asset loss. Case access is role-restricted and logged. In-game records should not expose private out-of-game communications or personal data.

### Justice rules
| Outcome | Design intent |
|---|---|
| Warning / correction order | Fix permit or compliance issues |
| Fine / restitution | Proportionate, documented financial consequence |
| Targeted seizure | Remove specifically adjudicated game items |
| Temporary restriction | Limit specific licenses or activities |
| Detention / sentence | Bounded active-play penalty with alternative tasks |
| Appeal / review | Correct errors, abuse and inconsistent decisions |

Police cannot arbitrarily teleport, seize property, access all inventories or ban accounts. Arrests and force require server-validated context. Sensitive outcomes require automated rule checks or independent authorized review; NPC adjudication handles small servers. Proposed default detention is capped at 10 active minutes per incident, subject to playtesting. No permanent loss of a character for ordinary crime.

### Oversight and player protection
Police actions are audited separately from economy logs. False reports, repeated unauthorized searches and abuse can suspend duty permissions. Moderation staff have separate out-of-character authority. Public service budgets are bounded and salary funded by the simulated public account. Avoid a police quota or enforcement-driven revenue loop. Law-abiding players should experience policing as predictable and fair, not harassment.

---
## 10 | Personal life, property and progression
### Wealth has a purpose beyond business expansion
Players spend money on personal homes, apartments, garages, furniture, vehicles, clothes, hobbies, collections and social spaces. Personal construction uses the same building tools as commercial construction. A successful company can fund an increasingly customized life, while players who prefer a modest home can reinvest profits instead.

### Personal systems
- Character creation: appearance, outfits and customizable identity; no stat advantages from cosmetic purchases.
- Homes: own or rent, customize rooms, invite friends, use storage and display earned possessions.
- Vehicles: purchase, customize, maintain and store; practical differences in capacity, efficiency and handling.
- Social activities: visit friends, host gatherings, race in designated areas, participate in markets and community events.
- Optional light needs: food, rest and comfort as modest incentives, not an oppressive survival meter.

### Driving, vehicles and transport
Vehicles are functional assets, not cosmetics alone. Drive first- or third-person using keyboard/controller and optional wheel support; road handling, acceleration, braking, steering, suspension, collision, fuel, cargo weight, wear and damage vary by vehicle class. Begin with a car, pickup/van, box truck and forklift; expand to tractors, trailers, delivery trucks, police vehicles and construction machinery. Include enter/exit, seat permissions, parking, vehicle keys/access, cargo slots, loading/unloading, service intervals, refueling, purchases, registration and fleet assignments. NPC drivers fulfill routes using logical traffic and delivery jobs when unobserved; nearby vehicles use physical representation. Traffic signals, lane rules and collision consequences apply within game-defined bounds. No instant teleporting of commercial goods without an explicit delivery service and elapsed time. Server validates vehicle ownership, cargo and significant collisions; use prediction/interpolation for responsiveness. Test steering, slopes, reversing, loading, parking, reconnects, latency and vehicle recovery. Vehicle customization includes color, wheels, trim, interiors and licensed gameplay upgrades such as cargo racks or engine performance within class limits.

### Guns, health and medical services
Include a game-level firearms and health system for law enforcement, opted-in conflict and authored scenarios. Model fictional weapon classes, inventory/equipment slots, animation, hit registration, ammo as game items, damage, recovery and server-defined use restrictions. No real-world weapon construction, tactical instruction or operational training. Use server-authoritative damage, validated permissions, safe zones and clear UI feedback. Health tracks vitality, abstract injuries and incapacitation; medical supplies and doctor appointments restore game health through simple actions. NPC clinics provide fallback treatment if no human doctor is online. Respawn, treatment costs and equipment loss are bounded; no irreversible character deletion by default. Restrict player attacks in ordinary shops, homes and starter areas; any expanded PvP requires explicit server rules. Do not reward random civilian harm or let weapons bypass property, audit or transaction permissions. Add accessible options for effects and violence intensity. Combat is a supporting system rather than the dominant economic loop.

### Player customization, personal spending and upgrades
Character creation includes face/body presets, hair, skin appearance, outfits, uniforms, accessories and saved wardrobe sets. Personal funds can buy clothing, furniture, electronics, art, vehicles, homes, garages, recreational items and business investments. Allow custom interiors, exterior material/color choices, signs, displays and shared home templates. Progression includes better tools, higher machine throughput, storage expansion, vehicle capacity, staff training, utility capacity, décor and shop presentation, automation and additional branches. Upgrades require money/materials and explicit installation time or labor; equipment upgrades have tradeoffs such as power draw, maintenance or floor space. No cosmetic pay-to-win, mandatory real-money purchases or unexplained stat multipliers. Personal and company spending remain separately accounted for. In-game phone and terminals expose balances, contracts, jobs, catalog, market prices, vehicles, property and character inventory.

### Progression axes
| Axis | Example unlocks |
|---|---|
| Skills | More efficient operation, management and construction |
| Business reputation | Larger contracts and better supplier relationships |
| Assets | Property, vehicles, machinery, productive capacity |
| Licenses / qualifications | New industry and duty opportunities |
| Social standing | Community projects, recognition and cooperative goals |
| Criminal reputation | Fictional underground opportunities and risk tiers |
| Police service | Training, responsibilities and case permissions |

Progression should reflect capabilities and player decisions, not character levels that make newcomers helpless. Skill improves efficiency or options within bounded limits. Player competence and useful infrastructure matter more than grinding. Avoid permanent account power based on time spent online.

### Long-term goals
Build a dream house; design a recognizable storefront; own a fleet; grow a regional company; establish a cooperative industrial district; complete a public infrastructure contract; become a respected officer; retire or sell a business and start another. These are optional ambitions rather than a linear endgame. Seasonal events may add content and contracts without resetting progress.

---
## 11 | Multiplayer, social rules and hosting
### Supported configurations
| Mode | Design |
|---|---|
| Solo | Same core simulation with NPC firms, customers and officers |
| LAN | Direct connection, no external account requirement by default |
| Listen server | Small friend groups; world pauses when host exits |
| Dedicated server | Headless, persistent, configurable private or public world |
| Online public | Optional discovery and authentication; moderation and rules |

Initial target is 2–8 concurrent players in one district. Stretch target is 32 on a larger county after profiling; 64+ is research, not a commitment. Each server owns its world and economy. Cross-server transfers are not supported initially, avoiding duplication and arbitrage. Private LAN worlds can use offline identity and local connections; secure public identity must be designed separately.

### Authority and transactions
The server validates movement, construction, permissions, purchases, inventory transfers, machine commands and police actions. Clients send intent, not final results. Use replication, interpolation and prediction where suitable for responsive physical gameplay. Economic actions receive durable, idempotent transaction IDs; disconnects cannot repeat purchases or deliveries. Clients receive only relevant data, not a complete copy of private accounts or case records.

### Cooperative and competitive rules
Shared companies support contribution tracking, owner-approved profit distribution, role-based access and clear exit rules. Business disputes have auditable contract outcomes. Players can compete on price and quality without attacking one another. Default public worlds restrict PvP, enforce protected homes and starter facilities, and allow only explicitly designed criminal interactions. Optional roleplay and competitive servers may relax limits; publish these before joining.

### Administration and accessibility
Configurable crime, NPC population, difficulty, economy parameters, offline progression, permissions and backup policies. Separate admin commands from police tools. Log destructive administrative actions. Support text chat, opt-in proximity voice, mute/block, reports and accessible controls. Do not use actual money as in-game stakes. Provide private hosted worlds without mandatory cloud services; online discovery can be optional.

### Connection handling
Reconnect restores authoritative position and possessions. A disconnected avatar is protected after a bounded transition, except in an active opt-in event with predeclared rules. Gracefully recover incomplete transactions and active jobs. No character duplicates on concurrent logins. Dedicated servers remain running without clients and support planned maintenance.

---
## 12 | Technical architecture and persistence
### Proposed implementation
Unreal Engine 5 C++ gameplay modules, Blueprint/UMG for configured presentation, native networking and a testable C++ simulation core. Start as a modular monolith within the authoritative server, not a fleet of microservices. Make the simulation library runnable headless for testing. Keep business logic independent of rendered actors so a warehouse can operate off-screen.

**Data flow:** Client intent → authenticated server command → authorization and validation → simulation transaction → durable commit → replication/event notification → client presentation. Never treat a successful animation as confirmation of a transaction.

| Module | Responsibility |
|---|---|
| World / Construction | Parcels, structures, placement, spatial relevance |
| Identity / Permissions | Accounts, roles, companies, ownership |
| Inventory / Logistics | Items, custody, shipments, reservations |
| Production / Utilities | Machines, recipes, job scheduling, power |
| Economy / Finance | Accounts, ledger, pricing, contracts, NPC demand |
| Law / Cases | Permits, incidents, evidence and adjudication |
| Persistence | Snapshots, transactions, migrations, recovery |
| Presentation | Actors, audio, animation, UI, input and networking |

### Canonical data model
Stable IDs for World, Character, Company, Parcel, Structure, Module, Machine, ItemType, InventoryStack, Account, LedgerEntry, Contract, Shipment, Permit, Incident, Case, Evidence and Template. Relationships carry explicit ownership, permission, location, revision and lifecycle fields. Catalog definitions are versioned separately from player state. Avoid serializing raw actor pointers as durable identifiers.

### NPC, town and business data extensions
Add Town, Household, CustomerDemand, EmploymentContract, Shift, JobTask, BusinessType, ServiceOrder, EquipmentDefinition, Vehicle, CargoSlot, HealthState, CharacterAppearance, Upgrade, FiscalAccount, Agency, TaxFiling, MarketOrder, EconomicMetric, CapacityReserve, HandoverRecord and ControllerIntervention. Store stable IDs, revisions, budgets, scheduled events and ownership references. Separate NPC logical identity from spawned actor identity. Reserve one execution lease per job, customer visit or shipment; change the lease atomically when a player takes over. A background simulation must not finish a job simultaneously with the detailed physical actor. Use shared domain commands for NPC and player actions with the same validations; role permissions are checked at the authoritative boundary.

### Simulation scheduling
Proposed starting targets: network/physics server 30 Hz where needed, client 60 FPS; logical machines event-driven or 1 Hz; prices every in-game hour; payroll and rent on scheduled events. Active objects get detailed simulation, distant objects aggregate logically. Use World Partition for rendering/streaming where appropriate; profile replication independently. Local physics is not assumed bitwise deterministic across machines.

### Durable state
Prototype SQLite with one authoritative writer and transactional commits; evaluate PostgreSQL for larger deployments. Store economic changes, inventory ownership and completed jobs atomically. Use versioned snapshots and an append-only journal of authoritative commands/events as appropriate; recovery replays only committed records with idempotency checks. Back up off-host, test restoration, and take migration snapshots before upgrades. Suggested initial RPO: at most five minutes for catastrophic storage failure; RTO: 30 minutes for a small server. Acknowledged transaction durability under ordinary process crashes is a separate zero-loss goal. These are test targets, not current guarantees.

---
## 13 | High-fidelity art, interaction and agent workflow
### Art direction
Contemporary semi-rural county with grounded proportions, believable industrial spaces, weathered materials, realistic lighting, readable signage and a coherent architectural palette. Use Unreal's high-end rendering features where supported and budgeted. Establish art references, scale standards, material families and lighting presets before expanding the asset set. Prioritize attractive playable spaces over cinematic screenshots that cannot run interactively.

### Physical interaction standards
Every important action has clear targeting, prompt, animation, sound and state feedback. Picking up a box, inserting stock, placing a wall, opening a door and loading a truck must feel responsive and consistent. Use collision proxies and interaction anchors; avoid excessive physics jitter. Provide meaningful failure messages, remappable input and readable UI. Machines expose state through visual cues as well as terminals.

### Asset sourcing
Use a curated library of licensed free or owned assets, including suitable Unreal samples, environment packs, materials, animation libraries and original assets. Track source URL, license, redistribution permissions, skeleton, scale, collision, LOD, materials, thumbnails and performance cost. Free is not synonymous with open-source. Verify each package before redistribution. Use templates for functional buildings, not just imported decorative meshes.

### AI-assisted production
An architect maintains contracts and acceptance criteria. Gameplay agents implement bounded vertical features; environment agents place validated assets; QA agents run tests and reproduce failures; vision reviewers inspect screenshots and clips. A human approves gameplay feel and art direction. Use version-compatible editor scripting/MCP where available, plus Unreal automation, scripted input and telemetry. The specific editor integration must be validated before relying on it.

Workflow: design issue → isolated implementation → build → unit/integration tests → launch multiplayer scenario → capture state/video → review → repair → merge. Use separate worktrees for text source, exclusive ownership/locking for binary assets, and a canonical integration branch. Do not let agents invent API names or declare completion without running tests. Store project rules in AGENTS.md and keep feature specs versioned.

### Performance baseline
Proposed reference PC: RTX 5080-class GPU at 1440p, 60 FPS target in the initial district, explicitly recording preset, upscaling and hardware. Track median and p95 frame time, memory, shader compilation, hitching and network bandwidth. Offer lower presets for friends' hardware; do not make the high-end reference PC the minimum requirement without benchmarking.

---
## 14 | Development roadmap and first vertical slice
### Scope strategy
Build a complete small game before building a huge county. No date estimates until team size, tools and measured implementation throughput are known. Each milestone is a release gate rather than a promise of a feature's completion.

| Milestone | Deliverable and gate |
|---|---|
| M0: Tooling | Reproducible UE build, source control, asset inventory, automated test runner, editor agent integration and two-client launch |
| M1: World and ownership | Small district, movement, interaction, parcels, modular template building, save/reload, server validation |
| M2: Lawful commerce | Buy inputs, run machine, transport output, fulfill contract, atomic ledger, company roles, NPC suppliers/customers |
| M3: Three-role loop | Fictional contraband contract, NPC incidents, business permit/audit, validated case outcomes and role permissions |
| M4: Persistence | Dedicated server, unattended simulation, crash recovery, backups, reconnect, long-run economic stability |
| M5: Polish | Visual asset pass, character and machine animation, sound, UI, performance, accessibility, cooperative playtest |
| M6: Expand | Additional products, industries, districts, automation, NPC depth; increase capacity only after profiling |

### Expansion gates for the required catalog
- E1: Fully running NPC town, household demand and labor market, public budgets, bounded external trade, role vacancies and validated handovers; zero-player headless simulation passes before human economy is enabled.
- E2: Playable retailer, factory, builder/landlord and driving/fuel service; first lawful production and retail loop, employees and NPC customer visits; construction and equipment catalog reusable across industries.
- E3: Restaurant, farm, dealership, gas station, laundromat, arcade, real estate and clinic progressively reach full player/NPC parity; upgrade trees and distinctive workflows; expanded item catalog.
- E4: Police, fictional FBI and fictional IRS become distinct fully playable careers with NPC shift coverage, audit/case workflows and agency budgets. Add bounded fictional meth lab, marijuana farmer and thief systems when approved; fictional terrorist antagonist remains an optional separately gated scenario system.
- E5: Multi-town trade and larger persistent map, advanced automation, deeper job and property markets, expanded art/vehicle catalog and long-term balancing. All 19 entries have explicit acceptance tests; do not label an NPC aggregate placeholder a completed playable industry.

### First playable district
One small industrial/commercial neighborhood with starter homes, police station, supplier depot, two purchasable lots, public road and storefront. Start with 2–4 active players (up to 8 test capacity), one lawful production chain, one fictional underground chain, one vehicle class, one construction kit, one NPC dispatch and audit system. No full county, advanced destruction, complex finance, global trade or advanced gang warfare yet.

### First end-to-end scenario
Player A builds a workshop from a template and produces furniture; Player B operates deliveries or a store; Player C enters the fictional underground questline; Player D plays an officer. All can interact with a single simulated market. A routine audit checks a legitimate business; a separate case generated by the fictional scenario is resolved through game rules. Everyone logs out; the dedicated server advances within configured bounds. Restart the server and reconnect: ownership, stock, jobs, balances and cases remain consistent. Expand only after this scenario works repeatedly with NPC replacements for absent roles.

---
## 15 | Quality gates, risks and open decisions
### Mandatory acceptance tests
| Area | Acceptance criterion (proposed) |
|---|---|
| Finance | 100,000 randomized test transactions: no unbalanced ledger, duplicate transfers or unauthorized negative balances |
| Inventory | Concurrent purchase, load, unload and machine completion never duplicate or lose items except declared consumption |
| Building | Template and custom placement validate costs, supports, collision and ownership; saved structure reloads correctly |
| Production | Pause, resume, cancel, power loss and crash recovery reconcile inputs and outputs exactly once |
| Multiplayer | Eight clients under simulated latency and packet loss; reconnect, ownership and actions remain correct |
| Law | Unauthorized audits, seizures, case access and role changes rejected; appeals and penalties recorded |
| Persistence | Kill process during critical commits; restart, migrate and restore backup without acknowledged transaction loss under normal crash assumptions |
| Economy | 365 simulated days with varied NPC/player loads: bounded prices, essential goods availability and sustainable new-player entry |
| NPC economy | Zero humans for 365 simulated days; every required role has a funded logical service or business, households buy and work, essential availability and monetary/material reconciliation meet Chapter 07 targets |
| Handover | Test job takeover, purchase, lease, competing startup, agency appointment, simultaneous claims, disconnect and voluntary sale; preserve valid ownership, contracts, balances and stock; no duplicated jobs or abrupt essential-service collapse |
| Business catalog | Each of 19 entries has an approved specification, NPC operation, player workflow or separately gated antagonist scenario, compatible equipment/location, income or budget, buyer/service demand and multiplayer validation |
| Staffing | NPC and player employees claim tasks exclusively, receive correct pay, cannot withdraw unauthorized funds; shifts and offline spending limits survive restart |
| Driving | Vehicle ownership, handling, fuel, damage, cargo and delivery work under latency, disconnect and save/load; no cargo duplication |
| Health and combat | Unauthorized PvP and damage rejected; validated health changes, medical service, recovery and reconnect tested; no unbounded loss |
| Customization | Character and vehicle appearance, equipment upgrades and building variants persist; templates require materials and do not duplicate assets |
| Balancing | Stress test sudden player population and supply changes; bounded fallback interventions, no automatic monopolies, recovery and prices within tuned targets |
| Visuals | Approved reference scenes; no missing materials, broken animation, major clipping or unreadable interaction prompts |
| Stability | 24-hour unattended server soak and two-hour multi-client play session without critical crash or corruption |

### Risks and mitigation
The largest risks are unbounded scope, fragile networked physics, economic collapse or runaway wealth, role abuse, offline griefing, incompatible assets, poor AI-generated code and save corruption. Mitigate through staged releases, atomic state transitions, bounded rules, separate admin powers, automated scenario testing, curated art and verified backups. No wipe policy raises the cost of schema mistakes; migrations and recovery are core features, not post-launch work.

### Decisions requiring owner approval
- Whether player-controlled fictional terrorist scenarios are desired at all; default NPC-only crisis events until content and moderation design is approved.
- Exact NPC population, time scale, market controller thresholds, starter capital and agency budgets; all numerical examples require calibration.
- Final game name and setting; whether stylized realism or strict photorealism is preferred.
- Default PvP, offline loss, death/respawn and prison rules; degree of criminal roleplay and content rating.
- Whether criminals are informal roles or registered factions; police corruption and governance features.
- Desired starting capital, time scale, world size, player count, product catalog and progression speed.
- Whether public servers share authentication, discovery or content moderation; distribution and monetization model.
- Hosting budget, minimum PC spec, asset licenses and whether mods can add executable code.
### Cars and driving

- many car models with dealerships to sell and buy cars
- gas station and cars need gas
- mechanics and cars need to be repaired
- cars are required for functional reasons (construction vehicles, carryuing cargo) and as a status symbol

### Criminals

- criminals can have guns and theoretically could just go and shoot someone and kill them
- that player will be on the ground, need to be taken to a hospital and if dead, goes to the morgue and has to make a new character with all progress/possesions lost unless they setup a family trust in which case they can be reborn back into their family to continue their family dyansty/wealth/power

- the deterant for a player just killing everyone is that the cops will catch them and they will recipeve a massive sentence where they wont be bale to participate in society for a very long time
- players cna show that they were rehabilited or try to break out of jail
- players can also get very long jail sentences for selling drugs and drugs can kill players who use them and if a player sells another player drugs restuling in their death then they can be charged with murder. similarly crime is dirty buisness and requires participating in violent beahviors to contnue going on .



**Definition of done:** A feature is complete only when its requirements, authoritative rules, save/load behavior, automated tests, multiplayer behavior, visuals, performance and player-facing usability have been demonstrated. The master vision is intentionally expansive; M0–M5 define a constrained first release. All numeric values and policy defaults in this draft are tunable hypotheses. No implementation, benchmarking, license verification or commercial feasibility study has been performed.

