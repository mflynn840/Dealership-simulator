# Fab Asset Quick Reference - Agent Integration Guide

**For:** All AI agents working on Enterprise County  
**Source:** `Docs/engineering/fab_audit/FAB_ASSET_MANIFEST.md`  
**Audit Script:** `python3 Scripts/audit_dependencies.py`

---

## 🚨 CRITICAL: Read Before Integrating Any Asset

1. **Check ownership first** - `Docs/engineering/FRAMEWORK_USAGE.md` shows current system owners
2. **Don't duplicate** - Existing: Chaos Vehicles, Enhanced Input, CountyGameplayContracts, UVehicleSeatComponent
3. **Register dependencies** - Update `dependencies.json` → run `audit_dependencies.py` → build
4. **Preserve licenses** - Keep ASSET_ATTRIBUTION.md with every imported package

---

## ⚡ IMMEDIATE INTEGRATION (Core Systems)

| Package | Plugin/Module | Use For | Build.cs Add |
|---------|---------------|---------|--------------|
| **PCGEx** | `PCGEx` (plugin) | 200+ PCG nodes, data ops, graph debugging | `PCGEx`, `PCGExEditor` (editor only) |
| **Save Extension** | `SaveExtension` (plugin) | Advanced save/load, serialization, slots | `SaveExtension` |
| **Master HTTP Request** | `MasterHTTPRequest` (plugin) | REST/WebSocket, async HTTP, auth | `MasterHTTPRequest` |
| **Advanced Interaction System** | `AdvancedInteractionSystem` (plugin) | Focus, highlight, use, carry, examine | `AdvancedInteractionSystem` |

---

## 🏗️ WORLD BUILDING (Infrastructure)

| Package | Type | Use For | Notes |
|---------|------|---------|-------|
| **MetaRoad Free** | Assets + Blueprint | Spline roads, lanes, intersections, traffic | Core road system |
| **MetaRoad CitySample** | Assets | City Sample-styled roads | Matches City Sample aesthetic |
| **Prefabricator** | Plugin + Assets | Runtime prefabs, pooling, spawning | `Prefabricator` plugin |
| **Procedural Building Generator** | PCG Graphs | Footprint-driven building generation | Requires PCGEx |
| **Downtown West Modular** | Modular Meshes | Downtown buildings, facades, interiors | Snap-compatible |
| **Modular Building Set** | Modular Meshes | Core building kit - walls, floors, roofs | Foundation for all buildings |
| **Smart Tools Splines** | Editor Tools | Advanced spline editing, mesh deformation | Editor-only |
| **Mega Street Props** | Props | 100+ street furniture pieces | Decoration layer |
| **Traffic Signs VOL1** | Signs + Materials | US regulatory/warning/guide signs | Traffic system |
| **Road Markings** | Decals | Lane lines, arrows, crosswalks | Decal-based |
| **Open World Demo** | Reference | World Partition, HLOD, streaming | Study only |
| **Water Planes** | Materials + BP | Rivers, lakes, oceans, shorelines | Water system |

---

## 🚗 VEHICLES & CHARACTERS

| Package | Type | Use For | Integration |
|---------|------|---------|-------------|
| **City Sample Vehicles** | 13 Chaos Vehicles | Reference vehicles, interiors, physics | Adapt to CountyVehicleInterface |
| **Vehicle Variety Pack** | 5 Drivable Vehicles | Sports, hatchback, pickup, SUV, box truck | Free For Life license |
| **Vehicle Variety Pack Vol 2** | 4 Drivable Vehicles | Sedan, delivery truck, SUV, campervan | Free license |
| **Free American Sedans** | 3 Variants | Taxi, Police, Classic - liveries ready | Chaos ready |
| **Automotive Materials** | Materials | Car paint, glass, chrome, tires, interior | Substrate materials |
| **Animation Starter Pack** | Animations | Locomotion, combat, interaction | Manny/Quinn retarget |
| **Control Rig Samples** | Control Rigs | FK/IK, procedural, anim-driven rigs | Study/reference |
| **MetaHuman Fashion Starter** | Clothing | Shirts, pants, shoes, accessories | MetaHuman compatible |
| **Modern Woman** | Character | Female rigged character | MetaHuman topology |

---

## 🏪 INTERIORS & BUSINESSES

| Package | Type | Use For | Notes |
|---------|------|---------|-------|
| **50+ Interior Props Starter** | 50+ Props | Chairs, tables, shelves, decor, appliances | Free |
| **Free Furniture Pack** | Furniture | Residential/office - sofas, beds, desks | Free |
| **Industry Props Pack 6** | Industrial | Pallets, crates, machinery, shelving | Free |
| **Pipework Shop Sim Starter** | Store Props | Counters, pumps, booths, kitchen equip | Free |
| **Corner Store Sampler** | Convenience Store | Shelves, coolers, registers, products | Free |
| **Warehouse Starter** | Warehouse | **PAID** - Racks, forklifts, pallets | $24.99+ |
| **Warehouse (Quixel)** | Photoscanned | Surfaces, structures, debris, lighting | Free (Megascans) |
| **American Diner Pack** | Diner Interior | Booths, counter, kitchen, neon signage | Free sample |
| **Modern Kitchen Clutter** | Kitchen Detail | Utensils, appliances, containers, decor | Free |
| **Food Pack 01** | Food Items | Packaged goods, produce, meals, drinks | Free |

---

## 🔊 AUDIO & VFX

| Package | Type | Use For |
|---------|------|---------|
| **MetaSounds Game Examples** | MetaSound Patches | Synthesis, spatial, procedural audio patterns |
| **Free City & Nature Sounds** | Ambience Loops | Urban, suburban, nature, weather, interior |
| **Interface & Item Sounds** | UI Sounds | Clicks, hovers, notifications, pickup, equip |
| **Niagara Examples Pack** | Niagara Modules | Fire, smoke, water, magic, weather, UI particles |

---

## 📚 REFERENCE PROJECTS (Study Only - Don't Copy Architecture)

| Project | What to Learn |
|---------|---------------|
| **City Sample** | PCG biomes, crowds, traffic, MetaHuman integration |
| **Lyra Starter Game** | GAS, abilities, multiplayer, input, GameFeatures |
| **Game Animation Sample** | Motion Matching, Control Rig, layered animation |
| **Electric Dreams** | Lighting, materials, world partition, PCG |
| **Content Examples** | All engine features - rendering, physics, audio |
| **Cropout Sample** | Farming/economy, crop growth, seasons, NPC AI |
| **City Sample Buildings** | Modular building workflow, LODs, collision |
| **City Sample Crowds** | Mass AI, MetaHuman agents, navigation |

---

## ⚠️ PAID PACKAGES - REQUIRE AUTHORIZATION

| Package | Cost | Action |
|---------|------|--------|
| Warehouse Starter | From $24.99 | Verify free content exists first |
| Dialogue Tree & Quest System | From $79.99 | Evaluate free alternatives (StateTree, custom) |
| PCGEx Pro | $149.99 | Free version has 200+ nodes - start there |

---

## 📋 INTEGRATION CHECKLIST (Per Package)

```
[ ] 1. Download via Epic Games Launcher → Fab Library
[ ] 2. "Add to Project" → select EnterpriseCounty
[ ] 3. Verify import in Unreal Editor (Content/<ProjectPath>/)
[ ] 4. Create ASSET_ATTRIBUTION.md in package folder
[ ] 5. If plugin: Add to EnterpriseCounty.uproject Plugins[]
[ ] 6. If modules: Add to relevant Build.cs dependencies
[ ] 7. Run: python3 Scripts/audit_dependencies.py
[ ] 8. Build Editor target
[ ] 9. Test in PIE - verify no errors
[ ] 10. Document integration points in subsystem spec
```

---

## 🎯 QUICK DECISION TREE

```
Need procedural generation?        → PCGEx (FREE, essential)
Need advanced save system?         → Save Extension (FREE)
Need HTTP/WebSocket?               → Master HTTP Request (FREE)
Need interaction system?           → Advanced Interaction System (FREE)
Need roads/traffic?                → MetaRoad Free + CitySample Pack (FREE)
Need modular buildings?            → Downtown West + Modular Building Set (FREE)
Need drivable vehicles?            → Vehicle Variety Packs (FREE) + City Sample Vehicles (FREE)
Need character animations?         → Animation Starter Pack + Control Rig Samples (FREE)
Need MetaHuman clothing?           → MetaHuman Fashion Starter Kit (FREE)
Need interior props?               → Interior Props Starter + Free Furniture (FREE)
Need industrial/warehouse?         → Industry Props Pack 6 + Pipework + Quixel Warehouse (FREE)
Need store/diner props?            → Pipework Shop Sim + Corner Store + American Diner (FREE)
Need audio ambience?               → City & Nature Sounds (FREE)
Need UI sounds?                    → Interface & Item Sounds (FREE)
Need VFX references?               → Niagara Examples (FREE)
Need to study AAA patterns?        → City Sample, Lyra, Game Animation, Electric Dreams (FREE)
```

---

## 🔗 KEY FILES TO BOOKMARK

- **Full Manifest:** `Docs/engineering/fab_audit/FAB_ASSET_MANIFEST.md`
- **Dependency Registry:** `Docs/engineering/dependencies.json`
- **Framework Ownership:** `Docs/engineering/FRAMEWORK_USAGE.md`
- **Audit Script:** `Scripts/audit_dependencies.py`
- **Project Config:** `EnterpriseCounty.uproject`
- **Asset Pipeline:** `Docs/engineering/ASSET_PIPELINE.md`

---

## 📝 REMINDER

> **"Merely downloading packages or listing them in documentation does not satisfy this task. Execute the actual work."**

Every package in this reference must be:
1. **Acquired** (downloaded and added to project)
2. **Imported** (visible in Content Browser at specified path)
3. **Documented** (ASSET_ATTRIBUTION.md created)
4. **Registered** (dependencies.json updated if plugin/module)
5. **Validated** (audit_dependencies.py passes)
6. **Utilized** (actually used in gameplay systems, not just stored)

*Updated: 2026-12-14 | 50 packages cataloged | All free unless marked PAID*