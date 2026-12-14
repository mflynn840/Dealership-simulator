---
noteId: "44a89080f75311f1830d93fc53eec03a"
tags: []

---

# County World Implementation Checklist

Anchor requirement: build outward from the existing `Lvl_CountyDrivingSandbox` spawn area with its cars and training-range experience. Preserve the existing local world until the expanded version passes regression gates.

| Phase | Work | Status |
|---|---|---|
| 0. Baseline | Read map design, setup status, architecture, dependency and framework owners; inspect existing map actors/transforms and render an overhead capture. | Docs read. Local MCP confirmed 4 PlayerStarts, the vehicle-lab sign, a 2,016 m World Partition Landscape with 16 proxies, and 3 landscape-spline actors. Rendered capture confirms a flat central campus and connected, steep-hill test loop. |
| 1. World foundation | Preserve the current spawn/campus anchor; set approximately 5 km × 5 km playable bounds; create the UE 5.9 Landscape/World Partition foundation with a mild northeastern US terrain profile and expansion edges. | Versioned 5 km campus-centered source layout and overhead SVG exist. The editor generator preserves the 1 m core and imports eight aligned 2 m outer Landscape tiles to 5,040 m square, plus the CC0 grass PBR terrain material. Six terrain-source tests pass. Windows UE 5.9 cold-start/editor validation is in progress; saved-map verification remains NOT RUN. |
| 2. Roads | Author a connected county highway, two access points, campus connection, downtown road spine, collectors, residential streets, industrial truck route, and rural access. Add persistent IDs and connectivity source data. | Source data defines 24 road segments, road IDs, lane classes, speeds, centerlines, and connected nodes. A deterministic surface generator reuses the project's existing 10 m track slab and creates centerlines, lane markings, sidewalks, and civic approach connectors. Source geometry tests pass; vehicle traversal remains NOT RUN. |
| 3. Districts and parcels | Lay out mixed-density residential, commercial, industrial, agriculture, public land, natural areas, and expansion space. Keep static parcel definitions separate from future mutable ownership. | Eleven district polygons and POI reservations are validated source data. Static parcels and additional commercial/residential buildings are not yet generated. |
| 4. Civic center | Build accessible town hall, police department, courthouse, county jail, parking, service paths, safe connections, and detailed interiors. | The editor generator now authors the four civic shells, branded entrance portals/signage/lights, arrival courts and parking lines, walkable floors, open doorway meshes, partitions, civic-specific furniture and fixtures, street props, and road/sidewalk connections. Source generation is ready; UE visual review and on-foot interior traversal remain NOT RUN, so the civic gate is not complete. |
| 5. Other POIs | Build a gas station and initial neighborhood/commercial/industrial/rural POIs from existing licensed assets and project-owned pieces. | Not started. |
| 6. Environment | Add terrain layers, drainage, water, vegetation rules, lighting, and atmosphere with deterministic placement and exclusions. | Deterministic source rules place licensed tree and shrub meshes, low ground-cover clumps, campus/civic garden planting, and road/driveway exclusions. Terrain/foliage generation is implemented in the editor script; visual density, culling, frame time, drainage/water, and lighting remain unverified. |
| 7. Integration | Verify spawn, foot navigation, vehicle access, existing combat/range operation, and map POI discovery. Keep economy/property/NPC features at their actual integration status. | Not run. Keep the existing campus, runtime vehicle spawns, and controller-owned range as the regression anchor. |
| 8. Streaming and optimization | Configure region streaming, HLOD, navigation, collision, profiling and target budgets after measuring the world. | Not started. |
| 9. Validation | Build, run the specified map and existing player/vehicle regression checks, inspect game renders, record failures and remaining gates. | 27 layout, terrain, road, and set-dressing source tests and the layout validator pass. The Windows UE 5.9 validation editor is still in a slow cold-start task; map generation, saved-level inspection, build, PIE traversal, and manual acceptance are NOT RUN. |

## Edit and rollback guardrails

- The map stores four PlayerStarts centered around `(-14.2, 90.2, 5.7)` meters. The cars and range are runtime-spawned; the starter car and cargo van use the existing GameMode, and the range uses the initial on-foot spawn transform.
- Keep the sandbox map recoverable while the expanded world is being authored.
- Do not make a destructive map conversion or delete existing level actors as a shortcut.
- Use only installed UE 5.9 frameworks and assets with known project provenance; no dependency change is planned.
- Keep the range's current functionality and avoid allowing a new range instance to appear at later player exit locations.
- Update the status cells only after the corresponding editor operation/build/test was actually observed. Use `NOT RUN` plus the specific blocker for unavailable gates.

