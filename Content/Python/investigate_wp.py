import unreal
import time

asset = unreal.EditorAssetLibrary.load_asset('/Game/County/Maps/Lvl_CountyDrivingSandbox')
world = unreal.EditorLevelLibrary.get_editor_world()
unreal.log('INV_WORLD: ' + str(world.get_name()) if world else 'INV_WORLD: None')

# Try various WP commands to force load all cells
cmds = [
    'wp.Runtime.DumpLoadedCells',
    'wp.Runtime.ToggleRuntimeSpatialLoad',
    'wp.Runtime.SetRuntimeSpatialLoading 1',
    'wp.Runtime.ForceLoadAllCells',
    'wp.Editor.DumpCells',
]
for c in cmds:
    try:
        unreal.SystemLibrary.execute_console_command(None, c)
        unreal.log('INV_CMD_OK: ' + c)
    except Exception as e:
        unreal.log('INV_CMD_ERR: ' + c + ' -> ' + str(e))

time.sleep(6)

actors = unreal.EditorLevelLibrary.get_all_level_actors()
unreal.log('INV_ACTOR_COUNT: ' + str(len(actors)))
for a in actors[:50]:
    unreal.log('INV_ACTOR: ' + str(a.get_name()))

unreal.SystemLibrary.execute_console_command(None, 'HighResShot 1920x1080')
time.sleep(5)
unreal.log('INV_DONE')
