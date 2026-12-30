#include <CodeGenerator/Core/System/SensorSetup.h>
#include <CodeGenerator/Core/System/SystemConstants.h>

namespace CodeGenerator::Core::System
{
	BmiSensorSetup::BmiSensorSetup()
		: _interval()
		, _temperatureInterval(SystemConstants::IntervalId::BmiTemperature, "Bmi temperature interval")
	{
	}

	PressureSensorSetup::PressureSensorSetup()
		: _interval(SystemConstants::IntervalId::PressureSensor, "Pressure interval")
	{
	}

	double PressureSensorSetup::sensorFrequency_Hz() const
	{
		return this->_interval._frequency_Hz * SystemConstants::PressureSensor::SamplesPerInterval;
	}
}
