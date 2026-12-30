#include <CodeGenerator/Core/System/StandardTraceSetup.h>
#include <CodeGenerator/Core/System/SystemConstants.h>

using namespace CodeGenerator::Core::Config;
using namespace std;

namespace CodeGenerator::Core::System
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

	uint64_t StandardTraceSetup::directBufferSize_byte() const
	{
		using Memory = SystemConstants::StandardTraceMemory;
		using TimeWindow = SystemConstants::StandardTraceTimeWindow;
		const uint64_t fileCount = static_cast<uint64_t>(this->_prefetchTime_s) + this->_recordTime_s
			+ TimeWindow::ExtensionCountMax * TimeWindow::ExtensionTime_s + Memory::DirectFileCountReserve;
		return fileCount * Memory::DirectFileNameSize_byte;
	}

	uint64_t StandardTraceSetup::expectedDataPerSecond_byte() const
	{
		uint64_t result = 0;
		for (const StandardTraceBus & bus : this->_busses)
		{
			result += bus._expectedDataPerSecond_byte;
		}
		return result;
	}

	uint64_t StandardTraceSetup::expectedExtensionSize_byte() const
	{
		using TimeWindow = SystemConstants::StandardTraceTimeWindow;
		return this->expectedFileSizePerSecond_byte() * TimeWindow::ExtensionCountMax * TimeWindow::ExtensionTime_s;
	}

	uint64_t StandardTraceSetup::expectedFileSizePerSecond_byte() const
	{
		constexpr uint32_t overhead_byte = SystemConstants::TraceFile::HeaderSize_byte + SystemConstants::TraceFile::ChecksumSize_byte;
		const uint64_t messageSize_byte = this->expectedDataPerSecond_byte()
			+ this->expectedMessagesPerSecond() * SystemConstants::StandardTraceMessage::DataInformationSize_byte;
		// The messages are distributed evenly, a remainder counts as full byte of every interval.
		const uint64_t payloadSize_byte = (messageSize_byte + StandardTraceSetup::IntervalsPerSecond - 1)
			/ StandardTraceSetup::IntervalsPerSecond;
		const uint32_t intervalSize_byte = static_cast<uint32_t>(payloadSize_byte) + overhead_byte;
		return static_cast<uint64_t>(TraceFileInterval::toTraceFileSize(intervalSize_byte)) * StandardTraceSetup::IntervalsPerSecond;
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

	uint64_t StandardTraceSetup::expectedPrefetchSize_byte() const
	{
		return this->expectedFileSizePerSecond_byte() * this->_prefetchTime_s;
	}

	uint64_t StandardTraceSetup::expectedRecordSize_byte() const
	{
		return this->expectedFileSizePerSecond_byte() * this->_recordTime_s;
	}

	string StandardTraceSetup::longestTriggerJson(size_t triggerIndex) const
	{
		using Json = SystemConstants::TriggerJson;
		const Trigger & trigger = this->_triggers.at(triggerIndex);
		string result = "[{\"TriggerId\":" + to_string(triggerIndex + 1)
			+ ",\"Timestamp\":\"" + Json::Timestamp + "\""
			+ ",\"TriggerReason\":{\"MessageId\":" + Json::UInt32Max;
		if (trigger._type == TriggerType::VoiceToCanButton)
		{
			result += string(",\"TriggerValue\":") + Json::UInt32Max;
		}
		result += "},\"Signals\":[";
		const size_t signalCount = trigger._signals.size() + Json::GpsSignalCount;
		for (size_t index = 0; index < signalCount; index++)
		{
			if (index > 0)
			{
				result += ",";
			}
			result += "{\"Id\":" + to_string(index + 1) + ",\"PhysicalValue\":" + Json::PhysicalValueMax + "}";
		}
		return result + "]}]";
	}

	uint32_t StandardTraceSetup::maxTriggerSize_byte(size_t triggerIndex) const
	{
		constexpr uint32_t overhead_byte = SystemConstants::TraceFile::HeaderSize_byte + SystemConstants::TraceFile::ChecksumSize_byte;
		return TraceFileInterval::toTraceFileSize(static_cast<uint32_t>(this->longestTriggerJson(triggerIndex).size()) + overhead_byte);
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
