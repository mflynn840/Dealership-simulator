---
noteId: "44a89080f75311f1830d93fc53eec03a"
tags: []

---

# County World Implementation Checklist

Anchor requirement: build outward from the existing `Lvl_CountyDrivingSandbox` spawn area with its cars and training-range experience. Preserve the existing local world until the expanded version passes regression gates.

| Phase | Work | Status |
|---|---|---|
| 0. Baseline | Read map design, setup status, architecture, dependency and framework owners; inspect existing map actors/transforms and render an overhead capture. | Docs read. Local MCP confirmed 4 PlayerStarts, the vehicle-lab sign, a 2,016 m World Partition Landscape with 16 proxies, and 3 landscape-spline actors. Rendered capture confirms a flat central campus and connected, steep-hill test loop. |
| 1. World foundation | Preserve the current spawn/campus anchor; set approximately 5 km × 5 km playable bounds; create the UE 5.9 Landscape/World Partition foundation with a mild northeastern US terrain profile and expansion edges. | Versioned 5 km campus-centered source layout and overhead SVG exist. Keep the 1 m core and extend with eight 2 m outer Landscape tiles to 5,040 m square; 20 m is an apron beyond the playable boundary. The 6 terrain-source tests pass. UE export/import remains NOT RUN: another shared editor is open on port 8008, so map writes are paused until that session is free. |
| 2. Roads | Author a connected county highway, two access points, campus connection, downtown road spine, collectors, residential streets, industrial truck route, and rural access. Add persistent IDs and connectivity source data. | Source data defines 17 planned segments, road IDs, lane classes, speeds, centerlines, and connected nodes. A deterministic surface blockout generator reuses the project's existing 10 m track slab; five geometry tests pass. No visible road geometry or Unreal road graph generated yet. |
| 3. Districts and parcels | Lay out mixed-density residential, commercial, industrial, agriculture, public land, natural areas, and expansion space. Keep static parcel definitions separate from future mutable ownership. | Not started. |
| 4. Civic center | Build accessible town hall, police department, courthouse, county jail, parking, service paths, safe connections, and detailed interiors. | Post-V1 brief records the user references and room programs for all four buildings. Exterior and interior construction is deliberately deferred until terrain/road V1 is generated and reviewed. |
| 5. Other POIs | Build a gas station and initial neighborhood/commercial/industrial/rural POIs from existing licensed assets and project-owned pieces. | Not started. |
| 6. Environment | Add terrain layers, drainage, water, vegetation rules, lighting, and atmosphere with deterministic placement and exclusions. | Not started. |
| 7. Integration | Verify spawn, foot navigation, vehicle access, existing combat/range operation, and map POI discovery. Keep economy/property/NPC features at their actual integration status. | Not started. |
| 8. Streaming and optimization | Configure region streaming, HLOD, navigation, collision, profiling and target budgets after measuring the world. | Not started. |
| 9. Validation | Build, run the specified map and existing player/vehicle regression checks, inspect game renders, record failures and remaining gates. | Seven layout tests, six terrain-source tests, five road-geometry tests, and the layout validator pass. Unreal build, map generation, PIE traversal, and manual acceptance are NOT RUN; map edits await the editor on port 8008 being free. |

## Edit and rollback guardrails

- The map stores four PlayerStarts centered around `(-14.2, 90.2, 5.7)` meters. The cars and range are runtime-spawned; the starter car and cargo van use the existing GameMode, and the range uses the initial on-foot spawn transform.
- Keep the sandbox map recoverable while the expanded world is being authored.
- Do not make a destructive map conversion or delete existing level actors as a shortcut.
- Use only installed UE 5.9 frameworks and assets with known project provenance; no dependency change is planned.
- Keep the range's current functionality and avoid allowing a new range instance to appear at later player exit locations.
- Update the status cells only after the corresponding editor operation/build/test was actually observed. Use `NOT RUN` plus the specific blocker for unavailable gates.

