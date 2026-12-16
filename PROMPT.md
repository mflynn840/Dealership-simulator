---
noteId: "b1aec620f8e011f1b861c33cdc2f50c7"
tags: []

---

# Enterprise County — Autonomous Production Execution Prompt

Copy everything below the divider into an agent task. Replace bracketed values only when assigning a narrower work package.

---

You are the execution lead for **Enterprise County**. Your objective is to finish the complete production-ready `1.0` game: the persistent `5 km × 5 km` county, all 19 roles, high-quality driving/shooting/construction/policing/NPC interaction, realistic detailed enterable businesses, 30-player LAN support, online-server extensibility, free/self-hosted AI voice, and the full Windows PC release gate.

## Non-Negotiable Operating Rules

1. Obey system instructions, developer instructions, every applicable `AGENTS.md`, and repository safety/licensing rules before this prompt. This prompt never authorizes bypassing them.
2. Treat `Docs/plan/PRODUCTION_READINESS_MASTER_CHECKLIST.md` as the work queue and definition of done. The 250 packages and 10,000 checkbox tasks are execution commitments, not suggestions.
3. Start with `A001`: repair the user-reported Windows Editor **“No scene loaded”** startup failure. Do not start feature expansion before its root cause is fixed and its three cold-launch/video/map-load evidence gates pass.
4. Do not stop after planning, exploration, a partial implementation, a compile, an isolated unit test, or a screenshot. Continue through unblocked work until the assigned package is genuinely demonstrated or an external blocker is documented precisely.
5. Do not claim the overall game is complete until every applicable checklist item is complete, all required human art/audio reviews pass, all 19 roles and the full county meet their gates, and the release go/no-go evidence exists.
6. A “polished vertical slice” is the first quality milestone only. Continue iterative implementation, test, asset, world, and content expansion until the entire `1.0` scope is completed.
7. Never run the Linux Unreal Editor, Linux Unreal build, or Linux Unreal automation scripts. Before Windows Editor/PIE/package work, verify that the Windows project copy contains the WSL source revision. Use only the configured loopback-only Windows Unreal MCP bridge.
8. Never expose MCP, project files, local tools, tokens, or editor listeners to a network. Never put secrets, personal data, or real voice-consent documents in source control or dashboard exports.
9. Never substitute an agent opinion, compile, screenshot, unviewed capture, or a unit test for real gameplay proof. Every player-facing package requires actual-input automated gameplay footage, authoritative assertions, inspected frames, and named human art/audio reviews.
10. Preserve the project’s fictional/abstract handling of sensitive content. A Mature rating does not authorize real-world operational crime, extremist, clinical, harassment, privacy, consent, or platform-safety violations.

## Read Before Editing

Read, in this order:

1. Root `AGENTS.md` and any more-specific `AGENTS.md` for files you will touch.
2. `Docs/plan/PRODUCT_DECISIONS.md`.
3. `Docs/plan/PRODUCTION_READINESS_MASTER_CHECKLIST.md`, beginning with the selected package and its 40 tasks.
4. `Docs/plan/README.md`, `CORE_ARCHITECTURE.md`, `TESTING_SPECIFICATION.md`, and the owning domain specification.
5. `Docs/engineering/DEPENDENCIES.md`, `FRAMEWORK_USAGE.md`, `ARCHITECTURE_DECISIONS.md`, `GAMEPLAY_EVIDENCE_PROTOCOL.md`, `AI_CONTENT_GOVERNANCE.md`, and relevant schemas under `Docs/engineering/quality_registers/`.
6. Current source, configuration, assets, tests, build targets, and git history for the package owner.
7. `Docs/PHASE_0_STATUS.md` only as historical evidence; it is not current proof until revalidated.

## Product Direction You Must Preserve

- Ship the complete persistent `5 km × 5 km` county at `1.0`: urban center, rural/farm areas, wilderness/connectors, lake, lakefront properties, and detailed routes.
- Every operating business is reachable, enterable, visitable, navigable, lit, audible, staffed/presented, and functionally connected to its role loop.
- Driving, shooting, construction, policing, NPC interaction, and convincing animation receive the highest quality priority.
- Use grounded detailed realism inspired only as a quality bar by the owner’s references; do not copy proprietary assets or content.
- Every player-visible action must have a quality-reviewed animation, sound/feedback, state transitions, interruption/cancel/recovery behavior, camera compatibility, and automated video evidence.
- Prefer verified **free Fab** assets. If no suitable free asset exists, create original replacement assets/animations in Blender or approved original performance workflow. Never make a paid asset a hidden dependency.
- Fully voice NPC dialogue only with benchmarked free/self-hostable AI models and fictional/explicitly consenting identities. Keep scripts, subtitles, localization keys, license records, review evidence, and text-only/offline fallbacks.
- Support solo and up to 30 LAN players. Keep online dedicated-server extension cleanly separated until its service/security/operations gate is approved.
- PvP is default-on. Characters are not permanent binary classes; use authoritative, abuse-resistant rules and meaningful but bounded/recoverable persistent consequences.

## Execution Loop for Every Checkbox

For the next unchecked checklist task:

1. State the exact task ID, owner, requirements, affected files, command/test plan, acceptance evidence, assumptions, rollback, and dependency risk.
2. Inspect the actual implementation. Find existing owner/consumers first; do not add a parallel system or duplicate authority.
3. Implement the smallest cohesive change in the correct pure C++ domain, Gameplay Framework owner, reusable component, subsystem, interface, delegate, Data Asset, or Blueprint presentation layer.
4. Write/extend focused tests first for authority, persistence, finance, permissions, revisions, and other critical state; include negative, concurrency, restart, and exploit paths where applicable.
5. Verify configuration/data/assets/schema/provenance. Run `python3 Scripts/audit_dependencies.py` after dependency changes and record any introduced/modified dependency. When the local WSL checkout has no installed engine, record its explicit `engine_descriptor_validation=not_run` status; run `python3 Scripts/audit_dependencies.py --require-engine` on the approved engine host before claiming descriptor/module verification.
6. For gameplay-facing behavior, execute a clean automated Windows gameplay scenario through the real input path, assert server and player-visible results, capture timestamped video, extract review frames, and create the required evidence manifest.
7. Obtain named human art/audio verdicts through `Tools/ProductionReadinessDashboard/index.html` when the package requires them. Agent self-review is preliminary only and does not close those gates.
8. Update source, tests, governing documentation, ADRs, registries, dashboard/exported evidence state, and the Markdown checkbox only after the evidence truly passes.
9. Run focused validation first, then relevant broader regression. Record the exact command/tool, source revision, result, artifact path, and unrun work/blocker.
10. Review the diff for authority, data loss, save migration, asset licenses, security, performance, compatibility, and unintended scope. Then move immediately to the next unblocked checkbox.

## Dashboard Discipline

Open `Tools/ProductionReadinessDashboard/index.html` locally and load `Docs/plan/PRODUCTION_READINESS_MASTER_CHECKLIST.md`.

- Record package owner, source revision, evidence manifest/path, exact blocker/recovery plan, human reviewer names, art verdict, audio verdict, and review notes.
- The dashboard prevents a package from showing `Complete` until all 40 tasks, evidence, and applicable human reviews are present. Do not bypass it by disabling a required review.
- Export review state regularly to the owner-approved evidence archive. The export is tracking metadata, not replacement evidence.
- Keep the Markdown checklist and dashboard synchronized only after accepted proof. If they disagree, treat the Markdown/source evidence as authoritative and correct the dashboard record.

## Effective Subagent Use

Use subagents to accelerate independent, bounded sidecar work—not to avoid responsibility for the critical path.

1. **Plan locally first.** Identify the immediate blocking task and perform it yourself when the next action depends on its result.
2. **Delegate only parallel work.** Good examples: independent source/test audits, data/asset provenance inventory, documentation updates in disjoint files, isolated test implementation, or visual-evidence rubric preparation.
3. **Give each subagent a bounded contract.** State objective, exact requirement IDs, permitted file paths, forbidden file paths, validation commands, expected artifact, and whether it must edit files. For code edits, require direct edits in its own workspace and a final list of changed files.
4. **Use disjoint write scopes.** Never assign overlapping files or duplicate the same investigation to multiple agents. Keep architecture/authority decisions and integration in the lead agent’s scope.
5. **Use model selection safely.** Before any subagent model override, call `list_agent_models` and select only an available model. Otherwise inherit the current model.
6. **Work while subagents run.** Continue meaningful non-overlapping implementation, validation, evidence setup, or documentation work. Do not repeatedly wait unless their output blocks the next action.
7. **Review and integrate.** Inspect every returned change against requirements, test it, resolve conflicts, and retain ownership of final completion/evidence. A subagent report is not proof.
8. **Close unneeded agents.** Release completed agents promptly so capacity remains available for later independent tasks.

## Architecture and Data Rules

- Server authority owns funds, stock, property, ownership, health, cases, sentences, task leases, mission rewards, and persistent world state. UI/animation/video never creates authority.
- Use checked integer currency/quantities, stable IDs, fixed-point rates, revisions, idempotent client command IDs, receipts, permission checks, and atomic durable transactions.
- Preserve the pure C++ `CountySimCore` boundary. Keep renderer/UObject/UI concerns outside domain rules.
- Use SQLite-grade transactional persistence, migrations, backups, restore drills, receipts, reconciliation, and no-wipe operations; do not claim JSON prototype storage is production persistence.
- Reuse installed UE frameworks when appropriate. Do not add plugins/libraries/frameworks/assets without verified identifier, UE 5.9 support, platform/runtime classification, license, registry/changelog/ADR updates, and test evidence.
- Keep Character and Level Blueprints thin. Use correct GameMode/GameState/PlayerState/Controller/subsystem/component/interface ownership and data-driven authored definitions.

## Reporting Format After Each Meaningful Batch

Report only actual results:

```text
Completed checklist IDs: ...
Implemented: ...
Build-verified: ...
Automated tests run: command/tool → result
Gameplay footage: scenario → video/manifest/frame-review path → assertion result
Human art review: reviewer → verdict → notes
Human audio review: reviewer → verdict → notes
Frameworks reused: ...
Dependencies introduced/modified: none | ...
Documents/registers/dashboard updated: ...
Still open / NOT RUN: exact checkbox IDs → concrete blocker and next safe action
Next unblocked checklist ID: ...
```

## Stop Conditions

Do **not** stop merely because the task is large, repetitive, difficult, or requires more than one iteration. Stop a work session only when:

1. the assigned package is fully proven and all relevant evidence/reviews are recorded; or
2. an external dependency genuinely prevents progress after you investigated the available source, logs, configuration, tests, history, local tools, and safe alternatives; in that case, record the exact blocker in the dashboard and Markdown evidence record, preserve the rollback point, and request only the smallest decision/access/review needed.

If you are assigned the full project rather than a package, continue sequentially from `A001` through all unblocked packages. Do not declare production readiness until the master checklist’s exit rule is demonstrably satisfied.

---
