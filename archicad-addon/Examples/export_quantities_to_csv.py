"""
Ejemplo: Exportar Cantidades a CSV
==================================
Este script exporta todas las cantidades del proyecto a archivos CSV
que pueden abrirse en Excel.

Archivos generados:
- resumen_edificio.csv
- cantidades_muros.csv
- cantidades_losas.csv
- cantidades_techos.csv
- cubicacion_materiales.csv

Uso:
    python export_quantities_to_csv.py
"""

import csv
import os
from datetime import datetime
from aclib import RunTapirCommand

def export_building_totals(output_dir):
    """Exporta el resumen del edificio a CSV"""
    result = RunTapirCommand("GetBuildingTotals", {"includeByFloor": True})
    if result is None:
        print("  Error al obtener resumen del edificio")
        return

    building = result.get("building", {})

    filepath = os.path.join(output_dir, "resumen_edificio.csv")
    with open(filepath, 'w', newline='', encoding='utf-8') as f:
        writer = csv.writer(f, delimiter=';')

        # Encabezado
        writer.writerow(["RESUMEN DEL EDIFICIO"])
        writer.writerow(["Generado:", datetime.now().strftime("%Y-%m-%d %H:%M:%S")])
        writer.writerow([])

        # Datos
        writer.writerow(["Elemento", "Cantidad", "Longitud (m)", "Area (m2)", "Volumen (m3)"])
        writer.writerow(["Muros", building.get('wallCount', 0),
                        f"{building.get('totalWallLength', 0):.2f}",
                        f"{building.get('totalWallArea', 0):.2f}",
                        f"{building.get('totalWallVolume', 0):.3f}"])
        writer.writerow(["Losas", building.get('slabCount', 0),
                        "-",
                        f"{building.get('totalSlabArea', 0):.2f}",
                        f"{building.get('totalSlabVolume', 0):.3f}"])
        writer.writerow(["Techos", building.get('roofCount', 0),
                        "-",
                        f"{building.get('totalRoofArea', 0):.2f}",
                        f"{building.get('totalRoofVolume', 0):.3f}"])
        writer.writerow(["Vigas", building.get('beamCount', 0),
                        f"{building.get('totalBeamLength', 0):.2f}",
                        "-",
                        f"{building.get('totalBeamVolume', 0):.3f}"])
        writer.writerow(["Columnas", building.get('columnCount', 0),
                        "-", "-",
                        f"{building.get('totalColumnVolume', 0):.3f}"])
        writer.writerow([])
        writer.writerow(["Puertas", building.get('doorsCount', 0)])
        writer.writerow(["Ventanas", building.get('windowsCount', 0)])
        writer.writerow(["Area Aberturas (m2)", f"{building.get('totalOpeningsArea', 0):.2f}"])
        writer.writerow([])
        writer.writerow(["TOTALES"])
        writer.writerow(["Area Bruta Construida (m2)", f"{building.get('grossFloorArea', 0):.2f}"])
        writer.writerow(["Volumen Total (m3)", f"{building.get('totalVolume', 0):.3f}"])

        # Por piso
        byFloor = result.get("byFloor", [])
        if byFloor:
            writer.writerow([])
            writer.writerow(["DESGLOSE POR PISO"])
            writer.writerow(["Piso", "Area Muros (m2)", "Area Losas (m2)", "Area Zonas (m2)", "Elementos"])
            for floor in byFloor:
                writer.writerow([
                    floor.get("floorName", f"Piso {floor.get('floorIndex', '?')}"),
                    f"{floor.get('wallArea', 0):.2f}",
                    f"{floor.get('slabArea', 0):.2f}",
                    f"{floor.get('zoneArea', 0):.2f}",
                    floor.get("elementCount", 0)
                ])

    print(f"  Guardado: {filepath}")

def export_wall_quantities(output_dir):
    """Exporta cantidades de muros a CSV"""
    result = RunTapirCommand("GetWallQuantities", {})
    if result is None:
        print("  Error al obtener cantidades de muros")
        return

    walls = result.get("wallQuantities", [])
    totals = result.get("totals", {})

    filepath = os.path.join(output_dir, "cantidades_muros.csv")
    with open(filepath, 'w', newline='', encoding='utf-8') as f:
        writer = csv.writer(f, delimiter=';')

        writer.writerow(["CANTIDADES DE MUROS"])
        writer.writerow(["Generado:", datetime.now().strftime("%Y-%m-%d %H:%M:%S")])
        writer.writerow([])

        # Encabezado
        writer.writerow(["#", "GUID", "Piso", "Largo (m)", "Alto (m)", "Espesor (m)",
                        "Area Bruta (m2)", "Area Neta (m2)", "Area Aberturas (m2)",
                        "Volumen (m3)", "Puertas", "Ventanas"])

        for i, wall in enumerate(walls, 1):
            elemId = wall.get("elementId", {}).get("guid", "")
            writer.writerow([
                i,
                elemId,
                wall.get("floorIndex", 0),
                f"{wall.get('length', 0):.3f}",
                f"{wall.get('height', 0):.3f}",
                f"{wall.get('thickness', 0):.3f}",
                f"{wall.get('grossSideArea', 0):.3f}",
                f"{wall.get('netSideArea', 0):.3f}",
                f"{wall.get('openingsArea', 0):.3f}",
                f"{wall.get('netVolume', 0):.4f}",
                wall.get("doorsCount", 0),
                wall.get("windowsCount", 0)
            ])

        writer.writerow([])
        writer.writerow(["TOTALES"])
        writer.writerow(["Longitud Total (m)", f"{totals.get('totalLength', 0):.2f}"])
        writer.writerow(["Area Bruta Total (m2)", f"{totals.get('totalGrossArea', 0):.2f}"])
        writer.writerow(["Area Neta Total (m2)", f"{totals.get('totalNetArea', 0):.2f}"])
        writer.writerow(["Volumen Total (m3)", f"{totals.get('totalVolume', 0):.3f}"])
        writer.writerow(["Total Muros", totals.get('wallCount', 0)])
        writer.writerow(["Total Puertas", totals.get('doorsCount', 0)])
        writer.writerow(["Total Ventanas", totals.get('windowsCount', 0)])

    print(f"  Guardado: {filepath}")

def export_slab_quantities(output_dir):
    """Exporta cantidades de losas a CSV"""
    result = RunTapirCommand("GetSlabQuantities", {})
    if result is None:
        print("  Error al obtener cantidades de losas")
        return

    slabs = result.get("slabQuantities", [])
    totals = result.get("totals", {})

    filepath = os.path.join(output_dir, "cantidades_losas.csv")
    with open(filepath, 'w', newline='', encoding='utf-8') as f:
        writer = csv.writer(f, delimiter=';')

        writer.writerow(["CANTIDADES DE LOSAS"])
        writer.writerow(["Generado:", datetime.now().strftime("%Y-%m-%d %H:%M:%S")])
        writer.writerow([])

        writer.writerow(["#", "GUID", "Piso", "Area Superior (m2)", "Espesor (m)",
                        "Perimetro (m)", "Volumen (m3)", "Material"])

        for i, slab in enumerate(slabs, 1):
            elemId = slab.get("elementId", {}).get("guid", "")
            material = slab.get("coreMaterial", slab.get("compositeName", "-"))
            writer.writerow([
                i,
                elemId,
                slab.get("floorIndex", 0),
                f"{slab.get('topSurfaceArea', 0):.3f}",
                f"{slab.get('thickness', 0):.3f}",
                f"{slab.get('perimeter', 0):.3f}",
                f"{slab.get('volume', 0):.4f}",
                material
            ])

        writer.writerow([])
        writer.writerow(["TOTALES"])
        writer.writerow(["Area Total (m2)", f"{totals.get('totalTopArea', 0):.2f}"])
        writer.writerow(["Volumen Total (m3)", f"{totals.get('totalVolume', 0):.3f}"])
        writer.writerow(["Perimetro Total (m)", f"{totals.get('totalPerimeter', 0):.2f}"])
        writer.writerow(["Total Losas", totals.get('slabCount', 0)])

    print(f"  Guardado: {filepath}")

def export_roof_quantities(output_dir):
    """Exporta cantidades de techos a CSV"""
    result = RunTapirCommand("GetRoofQuantities", {})
    if result is None:
        print("  Error al obtener cantidades de techos")
        return

    roofs = result.get("roofQuantities", [])
    totals = result.get("totals", {})

    filepath = os.path.join(output_dir, "cantidades_techos.csv")
    with open(filepath, 'w', newline='', encoding='utf-8') as f:
        writer = csv.writer(f, delimiter=';')

        writer.writerow(["CANTIDADES DE TECHOS"])
        writer.writerow(["Generado:", datetime.now().strftime("%Y-%m-%d %H:%M:%S")])
        writer.writerow([])

        writer.writerow(["#", "GUID", "Tipo", "Area Superficie (m2)", "Area Proyectada (m2)",
                        "Pendiente (grados)", "Espesor (m)", "Volumen (m3)"])

        for i, roof in enumerate(roofs, 1):
            elemId = roof.get("elementId", {}).get("guid", "")
            writer.writerow([
                i,
                elemId,
                roof.get("roofType", "-"),
                f"{roof.get('surfaceArea', 0):.3f}",
                f"{roof.get('projectedArea', 0):.3f}",
                f"{roof.get('slope', 0):.1f}",
                f"{roof.get('thickness', 0):.3f}",
                f"{roof.get('volume', 0):.4f}"
            ])

        writer.writerow([])
        writer.writerow(["TOTALES"])
        writer.writerow(["Area Superficie Total (m2)", f"{totals.get('totalSurfaceArea', 0):.2f}"])
        writer.writerow(["Area Proyectada Total (m2)", f"{totals.get('totalProjectedArea', 0):.2f}"])
        writer.writerow(["Volumen Total (m3)", f"{totals.get('totalVolume', 0):.3f}"])
        writer.writerow(["Total Techos", totals.get('roofCount', 0)])

    print(f"  Guardado: {filepath}")

def export_material_takeoff(output_dir):
    """Exporta cubicacion de materiales a CSV"""
    result = RunTapirCommand("GetMaterialTakeoff", {})
    if result is None:
        print("  Error al obtener cubicacion de materiales")
        return

    materials = result.get("materials", [])
    summary = result.get("summary", {})

    # Ordenar por volumen
    materials_sorted = sorted(materials, key=lambda x: x.get("volume", 0), reverse=True)

    filepath = os.path.join(output_dir, "cubicacion_materiales.csv")
    with open(filepath, 'w', newline='', encoding='utf-8') as f:
        writer = csv.writer(f, delimiter=';')

        writer.writerow(["CUBICACION DE MATERIALES"])
        writer.writerow(["Generado:", datetime.now().strftime("%Y-%m-%d %H:%M:%S")])
        writer.writerow([])

        writer.writerow(["#", "Material", "Volumen (m3)", "Area (m2)", "Elementos", "Tipos de Elemento"])

        for i, mat in enumerate(materials_sorted, 1):
            types = ", ".join(mat.get("elementTypes", []))
            writer.writerow([
                i,
                mat.get("name", "Desconocido"),
                f"{mat.get('volume', 0):.4f}",
                f"{mat.get('area', 0):.3f}",
                mat.get("elementCount", 0),
                types
            ])

        writer.writerow([])
        writer.writerow(["TOTALES"])
        writer.writerow(["Volumen Total (m3)", f"{summary.get('totalVolume', 0):.3f}"])
        writer.writerow(["Area Total (m2)", f"{summary.get('totalArea', 0):.2f}"])
        writer.writerow(["Materiales Diferentes", summary.get('materialCount', 0)])
        writer.writerow(["Total Elementos", summary.get('elementCount', 0)])

    print(f"  Guardado: {filepath}")

def main():
    print("=" * 60)
    print("EXPORTAR CANTIDADES A CSV")
    print("=" * 60)

    # Crear directorio de salida
    output_dir = os.path.join(os.path.dirname(__file__), "cantidades_export")
    os.makedirs(output_dir, exist_ok=True)

    print(f"\nDirectorio de salida: {output_dir}\n")
    print("Exportando archivos...")

    export_building_totals(output_dir)
    export_wall_quantities(output_dir)
    export_slab_quantities(output_dir)
    export_roof_quantities(output_dir)
    export_material_takeoff(output_dir)

    print("\n" + "=" * 60)
    print("EXPORTACION COMPLETADA")
    print("=" * 60)
    print(f"\nLos archivos CSV estan en: {output_dir}")
    print("Puede abrir estos archivos con Excel.")

if __name__ == "__main__":
    main()
