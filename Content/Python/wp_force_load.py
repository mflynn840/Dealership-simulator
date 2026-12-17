import unreal
import time

# Load the county map and explicitly force WP region loading around the
# town-hall spawn area, then place the guide actor and verify.
unreal.EditorLevelLibrary.load_level('/Game/County/Maps/Lvl_CountyDrivingSandbox')
time.sleep(4)

# Enable editor-time spatial loading and force-load all regions
unreal.SystemLibrary.execute_console_command(None, 'wp.Runtime.ToggleRuntimeSpatialLoad')
time.sleep(3)
# Force load a large region around origin where the sandbox content lives
unreal.SystemLibrary.execute_console_command(None, 'wp.Runtime.LoadRegion -128000 -128000 -128000 128000 128000 128000')
time.sleep(10)
unreal.SystemLibrary.execute_console_command(None, 'wp.Runtime.DumpLoadedCells')
time.sleep(3)

actors = unreal.EditorLevelLibrary.get_all_level_actors()
unreal.log('WP_TOTAL_ACTORS: %d' % len(actors))
names = [str(a.get_name()) for a in actors[:30]]
unreal.log('WP_SAMPLE_ACTORS: %s' % ', '.join(names))
unreal.log('WP_FORCE_LOAD_DONE')
