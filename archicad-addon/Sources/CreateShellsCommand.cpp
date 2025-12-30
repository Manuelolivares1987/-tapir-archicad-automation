#include "CreateShellsCommand.hpp"
#include "ObjectState.hpp"
#include "MigrationHelper.hpp"
#include "APIdefs.h"
#include "ACAPinc.h"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

GS::String CreateShellsCommand::GetName () const
{
    return "CreateShells";
}

GS::Optional<GS::UniString> CreateShellsCommand::GetInputParametersSchema () const
{
    return GS::UniString (R"({
        "type": "object",
        "properties": {
            "shellsData": {
                "type": "array",
                "description": "Array of data to create Shell elements (hojalateria, superficies complejas de cubierta).",
                "items": {
                    "type": "object",
                    "properties": {
                        "shellType": {
                            "type": "string",
                            "description": "Type of shell: 'Extruded' for extruded shell, 'Revolved' for revolved shell, 'Ruled' for ruled shell.",
                            "enum": ["Extruded", "Revolved", "Ruled"],
                            "default": "Extruded"
                        },
                        "thickness": {
                            "type": "number",
                            "description": "Thickness of the shell (meters).",
                            "default": 0.02
                        },
                        "level": {
                            "type": "number",
                            "description": "Reference level (meters).",
                            "default": 0
                        },
                        "floorIndex": {
                            "type": "integer",
                            "description": "The floor/story index where the shell is placed."
                        },
                        "extrusionVector": {
                            "type": "object",
                            "description": "Extrusion direction vector for extruded shells.",
                            "properties": {
                                "x": { "type": "number", "default": 5 },
                                "y": { "type": "number", "default": 0 },
                                "z": { "type": "number", "default": 0 }
                            }
                        },
                        "profileCoordinates": {
                            "type": "array",
                            "description": "The 2D coordinates of the shell profile (for extruded shells).",
                            "items": {
                                "type": "object",
                                "properties": {
                                    "x": { "type": "number" },
                                    "y": { "type": "number" }
                                },
                                "required": ["x", "y"]
                            },
                            "minItems": 2
                        },
                        "revolutionAngle": {
                            "type": "number",
                            "description": "Revolution angle in degrees (for revolved shells).",
                            "default": 360
                        },
                        "slantAngle": {
                            "type": "number",
                            "description": "Slant angle in degrees.",
                            "default": 0
                        }
                    },
                    "required": ["profileCoordinates"]
                },
                "minItems": 1
            }
        },
        "required": ["shellsData"]
    })");
}

GS::Optional<GS::UniString> CreateShellsCommand::GetResponseSchema () const
{
    return GS::UniString (R"({
        "type": "object",
        "properties": {
            "succeeded": { "type": "boolean" },
            "shells": {
                "type": "array",
                "items": {
                    "type": "object",
                    "properties": {
                        "guid": { "type": "string" }
                    }
                }
            },
            "errors": {
                "type": "array",
                "items": {
                    "type": "object",
                    "properties": {
                        "index": { "type": "integer" },
                        "error": { "type": "string" }
                    }
                }
            }
        },
        "required": ["succeeded"]
    })");
}

GS::ObjectState CreateShellsCommand::Execute (
    const GS::ObjectState& parameters,
    GS::ProcessControl& /*processControl*/) const
{
    GS::ObjectState response;
    GS::Array<GS::ObjectState> createdShells;
    GS::Array<GS::ObjectState> errors;

    GS::Array<GS::ObjectState> shellsData;
    if (!parameters.Get("shellsData", shellsData)) {
        response.Add("succeeded", false);
        return response;
    }

    const Stories stories = GetStories();

    ACAPI_CallUndoableCommand("Tapir: Create Shells", [&]() -> GSErrCode {
        Int32 index = 0;
        for (const GS::ObjectState& shellData : shellsData) {
            API_Element element = {};
            API_ElementMemo memo = {};

#ifdef ServerMainVers_2600
            element.header.type = API_ShellID;
#else
            element.header.typeID = API_ShellID;
#endif

            if (ACAPI_Element_GetDefaults(&element, &memo) != NoError) {
                GS::ObjectState errorObj;
                errorObj.Add("index", index);
                errorObj.Add("error", GS::UniString("Failed to get shell defaults"));
                errors.Push(errorObj);
                ++index;
                continue;
            }

            // Get shell type
            GS::UniString shellTypeStr = "Extruded";
            shellData.Get("shellType", shellTypeStr);

            if (shellTypeStr == "Revolved") {
                element.shell.shellClass = API_RevolvedShellID;
            } else if (shellTypeStr == "Ruled") {
                element.shell.shellClass = API_RuledShellID;
            } else {
                element.shell.shellClass = API_ExtrudedShellID;
            }

            // Common parameters - these are in shellBase
            double thickness = 0.02;
            shellData.Get("thickness", thickness);
            element.shell.shellBase.thickness = thickness;

            double level = 0;
            shellData.Get("level", level);
            element.shell.shellBase.level = level;

            Int32 floorIndex = 0;
            if (shellData.Get("floorIndex", floorIndex)) {
                element.header.floorInd = (short)floorIndex;
            } else {
                const auto floorIndexAndOffset = GetFloorIndexAndOffset(level, stories);
                element.header.floorInd = floorIndexAndOffset.first;
            }

            // Get profile coordinates
            GS::Array<GS::ObjectState> profileCoordinates;
            if (!shellData.Get("profileCoordinates", profileCoordinates) || profileCoordinates.GetSize() < 2) {
                GS::ObjectState errorObj;
                errorObj.Add("index", index);
                errorObj.Add("error", GS::UniString("Invalid or missing profileCoordinates"));
                errors.Push(errorObj);
                ACAPI_DisposeElemMemoHdls(&memo);
                ++index;
                continue;
            }

            if (element.shell.shellClass == API_ExtrudedShellID) {
                // Extruded Shell
                GS::ObjectState extrusionVector;
                if (shellData.Get("extrusionVector", extrusionVector)) {
                    extrusionVector.Get("x", element.shell.u.extrudedShell.extrusionVector.x);
                    extrusionVector.Get("y", element.shell.u.extrudedShell.extrusionVector.y);
                    extrusionVector.Get("z", element.shell.u.extrudedShell.extrusionVector.z);
                } else {
                    // Default extrusion along X
                    element.shell.u.extrudedShell.extrusionVector.x = 5.0;
                    element.shell.u.extrudedShell.extrusionVector.y = 0.0;
                    element.shell.u.extrudedShell.extrusionVector.z = 0.0;
                }

                // Slant angle
                double slantAngle = 0;
                shellData.Get("slantAngle", slantAngle);
                element.shell.u.extrudedShell.slantAngle = slantAngle * M_PI / 180.0;

                // Starting point for extrusion
                double firstX = 0, firstY = 0;
                profileCoordinates[0].Get("x", firstX);
                profileCoordinates[0].Get("y", firstY);
                element.shell.u.extrudedShell.begC.x = firstX;
                element.shell.u.extrudedShell.begC.y = firstY;
                element.shell.u.extrudedShell.begC.z = level;

                // Build shape (profile)
                Int32 nCoords = profileCoordinates.GetSize();

                element.shell.u.extrudedShell.shellShape.nCoords = nCoords;
                element.shell.u.extrudedShell.shellShape.nSubPolys = 1;
                element.shell.u.extrudedShell.shellShape.nArcs = 0;

                memo.shellShapes[0].coords = reinterpret_cast<API_Coord**>(BMAllocateHandle((nCoords + 1) * sizeof(API_Coord), ALLOCATE_CLEAR, 0));
                memo.shellShapes[0].pends = reinterpret_cast<Int32**>(BMAllocateHandle(2 * sizeof(Int32), ALLOCATE_CLEAR, 0));
                memo.shellShapes[0].parcs = reinterpret_cast<API_PolyArc**>(BMAllocateHandle(sizeof(API_PolyArc), ALLOCATE_CLEAR, 0));
                memo.shellShapes[0].bodyFlags = reinterpret_cast<bool**>(BMAllocateHandle((nCoords + 1) * sizeof(bool), ALLOCATE_CLEAR, 0));

                Int32 iCoord = 1;
                for (const GS::ObjectState& coord : profileCoordinates) {
                    double x, y;
                    coord.Get("x", x);
                    coord.Get("y", y);
                    (*memo.shellShapes[0].coords)[iCoord].x = x;
                    (*memo.shellShapes[0].coords)[iCoord].y = y;
                    (*memo.shellShapes[0].bodyFlags)[iCoord] = true;
                    ++iCoord;
                }
                (*memo.shellShapes[0].pends)[1] = nCoords;

            } else if (element.shell.shellClass == API_RevolvedShellID) {
                // Revolved Shell
                double revolutionAngle = 360;
                shellData.Get("revolutionAngle", revolutionAngle);
                element.shell.u.revolvedShell.revolutionAngle = revolutionAngle * M_PI / 180.0;

                double slantAngle = 0;
                shellData.Get("slantAngle", slantAngle);
                element.shell.u.revolvedShell.slantAngle = slantAngle * M_PI / 180.0;

                // axisBase is a transformation matrix - set to identity with origin at first profile point
                double firstX = 0, firstY = 0;
                profileCoordinates[0].Get("x", firstX);
                profileCoordinates[0].Get("y", firstY);

                // Initialize identity matrix
                for (int i = 0; i < 3; i++) {
                    for (int j = 0; j < 4; j++) {
                        element.shell.u.revolvedShell.axisBase.tmx[i * 4 + j] = (i == j) ? 1.0 : 0.0;
                    }
                }
                // Set translation
                element.shell.u.revolvedShell.axisBase.tmx[3] = firstX;  // x translation
                element.shell.u.revolvedShell.axisBase.tmx[7] = firstY;  // y translation
                element.shell.u.revolvedShell.axisBase.tmx[11] = level;  // z translation

                // Build shape
                Int32 nCoords = profileCoordinates.GetSize();

                element.shell.u.revolvedShell.shellShape.nCoords = nCoords;
                element.shell.u.revolvedShell.shellShape.nSubPolys = 1;
                element.shell.u.revolvedShell.shellShape.nArcs = 0;

                memo.shellShapes[0].coords = reinterpret_cast<API_Coord**>(BMAllocateHandle((nCoords + 1) * sizeof(API_Coord), ALLOCATE_CLEAR, 0));
                memo.shellShapes[0].pends = reinterpret_cast<Int32**>(BMAllocateHandle(2 * sizeof(Int32), ALLOCATE_CLEAR, 0));
                memo.shellShapes[0].parcs = reinterpret_cast<API_PolyArc**>(BMAllocateHandle(sizeof(API_PolyArc), ALLOCATE_CLEAR, 0));
                memo.shellShapes[0].bodyFlags = reinterpret_cast<bool**>(BMAllocateHandle((nCoords + 1) * sizeof(bool), ALLOCATE_CLEAR, 0));

                Int32 iCoord = 1;
                for (const GS::ObjectState& coord : profileCoordinates) {
                    double x, y;
                    coord.Get("x", x);
                    coord.Get("y", y);
                    (*memo.shellShapes[0].coords)[iCoord].x = x;
                    (*memo.shellShapes[0].coords)[iCoord].y = y;
                    (*memo.shellShapes[0].bodyFlags)[iCoord] = true;
                    ++iCoord;
                }
                (*memo.shellShapes[0].pends)[1] = nCoords;

            } else if (element.shell.shellClass == API_RuledShellID) {
                // Ruled Shell - uses two profiles
                Int32 nCoords = profileCoordinates.GetSize();

                element.shell.u.ruledShell.shellShape1.nCoords = nCoords;
                element.shell.u.ruledShell.shellShape1.nSubPolys = 1;
                element.shell.u.ruledShell.shellShape1.nArcs = 0;

                element.shell.u.ruledShell.shellShape2.nCoords = nCoords;
                element.shell.u.ruledShell.shellShape2.nSubPolys = 1;
                element.shell.u.ruledShell.shellShape2.nArcs = 0;

                // First profile
                memo.shellShapes[0].coords = reinterpret_cast<API_Coord**>(BMAllocateHandle((nCoords + 1) * sizeof(API_Coord), ALLOCATE_CLEAR, 0));
                memo.shellShapes[0].pends = reinterpret_cast<Int32**>(BMAllocateHandle(2 * sizeof(Int32), ALLOCATE_CLEAR, 0));
                memo.shellShapes[0].parcs = reinterpret_cast<API_PolyArc**>(BMAllocateHandle(sizeof(API_PolyArc), ALLOCATE_CLEAR, 0));
                memo.shellShapes[0].bodyFlags = reinterpret_cast<bool**>(BMAllocateHandle((nCoords + 1) * sizeof(bool), ALLOCATE_CLEAR, 0));

                // Second profile (offset in Z)
                memo.shellShapes[1].coords = reinterpret_cast<API_Coord**>(BMAllocateHandle((nCoords + 1) * sizeof(API_Coord), ALLOCATE_CLEAR, 0));
                memo.shellShapes[1].pends = reinterpret_cast<Int32**>(BMAllocateHandle(2 * sizeof(Int32), ALLOCATE_CLEAR, 0));
                memo.shellShapes[1].parcs = reinterpret_cast<API_PolyArc**>(BMAllocateHandle(sizeof(API_PolyArc), ALLOCATE_CLEAR, 0));
                memo.shellShapes[1].bodyFlags = reinterpret_cast<bool**>(BMAllocateHandle((nCoords + 1) * sizeof(bool), ALLOCATE_CLEAR, 0));

                Int32 iCoord = 1;
                for (const GS::ObjectState& coord : profileCoordinates) {
                    double x, y;
                    coord.Get("x", x);
                    coord.Get("y", y);
                    (*memo.shellShapes[0].coords)[iCoord].x = x;
                    (*memo.shellShapes[0].coords)[iCoord].y = y;
                    (*memo.shellShapes[0].bodyFlags)[iCoord] = true;
                    // Second profile offset
                    (*memo.shellShapes[1].coords)[iCoord].x = x;
                    (*memo.shellShapes[1].coords)[iCoord].y = y + 3.0; // Offset by 3m
                    (*memo.shellShapes[1].bodyFlags)[iCoord] = true;
                    ++iCoord;
                }
                (*memo.shellShapes[0].pends)[1] = nCoords;
                (*memo.shellShapes[1].pends)[1] = nCoords;

                // Set plane transformations
                for (int i = 0; i < 3; i++) {
                    for (int j = 0; j < 4; j++) {
                        element.shell.u.ruledShell.plane1.tmx[i * 4 + j] = (i == j) ? 1.0 : 0.0;
                        element.shell.u.ruledShell.plane2.tmx[i * 4 + j] = (i == j) ? 1.0 : 0.0;
                    }
                }
                element.shell.u.ruledShell.plane1.tmx[11] = level;
                element.shell.u.ruledShell.plane2.tmx[11] = level + 3.0;
            }

            GSErrCode createErr = ACAPI_Element_Create(&element, &memo);
            ACAPI_DisposeElemMemoHdls(&memo);

            if (createErr == NoError) {
                GS::ObjectState shellResult;
                char guidStr[64];
                GS::Guid gsGuid = APIGuid2GSGuid(element.header.guid);
                gsGuid.ConvertToString(guidStr);
                shellResult.Add("guid", GS::UniString(guidStr));
                createdShells.Push(shellResult);
            } else {
                GS::ObjectState errorObj;
                errorObj.Add("index", index);
                errorObj.Add("error", GS::UniString::Printf("Failed to create shell (error code: %d)", createErr));
                errors.Push(errorObj);
            }

            ++index;
        }

        return NoError;
    });

    response.Add("succeeded", createdShells.GetSize() > 0);
    if (createdShells.GetSize() > 0) {
        response.Add("shells", createdShells);
    }
    if (errors.GetSize() > 0) {
        response.Add("errors", errors);
    }

    return response;
}
