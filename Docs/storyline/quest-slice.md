---
noteId: "a6f9a5f0f9bd11f1bc5f45aa0aad7bc9"
tags: []

---

# Dealership story and drive-in slice

The default first business is the Car Dealership at Lot 01 on Main Street. For a new airport opening, the taxi stops at Town Hall and the player goes inside to greet Mayor Evelyn Ward. The player opens the phone with **P** or **Up** to answer Mara's incoming call. She sets the first field objective at Lot 01 and connects the player with Ellis for vehicle inspection and repair. Existing saves use their recorded chapter, including the original business-clerk introduction where applicable. The 25 dealership chapters lead into a separate mayor finale. Chapters use the existing business manager's ownership, staged operations, pricing, employment, marketing, deliveries, restock, upgrades, and operating profit. Ten side stories use three conversations each and start at separate discovery contacts.

The Missions phone app, minimap, and HUD present the player's objectives. The world subsystem checks authority and proximity before advancing dialogue. Solo checkpoints carry chapter progress, tracking, and the startup handoff stage. The conversation log is session-local. LAN quest progress remains an open gate.

The underworld opening is a five-beat story. Its prison ending uses the generated county jail's tagged custody destination. When the cell is unavailable, the final interaction stays open. Full-game scripts now cover 27 additional business, support, civic, and planned-role campaigns, including three chapters per campaign; they are authored and eligible for voice generation but remain separate from runtime implementation.

The taxi uses the existing auto-cruise route, a dedicated camera, and the EC 98.7 recordings. Control returns after the taxi parks and the broadcast concludes. Civic editor tooling adds the corridor's signal props, directional signs, Town Hall furniture and warmer lighting, and jail and mayor anchors. Short pedestrian walks run beside four route locations. The signals are scenery. Tree placement uses source bounds to correct clear sideways orientations and seat tree bases on the terrain.

## Windows acceptance

- Verify the configured Windows project contains the new C++, config, scripts, and WAV sources before build or editor operations.
- Build the project, run the relevant quest automation, and import the complete generated voice and SFX source set through `Scripts/unreal/import_county_quest_voice.py` after the Windows project copy is synchronized.
- Generate the civic pass on the isolated County map. Review tree orientation, the traffic props from the intro camera, foot access to the mayor and jail, and the contact markers before saving the map.
- Play through the new opening, taxi arrival, mayor greeting, and Mara call before continuing to the title sale. Reload a checkpoint with the call pending and another after answering. Run the original clerk opening with a legacy save. Capture the result and review subtitles and voice playback. Authored mouth animation remains pending.

## Opening handoff verification

- Windows UE 5.9 imported both startup dialogue SoundWaves from local Qwen3-TTS recordings. The content-only commandlet exited with code 0 and logged both imports in `Saved/AudioGeneration/opening-handoff-import.log`. The transcript dry run validated 675 lines.
- `County.Quests.SandboxProgression` covers the new taxi-to-mission transition, rejects a remote mayor interaction and repeated answer, and exercises the accepted stage restore. Windows game build, automated execution, in-game mix, and rendered opening verification are separate gates.

## Historical verification

- `python3 -m unittest discover -s Scripts -p 'test_*.py'` passed 67 tests. The tree tests cover four sideways directions and preservation of ambiguous or broad bounds.
- `python3 Scripts/audit_dependencies.py --metadata-only` passed for 19 plugins and five project modules. The quest work adds no plugin or runtime module. It reuses UMG, the county interaction contract, Unreal characters, the construction subsystem, the existing radio route, native camera and Sound Waves, and the Fab civic packs already in the project.
- `Scripts/test_cpp_core.sh` stopped compiling `Tests/Unit/CountySimCoreTests.cpp` because `CountySimCore/CommandContext.h` was missing in the checkout's concurrent core work.
- Windows build, Unreal automation, asset import, generated map save, audio playback, and PIE review were **NOT RUN**. The configured Unreal MCP relay hostname failed to resolve and no Windows Unreal Editor listener was available on port 8001.
