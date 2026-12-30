#pragma once

#include <CodeGenerator/Core/Config/ConfigDatabase.h>
#include <CodeGenerator/Core/System/GeneratorSystem.h>
#include <CodeGenerator/Core/System/SystemBuilderBase.h>

namespace CodeGenerator::Core::System
{

    /** Builds the sensors of the edge from the config. */
    class SystemBuilderSensor : public SystemBuilderBase
    {
    public:
        SystemBuilderSensor();
        /** Sets @ref GeneratorSystem::_bmiSensor and @ref GeneratorSystem::_pressureSensor if the
         *  config has a frequency for them.
         *  @throw runtime_error if a sensor does not support its frequency. */
        void build(const Config::ConfigDatabase & configDatabase, GeneratorSystem & system) const;
    private:
        /** @throw runtime_error if the sensor does not support @p sampleFrequency_Hz. */
        static BmiSensorSetup createBmiSensor(double sampleFrequency_Hz);
        /** @throw runtime_error if the sensor does not support @p intervalFrequency_Hz. */
        static PressureSensorSetup createPressureSensor(double intervalFrequency_Hz);
    };

}
