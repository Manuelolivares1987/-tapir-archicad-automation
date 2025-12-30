"""
Ejemplo: Cubicacion de Materiales
=================================
Este script obtiene las cantidades de materiales del proyecto,
agrupadas por material de construccion.

Ideal para:
- Presupuestos
- Pedidos de materiales
- Analisis de costos

Uso:
    python get_material_takeoff.py
"""

from aclib import RunTapirCommand, JsonDumpDictionary

def main():
    print("=" * 70)
    print("CUBICACION DE MATERIALES")
    print("=" * 70)

    # Obtener cubicacion de todos los elementos estructurales
    result = RunTapirCommand("GetMaterialTakeoff", {
        "elementTypes": ["Wall", "Slab", "Roof", "Beam", "Column"]
    })

    if result is None:
        print("Error: No se pudo conectar con Archicad")
        return

    materials = result.get("materials", [])
    summary = result.get("summary", {})

    if not materials:
        print("No se encontraron materiales en el proyecto.")
        return

    print(f"\nSe encontraron {len(materials)} materiales diferentes.\n")

    # Ordenar por volumen (mayor a menor)
    materials_sorted = sorted(materials, key=lambda x: x.get("volume", 0), reverse=True)

    # Encabezado de tabla
    print("-" * 85)
    print(f"{'Material':<40} | {'Volumen(m3)':>12} | {'Area(m2)':>12} | {'Elementos':>10}")
    print("-" * 85)

    # Mostrar cada material
    for mat in materials_sorted:
        name = mat.get("name", "Desconocido")
        volume = mat.get("volume", 0)
        area = mat.get("area", 0)
        count = mat.get("elementCount", 0)

        # Truncar nombre si es muy largo
        if len(name) > 38:
            name = name[:35] + "..."

        print(f"{name:<40} | {volume:>12.3f} | {area:>12.2f} | {count:>10}")

    # Totales
    print("-" * 85)
    print(f"\n{'RESUMEN':>20}")
    print(f"  Volumen total:              {summary.get('totalVolume', 0):>12.3f} m3")
    print(f"  Area total:                 {summary.get('totalArea', 0):>12.2f} m2")
    print(f"  Cantidad de materiales:     {summary.get('materialCount', 0):>12}")
    print(f"  Total de elementos:         {summary.get('elementCount', 0):>12}")

if __name__ == "__main__":
    main()
