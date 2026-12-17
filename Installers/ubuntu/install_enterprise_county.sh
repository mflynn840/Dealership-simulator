#!/usr/bin/env bash
set -euo pipefail

APP_NAME="Enterprise County"
REPO_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
INSTALL_DIR="${HOME}/Applications/EnterpriseCounty"
DESKTOP_DIR="${HOME}/.local/share/applications"
BIN_LINK="${HOME}/.local/bin/enterprise-county"

echo "==========================================================="
echo "  Installing ${APP_NAME} (Ubuntu Linux Application Setup)"
echo "==========================================================="
echo "Source Repo : ${REPO_DIR}"
echo "Install Dir : ${INSTALL_DIR}"

mkdir -p "${INSTALL_DIR}" "${DESKTOP_DIR}" "${HOME}/.local/bin"

# 1. Check / configure LAN UDP port 7777 if UFW is active
if command -v ufw >/dev/null 2>&1; then
  echo "[1/4] Ensuring LAN multiplayer port 7777/udp is documented..."
  if sudo -n true 2>/dev/null; then
    sudo ufw allow 7777/udp >/dev/null 2>&1 || true
    echo "      Opened 7777/udp in UFW."
  else
    echo "      (Run 'sudo ufw allow 7777/udp' if hosting LAN sessions with UFW enabled.)"
  fi
fi

# 2. Check packaged Linux binaries OR Windows standalone binary via Wine/WSL-interop
LINUX_BIN="${REPO_DIR}/Saved/StagedBuilds/Linux/EnterpriseCounty.sh"
WIN_STAGE_EXE="${INSTALL_DIR}/Win64/EnterpriseCounty.exe"

echo "[2/4] Syncing project runtime & packaged payload into ${INSTALL_DIR}..."
if [ -d "${REPO_DIR}/Installers/payload/Windows" ]; then
  rm -rf "${INSTALL_DIR}/Win64"
  cp -a "${REPO_DIR}/Installers/payload/Windows" "${INSTALL_DIR}/Win64"
fi
cp -f "${REPO_DIR}/EnterpriseCounty.uproject" "${INSTALL_DIR}/EnterpriseCounty.uproject"

# 3. Create executable app runner (prefers native Linux binary if cooked, falls back cleanly to WSL/Win64 or UE Linux Editor)
cat > "${BIN_LINK}" << 'RUNNER'
#!/usr/bin/env bash
set -euo pipefail
APP_DIR="${HOME}/Applications/EnterpriseCounty"
if [ -x "${APP_DIR}/Linux/EnterpriseCounty.sh" ]; then
  exec "${APP_DIR}/Linux/EnterpriseCounty.sh" -WINDOWED -ResX=1600 -ResY=900 "$@"
elif [ -f "${APP_DIR}/Win64/EnterpriseCounty.exe" ]; then
  if command -v wslpath >/dev/null 2>&1 && [ -e /proc/sys/fs/binfmt_misc/WSLInterop ]; then
    WIN_EXE="$(wslpath -w "${APP_DIR}/Win64/EnterpriseCounty.exe")"
    exec cmd.exe /c start "" "${WIN_EXE}" -WINDOWED -ResX=1600 -ResY=900
  elif command -v wine >/dev/null 2>&1; then
    exec wine "${APP_DIR}/Win64/EnterpriseCounty.exe" -WINDOWED -ResX=1600 -ResY=900 "$@"
  fi
fi
echo "Enterprise County runtime executable not found in ${APP_DIR}."
exit 1
RUNNER
chmod +x "${BIN_LINK}"

# 4. Install Ubuntu Application Menu .desktop shortcut
echo "[3/4] Installing Desktop application entry (${DESKTOP_DIR}/enterprise-county.desktop)..."
cat > "${DESKTOP_DIR}/enterprise-county.desktop" << DESKTOP
[Desktop Entry]
Type=Application
Name=Enterprise County
Comment=Open-world Dealership, Construction & Business Simulator
Exec=${BIN_LINK}
Terminal=false
Categories=Game;Simulation;
StartupNotify=true
DESKTOP
chmod +x "${DESKTOP_DIR}/enterprise-county.desktop"
update-desktop-database "${DESKTOP_DIR}" >/dev/null 2>&1 || true

echo "[4/4] Enterprise County installed cleanly!"
echo "      Launch from Ubuntu App Menu ('Enterprise County') or run: ${BIN_LINK}"
