#include <OptiScan/Core/System/SystemBuilderSensor.h>
#include <OptiScan/Core/System/SystemConstants.h>
#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>

using namespace OptiScan::Core::Config;
using namespace std;

namespace OptiScan::Core::System
{
	SystemBuilderSensor::SystemBuilderSensor()
		: SystemBuilderBase()
	{
	}

	void SystemBuilderSensor::build(const ConfigDatabase & configDatabase, GeneratorSystem & system) const
	{
		system._bmiSensor.reset();
		system._pressureSensor.reset();
		if (configDatabase._bmiSensorFrequency_Hz.has_value())
		{
			system._bmiSensor = SystemBuilderSensor::createBmiSensor(*configDatabase._bmiSensorFrequency_Hz);
		}
		if (configDatabase._pressureSensorFrequency_Hz.has_value())
		{
			system._pressureSensor = SystemBuilderSensor::createPressureSensor(*configDatabase._pressureSensorFrequency_Hz);
		}
	}

	BmiSensorSetup SystemBuilderSensor::createBmiSensor(double sampleFrequency_Hz)
	{
		const vector<double> & supported_Hz = SystemConstants::BmiSensor::SampleFrequencies_Hz;
		if (find(supported_Hz.cbegin(), supported_Hz.cend(), sampleFrequency_Hz) == supported_Hz.cend())
		{
			string frequencies;
			for (const double frequency_Hz : supported_Hz)
			{
				frequencies += " " + LogHandler::doubleToString(frequency_Hz);
			}
			throw runtime_error("SystemBuilderSensor::createBmiSensor: the bmi sensor does not support a sample frequency of "
				+ LogHandler::doubleToString(sampleFrequency_Hz) + " Hz, supported are (Hz):" + frequencies);
		}
		BmiSensorSetup result;
		result._interval._frequency_Hz = SystemConstants::BmiSensor::IntervalFrequency_Hz;
		result._sampleFrequency_Hz = sampleFrequency_Hz;
		result._temperatureInterval._frequency_Hz = SystemConstants::BmiSensor::TemperatureIntervalFrequency_Hz;
		return result;
	}

	PressureSensorSetup SystemBuilderSensor::createPressureSensor(double intervalFrequency_Hz)
	{
		using Sensor = SystemConstants::PressureSensor;
		const double sampleFrequency_Hz = intervalFrequency_Hz * Sensor::SamplesPerInterval;
		if (!(0.0 < sampleFrequency_Hz && sampleFrequency_Hz <= Sensor::SampleFrequencyMax_Hz))
		{
			throw runtime_error("SystemBuilderSensor::createPressureSensor: the pressure sensor does not support an interval "
				"frequency of " + LogHandler::doubleToString(intervalFrequency_Hz) + " Hz, the maximum is "
				+ LogHandler::doubleToString(Sensor::SampleFrequencyMax_Hz / Sensor::SamplesPerInterval) + " Hz");
		}
		PressureSensorSetup result;
		result._interval._frequency_Hz = intervalFrequency_Hz;
		result._sampleFrequency_Hz = sampleFrequency_Hz;
		return result;
	}
}
