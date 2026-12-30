#pragma once

#include <CodeGenerator/Core/System/GeneratorSystem.h>
#include <Extern/Nlohmann/json.hpp>

namespace CodeGenerator::Core::Generator
{

    /** Describes the lin intervals for the @ref SpecificationGenerator. */
    class SpecificationGeneratorLin
    {
    public:
        /** Intervals with their frames. The frames are recorded completely. */
        static nlohmann::json createIntervalData(const System::GeneratorSystem & system);
    private:
        /** Frame with all its selected signals. */
        static nlohmann::json createFrameData(const System::LinBus & bus, const System::LinFrame & frame);
        /** Definition of the signal from the ldf. */
        static nlohmann::json createSignalData(const System::LinSignal & signal);
    };

}
