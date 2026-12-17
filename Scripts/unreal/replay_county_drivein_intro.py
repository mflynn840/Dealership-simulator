"""Replay Enterprise County's existing drive-in opening from the Unreal Editor.

Run with the Editor's Tools > Execute Python Script command while no PIE
session is running. The opening is owned by CountyRadioBroadcastSubsystem and
plays in the existing county sandbox map; it is not a Sequencer Level Sequence.
"""

from __future__ import annotations

import shutil
from datetime import datetime, timezone
from pathlib import Path

import unreal


MAP_PATH = "/Game/County/Maps/Lvl_CountyDrivingSandbox"
INTRO_SAVE_NAME = "CountyIntroProgress.sav"


project_saved = Path(unreal.Paths.project_saved_dir())
intro_save = project_saved / "SaveGames" / INTRO_SAVE_NAME

if intro_save.exists():
    backup_dir = project_saved / "IntroReplayBackups"
    backup_dir.mkdir(parents=True, exist_ok=True)
    stamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S%fZ")
    backup_path = backup_dir / f"{intro_save.stem}_{stamp}{intro_save.suffix}"
    shutil.copy2(intro_save, backup_path)
    intro_save.unlink()
    unreal.log_warning(
        f"Intro replay: moved the current intro progress aside; backup: {backup_path}"
    )

if not unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
    raise RuntimeError(f"Intro map asset was not found: {MAP_PATH}")

if not unreal.EditorLoadingAndSavingUtils.load_map(MAP_PATH):
    raise RuntimeError(f"The Editor could not load the intro map: {MAP_PATH}")

level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if level_editor is None:
    raise RuntimeError("The Unreal Level Editor subsystem is unavailable.")

level_editor.editor_play()
unreal.log("Started the County drive-in introduction in a new play session.")
