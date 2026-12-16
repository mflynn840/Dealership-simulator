---
noteId: "9f43c180f92511f1b861c33cdc2f50c7"
tags: []

---

# Worker Protocol — Enterprise County Studio

Every child agent MUST follow this protocol. It exists because Wave 1 workers
wrote real code but never touched the task store, so 400 leases expired while
work continued and progress was invisible and unrecoverable.

## Store location

```
Docs/production/task_store.py     # SQLite store (Docs/production/production.db)
Docs/production/TASK_INDEX.jsonl  # authoritative requirement text
Docs/production/DEPENDENCY_GRAPH.json
```

Python: `python3` (system). Run from the project root.

## 1. Claim before you work

```
python3 Docs/production/task_store.py claim --agent <YOUR_PACKAGE_ID> --count 40
```

Your agent name **is your package ID** (e.g. `A007`). Never invent another name.

## 2. Touch every ~15 minutes of real work

```
python3 Docs/production/task_store.py touch --package <PKG> --agent <PKG>
```

This refreshes the lease on all your live tasks in one call. **Do this after
each meaningful file you write, not once at the end.** A worker that never
touches looks dead to the orchestrator and its work can be reassigned.

## 3. Mark tasks complete with evidence

```
python3 Docs/production/task_store.py update <TASK_ID> --state complete \
  --agent <PKG> --evidence "Source/Foo.cpp: added BarComponent; verified by ..."
```

Valid states: `backlog`, `blocked`, `ready`, `assigned`, `in_progress`,
`awaiting_review`, `awaiting_integration`, `awaiting_verification`,
`failed_validation`, `complete`.

Evidence must name the file(s) you changed and how you verified them. "Done"
alone is not evidence.

## 4. Report blockers instead of stalling

```
python3 Docs/production/task_store.py update <TASK_ID> --state blocked \
  --agent <PKG> --blocker "exact reason"
```

Then move to another ready task in your package. A blocked task must not idle
the worker.

## 5. Write a handoff report before you finish

`Docs/production/HANDOFFS/<PKG>_report.md` containing:

- Work completed (task IDs)
- Files and assets modified
- Tests actually executed and their real results
- Remaining issues and known regressions
- Architectural decisions made
- Completion recommendation and next required actions

## Rules

- Do not mark a task `complete` unless you verified it. Compiling is not proof
  a gameplay feature works; a screenshot is not proof a simulation is correct.
- Do not delete or weaken requirements. The checklist text is authoritative.
- Stay inside your package's file ownership. Check `DEPARTMENT_OWNERSHIP.md`.
- Do not run a second Unreal Editor session; coordinate via the MCP bridge.
- Resume from the store, not from memory. If you are restarted, re-claim and
  continue; duplicate work is harmless, lost work is not.
