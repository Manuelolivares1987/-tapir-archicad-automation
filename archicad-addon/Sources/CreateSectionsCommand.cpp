#include "CreateSectionsCommand.hpp"
#include "ObjectState.hpp"
#include "MigrationHelper.hpp"
#include <cmath>

// ============================================================================
// CreateSectionsCommand - Create section/cut planes
// ============================================================================

CreateSectionsCommand::CreateSectionsCommand ()
    : CommandBase (CommonSchema::Used)
{
}

GS::String CreateSectionsCommand::GetName () const
{
    return "CreateSections";
}

GS::Optional<GS::UniString> CreateSectionsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "sectionsData": {
                "type": "array",
                "description": "Array of data to create Sections.",
                "items": {
                    "type": "object",
                    "description": "The parameters of the new Section.",
                    "properties": {
                        "name": {
                            "type": "string",
                            "description": "The name of the section."
                        },
                        "id": {
                            "type": "string",
                            "description": "The ID string of the section."
                        },
                        "begC": {
                            "$ref": "#/Coordinate2D",
                            "description": "The begin coordinate of the section line."
                        },
                        "endC": {
                            "$ref": "#/Coordinate2D",
                            "description": "The end coordinate of the section line."
                        },
                        "depth": {
                            "type": "number",
                            "description": "The depth of the section (how far it looks). Default is 10.0"
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "name",
                        "begC",
                        "endC"
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "sectionsData"
        ]
    })";
}

GS::Optional<GS::UniString> CreateSectionsCommand::GetResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "sections": {
                "type": "array",
                "items": {
                    "type": "object",
                    "properties": {
                        "elementId": {
                            "$ref": "#/ElementId"
                        }
                    }
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "sections"
        ]
    })";
}

GS::ObjectState CreateSectionsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> sectionsData;
    parameters.Get ("sectionsData", sectionsData);

    GS::ObjectState response;
    const auto& sections = response.AddList<GS::ObjectState> ("sections");

    ACAPI_CallUndoableCommand ("Create Sections", [&] () -> GSErrCode {
        for (const GS::ObjectState& data : sectionsData) {
            API_Element element = {};
            API_ElementMemo memo = {};
            API_SubElement marker = {};

#ifdef ServerMainVers_2600
            element.header.type = API_CutPlaneID;
#else
            element.header.typeID = API_CutPlaneID;
#endif
            marker.subType = (API_SubElementType)(APISubElement_MainMarker);

            GSErrCode err = ACAPI_Element_GetDefaultsExt (&element, &memo, 1UL, &marker);
            if (err != NoError) {
                sections (CreateErrorResponse (err, "Failed to get section defaults"));
                continue;
            }

            // Set section name
            GS::UniString name;
            if (data.Get ("name", name)) {
                GS::ucsncpy (element.cutPlane.segment.cutPlName, name.ToUStr (), sizeof(element.cutPlane.segment.cutPlName) / sizeof(GS::uchar_t) - 1);
            }

            // Set section ID
            GS::UniString id;
            if (data.Get ("id", id)) {
                GS::ucsncpy (element.cutPlane.segment.cutPlIdStr, id.ToUStr (), sizeof(element.cutPlane.segment.cutPlIdStr) / sizeof(GS::uchar_t) - 1);
            }

            // Get coordinates
            GS::ObjectState begCOS, endCOS;
            if (!data.Get ("begC", begCOS) || !data.Get ("endC", endCOS)) {
                sections (CreateErrorResponse (APIERR_BADPARS, "Missing begC or endC coordinates"));
                continue;
            }

            API_Coord begC = Get2DCoordinateFromObjectState (begCOS);
            API_Coord endC = Get2DCoordinateFromObjectState (endCOS);

            // Setup main coordinates (the section line)
            memo.sectionSegmentMainCoords = (API_Coord*) BMpAll (2 * sizeof (API_Coord));
            memo.sectionSegmentMainCoords[0] = begC;
            memo.sectionSegmentMainCoords[1] = endC;
            element.cutPlane.segment.nMainCoord = 2;

            // Setup depth coordinates
            double depth = 10.0;
            data.Get ("depth", depth);

            // Calculate perpendicular direction for depth
            double dx = endC.x - begC.x;
            double dy = endC.y - begC.y;
            double len = sqrt (dx * dx + dy * dy);
            if (len > 0.0001) {
                // Perpendicular unit vector (rotated 90 degrees)
                double px = -dy / len;
                double py = dx / len;

                // Depth point is perpendicular to the line at the start point
                memo.sectionSegmentDepthCoords = (API_Coord*) BMpAll (2 * sizeof (API_Coord));
                memo.sectionSegmentDepthCoords[0].x = begC.x + px * depth;
                memo.sectionSegmentDepthCoords[0].y = begC.y + py * depth;
                memo.sectionSegmentDepthCoords[1].x = endC.x + px * depth;
                memo.sectionSegmentDepthCoords[1].y = endC.y + py * depth;
                element.cutPlane.segment.nDepthCoord = 2;
            }

            marker.subType = APISubElement_MainMarker;
            element.cutPlane.linkData.sourceMarker = true;
            marker.subElem.object.useObjPens = true;

            err = ACAPI_Element_CreateExt (&element, &memo, 1UL, &marker);

            ACAPI_DisposeElemMemoHdls (&memo);
            ACAPI_DisposeElemMemoHdls (&marker.memo);

            if (err != NoError) {
                sections (CreateErrorResponse (err, "Failed to create section"));
                continue;
            }

            sections (CreateElementIdObjectState (element.header.guid));
        }

        return NoError;
    });

    return response;
}

// ============================================================================
// CreateElevationsCommand - Create elevations
// ============================================================================

CreateElevationsCommand::CreateElevationsCommand ()
    : CommandBase (CommonSchema::Used)
{
}

GS::String CreateElevationsCommand::GetName () const
{
    return "CreateElevations";
}

GS::Optional<GS::UniString> CreateElevationsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elevationsData": {
                "type": "array",
                "description": "Array of data to create Elevations.",
                "items": {
                    "type": "object",
                    "description": "The parameters of the new Elevation.",
                    "properties": {
                        "name": {
                            "type": "string",
                            "description": "The name of the elevation."
                        },
                        "id": {
                            "type": "string",
                            "description": "The ID string of the elevation."
                        },
                        "begC": {
                            "$ref": "#/Coordinate2D",
                            "description": "The begin coordinate of the elevation line."
                        },
                        "endC": {
                            "$ref": "#/Coordinate2D",
                            "description": "The end coordinate of the elevation line."
                        },
                        "depth": {
                            "type": "number",
                            "description": "The depth of the elevation. Default is 100.0"
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "name",
                        "begC",
                        "endC"
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "elevationsData"
        ]
    })";
}

GS::Optional<GS::UniString> CreateElevationsCommand::GetResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elevations": {
                "type": "array",
                "items": {
                    "type": "object",
                    "properties": {
                        "elementId": {
                            "$ref": "#/ElementId"
                        }
                    }
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "elevations"
        ]
    })";
}

GS::ObjectState CreateElevationsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elevationsData;
    parameters.Get ("elevationsData", elevationsData);

    GS::ObjectState response;
    const auto& elevations = response.AddList<GS::ObjectState> ("elevations");

    ACAPI_CallUndoableCommand ("Create Elevations", [&] () -> GSErrCode {
        for (const GS::ObjectState& data : elevationsData) {
            API_Element element = {};
            API_ElementMemo memo = {};
            API_SubElement marker = {};

#ifdef ServerMainVers_2600
            element.header.type = API_ElevationID;
#else
            element.header.typeID = API_ElevationID;
#endif
            marker.subType = (API_SubElementType)(APISubElement_MainMarker);

            GSErrCode err = ACAPI_Element_GetDefaultsExt (&element, &memo, 1UL, &marker);
            if (err != NoError) {
                elevations (CreateErrorResponse (err, "Failed to get elevation defaults"));
                continue;
            }

            // Set elevation name
            GS::UniString name;
            if (data.Get ("name", name)) {
                GS::ucsncpy (element.elevation.segment.cutPlName, name.ToUStr (), sizeof(element.elevation.segment.cutPlName) / sizeof(GS::uchar_t) - 1);
            }

            // Set elevation ID
            GS::UniString id;
            if (data.Get ("id", id)) {
                GS::ucsncpy (element.elevation.segment.cutPlIdStr, id.ToUStr (), sizeof(element.elevation.segment.cutPlIdStr) / sizeof(GS::uchar_t) - 1);
            }

            // Get coordinates
            GS::ObjectState begCOS, endCOS;
            if (!data.Get ("begC", begCOS) || !data.Get ("endC", endCOS)) {
                elevations (CreateErrorResponse (APIERR_BADPARS, "Missing begC or endC coordinates"));
                continue;
            }

            API_Coord begC = Get2DCoordinateFromObjectState (begCOS);
            API_Coord endC = Get2DCoordinateFromObjectState (endCOS);

            // Setup main coordinates
            memo.sectionSegmentMainCoords = (API_Coord*) BMpAll (2 * sizeof (API_Coord));
            memo.sectionSegmentMainCoords[0] = begC;
            memo.sectionSegmentMainCoords[1] = endC;
            element.elevation.segment.nMainCoord = 2;

            // Setup depth
            double depth = 100.0;
            data.Get ("depth", depth);

            double dx = endC.x - begC.x;
            double dy = endC.y - begC.y;
            double len = sqrt (dx * dx + dy * dy);
            if (len > 0.0001) {
                double px = -dy / len;
                double py = dx / len;

                memo.sectionSegmentDepthCoords = (API_Coord*) BMpAll (2 * sizeof (API_Coord));
                memo.sectionSegmentDepthCoords[0].x = begC.x + px * depth;
                memo.sectionSegmentDepthCoords[0].y = begC.y + py * depth;
                memo.sectionSegmentDepthCoords[1].x = endC.x + px * depth;
                memo.sectionSegmentDepthCoords[1].y = endC.y + py * depth;
                element.elevation.segment.nDepthCoord = 2;
            }

            marker.subType = APISubElement_MainMarker;
            element.elevation.linkData.sourceMarker = true;
            marker.subElem.object.useObjPens = true;

            err = ACAPI_Element_CreateExt (&element, &memo, 1UL, &marker);

            ACAPI_DisposeElemMemoHdls (&memo);
            ACAPI_DisposeElemMemoHdls (&marker.memo);

            if (err != NoError) {
                elevations (CreateErrorResponse (err, "Failed to create elevation"));
                continue;
            }

            elevations (CreateElementIdObjectState (element.header.guid));
        }

        return NoError;
    });

    return response;
}
