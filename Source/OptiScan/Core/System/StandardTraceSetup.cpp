#include <OptiScan/Core/System/StandardTraceSetup.h>
#include <OptiScan/Core/System/SystemConstants.h>

namespace OptiScan::Core::System
{
	StandardTraceSetup::StandardTraceSetup()
		: _busses()
		, _interval(SystemConstants::IntervalId::StandardTrace)
		, _prefetchTime_s(0)
		, _recordTime_s(0)
		, _triggers()
		, _version()
	{
	}

	uint64_t StandardTraceSetup::core0BufferSize_byte() const
	{
		const uint64_t timeWindow_s = static_cast<uint64_t>(this->_prefetchTime_s) + this->_recordTime_s;
		return this->expectedMessagesPerSecond() * timeWindow_s * SystemConstants::StandardTraceMemory::CanSampleSize_byte;
	}

	uint64_t StandardTraceSetup::expectedMessagesPerSecond() const
	{
		uint64_t result = 0;
		for (const StandardTraceBus & bus : this->_busses)
		{
			result += bus._expectedMessagesPerSecond;
		}
		return result;
	}

	uint64_t StandardTraceSetup::sharedCapacity() const
	{
		return this->expectedMessagesPerSecond() * SystemConstants::StandardTraceMemory::SharedInterval_ms / 1000;
	}

	uint64_t StandardTraceSetup::sharedSize_byte() const
	{
		return this->sharedCapacity() * SystemConstants::StandardTraceMemory::SharedEntrySize_byte;
	}
}
