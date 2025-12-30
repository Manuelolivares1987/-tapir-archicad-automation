#ifndef CREATE_SHELLS_COMMAND_HPP
#define CREATE_SHELLS_COMMAND_HPP

#include "CommandBase.hpp"

class CreateShellsCommand : public CommandBase
{
public:
    CreateShellsCommand () : CommandBase (CommonSchema::Used) {}

    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters,
                                      GS::ProcessControl& processControl) const override;
};

#endif
