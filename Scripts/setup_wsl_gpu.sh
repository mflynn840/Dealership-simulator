#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd -- "$SCRIPT_DIR/.." && pwd)"
MESA_VERSION="26.3.2"
MESA_COMMIT="959338a325b2ef29977b68cd67fd34df39a97093"
CACHE_ROOT="${UE_WSL_GPU_CACHE:-$HOME/.cache/mesa-wsl-dzn/$MESA_VERSION}"
SOURCE_DIR="$CACHE_ROOT/source"
BUILD_DIR="$CACHE_ROOT/build"
DEPS_ROOT="$CACHE_ROOT/dependencies"
VENV_DIR="$CACHE_ROOT/venv"
DZN_PREFIX="${UE_WSL_DZN_ROOT:-$HOME/.local/opt/mesa-wsl-dzn/$MESA_VERSION}"
BUILD_JOBS="${DZN_BUILD_JOBS:-4}"

if [[ ! -r /usr/lib/wsl/lib/libd3d12.so || ! -r /usr/lib/wsl/lib/libdxcore.so ]]; then
	printf 'WSL D3D12 GPU-PV libraries were not found under /usr/lib/wsl/lib.\n' >&2
	exit 1
fi

for tool in apt-get dpkg-deb git python3; do
	if ! command -v "$tool" >/dev/null 2>&1; then
		printf 'Required setup tool is missing: %s\n' "$tool" >&2
		exit 1
	fi
done

mkdir -p "$CACHE_ROOT" "$DEPS_ROOT" "$DZN_PREFIX"

if [[ ! -d "$SOURCE_DIR/.git" ]]; then
	rm -rf "$SOURCE_DIR"
	git clone --depth 1 --branch "mesa-$MESA_VERSION" \
		https://gitlab.freedesktop.org/mesa/mesa.git "$SOURCE_DIR"
fi

ACTUAL_COMMIT="$(git -C "$SOURCE_DIR" rev-parse HEAD)"
if [[ "$ACTUAL_COMMIT" != "$MESA_COMMIT" ]]; then
	printf 'Mesa source revision mismatch: expected %s, got %s\n' "$MESA_COMMIT" "$ACTUAL_COMMIT" >&2
	exit 1
fi

if git -C "$SOURCE_DIR" apply --check "$PROJECT_DIR/Scripts/patches/mesa-$MESA_VERSION-wsl-dzn.patch"; then
	git -C "$SOURCE_DIR" apply "$PROJECT_DIR/Scripts/patches/mesa-$MESA_VERSION-wsl-dzn.patch"
elif ! rg -q 'WSL.s D3D12 GPU-PV path' "$SOURCE_DIR/src/microsoft/vulkan/dzn_device.c"; then
	printf 'The WSL DZN patch does not match this Mesa source tree.\n' >&2
	exit 1
fi

python3 -m venv "$VENV_DIR"
"$VENV_DIR/bin/python" -m pip install --disable-pip-version-check meson ninja

DEB_DIR="$CACHE_ROOT/debs"
mkdir -p "$DEB_DIR"
DEV_PACKAGES=(
	libdrm-dev libzstd-dev libelf-dev libexpat1-dev zlib1g-dev
	libxcb1-dev libxcb-dri3-dev libxcb-present-dev libxcb-xfixes0-dev
	libxcb-sync-dev libxcb-randr0-dev libxcb-shm0-dev libxcb-render0-dev libxcb-shape0-dev
	libxcb-xinerama0-dev libx11-dev libx11-xcb-dev libxrandr-dev
	libxrender-dev libxfixes-dev libxdamage-dev libxshmfence-dev
	libxau-dev libxdmcp-dev x11proto-dev xtrans-dev
)
(
	cd "$DEB_DIR"
	apt-get download "${DEV_PACKAGES[@]}"
)
for package in "$DEB_DIR"/*.deb; do
	dpkg-deb -x "$package" "$DEPS_ROOT"
done

export CPATH="$DEPS_ROOT/usr/include:$DEPS_ROOT/usr/include/libdrm${CPATH:+:$CPATH}"
export LIBRARY_PATH="$DEPS_ROOT/usr/lib/x86_64-linux-gnu${LIBRARY_PATH:+:$LIBRARY_PATH}"
export PKG_CONFIG_PATH="$DEPS_ROOT/usr/lib/x86_64-linux-gnu/pkgconfig:$DEPS_ROOT/usr/share/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"

if [[ ! -f "$BUILD_DIR/build.ninja" ]]; then
	"$VENV_DIR/bin/meson" setup "$BUILD_DIR" "$SOURCE_DIR" \
		--prefix="$DZN_PREFIX" \
		--libdir=lib/x86_64-linux-gnu \
		--buildtype=release \
		-Dplatforms=x11 \
		-Dgallium-drivers=[] \
		-Dvulkan-drivers=microsoft-experimental \
		-Dglx=disabled -Degl=disabled -Dshared-glapi=disabled \
		-Dllvm=disabled -Dbuild-tests=false
fi

"$VENV_DIR/bin/ninja" -C "$BUILD_DIR" -j "$BUILD_JOBS" \
	src/microsoft/vulkan/libvulkan_dzn.so

install -Dm755 "$BUILD_DIR/src/microsoft/vulkan/libvulkan_dzn.so" \
	"$DZN_PREFIX/lib/x86_64-linux-gnu/libvulkan_dzn.so"
install -Dm644 "$BUILD_DIR/src/microsoft/vulkan/dzn_icd.x86_64.json" \
	"$DZN_PREFIX/share/vulkan/icd.d/dzn_icd.x86_64.json"

ICD="$DZN_PREFIX/share/vulkan/icd.d/dzn_icd.x86_64.json"
sed -i "s|\"library_path\":.*|\"library_path\": \"$DZN_PREFIX/lib/x86_64-linux-gnu/libvulkan_dzn.so\"|" "$ICD"
printf 'WSL Dozen Vulkan driver installed at %s\n' "$DZN_PREFIX"
printf 'Launch the editor with Scripts/run_editor.sh; it selects this ICD by default.\n'
