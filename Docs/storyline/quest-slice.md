---
noteId: "a6f9a5f0f9bd11f1bc5f45aa0aad7bc9"
tags: []

---

# Dealership story and drive-in slice

The default first business is the Car Dealership at Lot 01 on Main Street. The first objective sends the player to the business clerk near Town Hall parking after the drive-in. The 25 dealership chapters lead into a separate mayor finale. Chapters use the existing business manager's ownership, staged operations, pricing, employment, marketing, deliveries, restock, upgrades, and operating profit. Ten side stories use three conversations each and start at separate discovery contacts.

The Quests phone app, minimap, and HUD present one player's objectives and conversation history. The world subsystem checks authority and proximity before advancing dialogue. The journal lasts for the solo sandbox session because the current business subsystem owns a local portfolio. LAN quest progress and save restoration are open gates.

The underworld opening is a five-beat story. Its prison ending uses the generated county jail's tagged custody destination. When the cell is unavailable, the final interaction stays open. Full-game scripts now cover 27 additional business, support, civic, and planned-role campaigns, including three chapters per campaign; they are authored and eligible for voice generation but remain separate from runtime implementation.

The live drive-in uses the existing auto-cruise route with a dedicated camera. Civic editor tooling adds the corridor's signal props, directional signs, Town Hall furniture and warmer lighting, and jail and mayor anchors. Short pedestrian walks run beside four route locations. The signals are scenery. Tree placement uses source bounds to correct clear sideways orientations and seat tree bases on the terrain.

## Windows acceptance

- Verify the configured Windows project contains the new C++, config, scripts, and WAV sources before build or editor operations.
- Build the project, run the relevant quest automation, and import the complete generated voice and SFX source set through `Scripts/unreal/import_county_quest_voice.py` after the Windows project copy is synchronized.
- Generate the civic pass on the isolated County map. Review tree orientation, the traffic props from the intro camera, foot access to the mayor and jail, and the contact markers before saving the map.
- Play from the drive-in through the title sale and then to the mayor. Exercise camera skip, each contact type, tracking, side-quest completion, and the jail arrival. Capture the result and review subtitles and voice playback. Authored mouth animation remains pending.

## Verification

- `python3 -m unittest discover -s Scripts -p 'test_*.py'` passed 67 tests. The tree tests cover four sideways directions and preservation of ambiguous or broad bounds.
- `python3 Scripts/audit_dependencies.py --metadata-only` passed for 19 plugins and five project modules. The quest work adds no plugin or runtime module. It reuses UMG, the county interaction contract, Unreal characters, the construction subsystem, the existing radio route, native camera and Sound Waves, and the Fab civic packs already in the project.
- `Scripts/test_cpp_core.sh` stopped compiling `Tests/Unit/CountySimCoreTests.cpp` because `CountySimCore/CommandContext.h` was missing in the checkout's concurrent core work.
- Windows build, Unreal automation, asset import, generated map save, audio playback, and PIE review were **NOT RUN**. The configured Unreal MCP relay hostname failed to resolve and no Windows Unreal Editor listener was available on port 8001.
