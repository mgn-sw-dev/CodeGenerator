#pragma once

#include <OptiScan/Core/Common/DateTime.h>
#include <OptiScan/Core/System/GeneratorSystem.h>
#include <Extern/Nlohmann/json.hpp>
#include <cstdint>
#include <string>
#include <vector>

namespace OptiScan::Core::Generator
{

    /** Generates the SystemSpecification.json: describes the content of the traces, so they
     *  can be read. Must match the data the firmware writes, see @ref FirmwareGenerator. */
    class SpecificationGenerator
    {
    public:
        /** SystemSpecification<system name>Gen<generation>-<version>-<yyyy-MM-dd>.json */
        static std::string fileName(const System::GeneratorSystem & system, const Common::Date & date);
        /** @param time generation time written to the file.
         *  @throw runtime_error if the file cannot be generated. */
        static std::string generateContent(const System::GeneratorSystem & system, const Common::DateTime & time);
    private:
        static inline const std::string FileExtension = ".json";
        static inline const std::string FileNamePrefix = "SystemSpecification";

        /** Status of a bus in the debug interval: hardware id and the counters @p counterNames. */
        static nlohmann::json createBusStatusData(const std::string & busName, uint32_t baudRate, const std::string & type,
            uint8_t hardwareId, const std::vector<std::string> & counterNames);
        /** Interval of type bytestream, only valid signals are recorded. */
        static nlohmann::json createBytestreamData(const System::TimedTraceInterval & interval, const std::string & name,
            const nlohmann::json & signals);
        /** Load of every can hardware from Can1 to the highest one used, in the order of the
         *  firmware. Hardware without bus is always written as invalid. */
        static nlohmann::json createCanBusLoadSignals(const System::GeneratorSystem & system);
        /** The whole file. */
        static nlohmann::json createData(const System::GeneratorSystem & system, const Common::DateTime & time);
        /** Vin and the status of all busses. */
        static nlohmann::json createDebugSignals(const System::GeneratorSystem & system);
        /** Fault codes of acm, cpc and mcm. */
        static nlohmann::json createDm1Signals();
        /** Position with its sources and the position of the internal gps. */
        static nlohmann::json createGpsSignals(const System::GeneratorSystem & system);
        /** Id, frequency and signals. */
        static nlohmann::json createIntervalData(const System::TimedTraceInterval & interval, const nlohmann::json & signals);
        /** Name and type. */
        static nlohmann::json createSignalData(const std::string & name, const std::string & type);
        /** Name, type and unit. */
        static nlohmann::json createSignalData(const std::string & name, const std::string & type, const std::string & unit);
    };

}
