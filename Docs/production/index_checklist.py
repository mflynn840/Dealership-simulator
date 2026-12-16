#!/usr/bin/env python3
"""Parse PRODUCTION_READINESS_MASTER_CHECKLIST.md into TASK_INDEX.jsonl + DEPENDENCY_GRAPH.json.

Deterministic indexer: preserves every original requirement verbatim, assigns stable
production IDs (package IDs like A001 are kept; each of the 40 microtasks gets
<PKG>.<NN>), records section, line ranges, and derives a dependency graph from
section order plus explicit cross-references found in requirement text.
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CHECKLIST = ROOT / "Docs" / "plan" / "PRODUCTION_READINESS_MASTER_CHECKLIST.md"
OUT_DIR = ROOT / "Docs" / "production"

SECTION_RE = re.compile(r"^## (Section \d+ — .+)$")
PACKAGE_RE = re.compile(r"^#### ([A-O]\d{3}) — (.+)$")
TASK_RE = re.compile(r"^- \[ \] ([A-O]\d{3}\.\d{2}) (.+)$")
XREF_RE = re.compile(r"\b([A-O]\d{3})\b")

# Section -> primary owning departments (logical studio departments from the directive)
SECTION_DEPARTMENTS = {
    1: ["Integration & Release", "Core Engine & Architecture", "Security & Multiplayer Integrity"],
    2: ["Core Engine & Architecture", "Tools & Editor Automation"],
    3: ["Economic Simulation & Business Systems"],
    4: ["World Design", "Environment Art"],
    5: ["Character Systems & Animation", "Gameplay Systems"],
    6: ["Vehicle Engineering"],
    7: ["AI & NPC Behavior"],
    8: ["Gameplay Systems", "Economic Simulation & Business Systems"],
    9: ["Economic Simulation & Business Systems", "World Design"],
    10: ["Game Design", "Audio Engineering"],
    11: ["UI & UX Design"],
    12: ["Environment Art", "Character Art", "Technical Art", "Animation", "Audio Engineering", "Visual Effects"],
    13: ["Networking & Multiplayer", "Persistence & Database Engineering", "Security & Multiplayer Integrity"],
    14: ["Automated Testing", "Performance & Optimization", "Build Infrastructure & DevOps"],
    15: ["Live Operations", "Documentation & Requirements Traceability"],
}

# Cross-cutting foundation packages that most later work depends on.
FOUNDATION_PACKAGES = {"A001", "B001", "B002", "B003", "B006", "B007", "B008", "B011"}


def parse():
    lines = CHECKLIST.read_text(encoding="utf-8").splitlines()
    packages = []   # ordered list of dicts
    tasks = []      # ordered list of dicts
    current_section = 0
    current_package = None

    for lineno, line in enumerate(lines, start=1):
        m = SECTION_RE.match(line)
        if m:
            num = int(m.group(1).split()[1])
            # Section 1 header appears twice; keep the second (real) one at line 81+
            if current_section == num and current_package is None:
                continue
            current_section = num
            current_package = None
            continue
        m = PACKAGE_RE.match(line)
        if m:
            current_package = {
                "id": m.group(1),
                "title": m.group(2).strip(),
                "section": current_section,
                "line_start": lineno,
                "departments": SECTION_DEPARTMENTS.get(current_section, ["Gameplay Systems"]),
                "task_ids": [],
            }
            packages.append(current_package)
            continue
        m = TASK_RE.match(line)
        if m and current_package is not None:
            tid, text = m.group(1), m.group(2).strip()
            tasks.append({
                "id": tid,
                "package": current_package["id"],
                "section": current_section,
                "line": lineno,
                "text": text,
                "departments": current_package["departments"],
                "status": "backlog",
                "assigned_agent": None,
                "evidence": [],
                "commits": [],
                "blocker": None,
                "retry_count": 0,
                "acceptance": text,  # requirement text doubles as acceptance basis until refined
            })
            current_package["task_ids"].append(tid)

    return packages, tasks


def build_dependencies(packages, tasks):
    """Dependency graph at package granularity.

    Rules:
    1. Section-order precedence: packages in section N depend on foundation packages.
    2. Explicit cross-references in task/package text create edges.
    3. Within-section ordering is advisory (same-section packages may parallelize
       unless an explicit edge exists).
    """
    pkg_by_id = {p["id"]: p for p in packages}
    edges = {}
    for p in packages:
        deps = set()
        # Explicit cross-references from every task in this package
        for tid in p["task_ids"]:
            task = next(t for t in tasks if t["id"] == tid)
            for ref in XREF_RE.findall(task["text"]):
                if ref in pkg_by_id and ref != p["id"]:
                    deps.add(ref)
        # Foundation dependency: non-section-1 packages depend on A001 (first hard gate)
        if p["section"] > 1 and "A001" not in deps:
            deps.add("A001")
        edges[p["id"]] = sorted(deps)

    # Package-level detail: which tasks reference which packages
    task_deps = {}
    for t in tasks:
        deps = set()
        for ref in XREF_RE.findall(t["text"]):
            if ref in pkg_by_id and ref != t["package"]:
                deps.add(ref)
        task_deps[t["id"]] = sorted(deps)

    return {"package_dependencies": edges, "task_package_references": task_deps}


def main():
    packages, tasks = parse()
    OUT_DIR.mkdir(parents=True, exist_ok=True)

    with (OUT_DIR / "TASK_INDEX.jsonl").open("w", encoding="utf-8") as f:
        for t in tasks:
            f.write(json.dumps(t, ensure_ascii=False) + "\n")

    deps = build_dependencies(packages, tasks)
    graph = {
        "generated_from": "Docs/plan/PRODUCTION_READINESS_MASTER_CHECKLIST.md",
        "package_count": len(packages),
        "task_count": len(tasks),
        "foundation_packages": sorted(FOUNDATION_PACKAGES),
        **deps,
    }
    (OUT_DIR / "DEPENDENCY_GRAPH.json").write_text(
        json.dumps(graph, indent=1, ensure_ascii=False), encoding="utf-8")

    # Sanity report
    per_section = {}
    for p in packages:
        per_section.setdefault(p["section"], []).append(p["id"])
    print(f"Packages: {len(packages)}  Tasks: {len(tasks)}")
    for sec in sorted(per_section):
        ids = per_section[sec]
        print(f"  Section {sec}: {len(ids)} packages ({ids[0]}..{ids[-1]})")
    # Validate 40 tasks per package
    bad = [p["id"] for p in packages if len(p["task_ids"]) != 40]
    print(f"Packages without exactly 40 tasks: {bad if bad else 'none'}")
    missing = 10000 - len(tasks)
    print(f"Delta vs expected 10000: {missing}")
    return 0 if missing == 0 and not bad else 1


if __name__ == "__main__":
    sys.exit(main())
