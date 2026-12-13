"""Create the runtime MakeHuman-to-Quinn IK retargeter asset in UE 5.9."""

import unreal


DESTINATION = "/Game/County/Characters/MakeHuman/Runtime"
ASSET_NAME = "RTG_CountyHumanFromQuinn"
ASSET_PATH = f"{DESTINATION}/{ASSET_NAME}"
SOURCE_RIG_PATH = "/Game/County/Animation/Retargeting/IKR_Quinn"
TARGET_RIG_PATH = f"{DESTINATION}/IKR_CountyHuman"


def main():
	asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
	retargeter = unreal.load_asset(ASSET_PATH)
	if not retargeter:
		factory = unreal.IKRetargetFactory()
		retargeter = asset_tools.create_asset(
			ASSET_NAME,
			DESTINATION,
			unreal.IKRetargeter,
			factory,
		)
	if not retargeter:
		raise RuntimeError("Could not create the runtime IK Retargeter asset")

	source_rig = unreal.load_asset(SOURCE_RIG_PATH)
	target_rig = unreal.load_asset(TARGET_RIG_PATH)
	if not source_rig or not target_rig:
		raise RuntimeError("Could not load source and target IK Rig assets")

	controller = unreal.IKRetargeterController.get_controller(retargeter)
	controller.set_ik_rig(unreal.RetargetSourceOrTarget.SOURCE, source_rig)
	controller.set_ik_rig(unreal.RetargetSourceOrTarget.TARGET, target_rig)
	controller.add_default_ops()
	controller.auto_map_chains(unreal.AutoMapChainType.FUZZY, True)
	controller.auto_align_all_bones(
		unreal.RetargetSourceOrTarget.TARGET,
		unreal.RetargetAutoAlignMethod.CHAIN_TO_CHAIN,
	)

	result = controller.validate_retargeter()
	unreal.log(f"CountyHuman retargeter ready={result.is_ready}")
	unreal.log(f"CountyHuman retargeter errors={result.errors}")
	unreal.log(f"CountyHuman retargeter warnings={result.warnings}")
	if not result.is_ready:
		raise RuntimeError(f"Retargeter validation failed: {result.errors}")

	unreal.EditorAssetLibrary.save_loaded_asset(retargeter)
	unreal.log(f"Saved runtime character retargeter: {ASSET_PATH}")


main()
