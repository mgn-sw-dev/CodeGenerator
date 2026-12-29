#pragma once

#include <OptiScan/Core/System/GeneratorSystem.h>
#include <Extern/Nlohmann/json.hpp>

namespace OptiScan::Core::Generator
{

    /** Collects the values for Templates/SystemDefLin.h.inja. */
    class FirmwareGeneratorLin
    {
    public:
        /** */
        static nlohmann::json createBusData(const System::GeneratorSystem & system);
        /** Intervals with their frames. */
        static nlohmann::json createIntervalData(const System::GeneratorSystem & system);
    };

}
