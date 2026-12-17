"""Import the source quest takes as Sound Waves in the Windows Unreal Editor."""

from pathlib import Path

import unreal


def main() -> None:
    project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    source = project / "Assets" / "Source" / "QuestVoice"
    destination = "/Game/County/Audio/QuestVoice"
    tasks = []
    for recording in sorted(source.glob("VO_*.wav")):
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(recording))
        task.set_editor_property("destination_path", destination)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", True)
        tasks.append(task)
    if not tasks:
        raise RuntimeError(f"No quest recordings found at {source}")

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    failed = [
        task.get_editor_property("filename")
        for task in tasks
        if not any(isinstance(asset, unreal.SoundWave) for asset in task.get_objects())
    ]
    if failed:
        raise RuntimeError(f"Quest Sound Wave import failed for {failed}")
    unreal.log(f"Imported {len(tasks)} quest Sound Waves to {destination}")


main()
