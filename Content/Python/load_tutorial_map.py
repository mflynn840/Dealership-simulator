import unreal
import time

# Open the county sandbox map with World Partition streaming active so the
# editor preview shows the loaded world instead of "no loaded regions".
unreal.EditorLevelLibrary.load_level('/Game/County/Maps/Lvl_CountyDrivingSandbox')
time.sleep(4)
unreal.SystemLibrary.execute_console_command(None, 'wp.Runtime.ToggleRuntimeSpatialLoad')
time.sleep(8)
unreal.SystemLibrary.execute_console_command(None, 'wp.Runtime.DumpLoadedCells')
time.sleep(2)

# Report guide actor presence after streaming settles.
actors = unreal.EditorLevelLibrary.get_all_level_actors()
guide = [a for a in actors if 'TutorialGuide' in str(a.get_name()) or 'TutorialGuide' in str(a.get_class().get_name())]
unreal.log('TUTORIAL_GUIDE_ACTORS: %d' % len(guide))
unreal.log('TOTAL_ACTORS: %d' % len(actors))

unreal.SystemLibrary.execute_console_command(None, 'FocusViewportOnActors')
time.sleep(3)
unreal.SystemLibrary.execute_console_command(None, 'HighResShot 1920x1080')
unreal.log('TUTORIAL_MAP_LOAD_DONE')
