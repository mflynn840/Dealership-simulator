---
noteId: "b1ba85f1f8e011f1b861c33cdc2f50c7"
tags: []

---

# Enterprise County — Animation and Interaction Quality Bible

**Goal:** Every player-visible action looks intentional, grounded, readable, interruptible, and compatible with first-person, third-person, vehicles, multiplayer observation, and the county's realistic visual bar.

## Required Action Coverage

The action-to-animation register must cover, at minimum: idle/locomotion; sprint/crouch/vault/carry; camera transitions; interaction reach/hold/cancel/fail; pickup/drop; doors/storage/terminals; construction placement/removal/tools; machine loading/operation/collection/repair; retail stock/checkout; restaurant service; farm work; police/public-service interactions; health/downed/recovery; firearms equip/aim/fire/reload/holster; vehicle approach/enter/seatbelt-equivalent abstraction/drive/steer/pedals/look/exit; cargo load/unload; fuel/repair; NPC conversations; and all role-specific work, interruption, failure, and recovery states.

## Source Hierarchy

1. Reuse a **free Fab** animation only after exact listing/license verification, compatible skeleton/retargeter review, source archival, quality review, and packaged-runtime test.
2. Reuse an already-approved project animation only when it meets the action, camera, body-shape, interaction, and visual requirements without misleading repetition.
3. Create original animation in Blender or from approved original performance work whenever a free asset is unavailable or fails quality. Retain editable source files and the import/retarget recipe.
4. Never rely on a paid animation, unverified download, placeholder pose, invisible interaction, or weak generic loop as the final player-facing solution.

## Quality Bar

- Contact points must match: feet to ground/pedals, hands to wheel/tools/weapons/items, body to seats, carried objects to grips, and props to sockets.
- Starts, loops, blends, interruptions, collisions, network corrections, damage, camera switches, and cancels must look deliberate rather than snap, float, clip, slide, or lock the player.
- First-person camera/arms and third-person body must each be designed for their presentation; hiding obstructive owner mesh is not an acceptance substitute for missing first-person presentation assets.
- Character body variants, clothing, hairstyles, equipment, weapon categories, and vehicles require compatibility evidence, not an assumption that one skeleton works everywhere.
- Every action carries appropriate non-authoritative feedback: sound, VFX/haptics where applicable, UI progress/error feedback, and camera constraints that avoid nausea or occlusion.

## Review Procedure

Each action record conforms to `Docs/engineering/quality_registers/action_to_animation.schema.json`. Capture neutral, start, loop, transition, interruption, cancel, fail, recovery, first-person, third-person, observer, controller, and latency/reconnect states when relevant. A designated human art reviewer and audio reviewer inspect footage and frames using `GAMEPLAY_EVIDENCE_PROTOCOL.md`; any `Fail` or `Conditional` verdict keeps the action and dependent mechanic open.

## Ownership

Gameplay code owns state and commands; AnimInstances/animation assets own pose presentation; Actor Components own reusable interaction state; Blueprints configure approved data/presentation only. Animation notifies cannot create money, inventory, damage, construction, mission completion, or other authoritative state.
