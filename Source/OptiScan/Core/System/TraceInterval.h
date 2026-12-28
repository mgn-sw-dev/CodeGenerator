#pragma once

#include <cstdint>

namespace OptiScan::Core::System
{

    /** Interval of the trace, identified by an id that is unique over all interval types. */
    class TraceInterval
    {
    public:
        uint8_t _id;

        TraceInterval();
        /** */
        explicit TraceInterval(uint8_t id);
    };

    /** Interval sampled with a fixed frequency. */
    class TimedTraceInterval : public TraceInterval
    {
    public:
        double _frequency_Hz;

        TimedTraceInterval();
        /** */
        explicit TimedTraceInterval(uint8_t id);
    };

}
