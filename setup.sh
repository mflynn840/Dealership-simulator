#!/usr/bin/env bash
set -Eeuo pipefail

repo_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
source_only=false
install_linux_packages=true
install_dashboard_tools=true

usage() {
  cat <<'USAGE'
Usage: ./setup.sh [options]

Prepare an Ubuntu/WSL development checkout: install host tooling, initialize
Git submodules, download Git LFS assets, and install dashboard test tooling.
By default it also checks the Windows Unreal 5.9 toolchain and locally licensed
vehicle packs required by the Windows packaging script.

Options:
  --source-only           Skip the Windows Unreal and Fab prerequisite check.
  --skip-linux-packages   Do not call apt; require the host tools to be present.
  --skip-dashboard-tools  Skip npm and Playwright browser setup.
  -h, --help              Show this help.
USAGE
}

while (($#)); do
  case "$1" in
    --source-only) source_only=true ;;
    --skip-linux-packages) install_linux_packages=false ;;
    --skip-dashboard-tools) install_dashboard_tools=false ;;
    -h|--help) usage; exit 0 ;;
    *) printf 'Unknown option: %s\n' "$1" >&2; usage >&2; exit 2 ;;
  esac
  shift
done

if [[ ! -f "${repo_root}/EnterpriseCounty.uproject" ]] || ! git -C "${repo_root}" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
  printf 'Run this script from a Git checkout containing EnterpriseCounty.uproject.\n' >&2
  printf 'Clone with: git clone --recurse-submodules <repository-url>\n' >&2
  exit 2
fi

if [[ ! -r /etc/os-release ]]; then
  printf '%s\n' 'Cannot identify the host Linux distribution from /etc/os-release.' >&2
  exit 2
fi
. /etc/os-release
if [[ "${ID:-}" != ubuntu && "${install_linux_packages}" == true ]]; then
  printf '%s\n' 'Automatic system package installation targets the project Ubuntu 24.04 WSL environment.' >&2
  printf '%s\n' 'Install the listed tools manually and rerun with --skip-linux-packages on another distribution.' >&2
  exit 2
fi

if [[ "${install_linux_packages}" == true ]]; then
  if ((EUID == 0)); then
    sudo_cmd=()
  elif command -v sudo >/dev/null 2>&1; then
    sudo_cmd=(sudo)
  else
    printf '%s\n' 'sudo is required to install the Ubuntu build tools.' >&2
    exit 2
  fi

  export DEBIAN_FRONTEND=noninteractive
  "${sudo_cmd[@]}" apt-get update
  "${sudo_cmd[@]}" apt-get install -y --no-install-recommends \
    build-essential ca-certificates cmake curl git git-lfs python3 xz-utils
fi

for required_tool in git git-lfs cmake python3; do
  if ! command -v "${required_tool}" >/dev/null 2>&1; then
    printf 'Required tool is missing: %s\n' "${required_tool}" >&2
    exit 2
  fi
done

cmake_version="$(cmake --version | sed -n '1s/^cmake version //p')"
if [[ -z "${cmake_version}" ]] || ! python3 - "${cmake_version}" <<'PY'
import sys
parts = tuple(int(part) for part in sys.argv[1].split(".")[:2])
raise SystemExit(0 if parts >= (3, 28) else 1)
PY
then
  printf 'CMake 3.28 or newer is required; found %s.\n' "${cmake_version:-unknown}" >&2
  exit 2
fi

git -C "${repo_root}" lfs install
git -C "${repo_root}" submodule sync --recursive
git -C "${repo_root}" submodule update --init --recursive
git -C "${repo_root}" lfs pull
git -C "${repo_root}" lfs checkout
git -C "${repo_root}" lfs fsck
git -C "${repo_root}" submodule foreach --recursive 'git lfs install --local && git lfs pull && git lfs checkout && git lfs fsck'

if [[ ! -f "${repo_root}/package-lock.json" ]]; then
  printf '%s\n' 'package-lock.json is missing; dashboard dependencies are not reproducibly pinned.' >&2
  exit 2
fi
if [[ "${install_dashboard_tools}" == true ]]; then
  for required_tool in curl sha256sum xz; do
    if ! command -v "${required_tool}" >/dev/null 2>&1; then
      printf 'Pinned Node setup requires %s. Rerun without --skip-linux-packages or install it manually.\n' "${required_tool}" >&2
      exit 2
    fi
  done

  node_version="$(tr -d '\r\n' < "${repo_root}/.node-version")"
  if [[ ! "${node_version}" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
    printf 'Invalid Node version in .node-version: %s\n' "${node_version}" >&2
    exit 2
  fi
  case "$(uname -m)" in
    x86_64) node_arch=x64 ;;
    aarch64|arm64) node_arch=arm64 ;;
    *) printf 'Unsupported Node binary architecture: %s\n' "$(uname -m)" >&2; exit 2 ;;
  esac
  node_install_root="${HOME}/.local/share/enterprise-county/node-v${node_version}-linux-${node_arch}"
  if [[ ! -x "${node_install_root}/bin/node" ]]; then
    download_dir="$(mktemp -d)"
    trap 'rm -rf "${download_dir}"' EXIT
    node_archive="node-v${node_version}-linux-${node_arch}.tar.xz"
    node_release_url="https://nodejs.org/dist/v${node_version}"
    curl --fail --location --silent --show-error "${node_release_url}/${node_archive}" --output "${download_dir}/${node_archive}"
    curl --fail --location --silent --show-error "${node_release_url}/SHASUMS256.txt" --output "${download_dir}/SHASUMS256.txt"
    node_checksum="$(awk -v archive="${node_archive}" '$2 == archive || $2 == "*" archive { print $1; exit }' "${download_dir}/SHASUMS256.txt")"
    if [[ -z "${node_checksum}" ]]; then
      printf 'The official Node checksum list did not include %s.\n' "${node_archive}" >&2
      exit 2
    fi
    (cd "${download_dir}" && printf '%s  %s\n' "${node_checksum}" "${node_archive}" | sha256sum --check --status)
    mkdir -p "${HOME}/.local/share/enterprise-county"
    node_staging_root="${node_install_root}.tmp.$$"
    mkdir -p "${node_staging_root}"
    tar --extract --xz --file "${download_dir}/${node_archive}" --directory "${node_staging_root}" --strip-components=1
    mv "${node_staging_root}" "${node_install_root}"
    rm -rf "${download_dir}"
    trap - EXIT
  fi
  export PATH="${node_install_root}/bin:${PATH}"
  if [[ "$(node --version)" != "v${node_version}" ]]; then
    printf 'Node install mismatch: expected v%s, found %s.\n' "${node_version}" "$(node --version)" >&2
    exit 2
  fi
  npm --prefix "${repo_root}" ci
  npx --prefix "${repo_root}" playwright install --with-deps chromium
fi

untracked_files="$(git -C "${repo_root}" ls-files --others --exclude-standard)"
if [[ -n "${untracked_files}" ]]; then
  printf '%s\n' 'Untracked, non-ignored files remain in the checkout. Review and track source files before relying on a fresh clone:' >&2
  printf '%s\n' "${untracked_files}" >&2
  exit 2
fi

if [[ "${source_only}" == true ]]; then
  printf '%s\n' 'Source checkout setup passed. Windows Unreal prerequisites were explicitly skipped.'
  exit 0
fi

powershell_command=''
if command -v powershell.exe >/dev/null 2>&1; then
  powershell_command="$(command -v powershell.exe)"
elif command -v pwsh.exe >/dev/null 2>&1; then
  powershell_command="$(command -v pwsh.exe)"
fi
if [[ -z "${powershell_command}" ]] || ! command -v wslpath >/dev/null 2>&1; then
  printf '%s\n' 'Windows PowerShell through WSL was not found. UE 5.9 packaging requires the Windows UE install, Visual Studio C++ tools, and locally licensed Fab vehicle packs.' >&2
  printf '%s\n' 'Install/prepare those on Windows, then rerun setup.sh; use --source-only only for source-only work.' >&2
  exit 2
fi

windows_repo_root="$(wslpath -w "${repo_root}")"
windows_prerequisite_script="$(wslpath -w "${repo_root}/Scripts/verify_windows_build_prerequisites.ps1")"
"${powershell_command}" -NoLogo -NoProfile -ExecutionPolicy Bypass \
  -File "${windows_prerequisite_script}" -RepositoryRoot "${windows_repo_root}"

printf '%s\n' 'Setup passed. Git-managed source, submodules, and LFS files are ready; Windows UE 5.9 and private vehicle assets were found.'
