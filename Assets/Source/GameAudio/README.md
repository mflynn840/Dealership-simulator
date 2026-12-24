---
noteId: "06284f40f9c311f1bf1cdb1a40483c15"
tags: []

---

# Enterprise County source game audio

This is the single checked-in source folder for generated dialogue and sound-effect WAVs.

- `Voice/Quest/` contains 569 Qwen3-TTS takes: all 245 lines across 41 existing quests and all 324 lines across the 27 additional full-game campaigns, including planned, unimplemented roles.
- `Voice/Tutorial/` contains the fixed orientation guide and all business mentor walkthrough takes.
- `Voice/Radio/` contains the six EC 98.7 broadcast segments.
- `Voice/Opening/` contains the parents' night-drive conversation, accident notification, eulogy, estate lawyer’s inheritance disclosure, Mayor Ward’s greeting, and Mara’s call.
- `SFX/` contains the current gameplay effects, the opening’s graveside breath, startled gasp and two crash cues, and 23 planned effects for future systems. `Scripts/generate_game_sfx.py` uses local Stable Audio 3 Medium.
- `Voice/recording_manifest.json` records model identity, source lines, voice coverage, prompt hashes and human-review status.
- `SFX/sfx_manifest.json` records prompts, fixed seeds, model/code revisions, hashes and human-review status.
- `python3 Scripts/generate_game_audio.py` regenerates voice and SFX sources sequentially; the separate generators remain available for focused reruns.

The speech is generated locally by `Qwen/Qwen3-TTS-12Hz-1.7B-VoiceDesign` using fictional speaker profiles. The model card identifies Apache-2.0 and the official code documents English VoiceDesign generation. No real-person voice or third-party sample is used. SFX are generated locally by `stabilityai/stable-audio-3-medium` from text and stable seeds. Combat prompts request stylized videogame effects, not real firearm recordings.

The original source set contained 672 Qwen3-TTS dialogue WAVs and 52 Stable Audio 3 Medium SFX WAVs. Seven opening voice WAVs and four opening SFX bring the current source total to 735 WAVs. Manifests hold the source text, prompts and hashes. The project owner has said the generated audio sounds good. Windows UE 5.9 imported the matching SoundWaves into `Content/County/Audio/` and `Content/County/Combat/Audio/`. The original import log is `Saved/AudioGeneration/unreal-audio-import.log`.

The opening adds seven 24 kHz PCM16 mono dialogue WAVs to that baseline. The parents’ night-drive lines run 1.76 and 2.00 seconds. The accident call runs 7.68 seconds, the eulogy runs 10.96 seconds, the lawyer’s disclosure runs 14.08 seconds, Mayor Ward’s greeting runs 9.36 seconds, and Mara’s call runs 8.16 seconds. The recording manifest identifies the exact text, fictional voice profiles, seeds, model revision and WAV hashes. Windows UE 5.9 audio authoring logs are under `Saved/AudioGeneration/`. Human performance review and in-game mix and subtitle timing review are pending. [Qwen VoiceDesign model card and license](https://huggingface.co/Qwen/Qwen3-TTS-12Hz-1.7B-VoiceDesign)

The four opening effects use the pinned local Stable Audio model and text prompts recorded in `SFX/sfx_manifest.json`. Windows UE 5.9 imported the 44.1 kHz stereo PCM16 takes under `/Game/County/Audio/SFX`. The breath runs 2.40 seconds, the startled gasp runs 0.95 seconds, the skid runs 1.40 seconds, and the impact runs 3.50 seconds. The main impact transient is 1.276 seconds into the source. Import results are in `Saved/AudioGeneration/opening-funeral-breath-import.log`, `Saved/AudioGeneration/opening-deer-gasp-import.log`, and `Saved/AudioGeneration/opening-crash-import.log`. The 245 original quest lines and 324 campaign lines now resolve through the game quest catalogs. Headless UE automation verifies their SoundWave references; a rendered in-game mix review remains open.

Stable Audio 3 Medium is under Stability AI's Community License and includes a T5Gemma component under Gemma Terms. To collect/share the source audio, copy this `GameAudio` directory and its manifests as a unit. To regenerate, follow [`Docs/storyline/dialogue/README.md`](../../../Docs/storyline/dialogue/README.md).
