#!/usr/bin/env python3
"""Repair package titles in TASK_INDEX.jsonl and production.db.

The original indexer stored each package's first microtask text as its title,
so every B-package claimed "Record current baseline evidence...". The
authoritative titles are the `#### B001 — Define production module topology`
headings in the master checklist. This rewrites both the index and the live
database from those headings without touching task text or status.
"""
import json
import re
import sqlite3
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CHECKLIST = ROOT / "Docs" / "plan" / "PRODUCTION_READINESS_MASTER_CHECKLIST.md"
INDEX = ROOT / "Docs" / "production" / "TASK_INDEX.jsonl"
DB = ROOT / "Docs" / "production" / "production.db"
HEADING = re.compile(r"^#### ([A-O]\d{3}) — (.+)$")


def parse_headings():
    if not CHECKLIST.exists():
        print(f"No checklist at {CHECKLIST}", file=sys.stderr)
        sys.exit(1)
    titles = {}
    for line in CHECKLIST.read_text(encoding="utf-8").splitlines():
        m = HEADING.match(line.strip())
        if m:
            titles[m.group(1)] = m.group(2).strip()
    return titles


def main():
    titles = parse_headings()
    print(f"Parsed {len(titles)} package headings from the checklist.")

    rows, changed = [], 0
    for line in INDEX.read_text(encoding="utf-8").splitlines():
        if not line.strip():
            continue
        rec = json.loads(line)
        title = titles.get(rec.get("package"))
        if title and rec.get("package_title") != title:
            rec["package_title"] = title
            changed += 1
        rows.append(rec)
    tmp = INDEX.with_suffix(".jsonl.tmp")
    with tmp.open("w", encoding="utf-8") as fh:
        for rec in rows:
            fh.write(json.dumps(rec, ensure_ascii=False) + "\n")
    tmp.replace(INDEX)
    print(f"TASK_INDEX.jsonl: {len(rows)} records, {changed} titles corrected.")

    if DB.exists():
        con = sqlite3.connect(DB)
        cols = [c[1] for c in con.execute("PRAGMA table_info(package_status)")]
        if "title" not in cols:
            con.execute("ALTER TABLE package_status ADD COLUMN title TEXT")
        n = 0
        for pkg, title in titles.items():
            n += con.execute("UPDATE package_status SET title=? WHERE package=?",
                             (title, pkg)).rowcount
        con.commit()
        con.close()
        print(f"production.db: {n} package titles updated.")
    else:
        print("production.db absent — index-only repair.", file=sys.stderr)



if __name__ == "__main__":
    main()
