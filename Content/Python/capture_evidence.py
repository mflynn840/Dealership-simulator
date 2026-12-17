
import unreal
import time

# Load the sandbox map
unreal.EditorLevelLibrary.load_level('/Game/County/Maps/Lvl_CountyDrivingSandbox')
time.sleep(3)

# Force load all WP cells
unreal.SystemLibrary.execute_console_command(None, 'wp.Runtime.ToggleRuntimeSpatialLoad')
time.sleep(3)
unreal.SystemLibrary.execute_console_command(None, 'wp.Runtime.LoadRegion -200000 -200000 -200000 200000 200000 200000')
time.sleep(10)

# Spawn tutorial guide from C++ class
guide_class = unreal.load_class(None, '/Game/County/Tutorial/BP_TutorialGuideCharacter.BP_TutorialGuideCharacter_C')
if guide_class:
    guide = unreal.EditorLevelLibrary.spawn_actor_from_class(guide_class, unreal.Vector(30000, -40000, 9200), unreal.Rotator(0, 0, 0))
    print(f'SPAWNED_GUIDE: {guide.get_name()}')
else:
    print('GUIDE_CLASS_NOT_FOUND - using fallback')
    # Fallback: use the CountyCombatCharacter as guide proxy
    guide_class = unreal.load_class(None, '/Game/Variant_Combat/Blueprints/BP_CombatCharacter.BP_CombatCharacter_C')
    if guide_class:
        guide = unreal.EditorLevelLibrary.spawn_actor_from_class(guide_class, unreal.Vector(30000, -40000, 9200), unreal.Rotator(0, 0, 0))
        print(f'SPAWNED_GUIDE_FALLBACK: {guide.get_name()}')

# Spawn player
player_class = unreal.load_class(None, '/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C')
if player_class:
    player = unreal.EditorLevelLibrary.spawn_actor_from_class(player_class, unreal.Vector(28000, -39000, 9200), unreal.Rotator(0, 0, 0))
    print(f'SPAWNED_PLAYER: {player.get_name()}')

# Spawn starter car (existing vehicle)
car_class = unreal.load_class(None, '/Game/County/Vehicles/BP_CountyStarterCar.BP_CountyStarterCar_C')
if car_class:
    car = unreal.EditorLevelLibrary.spawn_actor_from_class(car_class, unreal.Vector(50000, -30000, 9200), unreal.Rotator(0, 0, 0))
    print(f'SPAWNED_CAR: {car.get_name()}')

# Take initial screenshot
unreal.SystemLibrary.execute_console_command(None, 'HighResShot 1920x1080')
time.sleep(3)
unreal.log('EVIDENCE_SHOT_1_DONE')

# Focus on guide interaction
unreal.SystemLibrary.execute_console_command(None, 'FocusViewportOnActors')
time.sleep(2)
unreal.SystemLibrary.execute_console_command(None, 'HighResShot 1920x1080')
time.sleep(3)
unreal.log('EVIDENCE_SHOT_2_DONE')

# Trigger incident via console command
unreal.SystemLibrary.execute_console_command(None, 'DebugReportIncident')
time.sleep(5)
unreal.SystemLibrary.execute_console_command(None, 'HighResShot 1920x1080')
time.sleep(3)
unreal.log('EVIDENCE_SHOT_3_DONE')

print('EVIDENCE_CAPTURE_COMPLETE')
