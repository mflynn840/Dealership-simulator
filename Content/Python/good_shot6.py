import unreal
import time

asset = unreal.EditorAssetLibrary.load_asset('/Game/County/Maps/Lvl_CountyDrivingSandbox')
world = unreal.EditorLevelLibrary.get_editor_world()
unreal.log('GS6_WORLD: ' + str(world.get_name()) if world else 'GS6_WORLD: None')

unreal.SystemLibrary.execute_console_command(None, 'wp.Runtime.ToggleRuntimeSpatialLoad')
unreal.log('GS6_CMD_toggle')
time.sleep(6)

actors = unreal.EditorLevelLibrary.get_all_level_actors()
unreal.log('GS6_ACTOR_COUNT: ' + str(len(actors)))

unreal.SystemLibrary.execute_console_command(None, 'FocusViewportOnActors')
unreal.log('GS6_FOCUSED')
time.sleep(3)

unreal.SystemLibrary.execute_console_command(None, 'HighResShot 1920x1080')
time.sleep(5)
unreal.log('GS6_DONE')
