"""
Ejemplo: Obtener Cantidades Detalladas de Muros
===============================================
Este script obtiene cantidades detalladas de todos los muros del proyecto,
incluyendo areas netas (descontando puertas y ventanas).

Uso:
    python get_wall_quantities_detailed.py
"""

from aclib import RunTapirCommand, JsonDumpDictionary

def main():
    print("=" * 70)
    print("CANTIDADES DETALLADAS DE MUROS")
    print("=" * 70)

    # Obtener cantidades de todos los muros
    result = RunTapirCommand("GetWallQuantities", {})

    if result is None:
        print("Error: No se pudo conectar con Archicad")
        return

    wallQuantities = result.get("wallQuantities", [])
    totals = result.get("totals", {})

    if not wallQuantities:
        print("No se encontraron muros en el proyecto.")
        return

    print(f"\nSe encontraron {len(wallQuantities)} muros.\n")

    # Encabezado de tabla
    print("-" * 110)
    print(f"{'#':>3} | {'Largo(m)':>10} | {'Alto(m)':>8} | {'Espesor(m)':>10} | "
          f"{'A.Bruta(m2)':>11} | {'A.Neta(m2)':>10} | {'Volumen(m3)':>11} | "
          f"{'Puertas':>7} | {'Ventanas':>8}")
    print("-" * 110)

    # Mostrar cada muro
    for i, wall in enumerate(wallQuantities, 1):
        length = wall.get("length", 0)
        height = wall.get("height", 0)
        thickness = wall.get("thickness", 0)
        grossArea = wall.get("grossSideArea", 0)
        netArea = wall.get("netSideArea", 0)
        volume = wall.get("netVolume", 0)
        doors = wall.get("doorsCount", 0)
        windows = wall.get("windowsCount", 0)

        print(f"{i:>3} | {length:>10.2f} | {height:>8.2f} | {thickness:>10.3f} | "
              f"{grossArea:>11.2f} | {netArea:>10.2f} | {volume:>11.3f} | "
              f"{doors:>7} | {windows:>8}")

    # Totales
    print("-" * 110)
    print(f"\n{'TOTALES':>20}")
    print(f"  Longitud total de muros:    {totals.get('totalLength', 0):>12.2f} m")
    print(f"  Area bruta total:           {totals.get('totalGrossArea', 0):>12.2f} m2")
    print(f"  Area neta total:            {totals.get('totalNetArea', 0):>12.2f} m2")
    print(f"  Area de aberturas:          {totals.get('totalOpeningsArea', 0):>12.2f} m2")
    print(f"  Volumen total:              {totals.get('totalVolume', 0):>12.3f} m3")
    print(f"  Total puertas:              {totals.get('doorsCount', 0):>12}")
    print(f"  Total ventanas:             {totals.get('windowsCount', 0):>12}")

if __name__ == "__main__":
    main()
