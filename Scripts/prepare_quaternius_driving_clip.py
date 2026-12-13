#!/usr/bin/env python3
"""Extract one licensed Quaternius animation clip as a one-animation GLB for UE import."""

from __future__ import annotations

import argparse
import hashlib
import json
import struct
import sys
import zipfile
from pathlib import Path


GLB_MAGIC = b"glTF"
JSON_CHUNK = b"JSON"
DEFAULT_ANIMATION_NAME = "Driving_Loop"


def extract_animation(source_glb: bytes, animation_name: str = DEFAULT_ANIMATION_NAME) -> bytes:
    if len(source_glb) < 20:
        raise ValueError("Source GLB is too small")
    magic, version, declared_length = struct.unpack_from("<4sII", source_glb, 0)
    if magic != GLB_MAGIC or version != 2 or declared_length != len(source_glb):
        raise ValueError("Source is not a valid, complete glTF 2.0 binary file")

    chunks: list[tuple[bytes, bytes]] = []
    offset = 12
    document: dict[str, object] | None = None
    while offset < len(source_glb):
        if offset + 8 > len(source_glb):
            raise ValueError("Truncated GLB chunk header")
        chunk_length, chunk_type = struct.unpack_from("<I4s", source_glb, offset)
        offset += 8
        chunk = source_glb[offset : offset + chunk_length]
        if len(chunk) != chunk_length:
            raise ValueError("Truncated GLB chunk")
        offset += chunk_length
        chunks.append((chunk_type, chunk))
        if chunk_type == JSON_CHUNK:
            document = json.loads(chunk.decode("utf-8"))

    if document is None:
        raise ValueError("GLB has no JSON document")

    animations = document.get("animations")
    if not isinstance(animations, list):
        raise ValueError("GLB has no animation array")
    selected = [item for item in animations if item.get("name") == animation_name]
    if len(selected) != 1:
        raise ValueError(f"Expected exactly one {animation_name} animation; found {len(selected)}")

    document["animations"] = selected
    json_chunk = json.dumps(document, separators=(",", ":"), ensure_ascii=False).encode("utf-8")
    json_chunk += b" " * ((-len(json_chunk)) % 4)

    result = bytearray(struct.pack("<4sII", GLB_MAGIC, version, 0))
    for chunk_type, chunk in chunks:
        if chunk_type == JSON_CHUNK:
            chunk = json_chunk
        result.extend(struct.pack("<I4s", len(chunk), chunk_type))
        result.extend(chunk)
    struct.pack_into("<I", result, 8, len(result))
    return bytes(result)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path, help="Quaternius Universal Animation Library Standard ZIP")
    parser.add_argument("output", type=Path, help="Output path for the filtered GLB")
    parser.add_argument(
        "--animation", default=DEFAULT_ANIMATION_NAME,
        help=f"Exact animation name to extract (default: {DEFAULT_ANIMATION_NAME})",
    )
    args = parser.parse_args()

    try:
        with zipfile.ZipFile(args.archive) as archive:
            license_names = [name for name in archive.namelist() if name.endswith("/License.txt")]
            glb_names = [name for name in archive.namelist() if name.endswith("/Unreal-Godot/UAL1_Standard.glb")]
            if len(license_names) != 1 or len(glb_names) != 1:
                raise ValueError("Archive must contain one Standard License.txt and one Unreal-Godot UAL1_Standard.glb")
            license_text = archive.read(license_names[0]).decode("utf-8", "replace")
            if "CC0 1.0 Universal" not in license_text or "creativecommons.org/publicdomain/zero/1.0" not in license_text:
                raise ValueError("The archive does not contain the expected CC0 1.0 license notice")
            filtered_glb = extract_animation(archive.read(glb_names[0]), args.animation)
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_bytes(filtered_glb)
        print(f"Wrote {args.animation} to {args.output} ({len(filtered_glb)} bytes, SHA-256 {hashlib.sha256(filtered_glb).hexdigest()})")
        return 0
    except (OSError, zipfile.BadZipFile, ValueError, json.JSONDecodeError) as error:
        print(f"Could not prepare Quaternius driving animation: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
