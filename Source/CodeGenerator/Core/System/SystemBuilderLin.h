#pragma once

#include <CodeGenerator/Core/Config/ConfigDatabase.h>
#include <CodeGenerator/Core/Database/LinDatabase.h>
#include <CodeGenerator/Core/Database/SelectedSignal.h>
#include <CodeGenerator/Core/System/GeneratorSystem.h>
#include <CodeGenerator/Core/System/SystemBuilderBase.h>
#include <cstddef>
#include <string>
#include <vector>

namespace CodeGenerator::Core::System
{

    /** Builds the lin part of the @ref GeneratorSystem: busses, frames, signals and
     *  lin intervals. */
    class SystemBuilderLin : public SystemBuilderBase
    {
    public:
        SystemBuilderLin();
        /** Creates a bus for every lin bus in the config that has selected signals and
         *  adds the frames of the selected lin signals, taken from the ldf of the bus.
         *  The baud rate is the speed of the ldf. Busses are sorted by hardware id,
         *  frames by id, signals by start bit, interval signals by bus, frame and signal.
         *  Requires that every selected signal exists in its ldf.
         *  @throw runtime_error if a signal cannot be built. */
        void build(const Config::ConfigDatabase & configDatabase, const std::vector<Database::LinDatabase> & linDatabases,
            const std::vector<Database::SelectedSignal> & selectedSignals, GeneratorSystem & system);
    private:
        /** Selected signal that is added to its interval once the busses are sorted. */
        struct IntervalSignal
        {
            std::string _busName;
            std::string _frameName;
            double _frequency_Hz = 0.0;
            std::string _signalName;
        };

        std::vector<IntervalSignal> _intervalSignals;

        /** Adds @p selectedSignal and, if new, its frame to its bus.
         *  @throw runtime_error if bus, ldf, frame or signal is not found. */
        void addSelectedSignal(const Database::SelectedSignal & selectedSignal,
            const std::vector<Database::LinDatabase> & linDatabases, GeneratorSystem & system);
        /** Adds the selected signals to the intervals. */
        void buildIntervals(GeneratorSystem & system) const;
        /** Busses of the config without frames.
         *  @throw runtime_error if the ldf of a bus is not loaded. */
        static std::vector<LinBus> createBusses(const Config::ConfigDatabase & configDatabase,
            const std::vector<Database::LinDatabase> & linDatabases);
        /** Frame without signals. */
        static LinFrame createFrame(const VmmParser::Ldf::LinFrame & ldfFrame);
        /** Signal with the values of its encoding type, if it has one. */
        static LinSignal createSignal(const VmmParser::Ldf::LinFrameSignal & ldfFrameSignal,
            const VmmParser::Ldf::LinSignal & ldfSignal, const VmmParser::Ldf::LdfDatabase & ldfDatabase, const std::string & displayName);
        /** @throw runtime_error if no bus has @p busName. */
        static size_t findBusIndex(const std::vector<LinBus> & busses, const std::string & busName);
        /** Index of the frame named @p frameName in @p bus, size of the frames if not found. */
        static size_t findFrameIndex(const LinBus & bus, const std::string & frameName);
        /** Index of the signal named @p signalName in @p frame, size of the signals if not found. */
        static size_t findSignalIndex(const LinFrame & frame, const std::string & signalName);
        /** Removes busses without frames, sorts busses by hardware id, frames by id and
         *  signals by start bit. */
        static void sortBusses(GeneratorSystem & system);
        /** By bus, frame and signal index. */
        static void sortIntervalSignals(std::vector<LinTraceInterval> & intervals);
    };

}
