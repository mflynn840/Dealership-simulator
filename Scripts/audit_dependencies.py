#!/usr/bin/env python3
"""Validate checked-in dependency metadata and, when available, Unreal descriptors."""

from __future__ import annotations

import argparse
import json
import os
import re
import sys
from pathlib import Path
from typing import Any


ROOT = Path(__file__).resolve().parents[1]
PROJECT_FILE = ROOT / "EnterpriseCounty.uproject"
REGISTRY_FILE = ROOT / "Docs/engineering/dependencies.json"
ALLOWED_STATUSES = {
    "Required",
    "Installed",
    "Configured",
    "Actively used",
    "Approved for future implementation",
    "Under evaluation",
    "Deferred",
    "Rejected",
    "Deprecated",
}


def read_json(path: Path) -> dict[str, Any]:
    with path.open(encoding="utf-8") as stream:
        value = json.load(stream)
    if not isinstance(value, dict):
        raise ValueError(f"Expected a JSON object at {path}")
    return value


def module_literal_present(source: str, module_name: str) -> bool:
    return re.search(rf"[\"']{re.escape(module_name)}[\"']", source) is not None


def check_unique_records(records: list[dict[str, Any]], field: str, label: str, errors: list[str]) -> None:
    seen: set[str] = set()
    for record in records:
        value = record.get(field)
        if not isinstance(value, str) or not value:
            continue
        if value in seen:
            errors.append(f"Duplicate {label}: {value}")
        seen.add(value)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--json", action="store_true", help="Emit a structured audit report")
    parser.add_argument("--inventory", action="store_true", help="List explicit project plugin entries")
    parser.add_argument(
        "--metadata-only",
        action="store_true",
        help="Validate checked-in project/registry/docs without requiring an installed Unreal Engine",
    )
    parser.add_argument(
        "--require-engine",
        action="store_true",
        help="Fail when installed Unreal Engine descriptors/modules cannot be inspected",
    )
    args = parser.parse_args()
    if args.metadata_only and args.require_engine:
        parser.error("--metadata-only cannot be combined with --require-engine")

    errors: list[str] = []
    warnings: list[str] = []
    checks: list[str] = []
    try:
        project = read_json(PROJECT_FILE)
        registry = read_json(REGISTRY_FILE)
    except (OSError, json.JSONDecodeError, ValueError) as error:
        print(f"Dependency audit could not load its inputs: {error}", file=sys.stderr)
        return 2

    engine_root = Path(os.environ.get("UE_ROOT", Path.home() / ".local/opt/UnrealEngine-5.9")).expanduser()
    engine_plugins_root = engine_root / "Engine/Plugins"
    engine_source_root = engine_root / "Engine/Source"
    engine_is_available = engine_plugins_root.is_dir() and engine_source_root.is_dir()
    if args.metadata_only:
        engine_validation_state = "not_requested"
    elif engine_is_available:
        engine_validation_state = "passed"
    else:
        engine_validation_state = "not_run"
        warning = (
            "NOT RUN: installed Unreal Engine descriptor/module validation is unavailable because "
            f"{engine_plugins_root} or {engine_source_root} does not exist. "
            "Set UE_ROOT to a complete installed engine, or run --require-engine on the approved engine host."
        )
        warnings.append(warning)
        if args.require_engine:
            errors.append(f"Installed Unreal Engine validation was required but unavailable: {engine_root}")

    plugin_roots = [engine_plugins_root] if engine_validation_state == "passed" else []
    project_plugins = ROOT / "Plugins"
    if project_plugins.is_dir() and not args.metadata_only:
        plugin_roots.append(project_plugins)
    plugin_descriptors: dict[str, tuple[Path, dict[str, Any]]] = {}
    for plugin_root in plugin_roots:
        if not plugin_root.is_dir():
            continue
        for descriptor_path in plugin_root.rglob("*.uplugin"):
            try:
                descriptor = read_json(descriptor_path)
            except (OSError, json.JSONDecodeError, ValueError):
                continue
            plugin_descriptors[descriptor_path.stem] = (descriptor_path, descriptor)

    installed_module_names: set[str] = set()
    if engine_validation_state == "passed":
        all_module_files = list(engine_source_root.rglob("*.Build.cs"))
        all_module_files.extend(path for root in plugin_roots for path in root.rglob("*.Build.cs"))
        installed_module_names = {path.name.removesuffix(".Build.cs") for path in all_module_files}

    project_plugin_entries = [
        entry for entry in project.get("Plugins", [])
        if isinstance(entry, dict) and isinstance(entry.get("Name"), str)
    ]
    check_unique_records(project_plugin_entries, "Name", "project plugin entry", errors)
    project_plugins_by_name = {entry["Name"]: entry for entry in project_plugin_entries}
    for key, name in (
        ("plugins", "plugin_id"),
        ("module_owners", "project_module"),
        ("build_targets", "target"),
        ("external_development_tools", "name"),
        ("third_party_libraries", "name"),
        ("asset_sources", "name"),
        ("future_candidates", "name"),
        ("framework_ownership", "responsibility"),
        ("sample_project_evaluations", "name"),
    ):
        check_unique_records(registry.get(key, []), name, f"{key} record {name}", errors)

    for key in ("plugins", "future_candidates"):
        for record in registry.get(key, []):
            modules = record.get("exact_module_ids", [])
            if len(modules) != len(set(modules)):
                errors.append(f"{record.get('name', key)}: duplicate exact_module_ids")
    runtime_builds: dict[str, str] = {}
    required_module_fields = {
        "project_module", "build_cs", "public_dependencies", "private_dependencies",
        "domain", "runtime_or_editor",
    }
    for module in registry.get("module_owners", []):
        missing = sorted(required_module_fields - module.keys())
        if missing:
            errors.append(f"Module owner {module.get('project_module', '<unnamed>')}: missing fields {missing}")
        build_file = ROOT / module.get("build_cs", "")
        if not build_file.is_file():
            errors.append(f"Missing module Build.cs: {module.get('build_cs')}")
            continue
        source = build_file.read_text(encoding="utf-8")
        runtime_builds[module.get("project_module", build_file.stem)] = source
        checks.append(f"Build.cs present: {module.get('build_cs')}")
        for dependency in module.get("public_dependencies", []):
            if not module_literal_present(source, dependency):
                errors.append(f"{module.get('build_cs')} does not declare listed public module '{dependency}'")
        for dependency in module.get("private_dependencies", []):
            if not isinstance(dependency, str):
                continue
            module_name = dependency.split()[0]
            if not module_literal_present(source, module_name):
                errors.append(f"{module.get('build_cs')} does not declare listed private module '{module_name}'")
            if "Target.bBuildEditor" in dependency and "Target.bBuildEditor" not in source:
                errors.append(f"{module.get('build_cs')} lists {module_name} as editor-only but has no Target.bBuildEditor guard")

    for target in registry.get("build_targets", []):
        missing = sorted({"target", "target_type", "target_cs", "modules"} - target.keys())
        if missing:
            errors.append(f"Build target {target.get('target', '<unnamed>')}: missing fields {missing}")
        target_file = ROOT / target.get("target_cs", "")
        if not target_file.is_file():
            errors.append(f"Missing Target.cs: {target.get('target_cs')}")
            continue
        source = target_file.read_text(encoding="utf-8")
        if f"TargetType.{target.get('target_type')}" not in source:
            errors.append(f"{target.get('target_cs')} does not declare TargetType.{target.get('target_type')}")
        for module_name in target.get("modules", []):
            if not module_literal_present(source, module_name):
                errors.append(f"{target.get('target_cs')} does not list target module '{module_name}'")

    required_plugin_fields = {
        "name", "plugin_id", "exact_module_ids", "installed_version",
        "supported_unreal_versions", "official_documentation", "local_documentation",
        "descriptor", "installation_procedure", "activation_procedure",
        "build_cs_dependencies", "relevant_headers_apis", "configuration",
        "intended_subsystem", "integration_points", "classification",
        "platform_compatibility", "license_requirements", "performance_considerations",
        "known_limitations", "alternatives", "adoption_status", "decision", "project_enabled",
    }
    for dependency in registry.get("plugins", []):
        name = dependency.get("plugin_id", "")
        missing = sorted(required_plugin_fields - dependency.keys())
        if missing:
            errors.append(f"{name or '<unnamed plugin>'}: missing registry fields {missing}")
        status = dependency.get("adoption_status")
        if status not in ALLOWED_STATUSES:
            errors.append(f"{name}: invalid adoption_status {status!r}")
        if not dependency.get("official_documentation"):
            errors.append(f"{name}: missing official documentation URL")
        for local_doc in dependency.get("local_documentation", []):
            doc_path = local_doc.split("#", 1)[0]
            if not (ROOT / doc_path).is_file():
                errors.append(f"{name}: missing local documentation {doc_path}")

        descriptor_entry = plugin_descriptors.get(name)
        if engine_validation_state != "passed":
            continue
        if descriptor_entry is None:
            errors.append(f"{name}: plugin descriptor is not installed under {engine_root / 'Engine/Plugins'} or project Plugins")
            continue
        descriptor_path, descriptor = descriptor_entry
        checks.append(f"Installed plugin descriptor: {descriptor_path.relative_to(engine_root) if descriptor_path.is_relative_to(engine_root) else descriptor_path}")

        expected_version = re.match(r"\s*(\d+(?:\.\d+)*)", dependency.get("installed_version", ""))
        actual_version = str(descriptor.get("VersionName") or descriptor.get("Version") or "unknown")
        if expected_version and expected_version.group(1) != actual_version:
            errors.append(f"{name}: registry version {expected_version.group(1)} does not match descriptor version {actual_version}")

        project_entry = project_plugins_by_name.get(name)
        expected_enabled = dependency.get("project_enabled")
        if not isinstance(expected_enabled, bool):
            errors.append(f"{name}: project_enabled must be recorded as a boolean")
        else:
            effective_enabled = (
                project_entry.get("Enabled") is True
                if project_entry is not None and "Enabled" in project_entry
                else descriptor.get("EnabledByDefault") is True
            )
            if expected_enabled != effective_enabled:
                errors.append(
                    f"{name}: registry project_enabled={expected_enabled} does not match "
                    f"effective .uproject/descriptor state {effective_enabled}"
                )
            else:
                source = "project entry" if project_entry is not None else "engine default"
                checks.append(f"Effective plugin enablement matches: {name} enabled={effective_enabled} ({source})")

        descriptor_modules = {
            item.get("Name")
            for item in descriptor.get("Modules", [])
            if isinstance(item, dict) and isinstance(item.get("Name"), str)
        }
        for module_name in dependency.get("exact_module_ids", []):
            if module_name not in descriptor_modules and module_name not in installed_module_names:
                errors.append(f"{name}: module identifier '{module_name}' is not present in its descriptor or installed engine Build.cs modules")

    registry_plugin_ids = {dependency.get("plugin_id") for dependency in registry.get("plugins", [])}
    for project_plugin_name in project_plugins_by_name:
        if project_plugin_name not in registry_plugin_ids:
            errors.append(f"EnterpriseCounty.uproject plugin '{project_plugin_name}' is missing from the dependency registry")

    for build_file, module_names in (
        (item["file"], item.get("modules", []))
        for plugin in registry.get("plugins", [])
        for item in plugin.get("build_cs_dependencies", [])
    ):
        path = ROOT / build_file
        if not path.is_file():
            errors.append(f"Missing plugin module owner file: {build_file}")
            continue
        source = path.read_text(encoding="utf-8")
        for module_name in module_names:
            if not module_literal_present(source, module_name):
                errors.append(f"{build_file} does not declare registry plugin module '{module_name}'")

    for tool in registry.get("external_development_tools", []):
        missing = sorted({"name", "adoption_status", "runtime_dependency", "purpose", "official_documentation", "platform_compatibility", "license_or_terms"} - tool.keys())
        if missing:
            errors.append(f"External development tool {tool.get('name', '<unnamed>')}: missing fields {missing}")
        if tool.get("adoption_status") not in ALLOWED_STATUSES:
            errors.append(f"External development tool {tool.get('name', '<unnamed>')}: invalid adoption_status")

    for library in registry.get("third_party_libraries", []):
        missing = sorted(
            {
                "name", "version_requirement", "adoption_status", "scope", "purpose",
                "source_files", "standalone_build", "unreal_build", "installed_current_host",
                "official_documentation", "license_or_terms", "resolution_plan",
            }
            - library.keys()
        )
        if missing:
            errors.append(f"Third-party library {library.get('name', '<unnamed>')}: missing fields {missing}")
        if library.get("adoption_status") not in ALLOWED_STATUSES:
            errors.append(f"Third-party library {library.get('name', '<unnamed>')}: invalid adoption_status")
        for source_file in library.get("source_files", []):
            if not (ROOT / source_file).is_file():
                errors.append(f"Third-party library {library.get('name', '<unnamed>')}: missing source file {source_file}")

    for source in registry.get("asset_sources", []):
        missing = sorted({"name", "paths", "adoption_status", "license_status", "provenance_action"} - source.keys())
        if missing:
            errors.append(f"Asset source {source.get('name', '<unnamed>')}: missing fields {missing}")
        if source.get("adoption_status") not in ALLOWED_STATUSES:
            errors.append(f"Asset source {source.get('name', '<unnamed>')}: invalid adoption_status")
        for asset_path in source.get("paths", []):
            if any(character in asset_path for character in "*?["):
                path_exists = any(ROOT.glob(asset_path))
            else:
                path_exists = (ROOT / asset_path).exists()
            if not path_exists:
                errors.append(f"Asset source {source.get('name', '<unnamed>')}: missing path {asset_path}")

    for candidate in registry.get("future_candidates", []):
        missing = sorted({"name", "adoption_status", "reason", "exact_module_ids", "official_documentation", "license_and_platform"} - candidate.keys())
        if missing:
            errors.append(f"Future candidate {candidate.get('name', '<unnamed>')}: missing fields {missing}")
        if candidate.get("adoption_status") not in ALLOWED_STATUSES:
            errors.append(f"Future candidate {candidate.get('name', '<unnamed>')}: invalid adoption_status")
        plugin_id = candidate.get("plugin_id")
        if plugin_id and engine_validation_state == "passed":
            descriptor_entry = plugin_descriptors.get(plugin_id)
            if descriptor_entry is None:
                errors.append(f"Future candidate {candidate.get('name')}: plugin descriptor '{plugin_id}' is not installed in this engine")
            else:
                descriptor = descriptor_entry[1]
                descriptor_modules = {
                    item.get("Name") for item in descriptor.get("Modules", [])
                    if isinstance(item, dict) and isinstance(item.get("Name"), str)
                }
                for module_name in candidate.get("exact_module_ids", []):
                    if module_name not in descriptor_modules and module_name not in installed_module_names:
                        errors.append(f"Future candidate {candidate.get('name')}: module '{module_name}' is not present in installed UE 5.9")

    for owner in registry.get("framework_ownership", []):
        missing = sorted({"responsibility", "owner_framework", "adoption_status", "current_integration", "reuse_rule"} - owner.keys())
        if missing:
            errors.append(f"Framework owner {owner.get('responsibility', '<unnamed>')}: missing fields {missing}")
        if owner.get("adoption_status") not in ALLOWED_STATUSES:
            errors.append(f"Framework owner {owner.get('responsibility', '<unnamed>')}: invalid adoption_status")

    for sample in registry.get("sample_project_evaluations", []):
        missing = sorted({"name", "availability", "adoption_status", "evaluation", "source_url"} - sample.keys())
        if missing:
            errors.append(f"Sample project {sample.get('name', '<unnamed>')}: missing fields {missing}")
        if sample.get("adoption_status") not in ALLOWED_STATUSES:
            errors.append(f"Sample project {sample.get('name', '<unnamed>')}: invalid adoption_status")
        local_path = sample.get("local_path")
        if local_path and not (ROOT / local_path).exists() and not Path(local_path).expanduser().exists():
            errors.append(f"Sample project {sample.get('name', '<unnamed>')}: missing local path {local_path}")
        engine_relative_path = sample.get("engine_relative_path")
        if engine_relative_path and engine_validation_state == "passed" and not (engine_root / engine_relative_path).exists():
            errors.append(f"Sample project {sample.get('name', '<unnamed>')}: missing engine sample path {engine_relative_path}")

    for module_name, source in runtime_builds.items():
        for plugin in registry.get("plugins", []):
            descriptor_entry = plugin_descriptors.get(plugin.get("plugin_id", ""))
            if not descriptor_entry:
                continue
            _, descriptor = descriptor_entry
            editor_modules = {
                item.get("Name")
                for item in descriptor.get("Modules", [])
                if isinstance(item, dict) and item.get("Type") == "Editor"
            }
            for editor_module in editor_modules:
                if module_literal_present(source, editor_module):
                    errors.append(f"Runtime module {module_name} references editor-only plugin module {editor_module}")

    if args.inventory:
        print("Explicit .uproject plugin entries:")
        for name, entry in sorted(project_plugins_by_name.items()):
            found = name in plugin_descriptors
            print(f"  {name}: enabled={entry.get('Enabled')} installed={'yes' if found else 'no'}")

    report = {
        "status": "failed" if errors else "passed",
        "engine_root": str(engine_root),
        "metadata_only": args.metadata_only,
        "engine_descriptor_validation": engine_validation_state,
        "plugins_audited": len(registry.get("plugins", [])),
        "project_modules_audited": len(registry.get("module_owners", [])),
        "checks": checks,
        "warnings": warnings,
        "errors": errors,
    }
    if args.json:
        print(json.dumps(report, indent=2))
    elif not args.inventory:
        print(
            f"Dependency audit {report['status']}: {report['plugins_audited']} plugins and "
            f"{report['project_modules_audited']} project modules checked; "
            f"engine descriptor validation={engine_validation_state}."
        )
        for warning in warnings:
            print(f"WARN: {warning}")
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
    return 1 if errors else 0


if __name__ == "__main__":
    raise SystemExit(main())
