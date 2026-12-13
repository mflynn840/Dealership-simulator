"""Unit tests for vehicle-review acceptance calculations."""

import unittest

from capture_vehicle_review import parse_driver_hand_samples, peak_grounded_forward_speed_mph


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


if __name__ == "__main__":
    unittest.main()
