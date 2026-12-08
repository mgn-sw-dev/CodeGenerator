#pragma once

#include <cstdint>
#include <string>

namespace OptiScan::Core::System
{

    /** Fixed ids of the generated system. Interval ids are unique over all interval types. */
    class SystemConstants
    {
    public:
        // Can 0 - 15
        static constexpr uint8_t CanIntervalIdMinValue = 0x00;
        static constexpr uint8_t CanIntervalIdMaxValue = 0x0F
        // Lin 16 - 31
        static constexpr uint8_t LinIntervalIdMaxValue = 0x1F;
        static constexpr uint8_t LinIntervalIdMinValue = 0x10;
        // Gps 32
        static constexpr uint8_t GpsIntervalId = 0x20;
        static constexpr uint8_t GpsSourceIdEstinoEdge = 0x01;
        // Debug 48
        static constexpr uint8_t DebugIntervalId = 0x30;
        // Xcp 64 - 79
        static constexpr uint8_t XcpCanIntervalIdMaxValue = 0x4F;
        static constexpr uint8_t XcpCanIntervalIdMinValue = 0x40;
        // VoiceToCan V1 80, V2 81
        static constexpr uint8_t VoiceToCanV1IntervalId = 0x50;
        static constexpr uint8_t VoiceToCanV2IntervalId = 0x51;
        // StandardTrace 96
        static constexpr uint8_t StandardTraceIntervalId = 0x60;
        // Dm1 100
        static constexpr uint8_t Dm1IntervalId = 0x64;
        // CanBusLoad 101
        static constexpr uint8_t CanBusLoadIntervalId = 0x65;
        /** Id of the first gps source from the config, the following ones count up. */
        static constexpr uint8_t GpsSourceIdExternalFirst = 0x02;
        static inline const std::string GpsSourceNameEstinoEdge = "EstinoEdge";
    };

}
