#include <CodeGenerator/Core/Generator/ProjectHeaderGenerator.h>
#include <CodeGenerator/Core/Generator/SystemGeneratorConstants.h>
#include <CodeGenerator/Core/Generator/TemplateRenderer.h>
#include <CodeGenerator/Core/System/SystemConstants.h>
#include <algorithm>

using namespace CodeGenerator::Core::Common;
using namespace CodeGenerator::Core::System;
using namespace nlohmann;
using namespace std;

namespace CodeGenerator::Core::Generator
{
	json ProjectHeaderGenerator::createData(const GeneratorSystem & system, const DateTime & time)
	{
		json result;
		result[SystemGeneratorConstants::GenerationTime] = time.toDisplayString();
		result[SystemGeneratorConstants::SystemName] = system._projectInfo._systemName + " "
			+ system._projectInfo.generationToString();
		return result;
	}

	json ProjectHeaderGenerator::createIntervalData(const TimedTraceInterval & interval)
	{
		json result;
		result[SystemGeneratorConstants::Frequency_Hz] = interval._frequency_Hz;
		result[SystemGeneratorConstants::Id] = interval._id;
		return result;
	}

	string ProjectHeaderGenerator::generateSensor(const GeneratorSystem & system, const DateTime & time)
	{
		json data = ProjectHeaderGenerator::createData(system, time);
		data[SystemGeneratorConstants::HasBmiSensor] = system._bmiSensor.has_value();
		data[SystemGeneratorConstants::HasPressureSensor] = system._pressureSensor.has_value();
		if (system._bmiSensor.has_value())
		{
			const double sampleFrequency_Hz = system._bmiSensor->_interval._sampleFrequency_Hz;
			// The firmware names the data rates Hz12_5, Hz25, ...
			string outputDataRate = "Hz" + TemplateRenderer::numberToString(sampleFrequency_Hz);
			replace(outputDataRate.begin(), outputDataRate.end(), '.', '_');
			json & bmiSensor = data[SystemGeneratorConstants::BmiSensor];
			bmiSensor[SystemGeneratorConstants::CutOffFrequency_Hz] = TemplateRenderer::numberToString(sampleFrequency_Hz / 2.0);
			bmiSensor[SystemGeneratorConstants::Interval] = ProjectHeaderGenerator::createIntervalData(system._bmiSensor->_interval);
			bmiSensor[SystemGeneratorConstants::OutputDataRate] = outputDataRate;
			bmiSensor[SystemGeneratorConstants::SharedBufferTime_s] = SystemConstants::BmiSensor::SharedBufferTime_s;
			bmiSensor[SystemGeneratorConstants::TemperatureInterval] =
				ProjectHeaderGenerator::createIntervalData(system._bmiSensor->_temperatureInterval);
		}
		if (system._pressureSensor.has_value())
		{
			json & pressureSensor = data[SystemGeneratorConstants::PressureSensor];
			pressureSensor[SystemGeneratorConstants::Interval] =
				ProjectHeaderGenerator::createIntervalData(system._pressureSensor->_interval);
			pressureSensor[SystemGeneratorConstants::SampleFrequency_Hz] = system._pressureSensor->sensorFrequency_Hz();
		}
		return TemplateRenderer::render(ProjectHeaderGenerator::SensorFileName + ProjectHeaderGenerator::TemplateExtension, data);
	}

	string ProjectHeaderGenerator::generateStandardTrace(const GeneratorSystem & system, const DateTime & time)
	{
		using TimeWindow = SystemConstants::StandardTraceTimeWindow;
		const uint32_t sharedInterval_ms = SystemConstants::StandardTraceMemory::SharedInterval_ms;
		const uint64_t mebibyte = 1024 * 1024;
		const StandardTraceSetup & standardTrace = system._standardTrace.value();
		json data = ProjectHeaderGenerator::createData(system, time);
		// Rounded up.
		data[SystemGeneratorConstants::Core0BufferSize_MiB] = (standardTrace.core0BufferSize_byte() + mebibyte - 1) / mebibyte;
		data[SystemGeneratorConstants::DirectBufferSize_byte] = standardTrace.directBufferSize_byte();
		data[SystemGeneratorConstants::ExtensionCountMax] = TimeWindow::ExtensionCountMax;
		data[SystemGeneratorConstants::ExtensionTime_mus] =
			ProjectHeaderGenerator::secondsToMicroseconds(TimeWindow::ExtensionTime_s);
		data[SystemGeneratorConstants::PrefetchTime_mus] =
			ProjectHeaderGenerator::secondsToMicroseconds(standardTrace._prefetchTime_s);
		data[SystemGeneratorConstants::RecordTime_mus] =
			ProjectHeaderGenerator::secondsToMicroseconds(standardTrace._recordTime_s);
		data[SystemGeneratorConstants::SharedCapacity] = standardTrace.sharedCapacity();
		data[SystemGeneratorConstants::SharedInterval_ms] = sharedInterval_ms;
		data[SystemGeneratorConstants::SharedInterval_s] = TemplateRenderer::numberToString(sharedInterval_ms / 1000.0);
		return TemplateRenderer::render(
			ProjectHeaderGenerator::StandardTraceFileName + ProjectHeaderGenerator::TemplateExtension, data);
	}

	string ProjectHeaderGenerator::generateVoiceToCan(const GeneratorSystem & system, const DateTime & time)
	{
		const VoiceToCanSetup & voiceToCan = system._voiceToCan.value();
		json data = ProjectHeaderGenerator::createData(system, time);
		data[SystemGeneratorConstants::IntervalId] = voiceToCan._interval._id;
		data[SystemGeneratorConstants::Variant] = "V" + to_string(static_cast<uint32_t>(voiceToCan._variant));
		return TemplateRenderer::render(ProjectHeaderGenerator::VoiceToCanFileName + ProjectHeaderGenerator::TemplateExtension, data);
	}

	string ProjectHeaderGenerator::secondsToMicroseconds(uint32_t seconds)
	{
		string result = "0";
		if (seconds > 0)
		{
			// Seconds are uint8_t in the config, so they need no separator themselves.
			result = to_string(seconds) + "'000'000";
		}
		return result;
	}
}
