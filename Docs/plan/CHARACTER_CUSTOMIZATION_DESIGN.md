---
noteId: "5a695c90f71e11f1830d93fc53eec03a"
tags: []

---

# Enterprise County: Production-Quality Character Creation and Customization System

## Primary objective

Implement a complete, production-quality player character creation and customization system for Enterprise County.

Players must be able to create visually distinct human characters using selectable body types, faces, hairstyles, colors, facial features, body proportions, clothing, and continuous customization sliders.

The system must also establish a reusable character appearance framework that can eventually be used to generate customized NPCs, family members, employees, emergency personnel, and other inhabitants of the game world.

The highest-priority technical requirement is preserving compatibility with all existing gameplay systems, especially the previously implemented vehicle occupant animations, vehicle entry and exit, steering wheel hand IK, seated leg IK, firearm aiming, weapon handling, locomotion, and first-person and third-person cameras.

Character customization must not introduce regressions into these systems.

This is an implementation task. Deliver functioning assets, customization controls, character creation menus, persistence, animation integration, automated tests, and actual in-engine visual verification.

## Implementation status — 2026-12-13

The current playable slice implements two MakeHuman body-shape morph presets, ten named face presets, ten hairstyles plus bald, and five choices each for shirts, pants, shoes, and hats. It uses a reusable `UCountyCharacterAppearanceComponent`, a seven-category “Change Character” menu, stable cosmetic IDs, and a versioned local SaveGame profile. All assets share one skeleton. The body/face mesh carries 92 named targets; Unreal imports only nonzero targets on each hair or garment, where face-only or unrelated body-region targets do not affect vertices. Automation checks geometry, skeleton, sex-shape support for all options, and height/weight/muscle fit morphs on shirts and pants.

This is not completion of the full design. Skin/hair/eye color controls, facial hair and eyebrow choices, continuous face/body sliders, additional body-proportion controls, randomization, NPC generation, save migration scenarios, and full locomotion/combat/vehicle visual acceptance remain open. Record build, test, and visual status separately; do not advertise unverified pose or combat compatibility.

The shipped wardrobe baseline is exactly five unique mesh choices per requested category: T-shirt, button-up shirt, hoodie, jacket, polo; jeans, shorts, cargo pants, wool trousers, harem pants; shoes, boots, T-bar shoes, ankle boots, hero boots; and cloche, wide-brim, knit, newsboy, and baseball caps. “No hat” is an additional sixth hat-slot value.

---

# Phase 0: Investigate the existing character implementation

Before making changes:

- Read the master GDD and relevant character, vehicle, combat, lifecycle, inventory, and UI design documents.
- Inspect the current player character class.
- Inspect the existing skeletal mesh and skeleton hierarchy.
- Inspect the Animation Blueprint, Control Rig, IK Rig, and retargeting configuration.
- Inspect locomotion, jumping, crouching, and interaction animations.
- Inspect vehicle seat attachment, seated poses, pelvis alignment, foot IK, knee targets, steering wheel hand IK, and vehicle entry and exit animations.
- Inspect firearm attachment sockets, aiming animations, weapon IK, recoil, reload animations, and sight alignment.
- Inspect first-person and third-person camera placement.
- Inspect the collision capsule and skeletal physics assets.
- Inspect health, damage, and character hit detection.
- Inspect existing save-game and player profile infrastructure.
- Identify all systems that currently assume fixed character dimensions.
- Inventory available character meshes, faces, hairstyles, clothing, materials, and morph targets.
- Verify available Unreal MCP and editor automation capabilities.
- Run existing automated tests and record baseline results.

Capture baseline screenshots of the existing character performing:

- Standing.
- Walking.
- Running.
- Jumping.
- Entering a vehicle.
- Sitting in a vehicle.

---

> **👥 CC0 Asset Inventory**: Before authoring character meshes/wardrobe, check `outside_resources/cc0/ASSET_INVENTORY.md` for pre-integrated CC0 libraries. Available: 300 VRM+FBX avatars (100Avatars R1+R2+R3), compatible humanoid rig retargetable to UE5 mannequin, 6+ appearance combinations per avatar (hair, clothing, colors). All CC0 — no attribution required. Use as NPC generation baseline and customization reference.
- Driving with hands on the steering wheel.
- Aiming a handgun.
- Aiming a rifle.
- Aiming through a scope.
- Reloading.

These screenshots and test results will serve as regression references.

Do not replace the working character architecture without a demonstrated technical reason.

---

# Phase 1: Establish a unified character architecture

## 1.1 Character appearance data

Create a reusable, serializable character appearance data structure.

Use the existing project architecture and naming conventions.

The appearance structure must support:

- Character appearance version.
- Selected body type.
- Selected face preset.
- Selected hairstyle.
- Selected facial hair.
- Selected eyebrow style.
- Skin color.
- Hair color.
- Eye color.
- Height.
- Body fat.
- Muscularity.
- Shoulder width.
- Chest size.
- Waist width.
- Hip width.
- Arm thickness.
- Leg thickness.
- Neck thickness.
- Age appearance.
- Facial morph values.
- Selected clothing items.
- Clothing color configuration.

Use stable asset identifiers rather than storing direct references that may become invalid after asset reorganization.

Validate and clamp appearance values to supported ranges.

The character's appearance configuration must be independent of temporary gameplay state.

Changing the appearance must not reset:

- Health.
- Equipment.
- Ammunition.
- Inventory.
- Vehicle ownership.
- Player position.
- Player progression.
- Character identity.
- Persistent player data.

## 1.2 Character appearance component

Implement a reusable appearance component or equivalent abstraction responsible for:

- Applying appearance presets.
- Applying morph targets.
- Selecting compatible body meshes.
- Selecting compatible head meshes.
- Applying skin and hair materials.
- Updating clothing.
- Updating skeletal proportions where supported.
- Calculating character physical metrics.
- Notifying dependent gameplay systems of appearance changes.

Do not place all customization logic inside the player character class or the character creation widget.

The same system should be usable by player characters and NPCs.

## 1.3 Shared skeletal architecture

Use a common, standardized skeletal architecture wherever practical.

Male and female characters should share compatible:

- Bone hierarchy.
- Bone naming conventions.
- Animation interfaces.
- IK chains.
- Attachment sockets.
- Weapon grip references.
- Vehicle occupant references.

If different skeletons are unavoidable, establish and validate an appropriate animation retargeting pipeline.

Do not create two independent character gameplay implementations.

Do not rely on identical bone names alone as proof of animation compatibility. Validate bone orientation, reference poses, proportions, hierarchy, and retargeting behavior.

---

# Phase 2: Character assets and appearance quality

## 2.1 Human body types

Implement at least two adult human body types:

- Male.
- Female.

Both body types must be visually coherent, realistically proportioned, and compatible with the same gameplay functionality.

Both must support:

- Character movement.
- Vehicle operation.
- Firearm use.
- Clothing.
- Character customization.
- Health and damage.
- Interactions.
- First-person and third-person perspectives.

Avoid creating body types that are merely recolored versions of the same mesh.

Use suitable existing assets, compatible licensed character assets, or appropriately authored character meshes.

Do not claim that a character body is finished if it remains an unmodified mannequin with an interchangeable material.

## 2.2 Face presets

Provide at least 10 visually distinct face presets for each body type.

Face presets should exhibit meaningful differences in:

- Facial structure.
- Jawline.
- Cheekbones.
- Nose shape.
- Eye shape.
- Brow structure.
- Chin.
- Facial width.
- Overall facial proportions.

Avoid producing 10 nominally different presets that are nearly indistinguishable.

The player must be able to select a preset and further modify its appearance through facial sliders.

Ensure face presets are compatible with facial animation where available.

## 2.3 Hairstyles

Provide at least 10 distinct hairstyles compatible with both body types, including a representative selection of:

- Bald or shaved.
- Buzz cut.
- Short cropped.
- Side part.
- Medium-length straight.
- Medium-length wavy.
- Curly.
- Long straight.
- Long textured.
- Ponytail or tied-back style.

Provide hair color customization.

Ensure hairstyles correctly attach to the character's head and follow customized head geometry.

Prevent obvious clipping through:

- Foreheads.
- Ears.
- Necks.
- Shoulders.
- Clothing.
- Vehicle seats.
- Vehicle roofs.

Long hairstyles should use appropriate movement or deformation where supported by the assets and performance budget.

Do not implement expensive hair simulation universally across every character.

## 2.4 Facial hair

Provide at least eight facial hair options:

- Clean-shaven.
- Light stubble.
- Heavy stubble.
- Mustache.
- Goatee.
- Short beard.
- Full beard.
- Longer beard.

Facial hair must follow the customized facial geometry where supported.

Provide compatible color customization.

## 2.5 Skin, eyes, and materials

Support:

- At least 12 skin-tone presets.
- Continuous or appropriately parameterized skin-tone adjustment.
- At least 12 hair-color presets.
- Custom hair color.
- At least 10 eye-color presets.
- At least six eyebrow styles.
- Optional eyebrow color adjustment.

Use physically coherent character materials.

Support appropriate:

- Skin roughness.
- Subsurface scattering where available.
- Normal maps.
- Material variation.
- Eye materials.
- Hair materials.
- Age-related appearance changes.

Avoid excessively glossy skin, plastic-looking faces, visibly mismatched head and body materials, and poorly blended neck seams.

---

# Phase 3: Continuous body customization

## 3.1 Body customization sliders

Implement continuous sliders for:

| Parameter | Initial range |
|---|---|
| Height | 155–195 cm |
| Body fat | 0–100 normalized |
| Muscularity | 0–100 normalized |
| Shoulder width | 0–100 normalized |
| Chest size | 0–100 normalized |
| Waist width | 0–100 normalized |
| Hip width | 0–100 normalized |
| Arm thickness | 0–100 normalized |
| Leg thickness | 0–100 normalized |
| Neck thickness | 0–100 normalized |
| Age appearance | Young adult to elderly |

Treat these ranges as initial design targets.

Determine the actual supported range through asset inspection, animation testing, and geometry validation.

Do not allow customization values that produce visibly broken anatomy or make existing gameplay systems unusable.

Body fat and muscularity should be represented as appearance parameters rather than claiming medically accurate body composition.

Do not implement body-type-dependent health, combat, movement, or stamina advantages during this pass.

## 3.2 Morph target implementation

Prefer appropriately authored morph targets for changes involving:

- Body fat.
- Muscularity.
- Body volume.
- Waist width.
- Chest shape.
- Arm thickness.
- Leg thickness.
- Facial features.
- Age-related appearance.

Morph targets must blend coherently.

Validate combinations of multiple extreme morph values.

Prevent:

- Mesh inversion.
- Broken normals.
- Visible seams.
- Collapsed geometry.
- Unnatural bulges.
- Detached body parts.
- Severe intersections between body regions.

Implement corrective morphs or restrict incompatible combinations when necessary.

Do not use arbitrary nonuniform skeletal scaling as a substitute for missing body morph targets.

## 3.3 Height and skeletal proportions

Height customization requires particular care because it affects gameplay geometry and animation.

Implement a supported approach that keeps skeletal proportions, animation, collision, and gameplay measurements coherent.

For a first implementation, controlled uniform character scaling may be acceptable if all dependent systems are correctly recalibrated.

For more advanced body proportions, use a validated combination of compatible skeletal meshes, reference-pose adjustments, retargeting, morph targets, and IK.

Requirements:

- Preserve anatomical proportions.
- Keep bone transforms consistent.
- Recalculate relevant limb lengths.
- Update collision capsule dimensions.
- Update skeletal mesh offsets.
- Update camera eye position.
- Update interaction reach.
- Update weapon attachment alignment.
- Update vehicle seat calibration.
- Update damage hit regions.

Do not allow the character to become visually taller while retaining an incompatible collision capsule or outdated gameplay dimensions.

Do not apply multiple independent scaling mechanisms that accidentally compound character height.

Explicitly document which customization parameters change skeletal dimensions and which only change surface geometry.

---

# Phase 4: Character physical metrics system

Implement a shared character metrics interface or component exposing the customized character's actual relevant dimensions.

Provide access to:

- Standing height.
- Collision capsule radius.
- Collision capsule half-height.
- Pelvis position.
- Hip positions.
- Shoulder positions.
- Eye position.
- Head position.
- Upper-arm lengths.
- Forearm lengths.
- Thigh lengths.
- Lower-leg lengths.
- Hand positions.
- Foot positions.
- Relevant body clearance estimates.
- Interaction reach.

Distinguish reference-pose measurements from current animated world-space transforms.

Do not calculate anatomical limb lengths from arbitrary world-space distances between currently animated endpoints.

Recalculate metrics when relevant appearance parameters change.

Notify dependent gameplay systems when dimensions are updated.

The vehicle, firearm, camera, collision, and interaction systems should consume these metrics instead of hardcoding default mannequin dimensions.

Avoid rebuilding skeletal meshes, physics assets, or expensive animation configuration every frame.

Customization changes should trigger appropriate updates only when necessary.

---

# Phase 5: Preserve locomotion and existing animations

## 5.1 Animation compatibility

All supported characters must correctly perform:

- Idle.
- Walking.
- Running.
- Sprinting.
- Jumping.
- Falling.
- Landing.
- Crouching.
- Turning.
- Strafing.
- Existing interaction animations.

Validate animation retargeting across both body types.

Ensure:

- Natural stride length.
- Minimal visible foot sliding.
- Appropriate ground contact.
- Correct pelvis positioning.
- Natural arm movement.
- Natural knee and elbow bending.
- Appropriate movement transitions.

Do not modify working shared animation assets unnecessarily.

## 5.2 Ground-based IK

Update existing ground-based foot IK to accommodate customized character dimensions.

Verify:

- Correct trace starting positions.
- Correct foot offsets.
- Appropriate pelvis adjustment.
- Correct behavior on slopes.
- Correct behavior on stairs.
- Correct transition between grounded and airborne states.

Prevent the character from floating or sinking into the ground after height changes.

Ground-based IK must remain disabled when appropriate during vehicle occupancy.

## 5.3 Movement and collision

Ensure movement and collision correctly reflect customized character dimensions.

Test:

- Doorways.
- Narrow spaces.
- Stairs.
- Slopes.
- Obstacles.
- Crouching.
- Jumping beneath overhead geometry.
- Entering buildings.

Do not scale movement speed automatically based on visual height unless required by the existing game design.

Maintain consistent player controls and gameplay responsiveness.

---

# Phase 6: Critical vehicle compatibility

This phase is mandatory.

The project already contains a vehicle occupant animation system with calibrated seating, pelvis placement, foot IK, knee targets, steering wheel hand IK, and vehicle cameras.

Do not break or replace that functionality unnecessarily.

## 6.1 Adaptive seat positioning

Update the existing vehicle seating system to accommodate customized character dimensions.

Vehicle seat configuration should provide physical reference geometry and adjustment limits, including:

- Seat cushion position.
- Seat backrest orientation.
- Allowed seat translation.
- Allowed seat height adjustment where appropriate.
- Steering wheel location.
- Steering column adjustment where appropriate.
- Pedal positions.
- Footwell dimensions.
- Interior clearance volumes.

Use the customized character's dimensions to calculate a valid seated configuration.

Do not assume a fixed pelvis offset is correct for every character.

A short character should not have floating feet or unreachable pedals.

A tall character should not have knees intersecting the steering wheel or dashboard.

A larger character should not visibly intersect the seat, doors, or interior geometry.

## 6.2 Occupant calibration

Implement an occupant calibration process that evaluates:

- Pelvis contact with the seat.
- Backrest alignment.
- Head clearance.
- Shoulder clearance.
- Steering wheel reach.
- Pedal reach.
- Knee clearance.
- Leg reachability.
- Appropriate eye position.

Where the vehicle supports seat adjustment, determine an appropriate seat position within physical adjustment limits.

Do not resize the entire vehicle to fit the player.

Do not arbitrarily distort the player skeleton to fit the vehicle.

If a body configuration cannot physically fit into a particular vehicle, detect this condition and provide a clear diagnostic.

For the current reference vehicles, establish customization limits or reasonable seat adjustments that support every advertised player body configuration.

## 6.3 Preserve vehicle leg IK

Use the customized skeleton's actual limb geometry when solving seated leg IK.

Requirements:

- Preserve natural limb lengths.
- Disable artificial stretching.
- Maintain stable knee bending.
- Keep feet in contact with appropriate pedals or footrest surfaces.
- Preserve correct ankle orientation.
- Prevent knee inversion.
- Prevent leg intersections with the dashboard and floor.
- Update all relevant offsets following character customization.

Use consistent coordinate spaces when converting vehicle targets into character mesh space.

Ensure the existing locomotion foot IK does not interfere with seated IK.

## 6.4 Preserve steering wheel hand IK

Adapt arm IK to the customized character's actual arm lengths and shoulder positions.

Hands must maintain appropriate contact with the steering wheel for both body types and all supported heights.

Validate:

- Neutral steering.
- Moderate steering.
- Near-full steering lock.
- Hand repositioning.
- Natural elbow angles.
- Wrist orientation.
- Shoulder positioning.
- Clearance from the torso.

Do not solve reach problems by stretching the arms.

Adjust seat positioning or vehicle-specific steering column configuration within legitimate physical limits.

## 6.5 Preserve vehicle cameras

First-person vehicle cameras must use the customized character's calibrated eye position.

Ensure that shorter and taller characters have appropriate:

- Dashboard visibility.
- Forward visibility.
- Mirror visibility.
- Head clearance.
- Look-around behavior.

The camera must not intersect the head, roof, seat, or other cockpit geometry.

Preserve third-person camera behavior.

## 6.6 Vehicle entry and exit

Ensure all body types and supported dimensions can:

- Approach the vehicle.
- Enter the vehicle.
- Transition into a seated pose.
- Operate the vehicle.
- Exit the vehicle.
- Return to normal locomotion.

Adapt animation alignment and motion warping where appropriate.

Preserve existing vehicle physics, input handling, doors, and cameras.

Test the current buggy and every other currently implemented drivable vehicle.

---

# Phase 7: Critical firearm and combat compatibility

This phase is also mandatory.

Customization must preserve the previously implemented weapon, aiming, projectile, equipment, reload, and health systems.

## 7.1 Weapon attachment

Ensure all body configurations correctly support existing firearm categories:

- Handgun.
- Shotgun.
- Standard rifle.
- Scoped rifle.
- Automatic weapon.

Use consistent weapon attachment interfaces and weapon-specific grip transforms.

Weapons must retain their intended world dimensions.

A shorter character must not automatically shrink the weapon.

A taller character must not automatically enlarge the weapon.

Prevent inherited skeletal or component scale from unintentionally changing weapon size.

## 7.2 Hand and arm alignment

Update weapon IK using customized:

- Shoulder positions.
- Upper-arm lengths.
- Forearm lengths.
- Hand proportions where applicable.
- Torso geometry.

Preserve natural:

- Right-hand grip.
- Left-hand support grip.
- Elbow bending.
- Wrist positioning.
- Shoulder positioning.

Prevent weapons from clipping through the torso or shoulders during normal aiming and reload animations.

Do not hide broken arms or hands to conceal incorrect alignment.

## 7.3 First-person aiming

Ensure aim-down-sights behavior remains correct regardless of body configuration.

Requirements:

- Correct eye position.
- Correct weapon sight alignment.
- Correct optic alignment.
- Natural arm positioning.
- No excessive camera clipping.
- Correct recoil behavior.
- Correct reload behavior.
- Correct scoped aiming.

The first-person camera and actual weapon aiming transforms must remain coherent.

If a dedicated first-person mesh is used, synchronize its appearance, skin tone, clothing sleeves, and gameplay state with the third-person character.

Do not allow first-person hands to display a different body appearance from the customized character.

## 7.4 Third-person aiming

Preserve:

- Reticle alignment.
- Over-the-shoulder camera positioning.
- Upper-body aiming.
- Aim offsets.
- Weapon muzzle positioning.
- Collision obstruction behavior.
- Projectile creation.

A customized character must not introduce a discrepancy between the displayed aim point and the existing projectile system.

## 7.5 Combat animations

Validate:

- Weapon pickup.
- Equipping.
- Holstering.
- Weapon switching.
- Idle stance.
- Movement while armed.
- Aiming.
- Firing.
- Reloading.
- Recoil recovery.
- Weapon dropping.

Test every existing weapon category across representative body configurations.

## 7.6 Health and skeletal hit regions

Update skeletal hit detection where customized dimensions affect collision.

Ensure character hit regions remain aligned with the visible mesh.

Validate:

- Head.
- Torso.
- Arms.
- Legs.

Do not retain oversized or undersized hitboxes inherited from the original mannequin.

Body fat and muscle morphs may require appropriate collision adjustments. If exact morph-aware collision is impractical, use conservative, validated approximations.

Ensure customization cannot be exploited to create invisible hit regions or substantially incorrect damage behavior.

Preserve existing health and death behavior.

---

# Phase 8: Facial customization

Implement continuous facial sliders for at least:

- Head width.
- Head height.
- Jaw width.
- Jaw prominence.
- Chin size.
- Chin height.
- Cheekbone height.
- Cheek fullness.
- Nose width.
- Nose length.
- Nose bridge shape.
- Eye size.
- Eye spacing.
- Eyebrow height.
- Eyebrow angle.
- Mouth width.
- Lip fullness.
- Ear size.
- Ear angle.

Use compatible facial morph targets or an equivalent authored facial deformation system.

Requirements:

- All sliders visibly affect the intended feature.
- Sliders blend without obvious mesh breakage.
- Facial expressions remain functional where implemented.
- Eye geometry remains correctly positioned.
- Eyelids remain aligned.
- Teeth and mouth geometry remain appropriately positioned.
- Hairstyles and facial hair remain correctly attached.

Do not expose nonfunctional customization controls.

If the available assets cannot support a required slider, acquire or author suitable assets, or explicitly identify the missing capability.

Do not substitute a slider that merely changes an unrelated bone or scales the entire head.

---

# Phase 9: Modular clothing system

## 9.1 Initial clothing categories

Implement a basic modular clothing system supporting:

- Shirts.
- T-shirts.
- Jackets.
- Pants.
- Shorts.
- Shoes.
- Boots.
- Optional hats.

Provide several visually distinct starter outfits.

Clothing must be compatible with both body types or have clearly defined compatible variants.

## 9.2 Clothing adaptation

Clothing must adapt to customized body dimensions using appropriate combinations of:

- Compatible skeletal weighting.
- Matching morph targets.
- Corrective morph targets.
- Body-specific clothing variants.
- Controlled underlying body masking where clothing fully covers the body.
- Validated mesh deformation.

Prevent severe clipping as the player changes:

- Body fat.
- Muscularity.
- Height.
- Shoulder width.
- Waist width.
- Hip width.

Underlying body masking may be used appropriately to avoid covered-body intersections. It must not be used to conceal visible animation errors.

Do not use one rigid clothing mesh for all possible body shapes without adaptation.

## 9.3 Clothing animation

Validate clothing while:

- Standing.
- Walking.
- Running.
- Crouching.
- Sitting.
- Driving.
- Aiming firearms.
- Reloading.
- Entering and exiting vehicles.

For the initial pass, prioritize reliable skinned clothing over expensive cloth simulation.

Ensure future clothing assets can be added through configuration rather than requiring changes to the shared character system.

---

# Phase 10: Character creation user interface

Create a polished character creation interface integrated into the existing menu architecture.

The interface should resemble a complete modern character creator rather than a developer property panel.

## 10.1 Layout

The interface should contain:

- A large interactive character preview.
- Customization category navigation.
- Clearly labeled controls.
- Preset selection thumbnails.
- Sliders with numerical values where appropriate.
- Color selection controls.
- Reset buttons.
- Randomization buttons.
- Confirm and cancel controls.

Organize customization into:

1. Body.
2. Face.
3. Hair.
4. Facial hair.
5. Eyes and skin.
6. Clothing.
7. Character information.

Do not overcrowd the interface.

Maintain consistency with Enterprise County's existing visual style.

## 10.2 Interactive preview

Provide a dedicated character preview scene with:

- Neutral, physically coherent lighting.
- Character rotation.
- Zoom.
- Full-body framing.
- Face close-up framing.
- Side-profile inspection.
- Rear inspection.
- Smooth camera transitions.
- Appropriate background.

Selecting the face category should transition to a facial close-up.

Selecting the body or clothing category should transition to full-body framing.

Allow players to rotate the character freely.

Appearance changes should update in real time without repeatedly spawning and destroying the character.

Do not hitch or freeze the game while adjusting ordinary sliders.

## 10.3 Preview poses

Provide optional preview modes for:

- Standing.
- Walking.
- Running.
- Sitting.
- Driving pose.
- Firearm holding pose.

The vehicle and firearm preview poses should use the existing animation architecture or an equivalent shared preview configuration.

Do not create unrelated cosmetic poses that conceal real gameplay compatibility problems.

## 10.4 Preset selection

Provide visual thumbnails for all:

- Body types.
- Face presets.
- Hairstyles.
- Facial hair styles.
- Clothing items.

Thumbnails must correspond to the actual selectable assets.

Do not use misleading generic icons for distinct visual presets when accurate previews can be generated.

## 10.5 Slider behavior

Requirements:

- Immediate visual feedback.
- Smooth adjustment.
- Correct minimum and maximum values.
- Individual slider reset.
- Category reset.
- Full customization reset.
- Clearly communicated units for height.

Use normalized values internally where appropriate.

Provide meaningful display values to the player.

## 10.6 Randomization

Implement:

- Randomize complete character.
- Randomize face.
- Randomize hairstyle.
- Randomize body.
- Randomize clothing.
- Randomize colors.

Randomization must only select valid, compatible combinations.

Do not generate malformed characters.

Allow players to lock customization categories when randomizing the remaining appearance.

## 10.7 Accessibility

Support:

- Keyboard and mouse navigation.
- Controller navigation where supported.
- Readable text.
- Appropriate color contrast.
- Tooltips for unfamiliar customization options.
- Consistent confirm and cancel behavior.

Preserve existing menu input handling.

---

# Phase 11: Character creation gameplay integration

## 11.1 New character creation

New solo games open the character selector at the bathroom mirror at home. Confirmation stores the chosen appearance in the new campaign checkpoint, locks the selection for that campaign, and begins the opening film. Continue and Load restore the appearance from the selected checkpoint.

The player should be able to:

1. Start creating a character.
2. Select a body type.
3. Select a face.
4. Customize physical appearance.
5. Select hair and other cosmetic features.
6. Select starter clothing.
7. Review the character.
8. Confirm creation.
9. Enter the playable world.

Do not require the player to restart the game after customizing.

## 11.2 Existing character customization

For development purposes, provide a way to reopen character customization from the existing game.

Use a development-only menu or clearly marked testing interaction.

Allow customization to be applied safely while the character is in an appropriate gameplay state.

If customization is requested while driving, aiming, reloading, falling, or performing another incompatible action, defer application until a safe state or explicitly transition the character into one.

Do not rebuild or replace the active character mesh in the middle of an incompatible animation.

Preserve all existing gameplay state.

## 11.3 Persistence

Save character customization as part of the existing player save or character profile.

Persist:

- Selected asset identifiers.
- Body dimensions.
- Morph values.
- Colors.
- Clothing.
- Appearance version.

Ensure the character looks identical after saving and loading.

Provide fallback behavior if a referenced cosmetic asset is missing.

Support appearance data migration when asset identifiers or customization fields change.

Do not silently reset characters to the default mannequin after loading.

## 11.4 Future lifecycle integration

Design the appearance system to integrate with the future Enterprise County lifecycle and family systems.

Potential future extensions include:

- Character aging.
- Family resemblance.
- Inherited appearance characteristics.
- Rebirth into the same family.
- Persistent scars.
- Medical changes.
- Fitness and body composition changes.
- Hair growth.
- Barber services.
- Clothing purchasing.

Do not implement incomplete versions of these systems during this pass.

Establish clean extension points and document the intended integration.

---

# Phase 12: Reusable NPC appearance generation

The player customization architecture should also support NPCs.

Implement a deterministic appearance generation mechanism that accepts:

- Random seed.
- Allowed body types.
- Allowed face presets.
- Allowed hairstyle presets.
- Allowed clothing categories.
- Configurable appearance parameter distributions.

A given seed and configuration should produce the same appearance when regenerated.

Support:

- Manually authored NPC appearances.
- Random NPC generation.
- Profession-specific clothing configuration.
- Character appearance presets.
- Family resemblance extension points.

Do not create an entirely separate visual character architecture for NPCs.

For this pass, create at least 10 visually distinct demonstration NPCs using the shared appearance framework.

These NPCs should demonstrate variety across body types, faces, height, hair, and body composition.

They do not need complex behavioral AI during this development pass.

---

# Phase 13: Asset management and production quality

Inspect the existing asset pipeline before introducing new character assets.

Evaluate whether the current project should use:

- Existing compatible modular character assets.
- Custom skeletal meshes.
- Authored morph targets.
- MetaHuman-compatible assets where appropriate.
- Other properly licensed character systems.

Choose an approach based on:

- Animation compatibility.
- Performance.
- Asset quality.
- Runtime customization support.
- Licensing.
- Maintainability.
- NPC scalability.
- Existing project infrastructure.

Do not adopt an unnecessarily heavyweight character framework simply because it produces attractive screenshots.

Do not assume that an external character creator supports arbitrary runtime facial and body customization without verifying its actual capabilities.

Use consistent asset naming and directory organization.

Document asset provenance and licensing.

If required meshes or morph targets are unavailable, use supported authoring tools or explicitly identify the blocker.

Do not fabricate external assets, downloaded content, or character customization capabilities.

---

# Phase 14: Performance and scalability

Character customization must be designed with future populated towns and multiplayer gameplay in mind.

Evaluate:

- Skeletal mesh complexity.
- Morph target evaluation cost.
- Number of character components.
- Material instances.
- Hair rendering.
- Clothing rendering.
- Animation evaluation.
- IK cost.
- Physics asset complexity.
- Texture memory.
- Character preview performance.

Use appropriate:

- Skeletal mesh LODs.
- Hair LODs.
- Material quality levels.
- Animation update rate optimization.
- Distance-based IK evaluation.
- Shared assets.
- Asset streaming.
- Reusable appearance configurations.

Avoid generating unique full-resolution textures for every NPC when shared parameterized materials are sufficient.

Do not evaluate high-quality vehicle or firearm IK for distant NPCs that do not require it.

Keep character creation preview quality configurable independently of ordinary NPC rendering quality.

Establish measurable performance baselines for:

- One customized player.
- Ten customized NPCs.
- Fifty customized NPCs.
- One hundred customized NPCs where the current test environment permits.

Report actual measured results and hardware configuration.

Do not fabricate performance measurements.

---

# Phase 15: Comprehensive compatibility test matrix

Establish a representative set of character configurations for regression testing.

At minimum, include:

| Configuration | Height | Body fat | Muscularity |
|---|---:|---|---|
| Default male | Default | Medium | Medium |
| Default female | Default | Medium | Medium |
| Short male | Minimum | Low | Medium |
| Short female | Minimum | Medium | Low |
| Tall male | Maximum | Medium | Medium |
| Tall female | Maximum | Low | Medium |
| Heavy male | Medium | Maximum | Low |
| Heavy female | Medium | Maximum | Low |
| Muscular male | Medium | Low | Maximum |
| Muscular female | Medium | Low | Maximum |
| Tall heavy character | Maximum | Maximum | Medium |
| Short muscular character | Minimum | Low | Maximum |

Use actual supported appearance ranges.

Run every configuration through the following functional tests.

## Locomotion

- Standing.
- Walking.
- Running.
- Sprinting.
- Jumping.
- Landing.
- Crouching.
- Turning.
- Traversing stairs.
- Traversing slopes.

## Vehicle operation

- Entering each reference vehicle.
- Sitting naturally.
- Reaching the steering wheel.
- Reaching pedals.
- Steering through the supported range.
- Driving over uneven terrain.
- Switching vehicle cameras.
- Exiting.
- Returning to normal locomotion.

## Weapon operation

- Picking up each weapon category.
- Equipping.
- First-person aiming.
- Third-person aiming.
- Scoped aiming.
- Firing.
- Reloading.
- Holstering.
- Switching weapons.
- Dropping weapons.

## Character appearance

- Face selection.
- Hairstyle selection.
- Color customization.
- Facial slider combinations.
- Body slider combinations.
- Clothing compatibility.
- Randomization.
- Saving and loading.

Do not require exhaustive testing of every possible continuous slider combination.

Use boundary testing, representative combinations, pairwise coverage, and targeted regression tests.

Add tests specifically for configurations that previously caused failures.

---

# Phase 16: Quantitative animation validation

Extend the existing vehicle and firearm debugging tools to expose customized character dimensions.

Measure relevant values such as:

- Foot target error.
- Hand target error.
- Pelvis position error.
- Limb length changes.
- Eye position.
- Character attachment drift.
- Weapon sight alignment.
- Weapon scale.
- Collision capsule dimensions.
- Skeletal hit-region alignment.

Use the following as initial engineering targets:

| Metric | Initial target |
|---|---|
| Seated foot IK error | At most 2 cm for reachable targets |
| Steering wheel hand IK error | At most 2 cm |
| Weapon grip target error | At most 1.5 cm |
| Seated pelvis alignment error | At most 2 cm |
| Unintended limb stretching | None |
| Unintended weapon scale change | None |
| Visible severe mesh clipping | None |
| Vehicle entry and exit reliability | 20 consecutive successful cycles |
| Appearance save/load consistency | Exact configuration match |

These are proposed project acceptance thresholds, not universal Unreal Engine standards.

Adjust targets only when a demonstrated technical reason justifies it.

Use visual inspection alongside numerical metrics.

A mathematically small IK error does not guarantee natural anatomy or a visually convincing pose.

---

# Phase 17: Automated testing

Implement automated tests for:

## Appearance data

- Default configuration.
- Parameter validation.
- Parameter clamping.
- Valid asset selection.
- Invalid asset fallback.
- Serialization.
- Deserialization.
- Version migration.
- Deterministic randomization.

## Character dimensions

- Height adjustment.
- Collision capsule update.
- Skeletal mesh placement.
- Character metrics recalculation.
- Camera position adjustment.
- Weapon scale preservation.

## Animation integration

- Correct Animation Blueprint assignment.
- Compatible skeleton selection.
- Retargeting configuration.
- Ground IK behavior.
- Seated IK behavior.
- Weapon IK behavior.
- Animation restoration after transitions.

## Vehicle regression

- Entering vehicles.
- Exiting vehicles.
- Valid seat occupancy.
- Occupant attachment.
- Hand target reachability.
- Foot target reachability.
- Camera positioning.
- No invalid animation states.

## Combat regression

- Weapon pickup.
- Weapon switching.
- Weapon attachment.
- Aiming.
- Firing.
- Reloading.
- Projectile spawning.
- Health and damage.
- Character hit detection.

## Persistence

- Creating a customized character.
- Saving.
- Loading.
- Restoring appearance.
- Preserving equipment and health.
- Handling missing cosmetic assets.

Run all existing project regression tests.

Do not remove or weaken existing tests simply because the customization implementation causes failures.

---

# Phase 18: Visual verification using Unreal MCP

Actual in-engine visual validation is mandatory.

Use Unreal MCP and supported editor automation tools to inspect the results.

Capture screenshots demonstrating:

## Character creation

- Complete character creation menu.
- Male body selection.
- Female body selection.
- All face presets.
- All hairstyle presets.
- Body customization sliders.
- Facial customization sliders.
- Skin and hair color selection.
- Clothing selection.
- Full-body preview.
- Face close-up preview.

## Body customization

- Shortest supported character.
- Tallest supported character.
- Minimum body fat.
- Maximum body fat.
- Maximum muscularity.
- Representative combinations of sliders.
- Male and female characters standing side by side.

## Vehicle compatibility

- Short character seated in the buggy.
- Tall character seated in the buggy.
- Heavy character seated in the buggy.
- Muscular character seated in the buggy.
- Female character seated in the buggy.
- Seated character legs with obstructing panels temporarily hidden.
- Hands gripping the steering wheel.
- Steering near full lock.
- First-person vehicle camera for multiple character heights.

## Firearm compatibility

- Male and female characters holding firearms.
- Short character aiming a handgun.
- Tall character aiming a rifle.
- Heavy character aiming a shotgun.
- Muscular character holding an automatic weapon.
- First-person iron-sight alignment.
- Scoped aiming.
- Third-person aiming.
- Reload animations.

## NPC demonstration

- At least 10 distinct generated NPCs.
- Representative body and facial variation.
- Clothing compatibility.

Use Play In Editor sessions to verify dynamic behavior.

Where possible, capture gameplay recordings.

Do not claim completion based on static character creation screenshots alone.

If MCP or available automation tools cannot perform a required visual inspection, identify the exact limitation and provide a reproducible manual validation procedure.

---

# Final acceptance criteria

This development pass is complete only when:

1. Players can access a complete character creation interface.
2. Male and female body types are available.
3. Each body type has at least 10 distinct face presets.
4. At least 10 compatible hairstyles are available.
5. Skin, hair, eye, and facial hair customization works.
6. Body height is adjustable.
7. Body fat is adjustable.
8. Muscularity is adjustable.
9. Additional body proportion sliders work.
10. Facial customization sliders work.
11. Clothing adapts to supported body shapes.
12. Appearance changes are displayed in real time.
13. Randomization produces valid characters.
14. Character appearance persists after saving and loading.
15. Customized characters walk, run, jump, and crouch correctly.
16. Ground-based foot IK remains functional.
17. Customized characters fit naturally into existing vehicles.
18. Seated poses remain anatomically correct.
19. Steering wheel hand IK remains functional.
20. Seated leg IK remains functional.
21. Vehicle entry and exit remain reliable.
22. First-person vehicle cameras remain correctly positioned.
23. Weapons retain correct physical dimensions.
24. Firearm hand placement remains correct.
25. First-person aiming remains aligned.
26. Third-person aiming remains aligned.
27. Reload animations remain functional.
28. Collision and damage hit regions remain appropriate.
29. Existing health and equipment state remain intact.
30. The appearance framework supports NPC generation.
31. Existing automated tests pass.
32. New customization and integration tests pass.
33. Actual visual evidence demonstrates the supported body configurations.
34. Documentation explains how to add faces, hairstyles, clothing, body morphs, and compatible character assets.

---

# Implementation constraints

- Work directly on the existing Enterprise County project.
- Preserve functioning gameplay systems.
- Do not rewrite unrelated systems.
- Do not introduce duplicate character controllers.
- Do not create separate vehicle systems for male and female characters.
- Do not create separate firearm systems for different body types.
- Do not arbitrarily scale bones to conceal animation problems.
- Do not allow character scaling to resize weapons.
- Do not resize vehicles to compensate for invalid character proportions.
- Do not conceal visible animation problems by hiding limbs.
- Do not provide cosmetic sliders that have no meaningful effect.
- Do not expose unsupported body configurations.
- Do not use incompatible or unlicensed assets.
- Do not fabricate asset creation, screenshots, tests, or performance measurements.
- Do not describe an incomplete prototype as production-ready.
- Do not stop after writing a design document.

Implement this system incrementally.

At the end of each phase, compile the project, run relevant tests, inspect the game in Unreal, document the findings, and correct regressions before proceeding.

The most important integration requirement is that the player must remain fully functional across all supported appearance configurations.

If a particular customization option breaks vehicle seating, firearm animations, collision detection, or locomotion, correct the underlying compatibility problem before advertising that option as supported.

Deliver the completed implementation, character assets, customization UI, data assets, persistence, automated tests, visual evidence, and technical documentation.
