#include "CreateWallsCommand.hpp"
#include "ObjectState.hpp"
#include "APIdefs.h"
#include "ACAPinc.h"

GS::String CreateWallsCommand::GetName () const
{
    return "CreateWalls";
}

GS::Optional<GS::UniString> CreateWallsCommand::GetInputParametersSchema () const
{
    return GS::UniString (R"({
        "type": "object",
        "properties": {
            "wallDataArray": {
                "type": "array",
                "items": {
                    "type": "object",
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
                        },
                        "height": { "type": "number", "default": 2.7 },
                        "thickness": { "type": "number", "default": 0.15 }
                    },
                    "required": ["begC", "endC"]
                },
                "minItems": 1
            }
        },
        "required": ["wallDataArray"]
    })");
}

GS::Optional<GS::UniString> CreateWallsCommand::GetResponseSchema () const
{
    return GS::UniString (R"({
        "type": "object",
        "properties": {
            "succeeded": { "type": "boolean" },
            "walls": {
                "type": "array",
                "items": {
                    "type": "object",
                    "properties": {
                        "guid": { "type": "string" }
                    }
                }
            }
        },
        "required": ["succeeded"]
    })");
}

GS::ObjectState CreateWallsCommand::Execute (
    const GS::ObjectState& parameters,
    GS::ProcessControl& /*processControl*/) const
{
    GS::ObjectState response;
    GS::Array<GS::ObjectState> createdWalls;

    GS::Array<GS::ObjectState> wallDataArray;
    if (!parameters.Get("wallDataArray", wallDataArray)) {
        response.Add("succeeded", false);
        return response;
    }

    ACAPI_CallUndoableCommand("Tapir: Create Walls", [&]() -> GSErrCode {
        for (const GS::ObjectState& wallData : wallDataArray) {
            API_Element element = {};
            API_ElementMemo memo = {};

            element.header.type = API_WallID;

            if (ACAPI_Element_GetDefaults(&element, &memo) != NoError) {
                continue;
            }

            GS::ObjectState begC, endC;
            if (!wallData.Get("begC", begC) || !wallData.Get("endC", endC)) {
                ACAPI_DisposeElemMemoHdls(&memo);
                continue;
            }

            double begX = 0, begY = 0, endX = 0, endY = 0;
            begC.Get("x", begX);
            begC.Get("y", begY);
            endC.Get("x", endX);
            endC.Get("y", endY);

            element.wall.begC = { begX, begY };
            element.wall.endC = { endX, endY };

            double height = 2.7;
            wallData.Get("height", height);
            element.wall.height = height;

            double thickness = 0.15;
            wallData.Get("thickness", thickness);
            element.wall.thickness = thickness;

            element.wall.modelElemStructureType = API_BasicStructure;

            GSErrCode createErr = ACAPI_Element_Create(&element, &memo);
            ACAPI_DisposeElemMemoHdls(&memo);

            if (createErr == NoError) {
                GS::ObjectState wallResult;
                char guidStr[64];
                GS::Guid gsGuid = APIGuid2GSGuid(element.header.guid);
                gsGuid.ConvertToString(guidStr);
                wallResult.Add("guid", GS::UniString(guidStr));
                createdWalls.Push(wallResult);
            }
        }

        return NoError;
    });

    response.Add("succeeded", createdWalls.GetSize() > 0);
    if (createdWalls.GetSize() > 0) {
        response.Add("walls", createdWalls);
    }

    return response;
}