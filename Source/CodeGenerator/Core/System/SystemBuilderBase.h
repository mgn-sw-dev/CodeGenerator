#pragma once

#include <CodeGenerator/Core/Log/LogHandler.h>
#include <cstdint>
#include <string>
#include <vector>

namespace CodeGenerator::Core::System
{

    /** Interval handling and logging shared by the system builders. */
    class SystemBuilderBase
    {
    public:
        virtual ~SystemBuilderBase() = default;
        /** */
        void setLogHandler(Log::LogHandler * logHandler);
    protected:
        Log::LogHandler * _logHandler;

        SystemBuilderBase();
        /** Adds @p signalRef to the interval of @p frequency_Hz, see @ref findOrCreateInterval.
         *  @throw runtime_error if @p frequency_Hz is not greater than 0. */
        template<typename TInterval, typename TSignalRef>
        static void addSignalToInterval(std::vector<TInterval> & intervals, const TSignalRef & signalRef, double frequency_Hz);
        /** Gives the intervals the ids from @p minimumId on, in their order.
         *  @throw runtime_error if there are more intervals than ids. */
        template<typename TInterval>
        static void assignIntervalIds(std::vector<TInterval> & intervals, uint8_t minimumId, uint8_t maximumId,
            const std::string & intervalType);
        /** Interval of @p frequency_Hz, it is created if there is none yet. Frequencies are
         *  compared exactly.
         *  @throw runtime_error if @p frequency_Hz is not greater than 0. */
        template<typename TInterval>
        static TInterval & findOrCreateInterval(std::vector<TInterval> & intervals, double frequency_Hz);
        /** */
        void logInfo(const std::string & message) const;
        /** */
        void logWarning(const std::string & message) const;
        /** Fastest first; intervals with the same frequency keep their order. */
        template<typename TInterval>
        static void sortIntervalsByFrequency(std::vector<TInterval> & intervals);
    };

}
#include <CodeGenerator/Core/System/SystemBuilderBase.inl.h>
