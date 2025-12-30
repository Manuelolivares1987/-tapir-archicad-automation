# Compilation Instructions - Tapir Archicad Automation

## Requirements

### Archicad Add-On (C++)
- Visual Studio 2022 with v142 toolset
- CMake 3.17+
- Ninja build system

### Grasshopper Plugin (C#)
- .NET SDK 7.0+ (download from https://dotnet.microsoft.com/download/dotnet/7.0)

---

## Compiling the Archicad Add-On

### Option 1: Use Developer Command Prompt

1. Open **"Developer Command Prompt for VS 2022"** from the Start menu
2. Run:
   ```batch
   cd "<your-tapir-archicad-automation-path>\archicad-addon\Build"
   ninja
   ```

### Option 2: Use the compilation script

1. Open **"Developer Command Prompt for VS 2022"**
2. Run:
   ```batch
   cd "<your-tapir-archicad-automation-path>\archicad-addon"
   rebuild_addon.bat
   ```

### Output file
- `archicad-addon\Build\TapirAddOn_AC28_Win.apx`

### Installation in Archicad
Copy the `.apx` file to:
```
C:\Program Files\Graphisoft\Archicad 28\Add-Ons
```

---

## Compiling the Grasshopper Plugin

### From any terminal:
```batch
cd "<your-tapir-archicad-automation-path>\grasshopper-plugin"
dotnet build TapirGrasshopperPlugin.sln --configuration Release
```

### Output file
- `grasshopper-plugin\TapirGrasshopperPlugin\bin\Release\net48\TapirGrasshopperPlugin.gha`

### Installation in Grasshopper
Copy the `.gha` file to:
```
%APPDATA%\Grasshopper\Libraries
```

---

## New Implemented Commands

### Element Creation
- `CreateDoors` - Create doors in walls
- `CreateWindows` - Create windows in walls
- `CreateRoofs` - Create roofs (single-plane and multi-plane)
- `CreateBeams` - Create beams/trusses
- `CreateShells` - Create shell type elements

### Quantity Extraction
- `GetBuildingTotals` - Total building summary
- `GetWallQuantities` - Detailed wall quantities
- `GetSlabQuantities` - Slab quantities
- `GetRoofQuantities` - Roof quantities
- `GetMaterialTakeoff` - Material takeoff
- `GetElementQuantities` - Generic quantities by element

---

## Using Python Scripts

Example scripts are in `archicad-addon\Examples\`:

```bash
cd archicad-addon\Examples
python get_building_quantities.py      # Building summary
python get_wall_quantities_detailed.py # Wall quantities
python get_material_takeoff.py         # Material takeoff
python export_quantities_to_csv.py     # Export quantities to CSV for Excel
```
