# Town Hall restroom fixtures

The toilet and washbasin are adapted from Elbolillo's [Bath Hygiene](https://sketchfab.com/3d-models/bath-hygiene-208f434fab0f4d918afd4dc1e27ed9ac) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The upstream GLB embeds its attribution and license. Its location inside the Retro3D inventory does not alter the individual license. CC BY 4.0 permits commercial use and redistribution with the required credit, license link, and indication of changes. The packaged environment credits carry that attribution.

The derivatives extract one toilet body and seat and one washbasin assembly, bake the original node transforms, preserve the selected PBR materials, normalize size, and move each pivot to the bottom center. The original bundle is retained in the Retro3D submodule.

| Mesh | Intended size in centimeters | Unreal location |
| --- | --- | --- |
| SM_TownHallToilet | 43 wide × 74 deep × 79 tall | /Game/County/Environment/TownHall/Fixtures |
| SM_TownHallBasin | 60 wide × 47 deep × 89 tall | /Game/County/Environment/TownHall/Fixtures |

UE 5.9 Interchange imports from the checked-in GLBs at meter scale. The fixtures are static, use native static-mesh collision and material slots, and require no skeleton or physics asset. Fixture lighting, material appearance, LOD cost, and packaged validation require the rendered acceptance pass.

Hashes (SHA-256)

- Upstream `outside_resources/cc0/buildings/retro3d/Furniture/bath_hygiene.glb` — `a7ced9d3173c7f561e27e8fa62ac63b2660b5e418fba3b4550fbeffbfacd649d`
- `SM_TownHallToilet.glb` — `e911058a1f25d4ebc1102c10f4216bdc5b7cef63b8beab77e2dfa7c17713e918`
- `SM_TownHallBasin.glb` — `4f5a996693c0502a1fc901af9954bad876346091e523c225b593a7cba1a148bf`
