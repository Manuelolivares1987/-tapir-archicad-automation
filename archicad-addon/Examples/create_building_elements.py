"""
Example script to create walls, doors, and windows in ArchiCAD using the Tapir Add-On API.

Requirements:
1. ArchiCAD 28 must be running with a project open
2. The Tapir Add-On must be loaded

Usage:
    python create_building_elements.py
"""

import aclib

print("=" * 60)
print("Tapir ArchiCAD Automation - Create Building Elements")
print("=" * 60)

# ============================================================================
# Step 1: Create Walls (a simple rectangular room)
# ============================================================================

print("\n[1] Creating walls...")

# Define a 6m x 4m rectangular room
room_width = 6.0   # meters
room_depth = 4.0   # meters
wall_height = 2.7  # meters
wall_thickness = 0.15  # meters

walls_data = [
    # South wall
    {
        "begC": {"x": 0.0, "y": 0.0},
        "endC": {"x": room_width, "y": 0.0},
        "height": wall_height,
        "thickness": wall_thickness
    },
    # East wall
    {
        "begC": {"x": room_width, "y": 0.0},
        "endC": {"x": room_width, "y": room_depth},
        "height": wall_height,
        "thickness": wall_thickness
    },
    # North wall
    {
        "begC": {"x": room_width, "y": room_depth},
        "endC": {"x": 0.0, "y": room_depth},
        "height": wall_height,
        "thickness": wall_thickness
    },
    # West wall
    {
        "begC": {"x": 0.0, "y": room_depth},
        "endC": {"x": 0.0, "y": 0.0},
        "height": wall_height,
        "thickness": wall_thickness
    }
]

result = aclib.RunTapirCommand('CreateWalls', {
    'wallDataArray': walls_data
})

if result and result.get('succeeded'):
    created_walls = result.get('walls', [])
    print(f"   Created {len(created_walls)} walls successfully!")

    # Store wall GUIDs for door/window placement
    south_wall_guid = created_walls[0]['guid'] if len(created_walls) > 0 else None
    east_wall_guid = created_walls[1]['guid'] if len(created_walls) > 1 else None
    north_wall_guid = created_walls[2]['guid'] if len(created_walls) > 2 else None
    west_wall_guid = created_walls[3]['guid'] if len(created_walls) > 3 else None
else:
    print("   Failed to create walls!")
    south_wall_guid = east_wall_guid = north_wall_guid = west_wall_guid = None

# ============================================================================
# Step 2: Create Doors
# ============================================================================

print("\n[2] Creating doors...")

if south_wall_guid:
    doors_data = [
        {
            "wallId": {"guid": south_wall_guid},
            "objLoc": 3.0,       # 3 meters from wall start (center of 6m wall)
            "lower": 0.0,        # sill height from floor
            "height": 2.1,       # door height
            "width": 0.9,        # door width
            "flipHorizontal": False,
            "flipVertical": False
        }
    ]

    result = aclib.RunTapirCommand('CreateDoors', {
        'doorsData': doors_data
    })

    if result and result.get('succeeded'):
        created_doors = result.get('doors', [])
        print(f"   Created {len(created_doors)} door(s) successfully!")
    else:
        print("   Failed to create doors!")
        if result and 'errors' in result:
            for err in result['errors']:
                print(f"   Error: {err}")
else:
    print("   Skipped (no walls created)")

# ============================================================================
# Step 3: Create Windows
# ============================================================================

print("\n[3] Creating windows...")

if east_wall_guid and west_wall_guid:
    windows_data = [
        # Window on east wall
        {
            "wallId": {"guid": east_wall_guid},
            "objLoc": 2.0,       # 2 meters from wall start
            "lower": 0.9,        # sill height (90cm from floor)
            "height": 1.2,       # window height
            "width": 1.0,        # window width
            "flipHorizontal": False,
            "flipVertical": False
        },
        # Window on west wall
        {
            "wallId": {"guid": west_wall_guid},
            "objLoc": 2.0,
            "lower": 0.9,
            "height": 1.2,
            "width": 1.0,
            "flipHorizontal": False,
            "flipVertical": False
        }
    ]

    result = aclib.RunTapirCommand('CreateWindows', {
        'windowsData': windows_data
    })

    if result and result.get('succeeded'):
        created_windows = result.get('windows', [])
        print(f"   Created {len(created_windows)} window(s) successfully!")
    else:
        print("   Failed to create windows!")
        if result and 'errors' in result:
            for err in result['errors']:
                print(f"   Error: {err}")
else:
    print("   Skipped (no walls created)")

# ============================================================================
# Summary
# ============================================================================

print("\n" + "=" * 60)
print("DONE! Check your ArchiCAD model.")
print("=" * 60)
