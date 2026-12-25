# Wave 6 Pillar 8 — Economy OS, Freight Logistics & Extended Campaigns

Implementation reference for the Wave 6 backend subsystems in `Source/TP_ThirdPerson/`. All monetary quantities use strict **integer EC cents (`int64`)** and all subsystems expose pure deterministic APIs usable headless in UE automation tests.

## New Files

| File | Primary Export | Scope |
|---|---|---|
| `Source/TP_ThirdPerson/Construction/CountyBankingAndMarketplaceOS.h/.cpp` | `UCountyBankingAndMarketplaceOSSubsystem` | Banking, Double-Entry Ledger, Credit Score, Loans/Mortgages, Insurance, 16-Ticker Stock Exchange, 44-SKU B2B Marketplace, Reviews, Contacts, SMS/Email, Calendar, Tax Estimator |
| `Source/TP_ThirdPerson/Construction/CountyFreightAndLogistics.h/.cpp` | `UCountyFreightAndLogisticsSubsystem` | 10-Depot Freight Network, 10×10 Route Matrix, Palletized BOL, Seal Tamper Check, Cold-Chain Monitor, Driver HOS Clock, Weigh Station, Detention Fees, SLA & Settlement |
| `Source/TP_ThirdPerson/Quests/CountyExtendedCampaignRuntime.h/.cpp` | `UCountyExtendedCampaignRuntimeSubsystem` | 28 Campaigns / 84 Chapters (all 13 business + 14 planned + Cafe), A/B Branching Persistent Flags, 8 County Factions, Idempotent Completion Receipts, Deterministic Radiant Odd-Job Generator |
| `Source/TP_ThirdPerson/Quests/CountyWave6IntegrationTests.cpp` | 14 UE Automation Tests | `EnterpriseCounty.Wave6.Economy.*` & `EnterpriseCounty.Wave6.Campaigns.*` |

> **Symbol Isolation:** Does **not** collide with `UCountyBankSubsystem` (`TP_VehicleAdv/Economy/`) or `UCountyCampaignCatalog` (`TP_ThirdPerson/Quests/`). All new types use unique prefixes: `CountyBankOS`, `CountyMarketOS`, `CountyStock`, `CountyInsurance`, `CountyFreight`, `CountyBOL`, `CountyExtQuest`, `CountyFaction`, `CountyRadiant`.

---

## 1. Banking, Credit, Loans, Insurance & OS Apps

### Account Types (`ECountyBankOSAccountType`)
- `Checking`, `Savings` (APY daily compounding, default 4.25%), `BusinessOperating`, `PayrollEscrow`, `TaxReserve`, `BrokerageCash`, `OrderEscrow`, `CountyTreasury`.
- Double-entry `FCountyBankOSLedgerLine` entries assert `Sum(Debits) == Sum(Credits)` across every transfer (`VerifyAllLedgerEntriesBalanced()`).
- Idempotency keys (`TransferFunds`) guarantee duplicate retries return the cached receipt with `bWasDuplicateIdempotentHit = true`.

### Credit Score (`300..850`)
Weighted 5-factor model: Payment History (35%), Utilization (30%), Account Age (15%), Hard Inquiries (10%), Credit Mix & Public Records/Bankruptcies (10%, 7-year linear decay).

### Loans & Insurance
- Loans: `Personal`, `Auto`, `BusinessSBA`, `CommercialMortgage` with fixed-rate amortization schedule reconciled to exact `$0.00` final principal balance, autopay, 5-day grace period, `$35` late fee, `30/60/90` DPD buckets, and `DefaultedCollections` escalation.
- Insurance: `Auto`, `Property`, `Health`, `BusinessLiability`, `Cargo` with deductible-adjusted premiums, claim filing/adjudication, net-of-deductible payouts capped at coverage limit, and `+12%` risk surcharge per paid claim.

### B2B Wholesale Marketplace & OS Apps
- **44 SKUs** across 10 categories (`Automotive`, `Produce`, `KitchenDining`, `HardwareTools`, `Electronics`, `Medical`, `FuelEnergy`, `Hospitality`, `Packaging`, `OfficeCivic`).
- **ECON-02** daily EMA pricing curve bounded `±5%`/day with `+5%` cost floor; bulk discounts (`10+: 4%`, `25+: 7.5%`, `50+: 12%`, `100+: 18%`).
- **ECON-08** atomic escrow settlement (verified in `EnterpriseCounty.Wave6.Economy.MarketplaceEscrowAndPricing`).
- **Reviews:** Verified-order weight (`1.0` vs `0.35`), recency exponential decay, anti-spam duplicate/burst filtering.
- **OS Apps:** Contacts directory, threaded SMS/Email with unread badges & automatic bank alerts, calendar reminders with recurrence, and quarterly progressive tax estimator integrating operating income + short/long-term capital gains.

---

## 2. County Stock & Commodity Exchange (`EC16` Index)

| Ticker | Company | Sector | Seed Price | Annual Drift | Vol | Div Yield |
|---|---|---|---:|---:|---:|---:|
| `ECMC` | Enterprise County Motors Corp. | Automotive | $48.50 | 8% | 28% | 2.20% |
| `GVFM` | Greenvalley Farm Cooperative | Agriculture | $26.40 | 6% | 21% | 3.40% |
| `SPML` | Sunset Pines Motel Holdings | Hospitality | $19.25 | 5% | 26% | 1.80% |
| `EDNK` | Enterprise Diner & Kitchen Inc. | Dining | $31.80 | 7% | 24% | 1.50% |
| `CRPT` | Crestline Petroleum & Fuel | Energy | $64.20 | 4% | 31% | 4.10% |
| `CBLD` | CountyBuild Construction Group | Construction | $53.75 | 9% | 29% | 1.20% |
| `LKFV` | Lakefront Vista Realty Trust | Real Estate | $72.50 | 5% | 16% | 5.20% |
| `ECBN` | Enterprise County Community Bank | Financials | $41.90 | 6% | 18% | 3.80% |
| `WTRL` | Waterfront Light & Power Utility | Utilities | $58.10 | 3% | 12% | 4.60% |
| `GDRV` | Grand Drive Freight & Logistics | Logistics | $37.60 | 7% | 25% | 2.00% |
| `PXPA` | Pixel Pier Arcade Entertainment | Entertainment | $14.80 | 10% | 38% | 0.00% |
| `CLNC` | Cedar Clinic Healthcare Services | Healthcare | $81.40 | 6% | 15% | 2.40% |
| `PKSW` | County Packaging Works Corp. | Manufacturing | $29.45 | 5% | 22% | 2.60% |
| `MPMK` | Maple Street Market Retail | Retail | $33.90 | 6% | 20% | 2.90% |
| `SYNL` | Synthesis Materials Studio | Materials | $46.10 | 11% | 36% | 0.60% |
| `CNWT` | County Wheat & Timber Futures | Commodities | $22.75 | 2% | 27% | 0.00% |

Deterministic Box-Muller GBM daily step with `±15%` single-day circuit breaker, Market/Limit orders with reserved buy holds, dividend distribution, and short-term (<365d) vs long-term (≥365d) capital gains tracking.

---

## 3. County Freight Network (10 Depots)

| Depot ID | Zone | Elevation | Bays | Cold | Hazmat | Oversize |
|---|---|---:|---:|:---:|:---:|:---:|
| `RegionalAirportCargo` | AIR-01 | 182 m | 8 | Yes | Yes | Yes |
| `CivicWarehouse` | IND-02 | 118 m | 10 | Yes | Yes | Yes |
| `GreenvalleyFarm` | AG-01 | 146 m | 4 | Yes | No | No |
| `FuelRack` | ENR-01 | 104 m | 6 | No | Yes | Yes |
| `DealershipLot` | COM-01 | 108 m | 3 | No | No | Yes |
| `DinerKitchen` | COM-02 | 109 m | 2 | Yes | No | No |
| `SunsetMotel` | HSP-01 | 111 m | 2 | No | No | No |
| `RetailPlaza` | RET-01 | 115 m | 5 | Yes | No | No |
| `FactoryFloor` | IND-01 | 129 m | 8 | No | Yes | Yes |
| `LakefrontMarina` | MAR-01 | 88 m | 4 | Yes | No | Yes |

Supports asymmetric 10×10 road distance/time/grade% edges, dock bay reservations, palletized BOL manifests with seal-number tamper detection, reefer temp excursion claims, DOT-style driver HOS clocks (11h drive / 14h window / 8h break / 10h sleeper / 70h 8-day cycle), weigh-station inspections, quarter-hour detention fees, on-time SLA bonus/penalty, and idempotent settlement receipts.

---

## 4. Extended 28-Campaign Runtime (84 Chapters)

Covers **all 13 business campaigns** + **all 14 planned campaigns** from `Docs/storyline/dialogue/campaigns/` plus the **Cafe** (`Roast & Ledger`) arc:

- **Business (14):** `Arcade`, `BotanicalCoop`, `Cafe`, `Contractor`, `DoctorsOffice`, `Factory`, `Farm`, `GasStation`, `Landlord`, `Laundromat`, `RealEstate`, `Restaurant`, `Retail`, `SynthesisLab`.
- **Civic / Agency (10):** `Bank`, `Court`, `FBI`, `Freight`, `IRS`, `Mayor`, `Police`, `Repair`, `Utility`, `Wholesaler`.
- **Scenarios (4):** `CrisisResponse`, `RestrictedCrop`, `RestrictedLab`, `ThiefScenario`.
- **Factions (8, `[-1000, +1000]`):** `Citizens`, `Merchants`, `Police`, `Courts`, `TownHall`, `Regulators`, `Underworld`, `Press`.
- **Radiant Contracts (8 types):** `Delivery`, `Repair`, `Towing`, `Appraisal`, `MysteryShopper`, `Catering`, `Harvest`, `Courier`.

---

## 5. Integration Notes

- **Phone UI (`CountyPhoneWidget`):** Bind Banking/Stock/Marketplace/Messages/Calendar/Tax tabs to `UGameInstance::GetSubsystem<UCountyBankingAndMarketplaceOSSubsystem>()`.
- **Durable Persistence (`CountyDurableStore`):** Future wave can serialize ledger receipts, active loans, positions, freight manifests, `StoryFlags`, and faction scores into SQLite tables alongside `player_dynasty`.
- **Quest Bridge (`CountyQuestSubsystem`):** Route business/agency milestone events to `CompleteChapterWithChoice(ChapterId, Choice, IdempotencyKey)` and mirror `TotalEarnedCashCents` into `UCountyConstructionSubsystem::CreditPlayerRevenue`.
- **No new `TP_ThirdPerson.Build.cs` module dependencies required.**
