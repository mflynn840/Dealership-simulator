import unreal
import time

asset = unreal.EditorAssetLibrary.load_asset('/Game/County/Maps/Lvl_CountyDrivingSandbox')
world = unreal.EditorLevelLibrary.get_editor_world()
unreal.log('WORLD: ' + str(world.get_name()) if world else 'WORLD: None')

# Force all WP cells to load
for c in ['wp.Runtime.ToggleRuntimeSpatialLoad', 'wp.Runtime.DumpLoadedCells']:
    unreal.SystemLibrary.execute_console_command(None, c)
    unreal.log('CMD: ' + c)

time.sleep(3)

actors = unreal.EditorLevelLibrary.get_all_level_actors()
unreal.log('ACTOR_COUNT: ' + str(len(actors)))
for a in actors[:40]:
    unreal.log('ACTOR: ' + str(a.get_name()))

# Find landscape and position camera to look at content
landscape_actors = [a for a in actors if 'Landscape' in str(a.get_name())]
if landscape_actors:
    land = landscape_actors[0]
    loc = land.get_actor_location()
    unreal.log('LANDSCAPE_LOC: ' + str(loc))
    # Move editor camera above landscape looking down
    cam_x = loc.x
    cam_y = loc.y - 8000
    cam_z = loc.z + 3000
    unreal.SystemLibrary.execute_console_command(None,
        'Ce %f %f %f' % (cam_x, cam_y, cam_z))
    unreal.log('CAMERA_SET to %f %f %f' % (cam_x, cam_y, cam_z))

time.sleep(2)
unreal.SystemLibrary.execute_console_command(None, 'HighResShot 1920x1080')
time.sleep(4)
unreal.log('FIX_WP_CAMERA_DONE')
