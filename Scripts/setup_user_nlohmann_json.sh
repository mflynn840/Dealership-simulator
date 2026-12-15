#!/usr/bin/env bash
set -euo pipefail

package_spec="${COUNTYSIM_NLOHMANN_PACKAGE_SPEC:-nlohmann-json3-dev=3.11.3-1}"
install_root="${COUNTYSIM_NLOHMANN_JSON_ROOT:-${HOME}/.local/opt/nlohmann-json3-dev-3.11.3-1}"
config_path="${install_root}/usr/share/cmake/nlohmann_json/nlohmann_jsonConfig.cmake"
header_path="${install_root}/usr/include/nlohmann/json.hpp"

if [[ -f "${config_path}" && -f "${header_path}" ]]; then
    printf 'Using existing user-local nlohmann/json package at %s\n' "${install_root}"
    exit 0
fi

if ! command -v apt >/dev/null || ! command -v dpkg-deb >/dev/null; then
    printf '%s\n' 'apt and dpkg-deb are required to stage nlohmann-json3-dev without sudo.' >&2
    exit 1
fi

temporary_directory="$(mktemp -d)"
trap 'rm -rf "${temporary_directory}"' EXIT

(
    cd "${temporary_directory}"
    apt download "${package_spec}"
)

package_archive="$(find "${temporary_directory}" -maxdepth 1 -type f -name 'nlohmann-json3-dev_*.deb' -print -quit)"
if [[ -z "${package_archive}" ]]; then
    printf 'Could not download %s into %s\n' "${package_spec}" "${temporary_directory}" >&2
    exit 1
fi

mkdir -p "${install_root}"
dpkg-deb -x "${package_archive}" "${install_root}"

if [[ ! -f "${config_path}" || ! -f "${header_path}" ]]; then
    printf 'Extracted %s but did not find expected CMake/header files under %s\n' "${package_spec}" "${install_root}" >&2
    exit 1
fi

printf 'Installed user-local %s at %s\n' "${package_spec}" "${install_root}"
printf 'Run Scripts/test_cpp_core.sh with COUNTYSIM_NLOHMANN_JSON_ROOT=%s if needed.\n' "${install_root}"
