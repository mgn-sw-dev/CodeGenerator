#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace CodeGenerator::Core::System
{

    /** Fixed ids of the generated system. */
    class SystemConstants
    {
    public:
        static constexpr uint32_t BitsPerByte = 8;
        /** Inertial sensor of the edge (BMI323). */
        struct BmiSensor
        {
            /** Each interval holds all samples since the last one. */
            static constexpr double IntervalFrequency_Hz = 1.0;
            /** Frequencies the sensor supports. */
            static inline const std::vector<double> SampleFrequencies_Hz = { 12.5, 25.0, 50.0, 100.0, 200.0, 400.0 };
            /** Time the firmware can buffer the samples. */
            static constexpr uint32_t SharedBufferTime_s = 5;
            static constexpr double TemperatureIntervalFrequency_Hz = 0.1;
        };

        static constexpr double CanBusLoadIntervalFrequency_Hz = 1.0;
        /** Longest can signal the firmware can extract. */
        static constexpr uint32_t CanSignalBitLengthMax = 64;
        /** Sizes of the data types in the trace, named like the types in the specification. */
        struct DataTypeSize
        {
            static constexpr uint32_t Bool8_byte = 1;
            static constexpr uint32_t Float64_byte = 8;
            static constexpr uint32_t Float32_byte = 4;
            static constexpr uint32_t Int64_byte = 8;
            static constexpr uint32_t Int32_byte = 4;
            static constexpr uint32_t Int16_byte = 2;
            static constexpr uint32_t Int8_byte = 1;
            static constexpr uint32_t UInt64_byte = 8;
            static constexpr uint32_t UInt32_byte = 4;
            static constexpr uint32_t UInt16_byte = 2;
            static constexpr uint32_t UInt8_byte = 1;
        };

        /** Fault codes in the dm1 interval. */
        struct Dm1FaultCode
        {
            static inline const std::vector<std::string> ControlUnitNames = { "ACM", "CPC", "MCM" };
            static constexpr uint32_t CountPerControlUnit = 16;
        };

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
            // PressureSensor 102
            static constexpr uint8_t PressureSensor = 0x66;
            // BmiSensor 103
            static constexpr uint8_t BmiSensor = 0x67;
            // BmiTemperature 104
            static constexpr uint8_t BmiTemperature = 0x68;
        };

        static inline const std::string GpsSourceNameEstinoEdge = "EstinoEdge";
        /** Size of the status in front of every message, frame or odt in the raw data of an
         *  interval. */
        static constexpr uint32_t IntervalStatusSize_byte = 1;
        /** Pressure sensor of the edge (LPS27HHTW). */
        struct PressureSensor
        {
            /** Limit of the one-shot mode with low noise. */
            static constexpr double SampleFrequencyMax_Hz = 50.0;
            /** Measured faster than written, so every interval has a new value. */
            static constexpr double SamplesPerInterval = 2.0;
        };

        static constexpr double StandardTraceIntervalFrequency = 10.0;
        /** Message in the standard trace (interval 98), see TraceIntervalWriter of the firmware.
         *  The data of the message follows with its real length. */
        struct StandardTraceMessage
        {
            static constexpr uint32_t ChannelIdSize_byte = DataTypeSize::UInt8_byte;
            static constexpr uint32_t DataLengthSize_byte = DataTypeSize::UInt8_byte;
            static constexpr uint32_t FlagsSize_byte = DataTypeSize::UInt8_byte;
            static constexpr uint32_t MessageIdSize_byte = DataTypeSize::UInt32_byte;
            /** Time since the timestamp of the interval. */
            static constexpr uint32_t TimeOffsetSize_byte = DataTypeSize::Int32_byte;
            /** Everything in front of the data. */
            static constexpr uint32_t DataInformationSize_byte = TimeOffsetSize_byte + ChannelIdSize_byte + MessageIdSize_byte
                + FlagsSize_byte + DataLengthSize_byte;
        };

        /** Memory of the standard trace in the firmware. */
        struct StandardTraceMemory
        {
            /** Size of CanSampleRaw, also for messages with less than 64 bytes. */
            static constexpr uint32_t CanSampleSize_byte = 76;
            /** The 24 MiB ram of Gen2 with some headroom for other data. */
            // static constexpr uint32_t Core0BufferSizeMax_byte = 20 * 1024 * 1024;
            /** The direct writer creates a file per second and keeps the names of all files in
             *  its buffer, with room for some more files than the time window needs. */
            static constexpr uint32_t DirectFileCountReserve = 3;
            /** Size of a file name of the direct writer, a timestamp of type int64_t. */
            static constexpr uint32_t DirectFileNameSize_byte = 8;
            /** Size of SharedStandardTraceEntry: kind and CanSampleRaw. */
            static constexpr uint32_t SharedEntrySize_byte = 80;
            /** Time the shared buffer between can core and core 0 has to cover. */
            static constexpr uint32_t SharedInterval_ms = 200;
            /** The 256 KiB lmu ram of the aurix with some headroom for other data. */
            static constexpr uint32_t SharedRamSizeMax_byte = 200 * 1024;
        };

        /** Further triggers during the record time extend it. */
        struct StandardTraceTimeWindow
        {
            static constexpr uint8_t ExtensionCountMax = 3;
            static constexpr uint32_t ExtensionTime_s = 10;
        };

        /** Format of an interval in the trace file, see Base64CrcWriter and TraceIntervalWriter
         *  of the firmware. */
        struct TraceFile
        {
            /** Base64 encodes blocks of 3 bytes as 4 characters. */
            static constexpr uint32_t Base64DecodedBlockSize_byte = 3;
            static constexpr uint32_t Base64EncodedBlockSize_byte = 4;
            /** Crc32 over header and payload. */
            static constexpr uint32_t ChecksumSize_byte = 4;
            /** System version, interval id and timestamp. */
            static constexpr uint32_t HeaderSize_byte = 11;
            /** Characters around the encoded interval: line feed and $ before, carriage return after it. */
            static constexpr uint32_t MarkerSize_byte = 3;
        };

        /** Json the firmware writes for every trigger, see TraceIntervalWriter::writeTriggerInterval.
         *  The texts are the longest ones the firmware can write for the values. */
        struct TriggerJson
        {
            /** Latitude, longitude and altitude, added by the firmware to the signals of the config. */
            static constexpr uint32_t GpsSignalCount = 3;
            /** A double with 17 significant digits (format %.17g). */
            static constexpr const char * PhysicalValueMax = "-1.2345678901234567e-100";
            /** Iso 8601 with centiseconds. */
            static constexpr const char * Timestamp = "2026-01-01T00:00:00.00Z";
            static constexpr const char * UInt32Max = "4294967295";
        };

        /** Number of characters of a vin (ISO 3779). */
        static constexpr uint32_t VinLength = 17;
        /** Recording of the VoiceToCan box, see TraceIntervalWriter of the firmware. */
        struct VoiceToCanRecording
        {
            /** Assumed for the expected size: an interval every 200 ms like in the standard trace. */
            static constexpr uint32_t IntervalsPerSecond = 5;
            /** Index of the first sample, once per interval. */
            static constexpr uint32_t SampleIndexSize_byte = DataTypeSize::UInt32_byte;
            /** 16 bit pcm, the samples have no own timestamp. */
            static constexpr uint32_t SampleSize_byte = DataTypeSize::Int16_byte;
            /** Longest recording of the box. */
            static constexpr uint32_t Time_s = 30;
        };

        /** Voice samples written by the firmware. */
        struct VoiceToCanSample
        {
            static constexpr double RateV1_Hz = 22'050.0;
            static constexpr double RateV2_Hz = 24'000.0;
        };

        /** Maximum size of an xcp odt: a short upload answer in a can message of 8 bytes
         *  carries 7 data bytes. Larger signals are split into several odts. */
        static constexpr uint8_t XcpOdtSizeMax_Byte = 7;
    };

}
