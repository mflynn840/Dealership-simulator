#!/usr/bin/env python3
"""Regression tests for engine-availability modes in the dependency audit."""

from __future__ import annotations

import json
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


REPOSITORY_ROOT = Path(__file__).resolve().parents[1]
AUDIT_SCRIPT = REPOSITORY_ROOT / "Scripts/audit_dependencies.py"


class DependencyAuditAvailabilityTests(unittest.TestCase):
    def run_audit(self, *arguments: str) -> subprocess.CompletedProcess[str]:
        with tempfile.TemporaryDirectory() as temporary_directory:
            environment = os.environ.copy()
            environment["UE_ROOT"] = str(Path(temporary_directory) / "missing-engine")
            return subprocess.run(
                [sys.executable, str(AUDIT_SCRIPT), "--json", *arguments],
                cwd=REPOSITORY_ROOT,
                env=environment,
                check=False,
                capture_output=True,
                text=True,
            )

    def test_default_audit_preserves_metadata_validation_when_engine_is_unavailable(self) -> None:
        result = self.run_audit()

        self.assertEqual(result.returncode, 0, result.stderr)
        report = json.loads(result.stdout)
        self.assertEqual(report["status"], "passed")
        self.assertEqual(report["engine_descriptor_validation"], "not_run")
        self.assertTrue(any(warning.startswith("NOT RUN:") for warning in report["warnings"]))

    def test_require_engine_fails_with_one_actionable_engine_availability_error(self) -> None:
        result = self.run_audit("--require-engine")

        self.assertEqual(result.returncode, 1, result.stderr)
        report = json.loads(result.stdout)
        self.assertEqual(report["status"], "failed")
        self.assertEqual(report["engine_descriptor_validation"], "not_run")
        self.assertEqual(len(report["errors"]), 1)
        self.assertIn("validation was required but unavailable", report["errors"][0])

    def test_metadata_only_does_not_request_engine_descriptor_validation(self) -> None:
        result = self.run_audit("--metadata-only")

        self.assertEqual(result.returncode, 0, result.stderr)
        report = json.loads(result.stdout)
        self.assertEqual(report["status"], "passed")
        self.assertEqual(report["engine_descriptor_validation"], "not_requested")


if __name__ == "__main__":
    unittest.main()
