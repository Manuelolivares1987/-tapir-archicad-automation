# Instrucciones de Compilacion - Tapir Archicad Automation

## Requisitos

### Add-On de Archicad (C++)
- Visual Studio 2026 con toolset v142
- CMake 3.17+
- Ninja build system

### Plugin de Grasshopper (C#)
- .NET SDK 7.0+ (descargar de https://dotnet.microsoft.com/download/dotnet/7.0)

---

## Compilacion del Add-On de Archicad

### Opcion 1: Usar Developer Command Prompt

1. Abre **"Developer Command Prompt for VS 2026"** desde el menu Inicio
2. Ejecuta:
   ```batch
   cd "C:\Users\Manuel Olivares\tapir-build\tapir-archicad-automation\archicad-addon\Build"
   ninja
   ```

### Opcion 2: Usar el script de compilacion

1. Abre **"Developer Command Prompt for VS 2026"**
2. Ejecuta:
   ```batch
   cd "C:\Users\Manuel Olivares\tapir-build\tapir-archicad-automation\archicad-addon"
   rebuild_addon.bat
   ```

### Archivo de salida
- `archicad-addon\Build\TapirAddOn_AC28_Win.apx`

### Instalacion en Archicad
Copia el archivo `.apx` a:
```
C:\Program Files\Graphisoft\Archicad 28\Add-Ons
```

---

## Compilacion del Plugin de Grasshopper

### Desde cualquier terminal:
```batch
cd "C:\Users\Manuel Olivares\tapir-build\tapir-archicad-automation\grasshopper-plugin"
dotnet build TapirGrasshopperPlugin.sln --configuration Release
```

### Archivo de salida
- `grasshopper-plugin\TapirGrasshopperPlugin\bin\Release\net48\TapirGrasshopperPlugin.gha`

### Instalacion en Grasshopper
Copia el archivo `.gha` a:
```
%APPDATA%\Grasshopper\Libraries
```

---

## Nuevos Comandos Implementados

### Creacion de Elementos
- `CreateDoors` - Crear puertas en muros
- `CreateWindows` - Crear ventanas en muros
- `CreateRoofs` - Crear techos (planos y multi-plano)
- `CreateBeams` - Crear vigas/cerchas
- `CreateShells` - Crear elementos tipo shell (hojalateria)

### Extraccion de Cantidades
- `GetBuildingTotals` - Resumen total del edificio
- `GetWallQuantities` - Cantidades detalladas de muros
- `GetSlabQuantities` - Cantidades de losas
- `GetRoofQuantities` - Cantidades de techos
- `GetMaterialTakeoff` - Cubicacion de materiales
- `GetElementQuantities` - Cantidades genericas por elemento

---

## Uso de Scripts Python

Los scripts de ejemplo estan en `archicad-addon\Examples\`:

```bash
cd archicad-addon\Examples
python get_building_quantities.py      # Resumen del edificio
python get_wall_quantities_detailed.py # Cantidades de muros
python get_material_takeoff.py         # Cubicacion de materiales
python export_quantities_to_csv.py     # Exportar a CSV para Excel
```
