"""Unit tests for vehicle-review acceptance calculations."""

import unittest

from capture_vehicle_review import (
    actor_translation_distance,
    is_attached_to_vehicle,
    is_empty_object_reference,
    occupant_side_camera,
    parse_driver_hand_samples,
    peak_grounded_forward_speed_mph,
    set_actor_rendering_hidden,
    stop_pie_and_wait,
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
        self.assertFalse(is_attached_to_vehicle(None, "BP_CountyStarterCar_C_0"))

    def test_measures_translation_drift_in_centimeters(self) -> None:
        first = {"translation": {"x": 0, "y": 0, "z": 0}}
        second = {"translation": {"x": 3, "y": 4, "z": 12}}
        self.assertEqual(actor_translation_distance(first, second), 13.0)

if __name__ == "__main__":
    unittest.main()
