"""Export the sandbox terrain and import one north-edge seam pilot.

Launch through Scripts/run_editor.sh with -ExecutePythonScript after the shared
editor session has been handed off. The script keeps the editor open and does
not save the level, so the imported seam can be reviewed before full generation.
"""

from __future__ import annotations

import json
import os
import runpy
import sys
from pathlib import Path

import unreal  # type: ignore[import-not-found]


PROJECT_ROOT = Path(__file__).resolve().parents[2]
SCRIPTS_DIR = PROJECT_ROOT / "Scripts"
sys.path.insert(0, str(SCRIPTS_DIR))

from county_world_terrain import read_core_heightmap, write_terrain_tiles  # noqa: E402


def _run_editor_script(filename: str) -> None:
    runpy.run_path(str(PROJECT_ROOT / "Scripts/unreal" / filename), run_name=f"county_{filename}")


def main() -> None:
    # -ExecutePythonScript normally closes the editor on completion. Keep the
    # shared session alive for MCP visual inspection and the later full import.
    unreal.EditorPythonScripting.set_keep_python_script_alive(True)
    unreal.log("County terrain pilot: exporting the original sandbox Landscape")
    _run_editor_script("export_county_core_heightmap.py")

    core_heightmap = read_core_heightmap(PROJECT_ROOT / "Saved/CountyWorld/core_heightmap_cm.bin")
    if (
        core_heightmap.width != 2017
        or core_heightmap.height != 2017
        or core_heightmap.min_x_cm != -100_800
        or core_heightmap.min_y_cm != -100_800
        or core_heightmap.spacing_cm != 100
    ):
        raise RuntimeError(
            "Unexpected sandbox terrain source layout: "
            f"{core_heightmap.width}x{core_heightmap.height}, "
            f"min=({core_heightmap.min_x_cm},{core_heightmap.min_y_cm}) cm, "
            f"spacing={core_heightmap.spacing_cm} cm"
        )

    tile_dir = PROJECT_ROOT / "Saved/CountyWorld/TerrainTiles"
    manifest = write_terrain_tiles(core_heightmap, tile_dir)
    if len(manifest) != 8:
        raise RuntimeError(f"Expected 8 outer terrain tiles, generated {len(manifest)}")
    (tile_dir / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")

    os.environ["COUNTY_WORLD_PILOT_ONLY"] = "1"
    _run_editor_script("import_county_terrain_tiles.py")

    result_path = PROJECT_ROOT / "Saved/CountyWorld/editor_pilot_result.json"
    result_path.parent.mkdir(parents=True, exist_ok=True)
    result_path.write_text(
        json.dumps(
            {
                "map": "/Game/County/Maps/Lvl_CountyDrivingSandbox",
                "pilot_tile": "CountyTerrain_x01_y02",
                "source_landscape_preserved": True,
                "level_saved": False,
                "full_import_pending_visual_review": True,
            },
            indent=2,
        )
        + "\n",
        encoding="utf-8",
    )
    unreal.log(f"County terrain pilot ready for visual inspection; result: {result_path}")


main()
