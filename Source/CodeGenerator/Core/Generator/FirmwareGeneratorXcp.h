#pragma once

#include <CodeGenerator/Core/System/GeneratorSystem.h>
#include <Extern/Nlohmann/json.hpp>
#include <cstddef>
#include <cstdint>
#include <map>
#include <tuple>

namespace CodeGenerator::Core::Generator
{

    /** Collects the values for Templates/SystemDefXcp.h.inja. */
    class FirmwareGeneratorXcp
    {
    public:
        /** Busses with poll lists, odts and the position of the odts in the intervals.
         *  @throw runtime_error if an odt is in no interval. */
        static nlohmann::json createBusData(const System::GeneratorSystem & system);
        /** Intervals with their odts. */
        static nlohmann::json createIntervalData(const System::GeneratorSystem & system);
    private:
        /** Position of an odt in the intervals. */
        struct OdtPosition
        {
            size_t _intervalIndex = 0;
            uint32_t _offset = 0;
        };

        /** Bus index, poll list index and odt index. */
        using OdtKey = std::tuple<size_t, size_t, size_t>;

        /** Odts of the poll list @p pollListIndex of the bus @p busIndex.
         *  @throw runtime_error if an odt is not in @p positions. */
        static nlohmann::json createOdtData(const System::GeneratorSystem & system, size_t busIndex, size_t pollListIndex,
            const std::map<OdtKey, OdtPosition> & positions);
        /** Positions of the odts of all intervals. */
        static std::map<OdtKey, OdtPosition> findOdtPositions(const System::GeneratorSystem & system);
    };

}
