---
noteId: "23227fb0f5e711f1a30b47a8b5ed7f95"
tags: []
---

# Phase 0 implementation status

Updated: 2026-12-13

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
- Live `free -h` before the 2026-12-13 editor rebuild reported 50 GiB total, 8.6 GiB used, 37 GiB free, 42 GiB available, and 401 MiB swap used of 13 GiB. The editor was about 4.8 GiB RSS; the largest other processes were VS Code extension host (~1.0 GiB) and Pylance (~0.8 GiB). This is time-sensitive; use `free -h`, `docker stats --no-stream`, and `ps -eo pid,rss,comm,args --sort=-rss | head` before choosing build parallelism.
- `Scripts/build_project.sh` now derives its default UBT action count from live `MemAvailable`, reserves 3 GiB for WSL/editor use, budgets 1.5 GiB per action, and caps parallel actions at eight. Override with `UE_BUILD_JOBS` only when current memory supports it.

## Engine, graphics, and editor

| Item | Observed state |
|---|---|
| Unreal Engine | UE 5.9 source at `~/.local/opt/UnrealEngine-5.9`, branch `5.9`, commit `6f69c116a`; MCP identifies this build as `5.9.0-0`. Bundled Clang 20.1.8 and .NET SDK 10.0.404 are present at the 2026-12-12 toolchain check. |
| WSL Vulkan driver | Mesa Dozen 26.3.2, pinned commit `959338a325b2ef29977b68cd67fd34df39a97093`, installed under `~/.local/opt/mesa-wsl-dzn/26.3.2`. `Scripts/setup_wsl_gpu.sh` builds it in user space and applies the maintained WSL compatibility patch in `Scripts/patches/`. |
| GPU allocation probe | Passed on `Microsoft Direct3D12 (NVIDIA GeForce RTX 5080)`: Vulkan device creation and allocation/binding across all four reported memory types succeeded; buffer device address was available. |
| Project editor build | Passed: `EnterpriseCountyEditor Linux Development`, all 2,795 initial actions completed. After fixing the game-module entrypoint, the incremental editor build also passed all 11 actions. Logs: `/tmp/enterprise-county-editor-build.log` and `/tmp/enterprise-county-editor-build-incremental.log`. |
| ShaderCompileWorker | Built successfully at `Engine/Binaries/Linux/ShaderCompileWorker`; required for source-editor shader compilation. |
| Editor and visual-review MCP | Headless editor is running from `Scripts/run_editor.sh -ModelContextProtocolPort=8005 -RenderOffscreen -unattended -nosplash -NoSound`; it opens no visible game window and serves the official Unreal MCP on loopback port 8005. PIE, six Unreal automation tests, and offscreen captures were exercised successfully in this session. |
| PIE and capture workflow | `Scripts/capture_vehicle_review.py` drove the proving-ground map and captured lit/cutaway views plus speed, gear, wheel-contact, and brake-torque telemetry through loopback MCP. It exercised actual A/D input and 60-second W / 35-second S scenarios for both vehicles without asking the user to open the game or provide screenshots. The fresh 95 mph captures are under ignored `Saved/VehicleReview/pass-2026-12-13-active-95mph/{buggy,van}/`; earlier A/D steering evidence is under `Saved/VehicleReview/pass-2026-12-13-current-profile/`. The `150mph/` folder is historical. |
| Linux game target | Passed: `EnterpriseCounty Linux Development`; all 1,060 actions completed and the executable is `Binaries/Linux/EnterpriseCounty`. The standalone monolithic link exposed that both template modules declared themselves primary. `TP_ThirdPerson` remains primary; `TP_VehicleAdv` now uses `IMPLEMENT_GAME_MODULE`. The incremental editor target also passed with this change. |

The driver reports that Dozen is experimental and non-conformant. It now supports this WSL development/editor/PIE path, but it is not a shipping-platform graphics certification. Dozen logs descriptor-pool exhaustion during asset initialization; Unreal retries with another descriptor pool, and PIE starts successfully. The startup log also has transient outdated-swapchain and X11 warnings during window setup; no D3D12 device-removal error recurred after the compatibility patch. A high-memory final link coincided with an Unreal Linux stall-detector crash; after memory pressure cleared, the editor reopened and PIE started again. Keep several GiB available during builds and confirm normal window interaction on the Windows desktop.

## Build and gameplay verification

- `Scripts/build_project.sh editor` passed after correcting the seat-facing axis (3 C++ compile actions plus link; build parallelism 8). `Scripts/test_unreal_automation.sh` passed 6/6. Coverage includes on-foot view switching, GameMode/map routing, van setup, input and camera behavior, seat transitions, signed steering/IK bounds and graphics frame-pacing settings through 240 FPS with VSync on/off. Log: `/tmp/enterprise-county-automation.log`. Quinn's visible front is mesh-local +Y, so both vehicle profiles now use zero relative actor yaw; the van pedal target was adjusted 5 cm forward within its footwell. Bone-coordinate checks do not establish natural rendered posture.
- `Scripts/test_cpp_core.sh` passed (1/1 CTest target). It covers foundational value/ID, receipt, revision, fake-clock, and deterministic scheduler behavior, not complete economic gameplay. CI is configured in `.github/workflows/county-sim-core.yml`.
- `python3 Scripts/audit_dependencies.py` passed: 13 engine/project plugins and 4 project modules checked. `python3 -m unittest discover -s Scripts -p 'test_*.py' -v` covers the grounded-speed acceptance gate. JSON validation, Python compilation, and `git diff --check` also passed in this pass.
- The active automatic-transmission target is 95 mph. Fresh 60-second W / 35-second S scenarios on the extended 24 km proving ground measured 95.0 mph grounded for the buggy and 95.1 mph grounded for the van. Both observed all six forward gears and automatic reverse motion, with 4/4 wheel contact during braking. Peak summed applied wheel-brake torque was 12,847 Nm for the buggy and 12,548 Nm for the van. Reports and images are under ignored local artifacts in `Saved/VehicleReview/pass-2026-12-13-active-95mph/{buggy,van}/`. This verifies the target profile and these straight-line scenarios only; it does not establish route handling, packaging, or frame-rate acceptance. The separate 144.4 mph result used the superseded 150 mph profile; a 144.9 mph reading remains rejected because its capture showed the vehicle past the road surface.
- Fresh headless captures after the axis correction are under `Saved/VehicleReview/seat-yaw-corrected-2026-12-13/{buggy-d,van-d}/`. Both drivers now face forward, and the van occupant is more readable. The captures still do not pass natural posture, complete leg/pedal visibility, or smooth steering review; keep the visual gate open. This is not a setup or screenshot blocker.
- Actual-key A/D captures with expanded hand-bone telemetry are under `Saved/VehicleReview/seat-axis-input-telemetry-2026-12-13/{buggy-a,buggy-d,van-a,van-d}/`. A maps to -1 and D to +1. With D, the left hand rises and right hand lowers along both wheel rims; A produces the reverse. These samples confirm input sign and IK endpoint direction, while natural full-range steering and posture remain **NOT PASSED**.
- Actual A/D endpoint tests remain numeric evidence only; they do not establish natural continuous hand-over-wheel motion. The old facing regression compared the wrong mannequin axis, forcing the driver sideways; corrected zero-yaw profiles now pass facing checks, but the buggy silhouette/legs remain unnatural and the van's complete seated body is not yet sufficiently visible. Quaternius `Sitting_Idle_Loop` and Fab `Going somewhere in vehicle` remain rejected; `Driving_Loop` remains a temporary base. The free UE5 Manny `16_Driving` mocap candidate is researched but not acquired, imported, or tested. The last live Unreal MCP Fab lookup reported not signed in; private Fab library lookup is unverified. The seat-pose visual gate remains **NOT PASSED**. Lit appearance is separate from unlit geometry diagnostics.
- Win64 Shipping and Editor C++ targets compiled successfully with the local UE 5.9 installation on 2026-12-12. Win64 cook/package, launch, and final Windows visual review are **NOT RUN** in this pass; no blocker was recorded beyond not having run those gates.
- The project now has automated camera and vehicle transition coverage, but a physics-driven route, traction/landing, simulated economy, multiplayer, persistence, performance budgets, and full regression matrix remain NOT RUN. See [the test specification](plan/TESTING_SPECIFICATION.md).

## Remaining environment work

1. Obtain and evaluate the properly licensed authored Manny-compatible `16_Driving` pose. Inspect/import only its driving clip in a disposable test copy and capture both vehicle models. Replace the current prototype seat pose with a proper UE animation/rig path only if the captures improve; preserve the old path until the new one passes.
2. Recheck the 95 mph profile on curves and representative uneven surfaces; test ground contact, steering, braking, and suspension recovery separately from the passed straight-line speed scenarios.
3. Run Win64 cook/package/launch and visual checks; extend automation to simulated economy, multiplayer, persistence, and performance as those systems are implemented.
4. Add cooking/packaging and server-target checks to CI once corresponding game and multiplayer features exist.

## Constraints

- The experimental Dozen WSL path is suitable for development validation on this machine; confirm shipping builds on supported target-platform drivers.
- The Epic Linux launcher is a preview build. Epic sign-in was completed by the user; no launcher credentials are stored in the repository.
- GitHub CLI authentication was completed by the user. Its credential is stored outside the repository in the user config.
- `Docs/plan/` is the product and architecture source of truth. Apply its Gameplay Framework ownership, modular Actor Component, interface/delegate/subsystem, data-driven, and regression-test rules to every feature.
