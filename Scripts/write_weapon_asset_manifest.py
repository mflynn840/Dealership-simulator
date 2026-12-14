#!/usr/bin/env python3
"""Refresh the SHA-256 manifest for firearm source and derived model files."""

from __future__ import annotations

import hashlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "Content/ThirdParty/WeaponSources/ASSET_HASHES.sha256"
ASSET_ROOTS = (
    ROOT / "Content/ThirdParty/WeaponSources",
    ROOT / "Content/County/Combat/WeaponSkins/Source",
)
INCLUDED_SUFFIXES = {".bin", ".fbx", ".glb", ".gltf", ".jpg", ".png", ".txt"}


def main() -> None:
    paths = sorted(
        path
        for asset_root in ASSET_ROOTS
        for path in asset_root.rglob("*")
        if path.is_file() and path.suffix.lower() in INCLUDED_SUFFIXES and path != MANIFEST
    )
    lines = []
    for path in paths:
        digest = hashlib.sha256(path.read_bytes()).hexdigest()
        lines.append(f"{digest}  {path.relative_to(ROOT).as_posix()}")
    MANIFEST.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"Wrote {len(lines)} hashes to {MANIFEST.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
