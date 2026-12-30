#pragma once

#include <CodeGenerator/Core/System/GeneratorSystem.h>
#include <Extern/Nlohmann/json.hpp>
#include <string>

namespace CodeGenerator::Core::Generator
{

    /** Describes the xcp intervals for the @ref SpecificationGenerator. */
    class SpecificationGeneratorXcp
    {
    public:
        /** Intervals with their odts. */
        static nlohmann::json createIntervalData(const System::GeneratorSystem & system);
    private:
        /** Comment and coefficients. The table of @ref System::XcpTableVerbConversion is not
         *  written, like in the old generator. */
        static nlohmann::json createConversionData(const System::XcpConversion & conversion);
        /** Odt with its entries and their signals. */
        static nlohmann::json createOdtData(const System::XcpBus & bus, const System::XcpOdt & odt);
        /** Definition of the measurement from the a2l. */
        static nlohmann::json createSignalData(const System::XcpSignal & signal);
        /** Name of the data type, with the element count for arrays: UInt8[4].
         *  @throw runtime_error if the data type is not set. */
        static std::string dataTypeName(const System::XcpSignal & signal);
    };

}
