---
noteId: "507adfc0f5e211f1a30b47a8b5ed7f95"
tags: []

---

# Law, crime, public service and adjudication
v0.4 | Owns county law, government, justice, custody and fictional crime | Depends on CORE, ECON, BUSINESS, LIFE, NPC, WORLD, NET, PERSISTENCE

**Replacement scope:** This document replaces the v0.3 LAW_AND_CRIME.md only. All other v0.3 files remain unchanged. The Persistent Justice policy in this document supersedes conflicting older PvP, consent, detention and adjudication defaults when implementing that profile. Existing lawful-only and cooperative policies remain optional server profiles. See LAW-13 for integration changes that must eventually be made in code and companion documents. All new numerical parameters are provisional balance defaults.


> **Cross-cutting camera requirement:** The playable character must support switching at runtime between first-person and third-person views while on foot. This applies across all gameplay domains; vehicle camera modes are separate. See `PLAYER_LIFE_DESIGN.md` LIFE-02 for behavior and `TESTING_SPECIFICATION.md` LIFE-02 for acceptance checks.

> **Production architecture guardrail:** Assign behavior to the correct Unreal Gameplay Framework class and small, reusable Actor Components. Decouple with interfaces, delegates, and scoped subsystems; separate data from logic; organize assets by feature; keep Character and Level Blueprints small. Follow [CORE_ARCHITECTURE.md](CORE_ARCHITECTURE.md) and [TESTING_SPECIFICATION.md](TESTING_SPECIFICATION.md).

## LAW-01 | Role and policy boundaries
Three playstyles share the economy. Civilian may own lawful business and participate in optional fictional crime; no visible magical criminal class. Agency role requires appointment, training, active shift, scope, independent review. Police, FBI and IRS are fictional game analogues, not real-world legal training. Flagship server policy `PersistentJustice`: open-world in-game PvP and fictional crime enabled, including nonconsensual character-on-character violence while characters are physically present; no per-encounter consent or magical immunity for ordinary civilians. Players receive and accept the world policy before entry. Alternative `Cooperative` and `LawfulOnly` profiles preserve earlier opt-in or disabled PvP behavior. Offline absent characters cannot be attacked; crisis antagonist NPC-only, no corruption role by default, no real drugs/attack procedures or actual money laundering. In-game unlawful behavior and out-of-game abuse are separately governed. County councils and independent courts are defined in LAW-07 through LAW-12. Agency staffing exists even in lawful-only world: scheduled permit inspections, public requests, traffic game events, business support, filing review. Government cannot ban real user accounts; moderation is separate admin authority. Server rules shown before joining and changes notified with effective time; don't retroactively punish formerly permitted behavior.

```
AgencyMembership {id,actorId,agencyId,rank,trainingIds,capabilities[],
 jurisdictionIds[],shiftId,active,rev}
Permit {id,companyId,siteId,activityTags[],issuedAt,expiresAt,status,policyVersion}
Incident {id,kind,townId,occurredAt,subjectRefs[],sourceEventIds[],priority,status}
Case {id,agencyId,incidentIds[],subjectIds[],scope,assignedActorId,
 evidenceIds[],policyVersion,status,deadline,proposedOutcome?,reviewerId?,rev}
Evidence {id,caseId,eventId,kind,subjectId,createdBy,simTime,contentDigest,scope}
Outcome {id,caseId,ruleId,amountCents?,itemReservationIds[],restriction?,
 activeDetentionSeconds?,status,appealDeadline,executedEventId?}
```
Agency verbs: local patrol/dispatch, local permit check/audit, game observation, submit case, request authorized access; FBI accept referral/review scoped multi-town records; IRS view assigned fictional filing/authorized ledger projection, discrepancy notice; reviewer independent procedural review; judge determines contested guilt and sentence under enacted law; system executes approved outcome. Legislators and executives have no automatic investigative or judicial capability. Explicit deny by default. Role cannot simultaneously hold incompatible duty positions. Duty access expires at shift end and revocation. Supervisor cannot adjudicate own case, own firm or direct company partner/household conflict; use independent NPC review if no qualified human. Public salary EC 80/game day baseline from treasury, training budget and fleet cost; no fine commission. Every sensitive read/action logs actor, reason, case, subject, scope and time. Rate limit intrusive actions and assign at most 3 active audits per officer baseline. No out-of-game private communication or data accessed.

## LAW-02 | Dispatch and inspections
Dispatch generates authorized service events from NPC requests, permit renewals, authored scenarios, validated traffic or collision game events. Priority 1 emergency game response, 2 time-sensitive incident, 3 routine inspection/filing; FIFO within priority. `AcceptDispatch` requires active duty, jurisdiction, unclaimed task lease; expiry and NPC backup. `OpenCase` binds incident or routine schedule and policy scope, not arbitrary allegations. Public UI shows assignment, permitted actions, route and status. NPC officer uses same queue and commands. If no active staff, assign funded reserve within ECON; critical response target within 10 game minutes dispatch assignment (tune physical travel separately). No officer power to spontaneously punish via interaction prompt; ordinary open-world combat remains governed by LAW-11.

Audit procedure is an in-game state machine: Scheduled -> Authorized -> InProgress -> ReportSubmitted -> Correction/Review -> Resolved. `RequestAudit` needs rule-defined reason, site ID, scope tags, jurisdiction and conflict check. Ordinary routine scope: permit validity, site registered activity, installed required equipment, stock category totals and game ledger summaries explicitly permitted by rule. Only server-generated validated observations may be evidence; never expose hidden unrestricted inventory or other player secrets. For additional scope, request reviewer grant with purpose and expiry; grant checked at query and commit. Player business owner receives notice and permitted disclosure view. `RecordObservation` records actual event ID + predicate result, not editable accusation text alone. Officer can write roleplay notes; they have no automatic evidentiary power. Failed compliance minor issue creates correction ticket with 2 game day deadline, automatic reevaluation after fix. Serious fictional violations route to case reviewer. NPC auto inspection uses same predicates; do not add real-world concealment, detection or evasion details. Legitimate business not guilty merely because owner participated in separate fictional role.

## LAW-03 | Fictional case machine and evidence
Incident Open -> Assigned -> EvidenceReview -> ReportSubmitted -> UnderReview -> OutcomeApproved/Rejected -> Executed -> Closed; AppealPending -> Upheld/Reversed/Modified. Independent procedural review applies the deterministic rule table; a judge adjudicates contested criminal findings as specified in LAW-09. Evidence points to immutable committed game events; no client-uploaded arbitrary screenshot as sole proof, no client-generated event forgery. Case scope filters exact fields and entities, logs reads. Each event type has declared permitted fact tags and evidence retention. Repeated same evidence event deduped, contradictory observation handled by reviewer, allegation alone not sufficient. On submitted case, freeze cited revisions/evidence references; if property/stock moves after, target only adjudicated specific IDs, not arbitrary replacements. Pending cases durable across restart. If subject offline notify via mailbox; custody and sentence timers follow LAW-10, never an indefinite pretrial hold. Default report review due within 1 game day; independent NPC reviewer at timeout; criminal trial scheduling and appeals follow LAW-09. Expired authorization denies new sensitive actions. Outcomes require rule version at incident; policy change migration does not silently broaden scope.

| Game-defined rule | Valid evidence | Default response |
|---|---|---|
| Missing/expired permit | registry predicate + activity state | notice, 2-day correction; pause specified activity if unresolved |
| Unfiled game tax period | filing due event and missing record | notice, correction; validated game charge |
| Incorrect simulated tax amount | authorized period ledger projection diff | corrected amount, capped 5% late fee after grace |
| Restricted fictional contract event | authored game event with subject and policy | reviewer decides game fine/restricted-token removal |
| Fictional theft | committed unauthorized game custody transfer or authored scenario event | restitution, court-defined fine or custody |
| Unlawful character injury | validated damage event and court findings on responsibility | court-defined sentence, restitution |
| Unlawful character killing | validated fatality event, subject attribution and court findings | substantial real-time prison sentence; no automatic guilt solely from a death |
| Duty abuse | sensitive action log + invalid scope/repeated rejected attempts | suspend duty, independent review; no automatic account ban |

Outcome amounts baseline: minor administrative warning no fine; repeated unresolved administrative fine up to EC 100 or 10% of available personal/company cash (whichever lower); serious fictional case fine up to EC 500 or 20%, with restitution payable from validated game loss and installments if insufficient. Do not strip essential housing/ordinary personal property for minor issues. Specific adjudicated restricted tokens may be removed into evidence/disposal ledger; all quantities and ownership accounted for. No client seize button without approved outcome. Detention in PersistentJustice uses the separate pretrial and post-conviction clocks in LAW-09 and LAW-10. The older 600/900-second detention caps apply only to optional short-session cooperative scenarios, never to the flagship prison simulation. On arrest use validated custody transitions, not arbitrary teleport by officers. Appeal freezes nonessential pending penalty, immediate reversal/refund via ledger if invalid, restore specific seized item if retained or equivalent bounded compensation from public reserve. Keep outcome and reversal history, not delete audit trail.

## LAW-04 | FBI and IRS specialization
FBI accepts referrals only for configured multi-town/major fictional incident categories; `ReferCase` carries source agency, subject refs, facts, requested scope, reason and reviewer grant. Destination case links source IDs; one active referral per incident/category, no duplicate outcome. Can coordinate assigned support task and compare game records within scope. Can't read all accounts, search private homes or grant itself local police powers. IRS uses in-game tax periods generated from ECON ledger; `TaxReturn {company,period,sales,taxableProfit,withheld,paid,ledgerSequence,version}` computed by server, company can acknowledge/amend via authoritative corrections. Examiner compares filed version to authorized projection, sends notice, correction, independent assessment. No real tax law or evasion techniques. Assessment changes ledger only via approved charge transaction. Audit queue prioritizes due/incorrect game filings, not wealth alone. Cases include public salary and overhead; agencies can buy office supplies and vehicles through normal contracts, keeping economy linked. Acceptance requires distinct workflows and permissions, not renamed police UI.

## LAW-05 | Abstract criminal economy
Scenario contracts are authored fictional content, not executable scripts. `ScenarioDef {id,category,eligibilityTags,abstractTaskIds,tokenCosts,tokenRewards,deadline,cooldown,consentPolicy,riskBand,caseEventPolicy}`. Only invented tokens and symbolic interaction categories; no real substances, operational equipment, concealment, attack plans, methods or evasion. `ScenarioInstance {id,defVersion,participants,stepIndex,escrow,startedAt,due,status,seedCounter}`. Default loop offered -> accepted with eligibility and escrow -> abstract task progress -> validated completion/failure -> bounded reward, policy-defined case event if appropriate -> cooldown. Timed puzzle or generic progress prompts, no real-life actionable mechanics. NPC selects eligible authored scenario from bounded schedule, not autonomous target optimization. Reward wallet funded explicitly by scenario budget and finite fictional buyer demand; no automatic guarantee of greater return than legitimate work. Separate token catalog from lawful goods; legal business wallet cannot hide/delete event records; no laundering mechanism. If server policy disables scenario, stop new offers, refund unused reservations and reconcile existing jobs; retain ownership/history. Authored optional competitive scenarios may still require explicit consent and scoped target props. Ordinary open-world fictional PvP in PersistentJustice does not require individual consent; it produces ordinary damage and case events under enacted county law. No attacks on absent offline avatars, and no reward simply for killing a character. Fictional meth lab/marijuana farmer are symbolic production roles, not actual drug manufacturing/cultivation. The thief role uses authored non-operational game challenge; never infer real burglary methods. Public safety crisis (requested terrorist role) NPC-only by default, no attack simulation, harm rewards, real ideology or operational antagonist design. Authored crisis may temporarily reduce service capacity via fixed event, responders perform abstract aid/restoration tasks, case closure and funded recovery. Any future player antagonist feature requires separate owner and content review, is not included here.

## LAW-06 | Abuse, moderation and tests
In-game law and moderation separate. Admin actions kick/mute/ban/rollback only with separate capabilities and immutable admin logs; no officer account ban. Report abusive behavior via UI, block/mute optional, appeal route. Prevent repeated harassment by inspection cooldown (routine once per site per 7 game days unless new authorized incident), active case limits and independent review. Do not pay per arrest, damage, confiscation or fine. Test 100% negative permission matrix across civilian, owner, employee, officer, FBI, IRS, reviewer, admin; role revoked during query/commit; conflicting firm; unauthorized record read; duplicate evidence/outcome; false allegation; replay seizure; correction; appeal refund; inactive NPC coverage; scenario toggle; profile-specific PvP rules including open-world damage without per-target consent; crisis response without player antagonist; all state survives restart. Confirm ordinary business can operate without intrusive constant inspection; human playtest agency loops independent of criminal players. All parameters provisional fictional game rules, require owner approval for public content and policy.


## LAW-07 | County government and courthouse

### 7.1 Institutional design

Each county is a distinct legislative and judicial jurisdiction containing one or more towns. A county ID is stable across world expansion. A courthouse is a functional public property, not a decorative building. The county government controls its own enacted fictional laws, tax bands permitted by ECON, public budgets, police staffing, and court scheduling within the immutable world charter. Neighboring counties may adopt different laws. Players can visit, trade, live and work across county lines without becoming subject to retroactive penalties. A world-level rule defines cross-county crimes, referrals and transfers; local legislation cannot change the server's technical permissions.

| Office | Default seats per county | Gameplay and authority |
|---|---:|---|
| County council member | 5 | Propose amendments, debate, vote, approve appropriations; no arrest or sentencing authority |
| County executive | 1 | Propose budgets, manage funded services, enact passed bills after procedural validation; no judicial override |
| Judge | 2 | Hear cases, issue scoped court orders, determine verdicts and sentences; no police investigation in own case |
| Court clerk | 2 | Docket, notices, scheduling, records, hearing room allocation; no verdicts |
| Prosecutor | 1 | File charges from validated facts and present case; no sentencing |
| Defense representative | 1 | Review authorized case material, contest charges and recommend alternatives |
| Corrections officer | 4 funded positions initially | Run custody, admission, transfers, supervision and prison service shifts; no sentence modification |

Every office supports a qualified player or NPC. NPC staffing is a functional fallback, not a decorative placeholder. Seat counts are seed targets and may be expanded by funded budget. Shifts and wages use NPC employment systems; an NPC cannot be simultaneously assigned to incompatible duty. Judges are selected through a council-confirmed appointment after a published application and qualification process; judicial appointments have fixed terms and removal only through independent misconduct review. Legislators and executives are elected. No player may hold judge, prosecutor and investigator authority in the same case. A judge who is a victim, business partner, household member or otherwise materially involved must recuse. A reserved NPC judge handles conflicts and absent players. Political roles are separate from criminal status; a player can run for office subject to disclosed eligibility rules, not an invisible morality class.

### 7.2 Physical courthouse and services

Required template zones: entrance/reception, public lobby, council chamber with five voting seats, two courtrooms, judge chambers, clerk office, records terminals, attorney meeting rooms and a secure custody reception/transfer zone. Courts need electricity, furnishings, working terminals, scheduled staff and access/navigation volumes. A basic government-funded courthouse exists in every seed county. Contractors may construct or expand it through procurement, not by directly granting themselves government access. Public court records and published law books are readable from terminals and phones, with sealed evidence and personal financial data scoped to the case. Hearing participation supports both physical interaction and accessible UI; no verdict depends on voice chat, typing speed or microphone access.

### 7.3 Public funds and employee coverage

Create government ledger accounts for general treasury, judicial appropriation and corrections appropriation. Fund wages, repairs, food, medical services, utilities and supplies through approved appropriations and normal business contracts. No court or officer earns a commission on arrests, fines or custody days. Government shortfalls trigger bounded regional service reserve and public budget warning, not disappearance of courts or indefinite detention. Apply ECON's single-ledger rules. Service availability is a public metric. Any reserve staffing, including NPC judges, must be funded and logged. The initial 100-household seed must be rebalanced before adding these funded posts; do not silently add wages or duplicate labor.

## LAW-08 | Player-driven elections and legislation

### 8.1 Authoritative data model

```text
CountyGovernment {countyId, charterVersion, treasuryAccountId, executiveSeatId, councilSeatIds[], courtId, revision}
OfficeSeat {id,countyId,role,holderActorId,holderKind,termStartUtc,termEndUtc,status,capabilityRevision}
Election {id,countyId,seatIds[],voterRollVersion,candidateIds[],opensUtc,closesUtc,status,resultDigest}
Ballot {electionId,voterActorId,encryptedOrRestrictedChoice,submittedUtc,revision}
Bill {id,countyId,sponsorSeatId,title,summary,ruleChanges[],budgetDeltaCents,baseLawVersion,status,commentCloseUtc,voteCloseUtc,revision}
CouncilVote {billId,seatId,choice,castUtc,revision}
LawVersion {id,countyId,parentVersion,adoptedUtc,effectiveUtc,ruleIds[],publishedDigest,status}
LawRule {id,version,offenseType,predicateId,jurisdictionScope,exceptions[],fineMinCents,fineMaxCents,custodyBandId?,effectiveUtc}
Petition {id,countyId,authorActorId,requestedChange,signerActorIds[],closesUtc,status}
```

All timestamps in this section are UTC real-world timestamps. Simulation dates are separately displayed for roleplay. Office membership and election identity resolve to stable world character and account records. Store ballots in a restricted projection; ordinary government staff cannot read individual choices. This is not a claim of cryptographic election anonymity from server operators.

### 8.2 Elections, representation and petitions

Default council/executive term: 28 real days. Candidate nomination: 72 real hours; voting: 72 real hours. For county residents, voting eligibility requires a stable world account and residency for at least 72 real hours, or a founder eligibility rule disclosed at world creation. One ballot per eligible account per contest, revisable until closure. Residence roll freezes at election opening; moving counties cannot multiply votes. Elect council seats via one vote per open seat contest, highest count wins; executive separately elected. Ties use a published runoff, then stable seeded draw if still tied. No pay-to-vote mechanic. Vacancies appoint a time-limited NPC until the next election. Offline players can vote from the in-game government interface while connected at any time within the window; no synchronous council meeting is required.

Any eligible resident can submit a petition. Default threshold: max(2, ceil(0.20 × eligible human resident count)) capped at eligible human resident count; if zero humans, no human petition exists. Successful petition guarantees a public council agenda item, not automatic passage. NPC representatives publish their policy priorities and vote deterministically using bounded economic and service metrics; they do not impersonate human voters. For tiny LAN worlds permit configurable shortened election windows and direct resident referendum mode while preserving rule versioning and rights. In default mode NPCs fill unoccupied seats but cannot manufacture human ballots. Human participation in government is optional; no elections block core gameplay.

### 8.3 Law creation and execution

Bill state machine: Draft -> Validated -> PublicComment -> CouncilVote -> Passed/Rejected -> Published -> Effective -> Superseded/Repealed. A public proposal includes plain-language rule changes, numerical penalty bands, expected fiscal effects and effective date. Initial public comment and vote periods are 48 real hours each. Quorum: 3 of 5 occupied seats participating; passage: at least 3 affirmative votes. Abstention is not affirmative. If quorum fails, extend once for 24 hours, then expire without changing law. Executive has 24 hours to confirm procedural validity; absent executive uses NPC procedural confirmation; cannot veto a compliant bill by inactivity. Publish successful version at least 24 hours before activation. If base law version changed during debate, revalidate and reopen voting rather than silently overwrite. Emergency service appropriations may use a separate short budget procedure but cannot enact new crimes retroactively.

Allowed policy edits are typed game parameters, never arbitrary C++/Blueprint/script execution. Examples: permitted business hours, local licenses, tax bands within ECON caps, vehicle restrictions, fictional contraband categories, fines, custody bands and public spending. The world charter fixes immutable rights: no retroactive offenses, no arbitrary personal-name laws, no account bans as court sentences, no unlimited detention, no targeting real-world identity, independent adjudication, access to essential care, appeal, auditability and server moderation separation. Open-world combat capability is a server-level profile and cannot be toggled by local bills; a county can classify fictional conduct as lawful or unlawful within allowed bounds. The flagship charter always retains unlawful killing as a serious crime. A proposed change outside the schema or charter fails validation with explicit reasons.

Example gameplay: residents complain about fuel scarcity; petition requests funding reserve deliveries rather than a price exploit. Council debates a finite appropriation, publishes the vote, executive schedules procurement, suppliers fulfill actual deliveries. Alternatively council changes a permit fee or a custody band within charter limits. The change applies to subsequent conduct only. Every bill, vote tally, enactment and active law digest remains durable and accessible.

### 8.4 Command contracts

`RegisterCandidate`, `CastBallot`, `CertifyElection`, `SubmitPetition`, `SignPetition`, `ProposeBill`, `ValidateBill`, `CastCouncilVote`, `PublishLaw`, `ActivateLaw`. Each command carries command ID, caller, county, expected revision and typed payload; server derives authority, time, eligibility and effects. Scheduled closure commands are idempotent. Only the law activation event changes the active version. Cases bind the rule version at the incident, even if subsequent election or repeal occurs. No client executes arbitrary predicates. Implementation uses a tested registry of predicate IDs with explicit arguments. Public projections: government directory, election schedule/results, bill status, roll counts (not private identity details), active law and archived versions.

## LAW-09 | Courts, warrants, hearings and sentencing

### 9.1 Criminal case lifecycle

Extend LAW-03 with: Incident -> Investigation -> ChargeFiled -> PreliminaryReview -> HearingScheduled -> Trial -> Verdict -> Sentencing -> SentenceExecution -> Closed. Acquittal, dismissal, mistrial, appeal and reversal are explicit branches. Investigation may end without charges. Arrest or summons is a separately authorized state, not proof of guilt. Officer submits case, prosecutor selects rule-defined charges, clerk schedules, defense receives permitted evidence, judge records finding per charge. The system validates required elements and sentencing limits before execution. Serious offenses can never be sentenced by the officer who arrested the subject.

```text
Charge {id,caseId,ruleId,ruleVersion,incidentId,accusedId,elementEvidenceRefs[],status}
Hearing {id,caseId,courtId,judgeId,prosecutorId,defenseId,scheduledUtc,status,recordRefs[]}
CourtOrder {id,caseId,judgeId,kind,scope,subjectId,issuedUtc,expiresUtc,status,revision}
Verdict {id,chargeId,judgeId,finding,reasonCode,evidenceRefs[],enteredUtc,revision}
Sentence {id,caseId,subjectId,verdictIds[],lawVersion,facilityId,calendarSeconds,activeSecondsRequired,fineCents,restitutionCents,startsUtc,status,revision}
Appeal {id,caseId,subjectId,grounds,reviewerId,filedUtc,status,decisionRefs[]}
```

Judges operate through structured game controls: inspect case timeline, hear roleplay statements, admit valid evidence, rule on motions, record facts and select a permitted sentence. Statements are annotations unless tied to authoritative evidence; no hallucinated crime facts or player-entered unsupported reasons alone. The server exposes admissible evidence and offense elements, checks the proposed findings, and rejects missing mandatory elements. Conflicting evidence requires resolution or dismissal. For character killing, the game validates a fatality and responsibility but a judge still evaluates rule exceptions, including game-defined justified defense. No criminal guilt automatically from accusation or a damage event. Courts do not access real-world records.

### 9.2 Hearing availability and pretrial custody

Minor administrative cases use notice and correction unless judicial review required. Serious cases can use a scoped summons or a validated arrest order. Arrest requires authorized command and game context; no officer can detain arbitrary players by selecting their name. Default preliminary review deadline 30 real minutes after actual intake; trial scheduling target 2 real hours after intake. Pretrial custody maximum 2 real hours, independent of simulation speed, after which release pending hearing occurs automatically unless a conviction already exists. No renewable pretrial holds on the same incident. NPC court assumes cases when a human judge/clerk is unavailable or conflicted. Defendants may accept a hearing slot, request one bounded reschedule or appoint a funded NPC representative. A missed appearance does not create guilt; adjudicate with documented representation and applicable charter notice. If evidence is insufficient, dismiss and release. Pretrial time is credited once against sentence calendar and actually served active time, as applicable. Avoid double credit across overlapping cases.

### 9.3 Provisional severity schedule

The following are fictional balance values for the flagship PersistentJustice server, not real-world sentencing advice. County councils can choose values inside the charter bands. All durations here are real-world time, not accelerated game days. A conviction must meet all applicable requirements before custody begins.

| Offense category | Calendar custody band | Minimum active custody band | Default |
|---|---:|---:|---|
| Routine administrative noncompliance | none | none | correction / fine |
| Minor fictional theft | 1–6 hours | 15–60 min | 2 h / 30 min |
| Major fictional theft | 6–24 hours | 1–2 hours | 12 h / 1 h |
| Unlawful serious character injury | 12–48 hours | 1–4 hours | 24 h / 2 h |
| Unlawful character killing | 48–168 hours | 4–12 hours | 72 h / 6 h |
| Separate repeat serious conviction | within offense band; aggregate cap applies | within band; aggregate cap applies | court selects |
| Fictional escape offense, if enacted | 2–12 hours | 30–90 min | 4 h / 30 min |

Default aggregate custody ceiling: 14 calendar days and 24 active hours for simultaneously enforceable sentences per character. Court must justify consecutive rather than concurrent terms; active requirements combine using maximum for concurrent, sum for consecutive subject to caps. Sentence revisions use judicial orders with preserved prior state. No indefinite imprisonment or automatic added time for being offline, declining an optional activity, losing a minigame, or criticizing a politician. Appeals filed within 7 real days after effective notice; independent judge reviews, reversible ledger effects executed once; if conviction reversed, release promptly and correct record. Court clerk publishes reason codes and permitted findings, not private evidence. No player purchases release with real money.

## LAW-10 | Detailed prison simulation and real-time sentences

### 10.1 Design intent and facility

Jail is a genuine location and alternative gameplay loop, not a ten-minute black screen. Local jail processes admissions and short sentences; county prison supports longer custody. A small world may use one facility with distinct admission and long-stay wings. Construction templates include intake desk, secured property storage, cells and shared living spaces, dining hall, recreation yard, visiting rooms, medical room, education room, workstations, staff office and service storage. Jail construction and upgrades use normal funded contracts; facility supplies use the same inventory and labor economy. Players may work as corrections staff and inmates; NPCs occupy either role using the same state machine. Initial capacity 24 beds, 4 funded corrections positions across shifts, with funded NPC fallback and regional transfer if capacity is exceeded. Capacity shortfall must not cause unbounded pretrial detention or broken release.

### 10.2 Custody and scheduling model

```text
CustodyRecord {id,characterId,facilityId,sentenceIds[],state,intakeUtc,cellAssignmentId,revision}
SentenceClock {sentenceId,calendarRemainingSeconds,activeRemainingSeconds,lastCheckpointUtc,calendarDeadlineUtc?,activeSessionId?,revision}
PrisonProperty {custodyId,containerId,itemIds[],cashAccountId,status}
PrisonShift {id,facilityId,staffActorId,startsSimTime,endsSimTime,taskIds[],status}
PrisonActivity {id,facilityId,kind,stationId,capacity,period,resourceCosts[],rewardCents,status}
PrisonTask {id,custodyId,activityId,leaseId,startedUtc,progress,status}
EscapeChallenge {id,custodyId,fictionalChallengeDefId,status,attemptIndex,cooldownUntilUtc,revision}
```

Custody state machine: Free -> Arrested -> Intake -> Pretrial or Sentenced -> InCustody -> ReleasePending -> Released. Alternate branches: MedicalTransfer, AuthorizedTransfer, Escaped -> ReturnedToCustody. Court sentence persists independently of avatar actor. Intake stores restricted game items in a unique durable container, records condition and ownership, assigns capacity, teleports only after validated custody transfer, issues standard game clothing and provides notice of rights, sentence, appeal and activity schedule. Release restores retained property exactly once, unfreezes normal access and chooses a valid public release location. Bank balances, property deeds and business ownership remain unless separate adjudicated order changes them. No arbitrary wipe of a player's character or business.

Two clocks are required, rather than using the 10× economic time multiplier:

- Calendar clock: real UTC elapsed time in legal custody, including logged-off periods and ordinary server downtime while a valid custody sentence is in force. It pauses while legally escaped; no progress during unresolved pretrial beyond its separate credit. Trusted server UTC, never client clock. Clock rollback cannot add credit; startup uses persisted nondecreasing time watermark and logs large clock jumps for administrator review.
- Active clock: real monotonic elapsed seconds while connected and participating in custody gameplay or ordinary prison life. Accumulate at bounded checkpoint intervals (default 15 seconds), never accelerate with in-game time. No credit for disconnected time or AFK beyond a 5-minute inactivity grace. Participation is broad, including walking, social interactions, recreation, viewing educational content and work; no mandatory repetitive clicking. Accessibility settings and an accessible activity path must exist. Authorized medical transfers may count when custody remains active. Calendar and active clocks run in parallel, not in sequence.

Release is permitted only when both remaining requirements are zero, or a valid court order authorizes early release. Example: a 72-calendar-hour and 6-active-hour sentence cannot be cleared by waiting three days offline; after three days the player must still complete any unserved active time. Conversely six hours of prison gameplay on day one does not eliminate the remaining calendar requirement. Show both timers and the precise release condition. Calendar time across a crash/restart is derived once from persisted checkpoints; active time uses durable accumulated credit, with at most one checkpoint interval lost on abrupt crash. No duplicate credit on reconnect, simultaneous sessions or replayed commands. Active time does not increase the sentence; a player can disconnect at any time. No requirement to play six hours in one sitting. If all sentence clocks are complete when offline, release transition is processed by scheduler and receipt visible on next login.

### 10.3 Playable prison life

In-game time drives activity schedules but not sentence length. A configurable timetable includes meals, free time, work, visits, education, exercise and quiet periods. Default schedule repeats every game day (144 real minutes at 10×). Activities must remain available across ordinary login times; essential food and medical access cannot be withheld as punishment. Every inmate has a bed assignment, persistent locker, accessible phone/mail interface, health, optional job assignment and recreation preferences. NPC inmates choose from reachable activities using task leases, not bespoke AI agents for each. NPC staff schedule inspections of abstract station state, resolve facility requests and operate custody services. No realistic prison vulnerabilities or real-world escape instruction.

| Activity | Player interaction | Simulation consequence |
|---|---|---|
| Meals | Obtain food from service counter, eat or use accessible UI | consumes funded food stock; normal health/needs updates |
| Recreation | Fitness minigame, books, arcade/table games, social spaces | optional cosmetics, general skill progress capped |
| Education | Short fictional lessons and certifications | unlock bounded lawful training benefits |
| Work | Generic assembly, laundry, kitchen or grounds tasks | optional wages from funded prison budget; actual service output where appropriate |
| Medical care | Request clinic service | same abstract health system; essential treatment available |
| Visits and correspondence | Schedule visit, send game mail | no transfer of prohibited items or bypass of custody rules |
| Business administration | View balances, delegate existing employee tasks, bounded communications | lawful business can continue through authorized managers |
| Legal services | View charges, request counsel, file appeal | durable court task and receipt |

Prison labor is optional and never required for release. Rewards are modest and funded; default EC 10 per completed game shift with daily budget and repeat cap, tune against ordinary employment. No forced economic ruin solely from imprisonment. The owner may delegate existing business authority to employees before or during custody, but cannot physically work outside prison. NPC fallback covers essential services according to ECON. Prisoners cannot use respawn, home teleport, vehicle entry, unrestricted item transfer or character deletion to leave custody. Death while incarcerated returns to medical recovery under the same custody record, not a sentence reset. Health access and reasonable recovery always available.

### 10.4 Fictional escape gameplay

Escape is a genuine permitted game action, but implemented through authored, non-operational game challenges rather than a simulation of real prison security weaknesses. An eligible inmate can choose an optional abstract challenge from a small content catalog. The challenge uses invented symbols, timed interaction or puzzle logic, difficulty and cooldown; it never teaches real escape methods, security bypass or staff evasion. Server validates custody, challenge ID, prerequisite game state, attempt lease and result. Failed attempt returns to ordinary custody gameplay, no arbitrary added time; default retry cooldown 30 real minutes. Success transitions the avatar to a designated fictional world exit marker, sets state Escaped, emits a durable custody violation and pauses both clocks. No instant deletion of the sentence, free currency, harm reward or release receipt. Prison property remains in custody storage. A new court charge for the fictional escape can be considered only if enacted law provides it; no automatic extra sentence. Return may occur through voluntary surrender or lawful authorized in-game custody resolution; remaining time resumes exactly once. Any new conviction is separately adjudicated. NPCs may participate in authored abstract events with same state transitions and bounded frequency. Escape challenge difficulty and success rates require playtesting; do not model real facilities or operational methods.

## LAW-11 | Open-world violence, death and consequences

PersistentJustice is a consequential sandbox, not a consent-gated arena. In an ordinary loaded world area, a player can initiate fictional combat against another present player or NPC, including a lawful citizen. There is no class-based immunity, required duel acceptance, automatic attack cancellation just because an action is unlawful, or guaranteed immediate arrest. The restriction is the game's law and consequences, not a magical prevention mechanic. Combat still uses server-authoritative input, inventory, range, collision, damage and state validation from LIFE. No real weapon operation, attack tactics, targeting strategies or operational criminal guidance are specified here. Technical pre-spawn/authentication state is not a targetable world actor; an absent offline avatar does not exist as a combat target. Other server profiles may disable this behavior and must advertise that fact before joining.

Damage updates health and emits immutable events. At zero health use LIFE's downed window and medical recovery; an authoritative fatality event is created only when the downed character dies under configured gameplay rules. Record the actual source event, responsible actor if known, victim and rule version; unknown attribution is allowed, never invent evidence. The game world may allow investigation to remain unresolved if evidence is insufficient. The victim respawns with persistent identity, ordinary possessions and business ownership retained under default policy. Death is a serious fictional event with recovery delay, possible restitution and court consequences, not permanent deletion of weeks of economic progress. No financial or XP reward for killing a civilian. Police intervention uses scoped authority, and ordinary use of force can be reviewed under game law. Characters in custody can experience ordinary game health mechanics, but custody itself continues. No forced permanent character loss or loss of all wealth on death by default.

Distinguish prevention from consequences: valid damage occurs even when unlawful; incident -> evidence -> prosecution -> independent judgment -> potentially days of real-time prison. This preserves the criminal's agency and risk. Out-of-game harassment, hate, threats, cheating, repeated targeted griefing and account abuse remain server moderation matters. Moderation is not an in-world police power; it can intervene in severe abuse independently of a fictional conviction. Record moderator reason and review. Do not use a hidden universal invulnerability timer to replace justice on the flagship profile. Balance victim retention through recovery, restitution, accountable moderation and optional explicitly advertised cooperative servers, rather than making every lawful civilian untouchable.

## LAW-12 | Integration, authority and persistence

Use CountySim as the single writer for government/case/custody transitions and economy settlement. Unreal courthouse/prison actors are projections with interaction components; they never decide verdicts, time served, votes, authority or release. New commands: `FileCharge`, `ScheduleHearing`, `IssueCourtOrder`, `RecordVerdict`, `ImposeSentence`, `FileAppeal`, `ResolveAppeal`, `AdmitCustody`, `AssignCell`, `StartPrisonActivity`, `CompletePrisonActivity`, `CheckpointCustody`, `StartEscapeChallenge`, `ResolveEscapeChallenge`, `ReturnToCustody`, `ReleaseCustody`. Use existing command envelope and optimistic revision rules; derive caller identity from authenticated session, never payload. Scheduler activates laws, election closures, hearing deadlines, sentence checkpoints and release independently of frame rate. Require durable unique event IDs for verdict, sentence and release; prevent two active custody records for same character. No command that directly mutates remaining time or elects self. Sensitive case reads require capability and scope; public vote tallies and law text do not expose sealed evidence. Government, courts and prison UI must show deadlines in real time with clear labels, plus simulation time where relevant.

Proposed additive persistence migration: counties/governments, offices, elections, ballots (unique election + account), bills, votes (unique bill + seat), law_versions, law_rules, petitions/signatures, charges, hearings, court_orders, verdicts, sentences, custody, sentence_clocks, prison_property, prison_activities, prison_tasks and escape_challenges. Store integer UTC seconds, accumulated active seconds, optimistic revisions, foreign keys and immutable event references. Index scheduled timestamps, active custody by character, current law by county, cases by subject and status, and occupancy by facility. Ledger, property and custody movement must commit atomically where they share a mutation. Government authority revocation between query and commit denies mutation. Migrate existing short-scenario cases without retroactively converting completed or pending punishment into long sentences. Seed default laws and offices for each county; reconcile budgets and employment before activating profile. Back up and validate old worlds before migration.

## LAW-13 | Acceptance criteria and cross-document follow-up

| Test | Required outcome |
|---|---|
| GOV-01 all-NPC county | Elections/service staffing, courts and prison operate without human participants or unfunded wages |
| GOV-02 human election | Eligible unique ballots counted once; duplicate, late and wrong-county votes rejected; restart before closure produces same result |
| GOV-03 legislation | Petition, bill, public comment, quorum, passage, publication and activation work; invalid law rejected; old case retains prior law version |
| GOV-04 jurisdiction | Neighboring counties apply their own enacted laws, with valid referrals and no duplicated punishment |
| COURT-01 independence | Investigator cannot judge own case; conflicts trigger NPC replacement; insufficient evidence acquits or dismisses |
| COURT-02 human absence | NPC clerk/judge meets deadline; pretrial timeout releases; no indefinite hold |
| COURT-03 sentencing | Killing conviction receives configured long sentence; out-of-band or retroactive sentence rejected; appeals and reversal correct custody and ledger |
| PVP-01 open-world action | Two connected clients in flagship profile, neither consents to duel; valid fictional attack updates health; case evidence records outcome; alternative cooperative mode rejects it |
| PVP-02 victim recovery | Death/downed/rescue/recovery works, retains identity and default possessions; no reward minted for killing |
| PRISON-01 intake | Inventory escrow, cell assignment, clock display, appeal access, staff and NPC activities function |
| PRISON-02 real-time | 10× game time does not accelerate clock; offline calendar credit but no active credit; both thresholds required |
| PRISON-03 restart | Crash/reconnect and repeated commands cannot duplicate clock credit, items, sentence or release; calendar downtime counted as specified |
| PRISON-04 escape | Abstract challenge success sets Escaped and pauses clocks; failure preserves custody; return resumes exact remaining sentence; no real-world procedure included |
| PRISON-05 persistence | No bypass through character reset, respawn, transfer, client time changes or simultaneous session; custody property returns once |
| PRISON-06 playable life | Inmate can spend 30 real minutes using at least three meaningful activities, legal UI, recreation and business delegation without mandatory grind |
| PRISON-07 capacity | Full facility transfers safely, NPC staff fill shifts, food and care remain available, release never blocked by staffing |
| MOD-01 separation | Court cannot ban account; administrator cannot silently fabricate court verdict; abuse reports have separate audit trail |

Automate clock tests using injected test clocks and simulated deadlines, not literal days in CI. Run full multiplayer tests using actual packaged clients; test with NPC and human substitution for each office. Before launch, run at least one real-time 24-hour custody/persistence soak and a long-duration human playtest using representative shortened test profiles; do not claim long-sentence engagement proven by accelerated tests. Track convictions, unresolved cases, hearing latency, average calendar/active custody, escape challenge attempts, appeal reversals, government spending, victim retention and prisoner engagement. Do not optimize for more arrests or more killings. Tune severity against retention and meaningful consequences; balance changes only affect new cases unless an explicit lawful reduction is applied.

**Only this Markdown file is revised in v0.4.** For implementation, reconcile these known v0.3 companion conflicts in a later approved change:

| Document | Required future reconciliation |
|---|---|
| MASTER_GDD / README | Add elected county government, courts, prison and flagship open-world PvP policy to vision/index |
| PLAYER_LIFE_DESIGN | Replace flagship consent and region defaults with LAW-11, preserve server profile alternatives, custody-aware respawn |
| MULTIPLAYER_ARCHITECTURE | Advertise profile, remove per-target consent for flagship, replicate custody/government scoped projections |
| CORE_ARCHITECTURE / PERSISTENCE_DESIGN | Add new entities, clocks, events and migration; reuse authoritative ledger |
| ECONOMY_DESIGN / NPC_SIMULATION | Rebalance seed staff and treasury; add funded officials, prison consumers and reserve coverage |
| BUSINESS_CATALOG / ITEM_CATALOG / WORLD_DESIGN / CONSTRUCTION_DESIGN | Add courthouse and jail templates, equipment, roles, service contracts and county jurisdiction IDs |
| UI_UX_DESIGN / ART_DIRECTION | Government phone views, hearings, prison timers, court/prison interaction assets |
| IMPLEMENTATION_ROADMAP / TESTING_SPECIFICATION / AGENTS | Add dependency-ordered implementation work and tests, revise obsolete flagship PvP/detention gates; retain non-operational criminal content rule |

All new types, timings and parameters in this document are design contracts and provisional defaults, not working code. The initial seed economy, prison staffing and player retention under lengthy sentences require empirical validation. The main priority is meaningful freedom with credible legal consequences, a playable judicial career and prison that is itself a simulation rather than an uninteractive timeout.
