#include "CreateDoorsCommand.hpp"
#include "ObjectState.hpp"
#include "APIdefs.h"
#include "ACAPinc.h"

GS::String CreateDoorsCommand::GetName () const
{
    return "CreateDoors";
}

GS::Optional<GS::UniString> CreateDoorsCommand::GetInputParametersSchema () const
{
    return GS::UniString (R"({
        "type": "object",
        "properties": {
            "doorsData": {
                "type": "array",
                "description": "Array of data to create Doors.",
                "items": {
                    "type": "object",
                    "properties": {
                        "wallId": {
                            "type": "object",
                            "description": "The identifier of the wall element where the door will be placed.",
                            "properties": {
                                "guid": { "type": "string" }
                            },
                            "required": ["guid"]
                        },
                        "objLoc": {
                            "type": "number",
                            "description": "Location of the door along the wall reference line (0.0 to 1.0 ratio, or absolute distance in meters).",
                            "default": 0.5
                        },
                        "lower": {
                            "type": "number",
                            "description": "Height of the door sill from the floor level (meters).",
                            "default": 0.0
                        },
                        "height": {
                            "type": "number",
                            "description": "Height of the door opening (meters).",
                            "default": 2.1
                        },
                        "width": {
                            "type": "number",
                            "description": "Width of the door opening (meters).",
                            "default": 0.9
                        },
                        "flipHorizontal": {
                            "type": "boolean",
                            "description": "Mirror the door horizontally.",
                            "default": false
                        },
                        "flipVertical": {
                            "type": "boolean",
                            "description": "Mirror the door vertically (swing direction).",
                            "default": false
                        },
                        "libraryPartName": {
                            "type": "string",
                            "description": "Name of the door library part to use. If not specified, the default door will be used."
                        }
                    },
                    "required": ["wallId"]
                },
                "minItems": 1
            }
        },
        "required": ["doorsData"]
    })");
}

GS::Optional<GS::UniString> CreateDoorsCommand::GetResponseSchema () const
{
    return GS::UniString (R"({
        "type": "object",
        "properties": {
            "succeeded": { "type": "boolean" },
            "doors": {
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

GS::ObjectState CreateDoorsCommand::Execute (
    const GS::ObjectState& parameters,
    GS::ProcessControl& /*processControl*/) const
{
    GS::ObjectState response;
    GS::Array<GS::ObjectState> createdDoors;
    GS::Array<GS::ObjectState> errors;

    GS::Array<GS::ObjectState> doorsData;
    if (!parameters.Get("doorsData", doorsData)) {
        response.Add("succeeded", false);
        return response;
    }

    ACAPI_CallUndoableCommand("Tapir: Create Doors", [&]() -> GSErrCode {
        Int32 index = 0;
        for (const GS::ObjectState& doorData : doorsData) {
            API_Element element = {};
            API_ElementMemo memo = {};
            API_Element wallElement = {};

            // Get wall GUID
            GS::ObjectState wallIdObj;
            if (!doorData.Get("wallId", wallIdObj)) {
                GS::ObjectState errorObj;
                errorObj.Add("index", index);
                errorObj.Add("error", GS::UniString("Missing wallId parameter"));
                errors.Push(errorObj);
                ++index;
                continue;
            }

            GS::UniString wallGuidStr;
            wallIdObj.Get("guid", wallGuidStr);
            API_Guid wallGuid = APIGuidFromString(wallGuidStr.ToCStr().Get());

            // Verify wall exists
            wallElement.header.guid = wallGuid;
            if (ACAPI_Element_Get(&wallElement) != NoError) {
                GS::ObjectState errorObj;
                errorObj.Add("index", index);
                errorObj.Add("error", GS::UniString("Wall element not found"));
                errors.Push(errorObj);
                ++index;
                continue;
            }

#ifdef ServerMainVers_2600
            element.header.type = API_DoorID;
#else
            element.header.typeID = API_DoorID;
#endif

            if (ACAPI_Element_GetDefaults(&element, &memo) != NoError) {
                GS::ObjectState errorObj;
                errorObj.Add("index", index);
                errorObj.Add("error", GS::UniString("Failed to get door defaults"));
                errors.Push(errorObj);
                ++index;
                continue;
            }

            // Ensure we have a valid library part for the door
            if (element.door.openingBase.libInd == 0) {
                // Search for any available door in the library
                API_LibPart libPart = {};
                BNZeroMemory(&libPart, sizeof(API_LibPart));
                libPart.typeID = APILib_DoorID;

                if (ACAPI_LibraryPart_Search(&libPart, false, true) == NoError && libPart.index > 0) {
                    element.door.openingBase.libInd = libPart.index;
                    delete libPart.location;
                }
            }

            // Set door parameters
            element.door.owner = wallGuid;

            double objLoc = 0.5;
            doorData.Get("objLoc", objLoc);
            element.door.objLoc = objLoc;

            double lower = 0.0;
            doorData.Get("lower", lower);
            element.door.lower = lower;

            double height = 2.1;
            doorData.Get("height", height);
            element.door.openingBase.height = height;

            double width = 0.9;
            doorData.Get("width", width);
            element.door.openingBase.width = width;

            bool flipHorizontal = false;
            doorData.Get("flipHorizontal", flipHorizontal);
            element.door.openingBase.reflected = flipHorizontal;

            bool flipVertical = false;
            doorData.Get("flipVertical", flipVertical);
            element.door.openingBase.oSide = flipVertical;

            // Library part (optional)
            GS::UniString libraryPartName;
            if (doorData.Get("libraryPartName", libraryPartName)) {
                API_LibPart libPart = {};
                GS::ucscpy(libPart.docu_UName, libraryPartName.ToUStr());

                if (ACAPI_LibraryPart_Search(&libPart, false, true) == NoError) {
                    element.door.openingBase.libInd = libPart.index;
                }
                delete libPart.location;
            }

            GSErrCode createErr = ACAPI_Element_Create(&element, &memo);
            ACAPI_DisposeElemMemoHdls(&memo);

            if (createErr == NoError) {
                GS::ObjectState doorResult;
                char guidStr[64];
                GS::Guid gsGuid = APIGuid2GSGuid(element.header.guid);
                gsGuid.ConvertToString(guidStr);
                doorResult.Add("guid", GS::UniString(guidStr));
                createdDoors.Push(doorResult);
            } else {
                GS::ObjectState errorObj;
                errorObj.Add("index", index);
                errorObj.Add("error", GS::UniString::Printf("Failed to create door (error code: %d)", createErr));
                errors.Push(errorObj);
            }

            ++index;
        }

        return NoError;
    });

    response.Add("succeeded", createdDoors.GetSize() > 0);
    if (createdDoors.GetSize() > 0) {
        response.Add("doors", createdDoors);
    }
    if (errors.GetSize() > 0) {
        response.Add("errors", errors);
    }

    return response;
}
