"""Import every generated game voice/SFX WAV as Sound Waves in Unreal Editor."""

from pathlib import Path

import unreal


def main() -> None:
    project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    source = project / "Assets" / "Source" / "GameAudio"
    voice_root = source / "Voice"
    sfx_root = source / "SFX"
    tasks = []
    destinations: dict[str, str] = {}
    for recording in sorted(voice_root.rglob("*.wav")):
        relative = recording.relative_to(voice_root)
        category = relative.parts[0]
        if category == "Quest":
            destination = "/Game/County/Audio/QuestVoice"
        elif category == "Tutorial":
            destination = "/Game/County/Audio/Tutorial"
        elif category == "Radio":
            destination = "/Game/County/Audio/Radio"
        elif category == "Interactions":
            destination = "/Game/County/Audio/Interactions"
        elif category == "Opening":
            destination = "/Game/County/Audio/Opening"
        else:
            raise RuntimeError(f"Unrecognized generated voice folder: {relative}")
        asset_name = recording.stem
        object_path = f"{destination}/{asset_name}"
        if object_path in destinations:
            raise RuntimeError(f"Two source files map to {object_path}: {destinations[object_path]} and {recording}")
        destinations[object_path] = str(recording)
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(recording))
        task.set_editor_property("destination_path", destination)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", True)
        tasks.append(task)
    for recording in sorted(sfx_root.rglob("*.wav")):
        relative = recording.relative_to(sfx_root)
        if relative.parts[0] == "Combat":
            destination = "/Game/County/Combat/Audio"
        elif relative.parts[0] in {"County", "Future"}:
            destination = "/Game/County/Audio/SFX"
        else:
            raise RuntimeError(f"Unrecognized generated SFX folder: {relative}")
        asset_name = recording.stem
        object_path = f"{destination}/{asset_name}"
        if object_path in destinations:
            raise RuntimeError(f"Two source files map to {object_path}: {destinations[object_path]} and {recording}")
        destinations[object_path] = str(recording)
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(recording))
        task.set_editor_property("destination_path", destination)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", True)
        tasks.append(task)
    if not tasks:
        raise RuntimeError(f"No generated audio WAVs found under {source}")

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    failed = [
        task.get_editor_property("filename")
        for task in tasks
        if not any(isinstance(asset, unreal.SoundWave) for asset in task.get_objects())
    ]
    if failed:
        raise RuntimeError(f"Quest Sound Wave import failed for {failed}")
    unreal.log(f"Imported {len(tasks)} generated game audio Sound Waves")


main()
