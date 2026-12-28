#pragma once

#include <cstdint>
#include <string>

namespace OptiScan::Core::System
{

    /** Fixed ids of the generated system. */
    class SystemConstants
    {
    public:
        static constexpr double CanBusLoadIntervalFrequency_Hz = 1.0;
        /** Longest can signal the firmware can extract. */
        static constexpr uint32_t CanSignalBitLengthMax = 64;
        static constexpr double Dm1IntervalFrequency_Hz = 1.0;
        /** Ids of the gps sources, see @ref GeneratorSystem::_gpsSources. */
        struct GpsSourceId
        {
            static constexpr uint8_t EstinoEdge = 0x01;
            /** Id of the first gps source from the config, the following ones count up. */
            static constexpr uint8_t ExternalFirst = 0x02;
        };

        /** Interval ids, unique over all interval types.
         *  Sorted by value (not alphabetically) to show the free ranges. */
        struct IntervalId
        {
            // Can 0 - 15
            static constexpr uint8_t CanMin = 0x00;
            static constexpr uint8_t CanMax = 0x0F;
            // Lin 16 - 31
            static constexpr uint8_t LinMin = 0x10;
            static constexpr uint8_t LinMax = 0x1F;
            // Gps 32
            static constexpr uint8_t Gps = 0x20;
            // Debug 48
            static constexpr uint8_t Debug = 0x30;
            // Xcp 64 - 79
            static constexpr uint8_t XcpCanMin = 0x40;
            static constexpr uint8_t XcpCanMax = 0x4F;
            // VoiceToCan V1 80, V2 81
            static constexpr uint8_t VoiceToCanV1 = 0x50;
            static constexpr uint8_t VoiceToCanV2 = 0x51;
            // StandardTrace 96, 97, 98
            // static constexpr uint8_t StandardTrace = 0x60;
            // static constexpr uint8_t StandardTrace = 0x61;
            static constexpr uint8_t StandardTrace = 0x62;
            // Dm1 100
            static constexpr uint8_t Dm1 = 0x64;
            // CanBusLoad 101
            static constexpr uint8_t CanBusLoad = 0x65;
        };

        static inline const std::string GpsSourceNameEstinoEdge = "EstinoEdge";
        /** Size of the status in front of every message, frame or odt in the raw data of an
         *  interval. */
        static constexpr uint32_t IntervalStatusSize_byte = 1;
        static constexpr double StandardTraceIntervalFrequency = 10.0;
        /** Memory of the standard trace in the firmware. */
        struct StandardTraceMemory
        {
            /** Size of CanSampleRaw, also for messages with less than 64 bytes. */
            static constexpr uint32_t CanSampleSize_byte = 76;
            /** The 24 MiB ram of Gen2 with some headroom for other data. */
            // static constexpr uint32_t Core0BufferSizeMax_byte = 20 * 1024 * 1024;
            /** Size of SharedStandardTraceEntry: kind and CanSampleRaw. */
            static constexpr uint32_t SharedEntrySize_byte = 80;
            /** Time the shared buffer between can core and core 0 has to cover. */
            static constexpr uint32_t SharedInterval_ms = 200;
            /** The 256 KiB lmu ram of the aurix with some headroom for other data. */
            static constexpr uint32_t SharedRamSizeMax_byte = 200 * 1024;
        };

        /** Voice samples written by the firmware. */
        struct VoiceToCanSample
        {
            static constexpr uint8_t BitLength = 16;
            static constexpr uint8_t ChannelCount = 1;
            static constexpr bool IsSigned = true;
            static constexpr double RateV1_Hz = 22'050.0;
            static constexpr double RateV2_Hz = 24'000.0;
            static constexpr uint32_t RecordingTime_s = 30;
        };

        /** Maximum size of an xcp odt: a short upload answer in a can message of 8 bytes
         *  carries 7 data bytes. Larger signals are split into several odts. */
        static constexpr uint8_t XcpOdtSizeMax_Byte = 7;
    };

}
