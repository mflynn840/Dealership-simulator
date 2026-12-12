---
noteId: "a1027bd4f5e011f1a30b47a8b5ed7f95"
tags: []

---

# Testing specification and acceptance gates
v0.3 | Owns test plan, measurable exit criteria and evidence | Depends on all specs


> **Cross-cutting camera requirement:** The playable character must support switching at runtime between first-person and third-person views while on foot. This applies across all gameplay domains; vehicle camera modes are separate. See `PLAYER_LIFE_DESIGN.md` LIFE-02 for behavior and `TESTING_SPECIFICATION.md` LIFE-02 for acceptance checks.

> **Production architecture guardrail:** Assign behavior to the correct Unreal Gameplay Framework class and small, reusable Actor Components. Decouple with interfaces, delegates, and scoped subsystems; separate data from logic; organize assets by feature; keep Character and Level Blueprints small. Follow [CORE_ARCHITECTURE.md](CORE_ARCHITECTURE.md) and [TESTING_SPECIFICATION.md](TESTING_SPECIFICATION.md).

## TEST-00 | Harness and evidence contract
Build test layers around the same production rules and command path: pure C++ unit/property tests; Unreal Automation tests for UObject, components, subsystems, replication and asset integration; Functional Test maps for authored gameplay workflows; deterministic headless county simulations for economy/NPC behavior; and packaged multi-client/Gauntlet scenarios for network and lifecycle coverage. Tests call production rules through test adapters and avoid duplicating gameplay rules in spreadsheets or test-only simulators. Verify exact Unreal 5.9 automation and Gauntlet commands against the installed engine before adding wrappers.

Current Phase 0 verification includes the pure C++ core suite and Unreal Automation regressions. The Unreal tests cover on-foot first/third-person camera state, project-owned sandbox map uniqueness and GameMode vehicle routing, cargo van model/Chaos setup, Chaos input plus independent cockpit/chase camera switching (including preserving camera orbit until forward movement), and stopped-only enter/exit with on-foot camera preference restoration. Vehicle input checks startup park/handbrake state and raw W/S input semantics. Packaged driver fit and physics-driven start/drive/reverse behavior require rendered gameplay evidence. These tests do not yet exercise a physics-driven route, vehicle landing/traction, save/reload, multiplayer, or the full simulation matrix; mark those suites NOT RUN until implemented and executed.

Vehicle seat animation has two separate gates. Automation checks the shared seat component's reference-pose reset, hand and pedal targets, per-model knee/foot bounds, and occupancy transitions. A rendered PIE/package review checks pelvis-to-cushion alignment, head clearance, knees and feet inside each cabin, hands at wheel contacts while steering left/center/right, and entry/exit continuity. Use an authored seated base animation retargeted onto the character skeleton when available, then apply model-specific IK; a test that checks only attachment or bone coordinates cannot pass the visual gate. W/S gameplay must be held through the actual local PlayerController path in PIE and in a packaged build: W releases park and automatic gears upshift; S brakes forward motion and selects reverse only once stopped; continued S moves backward; W while reversing brakes before forward engagement. Include startup park, released keys, brake lights, both project vehicles, non-overlapping vehicle/cabin/exit clearances, and seat exit so stale input cannot remain active. Unit checks of target gear or raw input do not substitute for this functional driving gate.

Graphics settings regressions verify the supported FPS choices reach 240, Unlimited maps to Unreal's zero frame-rate limit, each selected choice is applied through `UGameUserSettings`, VSync on/off maps correctly, and invalid option indices do not change settings. In a rendered game, Apply must persist both preferences across restart; check VSync on and off with caps at 60, 144, and 240 on a display with a known refresh rate. The menu cap is a requested maximum and must not be reported as measured FPS or a hardware performance guarantee.

| Layer | Test vehicle | Required regression coverage | Gate |
|---|---|---|---|
| Unit | CTest/native C++ and Unreal Automation unit tests | Domain invariants, boundary values, state transitions, components/subsystems, authority checks | Every relevant change |
| Property | Seeded generators plus shrinking/replay | Money, inventory, schedule, permissions and aggregate invariants over generated command sequences | Core/domain changes and nightly |
| Integration | Unreal Automation, disposable worlds, persistence adapters | Real command path across gameplay, repository, save/load/migration, asset/data validation | Per affected feature |
| Simulated gameplay | Headless simulation runner using CountySimCore production commands and NPC tasks | Seeded multi-day economy, service coverage, roles, shocks, player-equivalent entry/exit and recovery | Nightly subset; full weekly/release matrix |
| Functional gameplay | Unreal Functional Test maps and scripted input | Interact, build, operate business, buy/sell, drive, enter/exit, first/third-person switching, save/reload | Per milestone and release |
| Multiplayer | Packaged client/server runner or Gauntlet | Concurrent claims, latency/loss, reconnect, replication, dedicated/listen/LAN, exploit attempts | Nightly smoke; full release gate |
| Visual/performance | Fixed-map captures, Unreal Insights and recorded hardware/config | Camera framing/clipping, asset/UI validation, frame/tick/memory/network budgets | Per milestone and release |
| Packaging/upgrade | Clean staging and old-save fixtures | Editor/client/server targets, required assets/plugins, config, migrations, backup/restore | Every release candidate |

Keep all suites reproducible from a fresh checkout and isolated test save. Tests should be registered by stable ID, emit structured reports, preserve failing seeds and replays, and fail CI on missing required suites or unavailable prerequisites rather than silently skipping them. Proposed stable wrapper interface (implement before use):
```
python Tools/build.py --target sim|editor|client|server --config Development
python Tools/test.py --suite unit|property|integration|network|visual|economy|soak --seed 42
python Tools/sim.py --scenario npc_baseline --days 365 --seeds 30 --out Reports/run-id
python Tools/playtest.py --scenario first_sale --clients 2 --capture
python Tools/verify.py --world <test-copy> --invariants all
```
Wrappers must return nonzero on failures, write machine-readable JSON + human Markdown, never silently skip required tests. These are planned commands, not tools already implemented. Test manifest `{id,requirements[],suite,setup,seed,actions[],assertions[],timeout,artifactPaths,owner,gate}`. Each report records git SHA, engine/content version, config hash, seed, hardware/OS, actual command/exit, started/finished, counts passed/failed/skipped, logs, captures, invariant differences. Failed screenshots and replay input saved. No test counts fabricated. Tests use disposable isolated worlds, never production save. Keep fixed seeds in CI and random recorded seeds nightly. Pure domain replay compares canonical sorted digest excluding wall time/cosmetic state. Physics not bitwise deterministic; validate outcome tolerances and record authoritative observations. No screenshot or agent opinion substitutes for functional state assertions.

## TEST-01 | Unit and property suites (per change)
| ID | Setup / action | Required assertion |
|---|---|---|
| CORE-01 | invalid types, huge numbers, unknown refs, wrong actor, stale revisions | all reject without mutations; valid typed command commits |
| CORE-02 | same command ID 100x, changed payload same ID | exactly one commit, identical receipt; conflict rejects |
| ECON-01 | 100k seeded random purchases, taxes, pay, loans, refunds | sum debits=credits; cache matches journal; no unauthorized negative or overflow |
| ECON-02 | stock/funds unavailable; partial contract; expiry and cancellation | no unearned payment; escrow released exactly once |
| INV-01 | 100k moves, split/merge, consume/produce, reserve/release | all quantities reconcile per item, lineage/cost sums conserved except declared changes |
| INV-02 | two threads/clients last unit, same pallet and slot | only legal winner, no duplicate stock/title |
| PROD-01 | job start/pause/resume/cancel/complete, output full, utility loss | same escrow, eligible progress only, exactly one output/waste commit |
| PROD-02 | upgrade or remove during active job, repair and offline cap | reject/queue safe transition; no loss/free output |
| CON-01 | valid/invalid snapped placement, support removal, overlapping bounds | correct reason codes, material debit only installed object |
| CON-02 | template 1000 modules, invalid reference/size/cycle, partial cancel | no invalid apply; installed parts remain; refund unused bill |
| NPC-01 | task lease race, wage, owner/worker disconnect, skill | one lease, no double wage/credit, retry safe |
| NPC-02 | aggregate->near->aggregate mid job, expire old lease | same job progress/stock, old epoch rejects |
| NPC-03 | job/lease/purchase/agency handover, concurrent claims | one valid owner/shift; obligations and stock preserved |
| VEH-01 | title/keys, tank capacity, partial fill, cargo transfer | no duplicate title/fuel/cargo; funds match delivery |
| LIFE-01 | equip/appearance/health, repeat treatment, PvP off | authority checks; persistent state; disabled damage rejected |
| LIFE-02 | switch first/third person on foot; enter/drive/exit with cockpit/chase view; obstruct camera against walls | both views preserve movement and interaction authority, remain collision-safe, avoid body/mesh clipping, and restore after reload |
| LAW-01 | role/capability matrix, conflict, scope, duty revoked | unauthorized read/write denied, logs present |
| LAW-02 | allegation alone, duplicate evidence/outcome, correction, appeal | no invalid penalty, exact reversal/refund |
| CAT-01 | all catalog references/units/asset licenses | zero invalid required definitions, no unreviewed content shipped |

Property test generator chooses valid and invalid commands from model of current state, preserves random seed and shrink minimal failing sequence. Do not only test success paths. Invariants checked after every mutation for affected aggregates and global at scenario end. Required core tests 100% pass; coverage starting target ≥85% branch on ledger/stock/permissions/state transitions, not substitute for correctness. No ignored regressions without owner-approved issue, critical suites cannot be waived for release.

## TEST-02 | Economic test matrix
Use actual domain and NPC code, not a second spreadsheet model. Simulated days accelerated by advancing fake clock to next event, physics-free. Seed ECON town, warmup 30 game days; measure days 31–365. Run ≥30 reproducible seeds for baseline and core shocks; for expensive 5-year run ≥5 seeds, expand after profiling. Synthetic player controllers exercise same commands and realistic task output; clearly label player-equivalent simulations, never claim actual humans tested.

| Scenario | Perturbation | Measure / expected recovery |
|---|---|---|
| E0 NPC only | no human 365d | complete service loop, no unexplained stocks/funds, ≥95% essential fulfillment after warmup |
| E1 one entrant | employee or owner in each lawful sector | onboarding reserve honored, existing NPC supply not deleted, entrant path available |
| E2 mixed roles | 2,8,32 player equivalents | output and demand absorbed, vacancies/fallback bounded |
| E3 sudden departure | all players logout, cap expires | rights retained; independent reserve recovers essentials within 7d under ordinary funded conditions |
| E4 competing shops | ten new retailers | prices and demand respond, losers may close, no guaranteed NPC purchase |
| E5 shock | largest farm/factory closed, 50% fuel imports unavailable for 7d | shortage recorded, funded bounded response, return to target within 7d after supply restored |
| E6 insolvency | negative cash flow and missed obligations | no unauthorized overdraft; restructuring, title/leases survive correct transfer |
| E7 public absence | no human police/clinic, agency budget tight | logical NPC service, transparent funding gap, no free funds |
| E8 prolonged | 5 years, join/leave, trade, migration | no mandatory resets, bounded growth/storage, viable new entry |
| E9 policy switch | disable crime, adjust time, reserve budget | stock/escrow reconcile; no essential dependence on optional activity |

Report by essential category and town: requested (incl unmet), fulfilled, denied reason, wait p50/p95, stock days, price index fixed basket, inflation, wage and rent ratios, unemployment, starter vacancy count, household hardship, firm profit/cash survival, debt, regional net flows, treasury runway, reserve utilization, NPC/player fulfilled market share, wealth distribution, entrant payback, interventions/day and costs. Baseline acceptance: essential coverage ≥95% rolling 7 days, ≥95% scheduled critical service availability, essential basket within ±15% over rolling 30 steady days (exclude explicitly labeled shocks), no unexplained currency/material changes, starter job and rental available, no unbounded regional subsidy or unbounded negative budgets. Ordinary entry/exit recovery within 7 days; severe shocks measured after resources restored. At least one competent lawful starter path positive net operating margin after warmup, not all strategies. If target fails, output failure, tune transparent config, rerun all seeds. No hardcode free stock, tax waiver or NPC forced buying to pass. Seed balance parameters in ECON are hypotheses, deliberately not certified.

## TEST-03 | End-to-end functional scenarios
**F01 first business:** two clients and NPCs. A leases lot, orders exact material bill, constructs 8x10 workshop, installs cutter and bench, opens after permit; B buys inputs and delivers, A cuts and assembles, B loads van, drives store/export, settlement to seller. Assert item lineage, balances, taxes, cargo, task progress, ownership and save state. Record screenshots and 30s clips. Re-run with NPC substituting each player. **F02 town participation:** player hires NPC and human, sets schedule/budget, sells shelf stock, NPC customer pays actual wallet, player logs off, aggregate job proceeds within cap, then backup supplies town. **F03 property:** template and custom room, furniture, lease, key access, edit, sale with tenant retained; no stock duplication. **F04 agencies:** citizen opens legitimate shop, routine audit succeeds, correctable fictional permit issue, independent review; separate abstract case, authorized FBI referral and IRS filing notice, appeal refunds erroneous charge. No real criminal instruction. **F05 vehicle/life:** dealership sale, test drive, refuel, cargo, repair, appearance change, clinic service, PvP disabled, reconnect. **F06 role coverage:** per BUS-01..19 test player and NPC operation for each fully playable role, economic buyer/service and asset/animation parity; NPC-only crisis event separate approved exception, not player feature. **F07 persistent world:** all disconnect, time runs while dedicated up, restart, migrate, reconnect and compare state. Every F test has setup snapshot, named actions, expected state/delta and capture; store test code adjacent to domain and include in CI manifest.

## TEST-04 | Network, adversarial and persistence
Run packaged LAN 2 devices with Internet disconnected, solo, listen, dedicated and online path only after auth approval. 8 clients network emulation RTT 0,50,100,200 ms, loss 0,1,3%; repeat simultaneous checkout/build/task/seat claims, retry/reorder and disconnect during command. Gate p95 ack <250ms at 100ms RTT normal workload, no duplicate or leaked state. Fuzz malformed/oversized/negative/unknown command fields, auth/session spoof and scope, invalid physical context, role misuse; do not expose real systems, test local fixtures. Ensure server never grants client direct mutation. Crash injection at each atomic step of checkout, ledger, job completion, construction, sale and outcome; kill after commit before ack; compare durable journal/receipt, restore backup, verify checksums, migrate old save copy, simulated disk full fail closed. Target normal crash RPO zero acknowledged economic commits under healthy storage, restore measured per DB. No claim about power loss until storage configuration verified. Dedicated 24h soak 0 and 8 clients, workload scripts, reconnect, NPC and machine jobs, backup concurrent, p95 server tick ≤33.3ms, report memory trend and CPU/DB backlog, no critical crash/corruption. 2h human multiplayer session required before release; no severe gameplay blocker.

## TEST-05 | Visual, feel and performance rubric
Use ART fixed camera captures actual engine output. Hard reject: missing required asset/material, major clipping/T-pose, broken camera, inaccessible functional object, unreadable UI, failing critical functional test, license unresolved. Review graphics 25%, gameplay correctness 25%, gameplay feel 15%, animation/audio 10%, UI/accessibility 10%, performance 10%, stability 5%. Score each 0–10 with evidence and reviewer; target ≥85/100 after hard gates, human confirms subjective categories. No self-score by implementing agent as sole evidence. Perf reference High native 1440p RTX 5080-class p50 ≤16.7ms, p95 ≤25ms initial district after warmup; record GPU, CPU, driver, preset, resolution, upscaling, frame generation off for native measure. Measure lower preset separately; p95 hitch, memory, network, server frame and DB commit. Record known bottlenecks, do not mislabel synthetic extrapolation as benchmark. Gameplay human acceptance: controls responsive, consistent interactions, recognizable distinct businesses, no tedious identical minigames, co-op tasks complementary, economy decisions meaningful. Three first-time testers minimum proposed; collect actual results, iterate.

## TEST-06 | CI and release
Per PR build changed modules + unit/property + targeted integration + content validation; nightly 30-seed economics subset, network smoke, visual regression; weekly long-run economics and packaged multiplayer soak; before release full matrix and migration/backup drill. Test reports stored with artifact hashes; required gate IDs traceable to roadmap. If tools unavailable mark NOT RUN with blocker, not pass. Any failure in financial/inventory/permissions/persistence critical, block merge/release. Waivers only noncritical documented with owner, rationale, expiry. No public release until public moderation/security and content review complete.

Current automation: `Scripts/test_cpp_core.sh` configures, builds, and runs the pure C++ CTest suite; `.github/workflows/county-sim-core.yml` runs that suite on pushes and pull requests. `Scripts/test_unreal_automation.sh` builds/runs six current Unreal regressions locally in the UE 5.9 editor, including a settings test for FPS caps through 240 and VSync mapping. This CI job does not compile or test Unreal targets. `Scripts/package_windows.ps1` builds, cooks, stages, and archives the Windows Shipping game; packaging is a local verification path and is not yet a CI gate. The larger property, simulated gameplay, functional route driving, multiplayer, persistence, and performance gates in this document remain planned and must be reported NOT RUN until their harnesses and evidence exist.
