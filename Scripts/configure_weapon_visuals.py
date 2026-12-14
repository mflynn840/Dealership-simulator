#!/usr/bin/env python3
"""Bind imported, license-cleared weapon meshes to County firearm definitions.

Run with the project editor open and the official local MCP server enabled:
    python3 Scripts/configure_weapon_visuals.py
"""

from __future__ import annotations

import json
import os
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Scripts"))

from capture_vehicle_review import UnrealMCP  # noqa: E402


def transform(x: float, y: float = 0.0, z: float = 0.0) -> dict[str, object]:
    return {
        "translation": {"x": x, "y": y, "z": z},
        "rotation": {"pitch": 0.0, "yaw": 0.0, "roll": 0.0},
        "scale3D": {"x": 1.0, "y": 1.0, "z": 1.0},
    }


WEAPONS = (
    {
        "definition": "DA_TrainingHandgun",
        "folder": "Pistol",
        "mesh": "SM_ServicePistol_Wood_4K",
        "muzzle": transform(16.5, 0.0, 0.0),
        "sight": transform(13.0, 0.0, 7.0),
        "right": transform(0.0, 0.0, -3.0),
        "left": transform(7.0, 0.0, -3.0),
        "support": False,
        "fp_scale": 1.0,
        "fp_grip": (32.0, 18.0, -12.0),
    },
    {
        "definition": "DA_TrainingShotgun",
        "folder": "PumpShotgun",
        "mesh": "SM_PumpShotgun_PBR",
        "muzzle": transform(68.0, 0.0, 0.0),
        "sight": transform(55.0, 0.0, 5.0),
        "right": transform(2.0, 0.0, -3.0),
        "left": transform(23.0, 0.0, -1.0),
        "support": True,
        "fp_scale": 0.85,
        "fp_grip": (38.0, 18.0, -12.0),
    },
    {
        "definition": "DA_TrainingRifle",
        "folder": "AK47",
        "mesh": "SM_AK47_PBR",
        "muzzle": transform(71.0, 0.0, 0.0),
        "sight": transform(25.0, 0.0, 12.0),
        "right": transform(9.0, 0.0, -7.0),
        "left": transform(25.0, 0.0, -3.0),
        "support": True,
        "fp_scale": 0.78,
        "fp_grip": (38.0, 18.0, -12.0),
    },
    {
        "definition": "DA_TrainingScopedRifle",
        "folder": "M700",
        "mesh": "SM_M700_PBR",
        "muzzle": transform(73.0, 0.0, -2.0),
        "sight": transform(17.0, 0.0, 4.0),
        "right": transform(-2.0, 0.0, -6.0),
        "left": transform(17.0, 0.0, -4.0),
        "support": True,
        "fp_scale": 0.80,
        "fp_grip": (38.0, 18.0, -12.0),
    },
    {
        "definition": "DA_TrainingAutomaticRifle",
        "folder": "MP5",
        "mesh": "SM_MP5_PBR",
        "muzzle": transform(41.0, 0.0, 3.0),
        "sight": transform(14.0, 0.0, 14.0),
        "right": transform(5.0, 0.0, -5.0),
        "left": transform(23.0, 0.0, -2.0),
        "support": True,
        "fp_scale": 0.93,
        "fp_grip": (38.0, 18.0, -12.0),
    },
)


def parse_properties(mcp: UnrealMCP, ref: str, names: list[str]) -> dict[str, object]:
    result = mcp.call(
        "EditorToolset.ObjectToolset.GetProperties",
        {"instance": {"refPath": ref}, "properties": names},
    )
    value = mcp.value(result)
    return json.loads(value) if isinstance(value, str) else value


def main() -> None:
    mcp = UnrealMCP(int(os.environ.get("COUNTY_UNREAL_MCP_PORT", "8036")))
    mcp.initialize()
    for weapon in WEAPONS:
        definition = f"/Game/County/Combat/Weapons/{weapon['definition']}.{weapon['definition']}"
        mesh_path = (
            f"/Game/County/Combat/WeaponSkins/Runtime/{weapon['folder']}/StaticMeshes/"
            f"{weapon['mesh']}/StaticMeshes/{weapon['mesh']}.{weapon['mesh']}"
        )
        mesh_ref = {"refPath": mesh_path}
        right = weapon["right"]
        values = {
            "WorldMesh": mesh_ref,
            "EquippedMesh": mesh_ref,
            "MuzzleTransform": weapon["muzzle"],
            "SightAlignmentTransform": weapon["sight"],
            "HandGripTransform": transform(
                -right["translation"]["x"],
                -right["translation"]["y"],
                -right["translation"]["z"],
            ),
            "RightHandGripTransform": right,
            "LeftHandGripTransform": weapon["left"],
            "bUseSupportHand": weapon["support"],
            "FirstPersonWeaponScale": weapon["fp_scale"],
            "FirstPersonHipGripOffset": {
                "x": weapon["fp_grip"][0],
                "y": weapon["fp_grip"][1],
                "z": weapon["fp_grip"][2],
            },
            "WorldMeshScale": 1.0,
        }
        mcp.call(
            "EditorToolset.ObjectToolset.SetProperties",
            {"instance": {"refPath": definition}, "values": json.dumps(values)},
        )
        mcp.call("EditorToolset.AssetToolset.SaveAsset", {"assetPath": definition.rsplit(".", 1)[0]})

        bounds = mcp.value(
            mcp.call("EditorToolset.StaticMeshToolset.GetBounds", {"mesh": mesh_ref})
        )
        props = parse_properties(
            mcp,
            definition,
            [
                "WorldMesh",
                "EquippedMesh",
                "RightHandGripTransform",
                "LeftHandGripTransform",
                "bUseSupportHand",
            ],
        )
        print(json.dumps({"weapon": weapon["definition"], "bounds": bounds, "definition": props}, sort_keys=True))


if __name__ == "__main__":
    main()
