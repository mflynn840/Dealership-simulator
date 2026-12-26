# Qwen 4 Vision Review — `wave8_world_tour.mp4`

- **Model:** `qwen4-35b-a3b-heretic` (`local-ai-strata:qwen4-heretic-q6`, `Q6_K`, `VISION=cpu`)
- **Video:** `/mnt/c/EnterpriseCountyBuild/Saved/Wave8VisualReview/wave8_world_tour.mp4` (`1280x720`, `30 fps`, 12 real-GPU D3D12 tour frames)

## Batch: shot_01_townhall_clock, shot_02_townhall_plaza, shot_03_main_road_props

**QA REVIEW — wave8_world_tour.mp4 (Enterprise County / Dealership Simulator)**

---

**shot_01_townhall_clock**
*Visible:* Front elevation of a red‑brick two‑storey Town Hall with a white‑columned portico, green awning/sign band reading "ENTERPRISE COUNTY TOWN HALL", glass sliding doors, and a central clock tower (white face, gold cylinder cap). Upper‑floor windows read as flat black voids. Plaza foreground is bare pale concrete with two low benches/planters and one thin, sparsely‑leaved sapling at right. Sparse trees peek in at far left/right edges. A small pedestrian figure stands near the left railing. Sky is blue with soft clouds.
*Evaluation:* Foliage sparse (single sapling, edge trees thin). Plaza clean but barren. Clock facade intact and legible. Several upper windows appear untextured/black (possible missing glass or LOD material issue). Lighting acceptable; no obvious clipping.

**shot_02_townhall_plaza**
*Visible:* Wider approach to the same Town Hall and clock tower. Large empty concrete plaza with faint expansion‑joint lines. One leafy tree at far right, one bare thin tree at left; low red/grey buildings flank both sides. Same black‑void upper windows.
*Evaluation:* Plaza very clean but looks empty/unfinished (no props, benches, or landscaping beyond two trees). Foliage sparse overall. Clock tower reads correctly. No road here; no debris. Lighting consistent; minor flat shading on plaza.

**shot_03_main_road_props**
*Visible:* A straight two‑lane road with yellow centre dashes, white edge lines, and a distant crosswalk. Left verge has lush leafy trees casting shadows onto the carriageway; right verge has sparser, partly bare trees and low buildings. **No upright traffic lights or road signs are clearly visible** despite the frame name. Road surface itself is clear of obstacles.
*Evaluation:* Road clean (no trees/grass/debris *inside* the carriageway — good). Tree density mixed (lush left, bare right). Road props effectively missing/indistinct. Shadows render correctly; no clipping.

---

**Ratings (1–10):**
- shot_01_townhall_clock: **6/

## Batch: shot_04_intersection, shot_05_aerial_town_east, shot_06_aerial_perimeter

# QA Review — wave8_world_tour.mp4 (Enterprise County / Dealership Simulator)

---

## FRAME: shot_04_intersection
**What is visible:** A ground-level view of a county anchor intersection. A white box-van sits on the left, a low-detail black open-top/vintage car in the centre, and a flat rectangular platform (bench/table-like static mesh) on the right. Two traffic-light gantries with yellow signal housings frame the scene (left mast-arm over the road, right pole-mounted). Street-name signs are present on the poles. A green "COUNTY" sign stands at the right edge. The road is a flat grey plane with a single yellow centre line; grass verges surround it. The background shows dark blocky buildings and a line of mostly bare/leafless sapling trees under a bright, slightly hazy sky with long cast shadows.

1. **Tree & foliage density:** Sparse. Background trees are predominantly bare stick-saplings with thin foliage; no lush woodland feel. No floating trees observed at this altitude.
2. **Road cleanliness:** Generally clean — no trees or debris inside the carriageway. The flat platform mesh on the right sits close to the road edge and reads as an odd placement (possible misplaced bench/plaza prop).
3. **Road props:** Traffic lights are upright and correctly mounted on both poles; signs present and legible. Placement is plausible for an intersection.
4. **Buildings & landmarks:** Background buildings are untextured dark blocks; no Town Hall facade or clock visible in this shot. The "COUNTY" sign is the only landmark element.
5. **Lighting / framing / clipping:** Bright daylight, shadows consistent. Vehicle models are very low-poly. The right-side flat platform looks like a placeholder mesh rather than a finished prop. No hard clipping visible.

**Rating: 5 / 10**

**Actionable defects (shot_04_intersection):**
- Replace the flat rectangular platform mesh on the right with a proper bench/plaza prop or remove it; current form reads as a misplaced static mesh.
- Increase foliage density on background trees; many are bare saplings inconsistent with a "county town" look.
- Upgrade vehicle LOD/materials (van and car are placeholder-grade).
- Add facade detail to background buildings (currently flat dark blocks).

---

## FRAME: shot_05_aerial_town_east
**What is visible:** A

## Batch: shot_07_roadside_forest, shot_08_airport_runway, shot_09_dealership_area

## QA Review — wave8_world_tour.mp4 (Enterprise County / Dealership Simulator)

---

### FRAME: shot_07_roadside_forest
**Visible content:** A ground‑level shot over a flat, yellow‑tan grass plain. The right half of the frame is filled by a single large broad‑leaf (oak‑type) tree whose upper leaves are blown out to near‑white. The midground is a sparse scattering of thin, mostly bare trunks and a few low shrubs; the horizon is a hazy band of distant trees under a pale blue, soft‑clouded sky. **No road surface is actually visible** in this frame despite the "roadside" label.

1. **Tree & foliage density:** Midground is **sparse/bare** — isolated thin trunks with little canopy, not a cohesive woodland grove. The single foreground tree is dense but its leaves show heavy overexposure. No floating trees detected.
2. **Road cleanliness:** N/A — no road present in frame, so nothing to judge for debris.
3. **Road props:** None visible (no traffic lights, signs, or posts).
4. **Buildings & landmarks:** None visible.
5. **Lighting / framing / clipping:** Right‑side foliage is **overexposed / clipped to white**; overall exposure is high, washing out leaf detail. Framing is off‑center with the subject tree crowding the right edge.

**Rating: 4 / 10**

---

### FRAME: shot_08_airport_runway
**Visible content:** A uniform flat brown‑tan ground plane meeting a hazy horizon lined with a single row of small trees. Two trees (one bare‑branched) sit in the left foreground. **There is no runway, apron, taxiway, or painted markings anywhere in the frame** — the "airport" content is absent.

1. **Tree & foliage density:** **Sparse** — only a thin horizon tree‑line plus two foreground trees; reads as an empty field, not a cleared airport with surrounding woodland.
2. **Road cleanliness:** N/A — no runway/road surface visible.
3. **Road props:** None (no runway lights, signage, or apron props).
4. **Buildings & landmarks:** None (no terminal, hangar

## Batch: shot_10_hills_overview, shot_11_intro_crash_road, shot_12_intro_overview

**QA REVIEW — wave8_world_tour.mp4 (Enterprise County / Dealership Simulator)**
Reviewer scope: visible content only; no inferred off‑screen assets.

---

### shot_10_hills_overview
**Visible:** High aerial shot over a flat tan/brown ground plane. A light‑grey road grid runs through the centre with small dark building blocks placed along it. Trees are scattered loosely across the foreground and mid‑ground — a mix of green‑leafed and pale/bare specimens, with no continuous woodland mass. The horizon is a hard blue band (water/fog) meeting a cloudy sky. Despite the frame name, there are no visible hills; terrain is essentially flat.

1. **Tree & foliage density:** Sparse and scattered, not lush woodland. Several trees read as isolated/floating on the flat plane; no dense canopy clusters.
2. **Road cleanliness:** At this zoom the grid roads appear clear of trees/grass/debris; no obvious in‑road obstacles visible.
3. **Road props:** No traffic lights, signs, or roadside props are discernible at this altitude — props either absent or too small to confirm.
4. **Buildings & landmarks:** Generic dark blocks only; no Town Hall facade, clock, plaza, or Airport site identifiable.
5. **Lighting/framing/clipping:** Flat, hazy lighting; washed‑out contrast; hard horizon seam. Framing is acceptable but content is thin.

**Rating: 4/10**

---

### shot_11_intro_crash_road
**Visible:** Only a blue vertical gradient (sky/fog) with a thin cloudy sky band and a single horizon line at the top third. No road, no embankment, no vehicle, no crash scene is present.

1. **Tree & foliage density:** None visible.
2. **Road cleanliness:** No road visible to assess.
3. **Road props:** None visible.
4. **Buildings & landmarks:** None visible.
5. **Lighting/framing/clipping:** Camera appears mis‑aimed or clipped into empty sky/fog — the intended "crash road and embankment" is entirely missing.

**Rating: 1/10**

---

### shot_12_intro_overview
**Visible:** Same composition as shot_11 — blue gradient with a cloudy sky band and horizon line. No funeral set, no overview geometry, no landmarks.

1. **Tree & foliage density:** None visible.
2. **Road cleanliness:** No road visible.
3. **Road props:** None visible.
4. **Buildings & landmarks:** None visible (no funeral set present).
5. **Lighting/framing/clipping:** Empty‑frame defect; camera not pointed at intended content.

**Rating: 1/10**

---

### Actionable Defect List
- **shot_11_intro_crash_road:** Re‑aim/re‑position the cinematic camera; current

## Batch: P0_Marcus_front, P1_Liam_front, P2_Kenji_front, P3_Maya_front, P4_Hannah_front, P5_Lin_front

**QA Review – 6 Player Character Presets**

Below is an honest assessment against your four criteria. Note: all renders share a flat grey studio backdrop and a neutral A‑pose, which makes fit and silhouette easy to judge but hides back/side issues.

---

**P0_Marcus_front — 7/10**
- *Clothing fit:* Good. Hi‑vis jacket sits cleanly on the torso with no belly gap; trousers break correctly at the ankle with no excessive cuff flare; shoes meet the hem without clipping. Wrist cuffs align with the hands (no gap).
- *Hair/eye visibility:* Clear. Short crop, eyes fully visible.
- *Face/skin:* Acceptable. Slight stubble shading around the jaw reads okay; no obvious blotches, though the skin is a touch flat/matte.
- *Silhouette/identity:* Strong and distinct (blue hi‑vis work jacket + reflective bands + ID lanyard). Reads clearly as a "worker" archetype.
- *Defects:* Minor — facial features are low‑contrast; beard seam not visible but also not well defined.

**P1_Liam_front — 6/10**
- *Clothing fit:* Good. Jacket and trousers fit without gaps or clipping; ankle break is clean.
- *Hair/eye visibility:* Clear. Short blond crop, eyes unobstructed.
- *Face/skin:* **Weak point.** Skin is over‑exposed/washed‑out, giving a pale, slightly blotchy cast; facial features lack depth.
- *Silhouette/identity:* Distinct (brown checkered jacket + cream panels). Good outfit identity.
- *Defects:* Washed‑out complexion; checkered texture on the lower jacket is a little muddy at this resolution.

**P2_Kenji_front — 6/10**
- *Clothing fit:* Good. Cardigan/jacket drapes correctly; no belly gap, no wrist gap, trousers break neatly at the shoe.
- *Hair/eye visibility:* Clear. Short dark hair, eyes visible.
- *Face/skin:* Pale/washed like Liam; features are low‑contrast and a bit flat.
- *Silhouette/identity:* Distinct smart‑casual look (dark jacket over blue shirt). Reads well.
-
