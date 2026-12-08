#pragma once

#include <OptiScan/Core/Config/ConfigDatabase.h>
#include <OptiScan/Core/Database/SystemDatabase.h>
#include <OptiScan/Core/LogHandler.h>
#include <OptiScan/Core/System/GeneratorSystem.h>
#include <cstdint>
#include <string>
#include <vector>

namespace OptiScan::Core::System
{

    /** Builds the @ref GeneratorSystem from config, selection tables and vmms. */
    class SystemBuilder
    {
    public:
        GeneratorSystem _system;

        SystemBuilder();
        /** Rebuilds @ref _system from @p systemDatabase. Requires
         *  @ref Database::SystemDatabase::checkSignalsInVmms, so every selected signal
         *  exists in its vmm.
         *  @throw runtime_error if the system cannot be built. */
        void build(const Database::SystemDatabase & systemDatabase);
        /** */
        void setLogHandler(LogHandler * logHandler);
    private:
        LogHandler * _logHandler;

        /** Adds @p signalRef to the interval of @p frequency_Hz, the interval is created
         *  if there is none yet. Frequencies are compared exactly.
         *  @throw runtime_error if @p frequency_Hz is not greater than 0. */
        template<typename TInterval, typename TSignalRef>
        static void addSignalToInterval(std::vector<TInterval> & intervals, const TSignalRef & signalRef, double frequency_Hz);
        /** Gives the intervals the ids from @p minimumId on, in their order.
         *  @throw runtime_error if there are more intervals than ids. */
        template<typename TInterval>
        static void assignIntervalIds(std::vector<TInterval> & intervals, uint8_t minimumId, uint8_t maximumId,
            const std::string & intervalType);
        /** Project info, the fixed intervals, gps sources and vin. */
        void buildGeneral(const Config::ConfigDatabase & configDatabase);
        /** Builds the source lists of altitude, latitude and longitude. */
        void buildGpsSources(const Config::ConfigDatabase & configDatabase);
        /** @throw runtime_error if a message provides @p coordinate more than once. */
        static std::vector<GpsSource> buildGpsSourceList(const Config::ConfigDatabase & configDatabase,
            std::vector<Config::CanMessageSignalMap> Config::CanGpsSignalObject::* coordinate,
            const std::string & coordinateName);
        /** " name (id)" per source. */
        static std::string gpsSourcesToString(const std::vector<GpsSource> & gpsSources);
        /** */
        void logInfo(const std::string & message) const;
        /** Logs the content of @ref _system as info. */
        void logSummary() const;
        /** Fastest first; intervals with the same frequency keep their order. */
        template<typename TInterval>
        static void sortIntervalsByFrequency(std::vector<TInterval> & intervals);
    };

}
#include <OptiScan/Core/System/SystemBuilder.inl.h>
