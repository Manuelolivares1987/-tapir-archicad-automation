"""
Ejemplo: Obtener Cantidades del Edificio
========================================
Este script obtiene un resumen completo de las cantidades BIM del proyecto.

Requisitos:
- Tener Archicad abierto con un proyecto
- Tener el Add-On Tapir instalado y cargado

Uso:
    python get_building_quantities.py
"""

from aclib import RunTapirCommand, JsonDumpDictionary

def main():
    print("=" * 60)
    print("RESUMEN DE CANTIDADES DEL EDIFICIO")
    print("=" * 60)

    # Obtener resumen total del edificio
    result = RunTapirCommand("GetBuildingTotals", {
        "includeByFloor": True
    })

    if result is None:
        print("Error: No se pudo conectar con Archicad o el Add-On Tapir")
        return

    building = result.get("building", {})

    # Mostrar cantidades de muros
    print("\n--- MUROS ---")
    print(f"  Cantidad de muros:     {building.get('wallCount', 0)}")
    print(f"  Longitud total:        {building.get('totalWallLength', 0):.2f} m")
    print(f"  Area total:            {building.get('totalWallArea', 0):.2f} m2")
    print(f"  Volumen total:         {building.get('totalWallVolume', 0):.2f} m3")

    # Mostrar cantidades de losas
    print("\n--- LOSAS ---")
    print(f"  Cantidad de losas:     {building.get('slabCount', 0)}")
    print(f"  Area total:            {building.get('totalSlabArea', 0):.2f} m2")
    print(f"  Volumen total:         {building.get('totalSlabVolume', 0):.2f} m3")

    # Mostrar cantidades de techos
    print("\n--- TECHOS ---")
    print(f"  Cantidad de techos:    {building.get('roofCount', 0)}")
    print(f"  Area total:            {building.get('totalRoofArea', 0):.2f} m2")
    print(f"  Volumen total:         {building.get('totalRoofVolume', 0):.2f} m3")

    # Mostrar cantidades de vigas
    print("\n--- VIGAS ---")
    print(f"  Cantidad de vigas:     {building.get('beamCount', 0)}")
    print(f"  Longitud total:        {building.get('totalBeamLength', 0):.2f} m")
    print(f"  Volumen total:         {building.get('totalBeamVolume', 0):.2f} m3")

    # Mostrar cantidades de columnas
    print("\n--- COLUMNAS ---")
    print(f"  Cantidad de columnas:  {building.get('columnCount', 0)}")
    print(f"  Volumen total:         {building.get('totalColumnVolume', 0):.2f} m3")

    # Mostrar cantidades de zonas
    print("\n--- ZONAS ---")
    print(f"  Cantidad de zonas:     {building.get('zoneCount', 0)}")
    print(f"  Area total:            {building.get('totalZoneArea', 0):.2f} m2")

    # Mostrar aberturas
    print("\n--- ABERTURAS ---")
    print(f"  Cantidad de puertas:   {building.get('doorsCount', 0)}")
    print(f"  Cantidad de ventanas:  {building.get('windowsCount', 0)}")
    print(f"  Area total aberturas:  {building.get('totalOpeningsArea', 0):.2f} m2")

    # Totales
    print("\n" + "=" * 60)
    print("TOTALES DEL EDIFICIO")
    print("=" * 60)
    print(f"  Area bruta construida: {building.get('grossFloorArea', 0):.2f} m2")
    print(f"  Volumen total:         {building.get('totalVolume', 0):.2f} m3")

    # Desglose por piso
    byFloor = result.get("byFloor", [])
    if byFloor:
        print("\n" + "=" * 60)
        print("DESGLOSE POR PISO")
        print("=" * 60)
        for floor in byFloor:
            floorName = floor.get("floorName", f"Piso {floor.get('floorIndex', '?')}")
            print(f"\n  {floorName}:")
            print(f"    Area de muros:       {floor.get('wallArea', 0):.2f} m2")
            print(f"    Area de losas:       {floor.get('slabArea', 0):.2f} m2")
            print(f"    Area de zonas:       {floor.get('zoneArea', 0):.2f} m2")
            print(f"    Elementos:           {floor.get('elementCount', 0)}")

if __name__ == "__main__":
    main()
