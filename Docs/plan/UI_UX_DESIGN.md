---
noteId: "a1027bd6f5e011f1a30b47a8b5ed7f95"
tags: []

---

# UI, UX, controls and accessibility
v0.3 | Owns user-facing workflows and interaction feedback | Depends on all domains


> **Cross-cutting camera requirement:** The playable character must support switching at runtime between first-person and third-person views while on foot. This applies across all gameplay domains; vehicle camera modes are separate. See `PLAYER_LIFE_DESIGN.md` LIFE-02 for behavior and `TESTING_SPECIFICATION.md` LIFE-02 for acceptance checks.

> **Production architecture guardrail:** Assign behavior to the correct Unreal Gameplay Framework class and small, reusable Actor Components. Decouple with interfaces, delegates, and scoped subsystems; separate data from logic; organize assets by feature; keep Character and Level Blueprints small. Follow [CORE_ARCHITECTURE.md](CORE_ARCHITECTURE.md) and [TESTING_SPECIFICATION.md](TESTING_SPECIFICATION.md).

> **🎯 CC0 Asset Inventory**: Before authoring UI icons, check `outside_resources/cc0/ASSET_INVENTORY.md` for pre-integrated CC0 libraries. Note: CC0 UI icon sets not yet cataloged; plan to source from Kenney.nl (CC0) or generate via project tooling. Current CC0 libraries focus on 3D assets. UI icons for every starter item (CAT-02) need authoring or sourcing separately.

## UX-01 | Interface principles
First-person physical work is a choice and meaningful progression, not an excuse for menu friction. Common visual language: understated contemporary business software on terminals, physical signs/labels on machines, consistent contextual prompts, warm readable town palette. All prices, stock counts, costs and authority results from server read model; never show fake committed success. UMG/Common UI or supported equivalent; input abstraction supports keyboard/mouse and gamepad. Local UI state separate from durable business state. Every action with possible money/item loss shows quantity, cost, account, counterparty, policy/fees and confirmation where significant. Default confirmation for title transfers, loans, demolition, hires, fines, template bill >EC 250; low-cost repeat retail interactions streamlined. Invalid action gives reason and recovery option, not silent fail. Pending icon for async commit, disable duplicate action until receipt, retry same command ID after timeout; stale revision refresh and reconfirm if cost changed.

## UX-02 | Screen and navigation map
| Screen | Entry | Main panels / actions |
|---|---|---|
| Title / server browser | start | solo save, host LAN, direct connect, online list/invite, rule preview, version, ping, player count, mods/hash |
| Character wizard | first join | appearance, accessibility, starter path, spawn and tutorial |
| HUD | gameplay | health/stamina optional, crosshair/prompt, held item, task marker, interaction result; hide on cinematic capture |
| Phone | Tab | map, messages, market, job board, properties, personal wallet, active contracts, notices |
| Company terminal | authorized terminal/phone | summary, cash vs profit, orders, stock, staffing, machines, prices, sites, permits, upgrade and alerts |
| Inventory | I | source/destination, ownership, mass/volume, reservations, lot quality/expiry, transfer count |
| Build mode | B | ghost, categories, snap/rotate, BOM, templates, utility view, support errors, queue |
| Vehicle | seat / F | speed, fuel, condition, route, keys, cargo manifest when parked |
| Checkout / service | interaction | basket/booking, available stock/slot, unit price, taxes, total, accept/cancel |
| Agency terminal | active duty | dispatch, authorized cases, scope, evidence, permits, filing period, submit/review, appeal |
| Property | phone/terminal | deed/lease, price, rights, listing, escrow, maintenance and tenant privacy |
| Administration | explicit admin auth | policy, moderation, backups, health, logs, maintenance; no ordinary player access |

Phone is not omniscient: market views show public offers and last known stock, not other firms' private balances. NPC fallback interventions published as town notices with cause/cost, not private household info. Map reveals public roads/shops/available parcels and player's markers; no secret player tracking. Business dashboard distinguishes forecasts from actual ledger. Company roles filter action buttons and server still validates. Tutorials can be replayed without grant rewards. The conversational tutorial guide design lives in [tutorial/tutorial_guide_implementation.md](tutorial/tutorial_guide_implementation.md) with the canonical script in [tutorial/introductory_script.md](tutorial/introductory_script.md); replay and accessibility requirements there extend this section.

## UX-03 | Standard interaction workflow
1. Focus target; client trace and display name, allowed actions, visible state. 2. Select action; if cost/quantity, open modal with current quote and required inputs. 3. Submit typed command and show pending. 4. On accepted durable receipt update view and play animation/sound; if long work, show authoritative progress and cancellation policy. 5. On reject show localized reason, highlight relevant missing material/permission or changed quote. 6. On disconnect, show reconnect overlay, do not synthesize success; refresh authoritative state after reconnect.

Key defaults: WASD move; Shift sprint; Ctrl crouch; Space jump; E interact; I inventory; Tab phone; B build; R rotate in build / context-specific reload game action if enabled; Esc cancel/menu; numeric quick slots; V switches between first- and third-person on foot; C cycles cockpit/chase vehicle view; mouse/gamepad action and aim only when policy/equipment allows. Avoid conflicting bindings via contexts. Hold actions offer toggle alternative; all rebindable. UI navigation focus visible; gamepad must reach every critical control. Confirmation buttons distinct, safe default cancel, no deceptive dialogs. Screen readers/accessible text where engine platform support exists; captions and text for audio alerts, color-independent valid/invalid indicators, adjustable UI scale 80–150%, high contrast mode, camera shake/head bob off, motion blur off option, reduced flashes, subtitles speaker labels. Localization keys for all text, no concatenated grammar; currency/date formatting configurable. UI safe areas at 16:9, 21:9, 4:3 test sizes, 1080p minimum target.

The local Graphics settings panel exposes quality preset, render scale, VSync, and frame-rate limits of Unlimited, 30, 60, 75, 90, 120, 144, 165, 180, 200, and 240 FPS. Apply the FPS cap and VSync through `UGameUserSettings` so the user's local preferences persist. VSync is independent of the selected cap; when enabled, display refresh and platform behavior may limit the effective frame rate. A 240 FPS cap is a ceiling the game can request, not a performance guarantee. Keep these settings local presentation preferences and do not replicate them as gameplay state.

## UX-04 | Detailed role workflows
**New owner:** job/market board -> choose lease/lot -> cost estimator with working reserve -> template/empty -> material order -> build progress -> station inspection -> opening checklist -> first contract -> income report. If economy lacks starter demand, show jobs and alternate sectors, not guaranteed profit.
**Employee:** clock in at station -> task board -> accept lease -> map marker -> perform action -> completion/wage receipt -> next task or break. Manager sees assigned/pending only, no private personal wallet.
**Customer:** browse shelf or service board -> compare price/availability -> basket/reservation -> checkout -> receipt, optional feedback. NPC visible transactions use same queue. **Officer:** clock in -> assignment -> scope summary -> authorized interaction -> evidence references -> report -> independent review; subject sees notice/correction/appeal. **Criminal role:** opt-in notice -> fictional contract -> abstract task -> bounded outcome; no real instructional details. **Builder:** ghost/BOM -> missing materials order -> place -> status -> inspect. **Vehicle sale:** listing -> test drive optional -> quote -> title transfer -> keys/receipt. All flows work with NPC role counterpart and at least two players.

## UX-05 | Visual feedback and acceptance
Machine states visible lights, audio cue and contextual tooltip; no color-only status. Inventory quantities correspond to actual visible crate/shelf stock within presentation compression, label logical count. Cash/stock changes animate only after receipt, not optimistic duplication. Error codes mapped centrally. Notifications grouped, important events persistent inbox, optional quiet mode for repetitive success. UI metrics: common shop checkout ≤3 confirmations, first placement valid within 3 actions after selection, business daily tasks reachable within two navigation levels. Human test at least three first-time users: 10-minute tutorial and 30-minute session; measure completed task, errors, time, subjective feel. Automated screenshot at 1080p,1440p, ultrawide; keyboard/gamepad navigation, scaling, empty/error/loading states, reconnect, permission revocation, changed price, disabled actions; no clipped key labels or unreadable contrast. No declaring accessibility complete without real user review.
