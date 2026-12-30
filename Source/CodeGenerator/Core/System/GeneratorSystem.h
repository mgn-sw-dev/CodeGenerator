#pragma once

#include <CodeGenerator/Core/Config/ConfigDatabase.h>
#include <CodeGenerator/Core/System/CanBus.h>
#include <CodeGenerator/Core/System/CanBusLoadInterval.h>
#include <CodeGenerator/Core/System/DebugInterval.h>
#include <CodeGenerator/Core/System/Dm1Interval.h>
#include <CodeGenerator/Core/System/GpsInterval.h>
#include <CodeGenerator/Core/System/LinBus.h>
#include <CodeGenerator/Core/System/SensorSetup.h>
#include <CodeGenerator/Core/System/StandardTraceSetup.h>
#include <CodeGenerator/Core/System/TraceInterval.h>
#include <CodeGenerator/Core/System/VoiceToCanSetup.h>
#include <CodeGenerator/Core/System/XcpBus.h>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace CodeGenerator::Core::System
{

    /** Sender of gps coordinates: the edge itself or a control unit on a can bus. */
    struct GpsSource
    {
        uint8_t _id = 0;
        std::string _name;
    };

    /** Everything the generators need: busses with the selected signals and the trace
     *  intervals. Built by the system builder from config, selection tables and vmms.
     *  Busses own their messages / frames and signals, intervals reference the signals
     *  by index, so the busses must not change once the intervals are built. */
    class GeneratorSystem
    {
    public:
        std::optional<BmiSensorSetup> _bmiSensor;
        CanBusLoadInterval _canBusLoadInterval;
        std::vector<CanBus> _canBusses;
        /** Sorted by frequency, fastest first. */
        std::vector<CanTraceInterval> _canIntervals;
        DebugInterval _debugInterval;
        Dm1Interval _dm1Interval;
        GpsInterval _gpsInterval;
        /** Common to altitude, latitude and longitude. The firmware sends the id of the used
         *  source with every coordinate. Starts with the internal gps. */
        std::vector<GpsSource> _gpsSources;
        bool _hasCanBusLoadInterval;
        bool _hasDm1Interval;
        /** Set if there is a can source besides the internal one. */
        bool _hasGpsSources;
        std::vector<LinBus> _linBusses;
        /** Sorted by frequency, fastest first. */
        std::vector<LinTraceInterval> _linIntervals;
        std::optional<PressureSensorSetup> _pressureSensor;
        Config::ConfigProjectInfos _projectInfo;
        std::optional<StandardTraceSetup> _standardTrace;
        std::optional<VoiceToCanSetup> _voiceToCan;
        std::vector<XcpBus> _xcpBusses;
        /** Sorted by frequency, fastest first. */
        std::vector<XcpTraceInterval> _xcpIntervals;

        GeneratorSystem();
        /** @throw out_of_range if @p signalRef does not reference a bus of @ref _canBusses. */
        const CanBus & canBus(const CanSignalRef & signalRef) const;
        /** Highest hardware id of @ref _canBusses, 0 without can busses. */
        uint32_t canHardwareIdMax() const;
        /** @throw out_of_range if @p signalRef does not reference a message of @ref _canBusses. */
        const CanMessage & canMessage(const CanSignalRef & signalRef) const;
        /** @throw out_of_range if @p signalRef does not reference a signal of @ref _canBusses. */
        const CanSignal & canSignal(const CanSignalRef & signalRef) const;
        /** Resets everything, the fixed interval ids are kept. */
        void clear();
        /** @return true if @ref _bmiSensor has value. */
        bool hasBmiSensor() const;
        /** @return true if @ref _canBusses and @ref _canIntervals are not empty. */
        bool hasCan() const;
        /** @return @ref _hasCanBusLoadInterval. */
        bool hasCanBusLoad() const;
        /** @return @ref _hasDm1Interval. */
        bool hasDm1() const;
        /** @retrun true if @ref _linBusses and @ref _linIntervals are not empty. */
        bool hasLin() const;
        /** @return true if @ref _standardTrace has value. */
        bool hasStandardTrace() const;
        /** @return true if @ref _pressureSensor has value.*/
        bool hasPressureSensor() const;
        /** @return true if @ref _voiceToCan has value. */
        bool hasVoiceToCan() const;
        /** @return true if @ref _xcpBusses and @ref _xcpIntervals are not empty. */
        bool hasXcp() const;
        /** @throw out_of_range if @p signalRef does not reference a bus of @ref _linBusses. */
        const LinBus & linBus(const LinSignalRef & signalRef) const;
        /** @throw out_of_range if @p signalRef does not reference a frame of @ref _linBusses. */
        const LinFrame & linFrame(const LinSignalRef & signalRef) const;
        /** @throw out_of_range if @p signalRef does not reference a signal of @ref _linBusses. */
        const LinSignal & linSignal(const LinSignalRef & signalRef) const;
        /** All intervals in the trace file whose size is known. Valid as long as the system
         *  does not change. */
        std::vector<const TraceFileInterval *> traceFileIntervals() const;
        /** @throw out_of_range if @p odtRef does not reference a bus of @ref _xcpBusses. */
        const XcpBus & xcpBus(const XcpOdtRef & odtRef) const;
        /** @throw out_of_range if @p odtRef does not reference an odt of @ref _xcpBusses. */
        const XcpOdt & xcpOdt(const XcpOdtRef & odtRef) const;
        /** @throw out_of_range if @p odtRef does not reference a poll list of @ref _xcpBusses. */
        const XcpPollList & xcpPollList(const XcpOdtRef & odtRef) const;
    };

}
