#pragma once

#include <OptiScan/Core/Config/ConfigDatabase.h>
#include <OptiScan/Core/System/CanBus.h>
#include <OptiScan/Core/System/LinBus.h>
#include <OptiScan/Core/System/StandardTraceSetup.h>
#include <OptiScan/Core/System/TraceInterval.h>
#include <OptiScan/Core/System/VoiceToCanSetup.h>
#include <OptiScan/Core/System/XcpBus.h>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace OptiScan::Core::System
{

    /** Source of a gps coordinate. */
    struct GpsSource
    {
        uint8_t _id = 0;
        std::string _name;
    };

    /** Lists of gps sources for each coordinate type. */
    struct GpsSourceLists
    {
        std::vector<GpsSource> _altitude;
        std::vector<GpsSource> _latitude;
        std::vector<GpsSource> _longitude;
    };

    /** Everything the generators need: busses with the selected signals and the trace
     *  intervals. Built by the system builder from config, selection tables and vmms.
     *  Busses own their messages / frames and signals, intervals reference the signals
     *  by index, so the busses must not change once the intervals are built. */
    class GeneratorSystem
    {
    public:
        TimedTraceInterval _canBusLoadInterval;
        std::vector<CanBus> _canBusses;
        /** Sorted by frequency, fastest first. */
        std::vector<CanTraceInterval> _canIntervals;
        TimedTraceInterval _debugInterval;
        TimedTraceInterval _dm1Interval;
        TimedTraceInterval _gpsInterval;
        GpsSourceLists _gpsSources;
        bool _hasCanBusLoadInterval;
        bool _hasDm1Interval;
        /** Set if any coordinate has a can source besides the internal one. */
        bool _hasGpsSources;
        bool _includeVin;
        std::vector<LinBus> _linBusses;
        /** Sorted by frequency, fastest first. */
        std::vector<LinTraceInterval> _linIntervals;
        Config::ConfigProjectInfos _projectInfo;
        std::optional<StandardTraceSetup> _standardTrace;
        std::optional<VoiceToCanSetup> _voiceToCan;
        std::vector<XcpBus> _xcpBusses;
        /** Sorted by frequency, fastest first. */
        std::vector<XcpTraceInterval> _xcpIntervals;

        GeneratorSystem();
        /** @throw out_of_range if @p signalRef does not reference a bus of @ref _canBusses. */
        const CanBus & canBus(const CanSignalRef & signalRef) const;
        /** @throw out_of_range if @p signalRef does not reference a message of @ref _canBusses. */
        const CanMessage & canMessage(const CanSignalRef & signalRef) const;
        /** @throw out_of_range if @p signalRef does not reference a signal of @ref _canBusses. */
        const CanSignal & canSignal(const CanSignalRef & signalRef) const;
        /** Resets everything, the fixed interval ids are kept. */
        void clear();
        /** @throw out_of_range if @p signalRef does not reference a bus of @ref _linBusses. */
        const LinBus & linBus(const LinSignalRef & signalRef) const;
        /** @throw out_of_range if @p signalRef does not reference a frame of @ref _linBusses. */
        const LinFrame & linFrame(const LinSignalRef & signalRef) const;
        /** @throw out_of_range if @p signalRef does not reference a signal of @ref _linBusses. */
        const LinSignal & linSignal(const LinSignalRef & signalRef) const;
        /** @throw out_of_range if @p odtRef does not reference a bus of @ref _xcpBusses. */
        const XcpBus & xcpBus(const XcpOdtRef & odtRef) const;
        /** @throw out_of_range if @p odtRef does not reference an odt of @ref _xcpBusses. */
        const XcpOdt & xcpOdt(const XcpOdtRef & odtRef) const;
        /** @throw out_of_range if @p odtRef does not reference a poll list of @ref _xcpBusses. */
        const XcpPollList & xcpPollList(const XcpOdtRef & odtRef) const;
    };

}
