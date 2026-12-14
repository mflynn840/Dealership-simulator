"""Unit tests for vehicle-review acceptance calculations."""

import unittest

from capture_vehicle_review import (
    CHARACTER_CLASS,
    PLAYER_CONTROLLER_CLASS,
    actor_translation_distance,
    actor_horizontal_distance,
    REQUIRED_WARDROBE_COMPONENT_NAMES,
    WARDROBE_COMPONENT_NAMES,
    find_live_character_actor,
    hold_key,
    is_reasonable_exit_distance,
    is_attached_to_vehicle,
    is_empty_object_reference,
    occupant_side_camera,
    parse_driver_hand_samples,
    peak_grounded_forward_speed_mph,
    prepare_vehicle_selection,
    restore_component_rendering,
    set_actor_rendering_hidden,
    stop_pie_and_wait,
    validate_wardrobe_pose_diagnostics,
)


class GroundedSpeedGateTests(unittest.TestCase):
    def test_ignores_airborne_speed_spike(self) -> None:
        samples = [
            {
                "speed_mph": 108.7,
                "phase": "forward_throttle",
                "direction": "forward",
                "grounded_wheels": 4,
                "wheel_count": 4,
            },
            {
                "speed_mph": 144.9,
                "phase": "forward_throttle",
                "direction": "forward",
                "grounded_wheels": 0,
                "wheel_count": 4,
            },
        ]

        self.assertEqual(peak_grounded_forward_speed_mph(samples), 108.7)

    def test_requires_all_configured_wheels_and_forward_phase(self) -> None:
        samples = [
            {
                "speed_mph": 120.0,
                "phase": "forward_throttle",
                "direction": "forward",
                "grounded_wheels": 3,
                "wheel_count": 4,
            },
            {
                "speed_mph": 130.0,
                "phase": "braking_reverse",
                "direction": "forward",
                "grounded_wheels": 4,
                "wheel_count": 4,
            },
            {
                "speed_mph": 15.0,
                "phase": "forward_throttle",
                "direction": "reverse",
                "grounded_wheels": 4,
                "wheel_count": 4,
            },
        ]

        self.assertEqual(peak_grounded_forward_speed_mph(samples), 0.0)

    def test_returns_highest_valid_grounded_sample(self) -> None:
        samples = [
            {
                "speed_mph": speed,
                "phase": "forward_throttle",
                "direction": "forward",
                "grounded_wheels": 4,
                "wheel_count": 4,
            }
            for speed in (80.0, 120.0, 105.0)
        ]

        self.assertEqual(peak_grounded_forward_speed_mph(samples), 120.0)


class DriverHandTelemetryTests(unittest.TestCase):
    def test_extracts_both_hand_positions_in_vehicle_local_centimeters(self) -> None:
        line = (
            "VehicleSeatPoseDiagnostics: vehicle=Buggy leftHand=V(X=12.50, Y=-30.00, Z=118.25) "
            "rightHand=V(X=8.25, Y=-30.00, Z=116.75)"
        )

        self.assertEqual(
            parse_driver_hand_samples([line]),
            [{"left": [12.5, -30.0, 118.25], "right": [8.25, -30.0, 116.75]}],
        )

    def test_ignores_truncated_or_unrelated_pose_lines(self) -> None:
        self.assertEqual(
            parse_driver_hand_samples([
                "VehicleSeatPoseDiagnostics: vehicle=Buggy leftHand=V(X=12, Y=-30, Z=118)",
                "VehicleSeatPoseDiagnostics: vehicle=Buggy leftFoot=V(X=12, Y=-30, Z=42)",
            ]),
            [],
        )


class LongInputScenarioTests(unittest.TestCase):
    def test_long_key_holds_are_chunked_below_mcp_timeout(self) -> None:
        class FakeMCP:
            def __init__(self) -> None:
                self.calls = []

            def call(self, tool, arguments):
                self.calls.append((tool, arguments))
                return {"accepted": True}

        mcp = FakeMCP()
        result = hold_key(mcp, "/PIE/Map", "W", 28.5)

        self.assertEqual(result, {"accepted": True})
        self.assertEqual([call[1]["request"]["durationSeconds"] for call in mcp.calls], [12.0, 12.0, 4.5])
        self.assertTrue(all(call[1]["request"]["world"]["refPath"] == "/PIE/Map" for call in mcp.calls))
        self.assertTrue(all(call[1]["request"]["entries"][0]["key"]["keyName"] == "W" for call in mcp.calls))

    def test_nonpositive_key_hold_sends_no_input(self) -> None:
        class FakeMCP:
            calls = 0

            def call(self, tool, arguments):
                self.calls += 1
                return {"accepted": True}

        mcp = FakeMCP()
        self.assertEqual(hold_key(mcp, "/PIE/Map", "W", 0), {})
        self.assertEqual(mcp.calls, 0)


class OccupantCaptureFramingTests(unittest.TestCase):
    def test_buggy_camera_uses_raised_front_quarter_that_contains_the_driver(self) -> None:
        transform = {
            "translation": {"x": 10.0, "y": 20.0, "z": 30.0},
            "rotation": {"pitch": 0.0, "yaw": 0.0, "roll": 0.0},
        }
        camera = occupant_side_camera(transform, "buggy", 1280, 720)

        self.assertEqual(camera["location"], {"x": 460.0, "y": -200.0, "z": 330.0})
        self.assertEqual(camera["fOV"], 55.0)
        self.assertLess(camera["rotation"]["pitch"], 0.0)


class CaptureStagingTests(unittest.TestCase):
    def test_stages_the_controlled_character_near_either_selected_vehicle(self) -> None:
        class FakeMCP:
            pie_map_prefix = "/Game/Map:PersistentLevel."

            def __init__(self) -> None:
                self.transforms = {
                    "BP_CountyStarterCar_C_0": {"translation": {"x": 0.0, "y": 0.0, "z": 20.0},
                                                 "rotation": {"pitch": 0.0, "yaw": 0.0, "roll": 0.0}},
                    "CountyCargoVanPawn_0": {"translation": {"x": 1000.0, "y": 0.0, "z": 20.0},
                                             "rotation": {"pitch": 0.0, "yaw": 90.0, "roll": 0.0}},
                    "BP_ThirdPersonCharacter_C_0": {"translation": {"x": 40.0, "y": 0.0, "z": 100.0},
                                                    "rotation": {"pitch": 0.0, "yaw": 0.0, "roll": 0.0}},
                    "BP_ThirdPersonCharacter_C_1": {"translation": {"x": 5000.0, "y": 0.0, "z": 100.0},
                                                    "rotation": {"pitch": 0.0, "yaw": 0.0, "roll": 0.0}},
                    "BP_CountySandboxPlayerController_C_0": {"translation": {"x": 40.0, "y": 0.0, "z": 100.0},
                                                             "rotation": {"pitch": 0.0, "yaw": 0.0, "roll": 0.0}},
                }
                self.staged = None

            @staticmethod
            def value(result):
                return result["structuredContent"]["returnValue"]

            def call(self, tool, arguments):
                if tool == "EditorToolset.LevelToolset.FindActors":
                    actor_type = arguments["filter"]["ActorType"]["refPath"]
                    if actor_type == CHARACTER_CLASS:
                        names = ("BP_ThirdPersonCharacter_C_0", "BP_ThirdPersonCharacter_C_1")
                    else:
                        names = ("BP_CountySandboxPlayerController_C_0",)
                    return {"structuredContent": {"returnValue": [
                        {"actorPath": self.pie_map_prefix + name} for name in names
                    ]}}
                if tool == "EditorToolset.ActorToolset.GetRootComponent":
                    return {"structuredContent": {"returnValue": {"refPath": ""}}}
                if tool == "EditorToolset.ActorToolset.GetActorTransform":
                    name = arguments["actor"]["refPath"].split(".")[-1]
                    return {"structuredContent": {"returnValue": self.transforms[name]}}
                if tool == "EditorToolset.ActorToolset.SetActorTransform":
                    self.staged = arguments
                    return {"structuredContent": {"returnValue": True}}
                raise AssertionError(f"Unexpected MCP call: {tool}")

        for selected_vehicle, expected_character_x in (("buggy", -400.0), ("van", 1400.0)):
            with self.subTest(vehicle=selected_vehicle):
                mcp = FakeMCP()
                prepare_vehicle_selection(mcp, selected_vehicle)
                self.assertEqual(mcp.staged["actor"]["refPath"].split(".")[-1],
                                 "BP_ThirdPersonCharacter_C_0")
                self.assertAlmostEqual(mcp.staged["translation"]["x"], expected_character_x)
                self.assertEqual(mcp.staged["translation"]["z"], 100.0)


class StaleComponentCaptureTests(unittest.TestCase):
    def test_skips_a_component_destroyed_during_visibility_collection(self) -> None:
        class FakeMCP:
            pie_map_prefix = "/PIE/"

            def __init__(self) -> None:
                self.hidden_components: list[str] = []

            @staticmethod
            def value(result):
                return result["structuredContent"]["returnValue"]

            def call(self, tool, arguments):
                if tool == "EditorToolset.ActorToolset.GetComponents":
                    return {"structuredContent": {"returnValue": [
                        {"refPath": "/PIE/Van.CameraProxyMeshComponent_1"},
                        {"refPath": "/PIE/Van.BodyMesh"},
                    ]}}
                component_ref = arguments["instance"]["refPath"]
                if tool == "EditorToolset.ObjectToolset.GetProperties":
                    if "CameraProxy" in component_ref:
                        raise RuntimeError(f"{component_ref} has been destroyed")
                    return {"structuredContent": {"returnValue": {"bHiddenInGame": False}}}
                if tool == "EditorToolset.ObjectToolset.SetProperties":
                    self.hidden_components.append(component_ref)
                    return {"structuredContent": {"returnValue": True}}
                raise AssertionError(f"Unexpected MCP call: {tool}")

        mcp = FakeMCP()
        previous = set_actor_rendering_hidden(mcp, "Van", True)

        self.assertEqual(previous, {"/PIE/Van.BodyMesh": False})
        self.assertEqual(mcp.hidden_components, ["/PIE/Van.BodyMesh"])

    def test_does_not_swallow_non_stale_mcp_errors(self) -> None:
        class BrokenMCP:
            pie_map_prefix = "/PIE/"

            @staticmethod
            def value(result):
                return result["structuredContent"]["returnValue"]

            def call(self, tool, arguments):
                if tool == "EditorToolset.ActorToolset.GetComponents":
                    return {"structuredContent": {"returnValue": [{"refPath": "/PIE/Van.BodyMesh"}]}}
                raise RuntimeError("Parameter error: malformed component property request")

        with self.assertRaisesRegex(RuntimeError, "malformed component property request"):
            set_actor_rendering_hidden(BrokenMCP(), "Van", True)

    def test_restore_skips_a_component_replaced_during_vehicle_possession(self) -> None:
        class ReplacedComponentMCP:
            def call(self, tool, arguments):
                raise RuntimeError(
                    "Parameter error: /PIE/Buggy.VehicleMesh is not valid Object for property 'Instance'"
                )

        restore_component_rendering(ReplacedComponentMCP(), {"/PIE/Buggy.VehicleMesh": False})


class PIECleanupTests(unittest.TestCase):
    def test_waits_for_asynchronous_pie_shutdown(self) -> None:
        class FakeMCP:
            def __init__(self) -> None:
                self.running = True
                self.stop_requested = False

            @staticmethod
            def value(result):
                return result

            def call(self, tool, arguments=None):
                if tool == "EditorToolset.EditorAppToolset.IsPIERunning":
                    return self.running
                if tool == "EditorToolset.EditorAppToolset.StopPIE":
                    self.stop_requested = True
                    self.running = False
                    return True
                raise AssertionError(f"Unexpected MCP call: {tool}")

        mcp = FakeMCP()
        stop_pie_and_wait(mcp)

        self.assertTrue(mcp.stop_requested)
        self.assertFalse(mcp.running)

    def test_does_not_issue_stop_when_pie_is_already_stopped(self) -> None:
        class FakeMCP:
            def __init__(self) -> None:
                self.calls: list[str] = []

            @staticmethod
            def value(result):
                return result

            def call(self, tool, arguments=None):
                self.calls.append(tool)
                if tool == "EditorToolset.EditorAppToolset.IsPIERunning":
                    return False
                raise AssertionError(f"Unexpected MCP call: {tool}")

        mcp = FakeMCP()
        stop_pie_and_wait(mcp)
        self.assertEqual(mcp.calls, ["EditorToolset.EditorAppToolset.IsPIERunning"])


class ExitAndWalkDiagnosticTests(unittest.TestCase):
    def test_exit_bound_allows_sub_centimeter_frame_origin_rounding(self) -> None:
        self.assertTrue(is_reasonable_exit_distance(600.001))
        self.assertTrue(is_reasonable_exit_distance(600.5))
        self.assertFalse(is_reasonable_exit_distance(600.51))
        self.assertFalse(is_reasonable_exit_distance(float("nan")))

    def test_resolves_controlled_character_by_controller_position_not_suffix(self) -> None:
        class FakeMCP:
            pie_map_prefix = "/Game/Map:PersistentLevel."

            @staticmethod
            def value(result):
                return result["structuredContent"]["returnValue"]

            def call(self, tool, arguments):
                if tool == "EditorToolset.LevelToolset.FindActors":
                    actor_type = arguments["filter"]["ActorType"]["refPath"]
                    if actor_type == CHARACTER_CLASS:
                        return {"structuredContent": {"returnValue": [
                            {"actorPath": self.pie_map_prefix + "BP_ThirdPersonCharacter_C_0"},
                            {"actorPath": self.pie_map_prefix + "BP_ThirdPersonCharacter_C_1"},
                        ]}}
                    return {"structuredContent": {"returnValue": [
                        {"actorPath": self.pie_map_prefix + "BP_CountySandboxPlayerController_C_0"},
                    ]}}
                if tool == "EditorToolset.ActorToolset.GetActorTransform":
                    name = arguments["actor"]["refPath"].split(".")[-1]
                    x = {"BP_ThirdPersonCharacter_C_0": 10.0,
                         "BP_ThirdPersonCharacter_C_1": 5000.0,
                         "BP_CountySandboxPlayerController_C_0": 12.0}[name]
                    return {"structuredContent": {"returnValue": {
                        "translation": {"x": x, "y": 0.0, "z": 0.0},
                    }}}
                raise AssertionError(f"Unexpected MCP call: {tool}")

        self.assertEqual(find_live_character_actor(FakeMCP()), "BP_ThirdPersonCharacter_C_0")


class WardrobePoseDiagnosticTests(unittest.TestCase):
    @staticmethod
    def valid_stage(asset_suffix: str = "Hoodie") -> dict:
        presentation = "/PIE/Character.CountyAppearanceMesh"
        garments = {}
        for name in WARDROBE_COMPONENT_NAMES:
            asset = f"/Game/Wardrobe/{name}.{asset_suffix}" if name != "CountyAppearanceHat" else "/Game/Hat/SK_Cap.SK_Cap"
            garments[name] = {
                "asset_ref": asset,
                "valid": True,
                "required": name in REQUIRED_WARDROBE_COMPONENT_NAMES,
                "follows_presentation_mesh": True,
            }
        return {
            "presentation_mesh_ref": presentation,
            "required_garments_follow_presentation": True,
            "all_visible_garments_follow_presentation": True,
            "garments": garments,
        }

    def test_requires_visible_garments_to_follow_through_entry_and_exit(self) -> None:
        states = {stage: self.valid_stage() for stage in ("on_foot", "seated", "after_exit_walk")}
        result = validate_wardrobe_pose_diagnostics(states)
        self.assertTrue(result["passed"])
        self.assertTrue(all(result["stage_results"].values()))
        self.assertTrue(result["same_garment_assets_across_stages"])

    def test_rejects_missing_leader_pose_or_garment_asset_changes(self) -> None:
        states = {stage: self.valid_stage() for stage in ("on_foot", "seated", "after_exit_walk")}
        states["seated"]["required_garments_follow_presentation"] = False
        states["seated"]["all_visible_garments_follow_presentation"] = False
        states["after_exit_walk"]["garments"]["CountyAppearancePants"]["asset_ref"] = "/Game/Wardrobe/OtherPants.OtherPants"
        result = validate_wardrobe_pose_diagnostics(states)
        self.assertFalse(result["passed"])
        self.assertFalse(result["stage_results"]["seated"])
        self.assertFalse(result["same_garment_assets_across_stages"])

    def test_character_discovery_uses_shared_occupant_interface_and_any_player_controller(self) -> None:
        self.assertEqual(
            CHARACTER_CLASS,
            "/Script/CountyGameplayContracts.CountyVehicleOccupantInterface",
        )
        self.assertEqual(PLAYER_CONTROLLER_CLASS, "/Script/Engine.PlayerController")

    def test_detects_empty_unreal_object_references(self) -> None:
        for value in (None, False, "None", "null", {"refPath": ""}, {"Occupant": None}):
            with self.subTest(value=value):
                if isinstance(value, dict) and "Occupant" in value:
                    self.assertTrue(is_empty_object_reference(value["Occupant"]))
                else:
                    self.assertTrue(is_empty_object_reference(value))

    def test_keeps_a_live_actor_reference_nonempty(self) -> None:
        self.assertFalse(is_empty_object_reference({"refPath": "/PIE/Character_0"}))

    def test_detects_vehicle_attachment_for_safe_exit_polling(self) -> None:
        parent = {
            "refPath": "/Game/County/Maps/UEDPIE_0_Map.Map:PersistentLevel.BP_CountyStarterCar_C_0.Mesh"
        }
        self.assertTrue(is_attached_to_vehicle(parent, "BP_CountyStarterCar_C_0"))
        self.assertTrue(is_attached_to_vehicle(
            {"refPath": "/Game/County/Maps/UEDPIE_0_Map.Map:PersistentLevel.BP_CountyStarterCar_C_0"},
            "BP_CountyStarterCar_C_0",
        ))
        self.assertFalse(is_attached_to_vehicle(None, "BP_CountyStarterCar_C_0"))

    def test_measures_translation_drift_in_centimeters(self) -> None:
        first = {"translation": {"x": 0, "y": 0, "z": 0}}
        second = {"translation": {"x": 3, "y": 4, "z": 12}}
        self.assertEqual(actor_translation_distance(first, second), 13.0)

    def test_measures_horizontal_egress_distance_without_suspension_height(self) -> None:
        first = {"translation": {"x": 0, "y": 0, "z": 600}}
        second = {"translation": {"x": 3, "y": 4, "z": 90}}
        self.assertEqual(actor_horizontal_distance(first, second), 5.0)

if __name__ == "__main__":
    unittest.main()
