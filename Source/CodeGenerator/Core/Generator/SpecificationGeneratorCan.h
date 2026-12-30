#pragma once

#include <CodeGenerator/Core/System/GeneratorSystem.h>
#include <Extern/Nlohmann/json.hpp>

namespace CodeGenerator::Core::Generator
{

    /** Describes the can intervals for the @ref SpecificationGenerator. */
    class SpecificationGeneratorCan
    {
    public:
        /** Intervals with their signals. */
        static nlohmann::json createIntervalData(const System::GeneratorSystem & system);
    private:
        /** Definition of the signal @p signalRef from the dbc. */
        static nlohmann::json createSignalData(const System::GeneratorSystem & system, const System::CanSignalRef & signalRef);
    };

}
