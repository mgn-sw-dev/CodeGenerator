#pragma once

#include <CodeGenerator/Core/Common/Version.h>
#include <CodeGenerator/Core/Config/ConfigDatabaseTrigger.h>
#include <CodeGenerator/Core/System/SystemConstants.h>
#include <CodeGenerator/Core/System/TraceInterval.h>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace CodeGenerator::Core::System
{

    /** Can bus recorded by the standard trace. */
    struct StandardTraceBus
    {
        /** Index in @ref GeneratorSystem::_canBusses. */
        size_t _busIndex = 0;
        /** Data bytes of the messages in @ref _expectedMessagesPerSecond, without message id and
         *  other overhead. */
        uint32_t _expectedDataPerSecond_byte = 0;
        /** Sum over all cyclic messages of the bus, event messages are not included. */
        uint32_t _expectedMessagesPerSecond = 0;
    };

    /** Standard trace: all messages of some can busses, saved around a trigger. */
    class StandardTraceSetup
    {
    public:
        std::vector<StandardTraceBus> _busses;
        TimedTraceInterval _interval;
        /** Time recorded before the trigger. */
        uint8_t _prefetchTime_s;
        /** Time recorded after the trigger, called fetch time in the firmware. */
        uint8_t _recordTime_s;
        std::vector<Config::Trigger> _triggers;
        Common::Version _version;

        StandardTraceSetup();
        /** Size of the core 0 buffer that holds prefetch and record time of all busses. */
        uint64_t core0BufferSize_byte() const;
        /** Size of the buffer with the file names of the direct writer, for prefetch time, record
         *  time and all extensions. */
        uint64_t directBufferSize_byte() const;
        /** Sum over all busses. */
        uint64_t expectedDataPerSecond_byte() const;
        /** Expected size of the messages added if further triggers extend the record time as often
         *  as possible. */
        uint64_t expectedExtensionSize_byte() const;
        /** Expected size of the files with the messages of one second: intervals of
         *  @ref SystemConstants::StandardTraceMemory::SharedInterval_ms with all messages of the
         *  busses, encoded as in the trace file. */
        uint64_t expectedFileSizePerSecond_byte() const;
        /** Sum over all busses. */
        uint64_t expectedMessagesPerSecond() const;
        /** Expected size of the messages kept for the time before the trigger. */
        uint64_t expectedPrefetchSize_byte() const;
        /** Expected size of the messages recorded after the trigger, without extensions. */
        uint64_t expectedRecordSize_byte() const;
        /** Maximum size of the json written for the trigger at @p triggerIndex, encoded as in the
         *  trace file. The size is reached if all signals are valid. */
        uint32_t maxTriggerSize_byte(size_t triggerIndex) const;
        /** Number of entries (not bytes) of the shared buffer between can core and core 0. */
        uint64_t sharedCapacity() const;
        /** Size of the shared buffer. */
        uint64_t sharedSize_byte() const;
    private:
        static constexpr uint32_t IntervalsPerSecond = 1000 / SystemConstants::StandardTraceMemory::SharedInterval_ms;

        /** Json of the trigger at @p triggerIndex with the longest possible values. Must match
         *  TraceIntervalWriter::writeTriggerInterval of the firmware. */
        std::string longestTriggerJson(size_t triggerIndex) const;
    };

}
