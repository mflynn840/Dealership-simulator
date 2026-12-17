---
noteId: "23227fb5f5e711f1a30b47a8b5ed7f95"
tags: []

---

# WSL, Epic sign-in, and Unreal MCP

> **Current decision:** The Linux Unreal Engine, Editor, and Linux build/test path are disabled at the user's request. Do not follow the historical Linux/DZN setup instructions in this document or run the legacy WSL scripts. Use the configured Windows Unreal installation. Prefer the OpenHands Unreal MCP relay for automation; when it is unavailable, agents may launch the Windows Editor or game directly using verified Windows paths. Verify the Windows project copy is synchronized with WSL source before using it for a build or gameplay test. The Linux engine checkout has been deleted; the Windows Editor does not need it.

## WSL workstation

- [Microsoft WSL documentation](https://learn.microsoft.com/windows/wsl/)
- [Run Linux GUI apps in WSL](https://learn.microsoft.com/windows/wsl/tutorials/gui-apps)
- [GPU acceleration in WSL](https://learn.microsoft.com/windows/wsl/tutorials/gpu-compute)
- [Epic Linux Unreal downloads](https://www.unrealengine.com/linux)
- [Epic Games Launcher for Linux](https://launcher.epicgames.com/)
- [Install Unreal Engine](https://dev.epicgames.com/documentation/en-us/unreal-engine/install-unreal-engine?application_version=5.9)

Keep source edits in the WSL project checkout. The supported Editor runtime is the separately configured Windows project; do not install or launch the Linux Editor. Starting the Windows Editor/game directly is permitted if MCP is unavailable. Resolve its executable and project path from the local configuration or Windows installation rather than assuming a path; a direct launch does not by itself prove source synchronization or gameplay success.

WSL-specific GPU, GUI, disk, compiler, login persistence, and file permission behavior must be measured here. The host GPU being visible does not prove Unreal's Vulkan renderer or editor is healthy.

### Historical WSL GPU and Editor path — disabled

The project uses the native Linux Unreal Editor inside WSL2 with the WSLg display. On this host, Mesa Dozen (DZN) 26.3.2 translates Vulkan SM5 through WSL's D3D12 GPU-PV libraries to the NVIDIA RTX 5080. The project pins `SF_VULKAN_SM5`; this is the default renderer, not an optional fallback. Linux project config reserves 85% of logical CPU cores during local shader compilation so the editor and WSL remain responsive under the current memory ceiling.

The former Linux workflow used a locally built Mesa Dozen driver. It is retired: do not run `Scripts/setup_wsl_gpu.sh` or attempt to install/rebuild the Linux Editor.

The former WSL Linux build and automation scripts are disabled at the user's request. Do not invoke them or override their refusal with a direct UnrealBuildTool/Editor command.

To verify GPU selection, inspect the editor log for `LogRHI: RHI Adapter Info` and `Microsoft Direct3D12 (NVIDIA GeForce RTX 5080)`, plus Vulkan driver `Dozen`. The editor must stay running and show its normal project window; a headless `-nullrhi` process does not prove GPU rendering.

This WSL renderer is a development path built on Mesa's experimental, non-conformant Dozen driver. It enables local editor/PIE iteration and Vulkan SM5 builds, but does not certify a shipping renderer. Validate release builds on the target platform's supported graphics driver.

This host has 61.4 GiB physical RAM; the current `/mnt/c/Users/micha/.wslconfig` sets a 52 GB WSL memory ceiling, reported as about 50 GiB by Linux. Use `free -h` for current available memory and `ps -eo pid,rss,comm,args --sort=-rss | head` to identify processes. Unreal compilation can use several GiB per concurrent Clang job, and shader workers, the editor, and VS Code share this ceiling. Keep several GiB available for WSL, VS Code, and link steps; the build wrapper adapts parallelism to the live reading unless explicitly overridden. The project-specific editor build completed all 2,795 actions in about 15 minutes. A separate game-target build is being verified; current live memory readings and status are in `Docs/PHASE_0_STATUS.md`.

## UE source and Linux setup

- [Epic's Unreal source access page](https://www.unrealengine.com/ue-on-github?lang=en-US)
- [UE 5.9+ public source repository](https://github.com/UnrealEngine/UnrealEngine)
- [Epic's Linux development quickstart](https://dev.epicgames.com/documentation/en-us/unreal-engine/linux-development-quickstart-for-unreal-engine?application_version=5.9)

Epic's UE 5.9 access page links to the public `UnrealEngine/UnrealEngine` repository. No Epic/GitHub account-link step is required for that new 5.9+ repository. Epic also provides a precompiled Linux editor archive. Keep the source, dependencies, and build on the WSL Linux filesystem. A source checkout needs Epic's `Setup.sh`, the engine's Linux toolchain setup, and a full editor build before it is usable.

## Epic's Unreal MCP

- [Epic Unreal MCP setup](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-mcp-in-unreal-editor?application_version=5.9)
- [Model Context Protocol specification](https://modelcontextprotocol.io/specification/2025-11-25)
- [Codex MCP configuration](https://developers.openai.com/codex/mcp/)

For this project, use the Windows Editor configured by `OPENHANDS_UNREAL_EDITOR_PROJECT_PATH`. The editor listens at `http://127.0.0.1:8001/mcp`; OpenHands connects through the private Unix-socket relay at `http://unreal-mcp-bridge:8000/mcp`. Do not launch a Linux Editor or add a separate Linux MCP endpoint.

UE 5.9's MCP plugin is experimental and runs inside the editor. This project enables Epic's `ModelContextProtocol` plugin and `EditorToolset`. Keep the Windows Editor listener on `127.0.0.1:8001`; OpenHands connects through the private relay at `http://unreal-mcp-bridge:8000/mcp`. Do not launch a separate Linux MCP endpoint.

Use the configured Windows Editor through the LocalLLM OpenHands stack when automation is needed. If MCP is unavailable, directly starting the verified Windows Editor/game is allowed. Do not launch the Linux Editor or its command-line variant.

For other MCP clients, do not point at the stack ingress port 8000. The private OpenHands relay and Windows Editor listener are configured by the LocalLLM stack.

Verify the Windows Editor project identity, tool listing, and one safe read operation through the configured OpenHands bridge before Editor work. Serialize mutations and keep the listener bound to loopback.

Do not bind the editor server to `0.0.0.0`, forward it to the LAN, or expose it through a public tunnel. Editor automation can modify and delete project assets, so use disposable test maps for validation and review the operation results.
