# Mile Marker Fuel & Auto Service — Six-Chapter Campaign Dialogue & Plot

Complete branching storyline for **BUS-04: Roadside Fuel Station & Auto Service Garage** (`ACountyGasStationBuilding` + `ACountyAutoGarageBuilding`). Covers fuel forecourt operations, underground tank reconciliation, tanker deliveries, convenience counter, car wash tunnel, modular lift bays, OBD diagnostics, warranty ticketing, and county expansion.

- **Campaign ID:** `gas_garage`
- **Location:** Mile Marker Station & Service Garage (Highway Detour Junction)
- **Primary Voice Range:** `VO_Gas01_LightsOn` .. `VO_Gas06_GrandBay`
- **TTS Target:** Qwen3-TTS 1.7B, 24 kHz mono WAV, normalized `-16 LUFS`

---

## Character Voice Profiles (Qwen3-TTS Ready)

| Profile Key | Character | Role | Voice Description / Delivery Notes |
|---|---|---|---|
| `earl` | Earl Henderson | Lead Forecourt Attendant | Warm, gravelly mid-Atlantic baritone, early 60s. Unhurried roadside calm, practical humor, protective of regulars and honest gallons. |
| `nina` | Nina Kowalski | Master Mechanic | Crisp, focused alto, late 30s. Confident shop-floor cadence, zero tolerance for shortcut repairs, proud when a tricky OBD code clicks. |
| `sal` | Sal Morales | Bulk Tanker Driver | Deep, rhythmic road-worn tenor, late 40s. Friendly highway dispatcher energy, speaks in route miles, seals, and ETA windows. |
| `mayor_evelyn` | Mayor Evelyn Brooks | Town Mayor | Measured, civic-minded mezzo-soprano, early 50s. Warm authority, pragmatic about budgets, emergency reserves, and county reputation. |

---

## Chapter 1 — Lights On at Mile Marker (`VO_Gas01_LightsOn`)

- **Quest ID:** `gas_garage_01_lights_on`
- **Checkpoint Hook:** `CP_GasGarage_Ch01_OpeningLedger`
- **Stage Directions:** *Pre-dawn mist hangs over the empty canopy apron. Fluorescent tubes flicker awake one island at a time. Earl leans on the aluminum dipstick tube beside the steel tank covers while the roadside price board glows dim green.*

### [VO_Gas01_LightsOn] earl | Steady, welcoming pre-dawn resolve with a wry chuckle
**Earl:** Canopy lights are hummin', coffee pot just clicked off, and nobody's pumped a drop yet. Before we flip that highway sign to open, let's stick all four underground tanks and make sure our book matches the brass. A station that guesses its gallons loses the road by noon.

### [VO_Gas01_StickCheck] earl | Grounded, hands-on foreman energy
**Earl:** Regular eighty-seven reads clean, diesel's sitting high for the grain trucks, and the vapor seals look dry. You take the morning register or walk the islands with me—either way, lock that essential reserve line before the ambulances start rolling.

### Player Choice — Chapter 1

- **Choice A — Reserve 600 L per tank for emergency & county routes**
  - **Consequence:** `SetEssentialReservePolicy(true, 600.0f)`, `+0.06` Station Rating, `+10` Mayor Evelyn trust. Public customers stop at the reserve floor; ambulances and county plows always have fuel.
  - ### [VO_Gas01_ChoiceA_Reply] mayor_evelyn | Grateful, calm civic approval
    **Mayor Evelyn:** That reserve line just bought our county clinic an extra week of peace of mind. I'll remember who kept the pumps honest when the bridge detour gets messy.

- **Choice B — Open 100% of tank stock to public commuters**
  - **Consequence:** `SetEssentialReservePolicy(false, 0.0f)`, `+18%` first-day fuel cashflow, `-0.04` Station Rating, higher dry-tank risk before the first tanker window.
  - ### [VO_Gas01_ChoiceB_Reply] earl | Mild warning with reluctant nod
    **Earl:** Moves cash fast, boss, I won't argue that. Just don't make me tell a stalled paramedic we sold their last twenty liters to a weekend jet-ski trailer.

---

## Chapter 2 — First Drop on the Apron (`VO_Gas02_TankerDrop`)

- **Quest ID:** `gas_garage_02_tanker_drop`
- **Checkpoint Hook:** `CP_GasGarage_Ch02_FirstTanker`
- **Stage Directions:** *Air brakes hiss sharply as Sal's chrome split-compartment tanker rolls past the price pylon. Amber beacons wash over the concrete fill boxes. A light drizzle begins ticking against the canopy fascia.*

### [VO_Gas02_TankerDrop] sal | Brisk, upbeat highway veteran stepping down from the cab
**Sal:** Mornin', Mile Marker! Compartment one's got your eighty-seven, compartment two's clean farm diesel, and the seals match the manifest to the digit. Before I crack a single valve, somebody needs to clear the vapor recovery check and verify tank headspace.

### [VO_Gas02_SpillWarning] earl | Alert, safety-first tone pointing at the storm drain
**Earl:** Drizzle makes the apron slick, Sal, so keep the drip pan centered and cones wide. One hurried hose uncoupling turns a forty-dollar delivery profit into a hazmat ticket and a closed island.

### Player Choice — Chapter 2

- **Choice A — Full vapor-recovery verification & slow gravity drop**
  - **Consequence:** `CompleteVaporRecoveryCheck(OrderId, true)`, zero spill penalty, `+0.05` Safety Compliance, `+15` Sal rapport (unlocks discounted split-load freight).
  - ### [VO_Gas02_ChoiceA_Reply] sal | Approving grin, tipping his cap
    **Sal:** That's how real stations run a drop. Dry concrete, clean manifold, zero vapor hiss. Next time you're short on Friday rush, put my line on speed dial.

- **Choice B — Authorize rush drop to clear the morning fuel queue**
  - **Consequence:** Saves `16` ETA minutes, triggers `SpillRisk` bump (`+8%` spill chance + potential `$180+` cleanup incident if tank unsealed), `+1` queue wave served early.
  - ### [VO_Gas02_ChoiceB_Reply] earl | Sharp, stressed sigh grabbing the absorbent bucket
    **Earl:** We beat the queue, sure—now keep that spill kit ready beside pillar two so I'm not scraping diesel sheen out of the gutter before lunch.

---

## Chapter 3 — Codes Under the Hood (`VO_Gas03_ObdScan`)

- **Quest ID:** `gas_garage_03_obd_scan`
- **Checkpoint Hook:** `CP_GasGarage_Ch03_FirstRepairOrder`
- **Stage Directions:** *Roll-up door one rattles overhead as a dusty Heartland Ranger rolls onto the blue two-post lift. Inside the service bay, Nina plugs a rugged scanner cable beneath the steering column while amber trouble lights blink across the dash.*

### [VO_Gas03_ObdScan] nina | Crisp, intently focused diagnostic cadence
**Nina:** Customer rolled in swearing she only needed squeaky brake pads. Never trust the first symptom. Hook the OBD reader, check live voltage ripple, and inspect the rotor lip before we write a single line on that estimate sheet.

### [VO_Gas03_HiddenFault] nina | Satisfied "aha" moment tapping the scanner screen
**Nina:** There it is—warped rotors chewing through fresh ceramic in six months flat. Catching it right now keeps Clara safe on Route Nine and keeps a comeback off our lift board. Now pitch it straight and fair so she feels heard, not hustled.

### Player Choice — Chapter 3

- **Choice A — Show the OBD trace & rotor runout honestly (transparent estimate)**
  - **Consequence:** `RunObdDiagnosticScan` + `PresentEstimateForApproval` with `+0.25` Charm/Trust bonus, `+1` Hidden Fault Caught, `+0.05` Shop Rating, opens Heartland Auto Mall warranty ticket eligibility.
  - ### [VO_Gas03_ChoiceA_Reply] nina | Warm respect wiping hands on a shop rag
    **Nina:** Clean truth sells twice—once today, and again when she sends her whole bowling league down here next month.

- **Choice B — Patch only the requested brake pads to undercut price**
  - **Consequence:** Lower immediate invoice, leaves `bHiddenFaultPresent` unresolved, triggers elevated road-test comeback penalty (`-0.04` Shop Rating if failed), skips rotor margin.
  - ### [VO_Gas03_ChoiceB_Reply] nina | Cool, reluctant disapproval setting the wrench down
    **Nina:** Your name's on the bay door, boss. Note "customer declined rotor service" in bold ink so it doesn't bite us when that pedal starts shaking at sixty.

---

## Chapter 4 — Rush Hour & the Drive-Off (`VO_Gas04_ForecourtRush`)

- **Quest ID:** `gas_garage_04_forecourt_rush`
- **Checkpoint Hook:** `CP_GasGarage_Ch04_PeakShift`
- **Stage Directions:** *Dusk settles thick and golden over the highway detour. Every fuel island is humming, the convenience counter bell chimes non-stop, and a sleek dark coupe peels off Pump 2 with a chirp of rubber while the preauth banner flashes crimson.*

### [VO_Gas04_ForecourtRush] earl | Fast, breathless urgency beside the intercom mic
**Earl:** We got a runner on pump two—dark coupe, left the nozzle swinging! Meanwhile the ice chest is half empty, two EV commuters are hunting the fast-charge cable, and the car wash soap tank is blinking yellow. Call the play!

### [VO_Gas04_SafetyCall] earl | Steady, firm grounding under pressure
**Earl:** Nobody chases a speeding bumper across asphalt—not for thirty dollars of unleaded. Log the tag on the camera frame, file the county report, and keep the folks waiting behind him safe and moving.

### Player Choice — Chapter 4

- **Choice A — Lock Pump 2, file police report, and honor safety protocol**
  - **Consequence:** `FileDriveOffPoliceReport(2, "Earl")`, clears drive-off alert cleanly, preserves `+0.04` Staff Morale & Safety Compliance, small delay on queue patience.
  - ### [VO_Gas04_ChoiceA_Reply] mayor_evelyn | Reassuring, decisive dispatch voice on the radio
    **Mayor Evelyn:** Deputy's already got the plate from your canopy feed. Good call keeping your crew behind the curb—steel's replaceable, people aren't.

- **Choice B — Keep pumps wide open & rush convenience checkout + EV load**
  - **Consequence:** `+2` immediate queued customers served, spikes store impulse revenue, leaves `DriveOffAlert` open temporarily until shift close (`-0.06` Station Rating until cleared).
  - ### [VO_Gas04_ChoiceB_Reply] earl | Tired headshake flipping the coffee warmer switch
    **Earl:** Drawer looks fat tonight, boss, just don't forget to hang that police report before the midnight auditor swings by.

---

## Chapter 5 — Tow-In & the Warranty Bridge (`VO_Gas05_TowWarranty`)

- **Quest ID:** `gas_garage_05_tow_warranty`
- **Checkpoint Hook:** `CP_GasGarage_Ch05_WarrantyBridge`
- **Stage Directions:** *Headlights sweep across the wet garage apron as a flatbed winch lowers a steaming county delivery van into Lift Bay 2. Nina unfolds a yellowed dealership warranty folder while Marcus prints a backorder ETA slip.*

### [VO_Gas05_TowWarranty] nina | Intense, empathetic focus beside the popped hood
**Nina:** Backorder says twelve hours on an OEM timing-belt tensioner, and the driver's hauling cold pharmacy crates tomorrow at sunrise. Best part? The VIN is still inside Heartland Auto Mall's powertrain ticket window—if we file cleanly, the dealership picks up the tab.

### [VO_Gas05_SalParts] sal | Friendly CB-radio crackle from the south loop
**Sal:** Breaker, Mile Marker—I'm swinging past Heartland Auto Supply in forty minutes anyway. Give me the part number and I'll drop that tensioner right beside your oil rack before I head home.

### Player Choice — Chapter 5

- **Choice A — File Heartland Auto Mall warranty ticket & expedite OEM part**
  - **Consequence:** `FileDealershipWarrantyClaim` + `ResolveWarrantyClaim(Approved 100%)`, customer invoice automatically credits warranty payout (zero double-billing!), `+0.08` Reputation with both Mayor Evelyn and Heartland fleet.
  - ### [VO_Gas05_ChoiceA_Reply] nina | Genuine grin slapping the bay clip shut
    **Nina:** Paid in full by the warranty office, zero sting to the driver, and that van rolls out humming at five sharp. That's how you run a real service bridge.

- **Choice B — Install aftermarket kit immediately to clear the bay fast**
  - **Consequence:** Cuts parts cost by `22%` and eliminates backorder wait, voids OEM warranty reimbursement on that ticket, raises comeback probability if uncalibrated.
  - ### [VO_Gas05_ChoiceB_Reply] nina | Practical shrug setting torque wrench to spec
    **Nina:** Gets the van off the rack tonight, I'll give you that. Just log every torque angle in the book so we stand behind our wrench if it ever comes back.

---

## Chapter 6 — Grand Bay & the New Highway (`VO_Gas06_GrandBay`)

- **Quest ID:** `gas_garage_06_grand_bay`
- **Checkpoint Hook:** `CP_GasGarage_Ch06_GrandExpansion`
- **Stage Directions:** *Bright morning sun flashes off freshly painted canopy fascia, four glowing teal EV fast-charge pedestals, a glassed-in car wash tunnel humming through a Ceramic cycle, and six spotless hydraulic lifts flanked by a downdraft paint booth. Mayor Evelyn steps up beside a small county ribbon.*

### [VO_Gas06_GrandBay] mayor_evelyn | Warm, proud civic celebration addressed to the town
**Mayor Evelyn:** A year ago people said a detour would starve this corner. Instead you turned Mile Marker into the cleanest fuel stop, the sharpest diagnostic bay, and the most dependable roadside crew in Enterprise County.

### [VO_Gas06_CrewToast] earl | Quiet pride, leaning beside Nina under the canopy
**Earl:** Look at that board, boss—tanks reconciled, lifts booked solid, zero open spills, and even the coffee's fresh. Not bad for a morning that started with two pumps and a stubborn dipstick.

### Player Choice — Chapter 6 (End-of-Campaign Specialization)

- **Choice A — Clean Energy Corridor (Max EV Fast-Charge + Ceramic Water-Recycle Wash)**
  - **Consequence:** Unlocks preferred county EV fleet utility discount (`-2 cents/kWh` wholesale power), `+0.06` Station Rating, permanent green-corridor plaque on the forecourt pylon.
  - ### [VO_Gas06_ChoiceA_Reply] mayor_evelyn | Enthusiastic forward-looking warmth
    **Mayor Evelyn:** The whole county bus loop just signed your EV stalls as their mid-route anchor. Welcome to the next twenty years of Mile Marker!

- **Choice B — Heavy Fleet & Precision Bay Hub (HD Lifts + Paint Booth + 24/7 Tow Contract)**
  - **Consequence:** Guarantees steady `FleetContract` tow-in intake queue every day, `+10%` labor throughput from veteran roster morale, permanent master-service shield over Bay 1.
  - ### [VO_Gas06_ChoiceB_Reply] nina | Proud laugh hoisting the ceremonial ratchet
    **Nina:** Bring on the dump trucks, the farm rigs, and the classic restorations. Every lift's humming and there isn't a trouble code in the valley that scares this shop.

---

## Qwen3-TTS Rendering Checklist

1. Voice line IDs match exact Markdown anchors (`[VO_Gas01_LightsOn]`, etc.) so `Scripts/record_quest_voice.py` can ingest cleanly without renaming.
2. Add character profiles (`earl`, `nina`, `sal`, `mayor_evelyn`) to `Scripts/data/quest_voice_profiles.json` when audio batch rendering is queued.
3. Render mono 24 kHz WAVs to `Assets/Source/GameAudio/Voice/GasGarage/<LineID>.wav` with `-16 LUFS` loudness normalization.
4. Keep dialogue text verbatim between TTS script and UI subtitle localization table.
