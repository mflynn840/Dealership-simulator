# Enterprise County

A persistent, multiplayer economic sandbox built in Unreal Engine 5.9.

## Overview

Enterprise County is a first/third-person cooperative persistent economic sandbox where players can live, work, drive, build businesses, and interact with a simulated county economy. The game features a detailed simulation of economics, law enforcement, healthcare, construction, and vehicle operations.

## Features

### Core Gameplay
- **Persistent World**: 5km x 5km county with grid-based road network
- **First/Third Person**: Seamless camera switching (V key)
- **Character Customization**: Body shapes, faces, hairstyles, clothing
- **Vehicle System**: Full driving physics, fuel, damage, dealerships
- **Economy**: Banking, markets, property, construction, businesses
- **Law Enforcement**: Police dispatch, crimes, courts, prisons
- **Healthcare**: Injuries, hospitals, death/respawn, morgue
- **Construction**: Modular building system with utilities
- **NPC Simulation**: 100+ NPCs with daily routines and jobs

### Technical Architecture
- **Pure C++ Simulation Core** (`CountySimCore`): Deterministic economy, banking, construction
- **UE Gameplay Modules**: `TP_ThirdPerson`, `TP_VehicleAdv` for presentation
- **Server Authority**: All authoritative state on server, clients are thin
- **JSON Persistence**: Atomic file-backed save/load with `JsonWorldStore`
- **UE 5.9**: Chaos Vehicles, Enhanced Input, StateTree, ControlRig

## Quick Start

### Prerequisites
- Unreal Engine 5.9
- Visual Studio 2022 / VS Code
- Windows 10/11 or Linux (WSL2)
- nlohmann-json3-dev (for JSON persistence)

### Building
```bash
# Linux (WSL2) - Core tests only
./Scripts/test_cpp_core.sh

# Windows - Full editor build
powershell.exe -File Scripts/package_windows.ps1 -Configuration Shipping
```

### Running
```bash
# Launch editor
UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe EnterpriseCounty.uproject

# Run packaged game
EnterpriseCounty.exe -log -windowed -ResX=1920 -ResY=1080
```

## Project Structure

```
Source/
├── CountySimCore/          # Pure C++ simulation (no UE deps)
│   ├── Public/             # Types, Contracts, Bank, WorldStore
│   └── Private/            # Implementation
├── CountyGameplayContracts/ # UE-reflected contracts
├── CountySimUI/            # UI widgets and subsystems
├── TP_ThirdPerson/         # Character, combat, NPC, UI
│   ├── Character/
│   ├── Combat/
│   ├── NPC/
│   └── Tutorial/
└── TP_VehicleAdv/          # Vehicle system, tutorial
    ├── County/
    ├── Tutorial/
    └── Tests/

Config/
├── DefaultEngine.ini
├── DefaultGame.ini
└── CountyWorld/            # Data-driven configs
    ├── county_roads_v2.json
    ├── vehicle_definitions.json
    ├── combat_definitions.json
    ├── economy_definitions.json
    └── ...

Content/
├── County/
│   ├── Maps/
│   ├── Heightmaps/
│   ├── Blueprints/
│   └── Tutorial/
└── ThirdPerson/
    └── Blueprints/
```

## Key Systems

### Economy (`CountySimCore`)
- **Bank**: Wallets, transfers, opening balance, idempotent commands
- **Market**: Listings, quotes, tax, contracts
- **Property**: Parcels, deeds, leases, construction
- **Construction**: Modules (foundation, floor, wall, door, roof), bills, placement validation

### Vehicles (`TP_VehicleAdv`)
- **Driving**: Chaos Vehicles physics, gears, fuel, damage
- **Seating**: IK-based occupant animation, entry/exit
- **Fuel**: Pumps, payment, vehicle tanks
- **Dealership**: Showroom, test drives, financing

### Law Enforcement
- **Crimes**: Infractions → felonies with fines/jail
- **Dispatch**: Incident → nearest vehicle → pursuit → arrest
- **Courts**: Arrest → booking → trial → sentencing → prison
- **Prisons**: Min/med/max security, work release, parole

### Medical
- **Injuries**: Bleeding, fractures, concussions
- **Treatment**: Bandages, medkits, surgery, hospital stay
- **Death**: Respawn options (hospital/home/morgue), estate system

### Persistence
- **JsonWorldStore**: Atomic JSON file commits
- **Snapshots**: Wallets, parcels, modules, journal
- **Replay**: `apply_replay_entry` for crash recovery

## Development

### Running Tests
```bash
# C++ core tests
./Scripts/test_cpp_core.sh

# Python tests
python3 -m unittest discover -s Scripts -p 'test_*.py'

# UE Automation Tests (in editor)
Automation.RunTests CountyTutorialGuideTests
```

### Adding Content
1. Define data in `Config/CountyWorld/*.json`
2. Create Blueprint assets in `Content/County/`
3. Implement C++ logic in appropriate module
4. Add automation tests
5. Update documentation

## Asset Pipeline

### Fab Integration
- Downloaded packages tracked in `Config/CountyWorld/fab_asset_catalog.json`
- Licenses tracked in `Content/ThirdPartyNotices/Fab/`
- Retargeting to Quinn skeleton via `IKR_Quinn` / `RTG_CountyHumanFromQuinn`

### Map Pipeline
1. Terrain: `county_world_terrain.py` → R16 heightmaps
2. Roads: `county_roads_v2.json` → `county_world_roads.py` → surface pieces
3. Foliage: PCG graphs for procedural placement

## Testing

### Test Categories
- **Unit**: C++ core (`CountySimCoreTests`), Python scripts
- **Automation**: UE functional tests (`CountyTutorialGuideTests`)
- **Integration**: Save/load, multiplayer, economy simulation
- **Visual**: Screenshot comparison, performance profiling

### Quality Gates
- All unit tests pass
- Automation tests pass
- Static analysis: <10 warnings
- Performance: 60fps @ 1080p, <4GB RAM
- Visual regression: <1% pixel difference

## Deployment

### Build Pipeline
1. **Validate**: CMake, static analysis
2. **Build**: Compile modules, shaders
3. **Test**: Unit + automation
3. **Cook**: Win64 + Linux
4. **Package**: Stage, archive, sign
5. **Deploy**: Artifact repo, version manifest

### Platforms
- **Windows**: Win64 Shipping (primary)
- **Linux**: Dedicated server (Development)
- **Future**: Mac (Metal), Consoles

## Documentation

- `Docs/plan/`: Design specifications
- `Docs/plan/Enterprise_County_GDD_v0.2.md`: Master GDD
- `Docs/plan/README.md`: Design pack index
- `Docs/engineering/`: Technical references
- `Config/CountyWorld/`: Data-driven configs

## License

Proprietary - Enterprise County Project. Third-party assets per their respective licenses (tracked in `Content/ThirdPartyNotices/`).

---

*Enterprise County v0.3.0 - "A living county where every choice matters"*
