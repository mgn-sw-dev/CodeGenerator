#include <OptiScan/Core/LogHandler.h>
#include <OptiScan/Core/System/SystemConstants.h>
#include <OptiScan/Core/System/TraceInterval.h>

using namespace std;

namespace OptiScan::Core::System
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

	TraceFileInterval::TraceFileInterval()
		: TimedTraceInterval()
	{
	}

	TraceFileInterval::TraceFileInterval(uint8_t id)
		: TimedTraceInterval(id)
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
