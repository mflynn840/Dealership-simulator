#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
build_dir="${COUNTYSIM_BUILD_DIR:-${repo_root}/build/CountySimCore}"
build_type="${CMAKE_BUILD_TYPE:-Debug}"
parallel="${CMAKE_BUILD_PARALLEL_LEVEL:-2}"
nlohmann_root="${COUNTYSIM_NLOHMANN_JSON_ROOT:-${HOME}/.local/opt/nlohmann-json3-dev-3.11.3-1}"
cmake_prefix_path="${CMAKE_PREFIX_PATH:-}"

if [[ -f "${nlohmann_root}/usr/share/cmake/nlohmann_json/nlohmann_jsonConfig.cmake" ]]; then
  if [[ -n "${cmake_prefix_path}" ]]; then
    cmake_prefix_path="${nlohmann_root}/usr;${cmake_prefix_path}"
  else
    cmake_prefix_path="${nlohmann_root}/usr"
  fi
fi

cmake -S "${repo_root}/Source/CountySimCore" -B "${build_dir}" \
  -DCMAKE_BUILD_TYPE="${build_type}" \
  -DCMAKE_PREFIX_PATH="${cmake_prefix_path}" \
  -DBUILD_TESTING=ON
cmake --build "${build_dir}" --parallel "${parallel}"
ctest --test-dir "${build_dir}" --output-on-failure
