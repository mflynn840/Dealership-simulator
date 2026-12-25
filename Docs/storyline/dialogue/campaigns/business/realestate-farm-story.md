# Enterprise County Realty & Greenvalley Farm — 6-Chapter Branching Storyline

**Campaign ID:** `realestate-farm-bridge`  
**Pillars:** `BUS-05` (Landlord), `BUS-18` (Real Estate Brokerage), `BUS-08` (Seasonal Farm & Farmers Market)  
**Target TTS Engine:** Qwen3-TTS (`VO_RE01_OpenHouse` .. `VO_Farm06_HarvestFest`)  
**Total Chapters:** 6 (each with A/B player choices, persistent story flags, faction reputation deltas, and economy links)

---

## Cast & Voice Profiles (Qwen3-TTS Ready)

| Character ID | Full Name | Role | Voice Profile | Pitch / Pace / Tone |
| :--- | :--- | :--- | :--- | :--- |
| `broker_nora` | Nora Halstead | Principal Broker, Enterprise County Realty | Female, 44, warm contralto, crisp Midwest diction | Mid-low · Measured · Assured, ethical, sharp with numbers |
| `inspector_samira` | Samira Patel, PE | Licensed Title & Building Inspector | Female, 36, clear mezzo, neutral professional | Mid · Brisk · Analytical, calm under pressure |
| `tenant_elena` | Elena Rostova | Oakridge Duplex Tenant & Bakery Apprentice | Female, 29, expressive alto, subtle warmth | Mid · Conversational · Sincere, proud of her home |
| `heir_tobias` | Tobias Greenvalley | Nephew of Mabel Greenvalley Estate | Male, 52, weathered baritone, gentle cadence | Low · Unhurried · Nostalgic, protective of family soil |
| `buyer_gabi` | Gabi Mercer | Manager, Enterprise Diner & Kitchen | Female, 38, upbeat warm mezzo | Mid-high · Energetic · Practical, quality-obsessed |
| `host_marcus` | Marcus Bell | Chair, County Harvest & Market Board | Male, 47, resonant baritone, civic polish | Mid-low · Buoyant · Welcoming, celebratory |
| `player` | Player Character | Broker / Landlord / Farm Steward | Neutral adaptable lead profile | Mid · Natural · Grounded, responsive |

---

## Storyline Arc Overview

```mermaid
flowchart LR
    C1["VO_RE01_OpenHouse\n(First Staging & Comps)"]
    C2["VO_RE02_LienEscrow\n(Oakridge Lien & Inspection)"]
    C3["VO_RE03_TenantFirstKey\n(Lease Preservation & Repair)"]
    C4["VO_Farm04_SoilSpring\n(Greenvalley Farmstead Deed)"]
    C5["VO_Farm05_MarketContract\n(Market Stall vs Diner B2B)"]
    C6["VO_Farm06_HarvestFest\n(Autumn Jubilee & Legacy)"]
    C1 --> C2 --> C3 --> C4 --> C5 --> C6
```

---

## Chapter 1 — `VO_RE01_OpenHouse`: The Porch Light Test

**Quest ID:** `re_01_open_house`  
**Location:** `118 Maple Creek Rd` (`PROP-01`) & Enterprise County Realty Office  
**Gameplay Systems:** `RunAppraisal`, `SignListingAgreement`, `HostOpenHouse`  
**Objective:** Pull three comparable county sales for `PROP-01`, sign the listing agreement with Arthur Pendelton, and host a staged open house.

### Dialogue Script

#### `[VO_RE01_OpenHouse_01]` `broker_nora` | crisp, mentoring, walking the front porch at golden hour
Before you unlock the deadbolt, look at what the comps actually say. Three houses on Maple Creek closed inside forty days. No guesswork, no inflating the square footage to make a seller smile. Real brokerage starts with honest math and a porch light that makes neighbors slow down.

#### `[VO_RE01_OpenHouse_02]` `player` | curious, holding the MLS clipboard
Arthur wants to list twenty thousand above the highest comp. Should I stage the house first and let the foot traffic speak, or walk him straight through the price adjustments right now?

#### `[VO_RE01_OpenHouse_03]` `broker_nora` | calm, letting the player pick their style
Either road closes deals in this county, partner — just remember what each one buys you. Overpricing stalls days on market. Honest numbers earn repeat clients.

### Branching Choice — `RE01_LISTING_APPROACH`

| Choice | Label | Persistent Flag | Reputation Delta | Economic / Gameplay Effect |
| :--- | :--- | :--- | :--- | :--- |
| **A** | *Hold firm on the comps and price transparently* | `RE_PRICED_BY_COMPS` | `Citizens +4`, `Merchants +3` | Appraisal confidence bonus `+0.05`, faster offer arrival (Round 1 near asking). |
| **B** | *List high and invest in premium open-house staging* | `RE_STAGED_HIGH` | `Merchants +2`, `Press +3` | Staging budget `$1,500`, `StagingAppealMultiplier` rises to `1.22x`, risk of seller counteroffer. |

#### `[VO_RE01_OpenHouse_04A]` `broker_nora` | pleased, tapping the signature line *(if Choice A)*
Good spine. Arthur trusts the ledger more than his nostalgia once he sees the side-by-side price per square foot. Get the sign in the lawn and greet the first buyers cleanly.

#### `[VO_RE01_OpenHouse_04B]` `broker_nora` | wry, checking her watch *(if Choice B)*
Bold staging can lift perceived value — fresh linen, warm lamps, zero clutter. Just be ready to pivot the moment the inspection counteroffer lands on my desk.

---

## Chapter 2 — `VO_RE02_LienEscrow`: Ink Beneath the Deed

**Quest ID:** `re_02_lien_escrow`  
**Location:** `72 Oakridge Duplex Ct` (`PROP-03`) & County Recorder Desk  
**Gameplay Systems:** `SubmitOffer`, `CounterOffer`, `AcceptOfferAndOpenEscrow`, `RunTitleSearch`, `ClearTitleLien`, `RunPropertyInspection`  
**Objective:** Open escrow on the Oakridge Duplex, complete the title commitment search, resolve the hidden mechanic's lien, and verify inspection habitability.

### Dialogue Script

#### `[VO_RE02_LienEscrow_01]` `inspector_samira` | steady, flipping open a crimson title binder
Glad you ordered the full title search before wiring closing cash. Timberline Contracting recorded a six-thousand-two-hundred-dollar mechanic's lien against Oakridge Duplex ninety days back for siding repairs nobody settled. If this closes dirty, your buyer inherits somebody else's lawsuit.

#### `[VO_RE02_LienEscrow_02]` `player` | focused, scanning the settlement worksheet
And the physical walkthrough? Did the HVAC and roof pass?

#### `[VO_RE02_LienEscrow_03]` `inspector_samira` | matter-of-fact, tapping her tablet
Framing and electrical are clean. Minor water-heater advisory, nothing unsafe. Clear that lien through escrow before I stamp Clear to Close, and keep your seller's prorated county taxes balanced to the exact cent.

#### `[VO_RE02_LienEscrow_04]` `broker_nora` | sharp, leaning across the closing table
Your buyer's financing clock expires Friday. Pay the lien directly from seller closing proceeds to keep the timeline intact, or pause escrow and demand a price reduction before signing.

### Branching Choice — `RE02_LIEN_RESOLUTION`

| Choice | Label | Persistent Flag | Reputation Delta | Economic / Gameplay Effect |
| :--- | :--- | :--- | :--- | :--- |
| **A** | *Deduct full lien payoff + release fee from seller proceeds* | `RE_LIEN_SETTLED_CLEAN` | `Courts +5`, `Citizens +3` | Clean closing on target day; commission disbursed immediately (`6%` exact split). |
| **B** | *Renegotiate a buyer credit and delay closing 10 days* | `RE_LIEN_CREDIT_SPLIT` | `Merchants +4`, `Courts +1` | Buyer saves `$2,000` credit at close; seller proceeds adjusted; escrow stays open longer. |

#### `[VO_RE02_LienEscrow_05A]` `inspector_samira` | approving, sealing the title packet *(if Choice A)*
That is textbook escrow work. Every penny accounted for, release recorded with the county, zero clouds left on the deed.

#### `[VO_RE02_LienEscrow_05B]` `broker_nora` | pragmatic, drafting the addendum *(if Choice B)*
Tough bargaining, fair paperwork. Just make sure both signatures hit the addendum before the earnest window rolls over.

---

## Chapter 3 — `VO_RE03_TenantFirstKey`: People Stay When Deeds Move

**Quest ID:** `re_03_tenant_first_key`  
**Location:** `72 Oakridge Duplex Ct`, Unit A (`LEASE-0001`)  
**Gameplay Systems:** `CloseEscrowAndTransferDeed` (lease preservation), `OpenMaintenanceTicket`, `CompleteMaintenanceTicket`, `PostMonthlyRentBill`  
**Objective:** Complete the deed transfer while honoring Elena Rostova's active lease, keep her access key token valid, and resolve the urgent HVAC maintenance ticket.

### Dialogue Script

#### `[VO_RE03_TenantFirstKey_01]` `tenant_elena` | cautious, holding her apartment key ring in the doorway
I saw the sold rider go up on the lawn. Please tell me straight — do I have thirty days to pack my flour sacks and move out, or does the new owner actually honor my lease?

#### `[VO_RE03_TenantFirstKey_02]` `player` | reassuring, setting down a printed lease copy
In Enterprise County, a deed transfer never wipes an active lease. Same rent, same security deposit locked in escrow, same key token. I am also the one handling your north-unit furnace ticket today.

#### `[VO_RE03_TenantFirstKey_03]` `tenant_elena` | relieved, shoulders dropping with a quiet smile
The blower has been rattling all week. Wait — if you fix heat that fast, I will stop worrying about moving. Tell your new owner I always pay before the seven-day grace period ends.

#### `[VO_RE03_TenantFirstKey_04]` `broker_nora` | reflective, stepping up beside the porch rail
And when you manage roofs and heaters honestly, landlords earn something stronger than one closing check. By the way — Mabel Greenvalley's estate executor called the office. The eighteen-acre farmstead out on Greenvalley Road just hit the MLS with a municipal fine lien. Might be time to bridge brokerage and soil.

### Branching Choice — `RE03_LANDLORD_POSTURE`

| Choice | Label | Persistent Flag | Reputation Delta | Economic / Gameplay Effect |
| :--- | :--- | :--- | :--- | :--- |
| **A** | *Complete urgent HVAC repair immediately & freeze renewal rent* | `LANDLORD_TENANT_CHAMPION` | `Citizens +6`, `TownHall +2` | `TenantSatisfaction` rises to `0.97`; renewal capped at `0%` increase; lowers turnover risk. |
| **B** | *Schedule standard repair & propose statutory 5% renewal cap* | `LANDLORD_MARKET_MAX` | `Merchants +3`, `Citizens -1` | Preserves cash margin while remaining fully compliant with the county 5% cap. |

#### `[VO_RE03_TenantFirstKey_05A]` `tenant_elena` | warm, genuine *(if Choice A)*
Thank you for treating Unit A like somebody's real life instead of a spreadsheet row. I will save you a loaf of rosemary sourdough on Saturday.

#### `[VO_RE03_TenantFirstKey_05B]` `broker_nora` | brisk, closing her binder *(if Choice B)*
Fair, legal, documented in writing. Clear notice, honest repair schedule, zero surprises. Now let us drive out to Greenvalley before someone buys that pasture for strip-mall gravel.

---

## Chapter 4 — `VO_Farm04_SoilSpring`: The Acreage Beneath the Fine

**Quest ID:** `farm_04_soil_spring`  
**Location:** `910 Greenvalley Farmstead` (`PROP-11`)  
**Gameplay Systems:** `ClearTitleLien`, `TillPlot`, `PlantCrop`, `ApplySoilAction`, `OrganicTracker`  
**Objective:** Clear the municipal fine lien on Greenvalley Farmstead, inspect soil NPK/pH across the starter plots, and plant a nitrogen-fixing crop rotation.

### Dialogue Script

#### `[VO_Farm04_SoilSpring_01]` `heir_tobias` | quiet, kneeling to crumble dark loam between his fingers
Aunt Mabel kept this red barn standing through two droughts and a county rezoning battle. All that is left blocking the deed is a three-thousand-two-hundred-fifty-dollar drainage fine from a washed culvert. Everyone else looked at the acreage and asked how many duplexes fit.

#### `[VO_Farm04_SoilSpring_02]` `player` | attentive, opening the soil test kit
I want to run it as a working farmstead again. Nitrogen is dipping on Plots Three and Four — if we sow soybeans or clover first instead of chasing heavy corn back-to-back, the roots rebuild the field naturally.

#### `[VO_Farm04_SoilSpring_03]` `heir_tobias` | brightening, eyes lifting toward the spring creek
You actually read the dirt before touching the tractor. One promise, then: tell me whether you are rushing synthetic fertilizer for fast summer tonnage, or staying clean thirty days to win the county organic seal back.

### Branching Choice — `FARM04_AGRONOMY_PATH`

| Choice | Label | Persistent Flag | Reputation Delta | Economic / Gameplay Effect |
| :--- | :--- | :--- | :--- | :--- |
| **A** | *Commit to organic compost & legume rotation for certification* | `FARM_ORGANIC_PATH` | `Citizens +5`, `Regulators +4` | Preserves `OrganicTracker` streak toward Day-30 seal (`+25%..+35%` market price premium). |
| **B** | *Boost depleted plots with synthetic NPK for fast volume yield* | `FARM_CONVENTIONAL_PATH` | `Merchants +3`, `Regulators -1` | Immediate NPK jump (`+26 N / +18 P / +18 K`); resets organic compliance streak (`ViolationCount +1`). |

#### `[VO_Farm04_SoilSpring_04A]` `heir_tobias` | moved, handing over the brass barn key *(if Choice A)*
Mabel would smile hearing that. Use the chicken-coop compost pile out back — waste nothing, and those beds will feed the whole valley for twenty years.

#### `[VO_Farm04_SoilSpring_04B]` `heir_tobias` | realistic, nodding slowly *(if Choice B)*
A farm has to pay its mortgage before it wins ribbons. Just log every bag you spread so the county inspector never flags an audit surprise.

---

## Chapter 5 — `VO_Farm05_MarketContract`: Booth Awning or Kitchen Pass

**Quest ID:** `farm_05_market_contract`  
**Location:** Greenvalley Cold Storage & Farmers Market Square  
**Gameplay Systems:** `RunSpoilageCheck`, `SellAtFarmersMarketStall`, `CreateWholesaleContract`, `DeliverToWholesaleContract`, `EnrollCSASubscription`  
**Objective:** Move freshly harvested berries and heirloom tomatoes before spoilage hits — balancing direct-to-consumer stall margins, Enterprise Diner wholesale crates, and weekly CSA boxes.

### Dialogue Script

#### `[VO_Farm05_MarketContract_01]` `buyer_gabi` | upbeat, lifting a chilled crate of strawberries
Smell that sweetness! Enterprise Diner is burning through six crates of berries a week for the weekend brunch board, and cold storage only buys us a narrow window before soft fruit turns. I can lock you into a dependable B2B contract right now — guaranteed pickup, exact unit price, zero stall fees.

#### `[VO_Farm05_MarketContract_02]` `player` | weighing the clipboard and market chalkboard
Guaranteed diner money stabilizes cash flow. On the other hand, retail shoppers at Saturday's market stall pay a freshness premium — especially once neighborhood CSA families subscribe for weekly harvest boxes.

#### `[VO_Farm05_MarketContract_03]` `buyer_gabi` | grinning, checking her watch
Pick your lead channel wisely. Contracts punish short deliveries, and stalls punish stale trays. Keep quality above seventy and cold storage humming, and I will introduce you to every grocer on Main Street.

### Branching Choice — `FARM05_SALES_STRATEGY`

| Choice | Label | Persistent Flag | Reputation Delta | Economic / Gameplay Effect |
| :--- | :--- | :--- | :--- | :--- |
| **A** | *Prioritize Enterprise Diner B2B wholesale supply contract* | `FARM_B2B_PARTNER` | `Merchants +5`, `TownHall +2` | Unlocks reliable recurring restaurant/grocer orders; lower variance, lower stall fees. |
| **B** | *Prioritize Farmers Market Stall + weekly CSA household boxes* | `FARM_DIRECT_CSA` | `Citizens +6`, `Press +3` | Higher per-unit margin during festivals (`1.35x..1.65x`); builds `MarketReputation` faster. |

#### `[VO_Farm05_MarketContract_04A]` `buyer_gabi` | delighted, shaking hands *(if Choice A)*
Deal! First pallet drops at the kitchen loading door Tuesday before six. Wait until Chef Marco tastes tomatoes picked the same morning they hit the skillet.

#### `[VO_Farm05_MarketContract_04B]` `host_marcus` | enthusiastic, waving a canvas tote *(if Choice B)*
Smart play! Nothing brings Enterprise County downtown like a green awning overflowing with morning produce and neighbors trading recipes beside your chalkboard.

---

## Chapter 6 — `VO_Farm06_HarvestFest`: Title, Harvest, and Home

**Quest ID:** `farm_06_harvest_fest`  
**Location:** Town Square Autumn Harvest Pavilion (`Fall Days 20–26`, `1.65x` Festival Surge)  
**Gameplay Systems:** `GetActiveFestivalInfo`, `SellAtFarmersMarketStall`, `CollectPenOutputs`, `SellLivestockAtAuction`, `CaptureSnapshot`  
**Objective:** Bring together the full county loop — deliver festival pumpkins, raw honey, eggs, and apples during the **Autumn Harvest & Pumpkin Fest**, and dedicate the farmstead's future.

### Dialogue Script

#### `[VO_Farm06_HarvestFest_01]` `host_marcus` | buoyant, tapping the brass microphone under warm string lights
Look around this square! Six months ago, Greenvalley Farmstead was buried under a municipal lien, Maple Creek needed honest comps, and Oakridge tenants wondered who would answer the phone when the heat cut out. Tonight every stall is full and the whole valley smells like honeycrisp cider.

#### `[VO_Farm06_HarvestFest_02]` `broker_nora` | warm, clinking two paper cider cups
You turned brokerage fees into kept promises and kept promises into a working farm. Buyers want to know what you are building next — a regional land trust protecting agricultural zoning, or an expanded mixed-use portfolio funding new duplexes and cold-storage barns.

#### `[VO_Farm06_HarvestFest_03]` `heir_tobias` | proud, smiling beside a pyramid of sugar pumpkins
Aunt Mabel used to say a county stays wealthy when people still know who built their roof and who grew their supper. Whatever sign you nail to the gate tomorrow, you earned it fairly.

### Branching Choice — `FARM06_LEGACY_CHARTER`

| Choice | Label | Persistent Flag | Reputation Delta | Economic / Gameplay Effect |
| :--- | :--- | :--- | :--- | :--- |
| **A** | *Establish the Greenvalley Agricultural Preservation Covenant* | `LEGACY_FARMLAND_TRUST` | `Citizens +8`, `Regulators +6`, `Press +4` | Permanent `AG_Agricultural` protection bonus; festival demand multiplier `+0.10x`; unlocks Heirloom Seed grant. |
| **B** | *Launch the County Realty & Agri-Supply Expansion Syndicate* | `LEGACY_PORTFOLIO_SYNDICATE` | `Merchants +8`, `TownHall +4`, `Courts +3` | Brokerage commission reputation boost; lowers renovation/cold-storage upgrade fees by `10%`. |

#### `[VO_Farm06_HarvestFest_04A]` `host_marcus` | triumphant, raising a carved pumpkin trophy *(if Choice A)*
Here is to black soil, clean deeds, and tables that never run empty! Greenvalley Farm stays green for the next generation of Enterprise County!

#### `[VO_Farm06_HarvestFest_04B]` `broker_nora` | crisp, smiling wide *(if Choice B)*
From starter ranches to refrigerated barns, we are building a county where every square foot earns its keep honestly. Grab a cider before the line clears — tomorrow morning, escrow opens at eight sharp.

---

## TTS Audio Cue Manifest

| Cue ID | Speaker | Approx. Duration | Trigger |
| :--- | :--- | :--- | :--- |
| `VO_RE01_OpenHouse_01..04B` | `broker_nora`, `player` | ~42s | Start/complete `PROP-01` appraisal & open house |
| `VO_RE02_LienEscrow_01..05B` | `inspector_samira`, `broker_nora`, `player` | ~46s | Open escrow & run title search on `PROP-03` |
| `VO_RE03_TenantFirstKey_01..05B` | `tenant_elena`, `broker_nora`, `player` | ~48s | Closing preserves `LEASE-0001` & HVAC repair |
| `VO_Farm04_SoilSpring_01..04B` | `heir_tobias`, `player` | ~44s | Clear lien & till/plant `PROP-11` farmstead |
| `VO_Farm05_MarketContract_01..04B` | `buyer_gabi`, `host_marcus`, `player` | ~45s | First strawberry harvest & market/B2B pitch |
| `VO_Farm06_HarvestFest_01..04B` | `host_marcus`, `broker_nora`, `heir_tobias` | ~52s | Autumn Harvest & Pumpkin Fest (`Fall 20–26`) |
