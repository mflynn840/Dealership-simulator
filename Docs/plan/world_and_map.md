---
noteId: "44a7cd30f75311f1830d93fc53eec03a"
tags: []

---

# Enterprise County World and Map

Status: county-world V1 source generation implemented; the existing county sandbox remains the anchor. UE 5.9 visual, build, traversal, and saved-map acceptance gates are pending.

## Player-directed layout

Keep `Content/County/Maps/Lvl_CountyDrivingSandbox` as the starting point. Its player-start cluster, signposted vehicle lab, runtime-spawned cars, and training-range experience form the **County Training and Vehicle Campus**, the first spawn point and the county's central landmark. The saved level contains four nearby PlayerStarts; the GameMode spawns the starter car and second cargo van at runtime, and the controller creates the training range at the initial on-foot position. Preserve these owners and the current start/campus transforms. Expand the county outward from that footprint; do not create a competing spawn hub or move the established content to make room for a grid.

The county's playable footprint follows the map brief: 5,000 m by 5,000 m centered on the sandbox's world origin, which is within 100 m of the existing campus spawn cluster. Roads and districts follow terrain and connect back to the campus through a legible county-road junction. The campus anchor is the centroid of the four existing PlayerStarts, approximately `(-14.2, 90.2, 5.7)` meters in the saved map; use the live game spawn transform when placing the first authored roads. The project source layout at [`Config/CountyWorld/county_layout_v1.json`](../../Config/CountyWorld/county_layout_v1.json) uses that anchor as local `(0, 0)` and records the small offset to the county center. The current World Partition landscape bounds are about 2,016 m by 2,016 m (`[-1,008, 1,008]` m on X/Y), so expansion needs about 1.5 km of terrain on each side. Keep the existing 1 m core untouched; use eight native outer Landscape tiles at 2 m quad spacing, aligned to every other core-edge vertex. The component-aligned outer bounds reach 5,040 m square, leaving a 20 m seam apron around the 5 km playable boundary.

### Spatial concept

```text
                                NORTH
     forest / trails       rural homes and farms      forest
            \                      |                    /
   agriculture ---- neighborhood collector ---- residential
       fields              parks and lots           housing
                 \             |                  /
  highway access == commercial corridor == downtown / civic
                         |       |       \
               Training and Vehicle Campus -- police / courthouse
                         |                    \
         farms -- county road -- industrial / logistics district
                         |                         \
                woods and expansion land      truck route
                                SOUTH
```

This is a geographic relationship, not a rigid zoning grid. The Campus stays at the existing map anchor; curved collectors, the terrain, water/drainage, and transitions in development density define the detailed layout. The road spine gives players a clear route from spawn to downtown, services, commercial uses, industry, and rural land.

The current source-data overview is [`county_layout_v1.svg`](county_layout_v1.svg). It marks the existing 2.016 km sandbox landscape separately from the planned 5 km county extent; the depicted roads and districts have not yet been placed in Unreal.

### First-pass destinations

| Destination | Relationship to the campus | First-pass physical scope |
|---|---|---|
| County Training and Vehicle Campus | Existing spawn POI | Preserve current car/range content; provide a connected arrival/parking apron and county-road junction without obstructing the range. |
| Downtown and civic center | Near the county's center, on the primary road | Reserve connected land for town hall, police department, courthouse, and county jail; keep public arrival separate from secure/service access. The four buildings and interiors follow V1. |
| Commercial corridor | Along a major road between downtown and a highway access | Reserve sites for dealership, repair, retail, and one gas station; keep driveways, parking, and delivery access. |
| Residential neighborhoods | Near downtown and along secondary collectors | Mix existing and future housing sites, parks, sidewalks, and varied street patterns. |
| Industrial and logistics district | County edge, directly on a truck route | Reserve large sites and turning room away from the closest residential blocks. |
| Agricultural and rural land | Surround the denser districts | Connect farms and rural homes to collectors; keep larger fields, tree lines, trails, and expansion land. |
| Highway access | At least two separated county connections | Link the external highway to downtown and the truck route without routing heavy traffic through residential streets. |

## Post-V1 civic buildings and interiors

The user-provided references set the exterior direction for the town hall, police department, courthouse, and county jail. Use a contemporary Northeastern county style: stone and brick civic facades, charcoal metal trim, large glazed public entrances, warm exterior lighting, landscaped approaches, accessible paths, parking, flags, and one consistent green-and-gold Enterprise County identity. The town hall reads as welcoming and public; the courthouse has a formal stair-and-ramp approach; the police department has a public lobby plus a separated secure vehicle entrance; the jail has controlled perimeter access and a sally port.

Each building gets an authored, walkable interior with collision-safe doors and stairs or elevators where floors are present. Planned room programs:

- **Town hall:** public vestibule and service counters, community meeting chamber, public records and permit offices, staff offices, accessible restrooms, and a public plaza entrance.
- **Police department:** reception and report desk, interview rooms, patrol and administration offices, evidence intake and storage, staff support rooms, and a restricted secure garage/vehicle sally port.
- **Courthouse:** public security vestibule, clerk counters, at least one courtroom, jury and witness rooms, judge chambers, staff circulation, and accessible public seating.
- **County jail:** visitor reception, booking and intake, staff control, secure circulation, cell blocks, medical/support rooms, and a separate secure vehicle sally port.

These are physical-building requirements, not claims that law-enforcement, court, or incarceration gameplay exists. Keep them deferred until the county terrain and connected road V1 has been generated, reviewed, and saved. Build from project-owned work and assets whose Fab license permits use; do not copy the reference images into shipped content.

## Technical direction

- Keep the current map and gameplay owners. Per ADR-0008 (A013), `/Game/County/Maps/Lvl_CountyDrivingSandbox` is the canonical shipping default map and persistent county world; the county map remains under the existing GameMode/controller (retained naming: `BP_CountySandboxGameMode`), the player controller owns local spawn/input presentation, vehicles remain Chaos Vehicles pawns, and the training range remains the existing combat actor. Test-only maps under `Content/County/Tests/Maps/` and template variant maps are never shipping defaults.
- Treat `Config/CountyWorld/county_layout_v1.json` as versioned editor-generation input: its county bounds, district reservations, road IDs/centerlines, and POI IDs are in meters relative to the current spawn campus. `Scripts/validate_county_world_layout.py` checks IDs, bounds, centerline endpoints, graph connectivity, highway access, and the preserved anchor. The file is not loaded by gameplay and does not itself create Unreal actors.
- Keep the existing 1 m Landscape and its test road loop intact. Generate the outer ring at 2 m spacing with shared 2 m samples on the core boundary; this reduces added terrain vertices while preserving the 1 m campus detail.
- The V1 road-surface tool uses the existing `/Game/VehicleTemplate/Meshes/SM_Track_10M` slab with the licensed scanned-asphalt material. The editor pass adds lane markings, civic driveway links, sidewalks, and selected street props. Verify collision and vehicle traversal in Unreal; source implementation does not prove that intersections, curbs, roads, or civic routes have passed gameplay review.
- `ATP_VehicleAdvPlayerController` creates the existing range when the player controller first possesses the on-foot character beside the starting vehicle. This pins it to the spawn campus before a player can drive away; subsequent seat exits reuse the same replicated range actor.
- Use project-owned UE 5.9 World Partition, Landscape, Data Layers, HLOD, and instanced foliage where the current level and installed descriptors support them. Verify map settings and the installed editor before converting or replacing the current map. Keep the current sandbox available as rollback until the expanded map passes the player/vehicle gates.
- Keep road centerlines, district boundaries, parcel definitions, and spawn/POI locations in deterministic project-owned source data. Road presentation and logical road connectivity are separate: vehicle AI and GPS will need stable road-segment IDs and connections, not only visible meshes.
- Keep authoritative ownership and persistence in their planned gameplay owners. Level actors are static definitions/presentation; they are not the sole saved source for player-owned property.
- Do not introduce a plugin, sample project, paid asset, new vehicle solver, or second road/parcel ownership system for this map pass without a verified need and the repository's dependency/ADR workflow.

## Acceptance gates

The county map is an initial implementation only as each gate is evidenced. In particular, a visual blockout is not a finished world.

1. The saved map retains the current spawn campus, combat range, cars, and correct on-foot and vehicle behavior.
2. The playable bounds, districts, highway access, and connected primary roads are measured in Unreal units and fit the county footprint.
3. On-foot paths and vehicle routes reach every implemented POI without crossing range backstops, building collision, or unfinished boundaries.
4. The road and district data can be regenerated deterministically without duplicating or deleting hand-authored campus content.
5. Any region streaming, parcel, persistence, multiplayer, NPC, and performance claims are separately tested in their owning feature; map geometry alone does not establish those systems.
6. Town hall, police department, courthouse, and county jail have physical exteriors and accessible, detailed interiors before the civic-center gate is marked complete. Reserve land until then; do not label placeholders functional.

## Current implementation evidence and limits

- `Config/DefaultEngine.ini` selects `Lvl_CountyDrivingSandbox` as both game default and editor startup map.
- `ATP_VehicleAdvGameMode::PostLogin` creates the additional cargo van next to the first placed vehicle, or the first PlayerStart if no vehicle exists.
- `ATP_VehicleAdvPlayerController::EnsureTrainingRange` currently spawns `ACountyTrainingRange` at the current on-foot character location when the range is first needed. The range itself owns its existing training props, targets, weapons, and interactions.
- Saved level descriptors were inspected through the official loopback Unreal MCP. They show four PlayerStarts centered near `(-1,420, 9,021, 568)` cm and the vehicle-lab sign, one Landscape with 16 streaming proxies (about 2,016 m square), three landscape-spline actors, and the existing sky/light/fog actors. No car or range actors are saved in the level; both are spawned by current gameplay code.
- The layout source records 11 district polygons, 24 road centerlines, two highway access nodes, and ten POIs around the existing campus. Deterministic source generators cover aligned outer terrain, road surfaces and markings, district-aware trees/shrubs/ground cover, four civic shells with furnished interiors, and clear driveway links. Twenty-seven layout, terrain, road, and set-dressing source tests plus the standalone validator pass. These checks validate source logic only; they do not prove the level was generated, saved, traversed, or visually accepted in Unreal.
- A rendered top-down editor capture confirmed the existing landscape has a central flat vehicle campus and a winding, connected test-road network through steep hills. Keep the central campus and test loop intact; add the county's gentler districts and roads around this recognizable anchor.
- The live editor review loaded the landscape and spline actors temporarily for capture. No map actor or Landscape was changed or saved during the review. Source inspection confirms the existing training-range spawn path; its current build and PIE behavior have not yet been verified for this work.
- The editor generation pass is running in an isolated Windows UE 5.9 validation copy. Until it completes, renders are inspected, the map is saved and reopened, and gameplay/build checks pass, terrain, roads, civic shells/interiors, vegetation, and routes remain source-implemented but not build-verified, playtested, or released. Districts are source polygons; static parcels and most commercial/residential building POIs remain future work.

