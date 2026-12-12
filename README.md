---
noteId: "23227fb6f5e711f1a30b47a8b5ed7f95"
tags: []

---

# Enterprise County

An Unreal Engine 5.9 cooperative economic sandbox. The current milestone establishes the playable foundation and development environment; the full game design remains in [Docs/plan/](Docs/plan/README.md).

The player can switch between first-person and third-person views while on foot (V). Vehicle cockpit and chase views are separate (C).

Production architecture rules, Gameplay Framework ownership, Actor Component boundaries, and required regression-test layers are defined in [CORE_ARCHITECTURE.md](Docs/plan/CORE_ARCHITECTURE.md) and [TESTING_SPECIFICATION.md](Docs/plan/TESTING_SPECIFICATION.md). Apply these to every feature; keep Blueprints modular and data-driven.

## Current setup status

See [Phase 0 status](Docs/PHASE_0_STATUS.md). The default development path builds and runs the native Linux Unreal Editor in WSL2 on the WSLg GPU through Mesa Dozen and Vulkan. The pinned driver and compatibility setup are documented in [the WSL GPU setup](Docs/references/WSL_AND_MCP.md#default-wsl-gpu-and-editor-path).

Run `Scripts/setup_wsl_gpu.sh` once to prepare the WSL Vulkan driver. `Scripts/build_project.sh` builds the Linux game target by default; use `Scripts/build_project.sh editor` to build the editor target and shader worker, then `Scripts/run_editor.sh` to open the project in WSLg and test through PIE. Set `UE_ROOT` if the engine lives elsewhere.

The playable sandbox defaults to the project-owned map `/Game/County/Maps/Lvl_CountyDrivingSandbox`. It retains the large World Partition terrain and road network, adds County-specific signage, and spawns a project-owned starter car and cargo van through the sandbox GameMode. The player starts on foot beside the vehicles. Both vehicles start secured in park. Press **E** near a free vehicle to get in; press **E** while driving to brake and automatically get out once stopped. **W** selects first gear and the automatic transmission shifts up as speed builds. **S** brakes while moving forward, then shifts into reverse when the vehicle slows below crawl speed; holding it then drives backward. The same character is reused through seat transitions. Each vehicle configures its seat, steering wheel, vehicle-local pedal targets, and lower-leg envelope through `VehicleSeatComponent`; the buggy has a widened open-top foot cubby around the raised pedal area. On foot, **V** switches between first- and third-person views. In a vehicle, **C** switches between cockpit and chase views. The chase camera preserves its orbit while stopped and eases back only once the vehicle moves forward. **F2** or **Tab** opens the controls menu; **Esc** closes it. **F1** opens graphics settings. There are no persistent on-screen control hints. The speedometer retains its true km/h conversion; motion blur is disabled, camera framing responds to speed, and the visible steering wheel turns with steering input. This is the first driving slice, not the complete county or economy simulation.

To build and launch the native Windows Shipping game from WSL, run:

```bash
PackageScriptWindowsPath="$(wslpath -w Scripts/package_windows.ps1)"
powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "$PackageScriptWindowsPath" -Configuration Shipping -Launch
```

The package is written under `%LOCALAPPDATA%\EnterpriseCounty\Builds\Windows\Shipping\EnterpriseCounty.exe`.

## Documentation

- [Game design and system specifications](Docs/plan/README.md)
- [Unreal, C++, WSL, and MCP references](Docs/references/README.md)
- [Phase 0 status and blockers](Docs/PHASE_0_STATUS.md)

## Tests

Run `Scripts/test_cpp_core.sh` for pure C++ core tests and `Scripts/test_unreal_automation.sh` for the UE editor regression suite. The five current Unreal tests cover on-foot camera switching, unique project map/default vehicle routing, cargo van setup, vehicle input/camera switching, and stopped-only seat enter/exit with the prior on-foot camera choice restored. Seat checks cover the seated pose, every lower-leg joint within each vehicle's footwell bounds, and both hands following wheel rotation. The broader simulated-economy, driven route, multiplayer, save/reload, and performance suites in [TESTING_SPECIFICATION.md](Docs/plan/TESTING_SPECIFICATION.md) are still pending; these five automation tests do not replace them.
