#pragma once

#include <cstdint>
#include <string>

namespace OptiScan::Core::System
{

    class GeneratorSystem;

    /** Size of a written interval. Both values are equal if the interval always has the same
     *  size. Intervals the firmware does not write, for example without valid data, do not count
     *  as minimum. */
    struct TraceIntervalSize
    {
        uint32_t _max_byte = 0;
        uint32_t _min_byte = 0;
    };

    /** Interval of the trace, identified by an id that is unique over all interval types. */
    class TraceInterval
    {
    public:
        uint8_t _id;

        TraceInterval();
        /** */
        explicit TraceInterval(uint8_t id);
        /** @return Id as string. */
        std::string getIdAsString() const;

    };

    /** Interval sampled with a fixed frequency. */
    class TimedTraceInterval : public TraceInterval
    {
    public:
        double _frequency_Hz;

        TimedTraceInterval();
        /** */
        explicit TimedTraceInterval(uint8_t id);
        /** @return Frequency_Hz as string. */
        std::string getFrequencyAsString() const;
    };

    /** Interval the firmware writes into the trace file: header, payload and checksum, encoded
     *  as base64. Standard trace and voice have their own files and are no trace file intervals. */
    class TraceFileInterval : public TimedTraceInterval
    {
    public:
        TraceFileInterval();
        /** */
        explicit TraceFileInterval(uint8_t id);
        virtual ~TraceFileInterval() = default;
        /** Size of header, payload and checksum before the base64 encoding. */
        TraceIntervalSize calculateSize(const GeneratorSystem & system) const;
        /** Size in the trace file: encoded as base64 and with the markers around the interval. */
        TraceIntervalSize calculateTraceFileSize(const GeneratorSystem & system) const;
    protected:
        /** Size of the data between header and checksum. Must match the TraceIntervalWriter of
         *  the firmware. */
        virtual TraceIntervalSize calculatePayloadSize(const GeneratorSystem & system) const = 0;
    private:
        /** Size of @p size_byte bytes in the trace file. */
        static uint32_t toTraceFileSize(uint32_t size_byte);
    };

}
