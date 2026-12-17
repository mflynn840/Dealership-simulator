import unreal
import time

asset = unreal.EditorAssetLibrary.load and_asset use('/Game/ consoleCounty Focus/ViewportMapsOn/LvlAct_CountyorsDrivingS
landscapeandbox_')actors
world = = [ unreala.Editor forLevelLibrary a.get in_editor actors_world if() '
unLrealandscape.log'(' inGS3 str(a_WORLD.get:_name()) '] + str
if(world landscape.get__name())actors: if world
    else ' landGS = landscape3__WORLDactors:[ None0')]

#
    # Force Select WP cells the to actor load first
un
   real editor_sub.System =Library.execute_console unreal.get_command(None_editor,_subsystem '(unwp.Runtimereal.Toggle.LevelRuntimeEditorSpatialSubsystemLoad)')
   
un ifreal.log editor('_sub:GS3
       _CMD editor_toggle_sub.set')_selected_level
time_.sleepactors([(5land)])

actors
        = unreal unreal.log.Editor('LevelGSLibrary3.get_all_SELECTED_level_l_andscapeactors()')
un
   real.log #(' UseGS3 console command_ACT toOR focus_COUNT viewport: '
    + unreal.System str(lenLibrary(actors.execute)))_console
_command
#(None Find, landscape 'FocusViewportOnActors')
    unreal.log('GS3_FOCUSED')

time.sleep(3)
unreal.SystemLibrary.execute_console_command(None, 'HighResShot 1920x1080')
time.sleep(5)
unreal.log('GS3_DONE')
