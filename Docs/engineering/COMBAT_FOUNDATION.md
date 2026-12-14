---
noteId: "7e4c83a0f73f11f1830d93fc53eec03a"
tags: []

---

# Combat foundation

This document records the implementation state of the health, firearm, projectile, interaction, and prototype range feature. The feature is implemented as a foundational prototype. It has build and definition/health automation coverage; full combat playtest and production presentation gates remain open.

## Owners and framework reuse

- `ATP_ThirdPersonCharacter` remains the on-foot movement, camera, appearance, and local view owner. V switches its first/third-person view; vehicle camera switching remains C.
- `ATP_VehicleAdvPlayerController` owns local input contexts, HUD lifetime, weapon/equipment and interaction components, and the existing vehicle/on-foot context handoff.
- `UCountyHealthComponent` owns integer health and `FCountyDamageEvent` carries standardized damage context. `UCountyCombatLifeComponent` owns alive/dead presentation and the temporary development respawn.
- `UCountyInteractionComponent` owns a short local view trace and server-side target revalidation. Firearm pickups, ammunition and the range reset implement the same `ICountyInteractable` interface. There is no second inventory framework; the five-slot `UCountyEquipmentComponent` stores only firearm equipment and typed ammunition reserves.
- `UCountyFirearmDefinition` data assets tune five shared firearm actor configurations. `ACountyProjectile` uses `UProjectileMovementComponent` swept collision; `UCountyCombatSubsystem` handles bounded impact marks, spatial sound, and AI hearing noise events.
- The existing template `ACombatDummy` retains its `ICombatDamageable` adapter, physics impulse and death constraint behavior while using the shared health component.
- UMG, Enhanced Input, physical materials, engine primitive meshes, Niagara hooks, and AI hearing reuse existing Unreal capabilities. GAS, Smart Objects, CommonUI, and a full County inventory were not added.

## Implemented behavior

- Health begins at 100/100, clamps integer damage/healing, checks authority, supports invulnerability and configurable damage resistance, resolves configurable bone hit regions, replicates health/death state, broadcasts health/damage/one-shot death events, and requires explicit reset to start another life.
- Player-controlled characters transition to a non-moving death presentation and development respawn after four seconds. The range mannequin can remain down until range reset. Player-vs-player projectile damage defaults to denied on health targets; the shared component exposes a target opt-in for a future scenario policy.
- Five saved definitions are under `Content/County/Combat/Weapons/`: handgun, multi-pellet shotgun, standard rifle, scoped precision rifle, and selectable automatic rifle. Their capacity, ammunition IDs, cadence, damage, range, spread, aiming, speed and projectile count differ. Reserve types are capped, magazine state persists across switching, and start reserves are claimed idempotently.
- Firearm actors use shared pickup/equip/store/drop/fire/reload behavior. Projectiles originate at the muzzle after an aim trace and obstruction check, travel over time with swept collision, apply range-scaled damage once, and terminate after impact or lifetime. Automatic fire is timer-driven; fire mode and reload state are replicated.
- The runtime range is spawned when the player is on foot beside the current sandbox. It provides a primitive workbench, five weapons, five ammo stacks, paper/metal range targets at 5, 15, 25, 50, 100 and 200 metres, a stationary test character, and an E reset interaction. Reset restores targets, ammo and range weapon/equipment state.
- The native UMG widget displays health, ammunition, reserve, interaction prompt, reticle and muzzle obstruction. Controls are documented in the controls screen.
- `Config/DefaultEngine.ini` defines a swept projectile channel and physical surface types. Generated original SoundWave assets and `Scripts/generate_combat_audio.py` supply synthetic category-specific fire/reload/empty/impact sounds. Their source WAVs are generated under ignored `Saved/CombatAudioSource/`.

## Prototype limits

- Firearm, workbench and range geometry use engine primitive meshes; these are readable blockout shapes, not authored weapon art. Some category definitions reuse generic mannequin rifle poses; a complete firearm-specific aim offset, support-hand IK, moving/reload stance, or dedicated first-person arms rig is not implemented.
- The scoped view changes FOV and sight alignment but does not use a separate optic render target. Recoil and flash use simple camera/primitive fallbacks.
- Physical surface detection and per-surface sounds are configured. Persistent visual marks are bounded primitive impact components with lifetime; authored decals, Niagara dust/sparks/debris, and moving-surface attachment have not been delivered for the range.
- Audio sources exist and spatial attenuation is configured, but the editor launched for this work uses `-NoSound`; listening, mix balance and repeated automatic-fire clipping are unverified.
- Replication and authority paths are implemented, but no dedicated-server, client/latency, reconnect or packaged build test has been run. No multiplayer readiness is claimed.

## Verification record

- `Scripts/build_project.sh editor` — **PASS**, UE 5.9 `EnterpriseCountyEditor` build succeeded with the final combat source, including firearm-definition validation, the default PvP policy, and dead-action checks.
- `Scripts/test_unreal_automation.sh` — **PASS**, 9/9 tests, including `EnterpriseCounty.Combat.Health.Rules` and `EnterpriseCounty.Combat.Firearm.Definitions`.
- `Scripts/test_cpp_core.sh` — **PASS**, CountySimCore CTest 1/1. This is independent of Unreal combat code.
- `python3 -m unittest discover -s Scripts -p 'test_*.py' -v` — **PASS**, 10/10 tests.
- `python3 Scripts/audit_dependencies.py` — **PASS**, 14 engine plugins and 5 project modules checked, including the Niagara module dependency.
- Official Unreal MCP on loopback enumerated a live range instance with 5 firearms, 5 ammo pickups, 6 range targets and the mannequin. In a partial PIE interaction, pressing E on an ammo pickup added 64 `training.rifle` reserve rounds; no firearm was equipped and no shot or target hit was observed. The first-person capture also shows the camera clipped beneath the range table, so first-person presentation has not passed review. GameViewport captures were saved under ignored `Saved/CombatReview/`.
- **NOT RUN:** firearm pickup-to-fire-to-hit-to-reload PIE sequence, NPC health/death and player respawn playtest, actual muzzle obstruction scenario, physical surface impact review, first-person/third-person armed pose review, audible checks, dedicated server, packaged build, multiplayer, and performance profile. The offscreen MCP editor/PIE instance restarted during interaction capture; later PIE actor references were stale or invalid. Its `-NoSound` flag blocks audible checks.

## Manual PIE validation to close open gameplay gates

1. Open the project in the UE 5.9 editor, start PIE in the existing sandbox, walk to the runtime range table, and confirm the prompt appears when looking at a weapon. Use the displayed interaction binding to pick up each category; verify the equipped weapon, magazine, and reserve values in the HUD.
2. Fire at the 5 m, 15 m, 25 m, 50 m, 100 m, and 200 m targets. Confirm that each weapon consumes the expected ammunition, projectile hits change target health, the shotgun spreads pellets, and automatic fire repeats at its configured cadence. Aim/fire with a solid object close to the muzzle and confirm the HUD indicates obstruction and the projectile cannot pass through it.
3. Reload each weapon, switch away from a partially used magazine and back, change the automatic rifle's fire mode, drop and reacquire a weapon, and reset the range. Confirm ammunition and target state follow the documented rules without duplication.
4. Damage the stationary test character until it enters its death presentation, confirm further combat actions stop, then reset the range. Separately damage the player and observe the temporary development respawn. Repeat weapon pickup, aiming, firing, and reloading in both V-selected on-foot camera views; inspect the hands, sights, HUD, and obstruction feedback.
5. Repeat the visual review in an audio-enabled editor, then run a dedicated-server/client session and a packaged build before making multiplayer or shipping claims.

These are pending manual checks, not evidence that those gates have passed.

## Dependencies and documents

- No plugin toggle, third-party library, or license-restricted content was introduced. `TP_ThirdPerson` now declares the engine-provided `Niagara` runtime module for optional data-driven muzzle and impact systems; the plugin was already installed and enabled by default. The Niagara API path is integrated, but this feature pass ships no authored Niagara system assets and current impact marks are bounded primitive components. Compatibility is verified against the installed UE 5.9 descriptor and the [UE 5.9 Niagara overview](https://dev.epicgames.com/documentation/unreal-engine/overview-of-niagara-effects-for-unreal-engine?application_version=5.9); packaged-platform rendering and performance remain unverified.
- Architecture and gates are recorded in `Docs/engineering/ARCHITECTURE_DECISIONS.md` (ADR-0007), `Docs/engineering/FRAMEWORK_USAGE.md`, and `Docs/plan/TESTING_SPECIFICATION.md`.
