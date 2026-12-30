#include <CodeGenerator/Core/Log/LogHandler.h>
#include <CodeGenerator/Core/System/SensorInterval.h>
#include <cmath>

using namespace CodeGenerator::Core::Log;
using namespace std;

namespace CodeGenerator::Core::System
{
	BmiInterval::BmiInterval()
		: TraceFileInterval(SystemConstants::IntervalId::BmiSensor, "Bmi interval")
		, _sampleFrequency_Hz(0.0)
	{
	}

	TraceIntervalSize BmiInterval::calculatePayloadSize(const GeneratorSystem &) const
	{
		const double samplesPerInterval = this->_sampleFrequency_Hz / this->_frequency_Hz;
		const uint32_t sampleCountMax = static_cast<uint32_t>(ceil(samplesPerInterval));
		const uint32_t sampleCountMin = static_cast<uint32_t>(floor(samplesPerInterval));
		TraceIntervalSize result;
		result._max_byte = BmiInterval::SamplesHeaderSize_byte + sampleCountMax * BmiInterval::SampleSize_byte;
		result._min_byte = BmiInterval::SamplesHeaderSize_byte + sampleCountMin * BmiInterval::SampleSize_byte;
		return result;
	}

	string BmiInterval::detailStringForLog(const GeneratorSystem &) const
	{
		return "\n\t\t- Sample frequency: " + this->getSampleFrequencyAsString() + " Hz";
	}

	string BmiInterval::getSampleFrequencyAsString() const
	{
		return LogHandler::doubleToString(this->_sampleFrequency_Hz);
	}

	SensorValueInterval::SensorValueInterval(uint8_t id, const string & name)
		: TraceFileInterval(id, name)
	{
	}

	TraceIntervalSize SensorValueInterval::calculatePayloadSize(const GeneratorSystem &) const
	{
		constexpr uint32_t size_byte = SensorValueInterval::ValidSize_byte + SensorValueInterval::ValueSize_byte;
		TraceIntervalSize result;
		result._max_byte = size_byte;
		result._min_byte = size_byte;
		return result;
	}
}
