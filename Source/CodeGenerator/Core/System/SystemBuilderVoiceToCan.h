#pragma once

#include <CodeGenerator/Core/Config/ConfigDatabase.h>
#include <CodeGenerator/Core/System/GeneratorSystem.h>
#include <CodeGenerator/Core/System/SystemBuilderBase.h>

namespace CodeGenerator::Core::System
{

    /** Builds the VoiceToCan box of the @ref GeneratorSystem from the config. */
    class SystemBuilderVoiceToCan : public SystemBuilderBase
    {
    public:
        SystemBuilderVoiceToCan();
        /** Sets @ref GeneratorSystem::_voiceToCan if the config has a bus of type VoiceToCan.
         *  Requires the can busses of @p system.
         *  @throw runtime_error if there is more than one VoiceToCan bus or its variant is not set. */
        void build(const Config::ConfigDatabase & configDatabase, GeneratorSystem & system) const;
    };

}
