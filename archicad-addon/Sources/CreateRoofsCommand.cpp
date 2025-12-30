#include "CreateRoofsCommand.hpp"
#include "ObjectState.hpp"
#include "MigrationHelper.hpp"
#include "APIdefs.h"
#include "ACAPinc.h"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

GS::String CreateRoofsCommand::GetName () const
{
    return "CreateRoofs";
}

GS::Optional<GS::UniString> CreateRoofsCommand::GetInputParametersSchema () const
{
    return GS::UniString (R"({
        "type": "object",
        "properties": {
            "roofsData": {
                "type": "array",
                "description": "Array of data to create Roofs.",
                "items": {
                    "type": "object",
                    "properties": {
                        "roofType": {
                            "type": "string",
                            "description": "Type of roof: 'Single' for single-plane roof, 'Multi' for multi-plane roof.",
                            "enum": ["Single", "Multi"],
                            "default": "Single"
                        },
                        "level": {
                            "type": "number",
                            "description": "The Z coordinate value of the reference level of the roof (meters)."
                        },
                        "thickness": {
                            "type": "number",
                            "description": "Thickness of the roof (meters).",
                            "default": 0.3
                        },
                        "slope": {
                            "type": "number",
                            "description": "Slope angle of the roof in degrees.",
                            "default": 30.0
                        },
                        "baseLine": {
                            "type": "object",
                            "description": "The baseline of the single-plane roof (pivot line for slope).",
                            "properties": {
                                "begC": {
                                    "type": "object",
                                    "properties": {
                                        "x": { "type": "number" },
                                        "y": { "type": "number" }
                                    },
                                    "required": ["x", "y"]
                                },
                                "endC": {
                                    "type": "object",
                                    "properties": {
                                        "x": { "type": "number" },
                                        "y": { "type": "number" }
                                    },
                                    "required": ["x", "y"]
                                }
                            },
                            "required": ["begC", "endC"]
                        },
                        "polygonCoordinates": {
                            "type": "array",
                            "description": "The 2D coordinates of the roof polygon outline.",
                            "items": {
                                "$ref": "#/Coordinate2D"
                            },
                            "minItems": 3
                        },
                        "polygonArcs": {
                            "type": "array",
                            "description": "Polygon outline arcs of the roof.",
                            "items": {
                                "$ref": "#/PolyArc"
                            }
                        },
                        "holes": {
                            "$ref": "#/Holes2D",
                            "description": "Holes in the roof polygon."
                        },
                        "floorIndex": {
                            "type": "integer",
                            "description": "The floor/story index where the roof is placed."
                        }
                    },
                    "required": ["level", "polygonCoordinates"]
                },
                "minItems": 1
            }
        },
        "required": ["roofsData"]
    })");
}

GS::Optional<GS::UniString> CreateRoofsCommand::GetResponseSchema () const
{
    return GS::UniString (R"({
        "type": "object",
        "properties": {
            "succeeded": { "type": "boolean" },
            "roofs": {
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

static GS::Array<API_PolyArc> GetPolyArcsFromArray (const GS::Array<GS::ObjectState>& arcs, Int32 iStart)
{
    GS::Array<API_PolyArc> polyArcs;
    for (const GS::ObjectState& arc : arcs) {
        API_PolyArc polyArc = {};
        if (arc.Get ("begIndex", polyArc.begIndex) &&
            arc.Get ("endIndex", polyArc.endIndex) &&
            arc.Get ("arcAngle", polyArc.arcAngle)) {
            polyArc.begIndex += iStart;
            polyArc.endIndex += iStart;
            polyArcs.Push (polyArc);
        }
    }
    return polyArcs;
}

GS::ObjectState CreateRoofsCommand::Execute (
    const GS::ObjectState& parameters,
    GS::ProcessControl& /*processControl*/) const
{
    GS::ObjectState response;
    GS::Array<GS::ObjectState> createdRoofs;
    GS::Array<GS::ObjectState> errors;

    GS::Array<GS::ObjectState> roofsData;
    if (!parameters.Get("roofsData", roofsData)) {
        response.Add("succeeded", false);
        return response;
    }

    const Stories stories = GetStories();

    ACAPI_CallUndoableCommand("Tapir: Create Roofs", [&]() -> GSErrCode {
        Int32 index = 0;
        for (const GS::ObjectState& roofData : roofsData) {
            API_Element element = {};
            API_ElementMemo memo = {};

#ifdef ServerMainVers_2600
            element.header.type = API_RoofID;
#else
            element.header.typeID = API_RoofID;
#endif

            if (ACAPI_Element_GetDefaults(&element, &memo) != NoError) {
                GS::ObjectState errorObj;
                errorObj.Add("index", index);
                errorObj.Add("error", GS::UniString("Failed to get roof defaults"));
                errors.Push(errorObj);
                ++index;
                continue;
            }

            // Get roof type
            GS::UniString roofTypeStr = "Single";
            roofData.Get("roofType", roofTypeStr);

            if (roofTypeStr == "Multi") {
                element.roof.roofClass = API_PolyRoofID;
            } else {
                element.roof.roofClass = API_PlaneRoofID;
            }

            // Get level and thickness - these are in shellBase (shared by roof and shell)
            double level = 0.0;
            roofData.Get("level", level);
            element.roof.shellBase.level = level;

            double thickness = 0.3;
            roofData.Get("thickness", thickness);
            element.roof.shellBase.thickness = thickness;

            // Floor index
            Int32 floorIndex = 0;
            if (roofData.Get("floorIndex", floorIndex)) {
                element.header.floorInd = (short)floorIndex;
            } else {
                const auto floorIndexAndOffset = GetFloorIndexAndOffset(level, stories);
                element.header.floorInd = floorIndexAndOffset.first;
            }

            // Get polygon coordinates
            GS::Array<GS::ObjectState> polygonCoordinates;
            GS::Array<GS::ObjectState> polygonArcs;
            GS::Array<GS::ObjectState> holes;

            if (!roofData.Get("polygonCoordinates", polygonCoordinates) || polygonCoordinates.GetSize() < 3) {
                GS::ObjectState errorObj;
                errorObj.Add("index", index);
                errorObj.Add("error", GS::UniString("Invalid or missing polygonCoordinates"));
                errors.Push(errorObj);
                ACAPI_DisposeElemMemoHdls(&memo);
                ++index;
                continue;
            }

            roofData.Get("polygonArcs", polygonArcs);
            roofData.Get("holes", holes);

            // Check if first and last coordinates are the same
            GS::ObjectState firstCoord = polygonCoordinates.GetFirst();
            GS::ObjectState lastCoord = polygonCoordinates.GetLast();
            double fx, fy, lx, ly;
            firstCoord.Get("x", fx); firstCoord.Get("y", fy);
            lastCoord.Get("x", lx); lastCoord.Get("y", ly);
            if (fabs(fx - lx) < 0.0001 && fabs(fy - ly) < 0.0001) {
                polygonCoordinates.Pop();
            }

            if (element.roof.roofClass == API_PlaneRoofID) {
                // Single-plane roof
                double slope = 30.0;
                roofData.Get("slope", slope);
                element.roof.u.planeRoof.angle = slope * M_PI / 180.0; // Convert to radians

                element.roof.u.planeRoof.posSign = true;

                // Baseline
                GS::ObjectState baseLine;
                if (roofData.Get("baseLine", baseLine)) {
                    GS::ObjectState begC, endC;
                    if (baseLine.Get("begC", begC) && baseLine.Get("endC", endC)) {
                        begC.Get("x", element.roof.u.planeRoof.baseLine.c1.x);
                        begC.Get("y", element.roof.u.planeRoof.baseLine.c1.y);
                        endC.Get("x", element.roof.u.planeRoof.baseLine.c2.x);
                        endC.Get("y", element.roof.u.planeRoof.baseLine.c2.y);
                    }
                } else {
                    // Default baseline from first two polygon points
                    GS::ObjectState p0 = polygonCoordinates[0];
                    GS::ObjectState p1 = polygonCoordinates[1];
                    p0.Get("x", element.roof.u.planeRoof.baseLine.c1.x);
                    p0.Get("y", element.roof.u.planeRoof.baseLine.c1.y);
                    p1.Get("x", element.roof.u.planeRoof.baseLine.c2.x);
                    p1.Get("y", element.roof.u.planeRoof.baseLine.c2.y);
                }

                // Build polygon
                Int32 nCoords = polygonCoordinates.GetSize() + 1;
                Int32 nSubPolys = 1;
                Int32 nArcs = polygonArcs.GetSize();

                // Count holes
                for (const GS::ObjectState& hole : holes) {
                    GS::Array<GS::ObjectState> holeCoords;
                    if (hole.Get("polygonCoordinates", holeCoords) && holeCoords.GetSize() >= 3) {
                        nCoords += holeCoords.GetSize() + 1;
                        ++nSubPolys;
                        GS::Array<GS::ObjectState> holeArcs;
                        hole.Get("polygonArcs", holeArcs);
                        nArcs += holeArcs.GetSize();
                    }
                }

                element.roof.u.planeRoof.poly.nCoords = nCoords;
                element.roof.u.planeRoof.poly.nSubPolys = nSubPolys;
                element.roof.u.planeRoof.poly.nArcs = nArcs;

                memo.coords = reinterpret_cast<API_Coord**>(BMAllocateHandle((nCoords + 1) * sizeof(API_Coord), ALLOCATE_CLEAR, 0));
                memo.pends = reinterpret_cast<Int32**>(BMAllocateHandle((nSubPolys + 1) * sizeof(Int32), ALLOCATE_CLEAR, 0));
                memo.parcs = reinterpret_cast<API_PolyArc**>(BMAllocateHandle(nArcs * sizeof(API_PolyArc), ALLOCATE_CLEAR, 0));
                memo.edgeTrims = reinterpret_cast<API_EdgeTrim**>(BMAllocateHandle((nCoords + 1) * sizeof(API_EdgeTrim), ALLOCATE_CLEAR, 0));
                memo.sideMaterials = reinterpret_cast<API_OverriddenAttribute*>(BMAllocatePtr((nCoords + 1) * sizeof(API_OverriddenAttribute), ALLOCATE_CLEAR, 0));

                Int32 iCoord = 1;
                Int32 iArc = 0;
                Int32 iPends = 1;
                Int32 iStart = iCoord;

                // Main polygon
                for (const GS::ObjectState& coord : polygonCoordinates) {
                    double x, y;
                    coord.Get("x", x);
                    coord.Get("y", y);
                    (*memo.coords)[iCoord].x = x;
                    (*memo.coords)[iCoord].y = y;
                    (*memo.edgeTrims)[iCoord].sideType = APIEdgeTrim_Vertical;
                    ++iCoord;
                }
                (*memo.coords)[iCoord] = (*memo.coords)[iStart];
                (*memo.edgeTrims)[iCoord].sideType = (*memo.edgeTrims)[iStart].sideType;
                (*memo.pends)[iPends++] = iCoord;
                ++iCoord;

                // Arcs for main polygon
                GS::Array<API_PolyArc> mainArcs = GetPolyArcsFromArray(polygonArcs, iStart);
                for (const API_PolyArc& arc : mainArcs) {
                    (*memo.parcs)[iArc++] = arc;
                }

                // Holes
                for (const GS::ObjectState& hole : holes) {
                    GS::Array<GS::ObjectState> holeCoords;
                    GS::Array<GS::ObjectState> holeArcs;
                    if (hole.Get("polygonCoordinates", holeCoords) && holeCoords.GetSize() >= 3) {
                        hole.Get("polygonArcs", holeArcs);

                        iStart = iCoord;
                        for (const GS::ObjectState& coord : holeCoords) {
                            double x, y;
                            coord.Get("x", x);
                            coord.Get("y", y);
                            (*memo.coords)[iCoord].x = x;
                            (*memo.coords)[iCoord].y = y;
                            (*memo.edgeTrims)[iCoord].sideType = APIEdgeTrim_Vertical;
                            ++iCoord;
                        }
                        (*memo.coords)[iCoord] = (*memo.coords)[iStart];
                        (*memo.edgeTrims)[iCoord].sideType = (*memo.edgeTrims)[iStart].sideType;
                        (*memo.pends)[iPends++] = iCoord;
                        ++iCoord;

                        GS::Array<API_PolyArc> holePolyArcs = GetPolyArcsFromArray(holeArcs, iStart);
                        for (const API_PolyArc& arc : holePolyArcs) {
                            (*memo.parcs)[iArc++] = arc;
                        }
                    }
                }

            } else {
                // Multi-plane roof (API_PolyRoofID)
                element.roof.u.polyRoof.levelNum = 1;
                element.roof.u.polyRoof.overHangType = API_OffsetOverhang;
                element.roof.u.polyRoof.eavesOverHang = 0.3;

                double defaultSlope = 30.0;
                roofData.Get("slope", defaultSlope);
                element.roof.u.polyRoof.levelData[0].levelAngle = defaultSlope * M_PI / 180.0;
                element.roof.u.polyRoof.levelData[0].levelHeight = 0.0;

                // For multi-plane roofs, we need to build the contour
                Int32 nCoords = polygonCoordinates.GetSize() + 1;
                Int32 nSubPolys = 1;
                Int32 nArcs = polygonArcs.GetSize();

                element.roof.u.polyRoof.contourPolygon.nCoords = nCoords;
                element.roof.u.polyRoof.contourPolygon.nSubPolys = nSubPolys;
                element.roof.u.polyRoof.contourPolygon.nArcs = nArcs;

                memo.coords = reinterpret_cast<API_Coord**>(BMAllocateHandle((nCoords + 1) * sizeof(API_Coord), ALLOCATE_CLEAR, 0));
                memo.pends = reinterpret_cast<Int32**>(BMAllocateHandle((nSubPolys + 1) * sizeof(Int32), ALLOCATE_CLEAR, 0));
                memo.parcs = reinterpret_cast<API_PolyArc**>(BMAllocateHandle(nArcs * sizeof(API_PolyArc), ALLOCATE_CLEAR, 0));
                memo.roofEdgeTypes = reinterpret_cast<API_RoofEdgeTypeID*>(BMAllocatePtr((nCoords + 1) * sizeof(API_RoofEdgeTypeID), ALLOCATE_CLEAR, 0));

                Int32 iCoord = 1;
                Int32 iStart = iCoord;

                for (const GS::ObjectState& coord : polygonCoordinates) {
                    double x, y;
                    coord.Get("x", x);
                    coord.Get("y", y);
                    (*memo.coords)[iCoord].x = x;
                    (*memo.coords)[iCoord].y = y;
                    memo.roofEdgeTypes[iCoord] = APIRoofEdgeType_Gable;
                    ++iCoord;
                }
                (*memo.coords)[iCoord] = (*memo.coords)[iStart];
                memo.roofEdgeTypes[iCoord] = memo.roofEdgeTypes[iStart];
                (*memo.pends)[1] = iCoord;

                // Arcs
                Int32 iArc = 0;
                GS::Array<API_PolyArc> mainArcs = GetPolyArcsFromArray(polygonArcs, iStart);
                for (const API_PolyArc& arc : mainArcs) {
                    (*memo.parcs)[iArc++] = arc;
                }

                // Pivot polygon (same as contour for simple case)
                element.roof.u.polyRoof.pivotPolygon.nCoords = nCoords;
                element.roof.u.polyRoof.pivotPolygon.nSubPolys = nSubPolys;
                element.roof.u.polyRoof.pivotPolygon.nArcs = 0;

                memo.additionalPolyCoords = reinterpret_cast<API_Coord**>(BMAllocateHandle((nCoords + 1) * sizeof(API_Coord), ALLOCATE_CLEAR, 0));
                memo.additionalPolyPends = reinterpret_cast<Int32**>(BMAllocateHandle((nSubPolys + 1) * sizeof(Int32), ALLOCATE_CLEAR, 0));

                for (Int32 i = 1; i <= (Int32)polygonCoordinates.GetSize() + 1; ++i) {
                    (*memo.additionalPolyCoords)[i] = (*memo.coords)[i];
                }
                (*memo.additionalPolyPends)[1] = (Int32)polygonCoordinates.GetSize() + 1;
            }

            GSErrCode createErr = ACAPI_Element_Create(&element, &memo);
            ACAPI_DisposeElemMemoHdls(&memo);

            if (createErr == NoError) {
                GS::ObjectState roofResult;
                char guidStr[64];
                GS::Guid gsGuid = APIGuid2GSGuid(element.header.guid);
                gsGuid.ConvertToString(guidStr);
                roofResult.Add("guid", GS::UniString(guidStr));
                createdRoofs.Push(roofResult);
            } else {
                GS::ObjectState errorObj;
                errorObj.Add("index", index);
                errorObj.Add("error", GS::UniString::Printf("Failed to create roof (error code: %d)", createErr));
                errors.Push(errorObj);
            }

            ++index;
        }

        return NoError;
    });

    response.Add("succeeded", createdRoofs.GetSize() > 0);
    if (createdRoofs.GetSize() > 0) {
        response.Add("roofs", createdRoofs);
    }
    if (errors.GetSize() > 0) {
        response.Add("errors", errors);
    }

    return response;
}
