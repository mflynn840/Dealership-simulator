---
noteId: "46060610f8f211f1b861c33cdc2f50c7"
tags: []

---

# Asset Registry — Enterprise County

> Asset source, license, imported location, intended usage, dependencies,
> modification history, performance considerations, and actual in-game usage.
> Updated by Asset Management & Licensing department. Fab imports verified
> against Docs/engineering/fab_audit/ provenance.

## Status: initial inventory (2026-12-16)

| Content area | Source | License status | Notes |
|---|---|---|---|
| Content/Fab/ | Fab imports | Verify per-item (see fab_audit) | Imported packages; provenance records in Docs/engineering/fab_audit/ |
| Content/Buildings04/ | Fab/internal | To verify | Building assets |
| Content/Characters/ | Internal/template | UE template heritage | Male/female body compatibility required |
| Content/Desktop_Trees_60/ | Fab | To verify | Foliage |
| Content/Foliage_Vol01/ | Fab | To verify | Foliage |
| Content/OldFurniturePack_01/ | Fab | To verify | Interior props |
| Content/SM_Roads_05/ | Fab/internal | To verify | Road meshes |
| Content/ThirdParty/, ThirdPartyNotices/ | Third-party | See notices | License notices present |
| Content/Variant_* (5 folders) | UE template | Template license | Quarantine candidates (A003) |
| Content/Vehicles/, VehicleTemplate/ | Internal/Chaos Vehicles | Internal | Vehicle platform |
| Content/County/ | Internal | Internal | Maps, Blueprints, World Partition |
| Content/LevelPrototyping/ | UE template | Template license | Prototyping primitives |
| Content/Input/ | Internal | Internal | Enhanced Input assets |

## Rules

- No paid asset purchases or new licensing terms without explicit owner authorization.
- Every new import records: source URL/package, license, attribution, import
  settings, LOD/Nanite budget, skeleton/material dependencies, and in-game usage.
- Animation sets must pass provenance, license, skeleton, quality, and visual
  tests per the owner-approved animation bar (free Fab sets preferred;
  create-from-scratch fallback documented).
- Unknown or mixed licensing terms are not approval; flag in BLOCKERS.md.

## Open verification tasks

- Full Fab provenance cross-check against Docs/engineering/fab_audit/ (Wave 2).
- Variant_* template content license confirmation for shipping (A003/A013).
- Voice asset register to be created when AI voice pipeline starts (Section 12).
