---
noteId: "06284f40f9c311f1bf1cdb1a40483c15"
tags: []

---

# Enterprise County source game audio

This is the single checked-in source folder for generated dialogue and sound-effect WAVs.

- `Voice/Quest/` contains one Qwen3-TTS take per spoken line across the current quest transcripts and 27 additional full-game campaigns, including planned, unimplemented roles.
- `Voice/Tutorial/` contains the fixed orientation guide and all business mentor walkthrough takes.
- `Voice/Radio/` contains the six EC 98.7 broadcast segments.
- `SFX/` contains all 29 SFX currently referenced by gameplay and 23 planned effects for future systems. `Scripts/generate_game_sfx.py` produces all 52 with local Stable Audio 3 Medium.
- `Voice/recording_manifest.json` records model identity, source lines, voice coverage, prompt hashes and human-review status.
- `SFX/sfx_manifest.json` records prompts, fixed seeds, model/code revisions, hashes and human-review status.
- `python3 Scripts/generate_game_audio.py` regenerates voice and SFX sources sequentially; the separate generators remain available for focused reruns.

The speech is generated locally by `Qwen/Qwen3-TTS-12Hz-1.7B-VoiceDesign` using fictional speaker profiles. The model card identifies Apache-2.0 and the official code documents English VoiceDesign generation. No real-person voice or third-party sample is used. SFX are generated locally by `stabilityai/stable-audio-3-medium` from text and stable seeds. Combat prompts request stylized videogame effects, not real firearm recordings.

The complete source set contains 672 Qwen3-TTS dialogue WAVs and 52 Stable Audio 3 Medium SFX WAVs. Manifests hold the source text/prompts and hashes. The takes remain review drafts, not accepted final performances; review pronunciation, emotion, timbre consistency, loop seams, subtitle timing, accessibility, and mix levels. The 724 SoundWaves were imported with Windows UE 5.9 and copied into the matching `Content/County/Audio/` and `Content/County/Combat/Audio/` folders. Their import log is `Saved/AudioGeneration/unreal-audio-import.log`. In-game playback and human audio review remain pending.

Stable Audio 3 Medium is under Stability AI's Community License and includes a T5Gemma component under Gemma Terms. To collect/share the source audio, copy this `GameAudio` directory and its manifests as a unit. To regenerate, follow [`Docs/storyline/dialogue/README.md`](../../../Docs/storyline/dialogue/README.md).
