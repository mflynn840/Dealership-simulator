---
noteId: "08fb51e0fa7211f19106c51aaa70b593"
tags: []

---

# Weapon presentation audit

The range uses five authored weapon definitions. The 20 catalog entries derive their geometry and hand contacts from those definitions. Each entry carries its own inventory ID, mesh scale multiplier, and default attachments. Check each entry in both views even when it shares a mesh with another entry.

| Range profile | Source mesh | Source length | Catalog entries using the profile |
|---|---|---:|---|
| Training handgun | `SM_ServicePistol_Wood_4K` | 24.02 cm | `pistol_service_9mm`, `pistol_compact_380`, `pistol_tactical_45`, `pistol_magnum_357`, `pistol_auto_9mm` |
| Training shotgun | `SM_PumpShotgun_PBR` | 104.34 cm | `shotgun_field_12g`, `shotgun_breacher_12g`, `shotgun_coach_double`, `shotgun_sport_semi`, `shotgun_slug_carbine` |
| Training automatic rifle | `SM_MP5_PBR` | 71.48 cm | `smg_mp5_9mm`, `smg_micro_pdw`, `smg_heavy_10mm` |
| Training rifle | `SM_AK47_PBR` | 103.06 cm | `carbine_m4_556`, `carbine_saw_lmg`, `rifle_ak47_762`, `rifle_dmr_308` |
| Training scoped rifle | `SM_M700_PBR` | 105.74 cm | `rifle_ranch_3030`, `rifle_m700_3006`, `rifle_amr_338` |

Lengths are the longitudinal position accessor extent in the checked-in GLB files under `Content/County/Combat/WeaponSkins/Source/UECompatible`, converted from meters. None of the five files specifies a node scale. Compare imported mesh bounds and displayed scale in Unreal before using these measurements as visual evidence. The variants still share base silhouettes, including the handgun entry named as a revolver and the shotgun entry named as a double barrel.

The firearm data asset supplies right and support hand contacts along with sight and muzzle transforms. Pickup and held world meshes use the same authored scale. The held actor keeps unit scale when attached to a character, so the character's scale does not enlarge the gun. The camera copy retains a separately authored scale and drives local muzzle presentation. Projectile origin and muzzle obstruction use the scaled world mesh for all player views. Catalog weapons replicate their stable IDs and the equipped pawn, so clients can reconstruct the same definition and attach it to the pawn's presentation mesh.

An on-foot sprint request cancels fire, aim, and reload before playing the holster. Releasing Shift during the holster finishes storage without starting sprint. The reload timer and holster timer are canceled when equipment is put away during death or possession changes. The stored actor remains in the same inventory slot, including its magazine. Explicit slot or cycle selection is required to draw it again. The CharacterMovementComponent applies an authoritative speed multiplier and the character exposes `IsSprinting` to the animation graph. Holstering uses a configured clip when present and otherwise reverses the existing equip clip.

## Verification gates

- `EnterpriseCounty.Combat.Equipment.SprintHolsterAndInterruptions` exercises the controller-owned equipment flow in an isolated game world, including a released Shift, repeated Shift requests, ammunition preservation, and re-equip.
- `EnterpriseCounty.Combat.Firearm.Definitions`, `EnterpriseCounty.Overhaul.WeaponsImpactAndPolice`, and `EnterpriseCounty.Combat.Firearm.FirstPersonViewmodelFollowsCameraAndRestoresThirdPerson` provide definition, catalog, and pose checks. They require the Windows Editor build.
- Visual acceptance still requires snapshots and recordings of the range weapons and catalog entries with both supported body shapes, reload and holster hand contact, upper body locomotion layering, crouch, jump, death, vehicle handoff, and remote observer replication. Distinct silhouettes for the catalog variants require matching authored assets. Existing locomotion is reused for the unarmed sprint, and a dedicated authored sprint pose still needs in-game evaluation.
