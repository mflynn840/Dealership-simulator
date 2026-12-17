# Quest dialogue scripts

These Markdown files are the authored source for the current quest slice. Edit the quest text here; `Scripts/record_quest_voice.py` reads the transcript headings and generates one audio take for each line.

## Contents

- `dealership/`: 26 main-story chapters, including the Town Hall finale.
- `side-stories/`: 10 optional stories with three conversations each.
- `underworld/`: five chapters in the fictional underworld arc.
- `Docs/plan/tutorial/introductory_script.md`: the existing orientation tour, also read by the recorder.

Each file contains the quest ID, campaign, contact, gameplay objective, story context and dialogue. The first take in each current quest retains its existing voice ID. Additional lines use stable IDs derived from the quest. `Player` lines are included in quest takes; free-form tutorial player responses are not recorded.

## Record every authored line

Create an isolated Python 3.12 environment with `Scripts/setup_quest_voice_env.sh`, then run:

```bash
source .venv/quest-voice/bin/activate
python Scripts/record_quest_voice.py --dry-run
python Scripts/record_quest_voice.py
```

The recorder uses the local `Qwen/Qwen3-TTS-12Hz-1.7B-VoiceDesign` open-weight model, driven by fictional character voice descriptions in `Scripts/data/quest_voice_profiles.json`. Set `HF_HOME` if you want model weights stored outside the default Hugging Face cache. The generated 24 kHz WAV files are saved under `Assets/Source/QuestVoice/Generated/`, grouped by campaign and quest. Existing files are skipped, so a stopped run can be resumed; `--overwrite` regenerates takes.

Use `--limit 5` for a short local preview, `--only-quest first-key` to render one quest, and `--exclude-tutorial` when you want only quest and side-quest content. `--rebuild-voice-bank` refreshes the cached fictional voice references before rendering.

The output includes `recording_manifest.json` with the model, package version, line IDs, source files and prompt hashes. It contains no personal voice samples. Generated audio is draft material until a human reviews pronunciation, acting, clipping, consistency and subtitle timing.

## Unreal import

After recording, open the configured Windows Unreal Editor and run `Scripts/unreal/import_county_quest_voice.py`. Verify the Windows project copy contains the current WSL source and generated WAV files before importing. Generated takes override the older Flite placeholders when a matching take ID exists. The current quest runtime still plays only its original single-line beat; additional takes are prepared for later dialogue sequencing.

## Voice provenance

Qwen3-TTS code and model weights are published under Apache-2.0. The package is a local authoring tool, not a game/runtime dependency. Only synthetic fictional voice descriptions are used. See `Assets/Source/QuestVoice/README.md` for provenance, disclosure and human-review notes.
