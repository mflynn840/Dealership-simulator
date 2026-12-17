import unreal
import time

asset = unreal.EditorAssetLibrary.load_asset('/Game/County/Maps/Lvl_CountyDrivingSandbox')
world = unreal.EditorLevelLibrary.get_editor_world()
unreal.log('GS2_WORLD: ' + str(world.get_name()) if world else 'GS2_WORLD: None')

# Force WP cells to load
unreal.SystemLibrary.execute_console_command(None, 'wp.Runtime.ToggleRuntimeSpatialLoad')
unreal.log('GS2_CMD_toggle')
time.sleep(5)

# Use FocusViewportOnActors to frame the content reliably
# First find a content actor to focus on
actors = unreal.EditorLevelLibrary.get_all_level_actors()
unreal.log('GS2_ACTOR_COUNT: ' + str(len(actors)))

# Focus on the landscape which is at the content center
landscape_actors = [a for a in actors if 'Landscape' in str(a.get_name())]
if landscape_actors:
    land = landscape_actors[0]
    # Select it and focus viewport
    editor_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if editor_sub:
        editor_sub.focus_viewport_on_actors([land])
        unreal.log('GS2_FOCUSED_on_landscape')

time.sleep(3)

# Take screenshot
unreal.SystemLibrary.execute_console_command(None, 'HighResShot 1920x1080')
time.sleep(5)
unreal.log('GS2_DONE')
