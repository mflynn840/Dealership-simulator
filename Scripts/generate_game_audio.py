#!/usr/bin/env python3
"""Generate the complete source-audio set for Enterprise County.

The tool runs Qwen dialogue first and Stable Audio SFX second to avoid loading
both local models onto the GPU at the same time. Inputs are the Markdown
transcripts and the checked-in SFX cue catalog; outputs share GameAudio/.
"""
from __future__ import annotations
import argparse
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
VOICE_PYTHON = ROOT / '.venv/quest-voice/bin/python'
SFX_PYTHON = ROOT / '.venv/game-sfx/bin/python'


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    selection = parser.add_mutually_exclusive_group()
    selection.add_argument('--voice-only', action='store_true', help='generate dialogue WAVs only')
    selection.add_argument('--sfx-only', action='store_true', help='generate SFX WAVs only')
    parser.add_argument('--dry-run', action='store_true', help='validate/list sources without loading either model')
    parser.add_argument('--overwrite', action='store_true', help='regenerate existing audio sources')
    parser.add_argument('--voice-limit', type=int, help='limit dialogue to the first N source lines')
    parser.add_argument('--only-quest', help='limit dialogue to one quest filename stem')
    parser.add_argument('--current-sfx-only', action='store_true', help='omit planned future SFX cues')
    parser.add_argument('--only-sfx', action='append', default=[], metavar='CUE_ID', help='generate one SFX cue; repeat to select more')
    args = parser.parse_args()

    commands: list[list[str]] = []
    if not args.sfx_only:
        if not VOICE_PYTHON.is_file():
            parser.error('Qwen environment is missing; run Scripts/setup_quest_voice_env.sh first')
        command = [str(VOICE_PYTHON), str(ROOT / 'Scripts/record_quest_voice.py')]
        if args.dry_run: command.append('--dry-run')
        if args.overwrite: command.append('--overwrite')
        if args.voice_limit is not None: command += ['--limit', str(args.voice_limit)]
        if args.only_quest: command += ['--only-quest', args.only_quest]
        commands.append(command)
    if not args.voice_only:
        if not SFX_PYTHON.is_file():
            parser.error('Stable Audio environment is missing; run Scripts/setup_game_sfx_env.sh first')
        command = [str(SFX_PYTHON), str(ROOT / 'Scripts/generate_game_sfx.py')]
        if args.dry_run: command.append('--dry-run')
        if args.overwrite: command.append('--overwrite')
        if args.current_sfx_only: command.append('--current-only')
        for cue_id in args.only_sfx: command += ['--only', cue_id]
        commands.append(command)

    for command in commands:
        print('Running:', ' '.join(command), flush=True)
        result = subprocess.run(command, cwd=ROOT, check=False)
        if result.returncode:
            return result.returncode
    print(f'All selected source audio is under {ROOT / "Assets/Source/GameAudio"}')
    return 0

if __name__ == '__main__':
    raise SystemExit(main())
