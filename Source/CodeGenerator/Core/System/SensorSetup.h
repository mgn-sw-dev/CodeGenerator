#pragma once

#include <CodeGenerator/Core/System/SensorInterval.h>

namespace CodeGenerator::Core::System
{

    /** Inertial sensor of the edge: acceleration, angular rate and temperature. */
    class BmiSensorSetup
    {
    public:
        /** Acceleration and angular rate. */
        BmiInterval _interval;
        SensorValueInterval _temperatureInterval;

        BmiSensorSetup();
    };

    /** Pressure sensor of the edge. Its only setting is the frequency of the interval. */
    class PressureSensorSetup
    {
    public:
        SensorValueInterval _interval;

        PressureSensorSetup();
        /** Frequency the sensor itself measures with. Faster than the interval, so every
         *  interval has a new value. */
        double sensorFrequency_Hz() const;
    };

}
