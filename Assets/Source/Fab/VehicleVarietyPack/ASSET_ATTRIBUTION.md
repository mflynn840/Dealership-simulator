# Vehicle Variety Pack provenance

- **Asset ID:** `fab:dc1ada50-2523-44b1-b0e2-a72d14076fb4`
- **Listing:** [Vehicle Variety Pack](https://www.fab.com/listings/dc1ada50-2523-44b1-b0e2-a72d14076fb4)
- **Creator:** Switchboard Studios
- **Listing publication date:** 2026-07-20; the Fab listing did not report a separate source-package version.
- **Acquired:** 2026-12-18 through the signed-in Fab integration in UE 5.9.
- **License:** Fab Standard License; Personal and Professional tiers were both listed free. The license does not require attribution. It allows incorporated content in a packaged Project and does not allow standalone source redistribution. The public Git repository therefore does not contain the downloaded package.
- **Source package location:** local Windows UE project `C:\EnterpriseCountyBuild\Content\VehicleVarietyPack`; not tracked in public Git.
- **Unreal version:** imported and asset-registry inspected in UE 5.9.0-61469031; the listing provides an install option for UE 5.8.
- **Import modifications:** none recorded. County-owned optimization or integration derivatives have not yet been created.
- **Validation:** source inventory and geometry inspected in the live UE 5.9 Editor. County Chaos movement, collision, driver fit, cockpit view, color handling, gameplay, cook, and packaged performance are NOT RUN.
- **Distribution:** source package remains local; the planned public release may contain only the cooked game with the assets incorporated, subject to the Fab EULA.

## Vehicle source meshes

Dimensions below are the UE skeletal-mesh reference-pose bounding box in centimeters (twice the reported half extents). Root pivot is the source `Vehicle_ROOT` bone at the mesh origin. All five models use `SK_Vehicle_Skeleton`, have one LOD, and expose the four wheel bones `Wheel_Front_Left`, `Wheel_Front_Right`, `Wheel_Rear_Right`, `Wheel_Rear_Left`. Each has its own source PhysicsAsset. These wheel bone names do not match the County starter chassis and require model-specific Chaos setup.

| Body | Unreal mesh path | Dimensions (X × Y × Z cm) | LOD0 vertices | Physics Asset | Material slots | Source package SHA-256 |
|---|---|---:|---:|---|---|---|
| Sports car | `/Game/VehicleVarietyPack/Skeletons/SK_SportsCar` | 436.08 × 224.18 × 113.19 | 85,711 | `SK_SportsCar_PhysicsAsset` | `M_Glass`, `M_Interior`, `M_Exterior`, `M_Underside` | `fc5481bde0d4268d2b23a15a6f02c64cb631f005625d431b2294805421bac0a3` |
| Hatchback | `/Game/VehicleVarietyPack/Skeletons/SK_Hatchback` | 394.23 × 180.10 × 123.60 | 38,802 | `SK_Hatchback_PhysicsAsset` | `Hatchback_UNDER`, `M_Hatchback_BODY`, `M_Hatchback_Interior`, `M_Hatchback_Windows` | `6da83809b57090ec15e1c7a67e81e8a531a74a6b3c4c7ede1924b3a17457e873` |
| Pickup | `/Game/VehicleVarietyPack/Skeletons/SK_Pickup` | 429.02 × 191.15 × 142.68 | 46,815 | `SK_Pickup_PhysicsAsset` | `Pickup_Body`, `Pickup_Interior`, `Pickup_Windows`, `Pickup_Under` | `f3a2e7f0958033e0ca55d71182efa47901a747e1512e9513756df315f1bf92fd` |
| SUV | `/Game/VehicleVarietyPack/Skeletons/SK_SUV` | 421.23 × 196.49 × 166.74 | 81,393 | `SK_SUV_PhysicsAsset` | `M_Under`, `M_Glass`, `M_Body`, `M_Interior` | `4fbf3bb77c4deed1631964c6d029135a440be0b6582cc1eb9726cbde55fd21e0` |
| Box truck | `/Game/VehicleVarietyPack/Skeletons/SK_Truck_Box` | 732.14 × 306.29 × 318.93 | 52,902 | `SK_Truck_Box_PhysicsAsset` | `M_BoxTruck_Exterior`, `M_BoxTruck_Interior`, `M_BoxTruck_Chassis`, `M_Truck_Box`, `M_BoxTruck_Glass`, `TX_Truck_Chassis_ncl1_1` | `54776c8a17b73f8771f07e6206ce5c47e9b49f38f9d798c474b5bf293e2dacc2` |

## Remaining required integration records

Before these meshes can count toward the dealership's distinct-body target, create County-owned derivatives under `Content/County/Vehicles/`, record parent asset IDs and derivative hashes, set or generate useful LODs, validate material-slot color parameters and wheel animation, map each to County handling and seat data, and pass Windows build, cook, gameplay, and rendered review. Preserve the original Fab imports only in the locally licensed project workspace.
