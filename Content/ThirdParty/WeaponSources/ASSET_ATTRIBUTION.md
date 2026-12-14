---
noteId: "42b63e20f79a11f181810143f60e11b3"
tags: []

---

# Weapon source assets

All three sources below are CC0 1.0 and may be used and redistributed in the game. The exact local source files, generated GLB derivatives, and SHA-256 values are listed in `ASSET_HASHES.sha256`.

| Asset | Creator and source | License and source version | Imported derivative |
|---|---|---|---|
| Service pistol, wood grip | Mateusz Sadek, [Poly Haven](https://polyhaven.com/a/service_pistol) | CC0 1.0; 4K PBR source | `Content/County/Combat/WeaponSkins/Runtime/Pistol/` |
| AK-47, M700, MP5 | Stein Games, [Classic Weapons Pack](https://stein-indie.itch.io/classic-weapons-pack) | CC0 1.0; v1.5; 2K PBR textures | `Content/County/Combat/WeaponSkins/Runtime/{AK47,M700,MP5}/` |
| Pump shotgun | Tevy, [Pump Shotgun](https://tevy.dev/models/pump-shotgun) | CC0 1.0; pinned v1, 2026-10-30; 23,528 triangles; 1.04 m source length | `Content/County/Combat/WeaponSkins/Runtime/PumpShotgun/` |

## Preparation record

- The pistol derivative keeps the source's wood-grip variant and attached pistol parts; the second display variant, loose magazine and loose bullet are omitted.
- The long guns are rotated so the muzzle points along local +X, matching the existing firearm aim and muzzle convention. The source geometry and UVs are retained.
- The three Classic Weapons Pack materials are assembled from the included color, tangent-space normal, roughness, metallic and ambient-occlusion maps. The shotgun retains its source PBR textures. No new textures were painted.
- The source files are retained under `Content/ThirdParty/WeaponSources/`. Runtime assets are imported through Unreal Engine 5.9 Interchange. glTF meter units are converted by the UE importer to centimeter bounds; no extra import scale is applied.
- Preparation used Blender 4.5.17 and, for the meshopt/KTX2 shotgun source, the offline Khronos KTX decoder kept outside the repository. Neither tool is a game runtime dependency. `Scripts/unreal/prepare_weapon_visuals.py` reproduces the UE-compatible GLB derivatives.
- No paid asset was acquired. These are third-party fictional models, not physical firearm specifications.

CC0 source terms: [Creative Commons CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). Attribution is not required by CC0; the project keeps this notice for provenance and creator credit.
