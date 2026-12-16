---
noteId: "b1ba85f5f8e011f1b861c33cdc2f50c7"
tags: []

---

# Enterprise County — Quality-First Performance Baseline

**Platform focus:** Windows PC.  
**Principle:** Quality-first does not mean unmeasured performance. The project must establish honest hardware tiers and measurable budgets from the polished vertical slice, then retain the visual/mechanical bar through optimization rather than hiding defects with unreviewed reductions.

## Before County-Wide Expansion

1. Name the minimum, recommended, and high-end test machines; record CPU, GPU, memory, storage, OS, driver, monitor, resolution, controller, and network profile.
2. Establish target frame-time ranges, minimum acceptable input responsiveness, map-load duration, streaming hitch budget, memory budget, VRAM budget, server tick/command latency budget, package-size budget, and dedicated-server player/load budget from actual evidence.
3. Benchmark the priority loops: driving through dense urban/rural/lake routes, shooting/incident response, construction in a detailed interior/exterior, policing/NPC crowds, and animation-heavy vehicle interactions.
4. Test day/night, rain/fog, multiplayer observer/relevancy, loaded interiors, World Partition boundaries, and long-duration sessions rather than ideal empty scenes.

## Optimization Order

Measure first; profile CPU/GPU/IO/network separately; fix deterministic bottlenecks; optimize authored assets and streaming; reduce redundant ticks/replication; use approved LOD/HLOD/Nanite/instancing; and only then expose quality settings with visually reviewed trade-offs. Never remove enterability, interaction feedback, animation quality, functional density, or core mechanics merely to meet a budget without owner approval and a revised product decision.

## Release Evidence

Every quality tier receives automated gameplay captures and human review. Store benchmark data, captures, profiler traces, settings, hardware profiles, and regression comparisons in the evidence index. A feature that is beautiful only on one development machine has not passed this baseline.
