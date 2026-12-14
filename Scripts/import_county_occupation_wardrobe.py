#!/usr/bin/env python3
"""Import role clothing through Unreal Interchange and enable morph-safe materials.

First run `python3 Scripts/generate_county_occupation_wardrobe.py`, then run this
script while the loopback Unreal MCP server is active. It reimports each skinned
mesh on the shared MakeHuman skeleton and reparents its imported material
instances to the project-owned material that has Morph Targets usage enabled.
"""

from __future__ import annotations

import json
import os
from pathlib import Path

from capture_vehicle_review import UnrealMCP


ROOT = Path(__file__).resolve().parents[1]
MCP_PORT = int(os.environ.get("COUNTY_UNREAL_MCP_PORT", "8012"))
SKELETON = (
    "/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanBase/"
    "SkeletalMeshes/SK_CountyHuman_Skeleton.SK_CountyHuman_Skeleton"
)
WARDROBE_ROOT = Path(
    "Content/County/Characters/MakeHuman/ImportSources/CountyWardrobe"
)
ASSET_ROOT = (
    "/Game/County/Characters/MakeHuman/Runtime/CountyWardrobe"
)
MORPH_MATERIAL = (
    "/Game/County/Characters/MakeHuman/Runtime/CountyWardrobe/Materials/"
    "M_CountyClothingMorphs.M_CountyClothingMorphs"
)
MESHES = (
    "SK_CountyPoliceUniformShirt",
    "SK_CountyParamedicUniformPolo",
    "SK_CountyJudgeCourtRobe",
    "SK_CountyStreetwearHoodie",
)


def tool(mcp: UnrealMCP, name: str, arguments: dict) -> object:
    return mcp.value(mcp.call(name, arguments))


def material_parent(mcp: UnrealMCP, material_path: str) -> str:
    values = tool(
        mcp,
        "EditorToolset.ObjectToolset.GetProperties",
        {"instance": {"refPath": material_path}, "properties": ["Parent"]},
    )
    return json.loads(values)["Parent"]["refPath"]


def ensure_morph_material(mcp: UnrealMCP) -> None:
    material_ref = {"refPath": MORPH_MATERIAL}
    values = tool(
        mcp,
        "EditorToolset.ObjectToolset.GetProperties",
        {"instance": material_ref, "properties": ["bUsedWithMorphTargets"]},
    )
    if not json.loads(values)["bUsedWithMorphTargets"]:
        tool(
            mcp,
            "EditorToolset.ObjectToolset.SetProperties",
            {
                "instance": material_ref,
                "values": json.dumps({"bUsedWithMorphTargets": True}),
            },
        )
        tool(
            mcp,
            "EditorToolset.AssetToolset.SaveAsset",
            {"assetPath": MORPH_MATERIAL.rsplit(".", 1)[0]},
        )


def import_mesh(mcp: UnrealMCP, asset_name: str) -> None:
    source = ROOT / WARDROBE_ROOT / f"{asset_name}.glb"
    folder = f"{ASSET_ROOT}/{asset_name}/SkeletalMeshes"
    mesh_path = f"{folder}/{asset_name}.{asset_name}"
    tool(
        mcp,
        "EditorToolset.SkeletalMeshToolset.ImportFile",
        {
            "folderPath": folder,
            "assetName": asset_name,
            "sourceFile": str(source),
            "skeleton": {"refPath": SKELETON},
            "bImportMaterials": True,
            "bImportTextures": True,
            "bImportAnimations": False,
            "bCreatePhysicsAsset": False,
            "bReplaceExisting": True,
            "bSave": True,
        },
    )

    slots = tool(
        mcp,
        "EditorToolset.SkeletalMeshToolset.GetMaterialSlots",
        {"mesh": {"refPath": mesh_path}},
    )
    if not slots:
        raise RuntimeError(f"{asset_name} imported without material slots")
    for slot in slots:
        material = tool(
            mcp,
            "EditorToolset.SkeletalMeshToolset.GetMaterial",
            {"mesh": {"refPath": mesh_path}, "slotName": slot},
        )
        material_path = material["refPath"]
        if material_parent(mcp, material_path) != MORPH_MATERIAL:
            tool(
                mcp,
                "EditorToolset.MaterialInstanceToolset.SetParent",
                {
                    "instance": {"refPath": material_path},
                    "parent": {"refPath": MORPH_MATERIAL},
                },
            )
            tool(
                mcp,
                "EditorToolset.AssetToolset.SaveAsset",
                {"assetPath": material_path.rsplit(".", 1)[0]},
            )
        parent = material_parent(mcp, material_path)
        if parent != MORPH_MATERIAL:
            raise RuntimeError(f"{material_path} did not retain the morph-safe parent")
    print(f"Imported {asset_name} on the shared skeleton; {len(slots)} materials use the morph-safe parent.")


def main() -> int:
    for asset_name in MESHES:
        if not (ROOT / WARDROBE_ROOT / f"{asset_name}.glb").is_file():
            raise SystemExit(
                f"Missing generated mesh {asset_name}.glb; run the wardrobe generator first"
            )
    mcp = UnrealMCP(MCP_PORT)
    mcp.initialize()
    if tool(mcp, "EditorToolset.EditorAppToolset.IsPIERunning", {}):
        raise SystemExit("Stop PIE before importing wardrobe assets through Interchange")
    ensure_morph_material(mcp)
    for asset_name in MESHES:
        import_mesh(mcp, asset_name)
    print(f"Wardrobe import finished through loopback Unreal MCP port {MCP_PORT}.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
