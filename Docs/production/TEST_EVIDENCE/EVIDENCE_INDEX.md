---
noteId: "22bc6cd0f90611f1b861c33cdc2f50c7"
tags: []

---

# Enterprise County — Evidence Index (A014)

Date: 2026-12-18 | Package: A014 of `Docs/plan/PRODUCTION_READINESS_MASTER_CHECKLIST.md`
Method: the A014 readiness review remains a static reconciliation. This index also
records the later audio source/import verification in Section 8. No game-project build,
PIE session, or packaged run was performed; unavailable work is recorded as `NOT RUN`
with its concrete blocker per `AGENTS.md` and
`Docs/engineering/GAMEPLAY_EVIDENCE_PROTOCOL.md`.

Companion artifact: `Docs/production/HANDOFFS/A014_report.md` (per-microtask ledger).

---

## 1. Verification classes used

| Class | Meaning |
|---|---|
| VERIFIED-STATIC | Closed from available static evidence (source, config, docs, git history, test inventory). No editor needed. |
| VERIFIED-DYNAMIC-HISTORICAL | Previously passed in a recorded run (e.g. PHASE_0 on 2026-12-14) but stale relative to current uncommitted source; treated as historical, not a current completion claim. |
| AWAITING-WINDOWS | Requires the configured Windows Editor / build / PIE / packaged path (loopback MCP relay). Cannot be closed by static analysis. |
| AWAITING-OWNER | Requires an owner decision or human action (token rotation, sign-off, history rewrite) outside any agent's reach. |

## 2. Existing test results inventory

| Test surface | Count | Location | Last recorded result | Status |
|---|---|---|---|---|
| Core C++ unit tests | 11 test functions | `Tests/Unit/CountySimCoreTests.cpp` | 11/11 PASS (PHASE_0, 2026-12-14) | VERIFIED-DYNAMIC-HISTORICAL; revalidation AWAITING-WINDOWS |
| UE Editor Automation tests | 16 tests across 8 files | `Source/TP_ThirdPerson/{Character,Combat}/*Tests.cpp`, `Source/TP_VehicleAdv/Tests/*Tests.cpp` | Compiled successfully (PHASE_0); pass not re-recorded | AWAITING-WINDOWS to re-run and record |
| Python test functions | 65 across 8 files | `Scripts/test_*.py` | 62/62 PASS (PHASE_0, 2026-12-14) | VERIFIED-DYNAMIC-HISTORICAL; count now 65, revalidation AWAITING-WINDOWS |
| Standalone JsonWorldStore CMake test | 1 (round-trip) | `Source/CountySimCore` CMake / user-local nlohmann path | PASS recorded in A002/A012 (host-only) | VERIFIED-STATIC host-only; NOT production verification (A007 owns) |

Automation test files inventoried for the index (16 `IMPLEMENT_*_AUTOMATION_TEST` total):
`CountyCharacterAppearanceTests.cpp` (1), `CountyFallDamagePolicyTests.cpp` (2),
`CountyFirearmDefinitionTests.cpp` (1), `CountyFirearmPresentationTests.cpp` (1),
`CountyHealthComponentTests.cpp` (1), `CountyBankSubsystemTests.cpp` (2),
`TutorialGuideTests.cpp` (2), `VehicleFeatureRegressionTests.cpp` (6).

## 3. Visual captures inventory

| Capture set | Count | Location | Governing standard | Status |
|---|---|---|---|---|
| `evidence_shot_3..6.png` | 4 | repo root (tracked, commit `7eb6be08`) | GAMEPLAY_EVIDENCE_PROTOCOL frame standard | PHASE_0 historical captures; not cold-launch evidence; A001 must supersede |
| `Saved/CharacterReview/` | 105 | local (git-ignored, `.gitignore:5 Saved/`) | frame-review standard | Local review only; not indexed as completion proof |
| `Saved/CombatReview/` | 266 | local (git-ignored) | frame-review standard | Local review only |
| `Saved/VehicleReview/` | 2498 | local (git-ignored) | frame-review standard | Local review only |
| `Saved/CombatFrameworkBaseline/` | 12 | local (git-ignored) | baseline capture | Local reference |
| `Assets/Source/GameAudio/` | 724 WAVs | project source folder with manifests | 672 Qwen3-TTS voices + 52 Stable Audio 3 Medium SFX | Hash/format checks pass; 724 UE SoundWaves imported; human listening review pending |
| `Saved/McpEvidence/` | 5 | local (git-ignored) | MCP-observed state | Local reference for A001 diagnostics |

Note: `Saved/` captures are git-ignored local artifacts. Per the protocol, only metadata,
hashes, durable paths, and reviewer verdicts are committed; the images themselves stay in
the owner-approved evidence archive. None of these currently carry a `reviewer-verdict.md`,
so none can close a gameplay-facing gate on their own.

## 4. Handoff / diagnostic artifacts inventory

| Artifact | Path | Package | Key claim recorded |
|---|---|---|---|
| A002 completion report | `Docs/production/HANDOFFS/A002_report.md` | A002 | README verified feature matrix; 33/40 complete, Windows gates open |
| A003 quarantine plan | `Docs/production/HANDOFFS/A003_quarantine_plan.md` | A003 | Template survey + relocate-not-delete recommendation; implementation pending |
| A012 completion report | `Docs/production/HANDOFFS/A012_report.md` | A012 | AFS token placeholder + USB-only; OA1–OA5 owner actions open |
| A001 baseline observation | `Docs/production/TEST_EVIDENCE/A001/baseline_observation.md` | A001 | "No scene loaded" NOT reproducible in live MCP session |
| A001 diagnostic findings | `Docs/production/TEST_EVIDENCE/A001/diagnostic_findings.md` | A001 | Windows copy `C:\UE_Projects\EnterpriseCounty\`; cold-launch passes pending |
| Wave 1 status report | `Docs/production/REPORTS/wave1_status.md` | A001–A015 | Checklist completion metrics and dispatch status |
| Blocker register | `Docs/production/BLOCKERS.md` | all | BLK-001/002/003 open |
| Production state dashboard | `Docs/production/PRODUCTION_STATE.md` | all | 10,000 requirements; environment baseline |
| Integration log | `Docs/production/INTEGRATION_LOG.md` | all | Merge ordering and conflict watch |

## 5. Gate reconciliation — documented open gates

Each open gate is mapped to its blocker and required verification method, and classified
as closeable with available evidence vs genuinely requiring Windows Editor/build/PIE/
packaged runs vs requiring an owner action.

### 5.1 A001 — Windows Editor county-map loading (First Hard Gate)

| Gate | Blocker | Required verification method | Class |
|---|---|---|---|
| A001.02 Windows-copy sync | Windows copy revision vs WSL unverified (BLK-002) | File-level compare of Windows copy against WSL revision `23bbe253`; record both revisions | AWAITING-WINDOWS |
| A001.07 Cold-launch map-load logs | Editor restart coordination with owner | Cold launch from canonical path; capture full map-load logs without mutation | AWAITING-WINDOWS |
| A001.21–A001.25 Three cold-launch passes + video | Owner availability for editor restart | Three cold launches; startup video + frame review per First Hard Gate pass condition | AWAITING-WINDOWS |
| A001.13 PHASE_0 restore/replacement review | Historical doc supersession decision | Confirm restored `Docs/PHASE_0_STATUS.md` is truthful or record successor | VERIFIED-STATIC (restored banner present) / closeable |
| A001.35–A001.38 Build/PIE/profile/packaged map checks | Windows build hardware + MCP | Targeted build/Automation, PIE gameplay capture, profiling, packaged Win64 launch | AWAITING-WINDOWS |

Current evidence: live MCP session shows the configured map loads populated (A001
baseline/diagnostic). The user-reported failure is NOT reproducible in that session, but
the mandated three cold-launch passes are outstanding, so A001 cannot close.

### 5.2 A002 — README reconciliation

| Gate | Blocker | Required verification method | Class |
|---|---|---|---|
| A002.34 Editor source sync | Windows path owned by another agent | Verify Windows copy contains WSL source before build/PIE | AWAITING-WINDOWS |
| A002.35 Targeted build + Automation | Windows build hardware | Record exact build/Automation commands and logs | AWAITING-WINDOWS |
| A002.36 PIE gameplay/visual/audio review | Windows Editor + human reviewers | PIE run + video/frame review per evidence protocol | AWAITING-WINDOWS |
| A002.37 Profiling | Target hardware | CPU/GPU/memory/IO/network profiling against PERFORMANCE_BASELINE | AWAITING-WINDOWS |
| A002.38 Packaged Win64 / dedicated server | Packaged build on target hardware | Package and test client + dedicated server | AWAITING-WINDOWS |
| A002.17/A002.20 Asset-license & accessibility audit | Deferred to their packages | Fab/Blender license audit + accessibility audit | VERIFIED-STATIC partial / deferred |
| A002.40 Cross-discipline sign-off | Owner/human review | Owner approval of README matrix + report | AWAITING-OWNER |

A002's documentation deliverables (feature matrix, evidence links) are complete and
commit `5b2716f0` is on `main`. The five Windows gates and sign-off remain open.

### 5.3 A003 — Template/stub quarantine

| Gate | Blocker | Required verification method | Class |
|---|---|---|---|
| A003.11–A003.33 Implementation of quarantine | Plan recorded, implementation pending; Windows verification wave | Relocate/exclude Variant_* code; confirm no shipping Blueprint refs (asset-registry query) | Mixed: design VERIFIED-STATIC, execution AWAITING-WINDOWS |
| A003.34–A003.38 Build/PIE/profile/packaged after quarantine | Windows build hardware + MCP | Build compiles quarantine; PIE/profile/packaged runs | AWAITING-WINDOWS |
| A003.40 Sign-off | Owner review | Owner approval | AWAITING-OWNER |

A003.01–A003.10 are satisfied by the survey in `A003_quarantine_plan.md`. Blueprint
references to template classes cannot be fully verified without an editor asset-registry
query (recorded gap).

### 5.4 A012 — Security config / exposed tokens

| Gate | Blocker | Required verification method | Class |
|---|---|---|---|
| OA1 Rotate/revoke exposed AFS token | Owner action on external service; token public in `origin/main` history since `5904c4cf` | Rotate on Android File Server; store new token only in local/per-user config | AWAITING-OWNER (BLOCKING) |
| OA2 Confirm no machine trusts old token | Follows OA1 | Reconnect devices; old-token sessions must fail | AWAITING-OWNER |
| OA3 Git-history remediation decision | Owner decision; force-push risk | Decide: accept-and-rely-on-rotation vs `git filter-repo` + force-push | AWAITING-OWNER |
| OA4 Runtime shipping-listener proof | Packaged Win64 build not authorized here | Package Win64 Shipping; netstat/Process Monitor; AFS absent from staged binaries | AWAITING-WINDOWS |
| A012.34 Editor source sync | Windows path | Verify Windows copy before build/PIE | AWAITING-WINDOWS |
| A012.35–A012.38 Build/PIE/profile/packaged | Windows build hardware | Build/Automation, PIE, profiling, packaged listener check | AWAITING-WINDOWS |
| A012.40 Sign-off | Blocked on OA1 + OA4 | Owner approval once rotation + listener proof exist | AWAITING-OWNER |

A012 config remediation (token placeholder, USB-only AFS) is committed on `main`
(commit `c7ebfc78`). The residual runtime-listener gap (F3) closes only via OA4.

### 5.5 Cross-cutting dynamic gates (A001–A012 share)

The recurring `.34–.38` Windows gates cannot be closed by static analysis for any package.
They require, in order: (1) Windows Editor source-sync confirmation, (2) targeted build +
Automation with recorded commands/logs, (3) PIE gameplay with video/frame human review,
(4) profiling against `Docs/plan/PERFORMANCE_BASELINE.md`, (5) packaged Win64 client +
dedicated-server runs on target hardware. Until the First Hard Gate (A001) cold-launch
passes are recorded, these remain gated behind map-load truthfulness.

## 6. Gates closeable with available evidence vs requiring Windows/owner action

Closeable now (static evidence sufficient):
- A001.13 (PHASE_0 restored banner present and truthful).
- A002 documentation deliverables (feature matrix committed `5b2716f0`).
- A003.01–A003.10 (survey complete in quarantine plan).
- A012 config remediation (committed `c7ebfc78`); F1/F2/F4 verified statically.

Genuinely require Windows Editor / build / PIE / packaged runs:
- All `.34–.38` gates across A001, A002, A003, A012.
- A001.07 and A001.21–A001.25 cold-launch passes.
- Re-running the 16 automation tests and 65 Python tests to refresh historical passes.
- OA4 runtime shipping-listener proof.

Require an owner / human action:
- OA1/OA2 token rotation and old-token revocation check.
- OA3 history-rewrite decision.
- All `.40` cross-discipline sign-offs (A001–A015).
- Human art/audio/UX reviewer verdicts for any gameplay-facing capture.

## 7. How to use this index

Before marking any checklist checkbox complete, confirm its gate appears above with a
class that matches the evidence actually held. `AWAITING-WINDOWS` and `AWAITING-OWNER`
gates must stay open with their blocker recorded until the stated verification method has
been performed and its artifact indexed here. New evidence runs should be added to
Section 2/3 with source revision, Windows-copy revision, fixture/seed, clients, commands,
logs, video path, frame verdict, and reviewer identity per the Required Run Manifest in
`Docs/engineering/GAMEPLAY_EVIDENCE_PROTOCOL.md`.

## 8. Audio generation and import evidence (2026-12-18)

- `Assets/Source/GameAudio/Voice/recording_manifest.json`: 672 unique dialogue WAVs, Qwen3-TTS, 24 kHz mono PCM16; manifest hashes and file formats verified.
- `Assets/Source/GameAudio/SFX/sfx_manifest.json`: 52 WAVs, Stable Audio 3 Medium, 44.1 kHz stereo PCM16; manifest hashes and file formats verified.
- `Saved/AudioGeneration/quest-voice.log`: completed recording run (`208 rendered, 464 existing WAVs skipped`).
- `Saved/AudioGeneration/unreal-audio-import.log`: Windows UE 5.9 Python commandlet successfully imported 724 SoundWaves in an engine-only scratch project; assets were copied into the WSL project's matching Content folders. Direct import into the configured Windows game checkout was blocked because its `CountySimCore` module binary is missing.
- Audio integrity check: 724/724 manifest hashes match; no silent, undersized, or full-scale-clipped files. All 61 legacy quest IDs and 14 legacy combat filenames have replacements. Human listening, game-project build, PIE, and runtime playback are **NOT RUN**.
