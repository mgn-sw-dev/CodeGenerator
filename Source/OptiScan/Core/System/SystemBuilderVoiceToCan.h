#pragma once

#include <OptiScan/Core/Config/ConfigDatabase.h>
#include <OptiScan/Core/System/GeneratorSystem.h>
#include <OptiScan/Core/System/SystemBuilderBase.h>

namespace OptiScan::Core::System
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
