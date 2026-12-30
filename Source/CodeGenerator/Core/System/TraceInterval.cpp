#include <CodeGenerator/Core/Log/LogHandler.h>
#include <CodeGenerator/Core/System/SystemConstants.h>
#include <CodeGenerator/Core/System/TraceInterval.h>

using namespace CodeGenerator::Core::Log;
using namespace std;

namespace CodeGenerator::Core::System
{
	TimedTraceInterval::TimedTraceInterval()
		: TraceInterval()
		, _frequency_Hz(0.0)
	{
	}

	TimedTraceInterval::TimedTraceInterval(uint8_t id)
		: TraceInterval(id)
		, _frequency_Hz(0.0)
	{
	}

	string TimedTraceInterval::getFrequencyAsString() const
	{
		return LogHandler::doubleToString(this->_frequency_Hz);
	}

	TraceFileInterval::TraceFileInterval(const string & name)
		: TimedTraceInterval()
		, _name(name)
	{
	}

	TraceFileInterval::TraceFileInterval(uint8_t id, const string & name)
		: TimedTraceInterval(id)
		, _name(name)
	{
	}

	TraceIntervalSize TraceFileInterval::calculateSize(const GeneratorSystem & system) const
	{
		constexpr uint32_t overhead_byte = SystemConstants::TraceFile::HeaderSize_byte + SystemConstants::TraceFile::ChecksumSize_byte;
		TraceIntervalSize result = this->calculatePayloadSize(system);
		result._max_byte += overhead_byte;
		result._min_byte += overhead_byte;
		return result;
	}

	TraceIntervalSize TraceFileInterval::calculateTraceFileSize(const GeneratorSystem & system) const
	{
		TraceIntervalSize result = this->calculateSize(system);
		result._max_byte = TraceFileInterval::toTraceFileSize(result._max_byte);
		result._min_byte = TraceFileInterval::toTraceFileSize(result._min_byte);
		return result;
	}

	string TraceFileInterval::detailStringForLog(const GeneratorSystem &) const
	{
		return "";
	}

	string TraceFileInterval::intervalStringForLog(const GeneratorSystem & system) const
	{
		const TraceIntervalSize size = this->calculateSize(system);
		const TraceIntervalSize traceFileSize = this->calculateTraceFileSize(system);
		const double max_bytePerSecond = traceFileSize._max_byte * this->_frequency_Hz;
		const double min_bytePerSecond = traceFileSize._min_byte * this->_frequency_Hz;
		return "\n\t- " + this->intervalTitleToString()
			+ this->detailStringForLog(system)
			+ "\n\t\t- Frequency: " + this->getFrequencyAsString() + " Hz"
			+ "\n\t\t- Interval size: "
			+ LogHandler::rangeToString(to_string(size._min_byte), to_string(size._max_byte)) + " bytes"
			+ "\n\t\t- Size in trace file: "
			+ LogHandler::rangeToString(to_string(traceFileSize._min_byte), to_string(traceFileSize._max_byte)) + " bytes ("
			+ LogHandler::rangeToString(LogHandler::doubleToString(min_bytePerSecond),
				LogHandler::doubleToString(max_bytePerSecond)) + " bytes/s)";
	}

	string TraceFileInterval::intervalTitleToString() const
	{
		return this->_name + " (" + this->getIdAsString() + "):";
	}

	uint32_t TraceFileInterval::toTraceFileSize(uint32_t size_byte)
	{
		using Constants = SystemConstants::TraceFile;
		// The last block is filled up with padding.
		const uint32_t blockCount = (size_byte + Constants::Base64DecodedBlockSize_byte - 1) / Constants::Base64DecodedBlockSize_byte;
		return blockCount * Constants::Base64EncodedBlockSize_byte + Constants::MarkerSize_byte;
	}

	TraceInterval::TraceInterval()
		: _id(0)
	{
	}

	TraceInterval::TraceInterval(uint8_t id)
		: _id(id)
	{
	}

	std::string TraceInterval::getIdAsString() const
	{
		return to_string(this->_id);
	}
}
