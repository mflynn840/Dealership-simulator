---
noteId: "b1baad01f8e011f1b861c33cdc2f50c7"
tags: []

---

# Enterprise County — Product Decision Register

**Status:** Owner-approved direction captured 2026-12-15.  
**Precedence:** This register resolves the listed open decisions in the proposed GDD. It does not weaken the safety, authority, persistence, licensing, or platform constraints in `AGENTS.md`, `CORE_ARCHITECTURE.md`, `TESTING_SPECIFICATION.md`, or the engineering workflow.

## Locked Release Direction

| Decision | Approved direction | Planning consequence |
|---|---|---|
| Launch scope | `1.0` is the complete persistent county, all 19 required roles, solo play, LAN, and online-server extensibility. | A polished vertical slice is a dependency-ordered quality gate, never an excuse to stop before the full scope. |
| World | `5 km × 5 km` county: urban center, rural/farm regions, wilderness/roads, lake, and lakefront properties. | World Partition, streaming, navigation, physical detail, and visual-review budgets must cover the whole county. |
| Businesses | Every operating business is reachable, enterable, visitable, and visually/functionally supports its loop. | No menu-only substitute may close a role; interior, NPC, interaction, inventory, audio, and lighting coverage are required. |
| Feel priorities | Driving, shooting, construction, policing, NPC interaction, and high-quality animation. | Prioritize these systems in vertical-slice sequencing and use them as benchmark loops for all later content. |
| Visual target | Grounded detailed realism inspired by owner-provided references `GTA V`, `ROB RUN`, and `Far Cry 5`. | References establish quality intent only; never copy proprietary art, audio, characters, stories, code, maps, or brands. |
| Animation | Every visible action gets purposeful, quality-reviewed animation and matching feedback. | Use free Fab assets only after verification; create missing animations in Blender or from approved original performance work. |
| Voice | Fully voiced AI NPC dialogue using free/self-hostable models only. | Benchmark quality, record license/consent, retain authored text/subtitles, and ship offline fallback; no paid service may become required runtime infrastructure. |
| Multiplayer | Initial target: 30 concurrent LAN players; design for online dedicated-server extension. | Server owns all authority; prove LAN first and document the distinct online service/security decision before public deployment. |
| Social rules | PvP default on. Characters can combine business, lawful, public-service, and unlawful game roles over time. | Do not impose permanent classes; validate consent, reputation, crime, prison, and recovery rules server-side. |
| Rating | Mature target. | Mature rating is not a waiver for real-world operational crime, clinical, harassment, privacy, consent, or platform-safety constraints. |
| Quality approval | Every player-facing system requires automated actual-input footage plus designated human art and audio verdicts. | An agent may prepare evidence and perform preliminary analysis, but cannot self-approve the human gate. |
| Delivery | No schedule-based early stop. | Agents continue autonomously through unblocked tasks; external review/owner decisions are documented blockers, not silent completion. |

## Decision Implementation Rules

1. The master execution order begins with `A001`: repair the Windows Editor `No scene loaded` failure and prove three cold launches.
2. A package may be reported only as **implemented**, **build-verified**, **tested**, **playtested**, **human-reviewed**, or **released** according to its actual evidence; never collapse these states.
3. The dashboard state export is an evidence and approval record, not a replacement for checked-in source, documentation, test code, or the Markdown checklist.
4. The action-to-animation, world-detail, mechanics-coverage, and voice-coverage registers are release inputs. Missing data is a hard quality failure, not an optional production note.
5. “Free” means no purchase, subscription, hidden runtime fee, or unverified redistribution obligation for the planned use. It does not mean license-free; every asset/model still requires a recorded review.
6. If a free Fab item does not satisfy quality, skeleton, material, optimization, or license requirements, reject it and create an original replacement rather than lowering the player-facing bar.
7. AI voice must use fictional or explicitly consenting identities. Never clone, imitate, or imply endorsement by a real unconsenting performer or public figure.

## Still-Requiring Concrete Owner Records

These are not scope ambiguities; they are operational details required before the dependent package can close.

| Record required | Owner must provide or approve | Blocking packages |
|---|---|---|
| Human reviewers | Named art reviewer, named audio reviewer, backup reviewers, approval channel, and response SLA. | All player-facing delivery and release packages. |
| Mature-content matrix | Rating-board target/regions, graphic-content thresholds, player-report policy, age-gating/store disclosure, and prohibited material. | Law, combat, medical, lifecycle, marketing, and platform packages. |
| Prison/death numbers | Exact real-time sentence ranges, appeal/recovery policy, inheritance limits, offline protection, and anti-grief limits. | Law/lifecycle implementation and balancing. |
| Quality hardware matrix | Test machines, monitors, controller set, storage/network assumptions, and acceptable quality presets. | Performance, packaging, and release packages. |
| AI model shortlist | Candidate free/self-hostable models, commercial-use evidence, hardware requirements, voice-identity source, privacy posture, and fallback plan. | Voice benchmark and runtime integration. |
| Evidence storage | Durable video/archive location, retention period, access control, reviewer permissions, and disaster-recovery owner. | All gameplay evidence and release review. |

## Change Control

Changing a locked decision requires an owner-approved entry with rationale, affected requirements/packages, migration plan, regression plan, asset/license impact, save/network compatibility impact, rollback plan, and revised acceptance evidence. Update this register, the master checklist, the governing plan document, architecture decisions, and dashboard metadata in the same change.

## CC0 Asset Integration Decision

**Date**: 2026-12-16  
**Decision**: Integrate pre-curated CC0 (public domain) asset libraries via git submodules in `outside_resources/cc0/` for buildings, vehicles, characters, equipment, props, foliage, roads, and textures.  
**Rationale**: Accelerates M0-M5 vertical slice by providing 900+ architectural elements, modular building kits, 300 rigged avatars, 50+ furniture/props, industrial equipment, foliage, modular roads, and PBR texture tooling — all CC0 licensed (no attribution required).  
**Sources**:
- `buildings/base_meshes` — M3-org/base-meshes (900+ GLB architectural elements)
- `buildings/retro3d` — M3-org/retro3d-assets (modular buildings, vehicles, furniture, industrial, nature, roads)
- `buildings/polygonal_mind` — PolygonalMind/initiative-opensource-release (urban transit, sci-fi modular, medieval, low-poly store)
- `characters/avatars` — madjin/100avatars (300 VRM+FBX avatars, compatible rig)
- `textures/lily_surface_scraper` — eliemichel/LilySurfaceScraper (Blender addon for ambientcg/Polyhaven CC0 materials)
- `tools/awesome_blender` — agmmnn/awesome-blender (Blender tooling reference)

**Inventory**: See `outside_resources/cc0/ASSET_INVENTORY.md` for full catalog with UE5 readiness assessment.  
**Audio Policy**: Do NOT pull CC0 sound libraries. Generate SFX/music via project's internal audio tooling (see ART_DIRECTION.md ART-05).  
**Integration Workflow**: Check inventory → validate license → convert to UE5 format (FBX/GLB → Static/Skeletal Mesh) → apply project conventions (cm scale, pivots, collision, LODs, Nanite) → record in DEPENDENCIES.md and asset manifest.
