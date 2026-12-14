#!/usr/bin/env python3
"""Prepare the MakeHuman CC0 GLBs for Unreal's Interchange importer.

The upstream exports contain several skinned meshes in one GLB. Unreal's
Interchange importer gives identically named morphs unique fallback names when
those duplicate morph catalogs live on separate meshes. This pass combines the
body, eyes, brows, lashes, teeth and tongue as material sections on one
skeletal mesh, so the authored morph names survive. Other assets only need the
root bone's case normalized to match the project's UE mannequin skeleton.

Only JSON references and equivalent packed morph buffers are changed. Existing
geometry, textures, skin weights, non-zero morph deltas, and source materials
are retained byte-for-byte. Unreal's glTF parser rejects implicit and sparse
morph accessors on some imported garments, so preparation expands sparse
channels without changing their values and materializes implicit zero-only
channels as explicit zero buffers. Original upstream files and their license records remain under
Content/ThirdParty/MakeHuman_CC0/Source.
"""

from __future__ import annotations

import hashlib
import json
import struct
from pathlib import Path
from typing import Any


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "Content/ThirdParty/MakeHuman_CC0/Source"
OUTPUT = ROOT / "Content/County/Characters/MakeHuman/ImportSources"
EXPECTED_TARGET_COUNT = 92


def read_glb(path: Path) -> tuple[dict[str, Any], bytes, int]:
	data = path.read_bytes()
	magic, version, declared_length = struct.unpack_from("<4sII", data, 0)
	if magic != b"glTF" or version != 2 or declared_length != len(data):
		raise ValueError(f"Unsupported or malformed GLB: {path}")
	json_length, json_type = struct.unpack_from("<I4s", data, 12)
	if json_type != b"JSON":
		raise ValueError(f"GLB has no leading JSON chunk: {path}")
	json_start = 20
	json_end = json_start + json_length
	metadata = json.loads(data[json_start:json_end].decode("utf-8").rstrip(" \t\r\n\0"))
	if json_end == len(data):
		return metadata, b"", json_length
	if json_end + 8 > len(data):
		raise ValueError(f"Incomplete GLB binary chunk: {path}")
	binary_length, binary_type = struct.unpack_from("<I4s", data, json_end)
	if binary_type != b"BIN\0" or json_end + 8 + binary_length != len(data):
		raise ValueError(f"Unsupported GLB chunk layout: {path}")
	return metadata, data[json_end + 8 : json_end + 8 + binary_length], json_length


def write_glb(path: Path, metadata: dict[str, Any], binary: bytes) -> None:
	json_bytes = json.dumps(metadata, ensure_ascii=False, separators=(",", ":")).encode("utf-8")
	json_bytes += b" " * ((-len(json_bytes)) % 4)
	chunks = [struct.pack("<I4s", len(json_bytes), b"JSON"), json_bytes]
	if binary:
		padded_binary = binary + b"\0" * ((-len(binary)) % 4)
		chunks.extend((struct.pack("<I4s", len(padded_binary), b"BIN\0"), padded_binary))
	length = 12 + sum(map(len, chunks))
	path.parent.mkdir(parents=True, exist_ok=True)
	path.write_bytes(struct.pack("<4sII", b"glTF", 2, length) + b"".join(chunks))


def normalize_root(metadata: dict[str, Any]) -> None:
	roots = [node for node in metadata["nodes"] if node.get("name") == "Root"]
	if len(roots) != 1:
		raise ValueError(f"Expected one Root bone, got {len(roots)}")
	roots[0]["name"] = "root"


def materialize_implicit_zero_morphs(metadata: dict[str, Any], binary: bytes) -> tuple[bytes, int]:
    """Give UE's Interchange importer valid buffers for zero-only morph channels."""
    component_sizes = {5120: 1, 5121: 1, 5122: 2, 5123: 2, 5125: 4, 5126: 4}
    component_counts = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}
    new_views = 0
    buffer = bytearray(binary)
    buffer_views = metadata.setdefault("bufferViews", [])
    seen_accessors: set[int] = set()

    for mesh in metadata.get("meshes", []):
        for primitive in mesh.get("primitives", []):
            for target in primitive.get("targets", []):
                for accessor_index in target.values():
                    if accessor_index in seen_accessors:
                        continue
                    seen_accessors.add(accessor_index)
                    accessor = metadata["accessors"][accessor_index]
                    if "bufferView" in accessor or "sparse" in accessor:
                        continue

                    try:
                        element_size = component_sizes[accessor["componentType"]] * component_counts[accessor["type"]]
                    except KeyError as exc:
                        raise ValueError(f"Unsupported zero morph accessor {accessor_index}: {accessor}") from exc

                    buffer.extend(b"\0" * ((-len(buffer)) % 4))
                    byte_offset = len(buffer)
                    byte_length = accessor["count"] * element_size
                    buffer.extend(b"\0" * byte_length)
                    buffer_views.append({"buffer": 0, "byteOffset": byte_offset, "byteLength": byte_length, "target": 34962})
                    accessor["bufferView"] = len(buffer_views) - 1
                    new_views += 1

    if metadata.get("buffers"):
        metadata["buffers"][0]["byteLength"] = len(buffer)
    return bytes(buffer), new_views


def materialize_sparse_morphs(metadata: dict[str, Any], binary: bytes) -> tuple[bytes, int]:
    """Expand sparse glTF morph accessors for UE Interchange compatibility.

    UE 5.9's importer ignores sparse POSITION accessors on the generated
    occupation garments. This writes the same base-plus-overrides values as a
    tightly packed accessor and leaves the skin, materials, and shape deltas
    unchanged. Implicit all-zero accessors remain the responsibility of
    ``materialize_implicit_zero_morphs``.
    """
    component_formats = {5120: ("b", 1), 5121: ("B", 1), 5122: ("h", 2),
                         5123: ("H", 2), 5125: ("I", 4), 5126: ("f", 4)}
    component_counts = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}
    buffer = bytearray(binary)
    buffer_views = metadata.setdefault("bufferViews", [])
    accessors = metadata.get("accessors", [])
    seen_accessors: set[int] = set()
    rewritten = 0

    def view_slice(view_index: int, relative_offset: int, length: int) -> bytes:
        view = buffer_views[view_index]
        start = view.get("byteOffset", 0) + relative_offset
        end = start + length
        if start < 0 or end > len(buffer):
            raise ValueError(f"Buffer view {view_index} reads outside the GLB binary")
        return bytes(buffer[start:end])

    for mesh in metadata.get("meshes", []):
        for primitive in mesh.get("primitives", []):
            for target in primitive.get("targets", []):
                for accessor_index in target.values():
                    if accessor_index in seen_accessors:
                        continue
                    seen_accessors.add(accessor_index)
                    accessor = accessors[accessor_index]
                    sparse = accessor.get("sparse")
                    if not sparse:
                        continue
                    try:
                        fmt, component_size = component_formats[accessor["componentType"]]
                        component_count = component_counts[accessor["type"]]
                    except KeyError as exc:
                        raise ValueError(f"Unsupported sparse morph accessor {accessor_index}: {accessor}") from exc

                    element_size = component_size * component_count
                    count = accessor["count"]
                    dense = bytearray(count * element_size)
                    if "bufferView" in accessor:
                        view = buffer_views[accessor["bufferView"]]
                        source_stride = view.get("byteStride", element_size)
                        source_offset = accessor.get("byteOffset", 0)
                        for element_index in range(count):
                            dense_start = element_index * element_size
                            dense[dense_start:dense_start + element_size] = view_slice(
                                accessor["bufferView"], source_offset + element_index * source_stride, element_size)

                    sparse_indices = sparse["indices"]
                    try:
                        index_fmt, index_size = component_formats[sparse_indices["componentType"]]
                    except KeyError as exc:
                        raise ValueError(f"Unsupported sparse morph indices in accessor {accessor_index}") from exc
                    index_view_index = sparse_indices["bufferView"]
                    index_view_offset = buffer_views[index_view_index].get("byteOffset", 0)
                    index_offset = sparse_indices.get("byteOffset", 0)
                    values = sparse["values"]
                    value_view_index = values["bufferView"]
                    value_view_offset = buffer_views[value_view_index].get("byteOffset", 0)
                    value_offset = values.get("byteOffset", 0)

                    for sparse_index in range(sparse["count"]):
                        packed_index = view_slice(index_view_index, index_offset + sparse_index * index_size, index_size)
                        vertex_index = struct.unpack("<" + index_fmt, packed_index)[0]
                        if vertex_index >= count:
                            raise ValueError(f"Sparse morph index {vertex_index} exceeds accessor {accessor_index} count {count}")
                        value_bytes = view_slice(value_view_index, value_offset + sparse_index * element_size, element_size)
                        dense_start = vertex_index * element_size
                        dense[dense_start:dense_start + element_size] = value_bytes

                    buffer.extend(b"\0" * ((-len(buffer)) % 4))
                    byte_offset = len(buffer)
                    buffer.extend(dense)
                    buffer_views.append({"buffer": 0, "byteOffset": byte_offset,
                                         "byteLength": len(dense), "target": 34962})
                    accessor["bufferView"] = len(buffer_views) - 1
                    accessor["byteOffset"] = 0
                    accessor.pop("sparse", None)
                    rewritten += 1

    if metadata.get("buffers"):
        metadata["buffers"][0]["byteLength"] = len(buffer)
    return bytes(buffer), rewritten


def prepare_occupation_wardrobe_glb(path: Path) -> dict[str, str | int]:
    """Normalize a generated role garment and materialize its complete morph catalog."""
    metadata, binary, _ = read_glb(path)
    if not metadata.get("meshes") or not metadata.get("skins"):
        raise ValueError(f"Expected a skinned occupation garment: {path}")
    names = metadata["meshes"][0].get("extras", {}).get("targetNames", [])
    if len(names) != EXPECTED_TARGET_COUNT or len(set(names)) != len(names):
        raise ValueError(f"{path.name} has an incomplete or duplicate morph catalog")
    roots = [node for node in metadata["nodes"] if node.get("name", "").lower() == "root"]
    if len(roots) != 1:
        raise ValueError(f"Expected one root bone in {path.name}, got {len(roots)}")
    if roots[0]["name"] != "root":
        normalize_root(metadata)
    binary, sparse_morphs = materialize_sparse_morphs(metadata, binary)
    binary, zero_morphs = materialize_implicit_zero_morphs(metadata, binary)
    write_glb(path, metadata, binary)
    return {
        "output": str(path.resolve().relative_to(ROOT)),
        "output_sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
        "named_morph_targets": len(names),
        "materialized_sparse_morphs": sparse_morphs,
        "materialized_zero_morphs": zero_morphs,
    }


def prepare_base() -> dict[str, str | int]:
	metadata, binary, _ = read_glb(SOURCE / "base_body.glb")
	mesh_nodes = [node for node in metadata["nodes"] if "mesh" in node and "skin" in node]
	if len(mesh_nodes) != 6:
		raise ValueError(f"Expected six base/face meshes, got {len(mesh_nodes)}")
	if len({node["skin"] for node in mesh_nodes}) != 1:
		raise ValueError("Base and face meshes do not share one skin")

	meshes = metadata["meshes"]
	first = meshes[mesh_nodes[0]["mesh"]]
	names = first.get("extras", {}).get("targetNames", [])
	if len(names) != EXPECTED_TARGET_COUNT or len(set(names)) != len(names):
		raise ValueError("The base GLB does not have its complete, unique named morph catalog")
	primitives = []
	for node in mesh_nodes:
		mesh = meshes[node["mesh"]]
		if mesh.get("extras", {}).get("targetNames") != names:
			raise ValueError(f"Morph ordering differs on {node.get('name')}")
		if node.get("translation") or node.get("rotation") or node.get("scale"):
			raise ValueError(f"Unexpected transform on skinned mesh node {node.get('name')}")
		primitives.extend(mesh["primitives"])

	merged = dict(first)
	merged["name"] = "CountyHumanBodyAndFace"
	merged["primitives"] = primitives
	# The exporter places all parts in the same bind space. Preserve all material
	# sections and material indices while attaching the merged mesh once.
	for node in mesh_nodes:
		node.pop("mesh", None)
	mesh_nodes[0]["mesh"] = 0
	metadata["meshes"] = [merged]
	normalize_root(metadata)
	binary, zero_morph_buffers = materialize_implicit_zero_morphs(metadata, binary)

	path = OUTPUT / "SK_CountyHumanBase.glb"
	write_glb(path, metadata, binary)
	return {
		"source": "base_body.glb",
		"output": str(path.relative_to(ROOT)),
		"source_sha256": hashlib.sha256((SOURCE / "base_body.glb").read_bytes()).hexdigest(),
		"output_sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
		"combined_source_meshes": len(mesh_nodes),
		"material_sections": len(primitives),
		"named_morph_targets": len(names),
		"materialized_zero_morph_buffers": zero_morph_buffers,
	}


def prepare_single(source_name: str, output_name: str) -> dict[str, str | int]:
	source_path = SOURCE / source_name
	metadata, binary, _ = read_glb(source_path)
	if not metadata.get("meshes") or not metadata.get("skins"):
		raise ValueError(f"Expected a skinned mesh in {source_name}")
	for mesh in metadata["meshes"]:
		names = mesh.get("extras", {}).get("targetNames", [])
		if len(names) != EXPECTED_TARGET_COUNT or len(set(names)) != len(names):
			raise ValueError(f"{source_name} has an incomplete or duplicate morph catalog")
	normalize_root(metadata)
	binary, zero_morph_buffers = materialize_implicit_zero_morphs(metadata, binary)
	path = OUTPUT / output_name
	write_glb(path, metadata, binary)
	return {
		"source": source_name,
		"output": str(path.relative_to(ROOT)),
		"source_sha256": hashlib.sha256(source_path.read_bytes()).hexdigest(),
		"output_sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
		"named_morph_targets": EXPECTED_TARGET_COUNT,
		"materialized_zero_morph_buffers": zero_morph_buffers,
	}


def main() -> None:
	if not SOURCE.is_dir():
		raise SystemExit(f"Missing checked-in asset sources: {SOURCE}")
	report: dict[str, Any] = {
		"format_version": 1,
		"upstream": "kblood/CharacterCreator generated CC0 asset output",
		"base": prepare_base(),
		"assets": [],
	}
	assets = [
		("clothing_tshirt.glb", "SK_CountyHumanTShirt.glb"),
		("clothing_shirt.glb", "SK_CountyHumanShirt.glb"),
		("clothing_hoodie.glb", "SK_CountyHumanHoodie.glb"),
		("clothing_jacket.glb", "SK_CountyHumanJacket.glb"),
		("clothing_polo.glb", "SK_CountyHumanPolo.glb"),
		("clothing_jeans.glb", "SK_CountyHumanJeans.glb"),
		("clothing_shorts.glb", "SK_CountyHumanShorts.glb"),
		("clothing_cargo_pants.glb", "SK_CountyHumanCargoPants.glb"),
		("clothing_wool_pants.glb", "SK_CountyHumanWoolPants.glb"),
		("clothing_harem_pants.glb", "SK_CountyHumanHaremPants.glb"),
		("clothing_shoes.glb", "SK_CountyHumanShoes.glb"),
		("clothing_boots.glb", "SK_CountyHumanBoots.glb"),
		("clothing_tbar_shoes.glb", "SK_CountyHumanTbarShoes.glb"),
		("clothing_ankle_boots.glb", "SK_CountyHumanAnkleBoots.glb"),
		("clothing_hero_boots.glb", "SK_CountyHumanHeroBoots.glb"),
		("clothing_hat_cloche.glb", "SK_CountyHumanHatCloche.glb"),
		("clothing_hat_uncle_joshi.glb", "SK_CountyHumanHatUncleJoshi.glb"),
		("clothing_hat_xmas.glb", "SK_CountyHumanHatXmas.glb"),
		("clothing_hat_newsboy.glb", "SK_CountyHumanHatNewsboy.glb"),
		("clothing_hat_cap.glb", "SK_CountyHumanHatCap.glb"),
	]
	assets.extend(
		(name, "SK_CountyHuman" + name.removeprefix("hair_").removesuffix(".glb").title().replace("_", "") + ".glb")
		for name in sorted(path.name for path in SOURCE.glob("hair_*.glb"))
	)
	report["assets"] = [prepare_single(source, output) for source, output in assets]
	report_path = OUTPUT / "asset-preparation-report.json"
	report_path.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
	print(json.dumps(report, indent=2))


if __name__ == "__main__":
	main()
