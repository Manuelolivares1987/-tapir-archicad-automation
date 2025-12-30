#include "CreateWindowsCommand.hpp"
#include "ObjectState.hpp"
#include "APIdefs.h"
#include "ACAPinc.h"

GS::String CreateWindowsCommand::GetName () const
{
    return "CreateWindows";
}

GS::Optional<GS::UniString> CreateWindowsCommand::GetInputParametersSchema () const
{
    return GS::UniString (R"({
        "type": "object",
        "properties": {
            "windowsData": {
                "type": "array",
                "description": "Array of data to create Windows.",
                "items": {
                    "type": "object",
                    "properties": {
                        "wallId": {
                            "type": "object",
                            "description": "The identifier of the wall element where the window will be placed.",
                            "properties": {
                                "guid": { "type": "string" }
                            },
                            "required": ["guid"]
                        },
                        "objLoc": {
                            "type": "number",
                            "description": "Location of the window along the wall reference line (0.0 to 1.0 ratio, or absolute distance in meters).",
                            "default": 0.5
                        },
                        "lower": {
                            "type": "number",
                            "description": "Height of the window sill from the floor level (meters).",
                            "default": 0.9
                        },
                        "height": {
                            "type": "number",
                            "description": "Height of the window opening (meters).",
                            "default": 1.2
                        },
                        "width": {
                            "type": "number",
                            "description": "Width of the window opening (meters).",
                            "default": 1.0
                        },
                        "flipHorizontal": {
                            "type": "boolean",
                            "description": "Mirror the window horizontally.",
                            "default": false
                        },
                        "flipVertical": {
                            "type": "boolean",
                            "description": "Mirror the window vertically.",
                            "default": false
                        },
                        "libraryPartName": {
                            "type": "string",
                            "description": "Name of the window library part to use. If not specified, the default window will be used."
                        }
                    },
                    "required": ["wallId"]
                },
                "minItems": 1
            }
        },
        "required": ["windowsData"]
    })");
}

GS::Optional<GS::UniString> CreateWindowsCommand::GetResponseSchema () const
{
    return GS::UniString (R"({
        "type": "object",
        "properties": {
            "succeeded": { "type": "boolean" },
            "windows": {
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

GS::ObjectState CreateWindowsCommand::Execute (
    const GS::ObjectState& parameters,
    GS::ProcessControl& /*processControl*/) const
{
    GS::ObjectState response;
    GS::Array<GS::ObjectState> createdWindows;
    GS::Array<GS::ObjectState> errors;

    GS::Array<GS::ObjectState> windowsData;
    if (!parameters.Get("windowsData", windowsData)) {
        response.Add("succeeded", false);
        return response;
    }

    ACAPI_CallUndoableCommand("Tapir: Create Windows", [&]() -> GSErrCode {
        Int32 index = 0;
        for (const GS::ObjectState& windowData : windowsData) {
            API_Element element = {};
            API_ElementMemo memo = {};
            API_Element wallElement = {};

            // Get wall GUID
            GS::ObjectState wallIdObj;
            if (!windowData.Get("wallId", wallIdObj)) {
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
            element.header.type = API_WindowID;
#else
            element.header.typeID = API_WindowID;
#endif

            if (ACAPI_Element_GetDefaults(&element, &memo) != NoError) {
                GS::ObjectState errorObj;
                errorObj.Add("index", index);
                errorObj.Add("error", GS::UniString("Failed to get window defaults"));
                errors.Push(errorObj);
                ++index;
                continue;
            }

            // Ensure we have a valid library part for the window
            if (element.window.openingBase.libInd == 0) {
                // Search for any available window in the library
                API_LibPart libPart = {};
                BNZeroMemory(&libPart, sizeof(API_LibPart));
                libPart.typeID = APILib_WindowID;

                if (ACAPI_LibraryPart_Search(&libPart, false, true) == NoError && libPart.index > 0) {
                    element.window.openingBase.libInd = libPart.index;
                    delete libPart.location;
                }
            }

            // Set window parameters
            element.window.owner = wallGuid;

            double objLoc = 0.5;
            windowData.Get("objLoc", objLoc);
            element.window.objLoc = objLoc;

            double lower = 0.9;
            windowData.Get("lower", lower);
            element.window.lower = lower;

            double height = 1.2;
            windowData.Get("height", height);
            element.window.openingBase.height = height;

            double width = 1.0;
            windowData.Get("width", width);
            element.window.openingBase.width = width;

            bool flipHorizontal = false;
            windowData.Get("flipHorizontal", flipHorizontal);
            element.window.openingBase.reflected = flipHorizontal;

            bool flipVertical = false;
            windowData.Get("flipVertical", flipVertical);
            element.window.openingBase.oSide = flipVertical;

            // Library part (optional)
            GS::UniString libraryPartName;
            if (windowData.Get("libraryPartName", libraryPartName)) {
                API_LibPart libPart = {};
                GS::ucscpy(libPart.docu_UName, libraryPartName.ToUStr());

                if (ACAPI_LibraryPart_Search(&libPart, false, true) == NoError) {
                    element.window.openingBase.libInd = libPart.index;
                }
                delete libPart.location;
            }

            GSErrCode createErr = ACAPI_Element_Create(&element, &memo);
            ACAPI_DisposeElemMemoHdls(&memo);

            if (createErr == NoError) {
                GS::ObjectState windowResult;
                char guidStr[64];
                GS::Guid gsGuid = APIGuid2GSGuid(element.header.guid);
                gsGuid.ConvertToString(guidStr);
                windowResult.Add("guid", GS::UniString(guidStr));
                createdWindows.Push(windowResult);
            } else {
                GS::ObjectState errorObj;
                errorObj.Add("index", index);
                errorObj.Add("error", GS::UniString::Printf("Failed to create window (error code: %d)", createErr));
                errors.Push(errorObj);
            }

            ++index;
        }

        return NoError;
    });

    response.Add("succeeded", createdWindows.GetSize() > 0);
    if (createdWindows.GetSize() > 0) {
        response.Add("windows", createdWindows);
    }
    if (errors.GetSize() > 0) {
        response.Add("errors", errors);
    }

    return response;
}
