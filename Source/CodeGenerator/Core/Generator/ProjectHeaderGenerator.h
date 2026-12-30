#pragma once

#include <CodeGenerator/Core/Common/DateTime.h>
#include <CodeGenerator/Core/System/GeneratorSystem.h>
#include <Extern/Nlohmann/json.hpp>
#include <cstdint>
#include <string>

namespace CodeGenerator::Core::Generator
{

    /** Generates the small headers with the settings of a project, which the firmware includes
     *  from OptiScan/Generated. The text comes from the templates of the same name. */
    class ProjectHeaderGenerator
    {
    public:
        static inline const std::string SensorFileName = "ProjectSensorParameter.h";
        static inline const std::string StandardTraceFileName = "ProjectCanStandardTraceConfig.h";
        static inline const std::string VoiceToCanFileName = "ProjectVoiceToCanConfig.h";

        /** Settings and intervals of the bmi and the pressure sensor.
         *  @throw runtime_error if the file cannot be generated. */
        static std::string generateSensor(const System::GeneratorSystem & system, const Common::DateTime & time);
        /** Buffer sizes and time window of the standard trace.
         *  @throw exception if @p system has no standard trace or the file cannot be generated. */
        static std::string generateStandardTrace(const System::GeneratorSystem & system, const Common::DateTime & time);
        /** Variant of the VoiceToCan box.
         *  @throw exception if @p system has no VoiceToCan or the file cannot be generated. */
        static std::string generateVoiceToCan(const System::GeneratorSystem & system, const Common::DateTime & time);
    private:
        static inline const std::string TemplateExtension = ".inja";

        /** Values for the comment at the beginning of every header. */
        static nlohmann::json createData(const System::GeneratorSystem & system, const Common::DateTime & time);
        /** Id and frequency. */
        static nlohmann::json createIntervalData(const System::TimedTraceInterval & interval);
        /** Microseconds with separators: 10'000'000. */
        static std::string secondsToMicroseconds(uint32_t seconds);
    };

}
