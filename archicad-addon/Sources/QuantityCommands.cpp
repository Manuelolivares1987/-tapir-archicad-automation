#include "QuantityCommands.hpp"
#include "MigrationHelper.hpp"
#include "ObjectState.hpp"
#include "APIdefs.h"
#include "ACAPinc.h"

#include <cmath>
#include <map>

// ============================================================================
// Utility functions for quantity calculations
// ============================================================================

static double CalculatePolygonArea (API_Coord** coords, Int32 nCoords)
{
    if (coords == nullptr || nCoords < 3) return 0.0;

    double area = 0.0;
    for (Int32 i = 1; i < nCoords; ++i) {
        Int32 j = (i % (nCoords - 1)) + 1;
        area += (*coords)[i].x * (*coords)[j].y;
        area -= (*coords)[j].x * (*coords)[i].y;
    }
    return fabs(area) / 2.0;
}

static double CalculatePolygonPerimeter (API_Coord** coords, Int32 nCoords)
{
    if (coords == nullptr || nCoords < 3) return 0.0;

    double perimeter = 0.0;
    for (Int32 i = 1; i < nCoords; ++i) {
        Int32 j = (i % (nCoords - 1)) + 1;
        double dx = (*coords)[j].x - (*coords)[i].x;
        double dy = (*coords)[j].y - (*coords)[i].y;
        perimeter += sqrt(dx * dx + dy * dy);
    }
    return perimeter;
}

static double CalculateWallLength (const API_WallType& wall)
{
    double dx = wall.endC.x - wall.begC.x;
    double dy = wall.endC.y - wall.begC.y;
    double length = sqrt(dx * dx + dy * dy);

    // For curved walls, calculate arc length
    if (wall.type == APIWtyp_Normal && fabs(wall.angle) > 0.0001) {
        double radius = length / (2.0 * sin(fabs(wall.angle) / 2.0));
        length = radius * fabs(wall.angle);
    }

    return length;
}

static GS::UniString GetBuildingMaterialName (API_AttributeIndex bmIndex)
{
    API_Attribute attr = {};
    attr.header.typeID = API_BuildingMaterialID;
    attr.header.index = bmIndex;

    if (ACAPI_Attribute_Get(&attr) == NoError) {
        return GS::UniString(attr.header.name);
    }
    return GS::UniString("Unknown");
}

static GS::UniString GetCompositeName (API_AttributeIndex compIndex)
{
    API_Attribute attr = {};
    attr.header.typeID = API_CompWallID;
    attr.header.index = compIndex;

    if (ACAPI_Attribute_Get(&attr) == NoError) {
        return GS::UniString(attr.header.name);
    }
    return GS::UniString("Unknown");
}

// ============================================================================
// GetElementQuantitiesCommand
// ============================================================================

GS::String GetElementQuantitiesCommand::GetName () const
{
    return "GetElementQuantities";
}

GS::Optional<GS::UniString> GetElementQuantitiesCommand::GetInputParametersSchema () const
{
    return GS::UniString(R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            }
        },
        "additionalProperties": false,
        "required": ["elements"]
    })");
}

GS::Optional<GS::UniString> GetElementQuantitiesCommand::GetResponseSchema () const
{
    return GS::UniString(R"({
        "type": "object",
        "properties": {
            "elementQuantities": {
                "type": "array",
                "items": {
                    "type": "object",
                    "properties": {
                        "elementId": { "$ref": "#/ElementId" },
                        "elementType": { "type": "string" },
                        "area": { "type": "number", "description": "Surface area in m2" },
                        "volume": { "type": "number", "description": "Volume in m3" },
                        "length": { "type": "number", "description": "Length/perimeter in m" },
                        "height": { "type": "number", "description": "Height in m" },
                        "thickness": { "type": "number", "description": "Thickness in m" },
                        "netArea": { "type": "number", "description": "Net area (minus openings) in m2" },
                        "grossArea": { "type": "number", "description": "Gross area in m2" },
                        "openingsArea": { "type": "number", "description": "Total openings area in m2" }
                    }
                }
            }
        },
        "additionalProperties": false,
        "required": ["elementQuantities"]
    })");
}

GS::ObjectState GetElementQuantitiesCommand::Execute (
    const GS::ObjectState& parameters,
    GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get("elements", elements);

    GS::ObjectState response;
    const auto& elementQuantities = response.AddList<GS::ObjectState>("elementQuantities");

    for (const GS::ObjectState& elementOS : elements) {
        const GS::ObjectState* elementId = elementOS.Get("elementId");
        if (elementId == nullptr) {
            continue;
        }

        API_Element elem = {};
        elem.header.guid = GetGuidFromObjectState(*elementId);

        if (ACAPI_Element_Get(&elem) != NoError) {
            continue;
        }

        GS::ObjectState quantities;
        quantities.Add("elementId", CreateGuidObjectState(elem.header.guid));

        const API_ElemTypeID typeID = GetElemTypeId(elem.header);
        quantities.Add("elementType", GetElementTypeNonLocalizedName(typeID));

        API_ElementMemo memo = {};
        ACAPI_Element_GetMemo(elem.header.guid, &memo, APIMemoMask_Polygon);

        switch (typeID) {
            case API_WallID: {
                double length = CalculateWallLength(elem.wall);
                double height = elem.wall.height;
                double thickness = elem.wall.thickness;
                double grossArea = length * height;

                // Calculate openings area
                double openingsArea = 0.0;
                GS::Array<API_Guid> connectedElements;
                ACAPI_Grouping_GetConnectedElements(elem.header.guid, API_WindowID, &connectedElements);
                for (const API_Guid& winGuid : connectedElements) {
                    API_Element winElem = {};
                    winElem.header.guid = winGuid;
                    if (ACAPI_Element_Get(&winElem) == NoError) {
                        openingsArea += winElem.window.openingBase.width * winElem.window.openingBase.height;
                    }
                }
                ACAPI_Grouping_GetConnectedElements(elem.header.guid, API_DoorID, &connectedElements);
                for (const API_Guid& doorGuid : connectedElements) {
                    API_Element doorElem = {};
                    doorElem.header.guid = doorGuid;
                    if (ACAPI_Element_Get(&doorElem) == NoError) {
                        openingsArea += doorElem.door.openingBase.width * doorElem.door.openingBase.height;
                    }
                }

                double netArea = grossArea - openingsArea;
                double volume = netArea * thickness;

                quantities.Add("length", length);
                quantities.Add("height", height);
                quantities.Add("thickness", thickness);
                quantities.Add("grossArea", grossArea);
                quantities.Add("netArea", netArea);
                quantities.Add("openingsArea", openingsArea);
                quantities.Add("area", netArea);
                quantities.Add("volume", volume);
                break;
            }

            case API_SlabID: {
                double area = 0.0;
                double perimeter = 0.0;

                if (memo.coords != nullptr) {
                    area = CalculatePolygonArea(memo.coords, elem.slab.poly.nCoords);
                    perimeter = CalculatePolygonPerimeter(memo.coords, elem.slab.poly.nCoords);
                }

                double thickness = elem.slab.thickness;
                double volume = area * thickness;

                quantities.Add("area", area);
                quantities.Add("grossArea", area);
                quantities.Add("netArea", area);
                quantities.Add("volume", volume);
                quantities.Add("length", perimeter);
                quantities.Add("thickness", thickness);
                break;
            }

            case API_RoofID: {
                double area = 0.0;
                double perimeter = 0.0;

                if (elem.roof.roofClass == API_PlaneRoofID) {
                    if (memo.coords != nullptr) {
                        area = CalculatePolygonArea(memo.coords, elem.roof.u.planeRoof.poly.nCoords);
                        perimeter = CalculatePolygonPerimeter(memo.coords, elem.roof.u.planeRoof.poly.nCoords);
                    }
                    // Adjust for slope
                    double slopeAngle = elem.roof.u.planeRoof.angle;
                    if (fabs(slopeAngle) > 0.0001) {
                        area = area / cos(slopeAngle);
                    }
                    double thickness = elem.roof.shellBase.thickness;
                    double volume = area * thickness;

                    quantities.Add("thickness", thickness);
                    quantities.Add("volume", volume);
                } else {
                    // Multi-plane roof - use contour polygon
                    if (memo.coords != nullptr) {
                        area = CalculatePolygonArea(memo.coords, elem.roof.u.polyRoof.contourPolygon.nCoords);
                        perimeter = CalculatePolygonPerimeter(memo.coords, elem.roof.u.polyRoof.contourPolygon.nCoords);
                    }
                    double thickness = elem.roof.shellBase.thickness;
                    double volume = area * thickness;

                    quantities.Add("thickness", thickness);
                    quantities.Add("volume", volume);
                }

                quantities.Add("area", area);
                quantities.Add("grossArea", area);
                quantities.Add("netArea", area);
                quantities.Add("length", perimeter);
                break;
            }

            case API_BeamID: {
                double dx = elem.beam.endC.x - elem.beam.begC.x;
                double dy = elem.beam.endC.y - elem.beam.begC.y;
                double length = sqrt(dx * dx + dy * dy);

                // Adjust for slant
                if (elem.beam.isSlanted && fabs(elem.beam.slantAngle) > 0.0001) {
                    length = length / cos(elem.beam.slantAngle);
                }

                // Use bounding box for beam cross-section dimensions (AC28+ API change)
                API_Box3D box3D = {};
                ACAPI_Element_CalcBounds(&elem.header, &box3D);
                double beamHeight = box3D.zMax - box3D.zMin;
                double beamWidth = fmin(box3D.xMax - box3D.xMin, box3D.yMax - box3D.yMin);
                if (beamWidth > length * 0.9) {
                    // Swap if beam is along Y axis
                    beamWidth = fmax(box3D.xMax - box3D.xMin, box3D.yMax - box3D.yMin);
                    beamWidth = fmin(beamWidth, beamHeight);
                }

                double area = beamHeight * beamWidth;
                double volume = area * length;
                double surfaceArea = 2 * (beamHeight + beamWidth) * length + 2 * area;

                quantities.Add("length", length);
                quantities.Add("height", beamHeight);
                quantities.Add("thickness", beamWidth);
                quantities.Add("area", surfaceArea);
                quantities.Add("volume", volume);
                break;
            }

            case API_ColumnID: {
                double height = elem.column.height;
                // Columns can be circular or rectangular
                double area = 0.0;
                double volume = 0.0;
                double perimeter = 0.0;

                // Use bounding box for estimation
                API_Box3D box3D = {};
                ACAPI_Element_CalcBounds(&elem.header, &box3D);
                double dx = box3D.xMax - box3D.xMin;
                double dy = box3D.yMax - box3D.yMin;

                if (fabs(dx - dy) < 0.01) {
                    // Likely circular
                    double radius = dx / 2.0;
                    area = 3.14159265359 * radius * radius;
                    perimeter = 2.0 * 3.14159265359 * radius;
                } else {
                    // Rectangular
                    area = dx * dy;
                    perimeter = 2 * (dx + dy);
                }

                volume = area * height;
                double surfaceArea = perimeter * height + 2 * area;

                quantities.Add("length", perimeter);
                quantities.Add("height", height);
                quantities.Add("area", surfaceArea);
                quantities.Add("volume", volume);
                break;
            }

            case API_ZoneID: {
                double area = 0.0;
                double perimeter = 0.0;

                if (memo.coords != nullptr) {
                    area = CalculatePolygonArea(memo.coords, elem.zone.poly.nCoords);
                    perimeter = CalculatePolygonPerimeter(memo.coords, elem.zone.poly.nCoords);
                }

                quantities.Add("area", area);
                quantities.Add("length", perimeter);
                break;
            }

            case API_ShellID: {
                double thickness = elem.shell.shellBase.thickness;

                // Shells are complex - use bounding box for estimation
                API_Box3D box3D = {};
                ACAPI_Element_CalcBounds(&elem.header, &box3D);
                double dx = box3D.xMax - box3D.xMin;
                double dy = box3D.yMax - box3D.yMin;

                // Estimate surface area
                double area = dx * dy;
                double volume = area * thickness;

                quantities.Add("area", area);
                quantities.Add("volume", volume);
                quantities.Add("thickness", thickness);
                break;
            }

            default: {
                // For other element types, use bounding box
                API_Box3D box3D = {};
                if (ACAPI_Element_CalcBounds(&elem.header, &box3D) == NoError) {
                    double dx = box3D.xMax - box3D.xMin;
                    double dy = box3D.yMax - box3D.yMin;
                    double dz = box3D.zMax - box3D.zMin;

                    quantities.Add("area", dx * dy);
                    quantities.Add("volume", dx * dy * dz);
                    quantities.Add("height", dz);
                }
                break;
            }
        }

        ACAPI_DisposeElemMemoHdls(&memo);
        elementQuantities(quantities);
    }

    return response;
}

// ============================================================================
// GetWallQuantitiesCommand
// ============================================================================

GS::String GetWallQuantitiesCommand::GetName () const
{
    return "GetWallQuantities";
}

GS::Optional<GS::UniString> GetWallQuantitiesCommand::GetInputParametersSchema () const
{
    return GS::UniString(R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "Wall elements to get quantities for. If empty, gets all walls."
            }
        },
        "additionalProperties": false,
        "required": []
    })");
}

GS::Optional<GS::UniString> GetWallQuantitiesCommand::GetResponseSchema () const
{
    return GS::UniString(R"({
        "type": "object",
        "properties": {
            "wallQuantities": {
                "type": "array",
                "items": {
                    "type": "object",
                    "properties": {
                        "elementId": { "$ref": "#/ElementId" },
                        "length": { "type": "number", "description": "Wall length in m" },
                        "height": { "type": "number", "description": "Wall height in m" },
                        "thickness": { "type": "number", "description": "Wall thickness in m" },
                        "grossSideArea": { "type": "number", "description": "Gross side surface area in m2" },
                        "netSideArea": { "type": "number", "description": "Net side surface area (minus openings) in m2" },
                        "openingsArea": { "type": "number", "description": "Total area of openings in m2" },
                        "volume": { "type": "number", "description": "Wall volume in m3" },
                        "netVolume": { "type": "number", "description": "Net volume (minus openings) in m3" },
                        "doorsCount": { "type": "integer", "description": "Number of doors in wall" },
                        "windowsCount": { "type": "integer", "description": "Number of windows in wall" },
                        "perimeter": { "type": "number", "description": "Perimeter (2*length + 2*height) in m" },
                        "surfaceMaterial": { "type": "string", "description": "Surface/finish material name" },
                        "coreMaterial": { "type": "string", "description": "Core/structural material name" },
                        "compositeName": { "type": "string", "description": "Composite structure name if applicable" },
                        "floorIndex": { "type": "integer" }
                    }
                }
            },
            "totals": {
                "type": "object",
                "properties": {
                    "totalLength": { "type": "number" },
                    "totalGrossArea": { "type": "number" },
                    "totalNetArea": { "type": "number" },
                    "totalVolume": { "type": "number" },
                    "totalOpeningsArea": { "type": "number" },
                    "wallCount": { "type": "integer" },
                    "doorsCount": { "type": "integer" },
                    "windowsCount": { "type": "integer" }
                }
            }
        },
        "additionalProperties": false,
        "required": ["wallQuantities", "totals"]
    })");
}

GS::ObjectState GetWallQuantitiesCommand::Execute (
    const GS::ObjectState& parameters,
    GS::ProcessControl& /*processControl*/) const
{
    GS::ObjectState response;
    const auto& wallQuantities = response.AddList<GS::ObjectState>("wallQuantities");

    // Get wall elements
    GS::Array<GS::ObjectState> elements;
    bool hasElements = parameters.Get("elements", elements) && !elements.IsEmpty();

    GS::Array<API_Guid> wallGuids;

    if (hasElements) {
        for (const GS::ObjectState& elementOS : elements) {
            const GS::ObjectState* elementId = elementOS.Get("elementId");
            if (elementId != nullptr) {
                wallGuids.Push(GetGuidFromObjectState(*elementId));
            }
        }
    } else {
        // Get all walls
        ACAPI_Element_GetElemList(API_WallID, &wallGuids);
    }

    // Totals
    double totalLength = 0.0;
    double totalGrossArea = 0.0;
    double totalNetArea = 0.0;
    double totalVolume = 0.0;
    double totalOpeningsArea = 0.0;
    Int32 totalDoors = 0;
    Int32 totalWindows = 0;

    for (const API_Guid& wallGuid : wallGuids) {
        API_Element elem = {};
        elem.header.guid = wallGuid;

        if (ACAPI_Element_Get(&elem) != NoError) {
            continue;
        }

        if (GetElemTypeId(elem.header) != API_WallID) {
            continue;
        }

        GS::ObjectState quantities;
        quantities.Add("elementId", CreateGuidObjectState(elem.header.guid));
        quantities.Add("floorIndex", (Int32)elem.header.floorInd);

        double length = CalculateWallLength(elem.wall);
        double height = elem.wall.height;
        double thickness = elem.wall.thickness;

        if (elem.wall.type == APIWtyp_Trapez) {
            thickness = (elem.wall.thickness + elem.wall.thickness1) / 2.0;
        }

        double grossArea = length * height;

        // Count and calculate openings
        double openingsArea = 0.0;
        Int32 doorsCount = 0;
        Int32 windowsCount = 0;

        GS::Array<API_Guid> connectedElements;

        // Windows
        ACAPI_Grouping_GetConnectedElements(wallGuid, API_WindowID, &connectedElements);
        windowsCount = (Int32)connectedElements.GetSize();
        for (const API_Guid& winGuid : connectedElements) {
            API_Element winElem = {};
            winElem.header.guid = winGuid;
            if (ACAPI_Element_Get(&winElem) == NoError) {
                openingsArea += winElem.window.openingBase.width * winElem.window.openingBase.height;
            }
        }

        // Doors
        connectedElements.Clear();
        ACAPI_Grouping_GetConnectedElements(wallGuid, API_DoorID, &connectedElements);
        doorsCount = (Int32)connectedElements.GetSize();
        for (const API_Guid& doorGuid : connectedElements) {
            API_Element doorElem = {};
            doorElem.header.guid = doorGuid;
            if (ACAPI_Element_Get(&doorElem) == NoError) {
                openingsArea += doorElem.door.openingBase.width * doorElem.door.openingBase.height;
            }
        }

        double netArea = grossArea - openingsArea;
        double volume = grossArea * thickness;
        double netVolume = netArea * thickness;
        double perimeter = 2 * length + 2 * height;

        quantities.Add("length", length);
        quantities.Add("height", height);
        quantities.Add("thickness", thickness);
        quantities.Add("grossSideArea", grossArea);
        quantities.Add("netSideArea", netArea);
        quantities.Add("openingsArea", openingsArea);
        quantities.Add("volume", volume);
        quantities.Add("netVolume", netVolume);
        quantities.Add("perimeter", perimeter);
        quantities.Add("doorsCount", doorsCount);
        quantities.Add("windowsCount", windowsCount);

        // Material info
        if (elem.wall.modelElemStructureType == API_CompositeStructure) {
            quantities.Add("compositeName", GetCompositeName(elem.wall.composite));
        } else {
            quantities.Add("coreMaterial", GetBuildingMaterialName(elem.wall.buildingMaterial));
        }

        wallQuantities(quantities);

        // Accumulate totals
        totalLength += length;
        totalGrossArea += grossArea;
        totalNetArea += netArea;
        totalVolume += netVolume;
        totalOpeningsArea += openingsArea;
        totalDoors += doorsCount;
        totalWindows += windowsCount;
    }

    // Add totals
    GS::ObjectState totals;
    totals.Add("totalLength", totalLength);
    totals.Add("totalGrossArea", totalGrossArea);
    totals.Add("totalNetArea", totalNetArea);
    totals.Add("totalVolume", totalVolume);
    totals.Add("totalOpeningsArea", totalOpeningsArea);
    totals.Add("wallCount", (Int32)wallGuids.GetSize());
    totals.Add("doorsCount", totalDoors);
    totals.Add("windowsCount", totalWindows);

    response.Add("totals", totals);

    return response;
}

// ============================================================================
// GetSlabQuantitiesCommand
// ============================================================================

GS::String GetSlabQuantitiesCommand::GetName () const
{
    return "GetSlabQuantities";
}

GS::Optional<GS::UniString> GetSlabQuantitiesCommand::GetInputParametersSchema () const
{
    return GS::UniString(R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "Slab elements to get quantities for. If empty, gets all slabs."
            }
        },
        "additionalProperties": false,
        "required": []
    })");
}

GS::Optional<GS::UniString> GetSlabQuantitiesCommand::GetResponseSchema () const
{
    return GS::UniString(R"({
        "type": "object",
        "properties": {
            "slabQuantities": {
                "type": "array",
                "items": {
                    "type": "object",
                    "properties": {
                        "elementId": { "$ref": "#/ElementId" },
                        "topSurfaceArea": { "type": "number", "description": "Top surface area in m2" },
                        "bottomSurfaceArea": { "type": "number", "description": "Bottom surface area in m2" },
                        "edgeArea": { "type": "number", "description": "Edge surface area in m2" },
                        "volume": { "type": "number", "description": "Volume in m3" },
                        "thickness": { "type": "number", "description": "Thickness in m" },
                        "perimeter": { "type": "number", "description": "Perimeter in m" },
                        "holesArea": { "type": "number", "description": "Total holes area in m2" },
                        "holesCount": { "type": "integer", "description": "Number of holes" },
                        "coreMaterial": { "type": "string" },
                        "compositeName": { "type": "string" },
                        "floorIndex": { "type": "integer" }
                    }
                }
            },
            "totals": {
                "type": "object",
                "properties": {
                    "totalTopArea": { "type": "number" },
                    "totalVolume": { "type": "number" },
                    "totalPerimeter": { "type": "number" },
                    "slabCount": { "type": "integer" }
                }
            }
        },
        "additionalProperties": false,
        "required": ["slabQuantities", "totals"]
    })");
}

GS::ObjectState GetSlabQuantitiesCommand::Execute (
    const GS::ObjectState& parameters,
    GS::ProcessControl& /*processControl*/) const
{
    GS::ObjectState response;
    const auto& slabQuantities = response.AddList<GS::ObjectState>("slabQuantities");

    GS::Array<GS::ObjectState> elements;
    bool hasElements = parameters.Get("elements", elements) && !elements.IsEmpty();

    GS::Array<API_Guid> slabGuids;

    if (hasElements) {
        for (const GS::ObjectState& elementOS : elements) {
            const GS::ObjectState* elementId = elementOS.Get("elementId");
            if (elementId != nullptr) {
                slabGuids.Push(GetGuidFromObjectState(*elementId));
            }
        }
    } else {
        ACAPI_Element_GetElemList(API_SlabID, &slabGuids);
    }

    double totalTopArea = 0.0;
    double totalVolume = 0.0;
    double totalPerimeter = 0.0;

    for (const API_Guid& slabGuid : slabGuids) {
        API_Element elem = {};
        elem.header.guid = slabGuid;

        if (ACAPI_Element_Get(&elem) != NoError) {
            continue;
        }

        if (GetElemTypeId(elem.header) != API_SlabID) {
            continue;
        }

        API_ElementMemo memo = {};
        ACAPI_Element_GetMemo(elem.header.guid, &memo, APIMemoMask_Polygon);

        GS::ObjectState quantities;
        quantities.Add("elementId", CreateGuidObjectState(elem.header.guid));
        quantities.Add("floorIndex", (Int32)elem.header.floorInd);

        double topArea = 0.0;
        double perimeter = 0.0;

        if (memo.coords != nullptr) {
            topArea = CalculatePolygonArea(memo.coords, elem.slab.poly.nCoords);
            perimeter = CalculatePolygonPerimeter(memo.coords, elem.slab.poly.nCoords);
        }

        // Calculate holes
        double holesArea = 0.0;
        Int32 holesCount = elem.slab.poly.nSubPolys - 1;
        if (holesCount < 0) holesCount = 0;

        double thickness = elem.slab.thickness;
        double volume = topArea * thickness;
        double edgeArea = perimeter * thickness;

        quantities.Add("topSurfaceArea", topArea);
        quantities.Add("bottomSurfaceArea", topArea);
        quantities.Add("edgeArea", edgeArea);
        quantities.Add("volume", volume);
        quantities.Add("thickness", thickness);
        quantities.Add("perimeter", perimeter);
        quantities.Add("holesArea", holesArea);
        quantities.Add("holesCount", holesCount);

        // Material info
        if (elem.slab.modelElemStructureType == API_CompositeStructure) {
            quantities.Add("compositeName", GetCompositeName(elem.slab.composite));
        } else {
            quantities.Add("coreMaterial", GetBuildingMaterialName(elem.slab.buildingMaterial));
        }

        ACAPI_DisposeElemMemoHdls(&memo);
        slabQuantities(quantities);

        totalTopArea += topArea;
        totalVolume += volume;
        totalPerimeter += perimeter;
    }

    GS::ObjectState totals;
    totals.Add("totalTopArea", totalTopArea);
    totals.Add("totalVolume", totalVolume);
    totals.Add("totalPerimeter", totalPerimeter);
    totals.Add("slabCount", (Int32)slabGuids.GetSize());

    response.Add("totals", totals);

    return response;
}

// ============================================================================
// GetRoofQuantitiesCommand
// ============================================================================

GS::String GetRoofQuantitiesCommand::GetName () const
{
    return "GetRoofQuantities";
}

GS::Optional<GS::UniString> GetRoofQuantitiesCommand::GetInputParametersSchema () const
{
    return GS::UniString(R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "Roof elements to get quantities for. If empty, gets all roofs."
            }
        },
        "additionalProperties": false,
        "required": []
    })");
}

GS::Optional<GS::UniString> GetRoofQuantitiesCommand::GetResponseSchema () const
{
    return GS::UniString(R"({
        "type": "object",
        "properties": {
            "roofQuantities": {
                "type": "array",
                "items": {
                    "type": "object",
                    "properties": {
                        "elementId": { "$ref": "#/ElementId" },
                        "roofType": { "type": "string" },
                        "surfaceArea": { "type": "number", "description": "Actual surface area (with slope) in m2" },
                        "projectedArea": { "type": "number", "description": "Projected/plan area in m2" },
                        "volume": { "type": "number", "description": "Volume in m3" },
                        "thickness": { "type": "number", "description": "Thickness in m" },
                        "perimeter": { "type": "number", "description": "Perimeter in m" },
                        "slope": { "type": "number", "description": "Slope angle in degrees" },
                        "ridgeLength": { "type": "number", "description": "Ridge length in m" },
                        "eaveLength": { "type": "number", "description": "Eave length in m" },
                        "floorIndex": { "type": "integer" }
                    }
                }
            },
            "totals": {
                "type": "object",
                "properties": {
                    "totalSurfaceArea": { "type": "number" },
                    "totalProjectedArea": { "type": "number" },
                    "totalVolume": { "type": "number" },
                    "roofCount": { "type": "integer" }
                }
            }
        },
        "additionalProperties": false,
        "required": ["roofQuantities", "totals"]
    })");
}

GS::ObjectState GetRoofQuantitiesCommand::Execute (
    const GS::ObjectState& parameters,
    GS::ProcessControl& /*processControl*/) const
{
    GS::ObjectState response;
    const auto& roofQuantities = response.AddList<GS::ObjectState>("roofQuantities");

    GS::Array<GS::ObjectState> elements;
    bool hasElements = parameters.Get("elements", elements) && !elements.IsEmpty();

    GS::Array<API_Guid> roofGuids;

    if (hasElements) {
        for (const GS::ObjectState& elementOS : elements) {
            const GS::ObjectState* elementId = elementOS.Get("elementId");
            if (elementId != nullptr) {
                roofGuids.Push(GetGuidFromObjectState(*elementId));
            }
        }
    } else {
        ACAPI_Element_GetElemList(API_RoofID, &roofGuids);
    }

    double totalSurfaceArea = 0.0;
    double totalProjectedArea = 0.0;
    double totalVolume = 0.0;

    for (const API_Guid& roofGuid : roofGuids) {
        API_Element elem = {};
        elem.header.guid = roofGuid;

        if (ACAPI_Element_Get(&elem) != NoError) {
            continue;
        }

        if (GetElemTypeId(elem.header) != API_RoofID) {
            continue;
        }

        API_ElementMemo memo = {};
        ACAPI_Element_GetMemo(elem.header.guid, &memo, APIMemoMask_Polygon);

        GS::ObjectState quantities;
        quantities.Add("elementId", CreateGuidObjectState(elem.header.guid));
        quantities.Add("floorIndex", (Int32)elem.header.floorInd);

        double projectedArea = 0.0;
        double perimeter = 0.0;
        double surfaceArea = 0.0;
        double thickness = 0.0;
        double slopeDegrees = 0.0;

        if (elem.roof.roofClass == API_PlaneRoofID) {
            quantities.Add("roofType", GS::UniString("SinglePlane"));

            if (memo.coords != nullptr) {
                projectedArea = CalculatePolygonArea(memo.coords, elem.roof.u.planeRoof.poly.nCoords);
                perimeter = CalculatePolygonPerimeter(memo.coords, elem.roof.u.planeRoof.poly.nCoords);
            }

            double slopeRad = elem.roof.u.planeRoof.angle;
            slopeDegrees = slopeRad * 180.0 / 3.14159265359;

            if (fabs(slopeRad) > 0.0001) {
                surfaceArea = projectedArea / cos(slopeRad);
            } else {
                surfaceArea = projectedArea;
            }

            thickness = elem.roof.shellBase.thickness;

        } else {
            quantities.Add("roofType", GS::UniString("MultiPlane"));

            if (memo.coords != nullptr) {
                projectedArea = CalculatePolygonArea(memo.coords, elem.roof.u.polyRoof.contourPolygon.nCoords);
                perimeter = CalculatePolygonPerimeter(memo.coords, elem.roof.u.polyRoof.contourPolygon.nCoords);
            }

            // Multi-plane roofs have variable slopes - estimate surface area
            surfaceArea = projectedArea * 1.15; // Rough estimate with 15% increase
            thickness = elem.roof.shellBase.thickness;
        }

        double volume = surfaceArea * thickness;

        quantities.Add("surfaceArea", surfaceArea);
        quantities.Add("projectedArea", projectedArea);
        quantities.Add("volume", volume);
        quantities.Add("thickness", thickness);
        quantities.Add("perimeter", perimeter);
        quantities.Add("slope", slopeDegrees);
        quantities.Add("eaveLength", perimeter);

        ACAPI_DisposeElemMemoHdls(&memo);
        roofQuantities(quantities);

        totalSurfaceArea += surfaceArea;
        totalProjectedArea += projectedArea;
        totalVolume += volume;
    }

    GS::ObjectState totals;
    totals.Add("totalSurfaceArea", totalSurfaceArea);
    totals.Add("totalProjectedArea", totalProjectedArea);
    totals.Add("totalVolume", totalVolume);
    totals.Add("roofCount", (Int32)roofGuids.GetSize());

    response.Add("totals", totals);

    return response;
}

// ============================================================================
// GetMaterialTakeoffCommand
// ============================================================================

GS::String GetMaterialTakeoffCommand::GetName () const
{
    return "GetMaterialTakeoff";
}

GS::Optional<GS::UniString> GetMaterialTakeoffCommand::GetInputParametersSchema () const
{
    return GS::UniString(R"({
        "type": "object",
        "properties": {
            "elementTypes": {
                "type": "array",
                "description": "Element types to include. If empty, includes all types.",
                "items": {
                    "$ref": "#/ElementType"
                }
            },
            "groupBy": {
                "type": "string",
                "description": "Group results by: 'material', 'elementType', or 'floor'",
                "enum": ["material", "elementType", "floor"],
                "default": "material"
            }
        },
        "additionalProperties": false,
        "required": []
    })");
}

GS::Optional<GS::UniString> GetMaterialTakeoffCommand::GetResponseSchema () const
{
    return GS::UniString(R"({
        "type": "object",
        "properties": {
            "materials": {
                "type": "array",
                "items": {
                    "type": "object",
                    "properties": {
                        "name": { "type": "string" },
                        "volume": { "type": "number", "description": "Total volume in m3" },
                        "area": { "type": "number", "description": "Total area in m2" },
                        "elementCount": { "type": "integer" },
                        "elementTypes": {
                            "type": "array",
                            "items": { "type": "string" }
                        }
                    }
                }
            },
            "summary": {
                "type": "object",
                "properties": {
                    "totalVolume": { "type": "number" },
                    "totalArea": { "type": "number" },
                    "materialCount": { "type": "integer" },
                    "elementCount": { "type": "integer" }
                }
            }
        },
        "additionalProperties": false,
        "required": ["materials", "summary"]
    })");
}

GS::ObjectState GetMaterialTakeoffCommand::Execute (
    const GS::ObjectState& parameters,
    GS::ProcessControl& /*processControl*/) const
{
    GS::ObjectState response;

    // Get element types to process
    GS::Array<GS::UniString> elementTypes;
    parameters.Get("elementTypes", elementTypes);

    GS::Array<API_ElemTypeID> typesToProcess;
    if (elementTypes.IsEmpty()) {
        typesToProcess.Push(API_WallID);
        typesToProcess.Push(API_SlabID);
        typesToProcess.Push(API_RoofID);
        typesToProcess.Push(API_BeamID);
        typesToProcess.Push(API_ColumnID);
    } else {
        for (const GS::UniString& typeStr : elementTypes) {
            typesToProcess.Push(GetElementTypeFromNonLocalizedName(typeStr));
        }
    }

    // Material data structure
    struct MaterialData {
        double volume = 0.0;
        double area = 0.0;
        Int32 elementCount = 0;
        std::map<GS::UniString, bool> elementTypes;
    };

    std::map<GS::UniString, MaterialData> materialMap;
    Int32 totalElementCount = 0;

    for (API_ElemTypeID typeID : typesToProcess) {
        GS::Array<API_Guid> elemGuids;
        ACAPI_Element_GetElemList(typeID, &elemGuids);

        for (const API_Guid& elemGuid : elemGuids) {
            API_Element elem = {};
            elem.header.guid = elemGuid;

            if (ACAPI_Element_Get(&elem) != NoError) {
                continue;
            }

            GS::UniString materialName = "Unknown";
            double volume = 0.0;
            double area = 0.0;

            API_ElemTypeID actualTypeID = GetElemTypeId(elem.header);
            GS::UniString typeName = GetElementTypeNonLocalizedName(actualTypeID);

            switch (actualTypeID) {
                case API_WallID: {
                    if (elem.wall.modelElemStructureType == API_CompositeStructure) {
                        materialName = GetCompositeName(elem.wall.composite);
                    } else {
                        materialName = GetBuildingMaterialName(elem.wall.buildingMaterial);
                    }
                    double length = CalculateWallLength(elem.wall);
                    area = length * elem.wall.height;
                    volume = area * elem.wall.thickness;
                    break;
                }

                case API_SlabID: {
                    if (elem.slab.modelElemStructureType == API_CompositeStructure) {
                        materialName = GetCompositeName(elem.slab.composite);
                    } else {
                        materialName = GetBuildingMaterialName(elem.slab.buildingMaterial);
                    }
                    API_ElementMemo memo = {};
                    ACAPI_Element_GetMemo(elem.header.guid, &memo, APIMemoMask_Polygon);
                    if (memo.coords != nullptr) {
                        area = CalculatePolygonArea(memo.coords, elem.slab.poly.nCoords);
                    }
                    ACAPI_DisposeElemMemoHdls(&memo);
                    volume = area * elem.slab.thickness;
                    break;
                }

                case API_RoofID: {
                    if (elem.roof.roofClass == API_PlaneRoofID) {
                        if (elem.roof.shellBase.modelElemStructureType == API_CompositeStructure) {
                            materialName = GetCompositeName(elem.roof.shellBase.composite);
                        } else {
                            materialName = GetBuildingMaterialName(elem.roof.shellBase.buildingMaterial);
                        }
                        API_ElementMemo memo = {};
                        ACAPI_Element_GetMemo(elem.header.guid, &memo, APIMemoMask_Polygon);
                        if (memo.coords != nullptr) {
                            area = CalculatePolygonArea(memo.coords, elem.roof.u.planeRoof.poly.nCoords);
                        }
                        ACAPI_DisposeElemMemoHdls(&memo);
                        volume = area * elem.roof.shellBase.thickness;
                    } else {
                        materialName = "Multi-plane Roof";
                        API_Box3D box3D = {};
                        ACAPI_Element_CalcBounds(&elem.header, &box3D);
                        area = (box3D.xMax - box3D.xMin) * (box3D.yMax - box3D.yMin);
                        volume = area * elem.roof.shellBase.thickness;
                    }
                    break;
                }

                case API_BeamID: {
                    // Beam material and dimensions are now in segment data (AC28+ API change)
                    // Use bounding box for estimation
                    materialName = "Beam";
                    double dx = elem.beam.endC.x - elem.beam.begC.x;
                    double dy = elem.beam.endC.y - elem.beam.begC.y;
                    double length = sqrt(dx * dx + dy * dy);
                    API_Box3D box3D = {};
                    ACAPI_Element_CalcBounds(&elem.header, &box3D);
                    double beamHeight = box3D.zMax - box3D.zMin;
                    double beamWidth = fmin(box3D.xMax - box3D.xMin, box3D.yMax - box3D.yMin);
                    area = beamHeight * beamWidth;
                    volume = area * length;
                    break;
                }

                case API_ColumnID: {
                    // Column material is now in segment data (AC28+ API change)
                    materialName = "Column";
                    API_Box3D box3D = {};
                    ACAPI_Element_CalcBounds(&elem.header, &box3D);
                    area = (box3D.xMax - box3D.xMin) * (box3D.yMax - box3D.yMin);
                    volume = area * elem.column.height;
                    break;
                }

                default:
                    continue;
            }

            // Add to material map
            MaterialData& data = materialMap[materialName];
            data.volume += volume;
            data.area += area;
            data.elementCount++;
            data.elementTypes[typeName] = true;
            totalElementCount++;
        }
    }

    // Build response
    const auto& materials = response.AddList<GS::ObjectState>("materials");
    double totalVolume = 0.0;
    double totalArea = 0.0;

    for (const auto& pair : materialMap) {
        GS::ObjectState materialOS;
        materialOS.Add("name", pair.first);
        materialOS.Add("volume", pair.second.volume);
        materialOS.Add("area", pair.second.area);
        materialOS.Add("elementCount", pair.second.elementCount);

        const auto& typesList = materialOS.AddList<GS::UniString>("elementTypes");
        for (const auto& typePair : pair.second.elementTypes) {
            typesList(typePair.first);
        }

        materials(materialOS);

        totalVolume += pair.second.volume;
        totalArea += pair.second.area;
    }

    GS::ObjectState summary;
    summary.Add("totalVolume", totalVolume);
    summary.Add("totalArea", totalArea);
    summary.Add("materialCount", (Int32)materialMap.size());
    summary.Add("elementCount", totalElementCount);

    response.Add("summary", summary);

    return response;
}

// ============================================================================
// GetBuildingTotalsCommand
// ============================================================================

GS::String GetBuildingTotalsCommand::GetName () const
{
    return "GetBuildingTotals";
}

GS::Optional<GS::UniString> GetBuildingTotalsCommand::GetInputParametersSchema () const
{
    return GS::UniString(R"({
        "type": "object",
        "properties": {
            "includeByFloor": {
                "type": "boolean",
                "description": "Include breakdown by floor",
                "default": true
            }
        },
        "additionalProperties": false,
        "required": []
    })");
}

GS::Optional<GS::UniString> GetBuildingTotalsCommand::GetResponseSchema () const
{
    return GS::UniString(R"({
        "type": "object",
        "properties": {
            "building": {
                "type": "object",
                "properties": {
                    "totalWallLength": { "type": "number", "description": "Total wall length in m" },
                    "totalWallArea": { "type": "number", "description": "Total wall area in m2" },
                    "totalWallVolume": { "type": "number", "description": "Total wall volume in m3" },
                    "wallCount": { "type": "integer" },
                    "totalSlabArea": { "type": "number", "description": "Total slab area in m2" },
                    "totalSlabVolume": { "type": "number", "description": "Total slab volume in m3" },
                    "slabCount": { "type": "integer" },
                    "totalRoofArea": { "type": "number", "description": "Total roof area in m2" },
                    "totalRoofVolume": { "type": "number", "description": "Total roof volume in m3" },
                    "roofCount": { "type": "integer" },
                    "totalBeamLength": { "type": "number", "description": "Total beam length in m" },
                    "totalBeamVolume": { "type": "number", "description": "Total beam volume in m3" },
                    "beamCount": { "type": "integer" },
                    "totalColumnVolume": { "type": "number", "description": "Total column volume in m3" },
                    "columnCount": { "type": "integer" },
                    "totalZoneArea": { "type": "number", "description": "Total zone area in m2" },
                    "zoneCount": { "type": "integer" },
                    "doorsCount": { "type": "integer" },
                    "windowsCount": { "type": "integer" },
                    "totalOpeningsArea": { "type": "number", "description": "Total openings area in m2" },
                    "grossFloorArea": { "type": "number", "description": "Gross floor area in m2" },
                    "totalVolume": { "type": "number", "description": "Total building volume in m3" }
                }
            },
            "byFloor": {
                "type": "array",
                "items": {
                    "type": "object",
                    "properties": {
                        "floorIndex": { "type": "integer" },
                        "floorName": { "type": "string" },
                        "wallArea": { "type": "number" },
                        "slabArea": { "type": "number" },
                        "zoneArea": { "type": "number" },
                        "elementCount": { "type": "integer" }
                    }
                }
            }
        },
        "additionalProperties": false,
        "required": ["building"]
    })");
}

GS::ObjectState GetBuildingTotalsCommand::Execute (
    const GS::ObjectState& parameters,
    GS::ProcessControl& /*processControl*/) const
{
    GS::ObjectState response;
    GS::ObjectState building;

    bool includeByFloor = true;
    parameters.Get("includeByFloor", includeByFloor);

    // Structure for floor data
    struct FloorData {
        double wallArea = 0.0;
        double slabArea = 0.0;
        double zoneArea = 0.0;
        Int32 elementCount = 0;
        GS::UniString floorName;
    };
    std::map<short, FloorData> floorMap;

    // Get story names
    API_StoryInfo storyInfo = {};
    ACAPI_ProjectSetting_GetStorySettings(&storyInfo);
    for (Int32 i = 0; i <= storyInfo.lastStory - storyInfo.firstStory; ++i) {
        short floorIdx = storyInfo.firstStory + (short)i;
        if (storyInfo.data != nullptr) {
            floorMap[floorIdx].floorName = GS::UniString((*storyInfo.data)[i].uName);
        }
    }
    BMKillHandle(reinterpret_cast<GSHandle*>(&storyInfo.data));

    // === WALLS ===
    double totalWallLength = 0.0;
    double totalWallArea = 0.0;
    double totalWallVolume = 0.0;
    Int32 wallCount = 0;
    double totalOpeningsArea = 0.0;
    Int32 doorsCount = 0;
    Int32 windowsCount = 0;

    GS::Array<API_Guid> wallGuids;
    ACAPI_Element_GetElemList(API_WallID, &wallGuids);
    wallCount = (Int32)wallGuids.GetSize();

    for (const API_Guid& wallGuid : wallGuids) {
        API_Element elem = {};
        elem.header.guid = wallGuid;
        if (ACAPI_Element_Get(&elem) != NoError) continue;

        double length = CalculateWallLength(elem.wall);
        double area = length * elem.wall.height;
        double volume = area * elem.wall.thickness;

        totalWallLength += length;
        totalWallArea += area;
        totalWallVolume += volume;

        floorMap[elem.header.floorInd].wallArea += area;
        floorMap[elem.header.floorInd].elementCount++;

        // Count openings
        GS::Array<API_Guid> connected;
        ACAPI_Grouping_GetConnectedElements(wallGuid, API_WindowID, &connected);
        windowsCount += (Int32)connected.GetSize();
        for (const API_Guid& winGuid : connected) {
            API_Element winElem = {};
            winElem.header.guid = winGuid;
            if (ACAPI_Element_Get(&winElem) == NoError) {
                totalOpeningsArea += winElem.window.openingBase.width * winElem.window.openingBase.height;
            }
        }

        connected.Clear();
        ACAPI_Grouping_GetConnectedElements(wallGuid, API_DoorID, &connected);
        doorsCount += (Int32)connected.GetSize();
        for (const API_Guid& doorGuid : connected) {
            API_Element doorElem = {};
            doorElem.header.guid = doorGuid;
            if (ACAPI_Element_Get(&doorElem) == NoError) {
                totalOpeningsArea += doorElem.door.openingBase.width * doorElem.door.openingBase.height;
            }
        }
    }

    // === SLABS ===
    double totalSlabArea = 0.0;
    double totalSlabVolume = 0.0;
    Int32 slabCount = 0;

    GS::Array<API_Guid> slabGuids;
    ACAPI_Element_GetElemList(API_SlabID, &slabGuids);
    slabCount = (Int32)slabGuids.GetSize();

    for (const API_Guid& slabGuid : slabGuids) {
        API_Element elem = {};
        elem.header.guid = slabGuid;
        if (ACAPI_Element_Get(&elem) != NoError) continue;

        API_ElementMemo memo = {};
        ACAPI_Element_GetMemo(elem.header.guid, &memo, APIMemoMask_Polygon);

        double area = 0.0;
        if (memo.coords != nullptr) {
            area = CalculatePolygonArea(memo.coords, elem.slab.poly.nCoords);
        }
        ACAPI_DisposeElemMemoHdls(&memo);

        totalSlabArea += area;
        totalSlabVolume += area * elem.slab.thickness;

        floorMap[elem.header.floorInd].slabArea += area;
        floorMap[elem.header.floorInd].elementCount++;
    }

    // === ROOFS ===
    double totalRoofArea = 0.0;
    double totalRoofVolume = 0.0;
    Int32 roofCount = 0;

    GS::Array<API_Guid> roofGuids;
    ACAPI_Element_GetElemList(API_RoofID, &roofGuids);
    roofCount = (Int32)roofGuids.GetSize();

    for (const API_Guid& roofGuid : roofGuids) {
        API_Element elem = {};
        elem.header.guid = roofGuid;
        if (ACAPI_Element_Get(&elem) != NoError) continue;

        API_ElementMemo memo = {};
        ACAPI_Element_GetMemo(elem.header.guid, &memo, APIMemoMask_Polygon);

        double area = 0.0;
        double thickness = 0.0;

        if (elem.roof.roofClass == API_PlaneRoofID) {
            if (memo.coords != nullptr) {
                area = CalculatePolygonArea(memo.coords, elem.roof.u.planeRoof.poly.nCoords);
                if (fabs(elem.roof.u.planeRoof.angle) > 0.0001) {
                    area = area / cos(elem.roof.u.planeRoof.angle);
                }
            }
            thickness = elem.roof.shellBase.thickness;
        } else {
            if (memo.coords != nullptr) {
                area = CalculatePolygonArea(memo.coords, elem.roof.u.polyRoof.contourPolygon.nCoords);
                area *= 1.15; // Estimate for slope
            }
            thickness = elem.roof.shellBase.thickness;
        }
        ACAPI_DisposeElemMemoHdls(&memo);

        totalRoofArea += area;
        totalRoofVolume += area * thickness;
    }

    // === BEAMS ===
    double totalBeamLength = 0.0;
    double totalBeamVolume = 0.0;
    Int32 beamCount = 0;

    GS::Array<API_Guid> beamGuids;
    ACAPI_Element_GetElemList(API_BeamID, &beamGuids);
    beamCount = (Int32)beamGuids.GetSize();

    for (const API_Guid& beamGuid : beamGuids) {
        API_Element elem = {};
        elem.header.guid = beamGuid;
        if (ACAPI_Element_Get(&elem) != NoError) continue;

        double dx = elem.beam.endC.x - elem.beam.begC.x;
        double dy = elem.beam.endC.y - elem.beam.begC.y;
        double length = sqrt(dx * dx + dy * dy);

        // Use bounding box for beam cross-section (AC28+ API change)
        API_Box3D box3D = {};
        ACAPI_Element_CalcBounds(&elem.header, &box3D);
        double beamHeight = box3D.zMax - box3D.zMin;
        double beamWidth = fmin(box3D.xMax - box3D.xMin, box3D.yMax - box3D.yMin);

        totalBeamLength += length;
        totalBeamVolume += length * beamHeight * beamWidth;
    }

    // === COLUMNS ===
    double totalColumnVolume = 0.0;
    Int32 columnCount = 0;

    GS::Array<API_Guid> columnGuids;
    ACAPI_Element_GetElemList(API_ColumnID, &columnGuids);
    columnCount = (Int32)columnGuids.GetSize();

    for (const API_Guid& columnGuid : columnGuids) {
        API_Element elem = {};
        elem.header.guid = columnGuid;
        if (ACAPI_Element_Get(&elem) != NoError) continue;

        API_Box3D box3D = {};
        ACAPI_Element_CalcBounds(&elem.header, &box3D);
        double area = (box3D.xMax - box3D.xMin) * (box3D.yMax - box3D.yMin);
        totalColumnVolume += area * elem.column.height;
    }

    // === ZONES ===
    double totalZoneArea = 0.0;
    Int32 zoneCount = 0;

    GS::Array<API_Guid> zoneGuids;
    ACAPI_Element_GetElemList(API_ZoneID, &zoneGuids);
    zoneCount = (Int32)zoneGuids.GetSize();

    for (const API_Guid& zoneGuid : zoneGuids) {
        API_Element elem = {};
        elem.header.guid = zoneGuid;
        if (ACAPI_Element_Get(&elem) != NoError) continue;

        API_ElementMemo memo = {};
        ACAPI_Element_GetMemo(elem.header.guid, &memo, APIMemoMask_Polygon);

        double area = 0.0;
        if (memo.coords != nullptr) {
            area = CalculatePolygonArea(memo.coords, elem.zone.poly.nCoords);
        }
        ACAPI_DisposeElemMemoHdls(&memo);

        totalZoneArea += area;
        floorMap[elem.header.floorInd].zoneArea += area;
        floorMap[elem.header.floorInd].elementCount++;
    }

    // Build response
    building.Add("totalWallLength", totalWallLength);
    building.Add("totalWallArea", totalWallArea);
    building.Add("totalWallVolume", totalWallVolume);
    building.Add("wallCount", wallCount);

    building.Add("totalSlabArea", totalSlabArea);
    building.Add("totalSlabVolume", totalSlabVolume);
    building.Add("slabCount", slabCount);

    building.Add("totalRoofArea", totalRoofArea);
    building.Add("totalRoofVolume", totalRoofVolume);
    building.Add("roofCount", roofCount);

    building.Add("totalBeamLength", totalBeamLength);
    building.Add("totalBeamVolume", totalBeamVolume);
    building.Add("beamCount", beamCount);

    building.Add("totalColumnVolume", totalColumnVolume);
    building.Add("columnCount", columnCount);

    building.Add("totalZoneArea", totalZoneArea);
    building.Add("zoneCount", zoneCount);

    building.Add("doorsCount", doorsCount);
    building.Add("windowsCount", windowsCount);
    building.Add("totalOpeningsArea", totalOpeningsArea);

    building.Add("grossFloorArea", totalSlabArea);
    building.Add("totalVolume", totalWallVolume + totalSlabVolume + totalRoofVolume + totalBeamVolume + totalColumnVolume);

    response.Add("building", building);

    // By floor breakdown
    if (includeByFloor) {
        const auto& byFloor = response.AddList<GS::ObjectState>("byFloor");

        for (const auto& pair : floorMap) {
            GS::ObjectState floorOS;
            floorOS.Add("floorIndex", (Int32)pair.first);
            floorOS.Add("floorName", pair.second.floorName);
            floorOS.Add("wallArea", pair.second.wallArea);
            floorOS.Add("slabArea", pair.second.slabArea);
            floorOS.Add("zoneArea", pair.second.zoneArea);
            floorOS.Add("elementCount", pair.second.elementCount);
            byFloor(floorOS);
        }
    }

    return response;
}
