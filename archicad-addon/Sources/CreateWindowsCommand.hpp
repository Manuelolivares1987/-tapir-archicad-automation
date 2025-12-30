#ifndef CREATE_WINDOWS_COMMAND_HPP
#define CREATE_WINDOWS_COMMAND_HPP

#include "CommandBase.hpp"

class CreateWindowsCommand : public CommandBase
{
public:
    CreateWindowsCommand () : CommandBase (CommonSchema::NotUsed) {}

    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters,
                                      GS::ProcessControl& processControl) const override;
};

#endif
