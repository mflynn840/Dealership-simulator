# European Forest Environment source assets

- **European Forest Environment** by Blackridge — <https://www.fab.com/listings/c849e5f2-fb4a-4c22-ae57-36cb904a8a7c> — CC BY 4.0, <https://creativecommons.org/licenses/by/4.0/>.
- Fab describes the pack as 29 meshes and lists support through Unreal Engine 5.8. The selected tree assets were imported and opened in the project's UE 5.9 editor.
- This project retains the four leafy tree shapes at Big, Mid, and Small sizes, three grass clumps, three leafy bushes, and three rocks. Their source materials and required texture dependencies are included. Demo maps, road meshes, and unrelated textures are omitted.
- All 21 selected source meshes remain unchanged under `Content/German_Forest/`. County-owned copies are placed under `/Game/County/Environment/Trees/Meshes/` for trees and `/Game/County/Environment/Meshes/Foliage/` for grass, bushes, and rocks. Tree copies receive generated LODs; the other copies retain their source LOD setup. Source pivots and materials are preserved.
- Grass clumps, bushes, and rocks are positioned with yaw-only transforms, landscape-height placement, disabled collision, and no navigation influence. Tree rotation uses the project's source-bounds correction so trunks stay upright.

The exact imported source `.uasset` hashes are in `ASSET_HASHES.sha256`.
