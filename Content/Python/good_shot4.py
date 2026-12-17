import unreal
import time

asset = unreal.EditorAssetLibrary.load_asset('/Game/County/Maps/Lvl_CountyDrivingSandbox')
world = unreal.EditorLevelLibrary.get_editor_world()
unreal.log('GS4_WORLD: ' + str(world.get_name()) if world else 'GS4_WORLD: None')

# Force WP cells to load
unreal.SystemLibrary.execute_console_command(None, 'wp.Runtime.ToggleRuntimeSpatialLoad')
unreal.log('GS4_CMD_toggle')
time.sleep(5)

actors = unreal.EditorLevelLibrary.get_all_level_actors()
unreal.log('GS4_ACTOR_COUNT: ' + str(len(actors)))

# Find landscape and focus viewport using console command
landscape_actors = [a for a in actors if 'Landscape' in str(a.get_name())]
if landscape_actors:
    land = landscape_actors[0]
    # Select the actor first via editor subsystem
    editor_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if editor_sub:
        editor_sub.set_selected_level_actors([land])
        unreal.log('GS4_SELECTED_landscape')
    # Use console command to focus viewport on the selected actor
    unreal.SystemLibrary.execute_console_command(None, 'FocusViewportOnActors')
    unreal.log('GS4_FOCUSED')

time.sleep(3)
unreal.SystemLibrary.execute_console_command(None, 'HighResShot 1920x1080')
time.sleep(5)
unreal.log('GS4_DONE')
