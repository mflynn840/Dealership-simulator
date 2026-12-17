---
noteId: "c0148292f9c111f1bf1cdb1a40483c15"
tags: []

---

# Game sound-effect cue sheet

The sound-effect generator creates original, procedural source audio for the current hard-coded Unreal Sound Wave references. It does not use the Qwen speech model. The cue names below are kept in sync with C++ asset paths and are output as WAV files under `Assets/Source/GameAudio/SFX/`.

| Cue family | Sources | Intended event |
|---|---|---|
| Character movement | asphalt steps 01–03, grass steps 01–02, wood step | walking and landing feedback |
| Vehicle | engine loop, tire-on-road loop | vehicle idle/motion bed |
| Doors and business | door open/close, register, phone click, machine ready, build hammer | doors, transactions, management menus, production, construction |
| County ambience | birds | outdoor county ambience |
| Combat | handgun, shotgun, rifle, precision and automatic fire; three reloads; empty weapon; metal, concrete, wood, paper and glass impacts | stylized game feedback, not field recordings or recordings of real weapons |

All cues are synthetic game audio. The generation script records deterministic seeds and output names. These WAVs are source material; human audio review and UE 5.9 import/playback checks remain required before release.
