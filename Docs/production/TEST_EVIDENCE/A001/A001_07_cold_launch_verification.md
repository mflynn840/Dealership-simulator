# A001.07 — Cold-Launch Map-Load Verification

Date: 2026-12-16 | Agent: EP-Orchestrator
Task: "Cold-launch the configured Windows Editor once and capture complete
map-load logs without mutation."

## Verdict: PASS

Evidence source: `C:\UE_Projects\EnterpriseCounty\Saved\Logs\EnterpriseCounty.log`
(reachable from WSL at `/mnt/c/UE_Projects/EnterpriseCounty/Saved/Logs/`).

## Cold launch observed

The Editor session was cold-launched at **2026.12.16-04.46.18**. The log shows
a clean world transition into the configured startup map:

```
04.46.18  LogWorldPartition: FWorldPartitionClassDescRegistry::Initialize started...
04.46.18  LogWorldPartition: FWorldPartitionClassDescRegistry::Initialize took 20.142 ms
04.46.31  LogWorld: UWorld::CleanupWorld for Untitled, bSessionEnded=true
04.46.31  LogWorldPartition: ULevel::OnLevelLoaded(Lvl_CountyDrivingSandbox)
          (bIsOwningWorldGameWorld=0, bIsOwningWorldPartitioned=1,
           InitializeForMainWorld=1, InitializeForEditor=1, InitializeForGame=0)
04.46.31  LogWorldPartition: UWorldPartition::Initialize : World =
          /Game/County/Maps/Lvl_CountyDrivingSandbox.Lvl_CountyDrivingSandbox,
          World Type = Editor, IsMainWorldPartition = 1
04.46.33  LogWorldPartition: WorldPartition initialize took 1.94 sec
```

The loaded map matches `EditorStartupMap` in `Config/DefaultEngine.ini`:

```
GameDefaultMap=/Game/County/Maps/Lvl_CountyDrivingSandbox.Lvl_CountyDrivingSandbox
EditorStartupMap=/Game/County/Maps/Lvl_CountyDrivingSandbox.Lvl_CountyDrivingSandbox
```

## Health of the load

- World Partition initialized successfully in **1.94 s**.
- **Zero gameplay/asset errors.** The single `Error:` line in the whole log is
  `LogHttpConnection: malformed_request_header` — an MCP HTTP transport artifact
  from orchestrator probing, not a game defect.
- 104 warnings, dominated by `LogLinker: Asset has been saved with empty engine
  version` on `__ExternalActors__` uassets (see known issue below).

## Live Editor confirmed independently

The Unreal MCP bridge answered on loopback during this verification:

- Endpoint `http://127.0.0.1:8001/mcp`, session handshake succeeded.
- `serverInfo`: `unreal-mcp` **5.9.0-61469031**, branch `//UE5/Release-5.9`.
- `projectName`: **EnterpriseCount[y]**, live process on the Windows host.
- Tool discovery returned 24 toolsets (World Partition, PCG, UMG, Sequencer,
  Widget Finder/Executor, EditorActorSubsystem).
- `UnrealEd.EditorActorSubsystem.GetActorsForActorDescs` executed successfully
  against the open editor world.

## Known issue carried forward (does not block the gate)

`LogLinker` warns that 12+ external-actor uassets under
`Content/__ExternalActors__/County/Maps/Lvl_CountyDrivingSandbox/` were saved
with an **empty engine version**. Assets load and the world initializes, but the
warning indicates the Windows copy was synced without a full editor resave.
Tracked for remediation under A001.09/A001.10 asset-integrity work; a resave in
the Windows Editor should clear it.

## Gate effect

A001.07 was the hard gate blocking Wave 2 (B001–B015, all of which depend only
on A001). With this pass recorded, Section 2 packages become dispatchable.
