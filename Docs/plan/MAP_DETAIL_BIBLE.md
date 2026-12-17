---
noteId: "b1ba85f2f8e011f1b861c33cdc2f50c7"
tags: []

---

# Enterprise County — Map Detail and Visitability Bible

**Scope:** The complete `5 km × 5 km` persistent county approved for `1.0`: urban center, commercial and civic core, industrial/logistics zone, rural/farm belt, wilderness/roads, lake, and lakefront properties.

## Non-Negotiable Map Rules

1. Every operating business is physically reachable, enterable, navigable, and visibly supports its gameplay loop; no role closes behind a menu-only building.
2. Every business interior has a public approach, entrance, usable interaction sockets, customer/worker routes, physical stock or a truthful representation of stock, soundscape, lighting states, collision, navigation, emergency exit/fallback handling, and visual-review evidence.
3. Every district must read distinctly at walking, driving, and aerial/map scale through terrain, road hierarchy, landmarks, architectural kit selection, props, NPC activity, ambient audio, lighting, vegetation, weather response, and traffic.
4. Detail must be functional or intentional. Decorative assets may not block interaction, navigation, sightlines, vehicle clearance, streaming, accessibility, or performance budgets.
5. Map changes use World Partition/data layers, stable region IDs, versioned world data, binary locks, backups, visual review, and a rollback plan. Never regenerate an existing persistent region.

## District Delivery Matrix

| District | Required detail and gameplay proof |
|---|---|
| Urban center | Civic buildings, dense sidewalks, transit/parking, storefronts, signage, public services, night lighting, working intersections, crowds, and routes through enterable businesses. |
| Commercial strip | Dealership, retail, restaurant, gas station, arcade, laundromat, real-estate office, loading zones, deliveries, customer queues, and varied daytime/nighttime activity. |
| Civic district | Town hall, police office, court, hospital/doctor office, public parking, wayfinding, accessibility routes, dispatch access, and public-service NPC fallback. |
| Industrial district | Factory, warehouse, contractor yard, utility interfaces, freight approaches, machine interiors, loading docks, rail/road props where approved, and heavy-vehicle route proof. |
| Rural/farm belt | Fields, barns, farm homes, equipment storage, rural businesses, field access, road wear, vegetation variation, deliveries, and weather-aware traversal. |
| Lake and lakefront | Water boundary/shore treatment, lake properties, docks only if gameplay-approved, roads/paths, public/private access, weather/fog/night lighting, ambience, safe collision, and relevant property loops. |
| Wilderness/connectors | Scenic routes, rest points, intersections, foliage/rock/terrain variation, emergency turnarounds, sightline management, performance LODs, and safe vehicle recovery routes. |
| Residential | Starter rentals, lake properties, houses/apartments, leases, maintenance access, utilities, furnishings, privacy, property markers, and NPC daily routines. |

## Detail Register Requirements

Every world-detail record conforms to `Docs/engineering/quality_registers/world_detail.schema.json` and contains stable district/location IDs, required assets, entered-business evidence, route evidence, day/night/weather states, audio zones, NPC routes, navigation result, performance budget, and human art verdict. The record must explicitly distinguish proposed, blocked, implemented, automated-tested, human-reviewed, and release-approved locations.

## Automated World Review Playlist

For each district, automate one walking route, one driving route where roads allow, one public-business entry, one relevant role interaction, one nighttime pass, one adverse-weather pass, and one multiplayer observer pass. Capture video from the appropriate player camera, extract frames at approaches/interiors/landmarks, assert map load/navigation/interaction state, and record art/audio verdicts under `GAMEPLAY_EVIDENCE_PROTOCOL.md`.

## Vertical Slice Exit

The vertical slice is accepted only when one representative urban, rural, industrial, civic, residential, and lakefront route meets the detail rules. Expansion cannot reuse low-detail placeholders as final content; each new district repeats the same register, automated-playlist, and review gates.

## CC0 Asset Inventory for District Buildout

**Before placing district assets, check `outside_resources/cc0/ASSET_INVENTORY.md`** for pre-integrated CC0 libraries:

| District | CC0 Assets Available |
|---|---|
| **Urban center** | Polygonal Mind SouthDCL (transit, towers), CrystalCrossroads (sci-fi modular), Base Meshes (architectural elements), Retro3D modular buildings |
| **Commercial strip** | Retro3D Diner, LowPolyStore, modular shops, POS terminals, retail shelves, fuel pumps, signage |
| **Civic district** | Base Meshes structural, Retro3D public buildings, office terminals, evidence lockers |
| **Industrial district** | Retro3D industrial (plumbing/wiring, shacks, pump station, guard rails), warehouse modules, storage racks, conveyors |
| **Rural/farm belt** | Retro3D Nature (trees, bushes, hedges, camping gear), grow plots, farm sheds, tractors |
| **Lake/lakefront** | Retro3D Nature (rocks, water-adjacent foliage), modular docks (custom needed) |
| **Wilderness/connectors** | Retro3D Roads (modular segments, barriers, rocks), Nature (trees, rocks, hedges) |
| **Residential** | Retro3D modular house kits, retro modular house, furniture (beds, cabinets, chairs, kitchen), house interiors |

All CC0 — no attribution required. Convert to UE5 format with project conventions (cm scale, pivots, collision, LODs, Nanite).
