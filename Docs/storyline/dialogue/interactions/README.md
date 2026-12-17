---
noteId: "c0145b80f9c111f1bf1cdb1a40483c15"
tags: []

---

# Interaction dialogue

This folder contains the spoken lines used outside the quest campaigns. Every `### [id] speaker | direction` block is one transcript line consumed by `Scripts/record_quest_voice.py`.

- `business-mentor.md` covers the five-stop business walkthrough and every business-specific mentor explanation. The IDs match the Sound Waves loaded by `CountyBusinessActors.cpp`.
- The canonical orientation tour and its contextual barks live in [`Docs/plan/tutorial/introductory_script.md`](../../../plan/tutorial/introductory_script.md); the recorder extracts its fixed Alex lines and contextual table. Player-selected/free-text replies are intentionally not synthesized.
- `radio-broadcasts.md` contains the six county radio segments loaded by `CountyRadioBroadcastSubsystem.cpp`.
- Quest-contact dialogue lives in `../dealership/`, `../side-stories/`, `../underworld/`, and the 27 full-game campaign folders in `../campaigns/`. The new folders include business types, support operators, civic services, and catalog roles that are still planned for runtime.

The source records only dialogue that has an authored spoken line. Menu labels, HUD notices, subtitles, and nonverbal player choices stay text-only. SFX have their own cue sheet at [`../sound-effects.md`](../sound-effects.md).
