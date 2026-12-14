#!/usr/bin/env python3
"""Generate repeatable outer Landscape heightmaps from an editor export."""

from __future__ import annotations

import argparse
import json
from pathlib import Path

from county_world_terrain import read_core_heightmap, write_terrain_tiles


ROOT = Path(__file__).resolve().parents[1]
DEFAULT_CORE = ROOT / "Saved/CountyWorld/core_heightmap_cm.bin"
DEFAULT_OUTPUT = ROOT / "Saved/CountyWorld/TerrainTiles"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--core", type=Path, default=DEFAULT_CORE)
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT)
    args = parser.parse_args()

    core = read_core_heightmap(args.core)
    if (
        core.width != 2017
        or core.height != 2017
        or core.min_x_cm != -100800
        or core.min_y_cm != -100800
        or core.spacing_cm != 100
    ):
        raise SystemExit(
            "core export must be the full 2,017 × 2,017 sandbox Landscape at 100 cm spacing "
            "with its minimum corner at (-100,800, -100,800) cm"
        )

    manifest = write_terrain_tiles(core, args.output)
    manifest_path = args.output / "manifest.json"
    manifest_path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(f"Generated {len(manifest)} Landscape tiles under {args.output}")
    print(f"Manifest: {manifest_path}")
    print("The output is editor input; it has not been imported or saved to the Unreal map.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
