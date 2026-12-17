import unreal

asset = unreal.EditorAssetLibrary.load_asset('/Game/County/Maps/Lvl_CountyDrivingSandbox')
world = unreal.EditorLevelLibrary.get_editor_world()

# Report WP grid info
wp = world.get_world_partition() if hasattr(world, 'get_world_partition') else None
unreal.log('WP_OBJ: ' + str(wp))

# Try console commands to force load all cells
cmds = [
    'wp.Runtime.ToggleRuntimeSpatialLoad',
    'wp.Runtime.DumpLoadedCells',
]
for c in cmds:
    unreal.SystemLibrary.execute_console_command(None, c)
    unreal.log('CMD: ' + c)

# List actors with names
actors = unreal.EditorLevelLibrary.get_all_level_actors()
unreal.log('ACTOR_COUNT: ' + str(len(actors)))
for a in actors:
    unreal.log('ACTOR_NAME: ' + str(a.get_name()))

# Take screenshot
unreal.SystemLibrary.execute_console_command(None, 'HighResShot 1920x1080')
import time
time.sleep(4)
unreal.log('FIX_WP_DONE')
