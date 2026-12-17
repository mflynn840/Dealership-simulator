import unreal

# Load the map
asset = unreal.EditorAssetLibrary.load_asset('/Game/County/Maps/Lvl_CountyDrivingSandbox')
unreal.log('MAP_ASSET: ' + str(asset))

world = unreal.EditorLevelLibrary.get_editor_world()
unreal.log('WORLD: ' + str(world.get_name()) if world else 'WORLD: None')

# Try to get WorldPartition subsystem info via console
unreal.SystemLibrary.execute_console_command(None, 'wp.Runtime.DumpLoadedCells')
unreal.log('Dumped loaded cells')

# List all actors in the world to see if content loaded
actors = unreal.EditorLevelLibrary.get_all_level_actors()
unreal.log('ACTOR_COUNT: ' + str(len(actors)))
for a in actors[:20]:
    unreal.log('  ACTOR: ' + str(a.get_name()) + ' class=' + str(a.get_class().get_name()))

# Take a screenshot after ensuring load
unreal.SystemLibrary.execute_console_command(None, 'HighResShot 1920x1080')
import time
time.sleep(4)
unreal.log('INSPECT_DONE')
