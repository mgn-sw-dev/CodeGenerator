#pragma once

#include <OptiScan/Core/Config/ConfigDatabase.h>
#include <OptiScan/Core/Database/SystemDatabase.h>
#include <OptiScan/Core/System/GeneratorSystem.h>
#include <OptiScan/Core/System/SystemBuilderBase.h>
#include <OptiScan/Core/System/SystemBuilderCan.h>
#include <OptiScan/Core/System/SystemBuilderLin.h>
#include <OptiScan/Core/System/SystemBuilderStandardTrace.h>
#include <OptiScan/Core/System/SystemBuilderVoiceToCan.h>
#include <OptiScan/Core/System/SystemBuilderXcp.h>
#include <string>
#include <vector>

namespace OptiScan::Core::System
{

    /** Builds the @ref GeneratorSystem from config, selection tables and vmms. */
    class SystemBuilder : public SystemBuilderBase
    {
    public:
        GeneratorSystem _system;

        SystemBuilder();
        /** Rebuilds @ref _system from @p systemDatabase. Requires
         *  @ref Database::SystemDatabase::checkSignalsInVmms, so every selected signal
         *  exists in its vmm.
         *  @throw runtime_error if the system cannot be built. */
        void build(const Database::SystemDatabase & systemDatabase);
    private:
        SystemBuilderCan _canBuilder;
        SystemBuilderLin _linBuilder;
        SystemBuilderStandardTrace _standardTraceBuilder;
        SystemBuilderVoiceToCan _voiceToCanBuilder;
        SystemBuilderXcp _xcpBuilder;

        /** Project info, the fixed intervals, gps sources and vin. */
        void buildGeneral(const Config::ConfigDatabase & configDatabase);
        /** Builds the source lists of altitude, latitude and longitude. */
        void buildGpsSources(const Config::ConfigDatabase & configDatabase);
        /** @throw runtime_error if a message provides @p coordinate more than once. */
        static std::vector<GpsSource> buildGpsSourceList(const Config::ConfigDatabase & configDatabase,
            std::vector<Config::CanMessageSignalMap> Config::CanGpsSignalObject::* coordinate,
            const std::string & coordinateName);
        /** Can (including xcp and VoiceToCan) and lin busses are numbered independently.
         *  @throw runtime_error listing every hardware id used by more than one bus. */
        static void checkHardwareIds(const Config::ConfigDatabase & configDatabase);
        /** " name (id)" per source. */
        static std::string gpsSourcesToString(const std::vector<GpsSource> & gpsSources);
        /** Logs the content of @ref _system as info. */
        void logSummary() const;
    };

}
