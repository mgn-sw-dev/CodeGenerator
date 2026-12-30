#pragma once

#include <CodeGenerator/Core/Generator/SpecificationGeneratorBase.h>
#include <CodeGenerator/Core/System/SensorSetup.h>
#include <Extern/Nlohmann/json.hpp>

namespace CodeGenerator::Core::Generator
{

    /** Describes the intervals of the sensors for the @ref SpecificationGenerator. Order and types
     *  of the signals must match the TraceIntervalWriter of the firmware. */
    class SpecificationGeneratorSensor : private SpecificationGeneratorBase
    {
    public:
        /** Acceleration and angular rate. The frequency is the one of the samples, not of the
         *  interval. */
        static nlohmann::json createBmiData(const System::BmiSensorSetup & bmiSensor);
        /** */
        static nlohmann::json createBmiTemperatureIntervalData(const System::BmiSensorSetup & bmiSensor);
        /** */
        static nlohmann::json createPressureIntervalData(const System::PressureSensorSetup & pressureSensor);
    private:
        /** Start time, count of steps and the list of samples. */
        static nlohmann::json createBmiSignals();
    };

}
