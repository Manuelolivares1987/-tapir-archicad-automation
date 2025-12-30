#include "CreateBeamsCommand.hpp"
#include "ObjectState.hpp"
#include "MigrationHelper.hpp"
#include "APIdefs.h"
#include "ACAPinc.h"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

GS::String CreateBeamsCommand::GetName () const
{
    return "CreateBeams";
}

GS::Optional<GS::UniString> CreateBeamsCommand::GetInputParametersSchema () const
{
    return GS::UniString (R"({
        "type": "object",
        "properties": {
            "beamsData": {
                "type": "array",
                "description": "Array of data to create Beams (vigas/cerchas).",
                "items": {
                    "type": "object",
                    "properties": {
                        "begC": {
                            "type": "object",
                            "description": "Start point of the beam (3D coordinate).",
                            "properties": {
                                "x": { "type": "number" },
                                "y": { "type": "number" },
                                "z": { "type": "number", "default": 0 }
                            },
                            "required": ["x", "y"]
                        },
                        "endC": {
                            "type": "object",
                            "description": "End point of the beam (3D coordinate).",
                            "properties": {
                                "x": { "type": "number" },
                                "y": { "type": "number" },
                                "z": { "type": "number", "default": 0 }
                            },
                            "required": ["x", "y"]
                        },
                        "level": {
                            "type": "number",
                            "description": "Reference level offset from the story (meters).",
                            "default": 0
                        },
                        "isSlanted": {
                            "type": "boolean",
                            "description": "If true, the beam follows the slope between begC.z and endC.z.",
                            "default": false
                        },
                        "slantAngle": {
                            "type": "number",
                            "description": "Slant angle in degrees (alternative to using z coordinates).",
                            "default": 0
                        },
                        "profileAngle": {
                            "type": "number",
                            "description": "Rotation angle of the beam profile in degrees.",
                            "default": 0
                        },
                        "anchorPoint": {
                            "type": "integer",
                            "description": "Anchor point for the beam: 0-8 (0=top-left, 4=center, 8=bottom-right).",
                            "default": 4,
                            "minimum": 0,
                            "maximum": 8
                        },
                        "holeContour": {
                            "type": "boolean",
                            "description": "If true, display hole contour lines.",
                            "default": false
                        },
                        "floorIndex": {
                            "type": "integer",
                            "description": "The floor/story index where the beam is placed."
                        },
                        "sequence": {
                            "type": "integer",
                            "description": "Sequence number for structural calculations.",
                            "default": 0
                        },
                        "curvedBeam": {
                            "type": "boolean",
                            "description": "If true, create a curved beam.",
                            "default": false
                        },
                        "curveAngle": {
                            "type": "number",
                            "description": "Arc angle in degrees for curved beams.",
                            "default": 0
                        }
                    },
                    "required": ["begC", "endC"]
                },
                "minItems": 1
            }
        },
        "required": ["beamsData"]
    })");
}

GS::Optional<GS::UniString> CreateBeamsCommand::GetResponseSchema () const
{
    return GS::UniString (R"({
        "type": "object",
        "properties": {
            "succeeded": { "type": "boolean" },
            "beams": {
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

GS::ObjectState CreateBeamsCommand::Execute (
    const GS::ObjectState& parameters,
    GS::ProcessControl& /*processControl*/) const
{
    GS::ObjectState response;
    GS::Array<GS::ObjectState> createdBeams;
    GS::Array<GS::ObjectState> errors;

    GS::Array<GS::ObjectState> beamsData;
    if (!parameters.Get("beamsData", beamsData)) {
        response.Add("succeeded", false);
        return response;
    }

    const Stories stories = GetStories();

    ACAPI_CallUndoableCommand("Tapir: Create Beams", [&]() -> GSErrCode {
        Int32 index = 0;
        for (const GS::ObjectState& beamData : beamsData) {
            API_Element element = {};
            API_ElementMemo memo = {};

#ifdef ServerMainVers_2600
            element.header.type = API_BeamID;
#else
            element.header.typeID = API_BeamID;
#endif

            if (ACAPI_Element_GetDefaults(&element, &memo) != NoError) {
                GS::ObjectState errorObj;
                errorObj.Add("index", index);
                errorObj.Add("error", GS::UniString("Failed to get beam defaults"));
                errors.Push(errorObj);
                ++index;
                continue;
            }

            // Get start and end coordinates
            GS::ObjectState begC, endC;
            if (!beamData.Get("begC", begC) || !beamData.Get("endC", endC)) {
                GS::ObjectState errorObj;
                errorObj.Add("index", index);
                errorObj.Add("error", GS::UniString("Missing begC or endC coordinates"));
                errors.Push(errorObj);
                ACAPI_DisposeElemMemoHdls(&memo);
                ++index;
                continue;
            }

            double begX = 0, begY = 0, begZ = 0;
            double endX = 0, endY = 0, endZ = 0;

            begC.Get("x", begX);
            begC.Get("y", begY);
            begC.Get("z", begZ);
            endC.Get("x", endX);
            endC.Get("y", endY);
            endC.Get("z", endZ);

            element.beam.begC.x = begX;
            element.beam.begC.y = begY;
            element.beam.endC.x = endX;
            element.beam.endC.y = endY;

            // Level and floor
            double level = 0;
            beamData.Get("level", level);
            element.beam.level = level;

            Int32 floorIndex = 0;
            if (beamData.Get("floorIndex", floorIndex)) {
                element.header.floorInd = (short)floorIndex;
            } else {
                // Calculate floor from Z coordinate
                const auto floorIndexAndOffset = GetFloorIndexAndOffset(begZ, stories);
                element.header.floorInd = floorIndexAndOffset.first;
                element.beam.level = floorIndexAndOffset.second;
            }

            // Slant/slope handling
            bool isSlanted = false;
            beamData.Get("isSlanted", isSlanted);
            element.beam.isSlanted = isSlanted;

            if (isSlanted) {
                double slantAngle = 0;
                beamData.Get("slantAngle", slantAngle);
                element.beam.slantAngle = slantAngle * M_PI / 180.0;

                // If z coordinates are different, calculate slant
                if (fabs(endZ - begZ) > 0.0001) {
                    double dx = endX - begX;
                    double dy = endY - begY;
                    double horizontalDist = sqrt(dx * dx + dy * dy);
                    double dz = endZ - begZ;
                    element.beam.slantAngle = atan2(dz, horizontalDist);
                }
            }

            // Profile rotation
            double profileAngle = 0;
            beamData.Get("profileAngle", profileAngle);
            element.beam.profileAngle = profileAngle * M_PI / 180.0;

            // Anchor point
            Int32 anchorPoint = 4;
            beamData.Get("anchorPoint", anchorPoint);
            element.beam.anchorPoint = (short)anchorPoint;

            // Hole contour
            bool holeContour = false;
            beamData.Get("holeContour", holeContour);
            element.beam.holeContureOn = holeContour;

            // Sequence
            Int32 sequence = 0;
            beamData.Get("sequence", sequence);
            element.beam.sequence = sequence;

            // Curved beam
            bool curvedBeam = false;
            beamData.Get("curvedBeam", curvedBeam);
            element.beam.curveAngle = 0;

            if (curvedBeam) {
                double curveAngle = 0;
                beamData.Get("curveAngle", curveAngle);
                element.beam.curveAngle = curveAngle * M_PI / 180.0;
            }

            GSErrCode createErr = ACAPI_Element_Create(&element, &memo);
            ACAPI_DisposeElemMemoHdls(&memo);

            if (createErr == NoError) {
                GS::ObjectState beamResult;
                char guidStr[64];
                GS::Guid gsGuid = APIGuid2GSGuid(element.header.guid);
                gsGuid.ConvertToString(guidStr);
                beamResult.Add("guid", GS::UniString(guidStr));
                createdBeams.Push(beamResult);
            } else {
                GS::ObjectState errorObj;
                errorObj.Add("index", index);
                errorObj.Add("error", GS::UniString::Printf("Failed to create beam (error code: %d)", createErr));
                errors.Push(errorObj);
            }

            ++index;
        }

        return NoError;
    });

    response.Add("succeeded", createdBeams.GetSize() > 0);
    if (createdBeams.GetSize() > 0) {
        response.Add("beams", createdBeams);
    }
    if (errors.GetSize() > 0) {
        response.Add("errors", errors);
    }

    return response;
}
