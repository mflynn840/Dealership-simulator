#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
build_dir="${COUNTYSIM_BUILD_DIR:-${repo_root}/build/CountySimCore}"
build_type="${CMAKE_BUILD_TYPE:-Debug}"
parallel="${CMAKE_BUILD_PARALLEL_LEVEL:-2}"

cmake -S "${repo_root}/Source/CountySimCore" -B "${build_dir}" \
  -DCMAKE_BUILD_TYPE="${build_type}" \
  -DBUILD_TESTING=ON
cmake --build "${build_dir}" --parallel "${parallel}"
ctest --test-dir "${build_dir}" --output-on-failure
