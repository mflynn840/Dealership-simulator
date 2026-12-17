---
noteId: "293f7390f9bf11f1bc5f45aa0aad7bc9"
tags: []

---

# County environment art pass

The County World V1 generator now dresses the four civic sites and three business prefab sites. Town Hall and the courthouse receive bronze pendants. Police, jail intake, the auto mall, the market, and the factory receive linear fixtures where appropriate. Civic partitions receive baseboards and noticeboards. The commercial sites reuse the existing credited furnishings, with seating tailored to the showroom, market, and factory. The county sun is raised and a light distance haze gives the horizon depth. The shell layouts, access points, and gameplay owners stay on the existing map pipeline. [Old Furniture Pack](https://www.fab.com/listings/2e77512a-87a4-4992-8d80-02f0e8d07b7f) · [Modular Urban Houses](https://www.fab.com/listings/c6a42d9c-f2c5-4155-8ced-b1d6d1592f41)

Northwood Lake sits in the northern forest and Mill Pond in south agricultural land. The mapped shoreline drives basin depth, the Blender water mesh, and the vegetation exclusion. The lake has a timber landing and both banks receive groups of shrubs. The surface uses Unreal's existing Single Layer Water shading model with crossing ripples. Swimming and buoyancy are outside this scenery pass. [Epic Single Layer Water documentation](https://dev.epicgames.com/documentation/unreal-engine/single-layer-water-shading-model-in-unreal-engine)

The radar uses a 260-unit square. Slate clips all custom paint to the map geometry, including intersecting road rectangles, labels, heading indicators, and quest markers. The same clipping applies to the expanded map.

## Verification and video review

- Blender 4.5.17 completed the headless source export for all six GLBs. The water mesh units, axes, normals, and texture coordinates were checked against the shared shoreline data.
- `python3 -m unittest discover -s Scripts -p 'test_*.py'` passed 69 tests, including depth, dry banks, preserved terrain, road clearances, and shoreline foliage exclusion. Two sample R16 terrain windows produced 147,926 height values and confirmed the configured 4.0 m and 1.8 m depths after quantization. Python compilation and `git diff --check` passed.
- `python3 Scripts/audit_dependencies.py --metadata-only` passed for 19 plugins and five project modules. This pass reuses Landscape, the existing editor Python and Interchange pipeline, Blender, Lumen, Single Layer Water, Slate, and UMG. No new plugins, frameworks, or Fab packs were added.
- Windows build, shader compilation, asset import, saved map, PIE, and video review were **NOT RUN**. The configured Windows Unreal Editor was offline and the private relay hostname did not resolve.
- When the editor is available, run the County World V1 pass on the review map and record approach and walk-through footage for each authored site. Review fixture placement against ceilings, floor and furniture collision, clear doorways and quest access, water seams and landing access, and map panning on all four boundaries. The legacy building coverage below supplies the inventory for review.

## Legacy building coverage

The County World V1 generator now pins legacy Buildings04 descriptors and inventories the placed instances. All ten shell variants have lighting and furnishing profiles. It adds a light fixture on recognized floors or where collision probes confirm walkable ground within the shell and an overhead surface. It places furniture only in rooms large enough to preserve circulation near existing doors. The generated report lists each instance, each measured floor, and any descriptor or floor that needs an editor inspection. The seven previously authored locations retain their individual fitouts. Windows geometry, collision, asset placement, and MP4 review remain **NOT RUN** pending the private editor handoff.

The evidence backend passed three focused tests and an offline bundle smoke test with a synthetic H.264 fixture. The full Python suite passed 72 tests. Dependency metadata and Python compilation passed. The synthetic fixture was used only to test the evidence backend.
