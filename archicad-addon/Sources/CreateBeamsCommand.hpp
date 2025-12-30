#ifndef CREATE_BEAMS_COMMAND_HPP
#define CREATE_BEAMS_COMMAND_HPP

#include "CommandBase.hpp"

class CreateBeamsCommand : public CommandBase
{
public:
    CreateBeamsCommand () : CommandBase (CommonSchema::Used) {}

    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters,
                                      GS::ProcessControl& processControl) const override;
};

#endif
