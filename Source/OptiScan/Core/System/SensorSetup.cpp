#include <OptiScan/Core/System/SensorSetup.h>
#include <OptiScan/Core/System/SystemConstants.h>

namespace OptiScan::Core::System
{
	BmiSensorSetup::BmiSensorSetup()
		: _interval(SystemConstants::IntervalId::BmiSensor)
		, _sampleFrequency_Hz(0.0)
		, _temperatureInterval(SystemConstants::IntervalId::BmiTemperature)
	{
	}

	PressureSensorSetup::PressureSensorSetup()
		: _interval(SystemConstants::IntervalId::PressureSensor)
		, _sampleFrequency_Hz(0.0)
	{
	}
}
