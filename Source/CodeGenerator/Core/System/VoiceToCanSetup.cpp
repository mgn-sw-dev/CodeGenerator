#include <CodeGenerator/Core/System/SystemConstants.h>
#include <CodeGenerator/Core/System/VoiceToCanSetup.h>
#include <cmath>

using namespace CodeGenerator::Core::Config;
using namespace std;

namespace CodeGenerator::Core::System
{
	VoiceToCanInterval::VoiceToCanInterval(VoiceToCanVariant variant)
		: TraceInterval(SystemConstants::IntervalId::VoiceToCanV2)
		, _sampleRate_Hz(SystemConstants::VoiceToCanSample::RateV2_Hz)
	{
		if (variant == VoiceToCanVariant::V1)
		{
			this->_id = SystemConstants::IntervalId::VoiceToCanV1;
			this->_sampleRate_Hz = SystemConstants::VoiceToCanSample::RateV1_Hz;
		}
	}

	VoiceToCanSetup::VoiceToCanSetup(VoiceToCanVariant variant)
		: _busIndex(0)
		, _interval(variant)
		, _variant(variant)
		, _version()
	{
	}

	uint64_t VoiceToCanSetup::expectedFileSize_byte() const
	{
		return this->expectedFileSizePerSecond_byte() * SystemConstants::VoiceToCanRecording::Time_s;
	}

	uint64_t VoiceToCanSetup::expectedFileSizePerSecond_byte() const
	{
		using Recording = SystemConstants::VoiceToCanRecording;
		const uint32_t samplesPerInterval = static_cast<uint32_t>(ceil(this->_interval._sampleRate_Hz / Recording::IntervalsPerSecond));
		const uint32_t intervalSize_byte = SystemConstants::TraceFile::HeaderSize_byte + Recording::SampleIndexSize_byte
			+ samplesPerInterval * Recording::SampleSize_byte + SystemConstants::TraceFile::ChecksumSize_byte;
		return static_cast<uint64_t>(TraceFileInterval::toTraceFileSize(intervalSize_byte)) * Recording::IntervalsPerSecond;
	}

	uint64_t VoiceToCanSetup::expectedSampleCount() const
	{
		return static_cast<uint64_t>(ceil(this->_interval._sampleRate_Hz * SystemConstants::VoiceToCanRecording::Time_s));
	}
}
