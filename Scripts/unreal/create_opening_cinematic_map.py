"""Create or upgrade the standalone opening cinematic map with full daylight sky & atmosphere."""

from __future__ import annotations

import json
from pathlib import Path

import unreal  # type: ignore[import-not-found]


MAP_PATH = "/Game/County/Maps/Lvl_OpeningCinematic"
MAP_NAME = "Lvl_OpeningCinematic"


def ensure_actor(actor_subsystem, actor_class, label: str, loc=(0.0, 0.0, 0.0), rot=(0.0, 0.0, 0.0)):
    existing = actor_subsystem.get_all_level_actors()
    for actor in existing:
        if isinstance(actor, actor_class):
            return actor
    actor = actor_subsystem.spawn_actor_from_class(
        actor_class,
        unreal.Vector(*loc),
        unreal.Rotator(*rot),
    )
    if actor is not None:
        actor.set_actor_label(label)
    return actor


def main() -> None:
    unreal.EditorPythonScripting.set_keep_python_script_alive(True)
    project_root = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    result_path = project_root / "Saved/OpeningMap/create_opening_cinematic_map_result.json"

    if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        unreal.EditorLoadingAndSavingUtils.load_map(MAP_PATH)
    else:
        unreal.EditorLevelLibrary.new_level(MAP_PATH)

    world = unreal.EditorLevelLibrary.get_editor_world()
    if world is None or world.get_name() != MAP_NAME:
        raise RuntimeError(f"Could not open the opening cinematic map at {MAP_PATH}.")

    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    ensure_actor(actor_subsystem, unreal.PlayerStart, "Opening Map Player Start", (0.0, 0.0, 115.0))

    # Full sky/sun lighting rig (movable so ACountyOpeningSequence switches cleanly between
    # moody moonlit night for Shot 0 crash and bright crisp daylight for lawyer/bus/airport shots).
    sun = ensure_actor(actor_subsystem, unreal.DirectionalLight, "OpeningSunLight", (0.0, 0.0, 2000.0), (-38.0, -35.0, 0.0))
    if sun is not None:
        comp = sun.light_component
        comp.set_mobility(unreal.ComponentMobility.MOVABLE)
        comp.set_intensity(8.0)
        comp.set_light_color(unreal.LinearColor(1.0, 0.96, 0.89, 1.0))
        try:
            comp.set_editor_property("atmosphere_sun_light", True)
        except Exception:
            pass
        comp.set_editor_property("cast_shadows", True)
        sun.tags.append(unreal.Name("OpeningSunLight"))

    sky_atmo = ensure_actor(actor_subsystem, unreal.SkyAtmosphere, "OpeningSkyAtmosphere", (0.0, 0.0, 0.0))
    if sky_atmo is not None:
        sky_atmo.tags.append(unreal.Name("OpeningSkyAtmosphere"))

    sky_light = ensure_actor(actor_subsystem, unreal.SkyLight, "OpeningSkyLight", (0.0, 0.0, 1500.0))
    if sky_light is not None:
        scomp = sky_light.light_component
        scomp.set_mobility(unreal.ComponentMobility.MOVABLE)
        scomp.set_intensity(1.35)
        try:
            scomp.set_editor_property("real_time_capture", True)
        except Exception:
            pass
        sky_light.tags.append(unreal.Name("OpeningSkyLight"))

    fog = ensure_actor(actor_subsystem, unreal.ExponentialHeightFog, "OpeningHeightFog", (0.0, 0.0, 0.0))
    if fog is not None:
        fcomp = fog.component
        fcomp.set_fog_density(0.008)
        fcomp.set_fog_height_falloff(0.18)
        fog.tags.append(unreal.Name("OpeningHeightFog"))

    if hasattr(unreal, "VolumetricCloud"):
        cloud = ensure_actor(actor_subsystem, unreal.VolumetricCloud, "OpeningVolumetricClouds", (0.0, 0.0, 0.0))
        if cloud is not None:
            cloud.tags.append(unreal.Name("OpeningVolumetricClouds"))

    if unreal.EditorLoadingAndSavingUtils.save_current_level() is False:
        raise RuntimeError("Unreal did not save Lvl_OpeningCinematic.")

    result_path.parent.mkdir(parents=True, exist_ok=True)
    result_path.write_text(
        json.dumps(
            {
                "map": MAP_PATH,
                "saved_level": True,
                "shipping_default": False,
                "has_sky_rig": True,
                "staging_owner": "ACountyOpeningSequence",
                "transition_owner": "ATP_VehicleAdvPlayerController",
            },
            indent=2,
        )
        + "\n",
        encoding="utf-8",
    )
    unreal.log(f"Saved upgraded opening cinematic map with full sky rig: {MAP_PATH}")


if __name__ == "__main__":
    main()
