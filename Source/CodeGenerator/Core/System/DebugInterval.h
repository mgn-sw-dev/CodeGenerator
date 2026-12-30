#pragma once

#include <CodeGenerator/Core/System/SystemConstants.h>
#include <CodeGenerator/Core/System/TraceInterval.h>
#include <string>

namespace CodeGenerator::Core::System
{

    /** Status of all busses and optionally the vin. */
    class DebugInterval : public TraceFileInterval
    {
    public:
        /** The interval has a vin. The firmware only writes it after the start and after the
         *  vin changed, otherwise just the information that it is missing. */
        bool _vinIncluded;

        DebugInterval();
    protected:
        /** Minimum without and maximum with a written vin. */
        TraceIntervalSize calculatePayloadSize(const GeneratorSystem & system) const override;
        /** If the vin is included. */
        std::string detailStringForLog(const GeneratorSystem & system) const override;
    private:
        using DataTypeSize = SystemConstants::DataTypeSize;

        /** Error, lost, match and message count, the lin counters differ in name only. */
        static constexpr uint32_t BusCounterCount = 4;
        static constexpr uint32_t BusCounterSize_byte = DataTypeSize::UInt32_byte;
        static constexpr uint32_t BusHardwareIdSize_byte = DataTypeSize::UInt8_byte;
        static constexpr uint32_t BusLoadSize_byte = DataTypeSize::UInt8_byte;
        /** Status of a lin or xcp bus. */
        static constexpr uint32_t BusStatusSize_byte = BusHardwareIdSize_byte + BusCounterCount * BusCounterSize_byte;
        /** A can bus also has its bus load. */
        static constexpr uint32_t CanBusStatusSize_byte = BusStatusSize_byte + BusLoadSize_byte;
        /** Information if the vin follows. */
        static constexpr uint32_t VinIncludedSize_byte = DataTypeSize::Bool8_byte;
        static constexpr uint32_t VinLengthSize_byte = DataTypeSize::UInt16_byte;
        /** Length and one byte per character. */
        static constexpr uint32_t VinSize_byte = VinLengthSize_byte + SystemConstants::VinLength;
    };

}
