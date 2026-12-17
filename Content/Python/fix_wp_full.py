import unreal
import time

asset = unreal.EditorAssetLibrary.load_asset('/Game/County/Maps/Lvl_CountyDrivingSandbox')
world = unreal.EditorLevelLibrary.get_editor_world()

# Force all WP cells to load via console commands
cmds = [
    'wp.Runtime.ToggleRuntimeSpatialLoad',
    'wp.Runtime.DumpLoadedCells',
    'wp.Runtime.SetRuntimeSpatialLoading 1',
]
for c in cmds:
    try:
        unreal.SystemLibrary.execute_console_command(None, c)
        unreal.log('CMD_OK: ' + c)
    except Exception as e:
        unreal.log('CMD_ERR: ' + c + ' -> ' + str(e))

time.sleep(4)

# Position camera over the landscape content at (-100800, -100800, 500)
# Look down at the scene from above and slightly back
cam_x = -100800.0
cam_y = -100800.0 - 15000.0
cam_z = 500.0 + 8000.0
# Use the editor camera move command
unreal.SystemLibrary.execute_console_command(None, 'Ce %f %f %f' % (cam_x, cam_y, cam_z))
unreal.log('CAMERA_MOVED to (%f, %f, %f)' % (cam_x, cam_y, cam_z))

# Also try to set rotation to look down at the content
unreal.SystemLibrary.execute_console_command(None, 'Cr -45 0 0')
unreal.log('CAMERA_ROT set')

time.sleep(3)

# Count actors again
actors = unreal.EditorLevelLibrary.get_all_level_actors()
unreal.log('FINAL_ACTOR_COUNT: ' + str(len(actors)))

# Take screenshot
unreal.SystemLibrary.execute_console_command(None, 'HighResShot 1920x1080')
time.sleep(5)
unreal.log('FIX_WP_FULL_DONE')
