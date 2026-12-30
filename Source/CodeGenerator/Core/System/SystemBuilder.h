#pragma once

#include <CodeGenerator/Core/Config/ConfigDatabase.h>
#include <CodeGenerator/Core/Database/SystemDatabase.h>
#include <CodeGenerator/Core/System/GeneratorSystem.h>
#include <CodeGenerator/Core/System/SystemBuilderBase.h>
#include <CodeGenerator/Core/System/SystemBuilderCan.h>
#include <CodeGenerator/Core/System/SystemBuilderLin.h>
#include <CodeGenerator/Core/System/SystemBuilderSensor.h>
#include <CodeGenerator/Core/System/SystemBuilderStandardTrace.h>
#include <CodeGenerator/Core/System/SystemBuilderVoiceToCan.h>
#include <CodeGenerator/Core/System/SystemBuilderXcp.h>
#include <string>
#include <vector>

namespace CodeGenerator::Core::System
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
    };

}
