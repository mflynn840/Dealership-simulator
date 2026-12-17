---
noteId: "6d355bd4f6ab11f1830d93fc53eec03a"
tags: []

---

# Development tools and local workflows

| Tool | Availability / purpose | Invocation or local reference | Limits |
|---|---|---|---|
| Unreal Engine 5.9 Editor | Windows Editor only; Linux Editor disabled at the user's request | Prefer the configured Windows Editor and private Unreal MCP relay; direct launch through the verified Windows Unreal installation is allowed when MCP is unavailable | WSL source and Windows Editor projects are separate copies; verify the tested copy contains source changes before build/gameplay verification. |
| Unreal Build Tool / bundled Clang/.NET | Linux build path disabled | Use a Windows Editor/toolchain workflow; do not run `Scripts/build_project.sh` | Windows build/automation results must be recorded with exact project path and logs. |
| Unreal Automation Framework | Linux automation wrapper disabled | Do not run `Scripts/test_unreal_automation.sh` | Automated Editor tests are NOT RUN unless executed against the configured Windows project and verified explicitly. |
| CMake / CTest | Pure C++ simulation core | `Scripts/setup_user_nlohmann_json.sh` then `Scripts/test_cpp_core.sh` when the declared user-local JSON header package is absent | No UObject, rendering, or engine runtime in `CountySimCore`. The helper is user-local, does not invoke `sudo`, and does not establish Unreal integration. |
| Epic Unreal MCP | Engine Experimental plugin in the Windows Editor | `http://unreal-mcp-bridge:8000/mcp` from OpenHands; Windows listener `127.0.0.1:8001` | Must remain loopback-only. Discover live toolsets and signatures; Experimental APIs can change. |
| EditorToolset | Engine Experimental editor plugin, enabled for local development | Asset/actor/object/scene tools are discovered from connected editor via `list_toolsets`/`describe_tools` | Discover capabilities from the live editor. Do not assume every API works. |
| Vehicle review capture | Repo Python standard library + MCP | `python3 Scripts/capture_vehicle_review.py --help` | Output is ignored under `Saved/VehicleReview`; explicit options distinguish configured targets from measured performance. |
| Drive-in intro replay | Unreal Editor Python Script Plugin and `CountyRadioBroadcastSubsystem` | In the Editor, choose **Tools → Execute Python Script** and open `Scripts/unreal/replay_county_drivein_intro.py` | Loads `/Game/County/Maps/Lvl_CountyDrivingSandbox`, backs up then clears only `CountyIntroProgress.sav`, and starts Play. The intro is code-driven, not a Sequencer asset; backups are written under the project's ignored `Saved/IntroReplayBackups`. |
| Gameplay video QA | LocalLLM `gameplay-video-mcp` MCP, configured to send sampled frames to Qwen 4 | See [`GAMEPLAY_VIDEO_QA_SOP.md`](GAMEPLAY_VIDEO_QA_SOP.md); MCP server is `gameplay-video-mcp` in the LocalLLM OpenHands profile | Requires the LocalLLM stack/model service and actual MP4. The model reviews sampled frames; findings must be checked against assertions, logs, and human visual review. |
| Quest/game-audio authoring | Isolated `.venv/quest-voice` with `qwen-tts==0.1.1` / Qwen3-TTS VoiceDesign and `.venv/game-sfx` with Stable Audio 3 Medium | [`Docs/storyline/dialogue/README.md`](../storyline/dialogue/README.md); `Scripts/setup_quest_voice_env.sh`, `Scripts/record_quest_voice.py`, `Scripts/setup_game_sfx_env.sh`, `Scripts/generate_game_sfx.py` | Local CUDA authoring only; Qwen weights download on first use. The gated Stable Audio 3 Medium snapshot is accessible after the owner accepted its terms; its exact pinned configuration was downloaded and its GPU environment verified. It has Community License / Gemma terms. No packaged-game dependency. Synthetic output remains draft until audio review; import/playback requires Windows Unreal Editor. |
| Vehicle review unit tests | Python standard library `unittest` | `python3 -m unittest discover -s Scripts -p 'test_*.py' -v` | Covers acceptance calculations, including rejecting top-speed samples without all-wheel ground contact; gameplay capture remains an editor integration check. |
| Production readiness dashboard browser harness | Playwright Test `1.66.0`, development-only, launching the installed system Chrome against a private local static server | `npm install --ignore-scripts` then `npm run test:dashboard`; set `PLAYWRIGHT_CHROME_PATH` when Chrome is elsewhere | Validates dashboard UI and local review-state behavior only; it does not launch Unreal, replace Windows gameplay evidence, or replace required human review. |
| Dependency audit | Repo Python standard library | `python3 Scripts/audit_dependencies.py` for checked-in metadata; `python3 Scripts/audit_dependencies.py --require-engine` on a host with the approved engine; `--metadata-only` in CI | No-engine WSL runs report descriptor verification as `NOT RUN` without hiding it. Strict mode fails when the engine tree is missing; metadata mode checks manifest, docs, assets, targets and Build.cs declarations. UBT remains authoritative for C++ linkage. |
| Python | System Python 3, standard library scripts | `python3 Scripts/...` | No pip dependencies currently needed. Do not install packages globally. Add a pinned venv/requirements only for a specific validated need. |
| Git / Git LFS | Git tracks source and required Unreal assets | `git status`, `git check-attr`, project `.gitattributes` | No credentials in repo. Binary asset edits require review; do not reset unrelated user state. |
| Epic Fab | Asset catalog/library through editor plugin/account | Fab plugin/toolset in live editor; record item license/source | No purchases without explicit authorization. Downloads/acceptance are not proof of redistribution permission. |
| Visual Studio / Unreal Insights / RenderDoc | Development/reference tools, target dependent | See official UE 5.9 docs and `Docs/references/CPP_AND_BUILD.md` | Not all are installed/enabled locally. Use only when the feature/test needs them. |

## Unreal MCP: verified capabilities and safety

The configured Windows Editor exposes Epic's `ModelContextProtocol` and `EditorToolset` through the private LocalLLM relay. `python3 Scripts/unreal_mcp_smoke_test.py` passed on 2026-12-16: it initialized the Editor MCP, discovered EditorToolset, read `/Game/County/Maps/Lvl_CountyDrivingSandbox`, and captured an editor image at `Saved/UnrealMCPSmoke/editor.png`. The smoke test did not start PIE or run gameplay. Re-run it to verify that Codex can use the local loopback endpoint before editor work. Linux launch/build/automation remains disabled. This smoke test does not clear the separate startup-map, asset, shader, or gameplay visual gates.

## Official sample project evaluations

The matching machine-readable records are in [`dependencies.json`](dependencies.json). These are reference evaluations; they do not authorize wholesale imports.

| Sample/reference | UE 5.9 local state | Useful evidence | Project decision |
|---|---|---|---|
| [Vehicle setup guide](https://dev.epicgames.com/documentation/unreal-engine/how-to-set-up-vehicles-in-unreal-engine?application_version=5.9) and installed Third Person/Vehicle Template content | Template content is present under `Content/VehicleTemplate` | Existing Chaos wheel, engine and input foundation | Keep as source/reference; maintain one Chaos vehicle solver and build County-owned models/maps. |
| [Lyra Starter Game](https://dev.epicgames.com/documentation/unreal-engine/lyra-sample-game-in-unreal-engine) | Source shell at `$UE_ROOT/Samples/Games/Lyra`; its README says the content folders are not included | Modular Gameplay Features, framework ownership, GAS, input, multiplayer and UI patterns | Reference only; no Lyra assets or architecture migration. Full sample content/version compatibility is not verified. |
| [Game Animation Sample](https://dev.epicgames.com/documentation/unreal-engine/game-animation-sample-project-in-unreal-engine?application_version=5.9) | Not installed locally | Traversal locomotion, Motion Matching and IK retargeting references | Deferred. The sample is not treated as a source of seated vehicle poses; no whole-project import. |
| [City Sample PCG](https://dev.epicgames.com/documentation/unreal-engine/city-sample-pcg-for-unreal-engine?application_version=5.9) | Not installed locally | PCG, World Partition and large map authoring | Deferred until county-scale environment work; retain project-owned roads and terrain. |
| [City Sample](https://dev.epicgames.com/documentation/unreal-engine/city-sample-project-unreal-engine-demonstration?application_version=5.9) | Not installed locally | Mass AI, traffic and large-world performance patterns | Deferred until measured NPC/traffic scale justifies them. |
| [Content Examples](https://dev.epicgames.com/documentation/unreal-engine/content-examples-sample-project-for-unreal-engine?application_version=5.9) | Not installed locally | Targeted animation, retargeting, Control Rig, material, Niagara, audio and physics demonstrations | Use specific examples only after checking the matching UE version and license. |

## External tool and package decisions

The complete records, versions and licenses are in `dependencies.json`. Development packages are not packaged-game dependencies.

| Tool family | Current status | Use policy |
|---|---|---|
| C++ / build | UE 5.9 source build, bundled UBT/Clang; .NET SDK 10.0.404; CMake/CTest 3.28.3 | Use UnrealBuildTool for game/editor/server targets and CMake/CTest for pure `CountySimCore`. Keep the Unreal build and Windows cook as separate gates. |
| Git / Git LFS | Git 2.43.0; Git LFS 3.4.1 | Track source and required `.uasset`/`.umap`; use LFS for large source archives. Never put credentials in the repo. |
| Blender and Blender Python | Not installed in WSL; deferred | Install only for a specific modeling/geometry task. Use UE Interchange FBX/glTF import where it handles the asset. |
| Material Maker, Krita, GIMP, Audacity | Not installed/verified; deferred | Optional, choose only the needed free/offline asset tool and record source/output provenance. |
| Substance 3D, Houdini Engine | Not installed/verified; deferred | Commercial tools; no purchase without explicit authorization and a documented need. |
| Visual Studio / Windows toolchain | Verified on Windows: Visual Studio 18 Community, MSVC 14.44, Windows SDK 10.0.26100, UE 5.9.0-61469031 | Windows Shipping target compiled successfully; each release still requires its own BuildCookRun result. |
| Unreal Insights, RenderDoc | Unreal Insights executable not found at the default UE path; RenderDoc not in WSL PATH | Use for a scheduled performance/GPU investigation after verifying platform support and tool availability. |
| Python packages (`pytest`, Pydantic, PyYAML, `jsonschema`, NumPy, SciPy, Pillow, `trimesh`, Open3D, NetworkX, pandas) | Not adopted as project dependencies | Project scripts use Python 3.12.3 standard library. Qwen TTS has its own isolated authoring environment and is tracked separately above. |
| Fab / Gumroad / Megascans and other asset libraries | The Epic Unreal MCP Fab toolset is installed and can search public listings. Its authenticated library lookup was exercised on 2026-12-13 and returned `Not signed in to Fab`, despite the separate Epic Launcher sign-in. `FabSignIn` reopened the Epic browser handoff; recheck `SearchFabMyLibrary` after the user completes it. Free and paid animation candidates are inventoried in `DEPENDENCIES.md`. | A general platform EULA is not an individual asset license. Verify exact creator, listing terms, acquisition, source hash, engine import and modifications. Do not purchase paid items without explicit authorization. |

The GitHub workflow runs Linux source gates on pushes and pull requests, then uses the `enterprise-county-ue59` self-hosted Windows runner on `main` pushes to build/cook Shipping and publish the full installer as the latest release. The public repository runner is restricted to trusted `main` pushes; PRs do not execute on it. The Windows runner is started by a scheduled task in the signed-in Windows user session. Unreal Editor PIE, gameplay recording, visual review, and Qwen video review remain separate local gates. The latest local Shipping build/cook and silent installer verification are recorded under ignored `Saved/WindowsShippingBuildSmoke/`; the current GitHub Actions retry must complete before the release workflow is considered operational.

## Test evidence policy

Record the command, editor/build identity, exit code, logs and artifacts. Label absent cook/package/playtest/performance suites `NOT RUN` with the blocker. A source build is not a game playtest; a viewport screenshot is not proof of all dynamic interactions; test values do not claim real hardware performance.
