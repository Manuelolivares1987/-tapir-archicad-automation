#ifndef CREATE_ROOFS_COMMAND_HPP
#define CREATE_ROOFS_COMMAND_HPP

#include "CommandBase.hpp"

class CreateRoofsCommand : public CommandBase
{
public:
    CreateRoofsCommand () : CommandBase (CommonSchema::Used) {}

    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters,
                                      GS::ProcessControl& processControl) const override;
};

#endif
