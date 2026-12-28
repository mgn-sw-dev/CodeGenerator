#include <OptiScan/Core/System/SystemConstants.h>
#include <OptiScan/Core/System/VoiceToCanSetup.h>

using namespace OptiScan::Core::Config;

namespace OptiScan::Core::System
{
	VoiceToCanInterval::VoiceToCanInterval(VoiceToCanVariant variant)
		: TraceInterval(SystemConstants::IntervalId::VoiceToCanV2)
		, _recordingTime_s(SystemConstants::VoiceToCanSample::RecordingTime_s)
		, _sampleBitLength(SystemConstants::VoiceToCanSample::BitLength)
		, _sampleChannelCount(SystemConstants::VoiceToCanSample::ChannelCount)
		, _sampleIsSigned(SystemConstants::VoiceToCanSample::IsSigned)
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
}
