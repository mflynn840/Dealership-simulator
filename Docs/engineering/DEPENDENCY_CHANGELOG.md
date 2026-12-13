---
noteId: "6d355bd2f6ab11f1830d93fc53eec03a"
tags: []

---

# Dependency changelog

## 2026-12-13 — Seat-axis audit and corrected vehicle-facing profiles

- Added opt-in shoulder and elbow positions to `UVehicleSeatComponent` pose telemetry so seat reviews measure the upper-body pose instead of inferring it from hand/pedal targets alone.
- Compared the active retargeted Quaternius `Driving_Loop` with a temporary UE mannequin idle base in the local offscreen editor. In both vehicles, the shoulder-root span measured approximately 31.7 cm along vehicle-local X and 3.0 cm across Y. This flags an animation/retarget/seat-frame alignment problem for further investigation; it does not establish the correct fix by itself.
- The earlier zero-yaw trial appeared to fail because the automation compared Quinn mesh-component +X with vehicle forward. The visible mannequin faces along mesh-local +Y after its baked -90° mesh offset; the false check had forced the driver sideways.
- Corrected both profiles to zero relative yaw. Facing regressions now check the actor's forward axis and Quinn's mesh-local +Y axis. Moving the van's left-foot target 5 cm forward within its footwell kept the measured knee below the configured 140° limit. Added opt-in shoulder/elbow pose telemetry for future fit reviews.
- `Scripts/build_project.sh editor` passed after the corrected profiles (three compile actions plus link). `Scripts/test_unreal_automation.sh` passed 6/6. Fresh headless lit, cutaway, interior, cockpit and D-steering captures are in `Saved/VehicleReview/seat-yaw-corrected-2026-12-13/{buggy-d,van-d}/`; the torsos now face forward and van readability improved. Natural leg/pedal fit and correct, smooth full-range steering remain visually **NOT PASSED**.
- Expanded the capture script's pose-log limit and added structured vehicle-local hand samples to each JSON report. Fresh A/D runs map A=-1 and D=+1; the recorded hand heights move in opposite directions for those keys on both models. `python3 -m unittest discover -s Scripts -p 'test_*.py' -v` passes 5/5. The new capture evidence does not close the natural animation/posture gate.
- No plugin, runtime module, package, or paid asset was added. The free Anderson Rohr `16_Driving` candidate remains unacquired; the seller requires a $0 cart checkout, which has not been completed here. If obtained, quarantine and inspect the clip, skeleton, and license before importing or adopting it.

## 2026-12-13 — Stationary steering regressions and occupant-pose review

- Added missing mirrored left-turn assertions for the cargo van: wheel rotation sign, both hand-height responses, rim contact, and maximum frame-to-frame hand movement. Existing buggy tests and van right-turn coverage remain in place.
- Rebuilt UE 5.9 Editor successfully (two actions: compile the vehicle regression test and link). `Scripts/test_unreal_automation.sh` passed 6/6; `Scripts/test_cpp_core.sh` passed 1/1; Python capture tests passed 3/3; `python3 Scripts/audit_dependencies.py --json` passed for 13 plugins and 4 modules; `git diff --check` passed.
- Captured A and D while each vehicle was stationary through the loopback Unreal MCP. Wheel transforms and hand-pose telemetry are under ignored `Saved/VehicleReview/steering-held-review-2026-12-13/`. These confirm directionally distinct wheel/hand responses in the measured rig; they do not establish natural animation. The lit and unlit occupant views still show a malformed buggy pose and poorly readable van occupant.
- Imported Quaternius `Sitting_Idle_Loop` only into `/Game/County/Tests/VehicleSeatPoseTrial`, rendered it against the live buggy, and rejected it because the limbs/posture remained wrong. Deleted the exact trial asset folder after review; captures remain ignored in `Saved/VehicleReview/quaternius-sitting-idle-trial/buggy-0p5/`.
- Public Fab searches for free vehicle-driving animations found no suitable candidate. The authenticated library lookup still returns `Not signed in to Fab`; no paid content was acquired. The specialist driving-animation options remain documented for evaluation, subject to the existing purchase-authorization rule.

## 2026-12-13 — Active 95 mph profile verified; occupant pose remains open

- Set the active automatic-transmission target and regression assertions to 95 mph, following the user's revised target. Keep the earlier 150 mph profile and its measured results as historical evidence only.
- Fresh 60-second W / 35-second S scenarios on the extended 24 km proving ground measured 95.0 mph grounded for the buggy and 95.1 mph grounded for the van. Both runs observed automatic upshifts through gears 1–6, reverse selection and motion, and 4/4 wheel contact through braking. Peak summed applied brake torque was 12,847 Nm for the buggy and 12,548 Nm for the van. Reports and rendered evidence are under ignored local artifacts in `Saved/VehicleReview/pass-2026-12-13-active-95mph/{buggy,van}/`.
- Lit occupant and interior captures from those same runs still fail the visible natural-pose gate. The buggy's legs/arms do not read as a relaxed seated driving pose; the van driver's upper body and steering posture look cramped/crossed. Numeric limb reach and correct seat anchor do not override the visual failure. Do not accept these profiles or adjust whole-body scale to hide it.
- Rebuilt with `Scripts/build_project.sh editor` (up to date, zero compile actions), then ran all six project Unreal automation checks through the live Editor MCP; each reported `Success` in `/tmp/enterprise-county-editor-8005.log`. `Scripts/test_cpp_core.sh` passed (CTest 1/1), Python script tests passed (3/3), and `python3 Scripts/audit_dependencies.py --json` passed (13 plugins, 4 project modules). JSON parsing, script compilation, and `git diff --check` passed. These checks do not make the failed rendered pose acceptable.
- Searched the user's Fab library through the installed Unreal MCP; it reports `Not signed in to Fab`, so private library lookup and owned-asset details remain unavailable. The Epic sign-in handoff has been reopened; the account must finish authentication in that browser before this MCP can verify it. Public Fab searches found no new free, car-specific animation. They did identify [In Car Animations](https://www.fab.com/listings/cdf95d19-0abc-4183-b913-2a822ca69442) by SoerGame (33 in-car clips; listing metadata includes UE 5.9) and [Drive Car](https://www.fab.com/listings/04cf0db9-0e23-4e5e-b8f6-163b30cb50e3) by animo-mocap (42 clips, but 2.3/5 reviews and native UE support only through 5.6). Both are paid, unacquired, and untested; no purchase was made. Quaternius `Driving_Loop` and Fab `Going somewhere in vehicle` remain rejected. The free UE5 Manny `16_Driving` candidate has not been acquired/imported.
- The current dependency-management brief is represented by the root `AGENTS.md` policy, the reusable `.agents/skills/unreal-dependency-management/SKILL.md`, the machine-readable registry and engineering guides, and the framework-to-subsystem roadmap. This pass preserves the existing implementation and adds no plugin or runtime dependency.

## 2026-12-13 — 150 mph target and grounded W/S vehicle telemetry

- Updated the shared automatic-transmission target, regression assertions, capture target gate and active vehicle architecture docs to 150 mph. Target and measured speed are explicitly separate.
- Rebuilt `EnterpriseCountyEditor Linux Development` after adding per-second grounded-wheel count and summed Chaos wheel-brake torque to `VehicleTelemetry`. Build passed (two actions: compile and link). `Scripts/test_unreal_automation.sh` passed 6/6; `Scripts/test_cpp_core.sh` passed 1/1; Python syntax/unit tests and `python3 Scripts/audit_dependencies.py` passed for 13 plugins and 4 project modules.
- Headless W60/S35 buggy scenario passed its six-forward-gear, reverse-selection and reverse-motion assertions. It measured 108.7 mph with all four wheels grounded; S started at 106.1 mph, ended at -14.6 mph, and applied up to 14,632 Nm summed wheel-brake torque while all four wheels remained in contact. Reverse peaked at 15.7 mph. Report/captures: `Saved/VehicleReview/pass-2026-12-13-150mph/buggy-60w-35s/vehicle-review.json`.
- Headless W60/S35 van scenario also passed its six-forward-gear, reverse-selection and reverse-motion assertions. It measured 132.8 mph with all four wheels grounded; braking maintained 4/4 contact with 12,515 Nm peak summed brake torque, and reverse peaked at 14.1 mph. Report/captures: `Saved/VehicleReview/pass-2026-12-13-150mph/van-60w-35s/vehicle-review.json`.
- The capture top-speed gate now uses measured speed only when every configured wheel remains in contact; a Python unit test locks out airborne speed spikes. The 150 mph target remains **unachieved**. A 120-second buggy run produced a 144.9 mph number, but its rendered capture showed the vehicle beyond the proving-ground surface; do not treat it as an accepted road-speed measurement. Extend the test straight before measuring the target.
- Lit rendered fit review still fails: the buggy's visible seated pose is unnatural/misshapen. Keep the occupant gate open and correct the authored pose/cabin fit; do not use body or whole-vehicle scaling.

## 2026-12-13 — Reverify speed, seat pose, and animation candidates

- Rebuilt `EnterpriseCountyEditor Linux Development` with `Scripts/build_project.sh editor` (two C++ compile actions and link) and restarted the editor headlessly on loopback MCP port 8004. `Scripts/test_unreal_automation.sh` passed 6/6; `Scripts/test_cpp_core.sh` passed 1/1. After adding candidate registry entries, `Scripts/audit_dependencies.py` passed for all 13 plugins and 4 project modules; JSON parsing, Python syntax checks, and `git diff --check` also passed.
- Repeated the dedicated flat fixture gate: 60-second W/S runs reached 95.0 mph in the buggy and 95.1 mph in the van; both observed gears 1–6 and automatic reverse, with reverse peaks 15.6 and 14.0 mph. Reports: `Saved/VehicleReview/pass-2026-12-13-fresh-95mph/{buggy,van}/vehicle-review.json`. This does not cover curves, rough surfaces, packaged performance, or broad handling.
- Captured actual A and D steering for both vehicles under `Saved/VehicleReview/pass-2026-12-13-current-profile/{buggy-a,buggy-d,van-a,van-d}`. Each model produces opposite hand endpoint changes between keys and retains wheel contact. The rendered posture remains poor: the buggy body/lower-body fit is unnatural and the van occupant is cramped or partly hidden. Natural continuous steering animation and visual seat fit remain **NOT PASSED**.
- A short additional footwell/pole experiment was reverted after it failed knee/visual gates. Current per-model seat targets are the previous profile; no experimental footwell geometry or pose is being treated as accepted.
- Rechecked candidate frames through the offscreen editor: the existing Fab `Going somewhere in vehicle` sample still leaves the driver in an extended, unstable posture, and Quaternius `Driving_Loop` at 1.0 s still does not meet the seated visual gate. Evidence is under ignored `Saved/VehicleReview/pose-sweep-fab-02` and `Saved/VehicleReview/pose-sweep-quaternius-10`; neither capture changes the packaged project assets.
- Added three seat-animation candidates to the dependency registry: free Anderson Rohr `Everyday Actions Pack 2` (`16_Driving`, UE5 Manny per seller), Fab `Car Interaction Animset Vol. 01`, and AssetLoom's 12-clip vehicle/seated pack. The free listing states commercial use and prohibits standalone redistribution; the paid listings' terms/price or engine compatibility are not fully verified. None was acquired or integrated. Paid purchases still require explicit authorization.
- Reused UE 5.9 Chaos Vehicles, Enhanced Input, AnimationCore, IK Rig/Retargeter, Unreal Automation, and the loopback Unreal MCP. No runtime plugin, paid package, C++ library, or Python package was installed. Updated the asset/animation decision as provisional because the current rendered pose fails.
- Remaining gates: an authored Manny-compatible pose that passes lit visual fit, proper driver visibility in both models, curves/terrain, Win64 cook/package/launch, and broader frame-rate/performance tests.

## 2026-12-12 — Initial UE 5.9 inventory

- Audited `EnterpriseCounty.uproject`, seven Build/Target C# files, engine plugin descriptors, local scripts, and current references.
- Recorded currently configured plugins and module IDs in `dependencies.json`; distinguished enabled editor tools from runtime integrations.
- Added framework ownership, asset provenance, local tooling, and architecture decision references. No plugin or package was installed or enabled as part of the audit.
- Added the stdlib-only `Scripts/audit_dependencies.py` inventory/consistency check.
- Recorded a provenance gap for the Fab seated animation/content. Do not mark its redistribution status verified until the item listing and license metadata are recorded.

## 2026-12-12 — Replace the active seated driving clip

- Added Quaternius Universal Animation Library Standard `Driving_Loop` (CC0 1.0), retained the source archive, recorded SHA-256 hashes and attribution, and retargeted the clip to Quinn using UE 5.9 IK Rig/Retargeter assets.
- Updated `UVehicleSeatComponent` to use the retargeted sequence as its stable base pose with bounded Unreal AnimationCore two-bone IK for wheel and pedal contacts. No skeleton scaling or custom runtime vehicle solver was introduced.
- Kept the prior Fab source as unused legacy content. Its per-item redistribution terms are still unverified; do not package it publicly.
- Linux editor build and Unreal automation: 6/6 passed. Headless W/S gameplay checks: buggy 66.5 mph and van 60.4 mph; both observed six forward gears and automatic reverse movement. 95 mph remains unachieved. Lit rendered seat visibility is still open; an unlit diagnostic capture is not visual acceptance.
- Capture artifacts: ignored local files under `Saved/VehicleReview/final-buggy-95mph-pass` and `Saved/VehicleReview/final-van-95mph-pass`.

## 2026-12-12 — Persistent framework and dependency workflow

- Recorded effective plugin enablement, including UE 5.9 `EnabledByDefault` behavior for Enhanced Input and IK Rig. Added all three `Target.cs` files to the machine-readable inventory.
- Expanded the ownership matrix across character customization, vehicle physics/seating/transmission/fuel, damage, combat, inventory, interactions, AI/traffic, economy, persistence, networking, UI, audio/VFX, open-world tools, and testing. Root `AGENTS.md` and `.agents/skills/unreal-dependency-management/SKILL.md` require future agents to inspect and extend those owners before adopting a framework.
- Added UE 5.9 sample evaluations and verified installed candidate plugin/module IDs. Lyra source exists without its content folders; Game Animation Sample, City Sample, and Content Examples are not installed. No whole sample was imported.
- Recorded current tool versions: CMake/CTest 3.28.3, Python 3.12.3, Git 2.43.0, Git LFS 3.4.1, and .NET SDK 10.0.404. Blender and RenderDoc were not found in WSL; commercial tools and extra Python packages remain deferred.
- Enhanced `Scripts/audit_dependencies.py` to check registry fields, all project targets, plugin enablement/module records, asset paths, sample paths, editor-only leakage, and optional metadata-only CI mode. The GitHub Actions workflow runs metadata validation without an engine installation; the full engine-descriptor audit remains local.
- No runtime plugin, third-party C++ library, or Python package was installed or newly enabled. The 95 mph target is reflected in code/docs, but the observed 66.5 mph buggy and 60.4 mph van results remain below target; the character's rendered posture/visibility gate also remains open.

## 2026-12-12 — Evaluate and reject Fab seated travel animation for the driving pose

- Reviewed the existing Fab `Going somewhere in vehicle` package already in `Content/Fab/Going_somewhere_in_vehicle/`; no new package download or purchase was made. Its [listing](https://www.fab.com/listings/d1194908-b29e-4377-ab01-281160b1aec7) describes it as free and states full commercial use; Fab Standard License and item terms govern, including limits on standalone source-asset redistribution.
- Captured headless pose frames at 0, 2, 4, 6, 8, 10, 12 and 14 seconds. The torso leaned forward and an arm remained extended; head-to-pelvis height measured 45.3 cm, failing the existing 62 cm posture gate. Rejected this clip as the seated driving base and restored Quaternius `Driving_Loop` as the active pose. The Fab source stays only as an evaluated, license-recorded candidate.
- The 95 mph target remains unachieved: the latest 60-second headless runs reached 77.1 mph (buggy) and 67.2 mph (van), with gears 1–6 observed. Lit posture acceptance, reliable steering hand motion, and a full test-track handling pass remain open.
- Restored the Quaternius asset in `UVehicleSeatComponent` and its regression assertion. UE 5.9 editor rebuild passed (3 compile/link actions) and `Scripts/test_unreal_automation.sh` passed 6/6 on 2026-12-12. These checks do not establish a natural-looking rendered pose; fresh Quaternius gameplay captures and the broader vehicle acceptance gates remain open.

## Change record template

For each dependency update, add date, plugin/library version or commit, UE/platform compatibility, reason, owning subsystem, enabled/configuration changes, Build.cs/target changes, license/provenance, exact build/test commands and results, and removal/rollback notes.
