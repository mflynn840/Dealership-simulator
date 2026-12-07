---
noteId: "227ac590f1d711f18435fb84ebc98e6c"
tags: []

---

# Pine Ridge Motors — Progress Tracker

## Environment
- Unity Editor 6000.0.85f2 (Unity 6) installed via unity CLI.
- Project: URP blank template at repo root (Assets/, Packages/, ProjectSettings/).
- Packages: URP 17.0.4, Input System 1.20, uGUI 2.0, AI Navigation 2.0.15.

## Milestones
- [x] M0 Preproduction: environment + vertical slice spec (this repo, URP, Input System, JsonUtility saves, first-person + driving).
- [x] Create URP project + move into repo root.
- [ ] M1 Foundation: bootstrap services, player controller, clock, save/load, inventory spawn, interaction, drivable car, notifications.
- [ ] M2 Vertical slice: tiny dealership, 3 cars, customer state machine, full sale loop, day summary.
- [ ] M3 Management core: inventory lifecycle, lot slots, orders, computer UI, employees basics, economy, décor.
- [ ] M4 Employees & progression: hiring, payroll, tasks, XP/levels.
- [ ] M5 Content/world: more cars, map zones, weather, marketing, auctions.
- [ ] M6 Polish: tutorial, balance, audio/lighting, accessibility, QA.
- [ ] M7 Testing: Playwright regression (E2E on WebGL demo) + unit tests (pure game logic), CI-friendly scripts.
  - EditMode tests written: Result, DealDesk fit score + sale validation, EconomyManager market value, CustomerService, InventoryService, VehicleInstance (Assets/_Project/Tests/EditMode/, asmdef PineRidge.Tests.EditMode).
  - Playwright E2E scaffolding written: Tests/e2e/ (boot, movement, interaction specs; baseURL via DEMO_URL env) + Tests/run-e2e.sh.
  - Test execution pending: Unity Editor currently holds the project lock; run Tests/run-editmode-tests.sh after closing the Editor, or via Unity MCP run_tests. E2E runs against the served WebGL build via Tests/run-e2e.sh.
- [ ] Demo delivery: playable build + launch instructions.

## How to Play
_TBD until demo works._
