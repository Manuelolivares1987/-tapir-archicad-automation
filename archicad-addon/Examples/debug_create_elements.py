"""
Debug script to test element creation step by step.
"""

import aclib
import json

print("=" * 60)
print("DEBUG: Testing Tapir Connection and Commands")
print("=" * 60)

# Test 1: Check connection
print("\n[TEST 1] Checking ArchiCAD connection...")
try:
    info = aclib.RunCommand('API.GetProductInfo')
    if info:
        print(f"   SUCCESS: Connected to ArchiCAD")
        print(f"   Version: {info.get('version', 'unknown')}")
    else:
        print("   FAILED: No response from ArchiCAD")
        print("   Make sure ArchiCAD is running with a project open!")
        exit(1)
except Exception as e:
    print(f"   ERROR: {e}")
    print("   Make sure ArchiCAD is running!")
    exit(1)

# Test 2: Create a single wall
print("\n[TEST 2] Creating a single wall...")
wall_result = aclib.RunTapirCommand('CreateWalls', {
    'wallDataArray': [
        {
            "begC": {"x": 0.0, "y": 0.0},
            "endC": {"x": 5.0, "y": 0.0},
            "height": 2.7,
            "thickness": 0.15
        }
    ]
}, debug=True)

print(f"\n   Wall result: {json.dumps(wall_result, indent=2)}")

if wall_result and wall_result.get('succeeded') and wall_result.get('walls'):
    wall_guid = wall_result['walls'][0]['guid']
    print(f"   SUCCESS: Wall created with GUID: {wall_guid}")
else:
    print("   FAILED: Could not create wall")
    print("   Check if you have a project open in ArchiCAD")
    exit(1)

# Test 3: Create a door in the wall
print("\n[TEST 3] Creating a door in the wall...")
door_result = aclib.RunTapirCommand('CreateDoors', {
    'doorsData': [
        {
            "wallId": {"guid": wall_guid},
            "objLoc": 2.5,      # middle of 5m wall
            "lower": 0.0,
            "height": 2.1,
            "width": 0.9
        }
    ]
}, debug=True)

print(f"\n   Door result: {json.dumps(door_result, indent=2)}")

if door_result and door_result.get('succeeded') and door_result.get('doors'):
    print(f"   SUCCESS: Door created!")
else:
    print("   FAILED: Could not create door")
    if door_result and 'errors' in door_result:
        print(f"   Errors: {door_result['errors']}")

# Test 4: Create a window in the wall
print("\n[TEST 4] Creating a window in the wall...")
window_result = aclib.RunTapirCommand('CreateWindows', {
    'windowsData': [
        {
            "wallId": {"guid": wall_guid},
            "objLoc": 1.0,      # 1m from wall start
            "lower": 0.9,
            "height": 1.2,
            "width": 1.0
        }
    ]
}, debug=True)

print(f"\n   Window result: {json.dumps(window_result, indent=2)}")

if window_result and window_result.get('succeeded') and window_result.get('windows'):
    print(f"   SUCCESS: Window created!")
else:
    print("   FAILED: Could not create window")
    if window_result and 'errors' in window_result:
        print(f"   Errors: {window_result['errors']}")

print("\n" + "=" * 60)
print("DEBUG COMPLETE - Check ArchiCAD to see results")
print("=" * 60)
