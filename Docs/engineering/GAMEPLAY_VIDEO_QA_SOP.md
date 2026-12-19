---
noteId: "5d129f40f9be11f1bc5f45aa0aad7bc9"
tags: []

---

# Gameplay Video QA SOP

Use LocalLLM's `gameplay-video-mcp` for Qwen 4-assisted review of real gameplay recordings. The service is already registered in the LocalLLM OpenHands MCP configuration and uses its configured local vision backend. The current backend analyzes sampled video frames; it does not require a separate model download or a second analyzer. This model review supplements gameplay assertions and human review.

## Before recording

1. Start the Windows UE 5.9 Editor against the Windows project copy and connect through the private LocalLLM Unreal MCP relay. Verify project identity and source synchronization first. Never expose the MCP listener outside loopback/private relay.
2. Run the scenario in a disposable test world/save. Use actual player input and production gameplay code. Save the exact seed, input/replay, assertions, test log, engine/build, map, and current commit.
3. Record the rendered session to MP4 with timestamps. Split long sessions into named clips: intro, door interactions, each weapon category, vehicle driving/entry/exit, and combined smoke flow. Preserve failures as well as passes. Do not use editor viewport stills or synthetic footage as gameplay proof.

### Local capture fallback when Windows desktop recording is unavailable

Use `Scripts/mcp_gameplay_video.py` only while a real PIE session is running. It samples the live game viewport through Epic's loopback Unreal MCP, retains each captured PNG for direct review, and encodes those rendered frames into an MP4 with the locally installed FFmpeg. Run it alongside the real-input gameplay scenario so the video covers the same authoritative run:

```bash
python3 Scripts/mcp_gameplay_video.py \
  --port 8001 \
  --output Saved/GameplayVideoQA/<run-id> \
  --fps 5 --resolution 1280
```

The recorder waits for PIE, stops when PIE closes, and writes `gameplay.mp4`, `capture_manifest.json`, and every source frame under `frames/`. Use `gameplay_video_evidence.py prepare` with the resulting MP4, assertion report, log, and telemetry before Qwen review. The manifest records the sampled frame times and explicitly states that the MCP fallback contains **no audio**. This path supports visual review and Qwen triage; it cannot satisfy audio/voice acceptance or replace a continuous Windows desktop recording when UI/audio behavior is under review. Confirm rapid transitions against the retained PNGs and test telemetry because sampled frames may omit brief events.

## Analyze with LocalLLM/Qwen 4

1. Use `gameplay-video-mcp.analyze_gameplay` with the recording's shared video path (or registered `video_id`), project ID `EnterpriseCounty`, current commit, scenario ID as `workflow_id`, and the scenario test/telemetry report path.
2. Supply this review instruction, adding scenario-specific expected behavior:

   > Review this Unreal Engine gameplay recording as a QA reviewer. Inspect only what is visible or audible; do not infer a defect from an expected transition or a single ambiguous frame. Find reproducible gameplay, animation, vehicle/physics, collision, camera, interaction, weapon, HUD/UI, NPC, lighting, performance, and audio defects. For each finding give the exact start/end timestamp, category, severity, confidence, direct visual/audio evidence, expected behavior if supplied, observed behavior, and a concise inferred cause clearly labeled as inference. Check for stuck/floating/clipping characters, missed or duplicated inputs, inaccessible doors, weapon/ammo mismatches, camera cuts or occlusion, vehicle wheel/ground/steering issues, UI overlap/readability, and unexpected state changes. Return no finding where evidence is insufficient. Recommend targeted replay or telemetry checks; do not claim that a visual observation proves server-authoritative state.

3. Poll `get_analysis_status` until the job reaches a terminal state. Preserve the Qwen response, timestamped findings, warnings, model/backend identity, and job ID beside the recording.
4. For each plausible finding, call `inspect_video_segment` on the cited interval with dense sampling and a focused question. Use `get_video_frame` to inspect cited frames. Correlate with test assertions and Unreal telemetry/logs. Confirmed issues become tracked defects with reproduction steps; uncertain items remain triage notes.
5. A successful model response is not a passing gameplay gate. The gate passes only when the automated scenario passes, the recording/report exist, no unresolved high/critical finding remains, and required human visual/gameplay review is recorded. After a fix, rerun the same input/seed and compare before/after footage with `run_visual_regression`.

## CI and artifacts

GitHub-hosted Linux CI runs source-level tests. The configured Windows self-hosted runner builds and cooks Shipping packages from the Git checkout on pushes to `main`; it does not launch the game or record gameplay. Windows Editor automation, PIE, visual review, and video capture remain separate local Editor gates. Never upload editor logs, clips, or project assets to public artifacts. Keep evidence in the approved private workspace and attach stable references to the test report. A missing Editor, recording, analysis job, or report is `NOT RUN`/failed, never a silent skip.

## Current availability check

```bash
docker compose -f /home/michael/AI/LocalLLM/compose.yaml ps
docker compose -f /home/michael/AI/LocalLLM/compose.yaml exec -T gameplay-video-mcp python -c \
  'import inference; print(inference.MODEL, sorted(inference.CAPABILITIES), inference.BACKEND_URL)'
```

The video analyzer uses `GAMEPLAY_VLM_MODEL`, `GAMEPLAY_VLM_URL`, and `GAMEPLAY_VLM_CAPABILITIES` from LocalLLM configuration. Verify the running service's `gameplay_video_status` and model health before submitting clips. Do not print API keys into logs or test output.

## County evidence bundle

Record the real Windows gameplay session with its HUD and game audio. Copy the private recording and accompanying evidence into the WSL checkout's ignored `Saved` area. Use one run ID per recording. The building inventory in `Saved/CountyWorld/civic_foliage_import_result.json` gives the location IDs for legacy buildings. Use a separate clip per building.

```bash
python3 Scripts/gameplay_video_evidence.py prepare \
  --scenario building-interior --run-id townhall-001 --location county.town_hall \
  --commit "$WINDOWS_BUILD_COMMIT" --engine-build "$WINDOWS_ENGINE_BUILD" \
  --map Lvl_CountyDrivingSandbox --seed 42 --capture-source windows-editor \
  --video Saved/incoming/townhall.mp4 --report Saved/incoming/townhall-tests.json \
  --log Saved/incoming/Editor.log --telemetry Saved/incoming/townhall-telemetry.json
```

Pass the saved `analyze_gameplay.json` from that bundle to the existing LocalLLM `analyze_gameplay` tool. The path must be visible inside the configured private analyzer mount. Save the submission response, then save the terminal `get_analysis_status` response. Keep both with the recording.

```bash
python3 Scripts/gameplay_video_evidence.py retain-review --run-id townhall-001 \
  --submission Saved/incoming/townhall-submission.json \
  --result Saved/incoming/townhall-analysis.json
```

The bundle checks the MP4 container and hashes the evidence. The analyzer owns video decoding. Run the gameplay assertions separately and use the existing timestamp review procedure before recording any verdict. `prepare --help` lists scenarios for the drive-in, phone and tracking, side quests, dealership mastery, mayor finale, custody ending, dialogue audio, buildings, lake, pond, and minimap.
