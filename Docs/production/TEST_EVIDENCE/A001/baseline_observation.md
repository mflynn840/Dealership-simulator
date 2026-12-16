# A001 Baseline Evidence — Editor Map State Observation

Date: 2026-12-16T01:26Z (observed via Windows Unreal MCP bridge, loopback relay)
WSL revision: 23bbe2531e9ef1f3fff1922189795568f3574755 (main, 35 uncommitted files preserved)

## Observations (A001.01–A001.10 partial)

1. **Editor session live**: MCP bridge responded; toolsets enumerated
   (EditorAppToolset, LevelToolset, LogSubsystem, ActorToolset, etc.).
2. **PIE was active** at observation time: `IsPIERunning` = true. Live
   `LogTP_VehicleAdv` telemetry showed `CountyCargoVanPawn` stationary,
   engine 1200/4200 RPM, grounded 4/4 — gameplay systems running.
3. **Loaded level** (after StopPIE): `/Game/County/Maps/Lvl_CountyDrivingSandbox`
   — matches `EditorStartupMap` in `Config/DefaultEngine.ini`.
4. **Scene populated** (GetVisibleActors, 32 actors): Landscape + 9
   LandscapeStreamingProxies (World Partition active), SkyLight,
   PostProcessVolume, PlayerStart ×4, BP_ThirdPersonCharacter,
   BP_CountyStarterCar, CountyCargoVanPawn, CountyTrainingRange,
   WorldPartitionMiniMap, RuntimeVirtualTextureVolume, NavMesh
   (AbstractNavData-Default), BuoyancyManager, WorldDataLayers.
5. **Startup warnings visible** in Message Log: County Bank and County
   Dispatch subsystems report initialization warnings (captured in
   editor screenshot; full log text to be extracted in A001.07 cold-launch pass).
6. **Map asset integrity**: `Lvl_CountyDrivingSandbox.umap` (12,960 bytes)
   contains WorldPartition, __ExternalActors__, and BP_CountySandboxGameMode
   references; external actors directory `Content/__ExternalActors__/County/` exists.
7. **Config**: `EditorStartupMap=/Game/County/Maps/Lvl_CountyDrivingSandbox`,
   `GlobalDefaultGameMode=/Game/County/Blueprints/BP_CountySandboxGameMode`.

## Preliminary classification (A001.08, provisional)

The currently-connected Windows Editor session loads the configured map with a
populated World Partition scene. The user-reported "No scene loaded" failure is
NOT reproducible in this session. Either (a) it was fixed by recent uncommitted
work, (b) it occurs only on cold launch from the canonical Windows project path,
or (c) the Windows copy drifts from WSL revision. **A001.07 cold-launch
verification is required before any completion claim.**

## Open items

- Windows project-copy path/revision verification (A001.02) — needs owner-confirmed
  Windows project path or discovery via MCP.
- Three cold-launch passes with startup video/frames (A001.07, A001.21–A001.25).
- Bank/Dispatch subsystem warning root-cause extraction (feeds A004, A013).
