#include <CodeGenerator/Core/Generator/SpecificationConstants.h>
#include <CodeGenerator/Core/Generator/SpecificationGeneratorSensor.h>
#include <CodeGenerator/Core/Generator/SystemGeneratorConstants.h>
#include <string>
#include <utility>
#include <vector>

using namespace CodeGenerator::Core::System;
using namespace nlohmann;
using namespace std;

namespace CodeGenerator::Core::Generator
{
	json SpecificationGeneratorSensor::createBmiData(const BmiSensorSetup & bmiSensor)
	{
		json result = SpecificationGeneratorSensor::createIntervalData(bmiSensor._interval,
			SpecificationGeneratorSensor::createBmiSignals());
		result[SystemGeneratorConstants::Frequency_Hz] = bmiSensor._interval._sampleFrequency_Hz;
		return result;
	}

	json SpecificationGeneratorSensor::createBmiSignals()
	{
		const string metrePerSquareSecond = "m/s\xC2\xB2";
		const string degreePerSecond = "\xC2\xB0/s";
		const vector<pair<string, string>> namesAndUnits =
		{
			{ "AccelerationX", metrePerSquareSecond },
			{ "AccelerationY", metrePerSquareSecond },
			{ "AccelerationZ", metrePerSquareSecond },
			{ "TiltingX", degreePerSecond },
			{ "TiltingY", degreePerSecond },
			{ "TiltingZ", degreePerSecond }
		};
		json samples = SpecificationGeneratorSensor::createSignalData("Samples", SpecificationConstants::Type::List);
		samples[SystemGeneratorConstants::EntryTimestampHeaderType] = SpecificationConstants::Type::Int64_us;
		samples[SystemGeneratorConstants::ItemEntries] = json::array();
		for (const auto & [name, unit] : namesAndUnits)
		{
			samples[SystemGeneratorConstants::ItemEntries].push_back(SpecificationGeneratorSensor::createSignalData(
				"EstinoEdge" + name, SpecificationConstants::Type::Float64, unit));
		}
		json result = json::array();
		result.push_back(SpecificationGeneratorSensor::createSignalData("StartTick", SpecificationConstants::Type::Int64_us));
		result.push_back(SpecificationGeneratorSensor::createSignalData("StepCount", SpecificationConstants::Type::UInt32));
		result.push_back(samples);
		return result;
	}

	json SpecificationGeneratorSensor::createBmiTemperatureIntervalData(const BmiSensorSetup & bmiSensor)
	{
		json signals = json::array();
		signals.push_back(SpecificationGeneratorSensor::createUnscaledSignalData("EstinoEdgeTemperature",
			SpecificationConstants::Type::Float64, "\xC2\xB0" "C"));
		return SpecificationGeneratorSensor::createBytestreamData(bmiSensor._temperatureInterval, "BmiTemperature", signals);
	}

	json SpecificationGeneratorSensor::createPressureIntervalData(const PressureSensorSetup & pressureSensor)
	{
		json signals = json::array();
		signals.push_back(SpecificationGeneratorSensor::createUnscaledSignalData("Pressure",
			SpecificationConstants::Type::Float64, "hPa"));
		return SpecificationGeneratorSensor::createBytestreamData(pressureSensor._interval, "PressureSensor", signals);
	}
}
