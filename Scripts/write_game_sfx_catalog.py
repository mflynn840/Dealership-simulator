#!/usr/bin/env python3
"""Render the human-readable SFX cue sheet from its generation catalog."""
from __future__ import annotations
import json
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'Scripts/data/game_sfx_cues.json'
OUTPUT = ROOT / 'Docs/storyline/dialogue/sound-effects.md'

def cell(value: object) -> str:
    return str(value).replace('|', '\\|').replace('\n', ' ')

def main() -> None:
    catalog = json.loads(SOURCE.read_text(encoding='utf-8'))
    cues = catalog['cues']
    seen: set[str] = set()
    for cue in cues:
        if cue['id'] in seen:
            raise ValueError(f"duplicate cue ID: {cue['id']}")
        seen.add(cue['id'])
    lines = [
        '# Full game sound-effect catalog', '',
        f'**Source of truth:** [`Scripts/data/game_sfx_cues.json`](../../../Scripts/data/game_sfx_cues.json). The generator consumes all {len(cues)} rows and writes WAV sources under `Assets/Source/GameAudio/SFX/`.', '',
        '**Model:** Stable Audio 3 Medium, local CUDA generation. The catalog fixes model revision, prompt, seed, duration, loop flag, output path, and peak target. `current` means referenced by existing code; `planned` means authored audio for future systems with no runtime claim.', '',
        '| Status | Cue ID | Category | Duration | Loop | Generation prompt | Source WAV |',
        '|---|---|---|---:|:---:|---|---|',
    ]
    for cue in cues:
        lines.append('| ' + ' | '.join(cell(value) for value in (
            cue['status'], cue['id'], cue['category'], f"{cue['duration_seconds']} s",
            'yes' if cue.get('loop') else 'no', cue['prompt'],
            f"`Assets/Source/GameAudio/SFX/{cue['file']}`",
        )) + ' |')
    lines += ['', '## Generation and provenance', '',
        '```bash',
        './Scripts/setup_game_sfx_env.sh',
        '.venv/game-sfx/bin/python Scripts/generate_game_sfx.py --dry-run',
        '.venv/game-sfx/bin/python Scripts/generate_game_sfx.py',
        '```', '',
        'The generator resumes by skipping existing takes. Re-render a single cue with `--only SFX_CashRegister --overwrite`. Every WAV receives a row in `Assets/Source/GameAudio/SFX/sfx_manifest.json` with model/code revisions, prompt hash, seed, file hash, sample rate, loop status, and pending human-review state.', '',
        'Stable Audio 3 Medium uses the Stability AI Community License and includes a T5Gemma component under Google Gemma Terms. Check the [current Stability AI license](https://stability.ai/license) for commercial registration and revenue terms. The owner accepted the gated Hugging Face model terms; local snapshot access was verified.', '',
        'Combat cues are authored as stylized videogame effects, not field recordings of real firearms. Listen to every cue for transient clarity, material character, loop seams, and in-game mix before approval.', '']
    OUTPUT.write_text('\n'.join(lines), encoding='utf-8')
    print(f'Wrote {len(cues)} cue entries to {OUTPUT.relative_to(ROOT)}')

if __name__ == '__main__':
    main()
