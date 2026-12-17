import unreal
import os

# Load the sandbox map
editor_world_asset = unreal.EditorAssetLibrary.load_asset('/Game/County/Maps/Lvl_CountyDrivingSandbox')
unreal.log('Loaded map asset: ' + str(editor_world_asset))

# Get the editor world and take a high-res screenshot
world = unreal.EditorLevelLibrary.get_editor_world()
unreal.log('Editor world: ' + str(world.get_name()))

# Use the screenshot high-res helper
unreal.SystemLibrary.execute_console_command(None, 'HighResShot 1920x1080')
unreal.log('HighResShot issued')

# Give it time to render
import time
time.sleep(5)

# Log where screenshots go
saved_dir = unreal.Paths.project_saved_dir() + 'Screenshots'
unreal.log('Screenshots dir: ' + saved_dir)
if os.path.isdir(saved_dir):
    for f in os.listdir(saved_dir):
        unreal.log('  found: ' + f)
