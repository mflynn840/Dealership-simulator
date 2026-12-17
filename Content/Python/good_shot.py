import unreal
import time

asset = unreal.EditorAssetLibrary.load_asset('/Game/County/Maps/Lvl_CountyDrivingSandbox')
world = unreal.EditorLevelLibrary.get_editor_world()
unreal.log('GOODSHOT_WORLD: ' + str(world.get_name()) if world else 'GOODSHOT_WORLD: None')

# Force WP cells to load
unreal.SystemLibrary.execute_console_command(None, 'wp.Runtime.ToggleRuntimeSpatialLoad')
unreal.log('GOODSHOT_CMD_toggle')
time.sleep(4)

# Position camera over content at (-100800, -100800, 500), looking down-ish
# Ce = camera editor position; then look toward the content
unreal.SystemLibrary.execute_console_command(None, 'Ce -100800 -130000 12000')
unreal.log('GOODSHOT_CAM_pos')
# Look down and forward at the scene
unreal.SystemLibrary.execute_console_command(None, 'LookUp -35')
unreal.log('GOODSHOT_CAM_look')
time.sleep(3)

actors = unreal.EditorLevelLibrary.get_all_level_actors()
unreal.log('GOODSHOT_ACTOR_COUNT: ' + str(len(actors)))

unreal.SystemLibrary.execute_console_command(None, 'HighResShot 1920x1080')
time.sleep(5)
unreal.log('GOODSHOT_DONE')
