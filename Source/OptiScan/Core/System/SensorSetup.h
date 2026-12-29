#pragma once

#include <OptiScan/Core/System/TraceInterval.h>

namespace OptiScan::Core::System
{

    /** Inertial sensor of the edge: acceleration, angular rate and temperature. */
    class BmiSensorSetup
    {
    public:
        /** Acceleration and angular rate. */
        TimedTraceInterval _interval;
        /** Frequency of acceleration and angular rate. */
        double _sampleFrequency_Hz;
        TimedTraceInterval _temperatureInterval;

        BmiSensorSetup();
    };

    /** Pressure sensor of the edge. */
    class PressureSensorSetup
    {
    public:
        TimedTraceInterval _interval;
        double _sampleFrequency_Hz;

        PressureSensorSetup();
    };

}
