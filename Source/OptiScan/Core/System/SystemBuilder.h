#pragma once

#include <OptiScan/Core/Config/ConfigDatabase.h>
#include <OptiScan/Core/Database/SystemDatabase.h>
#include <OptiScan/Core/System/GeneratorSystem.h>
#include <OptiScan/Core/System/SystemBuilderBase.h>
#include <OptiScan/Core/System/SystemBuilderCan.h>
#include <OptiScan/Core/System/SystemBuilderLin.h>
#include <OptiScan/Core/System/SystemBuilderSensor.h>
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
        /** Logs the size of the trace file per second over all intervals as info. */
        void logTraceFileSummary() const;
    private:
        SystemBuilderCan _canBuilder;
        SystemBuilderLin _linBuilder;
        SystemBuilderSensor _sensorBuilder;
        SystemBuilderStandardTrace _standardTraceBuilder;
        SystemBuilderVoiceToCan _voiceToCanBuilder;
        SystemBuilderXcp _xcpBuilder;

        /** Adds the senders of @p messageSignals that are not in the gps sources yet.
         *  @throw runtime_error if a sender provides the coordinate more than once. */
        void addGpsSources(const std::string & busName, const std::vector<Config::CanMessageSignalMap> & messageSignals,
            const std::string & coordinateName);
        /** Project info, the fixed intervals, gps sources and vin. */
        void buildGeneral(const Config::ConfigDatabase & configDatabase);
        /** Internal gps and the senders of the gps messages in the config. The order in the
         *  config sets the ids: by bus, then latitude, longitude and altitude. */
        void buildGpsSources(const Config::ConfigDatabase & configDatabase);
        /** Can (including xcp and VoiceToCan) and lin busses are numbered independently.
         *  @throw runtime_error listing every hardware id used by more than one bus. */
        static void checkHardwareIds(const Config::ConfigDatabase & configDatabase);
        /** Bus name and the sender at the end of the message name: BbIntCan and VP_TCC result in
         *  BbIntCanTcc. A message name without underscore is used completely. */
        static std::string gpsSourceName(const std::string & busName, const std::string & messageName);
        /** " name (id)" per source. */
        static std::string gpsSourcesToString(const std::vector<GpsSource> & gpsSources);
        /** One line each for id, frequency, size and size in the trace file, all starting with
         *  @p linePrefix. */
        std::string intervalToString(const TraceFileInterval & interval, const std::string & linePrefix = "\n\t\t- ") const;
        /** Logs the content of @ref _system as info. */
        void logSummary() const;
        /** "min - max" or just one value if both are equal. */
        static std::string rangeToString(const std::string & min, const std::string & max);
    };

}
