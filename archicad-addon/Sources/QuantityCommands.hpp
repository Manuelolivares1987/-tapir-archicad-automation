#ifndef QUANTITY_COMMANDS_HPP
#define QUANTITY_COMMANDS_HPP

#include "CommandBase.hpp"

// Command to get quantities (area, volume, perimeter) of any element
class GetElementQuantitiesCommand : public CommandBase
{
public:
    GetElementQuantitiesCommand () : CommandBase (CommonSchema::Used) {}

    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters,
                                      GS::ProcessControl& processControl) const override;
};

// Command to get detailed wall quantities
class GetWallQuantitiesCommand : public CommandBase
{
public:
    GetWallQuantitiesCommand () : CommandBase (CommonSchema::Used) {}

    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters,
                                      GS::ProcessControl& processControl) const override;
};

// Command to get detailed slab quantities
class GetSlabQuantitiesCommand : public CommandBase
{
public:
    GetSlabQuantitiesCommand () : CommandBase (CommonSchema::Used) {}

    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters,
                                      GS::ProcessControl& processControl) const override;
};

// Command to get detailed roof quantities
class GetRoofQuantitiesCommand : public CommandBase
{
public:
    GetRoofQuantitiesCommand () : CommandBase (CommonSchema::Used) {}

    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters,
                                      GS::ProcessControl& processControl) const override;
};

// Command to get material takeoff (quantities by material)
class GetMaterialTakeoffCommand : public CommandBase
{
public:
    GetMaterialTakeoffCommand () : CommandBase (CommonSchema::Used) {}

    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters,
                                      GS::ProcessControl& processControl) const override;
};

// Command to get building totals summary
class GetBuildingTotalsCommand : public CommandBase
{
public:
    GetBuildingTotalsCommand () : CommandBase (CommonSchema::Used) {}

    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters,
                                      GS::ProcessControl& processControl) const override;
};

#endif
