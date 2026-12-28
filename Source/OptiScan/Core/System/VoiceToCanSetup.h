#pragma once

#include <OptiScan/Core/Common/Version.h>
#include <OptiScan/Core/Config/ConfigDatabaseCan.h>
#include <OptiScan/Core/System/TraceInterval.h>
#include <cstddef>
#include <cstdint>

namespace OptiScan::Core::System
{

    /** Voice samples of a VoiceToCan box. */
    class VoiceToCanInterval : public TraceInterval
    {
    public:
        uint32_t _recordingTime_s;
        uint8_t _sampleBitLength;
        uint8_t _sampleChannelCount;
        bool _sampleIsSigned;
        double _sampleRate_Hz;

        /** Interval with the id and sample rate of @p variant. */
        explicit VoiceToCanInterval(Config::VoiceToCanVariant variant);
    };

    /** VoiceToCan box connected to a can bus. */
    class VoiceToCanSetup
    {
    public:
        /** Index in @ref GeneratorSystem::_canBusses, the bus has no messages. */
        size_t _busIndex;
        VoiceToCanInterval _interval;
        Config::VoiceToCanVariant _variant;
        Common::Version _version;

        /** */
        explicit VoiceToCanSetup(Config::VoiceToCanVariant variant);
    };

}
