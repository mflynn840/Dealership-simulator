# County streetlight mesh

- Asset: `lamp_post_01.glb`, the M3-org Base Meshes lamp post.
- Source: `outside_resources/cc0/buildings/base_meshes/models/lamp_post_01/lamp_post_01.glb`, from `M3-org/base-meshes` at submodule commit `2b944200d24c8a7caf698257a3047619d3ab9268`.
- License: CC0 1.0 Universal; the source submodule's `LICENSE` applies. CC0 permits commercial use, modification, and redistribution without attribution. Provenance is retained here and in `ASSET_MANIFEST.json`.
- Source SHA-256: `01849760cdfd5337b99243f5e61b8194262d647d3a7b0fbd71d2fa38b871d9b3`.
- Source geometry: 4,492 triangles; one untextured `DefaultMaterial`; no skeleton or animation. GLB local bounds are X `0.368 m`, Y `3.002 m`, Z `0.271 m`, with local Y up and the base at local Y `0`.
- County asset: `/Game/County/Environment/Meshes/StreetLights/lamp_post_01/StaticMeshes/SM_CountyLampPost01`.
- Import and placement: Unreal Engine 5.9 `AssetImportTask` imports the tracked GLB as a County-owned static mesh. `Scripts/unreal/replace_county_genlamp_poles.py` applies the existing County dark-metal material override, preserves each selected actor's XY position and yaw, aligns its base to the old cylinder base, and scales the imported mesh to a 580 cm world height.
- Windows UE 5.9 Editor import measured the mesh at 36.8025 × 27.0756 × 300.2247 cm before actor scaling. The saved map report confirms 65 canonical lamp replacements at 580 cm world height, unchanged XY/yaw/base elevation, and preserved actor collision state. Rendered appearance and gameplay obstruction checks still need review. The script does not replace or remove the four Buildings04 tower prefabs.
