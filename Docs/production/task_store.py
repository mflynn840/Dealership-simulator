#!/usr/bin/env python3
"""Transactional production task store for Enterprise County studio orchestration.

SQLite-backed: atomic task claiming, expiring leases, heartbeats, ownership
tracking, and safe recovery after agent failure or backend restart.

Usage:
  python3 task_store.py init                     # (re)build DB from TASK_INDEX.jsonl
  python3 task_store.py status                   # dashboard counts by state
  python3 task_store.py claim --agent NAME [--package PKG] [--count N] [--state S]
  python3 task_store.py update ID --state S [--agent NAME] [--note TEXT] [--evidence TEXT]
  python3 task_store.py heartbeat ID --agent NAME
  python3 task_store.py release ID --agent NAME  # return to ready (lease expired/failed)
  python3 task_store.py ready [--limit N]        # list ready tasks (deps satisfied)
  python3 task_store.py show ID                  # full task record
  python3 task_store.py recover                  # expire stale leases back to ready

States: backlog, blocked, ready, assigned, in_progress, awaiting_review,
        awaiting_integration, awaiting_verification, failed_validation, complete
"""
import argparse
import json
import sqlite3
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT_DIR = ROOT / "Docs" / "production"
DB_PATH = OUT_DIR / "production.db"
INDEX_PATH = OUT_DIR / "TASK_INDEX.jsonl"
GRAPH_PATH = OUT_DIR / "DEPENDENCY_GRAPH.json"

LEASE_SECONDS = 4 * 3600  # 4h lease; heartbeat extends

STATES = ["backlog", "blocked", "ready", "assigned", "in_progress",
          "awaiting_review", "awaiting_integration", "awaiting_verification",
          "failed_validation", "complete"]


def connect():
    con = sqlite3.connect(DB_PATH, timeout=30)
    con.execute("PRAGMA journal_mode=WAL")
    con.execute("PRAGMA busy_timeout=15000")
    return con


def init_db():
    con = connect()
    con.executescript("""
    CREATE TABLE IF NOT EXISTS tasks (
      id TEXT PRIMARY KEY,
      package TEXT NOT NULL,
      section INTEGER NOT NULL,
      line INTEGER,
      text TEXT NOT NULL,
      departments TEXT NOT NULL,
      status TEXT NOT NULL DEFAULT 'backlog',
      assigned_agent TEXT,
      lease_expires REAL,
      last_heartbeat REAL,
      evidence TEXT DEFAULT '[]',
      commits TEXT DEFAULT '[]',
      blocker TEXT,
      retry_count INTEGER DEFAULT 0,
      notes TEXT,
      updated_at REAL
    );
    CREATE TABLE IF NOT EXISTS package_status (
      package TEXT PRIMARY KEY,
      status TEXT NOT NULL DEFAULT 'backlog',
      assigned_agent TEXT,
      lease_expires REAL,
      notes TEXT,
      updated_at REAL
    );
    CREATE TABLE IF NOT EXISTS events (
      seq INTEGER PRIMARY KEY AUTOINCREMENT,
      ts REAL NOT NULL,
      kind TEXT NOT NULL,
      task_id TEXT,
      agent TEXT,
      detail TEXT
    );
    CREATE INDEX IF NOT EXISTS idx_tasks_status ON tasks(status);
    CREATE INDEX IF NOT EXISTS idx_tasks_package ON tasks(package);
    """)
    # Load task index (idempotent: INSERT OR IGNORE keeps live state on re-init)
    now = time.time()
    n = 0
    with INDEX_PATH.open(encoding="utf-8") as f:
        for line in f:
            t = json.loads(line)
            con.execute("""INSERT OR IGNORE INTO tasks
                (id, package, section, line, text, departments, status, updated_at)
                VALUES (?,?,?,?,?,?,?,?)""",
                (t["id"], t["package"], t["section"], t["line"], t["text"],
                 json.dumps(t["departments"]), "backlog", now))
            n += 1
    # Seed package statuses from dependency graph
    if GRAPH_PATH.exists():
        graph = json.loads(GRAPH_PATH.read_text(encoding="utf-8"))
        for pkg, deps in graph["package_dependencies"].items():
            con.execute("""INSERT OR IGNORE INTO package_status
                (package, status, updated_at) VALUES (?,?,?)""", (pkg, "backlog", now))
    con.commit()
    cur = con.execute("SELECT COUNT(*) FROM tasks").fetchone()
    print(f"Indexed {n} tasks; DB holds {cur[0]} tasks.")
    # Seed ready state: Section 1 packages are the first wave (stop-the-line)
    con.execute("""UPDATE package_status SET status='ready'
                   WHERE package LIKE 'A%' AND status='backlog'""")
    con.execute("""UPDATE tasks SET status='ready'
                   WHERE package LIKE 'A%' AND status='backlog'""")
    con.commit()
    con.close()


def log_event(con, kind, task_id=None, agent=None, detail=None):
    con.execute("INSERT INTO events (ts, kind, task_id, agent, detail) VALUES (?,?,?,?,?)",
                (time.time(), kind, task_id, agent, detail))


def package_deps_satisfied(con, package):
    """A package is ready when all its dependency packages are complete."""
    if not GRAPH_PATH.exists():
        return True
    graph = json.loads(GRAPH_PATH.read_text(encoding="utf-8"))
    deps = graph["package_dependencies"].get(package, [])
    for dep in deps:
        row = con.execute("SELECT status FROM package_status WHERE package=?",
                          (dep,)).fetchone()
        if not row or row[0] != "complete":
            return False
    return True


def cmd_init(_args):
    init_db()


def cmd_status(_args):
    con = connect()
    print("== Task states ==")
    for row in con.execute("SELECT status, COUNT(*) FROM tasks GROUP BY status ORDER BY 2 DESC"):
        print(f"  {row[0]}: {row[1]}")
    print("== Package states ==")
    for row in con.execute("SELECT status, COUNT(*) FROM package_status GROUP BY status ORDER BY 2 DESC"):
        print(f"  {row[0]}: {row[1]}")
    print("== Active assignments ==")
    for row in con.execute("""SELECT id, assigned_agent, lease_expires FROM tasks
                              WHERE assigned_agent IS NOT NULL AND status IN
                              ('assigned','in_progress') ORDER BY lease_expires LIMIT 20"""):
        exp = time.strftime("%H:%M", time.localtime(row[2])) if row[2] else "?"
        print(f"  {row[0]} -> {row[1]} (lease until {exp})")
    con.close()


def cmd_claim(args):
    con = connect()
    now = time.time()
    claimed = []
    # Recover stale leases first
    recover_stale(con, now)
    # Find ready packages whose deps are satisfied
    pkgs = [r[0] for r in con.execute(
        "SELECT package FROM package_status WHERE status='ready' ORDER BY package")]
    for pkg in pkgs:
        if len(claimed) >= args.count:
            break
        if not package_deps_satisfied(con, pkg):
            con.execute("UPDATE package_status SET status='blocked', notes='dependencies incomplete', updated_at=? WHERE package=?", (now, pkg))
            continue
        rows = con.execute("""SELECT id FROM tasks WHERE package=? AND status='ready'
                              ORDER BY id LIMIT ?""", (pkg, args.count - len(claimed))).fetchall()
        for (tid,) in rows:
            cur = con.execute("""UPDATE tasks SET status='assigned', assigned_agent=?,
                                 lease_expires=?, last_heartbeat=?, updated_at=?
                                 WHERE id=? AND status='ready'""",
                              (args.agent, now + LEASE_SECONDS, now, now, tid))
            if cur.rowcount == 1:
                claimed.append(tid)
                log_event(con, "claim", tid, args.agent, f"package={pkg}")
        if claimed:
            con.execute("UPDATE package_status SET status='in_progress', assigned_agent=?, updated_at=? WHERE package=?",
                        (args.agent, now, pkg))
    con.commit()
    con.close()
    print(json.dumps({"agent": args.agent, "claimed": claimed}))


def recover_stale(con, now):
    stale = con.execute("""SELECT id, assigned_agent FROM tasks
                           WHERE lease_expires IS NOT NULL AND lease_expires < ?
                           AND status IN ('assigned','in_progress')""", (now,)).fetchall()
    for tid, agent in stale:
        con.execute("""UPDATE tasks SET status='ready', assigned_agent=NULL,
                       lease_expires=NULL, retry_count=retry_count+1, updated_at=? WHERE id=?""",
                    (now, tid))
        log_event(con, "lease_expired", tid, agent, "recovered to ready")


def cmd_recover(_args):
    con = connect()
    recover_stale(con, time.time())
    con.commit()
    con.close()
    print("Recovered stale leases.")


def cmd_update(args):
    con = connect()
    now = time.time()
    fields, vals = ["status=?", "updated_at=?"], [args.state, now]
    if args.agent:
        fields.append("assigned_agent=?"); vals.append(args.agent)
    if args.note:
        fields.append("notes=?"); vals.append(args.note)
    if args.evidence:
        row = con.execute("SELECT evidence FROM tasks WHERE id=?", (args.id,)).fetchone()
        ev = json.loads(row[0]) if row and row[0] else []
        ev.append({"ts": now, "note": args.evidence})
        fields.append("evidence=?"); vals.append(json.dumps(ev))
    if args.blocker is not None:
        fields.append("blocker=?"); vals.append(args.blocker)
    vals.append(args.id)
    cur = con.execute(f"UPDATE tasks SET {','.join(fields)} WHERE id=?", vals)
    if cur.rowcount == 0:
        print(f"No task {args.id}", file=sys.stderr); sys.exit(1)
    log_event(con, "state_change", args.id, args.agent, args.state)
    # Roll up package status when all tasks complete
    row = con.execute("SELECT package FROM tasks WHERE id=?", (args.id,)).fetchone()
    if row:
        pkg = row[0]
        remaining = con.execute("""SELECT COUNT(*) FROM tasks WHERE package=?
                                   AND status != 'complete'""", (pkg,)).fetchone()[0]
        if remaining == 0:
            con.execute("UPDATE package_status SET status='complete', updated_at=? WHERE package=?", (now, pkg))
            log_event(con, "package_complete", None, args.agent, pkg)
            # Promote newly-ready packages
            for p in [r[0] for r in con.execute("SELECT package FROM package_status WHERE status='backlog'")]:
                if package_deps_satisfied(con, p):
                    con.execute("UPDATE package_status SET status='ready', updated_at=? WHERE package=?", (now, p))
    con.commit()
    con.close()
    print(f"Updated {args.id} -> {args.state}")


def cmd_heartbeat(args):
    con = connect()
    now = time.time()
    cur = con.execute("""UPDATE tasks SET last_heartbeat=?, lease_expires=?, updated_at=?
                         WHERE id=? AND assigned_agent=?""",
                      (now, now + LEASE_SECONDS, now, args.id, args.agent))
    con.commit()
    con.close()
    print("Heartbeat ok" if cur.rowcount else "No active lease for this task/agent")


def cmd_release(args):
    con = connect()
    now = time.time()
    cur = con.execute("""UPDATE tasks SET status='ready', assigned_agent=NULL,
                         lease_expires=NULL, updated_at=? WHERE id=? AND assigned_agent=?""",
                      (now, args.id, args.agent))
    log_event(con, "release", args.id, args.agent, args.note or "")
    con.commit()
    con.close()
    print("Released" if cur.rowcount else "Nothing released (check id/agent)")


def cmd_ready(args):
    con = connect()
    recover_stale(con, time.time())
    con.commit()
    rows = con.execute("""SELECT t.id, t.package, t.text FROM tasks t
                          JOIN package_status p ON p.package=t.package
                          WHERE p.status='ready' AND t.status='ready'
                          ORDER BY t.id LIMIT ?""", (args.limit,)).fetchall()
    for tid, pkg, text in rows:
        print(f"{tid} [{pkg}] {text[:100]}")
    con.close()


def cmd_show(args):
    con = connect()
    row = con.execute("SELECT * FROM tasks WHERE id=?", (args.id,)).fetchone()
    if not row:
        print(f"No task {args.id}", file=sys.stderr); sys.exit(1)
    cols = [d[0] for d in con.execute("SELECT * FROM tasks LIMIT 1").description]
    for c, v in zip(cols, row):
        print(f"{c}: {v}")
    con.close()


def cmd_reassign(args):
    """Re-own a package's ready tasks for a worker that is still running.

    `recover` returns expired-lease tasks to the pool, which is right for dead
    workers but wrong for live ones whose leases lapsed only because they never
    heartbeated. This re-establishes ownership without losing their progress.
    """
    con = connect()
    now = time.time()
    lease = now + args.hours * 3600
    n = con.execute("""UPDATE tasks SET status='assigned', assigned_agent=?,
                       lease_expires=?, last_heartbeat=?, updated_at=?
                       WHERE package=? AND status='ready'""",
                    (args.agent, lease, now, now, args.package)).rowcount
    con.execute("""UPDATE package_status SET status='in_progress', assigned_agent=?,
                   lease_expires=?, updated_at=? WHERE package=?""",
                (args.agent, lease, now, args.package))
    log_event(con, "reassign", None, args.agent, f"package={args.package} tasks={n}")
    con.commit()
    con.close()
    print(json.dumps({"package": args.package, "agent": args.agent, "reassigned": n}))


def cmd_touch(args):
    """Extend the lease on every live task of a package in one call.

    Workers implement many microtasks per store round-trip; per-task heartbeats
    let leases expire while real work continues, so packages get a cheap way to
    prove liveness without enumerating task ids.
    """
    con = connect()
    now = time.time()
    cur = con.execute("""UPDATE tasks SET last_heartbeat=?, lease_expires=?, updated_at=?
                         WHERE package=? AND assigned_agent=?
                           AND status IN ('assigned','in_progress')""",
                      (now, now + LEASE_SECONDS, now, args.package, args.agent))
    n = cur.rowcount
    if n:
        con.execute("""UPDATE package_status SET lease_expires=?, updated_at=?
                       WHERE package=?""", (now + LEASE_SECONDS, now, args.package))
        log_event(con, "touch", None, args.agent, f"package={args.package} tasks={n}")
    con.commit()
    con.close()
    print(json.dumps({"package": args.package, "agent": args.agent, "tasks_refreshed": n}))


def cmd_progress(_args):
    """Per-package throughput and liveness report for the production dashboard."""
    con = connect()
    now = time.time()
    rows = con.execute("""SELECT package, assigned_agent,
                                SUM(status='complete') AS done,
                                SUM(status='in_progress') AS wip,
                                SUM(status='assigned') AS held,
                                SUM(status='ready') AS ready,
                                MAX(lease_expires) AS lease,
                                MAX(updated_at) AS touched
                          FROM tasks GROUP BY package ORDER BY package""").fetchall()
    print(f"{'pkg':6} {'agent':8} {'done':>5} {'wip':>4} {'held':>5} {'ready':>6} "
          f"{'lease':>9} {'idle':>7}")
    for pkg, agent, done, wip, held, ready, lease, touched in rows:
        if not (done or wip or held or ready):
            continue
        la = f"{int((now - touched) / 60)}m" if touched else "-"
        if lease is None:
            ls = "-"
        elif lease < now:
            ls = f"exp{-int((now - lease) / 60)}m"
        else:
            ls = f"in{int((lease - now) / 60)}m"
        print(f"{pkg:6} {str(agent or '-')[:8]:8} {done or 0:>5} {wip or 0:>4} "
              f"{held or 0:>5} {ready or 0:>6} {ls:>9} {la:>7}")
    con.close()


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("init")
    sub.add_parser("status")
    sub.add_parser("recover")
    p = sub.add_parser("claim"); p.add_argument("--agent", required=True)
    p.add_argument("--count", type=int, default=5)
    p.set_defaults(func=cmd_claim)
    p = sub.add_parser("update"); p.add_argument("id")
    p.add_argument("--state", required=True, choices=STATES)
    p.add_argument("--agent"); p.add_argument("--note"); p.add_argument("--evidence")
    p.add_argument("--blocker"); p.set_defaults(func=cmd_update)
    p = sub.add_parser("heartbeat"); p.add_argument("id"); p.add_argument("--agent", required=True)
    p.set_defaults(func=cmd_heartbeat)
    p = sub.add_parser("release"); p.add_argument("id"); p.add_argument("--agent", required=True)
    p.add_argument("--note"); p.set_defaults(func=cmd_release)
    p = sub.add_parser("ready"); p.add_argument("--limit", type=int, default=20)
    p.set_defaults(func=cmd_ready)
    p = sub.add_parser("show"); p.add_argument("id"); p.set_defaults(func=cmd_show)
    p = sub.add_parser("touch"); p.add_argument("--package", required=True)
    p.add_argument("--agent", required=True); p.set_defaults(func=cmd_touch)
    sub.add_parser("progress").set_defaults(func=cmd_progress)
    p = sub.add_parser("reassign"); p.add_argument("--package", required=True)
    p.add_argument("--agent", required=True); p.add_argument("--hours", type=float, default=4)
    p.set_defaults(func=cmd_reassign)
    args = ap.parse_args()
    if args.cmd == "init":
        cmd_init(args)
    elif args.cmd == "status":
        cmd_status(args)
    elif args.cmd == "recover":
        cmd_recover(args)
    else:
        args.func(args)


if __name__ == "__main__":
    main()
