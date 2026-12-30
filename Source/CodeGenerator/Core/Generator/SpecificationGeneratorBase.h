#pragma once

#include <CodeGenerator/Core/System/TraceInterval.h>
#include <Extern/Nlohmann/json.hpp>
#include <string>

namespace CodeGenerator::Core::Generator
{

    /** Elements shared by the generators of the specifications. */
    class SpecificationGeneratorBase
    {
    protected:
        /** Interval of type bytestream, only valid signals are recorded. */
        static nlohmann::json createBytestreamData(const System::TimedTraceInterval & interval, const std::string & name,
            const nlohmann::json & signals);
        /** Id, frequency and signals. */
        static nlohmann::json createIntervalData(const System::TimedTraceInterval & interval, const nlohmann::json & signals);
        /** Name and type. */
        static nlohmann::json createSignalData(const std::string & name, const std::string & type);
        /** Name, type and unit. */
        static nlohmann::json createSignalData(const std::string & name, const std::string & type, const std::string & unit);
        /** Signal of a bytestream: name, type and unit without offset and scaling. */
        static nlohmann::json createUnscaledSignalData(const std::string & name, const std::string & type,
            const std::string & unit);
    };

}
