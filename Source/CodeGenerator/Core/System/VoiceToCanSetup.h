#pragma once

#include <CodeGenerator/Core/Common/Version.h>
#include <CodeGenerator/Core/Config/ConfigDatabaseCan.h>
#include <CodeGenerator/Core/System/TraceInterval.h>
#include <cstddef>
#include <cstdint>

namespace CodeGenerator::Core::System
{

    /** Voice samples of a VoiceToCan box. */
    class VoiceToCanInterval : public TraceInterval
    {
    public:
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
        /** Expected size of the file with the longest recording. */
        uint64_t expectedFileSize_byte() const;
        /** Expected size of one second in the file, encoded as in the trace file. */
        uint64_t expectedFileSizePerSecond_byte() const;
        /** Number of samples of the longest recording. */
        uint64_t expectedSampleCount() const;
    };

}
