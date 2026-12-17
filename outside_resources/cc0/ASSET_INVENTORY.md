---
noteId: "5906ef20f9cb11f1bf1cdb1a40483c15"
tags: []

---

# CC0 Asset Inventory for Enterprise County

**Last Updated**: 2025-12-16  
**Purpose**: Catalog of pre-integrated CC0 (public domain) asset libraries available for UE5 integration.  
**Location**: `outside_resources/cc0/` — managed as git submodules for reproducible pulls.

---

## Submodule Registry

| Submodule | Source | Path | License | Status |
|---|---|---|---|---|
| `buildings/base_meshes` | M3-org/base-meshes | `buildings/base_meshes/` | CC0 | ✅ Cloned |
| `buildings/retro3d` | M3-org/retro3d-assets | `buildings/retro3d/` | CC0 | ✅ Cloned |
| `buildings/polygonal_mind` | PolygonalMind/initiative-opensource-release | `buildings/polygonal_mind/` | CC0 | ✅ Cloned |
| `characters/avatars` | madjin/100avatars | `characters/avatars/` | CC0 | ✅ Cloned |
| `tools/awesome_blender` | agmmnn/awesome-blender | `tools/awesome_blender/` | Various (reference) | ✅ Cloned |
| `textures/lily_surface_scraper` | eliemichel/LilySurfaceScraper | `textures/lily_surface_scraper/` | MIT (tool) | ✅ Cloned |

---

## Asset Categories & UE5 Readiness

### 🏗️ Modular Buildings & Structures

| Asset Pack | Location | Format | Count | UE5 Ready | Notes |
|---|---|---|---|---|---|
| **Base Meshes** | `buildings/base_meshes/models/` | GLB | 900+ | ✅ | Architectural elements, structural pieces, cm scale |
| **Retro3D Building Kit** | `buildings/retro3d/Buildings/Building kit/` | GLB/Blend | Modular set | ✅ | Modular house components |
| **Retro3D Diner** | `buildings/retro3d/Buildings/DINER/` | GLB | 1 large | ✅ | Restaurant/diner exterior + interior |
| **Retro3D Abandoned** | `buildings/retro3d/Buildings/Abandoned House/` | GLB | 1 | ✅ | Weathered residential |
| **Retro3D Retro Modular House** | `buildings/retro3d/Buildings/retro_modular_house/` | GLB | Modular | ✅ | Low-poly modular residential |
| **Retro3D Skyscraper Pack** | `buildings/retro3d/Buildings/skyscraper_pack/` | GLB | Multiple | ✅ | High-rise modular |
| **Polygonal Mind: SouthDCL** | `buildings/polygonal_mind/PolygonalMind_OpenSource/2202_SouthDCLAssetPack/` | FBX + PNG | Transit, towers | ✅ | Urban transit, towers, aero systems |
| **Polygonal Mind: CrystalCrossroads** | `buildings/polygonal_mind/PolygonalMind_OpenSource/2302_CrystalCrossroadsAssetPack/Models/` | FBX + PNG | 50+ | ✅ | Sci-fi modular rooms, crystals, platforms |
| **Polygonal Mind: MedievalFair** | `buildings/polygonal_mind/PolygonalMind_OpenSource/2210_MedievalFairAssetPack/Models/` | FBX + PNG | 20+ | ✅ | Medieval modular structures |
| **Polygonal Mind: LowPolyStore** | `buildings/polygonal_mind/PolygonalMind_OpenSource/2202_LowPolyStoreAssetPack/` | FBX + PNG | Seasonal variants | ✅ | Low-poly shop/store assets |
| **Polygonal Mind: MomusPark** | `buildings/polygonal_mind/PolygonalMind_OpenSource/2005_MomusParkAssetPack/Models/` | FBX + PNG | Park structures | ✅ | Park/entertainment structures |

### 🚗 Vehicles

| Asset Pack | Location | Format | Count | UE5 Ready | Notes |
|---|---|---|---|---|---|
| **Retro3D PSX Cars** | `buildings/retro3d/Vehicles/PSX_Style_Cars_by_GGBot_(September2022)/` | Blend/GLB | 11 cars | ⚠️ | Low-poly, needs rigging for wheels/doors |
| **Retro3D Forklift** | `buildings/retro3d/Vehicles/forklift/` | Blend | 1 | ⚠️ | Industrial, needs rigging |
| **Retro3D Vintage Bike** | `buildings/retro3d/Vehicles/bike_vintage (unfinished).blend` | Blend | 1 | ❌ | Unfinished |
| **Retro3D Volvo** | `buildings/retro3d/Vehicles/volvo.blend` | Blend | 1 | ⚠️ | Needs cleanup/rigging |
| **Retro3D Car Ramps** | `buildings/retro3d/Vehicles/car_ramp_01.blend` | Blend | 1 | ✅ | Simple static mesh |

### 👥 Characters & Avatars

| Asset Pack | Location | Format | Count | UE5 Ready | Notes |
|---|---|---|---|---|---|
| **100Avatars (R1)** | `characters/avatars/100Avatars_001-100/` | VRM + FBX + PNG | 100 | ✅ | VRM standard, FBX rigged, compatible skeleton |
| **100Avatars (R2)** | `characters/avatars/100Avatars_101-200/` | VRM + FBX + PNG | 100 | ✅ | Extended library |
| **100Avatars (R3)** | `characters/avatars/100Avatars_201-300/` | VRM + FBX + PNG | 100 | ✅ | Full 300 avatar set |

**Per Avatar**: `.vrm` (VRM 0.x/1.0), `.fbx` (rigged), `.png` (thumbnail), TSB/Voxel variants
- **Rig**: Humanoid compatible, retargetable to UE5 mannequin
- **Customization**: 6+ appearance combinations per avatar (hair, clothing, colors)
- **Scale**: Unity/Metaverse standard (1 unit = 1m), convert to UE5 cm

### 🪑 Furniture & Props

| Asset Pack | Location | Format | Count | UE5 Ready | Notes |
|---|---|---|---|---|---|
| **Retro3D Furniture** | `buildings/retro3d/Furniture/` | GLB/Blend | 50+ | ✅ | Armchairs, cabinets, chairs, kitchen electronics, shelves, bath hygiene |
| **Retro3D Boxes/Barrels/Crates** | `buildings/retro3d/Boxes_Barrels_Crates/` | GLB | 20+ | ✅ | Storage/transport props |
| **Retro3D Electronics** | `buildings/retro3d/Furniture/Electronics_kitchen/` | GLB | 10+ | ✅ | Kitchen appliances |
| **Retro3D Signs** | `buildings/retro3d/Signs/` | GLB | 10+ | ✅ | Signage, decals |
| **Polygonal Mind: ChromaticChaos** | `buildings/polygonal_mind/PolygonalMind_OpenSource/2302_ChromaticChaosVHSAssetPack/Models/` | FBX | VHS/retro props | ✅ | Retro tech, tapes, screens |

### ⚙️ Industrial & Equipment

| Asset Pack | Location | Format | Count | UE5 Ready | Notes |
|---|---|---|---|---|---|
| **Retro3D Industrial** | `buildings/retro3d/Industrial/` | Blend/GLB | 15+ | ✅ | Plumbing/wiring, shacks, fire extinguisher, guard rail, pump station, traffic cones, manhole covers |
| **Retro3D Tools** | `buildings/retro3d/Tools/` | GLB | 10+ | ✅ | Hand tools, equipment |
| **Retro3D Electrical** | `buildings/retro3d/Electrical/` | GLB | 5+ | ✅ | Electrical panels, cables |
| **Retro3D Concrete** | `buildings/retro3d/Concrete/` | GLB | 10+ | ✅ | Concrete barriers, blocks |

### 🌲 Foliage & Nature

| Asset Pack | Location | Format | Count | UE5 Ready | Notes |
|---|---|---|---|---|---|
| **Retro3D Trees** | `buildings/retro3d/Nature/Trees/` | GLB/Blend | 20+ | ✅ | Low-poly trees, varied species |
| **Retro3D Bushes** | `buildings/retro3d/Nature/Bush and tree 1/` | GLB | 10+ | ✅ | Bushes, ground cover |
| **Retro3D Camping Gear** | `buildings/retro3d/Nature/Camping Survival gear/` | GLB | 15+ | ✅ | Tents, gear, outdoor props |
| **Retro3D Animals** | `buildings/retro3d/Nature/` (alpaca, capybara, bats) | GLB | 5+ | ✅ | Low-poly wildlife |
| **Retro3D Hedge Maze** | `buildings/retro3d/Nature/Hedge Maze/` | GLB | Modular | ✅ | Hedge wall segments |

### 🛣️ Roads & Street Elements

| Asset Pack | Location | Format | Count | UE5 Ready | Notes |
|---|---|---|---|---|---|
| **Retro3D Roads** | `buildings/retro3d/Road/Roads/` | GLB | Modular set | ✅ | Road segments, curves, intersections |
| **Retro3D Road Barriers** | `buildings/retro3d/Road/Road_barriers/` | GLB | 10+ | ✅ | Guardrails, jersey barriers |
| **Retro3D Rocks** | `buildings/retro3d/Road/Rocas/` | GLB | 10+ | ✅ | Roadside rocks/boulders |

### 🎨 Textures & Materials

| Asset Pack | Location | Format | Count | UE5 Ready | Notes |
|---|---|---|---|---|---|
| **Base Meshes Materials** | `buildings/base_meshes/models/` (per model) | Embedded in GLB | — | ✅ | PBR materials per asset |
| **Retro3D Materials** | `buildings/retro3d/*/Materials/` | PNG/JPG | 100+ | ✅ | Albedo, normal, roughness per pack |
| **Polygonal Mind Textures** | `buildings/polygonal_mind/PolygonalMind_OpenSource/*/Textures/` | PNG | 200+ | ✅ | PBR sets per asset pack |
| **LilySurfaceScraper** | `textures/lily_surface_scraper/` | Python/Blender | Tool | ✅ | Blender addon to import ambientcg/Polyhaven CC0 materials |

---

## Integration Checklist (Per Asset)

Before committing any asset to `Content/County/`:

- [ ] **License verified** — CC0 / public domain confirmed (check `LICENSE` or `License.md` in submodule root)
- [ ] **Format converted** — GLB/FBX/Blend → UE5 Static Mesh (`SM_`) or Skeletal Mesh (`SK_`)
- [ ] **Scale validated** — cm units (UE5 standard), pivot at logical origin
- [ ] **Collision added** — Simple convex/box collision (`UCX_` prefix), separate from render mesh
- [ ] **LODs generated** — At least LOD0-LOD2, or Nanite-enabled (UE5.9)
- [ ] **Materials authored** — PBR material instances (`MI_`) from base materials (`M_`), textures (`T_`) compressed/mipped
- [ ] **Naming convention** — `Content/County/<Family>/<Pack>/<Asset>` with prefixes (`SM_`, `SK_`, `MI_`, `M_`, `T_`, `BP_`, `DA_`, `A_`)
- [ ] **Asset manifest entry** — Added to `Docs/engineering/ASSET_MANIFEST.csv` with: source URL, author, license, hash, path, dimensions, collision profile, sockets, material families, VRAM estimate, LOD count, compatibility tags
- [ ] **Content validation** — Passes `Scripts/validate_assets.py` (no missing refs, valid sockets, non-zero bounds)

---

## Fresh Clone Reconstruction

```bash
# Clone main repo
git clone --recurse-submodules https://github.com/mflynn840/Dealership-simulator.git

# Or if already cloned without submodules:
cd Dealership-simulator
git submodule update --init --recursive --remote outside_resources/cc0
```

**Submodule URLs are pinned in `.gitmodules`** at repo root. Update with:
```bash
cd outside_resources/cc0
git submodule update --remote --merge
git commit -am "Update CC0 submodules to latest"
```

---

## Related Documentation

- **Asset Pipeline**: `Docs/engineering/ASSET_PIPELINE.md`
- **Art Direction**: `Docs/plan/ART_DIRECTION.md` (ART-02 Modular Asset Standard, ART-03 Initial District Content Bill)
- **Item Catalog**: `Docs/plan/ITEM_CATALOG.md` (CAT-03 Functional Starter Equipment)
- **Dependencies**: `Docs/engineering/DEPENDENCIES.md`
- **World Design**: `Docs/plan/WORLD_DESIGN.md` (WORLD-01 Initial World districts)