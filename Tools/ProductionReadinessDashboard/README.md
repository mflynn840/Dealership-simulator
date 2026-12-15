# Production Readiness Dashboard

This local dashboard helps the owner and reviewers execute `Docs/plan/PRODUCTION_READINESS_MASTER_CHECKLIST.md` without losing evidence, blockers, human art/audio approvals, or atomic task context. Its browser test harness is a development-only dependency; the dashboard itself remains static HTML/CSS/JavaScript with no shipped runtime dependency.

## Run locally

1. Open `Tools/ProductionReadinessDashboard/index.html` in a modern browser.
2. Choose **Load master checklist** and select `Docs/plan/PRODUCTION_READINESS_MASTER_CHECKLIST.md`.
3. Select a work package; record owner, source revision, evidence-manifest path, exact blockers, reviewer names, verdicts, and review notes.
4. Mark a task only after its real source/test/evidence work is done. The dashboard prevents package `Complete` status without all forty tasks, an evidence path, and passing required human review.
5. Export review state regularly. Store the JSON export in the owner-approved evidence location or import it later on the same/another machine.

## Browser Harness

The checked-in Playwright harness launches the system Chrome binary against a private local static server and validates the real dashboard UI using the canonical 250-package/10,000-task checklist. It covers Markdown loading, counts, forty-task package rendering, task completion, evidence gating, mandatory human art/audio approvals for player-facing work, filtering, review-state export, and local-storage resume behavior.

```bash
npm install --ignore-scripts
npm run test:dashboard
```

The harness expects Google Chrome at `/usr/bin/google-chrome`. Set `PLAYWRIGHT_CHROME_PATH` to a compatible Chrome/Chromium executable when that path differs. It does not launch Unreal, contact external services, upload project data, or test gameplay; Unreal/Windows playback evidence remains governed by `Docs/engineering/GAMEPLAY_EVIDENCE_PROTOCOL.md`.

## Agent Pickup and Finish Workflow

1. Read `PROMPT.md`, root `AGENTS.md`, `Docs/plan/PRODUCT_DECISIONS.md`, and the master checklist before touching a package.
2. Start with `A001` until the Windows Editor opens the county map on three cold launches with the required automated map-smoke video and reviewed frames. Do not feature-hop around this blocker.
3. Load the checklist into the dashboard, select the first unblocked package, assign an owner, and record source revision, evidence path, blockers, and reviewer verdicts as work progresses.
4. Work each of the package's forty tasks in order. Finish implementation, tests, Windows gameplay footage, human review, documentation, and evidence before marking a task/package complete.
5. If a task is externally blocked, set the dashboard status to `Blocked`, record the exact blocker and smallest safe recovery action, preserve a rollback point, and continue the next independent unblocked work package only when the dependency order permits it.
6. Resume after any handoff by importing the latest exported state, reloading the canonical Markdown checklist, reviewing the selected package evidence and blocker notes, and choosing the next unchecked task. Markdown/source evidence is authoritative if it conflicts with the dashboard export.
7. Finish the game only when all applicable 10,000 tasks and release gates pass, every player-facing feature has the required evidence/human review, all 19 roles and the full county are accepted, and the release go/no-go record has no unowned blocker.

## What the dashboard does not do

- It does not edit the Markdown checklist, source code, Unreal assets, or evidence archive.
- It does not launch Unreal, play tests, capture video, inspect content, or replace human approval.
- It does not send files to a server; parsing and state storage use the local browser. Do not place secrets, personal information, raw consent forms, or private media paths in fields that will be exported/shared.

## Required process

Use `Docs/engineering/GAMEPLAY_EVIDENCE_PROTOCOL.md` for video and review evidence, the schemas in `Docs/engineering/quality_registers/` for quality coverage, and `PROMPT.md` for execution handoff to an agent. The Windows Editor `No scene loaded` recovery package `A001` remains the first gate.
