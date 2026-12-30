#pragma once

#include <CodeGenerator/Core/Log/LogHandler.h>
#include <CodeGenerator/Core/System/GeneratorSystem.h>
#include <cstdint>
#include <string>

namespace CodeGenerator::Core::System
{

    /** Writes the content and the trace file size of a @ref GeneratorSystem to the log. */
    class SystemLogger
    {
    public:
        SystemLogger();
        /** Logs the expected size of a standard trace as info. It is only written after a
         *  trigger, so it is no part of the trace file summary. Logs nothing if the system has no
         *  standard trace. */
        void logStandardTraceSummary(const GeneratorSystem & system) const;
        /** Logs the content of @p system as info. */
        void logSystem(const GeneratorSystem & system) const;
        /** Logs the size of the trace file per second over all intervals as info. */
        void logTraceFileSummary(const GeneratorSystem & system) const;
        /** Logs the maximum size of the json written for each trigger as info. There is no size
         *  per second, because it is unknown how often a trigger occurs. Logs nothing if the system
         *  has no standard trace. */
        void logTriggerSummary(const GeneratorSystem & system) const;
        /** Logs the expected size of a voice recording as info. It has its own file, so it is no
         *  part of the trace file summary. Logs nothing if the system has no VoiceToCan. */
        void logVoiceToCanSummary(const GeneratorSystem & system) const;
        /** */
        void setLogHandler(Log::LogHandler * logHandler);
    private:
        static constexpr double BitsPerMegabit = 1000000.0;
        static constexpr double BytesPerKibibyte = 1024.0;
        static constexpr double BytesPerMebibyte = 1024.0 * 1024.0;
        /** Decimal places of the data rate, most systems need less than 1 MBit/s. */
        static constexpr int DataRatePrecision = 3;

        Log::LogHandler * _logHandler;

        /** Can busses and intervals. */
        static std::string canToString(const GeneratorSystem & system);
        /** Data rate for the modem in MBit/s (10^6 bits). */
        static std::string dataRateToString(double min_bytePerSecond, double max_bytePerSecond);
        /** Name and id of every gps source. */
        static std::string gpsSourcesToString(const GeneratorSystem & system);
        /** Can, Lin and Xcp bus interfaces. */
        static std::string interfacesToString(const GeneratorSystem & system);
        /** Lin busses and intervals. */
        static std::string linToString(const GeneratorSystem & system);
        /** */
        void logInfo(const std::string & message) const;
        /** Can bus load, dm1 and sensor intervals, empty if the system has none of them. */
        static std::string optionalIntervalsToString(const GeneratorSystem & system);
        /** In KiB/s, small sizes in bytes/s. */
        static std::string sizePerSecondToString(double min_bytePerSecond, double max_bytePerSecond);
        /** File size in MiB, small sizes in KiB. */
        static std::string sizeToString(uint64_t size_byte);
        /** Empty if the system has no standard trace. */
        static std::string standardTraceToString(const GeneratorSystem & system);
        /** Empty if the system has no VoiceToCan. */
        static std::string voiceToCanToString(const GeneratorSystem & system);
        /** Xcp busses and intervals. */
        static std::string xcpToString(const GeneratorSystem & system);
    };

}
