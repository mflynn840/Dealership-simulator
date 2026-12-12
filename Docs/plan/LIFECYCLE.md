---
noteId: "47b56e90f5e311f1a30b47a8b5ed7f95"
tags: []

---

# Enterprise County | Character lifecycle, medicine, death and inheritance
Version 0.4 | New companion specification | Owner: Lifecycle domain lead

Depends on `CORE_ARCHITECTURE.md`, `PLAYER_LIFE_DESIGN.md`, `ECONOMY_DESIGN.md`, `NPC_SIMULATION.md`, `BUSINESS_CATALOG.md`, `WORLD_DESIGN.md`, `MULTIPLAYER_ARCHITECTURE.md`, `PERSISTENCE_DESIGN.md`, `UI_UX_DESIGN.md`, `TESTING_SPECIFICATION.md`, and `LAW_AND_CRIME.md` v0.4.


> **Cross-cutting camera requirement:** The playable character must support switching at runtime between first-person and third-person views while on foot. This applies across all gameplay domains; vehicle camera modes are separate. See `PLAYER_LIFE_DESIGN.md` LIFE-02 for behavior and `TESTING_SPECIFICATION.md` LIFE-02 for acceptance checks.

> **Production architecture guardrail:** Assign behavior to the correct Unreal Gameplay Framework class and small, reusable Actor Components. Decouple with interfaces, delegates, and scoped subsystems; separate data from logic; organize assets by feature; keep Character and Level Blueprints small. Follow [CORE_ARCHITECTURE.md](CORE_ARCHITECTURE.md) and [TESTING_SPECIFICATION.md](TESTING_SPECIFICATION.md).

## LC-00 | Design intent and precedence

A character is mortal; the account, county, family and company can persist. The intended experience is that severe injury is an emergency, death is a meaningful social and economic event, and a player can plan to continue an enterprise across generations. The player must never simply respawn as the deceased character after certified death. The ordinary loop is alive -> downed -> emergency transport -> hospital -> recovery or permanent death -> morgue -> funeral -> estate settlement -> successor. All medical outcomes are fictional game mechanics, not clinical models or instructions. Real-world trust, probate and tax law are not being modeled accurately; the rules here are an invented county legal system.

This is an additive specification, not a modification of existing files. For the PersistentJustice flagship profile, LC explicitly supersedes the 30-second automatic respawn and nonpermanent death rules in LIFE-04, the victim retention rule in LAW-11, and any older conflicting recovery tests. Open-world consequence-based PvP in LAW-11 remains in force. No individual combat consent is required in that profile; server moderation and protection of disconnected players remain separate. Other profiles may explicitly opt into nonlethal play but must not silently mix incompatible death rules. The new identity and succession rules do not change the existing sentence-clock rules in LAW v0.4. Integration work and cross-document conflicts are listed in LC-18.

### Nonnegotiable requirements

- An injured player remains a physical, observable participant in the world until an authorized transport or custody transition occurs. There is no automatic home respawn.
- Hospital treatment can save the original character; death certification cannot be undone by reconnecting, changing appearance, paying money or transferring to another hospital.
- A deceased character receives a morgue record and a funeral. A new character is not playable until the required lifecycle gates have completed.
- A valid family succession trust permits a new adult family member to inherit access to the family estate and business interests. Debts, liens, taxes, valid court orders and other beneficiaries' rights remain enforceable.
- NPCs can fill every medical, funeral, trustee and court staffing role. No absent human player may block another player's recovery, funeral or succession forever.
- Player loss does not manufacture new currency, duplicate items, delete valid contracts or clear justice obligations.
- Death of a character is not deletion of the player's account. Historical identity and family relationships remain available subject to server privacy policy.

## LC-01 | Identity and domain ownership

Distinguish the account from the character. One account can have one active playable character per world. A dead character is permanently archived. A successor receives a new UUID, appearance and name, even if the family surname is retained. Rebirth is an adult successor abstraction, not infant gameplay or a literal biological simulation. No automatic aging death in baseline; optional future aging requires separate design. NPC family members are fictional persistent identities. Family membership is not a grant of authority over a relative's property.

```cpp
// Illustrative logical records, not compiled UE headers.
struct CharacterLifecycle {
    EntityId characterId, accountId;
    optional<EntityId> familyId;
    LifeState lifeState;
    uint64_t revision;
    optional<EntityId> emergencyId, deathId;
    int64_t createdSimTime;
};
struct Family {
    EntityId familyId;
    string displayName;
    optional<EntityId> successionTrustId;
    uint64_t revision;
};
struct AccountWorldContinuity {
    EntityId accountId, worldId;
    optional<EntityId> activeCharacterId, pendingSuccessionId;
    bool onboardingGrantConsumed;
    uint64_t generation, revision;
};
```

CountySim owns lifecycle transitions, eligibility, timers, estate titles and service scheduling. Economy owns journal postings and monetary conservation. Production owns inventory movement. Law owns cases, custody and adjudication. CountyGame renders bodies, animation, ambulance vehicles, hospital beds, funeral attendees and interaction surfaces. CountyPersistence commits canonical changes. Never implement a competing health, estate or ownership database in a Blueprint. Existing EntityId, integer money/quantity, revisions and transaction envelope conventions apply.

## LC-02 | State machines and transition guards

Keep life state, custody, possession and presentation orthogonal. A person may be critically injured and incarcerated simultaneously. A hospital bed is not a change of legal custody. Observing a funeral is not an active character pawn.

| Life state | Entered by | Allowed next states | Restrictions |
|---|---|---|---|
| Alive | First creation, eligible successor, recovery | Injured, Downed | Normal gameplay subject to law |
| Injured | Authoritative nonfatal damage | Alive, Downed | Bounded movement/work modifiers |
| Downed | Health reaches zero | Stabilized, Transport, DeathCertified | Grounded pose; no walking, combat, inventory trade or remote business commands |
| Stabilized | Completed authorized abstract care task | Transport, Downed | Remains dependent on care; no free health reset |
| Transport | EMS custody transfer | Hospital, Downed, DeathCertified | Passenger/body secured to logical transport; no voluntary vehicle exit |
| Hospital | Valid bed admission | Recovering, DeathCertified | Treatment and observation only |
| Recovering | Successful hospital outcome | Alive, Downed | Temporary capability restrictions; discharge only by validated outcome |
| DeathCertified | Terminal medical outcome or adjudicated nonrecoverable game event | Archived | No playable character, no health reversal |
| Archived | Funeral completed and final death record sealed | None | Historical read-only identity |

Separate death workflow `DeathCertified -> MorgueTransfer -> MorgueAdmitted -> FuneralScheduled -> FuneralInProgress -> FuneralCompleted -> EstateReady -> SuccessionAvailable -> Closed`. Use independent estate state (`Frozen`, `Review`, `Settled`, `Disputed`) so claims can be resolved without blocking the funeral. If a disputed estate cannot settle within the service bound, mark contested assets held and allow limited successor creation without access to them. The death record remains terminal regardless of this workflow.

Transitions require matching prior state/revision, unique event or command ID, authorized actor and valid target. Illegal transitions return `INVALID_LIFE_STATE`. There is no general-purpose set-state API. Internal commands use service-scoped credentials. A second fatal hit cannot create a second death record. At most one open emergency per character and one death per character.

## LC-03 | Injury, downed gameplay and emergency dispatch

Reuse LIFE health [0,100] and abstract damage events. Fatal-capable game damage reaching zero enters Downed instead of immediate deletion or respawn. No real anatomical damage model. Store health and abstract severity [0,10000], emergency timer, last safe location and causal damage event references. Derive severity from game content coefficients and validated events, never from real clinical information. No automatic accusation of a named player: source attribution may be unknown.

Player experience: play a controlled fall/ragdoll transition, replicate the grounded pose, provide a limited ground-level camera, show injury status and a call-for-help button. Accessibility options include static camera, reduced sound and no graphic imagery. The avatar cannot stand, shoot, build, spend funds or teleport while downed. It can request help once per dispatch cooldown, use permitted communication and choose a camera accessibility mode. Other players can call emergency services or perform an abstract rescue interaction if authorized. No real medical procedures or instructions are presented.

Emergency automatically enters the dispatch queue after 15 real seconds without a call. Dispatch selection sorts available staffed vehicles by estimated game travel time, service coverage and stable ID, using the same NPC/player job lease as PROD. NPC fallback is assigned if no eligible player accepts within 30 seconds. Each incident gets one primary dispatch lease; backup may be tasked but cannot duplicate transport or treatment. Record call, assignment, arrival, pickup, handoff and resolution. Medical locations are disclosed only to responders and permitted participants; the deceased player's screen does not expose unrelated private information.

Use a configurable recovery window rather than a fixed outcome at zero health. Default 180 real seconds of untreated critical exposure, with bounded stabilization and in-transit allowances. Checkpoints accrue from an authoritative clock, not client frame count. Further game damage may affect severity subject to law and moderation rules. To avoid making care arbitrarily unavailable, the fallback scheduler guarantees a game service resolution even if geometry, traffic, staffing or an unloaded region prevents a rendered ambulance from arriving. The logical service must still consume a funded service slot and abstract supplies. Record whether transport was physical or fallback; reconstruct visible handoff where feasible. A fallback is not a teleport a player can trigger voluntarily.

## LC-04 | Ambulance and emergency medical service

Add a medical-response business/public-service type as a companion to the existing clinic. Can be private contracted provider, municipal EMS or NPC reserve service. Public-service availability is guaranteed through the essential-services controller subject to funded budgets.

| Facility/equipment | Functional purpose |
|---|---|
| EMS dispatch terminal | Queue, priority, assigned crew and destinations |
| Ambulance garage | Vehicle spawning, maintenance and refuel |
| Ambulance vehicle | Driver, crew and patient slots; ordinary vehicle systems |
| Stretcher/game transport prop | Authorized patient-custody handoff |
| Abstract care kit | Finite game supplies consumed by fictional care jobs |
| Hospital intake desk | Admit patient and reserve bed |

Player jobs: dispatch operator, ambulance driver, paramedic. NPCs use the same command paths and tasks. Loop: accept dispatch -> travel -> complete generic timed assessment interaction -> reserve transport slot -> transport -> hospital handoff -> close job. Medical authority is role-limited and may be revoked. No clinical expertise is assumed. A responder cannot choose death, change ownership or rewrite evidence. If a player leaves mid-task, reconcile lease and assign NPC with persisted progress. Transport ownership transfers only after durable commit; remove old pawn representation after commit and reconstruct in the ambulance. A crash or disconnect cannot duplicate body or patient. Vehicle destruction/failure requeues service with existing emergency ID and remaining exposure budget.

Service economics: base EMS charge EC 120; hospital emergency episode EC 250; prices configurable, public hardship fund covers eligible shortfall. No payment authorization may delay emergency stabilization or death workflow. Funded reserve is a finite budget, not unlimited currency. A service debt can be issued under county law if uncovered; no treatment denial solely for a negative wallet. NPC demand driven by simulated game incidents, not manufactured casualties to generate revenue. Providers earn service fees for completed care episodes, not deaths or patient harm. A treatment episode cannot be billed twice.

## LC-05 | Hospital simulation and medical outcome

Create hospital as an extension of BUS-19 with inpatient treatment, emergency intake and discharge. Starter hospital: reception, emergency bay, 4 treatment beds, 4 recovery beds, staff room, abstract supply storage and a designated ambulance handoff. Mature facilities add capacity and diagnostics represented by game-state categories only. Staff roles: receptionist, clinician, nurse, porter, cleaner, administrator; all player/NPC capable. Required devices are game props with utility and abstract resource requirements, not real medical equipment workflows.

| Operation | Default real duration | Logical cost/resource |
|---|---:|---|
| Dispatch/transport | Target <= 3 min | Vehicle fuel, crew time, EMS kit |
| Hospital admission | <= 30 sec after arrival | Bed reservation |
| Treatment encounter | 60-120 sec | 1 abstract treatment token, clinician work |
| Recovery before discharge | 2-5 min | Recovery bed, staff coverage |
| Residual recovery effect | 10 real min | Game capability modifiers taper to normal |

These targets are provisional. Critical timers measure eligible service time; queueing cannot hold the player forever. Max unresolved emergency episode target 8 real minutes from downed, with authorized NPC fallback. A death can still occur before hospital arrival when the game recovery window expires or game severity is terminal. In that case transport the remains to morgue rather than pretend to treat a living person. Hospital treatment runs a deterministic game outcome function, not a real prognosis.

```text
admit(patient, hospital):
  require matching active emergency, patient state and authorized handoff
  reserve eligible treatment bed and care task atomically
  move patient custody to hospital; record encounter

resolve_treatment(encounter):
  require valid bed, supply reservation, completed task, correct state
  load pinned medical balance version
  score = clamp(10000 - severityBps - exposurePenaltyBps + careBonusBps, 0, 10000)
  success = !terminalGameFlag && savedEncounterDraw < score
  consume reserved abstract supply once; record result and bill once
  if success: transition Recovering, set game health=50
  else: certify_death(patient, encounterId, causalEventIds)
```

Illustrative game defaults: care bonus 3000 bps, exposure penalty bounded 0..4000 bps, residual health restored toward 100 during recovery. A terminal game flag may be set only by validated content-defined events, never by a human medical worker's arbitrary selection. Saved encounter draw is sampled once using CountySim seeded RNG; retry/reconnect/reassign cannot reroll. Staff upgrades may alter capped care bonus; wealth cannot purchase invulnerability or guaranteed resurrection. If all ordinary beds occupied, reserve emergency capacity or use virtual NPC regional service at actual budget cost; do not silently skip the medical outcome. No instant discharge back to a hostile ongoing encounter: discharge at the hospital's designated exit when recovered; custody-aware destination is required for prisoners.

## LC-06 | Death certification, physical remains and morgue

Death certification is a single atomic command triggered by a valid terminal game outcome. Emit `CharacterDeathCertified`, which includes deceased ID, emergency/outcome reference, time, county, location reference and causal event IDs. It is not a verdict. Law may use the event to open or update a case, determine responsibility and award restitution, independently of estate handling. No death reward or automatic cash transfer to a killer.

On death: revoke ordinary action leases and active control; mark character terminal; preserve physical remains representation with a unique remains ID and custody container; freeze personal assets into estate administration; preserve evidence and liens; suspend personal roles/credentials; keep company assets owned by the company; set account pending succession. Create one death, estate and funeral workflow per deceased character. Close or reassign in-flight job leases through their domain contracts, preserving already committed transactions. All changes and event receipt commit together. Schedule downstream work via durable outbox/scheduled events. A death never invalidates completed purchases or ownership history.

Morgue is a playable service site. Required equipment: intake terminal, abstract storage compartments, transport props, belongings storage, memorial preparation station. Staff: attendant, records clerk, transport worker. A medical or morgue worker accepts the remains transfer; the morgue records arrival and authorized funeral release. No graphic procedures or depiction necessary. Remains are not lootable inventory or a market commodity. Personal property at the moment of death is inventoried under title and custody rules: items already transferred or lost lawfully before death stay transferred/lost; remaining carried items go into tagged estate custody or lawful evidence hold. Never duplicate from pre-death loadout. Evidence holds remain intact.

Default transfer to morgue <= 3 real minutes after certification; NPC fallback when unavailable. Public basic mortuary service EC 100, charged to estate or public hardship allocation. An outstanding bill cannot prevent funeral or succession. The account observes a limited camera sequence following the morgue handoff, not free spectator mode. Optional fade-to-black with textual status for accessibility. Disconnect does not stall this process.

## LC-07 | Funeral, memorial and player participation

Every death creates a funeral event with venue, time, deceased identity, eligible guests, organizer, budget, service tier and memorial location. Baseline venues: cemetery, chapel or civic memorial room. A funeral home can be run by players or NPCs; use the shared business, building, equipment, employee, supplier and appointment systems. Items: flowers, chairs, memorial plaques, ceremonial props, transport vehicle, guest book, service desk. No required religious content; player selects secular/default presentation or other supported respectful cosmetic options.

Schedule default ceremony 5 real minutes after morgue admission, duration 90 seconds, with NPC director and attendees if no humans are available. Notify permitted relatives/friends and allow invitations. If the account is online, present a restricted authored observer camera so the player can watch their own funeral. Player can choose a static view, low-motion presentation or text mode with captions. The deceased cannot talk through the world, interact, gather intelligence from outside the ceremony, direct combat or access live business tools. Guests may leave flowers, write moderated memorial notes and attend as normal living characters. Funeral venues have ordinary world rules; scripted ceremony presentation cannot be interrupted indefinitely by other players. Do not give special combat rewards for disrupting a memorial. Moderation remains separate from legal consequences.

If the player disconnects or the ceremony occurs while offline, persist a scene description and event log; on return show a 60-90 second replay or accessible text presentation before new character activation. Do not force the county to wait for attendance. If graphical assets fail to load, use the text presentation with equivalent acknowledgement. Store presentation completed flag on the account-specific succession record; no ability to skip by new session. A watched ceremony cannot be repeated to claim additional benefits. Archive the deceased character after funeral completion, while retaining historic memorial identity.

Costs: standard EC 200 funded from estate/public indigent allocation; optional premium venue/decorations EC 500+ only by authorized advance plan or organizer spending their own funds. Cosmetic funeral tier never changes inheritance eligibility or hospital outcome. Permanent cemetery markers are streamed/aggregated by region with logical records retained; limit visible props without deleting history. No infinite land consumption for graves: municipal memorial archive is a valid alternative.

## LC-08 | Families, wills and family succession trusts

Family is a durable entity, not a shared login or a duplicate player inventory. Establish a family through the courthouse registry. A player chooses a family name and may invite other consenting adult characters to join. The server may generate a nonplayable adult relative as a designated successor; do not simulate childhood as a waiting period. Membership grants no automatic bank or business authority. All members have distinct account and character IDs. Family membership history is preserved after departure or death.

A family succession trust is an in-game legal entity that holds registered assets and designates a successor. It must be established before death while the settlor has legal capacity; a dead character cannot create or retroactively fund a trust. The courthouse provides a template-based trust creation interface and a player/NPC clerk service. This is a fictional simplified legal system, not real estate-planning advice.

```text
Family {familyId, displayName, foundingCharacterId, members[], revision}
Trust {trustId, familyId, settlorId, trusteeId, accountId,
       status, beneficiaryRules, createdUtc, ruleVersion, revision}
TrustAsset {trustId, assetId, assetType, titleRevision, restrictions[]}
BeneficiaryRule {priority, eligibleFamilyMember, successorAccountId,
                 allocationBps, requiredAgeCategory, fallbackRule}
Estate {estateId, deceasedId, deathId, settlementStatus,
        assetClaims[], liabilities[], reservedFunds, revision}
Succession {successionId, accountId, deceasedId, familyId?,
            eligibleTrustId?, successorId?, presentationComplete,
            status, activationReceiptId?, revision}
```

Default setup: EC 300 filing fee; no minimum wealth requirement. The creation wizard identifies the designated family, appoints a player or NPC trustee, selects the same-account adult successor rule, previews registered assets and liabilities, and requests explicit confirmation. A trust may hold cash, transferable vehicles, land, buildings, company shares and other title-bearing items. Business inventory, corporate bank balances, company-owned machinery and contracts remain company property rather than being copied into the trust. The trust holds the equity or ownership interests. Licensed public positions, professional credentials, prison status and personal progression points are not inheritable property.

Funding a trust requires actual title transfer and balanced accounting. No account may register an asset it does not own or transfer an asset against a court hold. Existing co-owners retain their interests. The UI shows which assets are protected by the trust, which remain personal, which are restricted and which liabilities remain outstanding. Amendments require capacity, authorization, revision match and an audit record. A trust can be revoked or amended before death subject to lawful restrictions. At death, freeze the applicable terms and reject posthumous amendments by the deceased. Trustee access is scoped to administration; beneficiary access activates after verified succession. NPC trustees fill vacant roles and cannot appropriate trust property.

## LC-09 | Estate settlement and financial integrity

Certification creates an estate with the deceased character's personal property and outstanding obligations. Existing trust assets remain trust-owned. Preserve the source of title; a change of beneficial control is not creation of an asset. Companies continue paying employees, receiving goods and serving customers under existing authority.

Default fictional settlement order: preserve evidence and court holds; identify title and shared ownership; reserve secured obligations and valid priority claims; pay funded administration and service charges; resolve remaining claims under the pinned county law; distribute eligible residual assets. Disputed claims place only affected property on hold. No blanket freeze of company trading accounts solely because a shareholder died. A trustee cannot waive a lien or transfer property to defeat a valid judgment. Every charge and distribution has a balanced journal transaction and durable receipt. Do not mint cash to satisfy a shortfall. Record unpaid obligations and use the existing insolvency system if necessary.

If the account has a valid trust naming its successor, the successor joins the same family and receives the specified beneficial access and voting/management rights, subject to the trust and court restrictions. A sole-owner company interest validly registered to the family trust remains intact. A shared company only transfers the deceased's eligible share. Personal assets outside the trust follow the county's published estate rules; the default sends the net residual estate to eligible independent beneficiaries or the public estate fund when none exists. No automatic return of unprotected personal wealth to the same account. An ordinary new character has access to starter jobs and housing, not the deceased's wallet. Advance estate preview must explain these consequences clearly. County law may offer ordinary inheritance to other family members; it must not silently bypass the requirement for a valid succession trust for same-account continuity.

### Example

A character owns 100% of a factory company, a house, a car and EC 40,000 in personal savings. They register the company shares, house and EC 30,000 with the family trust, leaving the car and EC 10,000 personally owned. After death, the factory's bank balance, machinery, contracts and employee records remain exactly where they were. After settlement the successor can control the trust's factory shares and house and use eligible trust funds. The unregistered car and savings are administered separately. If the trust has outstanding obligations, the funds available to the successor are net of applicable holds and claims. This is continuity of economic ownership, not a second copy of the deceased's wealth.

## LC-10 | Rebirth and successor creation

After the funeral presentation and succession eligibility check, show a new-character screen. The player chooses either the eligible family successor or an independent new character. Show the actual inherited interests, pending claims and restrictions before confirmation. A family successor gets a new character ID, name, face, clothing and adult body customization; may retain surname and access approved family residence. No old avatar resurrection. The account's world membership, moderation standing and account-level onboarding grant history persist. Old health, skill XP, badges and career qualifications reset unless an explicit account-level cosmetic entitlement applies. Requalification for police, judge, medical and other regulated occupations is required.

Spawn at a valid residence or civic arrival point; if there is an enforceable custody obligation, spawn in the appropriate intake/medical location. Do not spawn inside inaccessible privately owned geometry. Starter equipment is low-value, bounded and nonfarmable; first-account cash grant is available once per world, never again on death. If an independent successor has no assets, offer funded entry jobs and available starter housing under NPC simulation. No second playable character until the activation transaction succeeds. The successor cannot interact with the world while the deceased is being presented.

```text
activate_successor(commandId, accountId, successionId, choice, appearance):
  begin transaction; replay prior receipt if command already committed
  require authenticated account and pending succession record
  require death terminal, funeral completed, presentation acknowledged
  require no active playable character, valid appearance and unique new ID
  evaluate frozen trust terms and current enforceable claims
  create new identity; assign eligible family and beneficial rights
  bind continuing justice obligations; validate spawn and custody context
  mark prior identity archived and succession activated
  commit identity, ownership changes, journal, events and receipt atomically
```

## LC-11 | Continuity of business operation

At death, personal work leases end and company manager appointments remain active. If no manager exists, grant a limited temporary NPC administrator through a funded contract: pay existing wages, receive orders within approved budgets, preserve stock and fulfill existing contracts. No speculative expansion, borrowing, asset sale, gifts or changes to beneficial ownership without valid authorization. Default 24 real-hour administration review period, renewable while a dispute is pending with recorded cost. Essential service controller covers failures under ECON rules. Company bankruptcy remains possible for ordinary reasons. On successor activation, revoke temporary authority only after the successor or another valid manager accepts handover; use revisioned role assignments to avoid double control. Show operating reports on login.

## LC-12 | Crime, liability, custody and death abuse

For the flagship profile, replace LAW-11's ordinary victim respawn with this lifecycle. Death records inform investigations without automatically determining guilt. A victim's lawful successor may participate in estate restitution claims; it is not an entitlement to vengeance or access to private evidence. Retaliation remains subject to county law. Court-ordered restitution owed by an estate is processed through the settlement rules. Do not make a victim inherit the killer's obligations.

A player's death cannot serve as an escape from an enforceable sentence or a way to evade pending adjudication. Store continuity bindings between the account/world, original character and justice record. Convictions remain historically attributed to the original character; enforceable remaining custody obligations and pending legal proceedings are linked to the successor according to the flagship charter. No duplicate charges or assumption of guilt from death. An outstanding case remains subject to normal evidence, review, and appeal rules. Do not punish unrelated members of the same family. Medical transfer preserves legal custody. Real calendar credit continues only where legally in custody; escape pauses both clocks under LAW-10. Active credit during death presentation is zero. Time required for NPC service resolution must not artificially extend the calendar sentence. Once the successor is activated, existing remaining sentence clocks resume without resets or fresh sentencing. A valid release order must be honored regardless of the death workflow. This explicitly revises the older rule that all incarcerated deaths return to recovery: a survivable event recovers, a certified death invokes LC with continuity of lawful obligations.

No money, transferable XP or reusable equipment is awarded merely for killing, dying, arranging a funeral or rebirth. Detect anomalous repeated lifecycle events for review; no automatic verdict from anomaly detection. Ordinary moderation restrictions on harassment, cheating and exploitation remain separate from the open-world PvP rules.

## LC-13 | Commands, events and persistence

Use CORE command envelopes and idempotent single-writer commits. Each operation checks expected revision, actor authority, applicable state and scoped context. Minimum commands: `RequestEmergency`, `AcceptDispatch`, `TransferPatient`, `AdmitPatient`, `ResolveTreatment`, `CertifyDeath` (internal only), `AdmitRemains`, `ScheduleFuneral`, `CompleteFuneral`, `AcknowledgePresentation`, `CreateFamily`, `CreateTrust`, `FundTrust`, `AmendTrust`, `SettleEstate`, `ActivateSuccessor`. Each handler emits matching domain events only after successful validation; downstream event consumers deduplicate by event ID. Transfer and funding commands use the existing inventory/title/ledger interfaces rather than new independent balance fields.

Database migrations add lifecycle, emergencies, transport custody, treatment encounters, deaths, remains, funeral events, families, family memberships, trusts, trust assets, beneficiaries, estates, claims, succession records and justice continuity bindings. Foreign keys reference stable IDs. Unique constraints: one terminal death per character, one succession per death, one live playable identity per world/account, one valid ownership title per asset, one active treatment encounter per emergency. Durable scheduler jobs store due UTC, attempt ID, lease expiration and completion receipt. Save pinned game rule versions. Store durable death/estate identity separately from transient actor handles. No deleting deceased character rows required for succession.

## LC-14 | Unreal integration and replication

CountyGame exposes state projections through replicated lifecycle and interaction components. Use authoritative transitions to control possession, ragdoll presentation, stretcher/ambulance attachment, hospital bed animation and funeral spectator camera. Dedicated server never relies on rendered animation completion for canonical state. Use bounded logical timers with acknowledgement of client presentation when required. Restore correct visual representation after reconnect or region streaming; do not spawn a second physical body. Replicate public pose and visible events only to relevant clients; medical details, trust assets and estate disputes are authorized owner/staff views. The account can only control its active character, or a restricted noninteractive presentation camera while pending succession.

## LC-15 | UI, accessibility and content

Add emergency HUD, dispatch board, hospital work queue, morgue queue, funeral scheduler, family registry, trust wizard, estate statement and successor creator. Show status, estimated game service delay, current stage and actionable controls. The trust wizard must show a preview of protected versus unprotected assets and require confirmation of the final registered list. Allow reduced-motion, reduced sound and non-graphic textual equivalents for death and funeral scenes. All mandatory presentations have a bounded duration and remain resumable after interruption. Use fictional records and generic medical props, not realistic graphic trauma. Required assets: ambulance, hospital interior, stretcher, generic treatment station, morgue reception, funeral venue, memorial props, courthouse registry UI. Use existing construction and item catalogs to register these assets with utility, collision and interaction metadata.

## LC-16 | Balancing and service capacity

Treat injury and death as meaningful risks without turning ordinary accidents into hours of inactivity. Initial target: hospital resolution within 8 real minutes of emergency onset, standard funeral scheduled within 5 minutes of morgue admission, 90-second ceremony, ordinary uncontested settlement within 5 real minutes of funeral completion. A contested estate must not indefinitely block character activation; disputed assets remain held. Default time from certification to playable successor target <= 20 real minutes under ordinary conditions, excluding player-selected delays or outstanding required custody. These are service-level targets, not guarantees before implementation. Tune care survival curves against observed game injury severity and travel times; test NPC-only and loaded multiplayer worlds. Track service availability, median and p95 time downed, trust adoption, repeat deaths, succession abandonment, estate dispute resolution and economy impact. No balancing action may violate accounting or unique-title invariants.

## LC-17 | Acceptance tests

| ID | Scenario | Pass criterion |
|---|---|---|
| LC-T01 | Zero health | Grounded avatar, restricted input, one emergency, no ordinary respawn |
| LC-T02 | Successful NPC ambulance and care | Same character recovers, exactly one bill per service |
| LC-T03 | Failed treatment | Terminal death, unique remains, morgue workflow created |
| LC-T04 | Duplicate fatal hits and command retry | One death, estate and funeral; no duplicate bills |
| LC-T05 | No staff online | NPC fallback progresses patient and funeral within configured service bounds |
| LC-T06 | Disconnect in ambulance | Reconnect restores correct patient state and one body |
| LC-T07 | Disconnect during funeral | Ceremony proceeds; return requires saved presentation before activation |
| LC-T08 | Funded trust holding factory shares | New family identity controls eligible shares; corporate assets and cash unchanged |
| LC-T09 | No trust | Independent successor; no automatic transfer of deceased's wealth |
| LC-T10 | Joint property and liens | Other owners and valid restrictions preserved |
| LC-T11 | Simultaneous successor requests | Exactly one character activation and receipt |
| LC-T12 | Crash at estate distribution | Recovery yields either old or committed new ownership, never partial transfer |
| LC-T13 | Death during sentence | Existing remaining obligations persist, no duplicate or unearned clock credit |
| LC-T14 | Repeated death and rebirth | No duplicated starter grants, currency, items or progression rewards |
| LC-T15 | Player manager dies | Company fulfills funded orders through authorized interim staffing |
| LC-T16 | Unauthorized access | Other players cannot alter or inspect private trust/medical data |
| LC-T17 | Accessible presentation | Equivalent lifecycle gates complete without graphic scene or motion |
| LC-T18 | Five-generation property simulation | Unique title, preserved historical identity, balanced ledger throughout |

Use deterministic unit tests for transitions, property-based tests for monetary/title conservation, database crash injection at every commit boundary, dedicated-server reconnect tests, NPC-only accelerated service tests and human playtests for the emotional pacing. Never mark complete solely on compilation.

## LC-18 | Integration and unresolved decisions

This document is the only new file in this revision. It explicitly supersedes conflicting death/respawn defaults in MASTER_GDD, PLAYER_LIFE_DESIGN and LAW_AND_CRIME v0.4 for the flagship profile. Follow-up changes are required in CORE (commands and identity), BUSINESS_CATALOG (EMS, hospital, funeral home and trust administration), ITEM_CATALOG (new equipment), ECONOMY (service budgets and estates), NPC_SIMULATION (staffing), WORLD (facility plots), MULTIPLAYER (possession and reconnect), PERSISTENCE (migrations), UI_UX, TESTING and ROADMAP. Update cross-references when authorized. Do not silently modify other files now. Suggested implementation order: identity and state machine; medical dispatch and hospital; death workflow and funeral; family/trust/estate settlement; successor creation; custody and business integration; visual polish and full multiplayer tests.

Provisional choices: adult successor instead of infant gameplay; advance-funded trust required for same-account inheritance; partial protection limited to registered interests; no aging death at baseline; independent successor if no valid trust; real-time service delays; continuing justice obligations; NPC service fallback. Review exact inheritance policy, costs, death frequency, player retention and sentence continuity through playtesting. All numeric defaults and interfaces are design hypotheses; no implementation, clinical validation, legal validation or simulation results are claimed.
