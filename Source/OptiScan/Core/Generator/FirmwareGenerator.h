#pragma once

#include <OptiScan/Core/Common/Date.h>
#include <OptiScan/Core/System/GeneratorSystem.h>
#include <Extern/Nlohmann/json.hpp>
#include <string>
#include <vector>

namespace OptiScan::Core::Generator
{

    /** Generates the System.def.h: the system as x-macros for the firmware. The text comes
     *  from Templates/SystemDef.h.inja, this class only collects the values for it. */
    class FirmwareGenerator
    {
    public:
        /** <system name>System.def.h */
        static std::string fileName(const System::GeneratorSystem & system);
        /** @param date generation date written to the file.
         *  @throw runtime_error if the file cannot be generated. */
        static std::string generateContent(const System::GeneratorSystem & system, const Common::Date & date);
    private:
        static inline const std::string FileName = "System.def.h";
        static inline const std::string TemplateName = "SystemDef.h.inja";

        /** Values of the templates. */
        static nlohmann::json createData(const System::GeneratorSystem & system, const Common::Date & date);
        /** Sources of a coordinate without the internal gps, it is known to the firmware. */
        static nlohmann::json createGpsSourceData(const std::vector<System::GpsSource> & gpsSources);
        /** Id and frequency. */
        static nlohmann::json createIntervalData(const System::TimedTraceInterval & interval);
        /** */
        static nlohmann::json createVersionData(const Common::Version & version);
    };

}
