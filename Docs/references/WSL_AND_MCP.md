---
noteId: "23227fb5f5e711f1a30b47a8b5ed7f95"
tags: []

---

# WSL, Epic sign-in, and Unreal MCP

## WSL workstation

- [Microsoft WSL documentation](https://learn.microsoft.com/windows/wsl/)
- [Run Linux GUI apps in WSL](https://learn.microsoft.com/windows/wsl/tutorials/gui-apps)
- [GPU acceleration in WSL](https://learn.microsoft.com/windows/wsl/tutorials/gpu-compute)
- [Epic Linux Unreal downloads](https://www.unrealengine.com/linux)
- [Epic Games Launcher for Linux](https://launcher.epicgames.com/)
- [Install Unreal Engine](https://dev.epicgames.com/documentation/en-us/unreal-engine/install-unreal-engine?application_version=5.9)

Install the Linux editor and project on the WSL filesystem, not `/mnt/c`, to avoid cross-filesystem build and asset performance issues. The Epic launcher is user-local in this environment because `sudo` is not available without a password. Authenticate inside the launcher or its Epic-owned browser flow; never paste credentials into chat, shell history, or repository files.

WSL-specific GPU, GUI, disk, compiler, login persistence, and file permission behavior must be measured here. The host GPU being visible does not prove Unreal's Vulkan renderer or editor is healthy.

### Default WSL GPU and editor path

The project uses the native Linux Unreal Editor inside WSL2 with the WSLg display. On this host, Mesa Dozen (DZN) 26.3.2 translates Vulkan SM5 through WSL's D3D12 GPU-PV libraries to the NVIDIA RTX 5080. The project pins `SF_VULKAN_SM5`; this is the default renderer, not an optional fallback. Linux project config reserves 85% of logical CPU cores during local shader compilation so the editor and WSL remain responsive under the current memory ceiling.

Set up or rebuild the user-local DZN driver with `Scripts/setup_wsl_gpu.sh`. It pins the Mesa source commit, applies the small WSL compatibility patch in `Scripts/patches/`, builds without root, and installs to `~/.local/opt/mesa-wsl-dzn/26.3.2`. Then run `Scripts/build_project.sh editor` and `Scripts/run_editor.sh`. The launcher always selects that ICD, adds `/usr/lib/wsl/lib` for D3D12/DXCore, and disables DZN's global bindless descriptor path, which removes the observed WSL device-loss during UE startup.

Run `Scripts/build_project.sh` to build the Linux game target; `game` is the default, with `editor` and `server` available as explicit targets. Use `Scripts/build_project.sh editor` for the interactive editor and PIE workflow. The wrapper first builds `ShaderCompileWorker`, which a source-built Unreal Editor needs for shader compilation. By default, it derives its action count from current `MemAvailable`, reserves 3 GiB for WSL/editor use, budgets 1.5 GiB per action, and caps parallel work at eight actions. Set `UE_BUILD_JOBS` to override that choice, or `UE_ROOT` and `UE_WSL_DZN_ROOT` to select different local installs. The game target compiles code; cooking and packaging are separate steps.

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

UE 5.9's MCP plugin is experimental and runs inside the editor. This project enables Epic's `ModelContextProtocol` plugin and `EditorToolset`; `Config/DefaultEngine.ini` pins HTTP server listeners to `127.0.0.1`. `Config/DefaultGame.ini` hides the toolsets with unrestricted filesystem access and arbitrary unsandboxed Python. Keep the MCP server loopback-only and expose only toolsets needed for the current development task. The default MCP endpoint is `http://127.0.0.1:8000/mcp`, and the server does not auto-start by default. Start it from the editor console with `ModelContextProtocol.StartServer`, or launch with `-ModelContextProtocolStartServer`.

After the engine build completes, launch the project with `Scripts/run_editor.sh`. It uses `~/.local/opt/UnrealEngine-5.9` by default, accepts an alternate engine root through `UE_ROOT`, and starts the MCP listener for that editor session.

The engine command `ModelContextProtocol.GenerateClientConfig Codex` creates a Codex entry under `~/.codex/config.toml` only when that file does not already exist. If it exists, preserve it and add this entry under the existing TOML:

```toml
[mcp_servers."unreal-mcp"]
url = "http://127.0.0.1:8000/mcp"
```

Start the editor server before the agent client, then verify project identity, tool listing, one read operation, one reversible actor operation, save, and cleanup. Test PIE/log retrieval separately. A generated config is not a connection test. Restart Codex after adding the server so it loads the entry.

Do not bind the editor server to `0.0.0.0`, forward it to the LAN, or expose it through a public tunnel. Editor automation can modify and delete project assets, so use disposable test maps for validation and review the operation results.
