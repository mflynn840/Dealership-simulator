---
noteId: "a1027bd0f5e011f1a30b47a8b5ed7f95"
tags: []

---

# Construction, property, templates and utilities
v0.3 | Owns build permissions, structural graph, placement and inspection | Depends on CORE, ITEM, WORLD


> **Cross-cutting camera requirement:** The playable character must support switching at runtime between first-person and third-person views while on foot. This applies across all gameplay domains; vehicle camera modes are separate. See `PLAYER_LIFE_DESIGN.md` LIFE-02 for behavior and `TESTING_SPECIFICATION.md` LIFE-02 for acceptance checks.

> **Production architecture guardrail:** Assign behavior to the correct Unreal Gameplay Framework class and small, reusable Actor Components. Decouple with interfaces, delegates, and scoped subsystems; separate data from logic; organize assets by feature; keep Character and Level Blueprints small. Follow [CORE_ARCHITECTURE.md](CORE_ARCHITECTURE.md) and [TESTING_SPECIFICATION.md](TESTING_SPECIFICATION.md).

> **🏗️ CC0 Asset Inventory**: Before authoring construction modules, check `outside_resources/cc0/ASSET_INVENTORY.md` for pre-integrated CC0 libraries. Available for CON-02 structural kit: 900+ Base Meshes architectural elements (beams, architraves, structural pieces), Retro3D modular house kits (foundations, walls, roofs, doors, windows, stairs, ramps, fences), Polygonal Mind urban transit/towers. Industrial: plumbing/wiring, shacks/sheds/gantries, guard rails, pump stations. All CC0 — no attribution required.

## CON-01 | Land and ownership
Parcels are explicit polygons with height range, zone, road access, max modules, deed owner, lease rights, public setbacks and utility boundary. Prototype grid parcel 20x20m residential/commercial, 40x40m industrial, larger agricultural. Parcel IDs stable; adjacency and allowed expansions in world seed. Purchase requires listed price, buyer funds, no conflicting title revision; one atomic wallet/deed event. Lease grants build verbs only if contract permits, fixture ownership/disposition recorded. Owner may delegate scoped builder permit with expiry and max material budget. Public roads, civic lots and protected natural features immutable to ordinary players. Default parcel cap 500 structural + 500 placed objects, global per-world quotas configurable and benchmarked; cannot bypass via template/import. No forced demolishing on logout.

## CON-02 | Placement and structural kit
Rust-inspired building: camera raycast selects face/socket, show local ghost green/red and reason, snap to 2m grid for structural; rotation increments 90° structural, 15° furniture; fine placement 5cm increments optional for decor. Server recomputes final quantized transform, validates parcel bounds including footprint, access, collision against committed geometry, snap compatibility, support graph, zoning, limits, material bill, utility/clearance, interaction reach or contractor mode. Client preview advisory. For structural overlap allow contact at compatible sockets but not interpenetration beyond 1cm tolerance; authored collision profiles differentiate decorative overlap. Placement uses expected parcel revision, reserve materials and atomic object creation with inventory debit. Build time 5 sim seconds per starter module (manual hold), reserve bill on start, complete after server timer; cancellation refunds unconsumed bill. Template construction may queue larger tasks; no instantaneous free material. Object status Ghost(client) -> Reserved -> Building -> Installed -> Damaged -> Removed. Functional only Installed and valid inspection.

| Module | Dimensions | Bill (item units) | Support rule |
|---|---|---|---|
| foundation | 2x2x0.3m | 4 concrete | terrain-supported, slope ≤10° game rule |
| floor | 2x2m | 2 lumber + 1 fasteners | supported by foundation or wall/beam graph |
| wall | 2x3m | 2 lumber + 1 fasteners | bottom socket on floor/foundation |
| half wall | 2x1.5m | 1 lumber + 1 fasteners | supported floor |
| roof | 2x2m | 2 lumber + 1 fasteners | at least one valid wall/beam path |
| door frame | 2x3m | 2 lumber | wall slot, load-bearing flag |
| door | authored 1x2m | 1 lumber + 1 fasteners | frame socket |
| window | 1x1m | 1 glass + 1 lumber | frame socket |
| column | 0.2x0.2x3m | 2 steel | bottom supported |
| stairs | 2x4m | 4 lumber + 1 fasteners | lower and upper connections |
| ramp | 2x4m | 3 lumber | lower ground and top supported |
| fence | 2m segment | 1 lumber | parcel ground |

Additional finish/variants use same support rules. Graph nodes structural IDs, edges typed supports and snaps. Every load-bearing module must reach foundation via support path of at most 4 horizontal spans and at most 3 above-ground floors initially; no actual engineering claim. Validate graph after removal/replacement: reject operation if it leaves unsupported occupied structure in default mode. Provide highlight of dependent modules, relocation/demolition plan; sandbox destruction only optional later. Remove installed module with permission and no contents/dependents, recover floor(50% material quantities) into owned destination; remainder explicit waste. Upgrade to stronger/visual tier costs specified bill, preserves sockets and contents; incompatible geometry requires preview and relocation transaction.

## CON-03 | Equipment and functional layout
Equipment placement requires allowed zone, installed supporting floor, mesh footprint and service clearance, compatible utility port, accessible worker/customer interaction socket, empty required clearance. Preview indicates aisle, queue and loading markers. Use server navigation query to validate access on open/inspection, not on every cosmetic prop; dirty layout flags when construction changes. Machines placed with real item consumption; empty owned containers created once. Move idle machine only if all contents and reservations either transferred atomically or retained in same machine ID and location legal; active jobs must pause safely. No duplicating stocked machine via template. Remove requires empty slots, no job, disconnected utility, output capacity for packed item/salvage; never destroy stock implicitly. Furniture has sit/storage/decor verbs as defined. Personal door permissions owner, household, tenant, company roles and guests; lock state persistent. Emergency game access only via LAW authorization and scope.

## CON-04 | Template authoring and application
```
Template {templateId,version,name,category,authorId,contentHash,
 boundsCm,zoneTags,modules:[{localKey,defId,transform,socketRef?,variant}],
 fixtures:[{localKey,defId,transform,portLinks[],variant}],
 dependencyEdges[],suggestedJobRoles[],businessActivityIds[],previewAsset?}
```
No owned IDs, inventory, funds, keys, active jobs, private data or permits in template. Capture selected installed modules, normalize origin/rotation and references, strip state, generate BOM from current definitions not user-supplied price. Import max 1MB JSON, 1000 objects, 2000 links, finite transforms, no executable scripts/external asset URLs, allowlisted IDs only. Validate schema and topological dependency order; reject cycle, bounds overflow, unsupported object, incompatibility. Three modes: instant plan preview; guided construction queues modules individually with reserved resources; fully custom. Applying template creates `BuildPlan {parcel,templateVersion,transform,items[],bill,escrow,status}` with plan revision; reserve total available bill or partial stage if user chooses, mark per-component built, resume after crash. Stages foundation, structure, utilities, equipment, decor; material purchase and employee labor real costs. Cancel unfinished stage releases unused reservations; installed modules remain. Editable before or during build with explicit cost delta; never free duplicate. Share via local file or server listing, review content, versioned. Initial templates: starter house 6x8m, shop 10x12, garage 6x8, workshop 8x10, factory shell 12x16, office 8x10, station 10x12, restaurant 12x12, clinic 10x12, farm shed/plot 8x8. Add furnished and empty variants.

## CON-05 | Utilities and readiness
Simplified typed graph `UtilityNode {id,type,capacity,owner,site}`, `Edge {from,to,capacity,enabled}`. Power/water units fictional; no wiring/plumbing procedures. Connection from authorized service meter to panel, then typed machine ports; verify graph connected, no cross-owner link without contract, total reserved load ≤ source/edge capacity. v1 tree only, reject cycles. Allocate priority essential/public -> safety -> scheduled production -> discretionary; stable tie by ID; shortage pauses affected job with reason. Bill actual consumption per time interval (integer residual), not installed count; rate and meter recorded; funded service account, notice before shutoff except configured fault. Connection is abstract snap/link tool, visible cable/pipe cosmetic. Inspect site via rule checklist: enclosed if required, entrance, safe access, required stations, utilities, zone, occupancy and permit. `InspectionResult` includes failed codes and site revision; open only if current relevant revision. Cosmetic edits do not invalidate, structural/utility/minimum equipment edits do. Automatic baseline inspection for private server, optional officer validation for roleplay but bounded NPC fallback.

## CON-06 | Acceptance
Two clients attempt same socket; only one material charge and object. Unauthorized guest, tenant vs owner, invalid template, out-of-bounds, missing bill, occupied removal, utility overload, blocked NPC aisle, disconnect build, restart mid-template, upgrade with stock, resale with lease, version migration. Assert build count, inventory, bill, ownership and support graph reconcile. Visual tests snap alignment, ghost reasons, no major clipping/gaps, collision and door nav. Profile 500 modules per parcel; instantiate/merge static geometry as presentation while retaining individual persistent IDs. No unlimited build complexity claims.
