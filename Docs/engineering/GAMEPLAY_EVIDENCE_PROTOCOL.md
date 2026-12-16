---
noteId: "b1ba85f0f8e011f1b861c33cdc2f50c7"
tags: []

---

# Gameplay Evidence and Human Review Protocol

**Purpose:** Define the non-negotiable proof required for every player-facing feature in Enterprise County. This protocol implements the execution contract in `Docs/plan/PRODUCTION_READINESS_MASTER_CHECKLIST.md` and applies to gameplay, UI, animation, map, audio, voice, multiplayer, and packaged-build checks.

## Evidence Rule

A feature is not proven by a compile, source diff, unit test, Automation result, screenshot, unviewed recording, or an agent assertion. Each player-facing package must produce an **actual-input gameplay evidence run** that:

1. starts from a clean, named fixture or deterministic world seed;
2. runs through the real Windows Editor or packaged Win64 gameplay path, never a mocked presentation substitute;
3. drives representative user input through production mappings or an approved automation input adapter;
4. asserts both authoritative state and the visible player result;
5. captures a timestamped video and extracts review frames at meaningful moments;
6. records source revision, Windows-copy revision, map/world seed, client count, machine profile, commands, logs, and test assertions;
7. is viewed by the designated human art reviewer and human audio reviewer when the package contains visible or audible output; and
8. is indexed in the dashboard and checked-in evidence metadata before the corresponding checkbox is marked complete.

## Required Run Manifest

Each evidence run records these fields. Store lightweight metadata in source control; store large video/audio artifacts in the owner-approved evidence archive and record a stable path, content hash, and retention owner.

```json
{
  "package_id": "F008",
  "checklist_ids": ["F008.35", "F008.36"],
  "source_revision": "git-sha",
  "windows_copy_revision": "git-sha",
  "engine": "UE 5.9",
  "target": "Editor PIE | Win64 Development | Win64 Shipping",
  "fixture": "VehicleSeatPose_Van_Standard",
  "world_seed": "county-test-001",
  "clients": 2,
  "input_script": "Automation.Vehicle.EnterDriveExit",
  "assertions": ["server possession", "seat lease", "camera preference restored"],
  "video_path": "evidence://vehicle/F008/run-001.mp4",
  "video_sha256": "required",
  "frames": ["evidence://vehicle/F008/run-001-00-05.png"],
  "art_reviewer": "required when visual",
  "art_verdict": "Pass | Fail | Conditional",
  "audio_reviewer": "required when audible",
  "audio_verdict": "Pass | Fail | Conditional",
  "known_limitations": [],
  "recorded_at_utc": "ISO-8601"
}
```

## Automated Playthrough Standard

The automation must control the game long enough to demonstrate setup, player approach, interaction, success, failure/cancel where relevant, recovery, and persistence/reconnect where relevant. It must create video from at least the player-facing camera; include first- and third-person footage when either view is supported. Capture cockpit/chase views for vehicle features and all relevant graphics/accessibility modes where they alter readability.

For map and world features, the playlist must travel the intended route, show expected detail density at walking and driving speed, enter required businesses, exercise day/night and weather samples, and demonstrate no collision, navigation, streaming, missing-asset, or loading error. For animation features, capture neutral, start, loop, blend, interruption, cancellation, recovery, first-person, third-person, multiplayer observer, and low/high latency views when applicable.

## Human Review Standard

Reviewers inspect the video and selected frames, not only a dashboard status. They issue one verdict for each applicable dimension:

| Dimension | Pass means |
|---|---|
| Art | Meets the approved realism bar; no obvious placeholder, clipping, floating, texture/LOD failure, lighting defect, empty scene, or incoherent composition. |
| Animation | Contact, timing, weight, body/vehicle/weapon fit, blends, interruptions, camera behavior, and repeatability look intentional. |
| Audio | Clear, balanced, context-appropriate, localized/captioned where required, free from obvious looping, popping, mismatched timing, or missing feedback. |
| Voice | Approved identity/license record, intelligible performance, appropriate emotion, correct subtitle, interruption behavior, and fallback. |
| UX | Inputs, prompts, feedback, errors, accessibility options, and recovery are understandable in the recording. |

`Conditional` is not completion. It must list exact fixes and link new evidence. A reviewer may reject a technically passing test if the player experience is visibly or audibly below the product direction.

## Storage and Naming

Use the owner-approved external evidence root for large captures. Suggested artifact pattern:

```text
<evidence-root>/<package-id>/<yyyy-mm-dd>/<fixture>/<revision>/
  manifest.json
  gameplay.mp4
  gameplay.log
  frame-00-00.png
  frame-00-10.png
  reviewer-verdict.md
```

Never commit large unreviewed captures, credentials, personal recordings, or third-party proprietary content to the repository. Commit or export only the metadata, hash, durable path, verdict, and retention policy needed to audit the result.

## Dashboard and CI Behavior

The dashboard may record task status, reviewers, evidence paths, notes, and exports. It cannot fabricate proof or mark a package complete while required tasks, video manifests, or human approvals are missing. CI should publish automated assertions and artifact references; a nightly or release playlist runs the relevant gameplay suites. If Windows Editor source synchronization, MCP availability, licensed hardware, or human review is unavailable, record `NOT RUN`/`Awaiting Human Review` with the exact blocking condition.
