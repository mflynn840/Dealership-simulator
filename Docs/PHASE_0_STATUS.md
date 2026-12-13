---
noteId: "23227fb0f5e711f1a30b47a8b5ed7f95"
tags: []
---

# Phase 0 implementation status

Updated: 2026-12-12

This report records observed environment and build state. In-progress work is identified explicitly; planned work is not evidence of completion.

## Default WSL development path

The default graphics target for Linux is Vulkan SM5 through Mesa Dozen (DZN), which translates Vulkan to WSL's D3D12 GPU-PV interface. `Config/Linux/LinuxEngine.ini` selects `SF_VULKAN_SM5`, limits local shader compilation to four workers on this 32-logical-core WSL guest, and `Scripts/run_editor.sh` selects the pinned DZN ICD and WSL D3D12 libraries automatically. This is the required default path for launching the interactive editor and PIE in this container.

1. Run `Scripts/setup_wsl_gpu.sh` once to build/install the pinned WSL DZN driver.
2. Run `Scripts/build_project.sh` to build the Linux game target (the default target).
3. Run `Scripts/build_project.sh editor` to build the project editor and ShaderCompileWorker, then `Scripts/run_editor.sh` to open the project in WSLg. The editor opens the default Third Person map; use Play to run PIE.

See [the WSL GPU and MCP guide](references/WSL_AND_MCP.md#default-wsl-gpu-and-editor-path) for details and troubleshooting.

## Environment snapshot

- Host GPU: NVIDIA GeForce RTX 5080, Windows driver 621.14.
- Linux environment: Ubuntu 24.04.4 under WSL2 with WSLg Wayland/X11 display sockets.
- Host RAM: about 61.4 GiB. `/mnt/c/Users/micha/.wslconfig` caps WSL at 52 GB; Linux reports about 50.9 GiB total.
- After the game build completed, Linux reported about 32 GiB available and 4.2 GiB free swap out of 13 GiB. `docker stats --no-stream` showed `ai-strata-server-1` at about 147 MiB, down from the earlier 27.1 GiB snapshot. Pylance was about 3.7 GiB, the VS Code file watcher about 1.5 GiB, and the relaunched interactive editor about 4.5 GiB. Other local service containers remained active. This is a time-sensitive reading; use `free -h`, `docker stats --no-stream`, and `ps -eo pid,rss,comm,args --sort=-rss | head` before choosing build parallelism.
- `Scripts/build_project.sh` now derives its default UBT action count from live `MemAvailable`, reserves 3 GiB for WSL/editor use, budgets 1.5 GiB per action, and caps parallel actions at eight. Override with `UE_BUILD_JOBS` only when current memory supports it.

## Engine, graphics, and editor

| Item | Observed state |
|---|---|
| Unreal Engine | UE 5.9 source at `~/.local/opt/UnrealEngine-5.9`, branch `5.9`, commit `6f69c116a`; MCP identifies this build as `5.9.0-0`. Bundled Clang 20.1.8 and .NET 10.0.203 are present. |
| WSL Vulkan driver | Mesa Dozen 26.3.2, pinned commit `959338a325b2ef29977b68cd67fd34df39a97093`, installed under `~/.local/opt/mesa-wsl-dzn/26.3.2`. `Scripts/setup_wsl_gpu.sh` builds it in user space and applies the maintained WSL compatibility patch in `Scripts/patches/`. |
| GPU allocation probe | Passed on `Microsoft Direct3D12 (NVIDIA GeForce RTX 5080)`: Vulkan device creation and allocation/binding across all four reported memory types succeeded; buffer device address was available. |
| Project editor build | Passed: `EnterpriseCountyEditor Linux Development`, all 2,795 initial actions completed. After fixing the game-module entrypoint, the incremental editor build also passed all 11 actions. Logs: `/tmp/enterprise-county-editor-build.log` and `/tmp/enterprise-county-editor-build-incremental.log`. |
| ShaderCompileWorker | Built successfully at `Engine/Binaries/Linux/ShaderCompileWorker`; required for source-editor shader compilation. |
| Interactive editor | Relaunched with `Scripts/run_editor.sh` and the DZN ICD after the original process hit a Linux stall-detector SIGSEGV during the memory-heavy final link. Current log: `/tmp/enterprise-county-editor-vulkan-relaunched.log`. Unreal selected DZN on the RTX 5080, opened `/Game/ThirdPerson/Lvl_ThirdPerson`, and the MCP endpoint on `127.0.0.1:8000/mcp` answered as project `EnterpriseCounty`, engine 5.9.0-0. |
| PIE | Started in floating-window mode through editor MCP after the relaunch. `IsPIERunning` returned true; the log records `BP_ThirdPersonGameMode_C`, the `UEDPIE_0_Lvl_ThirdPerson` world, and `PIE: Server logged in`. The interactive editor/PIE process is left running. |
| Existing headless editor | A separate pre-existing `-nullrhi` editor is still running on MCP port 8001. It is not the GPU test; use the interactive editor on port 8000 for visual development. |
| Linux game target | Passed: `EnterpriseCounty Linux Development`; all 1,060 actions completed and the executable is `Binaries/Linux/EnterpriseCounty`. The standalone monolithic link exposed that both template modules declared themselves primary. `TP_ThirdPerson` remains primary; `TP_VehicleAdv` now uses `IMPLEMENT_GAME_MODULE`. The incremental editor target also passed with this change. |

The driver reports that Dozen is experimental and non-conformant. It now supports this WSL development/editor/PIE path, but it is not a shipping-platform graphics certification. Dozen logs descriptor-pool exhaustion during asset initialization; Unreal retries with another descriptor pool, and PIE starts successfully. The startup log also has transient outdated-swapchain and X11 warnings during window setup; no D3D12 device-removal error recurred after the compatibility patch. A high-memory final link coincided with an Unreal Linux stall-detector crash; after memory pressure cleared, the editor reopened and PIE started again. Keep several GiB available during builds and confirm normal window interaction on the Windows desktop.

## Build and gameplay verification

- Linux UE 5.9 Editor build passed on 2026-12-12 after the current seated-pose regression was added. The earlier Linux Development game target build also passed; logs are in `/tmp/enterprise-county-game-build.log`, `/tmp/enterprise-county-game-build-link-fix.log`, and `/tmp/enterprise-county-default-build.log`.
- `Scripts/test_cpp_core.sh` passed on 2026-12-12 (1/1 CTest target). It covers foundational value/ID, receipt, revision, fake-clock, and deterministic scheduler behavior, not complete economic gameplay. CI is configured in `.github/workflows/county-sim-core.yml`.
- `Scripts/test_unreal_automation.sh` passed on 2026-12-12 (6/6 UE 5.9 Editor automation tests): on-foot first/third-person switching, project-owned sandbox/GameMode vehicle routing, cargo van setup, vehicle input and camera behavior, vehicle seat transitions, and graphics frame-pacing settings. The settings test verifies supported caps through 240 FPS, Unlimited mapping, and VSync on/off through `UGameUserSettings`. Seat tests evaluate the imported seated sequence, pelvis anchoring, hand and foot reach without IK stretching, and keep both lower legs inside each vehicle's footwell envelope. These checks do not establish a visually correct rendered pose; the Windows gameplay camera framing and final visual driver fit are still in progress. Log: `/tmp/enterprise-county-automation.log`.
- Win64 Shipping and Editor C++ targets compiled successfully with the local UE 5.9 installation on 2026-12-12. The updated Windows cook, archive, launch, and visual seated-fit check are in progress; do not count those gates as passed until recorded below.
- The project now has automated camera and vehicle transition coverage, but a physics-driven route, traction/landing, simulated economy, multiplayer, persistence, performance budgets, and full regression matrix remain NOT RUN. See [the test specification](plan/TESTING_SPECIFICATION.md).

## Remaining environment work

1. Complete and record the current Win64 cook/package and visual seated-fit check; then validate interactive WSL input and rendered frames on the Windows desktop.
2. Extend automation to physics-driven routes, simulated economy scenarios, multiplayer, persistence, and performance as those systems are implemented.
3. Add cooking/packaging and server-target checks to CI once corresponding game and multiplayer features exist.

## Constraints

- The experimental Dozen WSL path is suitable for development validation on this machine; confirm shipping builds on supported target-platform drivers.
- The Epic Linux launcher is a preview build. Epic sign-in was completed by the user; no launcher credentials are stored in the repository.
- GitHub CLI authentication was completed by the user. Its credential is stored outside the repository in the user config.
- `Docs/plan/` is the product and architecture source of truth. Apply its Gameplay Framework ownership, modular Actor Component, interface/delegate/subsystem, data-driven, and regression-test rules to every feature.
