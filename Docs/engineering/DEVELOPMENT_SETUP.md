# Fresh-machine development setup

## Checkout and bootstrap

Use Ubuntu 24.04 in WSL2 for source editing. Unreal Engine, Unreal Editor, UnrealBuildTool, and Windows packaging run on Windows; this project intentionally does not support a Linux Unreal build.

```bash
git clone --recurse-submodules https://github.com/mflynn840/Dealership-simulator.git
cd Dealership-simulator
./setup.sh
```

`setup.sh` installs the Ubuntu build tools (`git`, Git LFS, CMake 3.28+, Python and a C++ compiler), initializes recursive submodules, downloads and checks out Git LFS objects, installs the locked dashboard dependencies and Chromium, and audits for untracked non-ignored files. It downloads the Node version pinned in `.node-version` from the [official Node release archive](https://nodejs.org/download/release/v24.24.0/) and verifies its published SHA-256 checksum. It then checks the Windows UE 5.9 installation, Visual Studio C++ compiler, Windows SDK, and the licensed vehicle source files needed by the package stager.

Use `./setup.sh --source-only` on a source-only Linux machine or `./setup.sh --skip-dashboard-tools` when dashboard browser tests are not needed. `./setup.sh --skip-linux-packages` leaves Ubuntu package installation to the operator. The setup script does not run project tests or build the game.

## One-time Windows installs

Windows software and Fab content require interactive Epic account and license setup. Before running the full bootstrap, install:

1. Epic Games Launcher and Unreal Engine 5.9.
2. A Visual Studio version supported by the installed UE 5.9 build, with **Desktop development with C++**, x64 C++ tools, and a Windows SDK.
3. Epic City Sample Vehicles and Switchboard Vehicle Variety Pack into the local `C:\EnterpriseCountyBuild` project. Follow the asset instructions in `Docs/dealership/IMPLEMENTATION_TRACKER.md` and the live Fab license terms.

Then rerun `./setup.sh` from WSL. The validator checks the engine, compiler, and required vehicle assets without copying or modifying them. `Scripts/package_windows.ps1` stages those licensed assets into the private Windows build workspace when packaging.

## What Git contains

Git tracks the project, C++ and Python source, configuration, tests, documentation, authored/imported game content, asset manifests, and build scripts. Large project assets use Git LFS. The CC0 source library is a pinned recursive submodule. The root `package-lock.json` pins the dashboard test dependencies.

Raw Fab Standard licensed vehicle `.uasset` sources are intentionally kept outside the public repository. A fresh checkout therefore needs those assets installed locally before a full Windows build; `setup.sh` reports missing paths instead of copying licensed files into Git. Epic's engine install and Visual Studio toolchain are also installed machine prerequisites, not project source files.

Generated `Binaries`, `Intermediate`, `Saved`, `DerivedDataCache`, IDE files, and package outputs remain ignored because the tools recreate them. New source files must be committed; bootstrap reports untracked non-ignored files and never runs `git add` automatically.
