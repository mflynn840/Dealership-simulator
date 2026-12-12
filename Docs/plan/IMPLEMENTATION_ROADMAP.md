---
noteId: "a1178a70f5e011f1a30b47a8b5ed7f95"
tags: []

---

# Implementation roadmap and work packages
v0.3 | Owns sequencing, dependencies and release gates | Depends on all specs


> **Cross-cutting camera requirement:** The playable character must support switching at runtime between first-person and third-person views while on foot. This applies across all gameplay domains; vehicle camera modes are separate. See `PLAYER_LIFE_DESIGN.md` LIFE-02 for behavior and `TESTING_SPECIFICATION.md` LIFE-02 for acceptance checks.

> **Production architecture guardrail:** Assign behavior to the correct Unreal Gameplay Framework class and small, reusable Actor Components. Decouple with interfaces, delegates, and scoped subsystems; separate data from logic; organize assets by feature; keep Character and Level Blueprints small. Follow [CORE_ARCHITECTURE.md](CORE_ARCHITECTURE.md) and [TESTING_SPECIFICATION.md](TESTING_SPECIFICATION.md).

## ROAD-00 | Build order and scope
No time estimate without measured engineering throughput. Milestones are vertical end-to-end gates, not dates. Every package has a responsible owner, review, automated evidence, and changed files. Work in small PRs; do not assign an agent 'make the whole game'. Pin version/config at M0. Track feature status Planned -> Specified -> Implemented -> Tested -> Playtested -> Polished -> Released. NPC logical capacity is not player gameplay completion. Start with private LAN/co-op, small district, one production chain. Huge county and 19 polished roles are long-term scope. The master GDD remains intact; this roadmap chooses staged implementation to avoid fragile gameplay.

| Package | Dependencies | Concrete deliverable / gate |
|---|---|---|
| M0-A Engine setup | none | Pin Unreal Engine 5.9; install and verify the native Linux editor in WSL2, its C++ toolchain, project license terms, and Linux server target |
| M0-B Repository / CI | A | Git LFS for binary assets or chosen Perforce, locks, worktrees, reproducible build wrappers, isolated test worlds, report schema |
| M0-C Agent harness | A,B | verified local editor automation, screenshot/clip capture, asset validation, scoped agent tools, 2-client launch, no invented API |
| M0-D Pure sim contracts | B | CORE types, fake clock, RNG, command bus, in-memory store, basic error/receipt tests |
| M0-E Persistent store | D | SQLite schema, journal, receipts, migrations, backups, crash injection, DB gate |
| M1-A Character / interaction | A,D | first-/third-person on-foot movement with runtime camera switching, item target prompt, carry proxy, server input validation, UI/error flow |
| M1-B Networking | A,E,M1-A | LAN dedicated and listen, account/session, two clients, reconnect and replication, NET smoke |
| M1-C World / land | E,M1-B | 1 district, roads/parcels, deed/lease, map, persistent cells, time and seed loader |
| M1-D Construction | C,M1-A | 12 structural shapes, custom placement, template apply, bills, collision/support, access and utility graph |
| M1-E Registry / assets | M0-C,M1-D | data definition validator, asset catalog, preview meshes, initial building kit, 15 functional stations marked by status |
| M2-A Ledger / market | M0-E,M1-E | wallets, escrow, posting, quotes, tax, contracts, transfer, property transactions, ECON/INV tests |
| M2-B Inventory / production | M2-A,M1-D | containers, lots, reservations, cutter/bench recipes, power/wear, queue, cancel/recovery |
| M2-C NPC economy | M2-A,B | logical households and 92 shift seed, actual buyer demand, service placeholders, regional boundary, headless CLI and metrics |
| M2-D Employees / handover | M2-C | task leases, payroll, job/startup/purchase/lease/agency transition, offline caps and controller |
| M2-E Vehicle / shipment | M2-B,M1-B | van, keys, cargo, driving, fuel/pump, route, pickup/delivery, damage/repair stub |
| M2-F First lawful loop | M2-D,E,M1-E | retailer, factory, builder/landlord, gas service, funded orders, first sale F01/F02, NPC baseline E0 passed |
| M3-A Agency core | M2-F | appointments, dispatch, local police, permits, case evidence, independent review, audit and appeal |
| M3-B Fictional scenarios | M3-A | opt-in abstract contraband/token and theft challenge; NPC authored crisis response optional, no player antagonist baseline |
| M3-C Personal life | M1-A,M2-F | avatar customization, equipment, housing, health/clinic logical, policy-gated abstract combat, F05 |
| M3-D Three-role slice | M3-A,B,C | 2–4 humans/NPC replacements complete lawful business, optional abstract scenario, audit, case and correction; F04 |
| M4-A Persistent host | M3-D | unattended Linux server, logical jobs, 24h soak, backup/restart/reconnect and migration, DB/NET full gates |
| M4-B Economic stability | M2-D,M4-A | E0–E9, 30-seed baseline/shocks, 5-year runs, explicit balance calibration, no unexplained money/stock |
| M5-A Art / interaction polish | M3-D | reference scenes in both on-foot camera modes and both vehicle views, curated assets, responsive animation/audio, visual gates, performance capture |
| M5-B UX / accessibility | M5-A,M4-A | onboarding, business/agency UI, controller, prompts, accessibility, human playtest |
| M5-C Private release | M4-B,M5-B | packaged clients/server, actual LAN demo, installer/readme, known issues, all critical tests pass |
| M6-A Business expansion | M5-C | restaurant, farm, dealer, full gas, laundromat, arcade, real estate, clinic one at a time with parity gate |
| M6-B Specialized agencies | M6-A as needed,M3-A | distinct fictional FBI and IRS workflows, agency staffing and budgets; full case/filing tests |
| M6-C Content/world expansion | M6-A | additional materials, products, machinery, templates, vehicles, towns, import/export routes, migration |
| M6-D Scalability/public | M6-C | 32+ concurrency measured, stronger secure auth, moderation, policy/content review, no reset |

## ROAD-01 | First implementation sprint (dependency ordered, not time-boxed)
1. Initialize repo, place pack under Docs, root AGENTS copy or reference, record engine/build ADR and license constraints. 2. Implement pure canonical types, command envelope, deterministic scheduler, in-memory store, 5 unit tests for money/qty/dedup/revisions/clock. 3. Implement SQLite adapter and a single transfer command; inject crash before/after commit and replay. 4. Build editor/client/server, launch 2 clients on local map, interact with one persistent object. 5. Implement container transfer and atomic checkout with two clients last unit. 6. Add headless NPC households and one retailer buying from explicit supplier; run 30 days and reconcile. 7. Build one valid structural module and one template with materials. 8. Add cutter/workbench chain and transport. 9. Expand seed town and test coverage before additional business gameplay. 10. Only after core gameplay stable, add public service and fictional scenarios. This is a sequence, not permission to skip requirements or report complete when docs generated.

## ROAD-02 | Agent work decomposition
Lead architect owns shared contracts and ADRs, integration branch and review. Economy agent owns ledger/market/NPC balance but not private alternate inventory. Gameplay agent owns interaction/character/vehicles, construction agent owns graph and build UI, production agent owns machines/stock, NPC agent owns tasks/buyers, network/persistence agent owns server/store adapter, art agent owns asset imports and camera captures, QA agent writes independent negative tests and playtest harness, reviewer evaluates change against specs. Small team can reuse model instances sequentially. One owner per file/module and binary asset lock. Interface changes require architecture review; cross-domain PR uses versioned schema and migration. Do not parallelize on same schema or same map asset. Prioritize critical invariants before aesthetic expansion; art graybox and asset research can parallelize without committing incompatible data.

## ROAD-03 | Requirements trace and definition of done
Each issue has `REQ-ID`, source doc section, acceptance IDs, assumptions, affected modules, dependencies, data migration, test fixtures and visual evidence if relevant. E.g. BUS-07 factory requires PROD-01/02, INV-01/02, ECON-01/02, CON-01 and F01; cannot mark done without NPC variant and state save. Business status table maintained as machine-readable progress file, fields `roleId,logical,playerInteractive,polished,tests,knownBlockers,version`. M6 requires every requested lawful and public-service role full parity; optional fictional crime roles respect server policy, crisis NPC-only exception disclosed. No scheduled wipe test includes old save upgrade. All critical acceptance gates actual passing reports; release package includes build version, server config, instructions, known limitations, backups and asset licenses. Performance numbers measured, not estimates. Human approves gameplay feel/art and significant policy decisions.

## ROAD-04 | Decisions to obtain before scaling
Engine exact version/plugin choice, asset sourcing budget/licensing, starter balance and economic policies, starter town size and exact game geography, host OS/auth/security, default online PvP and offline caps, game content rating, scope of fictional criminal roles, NPC-only crisis exception, death/detention consequences, whether to permit mod scripts, monetization, public moderation/privacy, minimum spec and server capacity. Baseline choices in README are provisional so implementation can start without silent divergence; owner must approve changes before public release. No promise of full autonomous AAA production, unlimited worlds, or stable economy without testing.
