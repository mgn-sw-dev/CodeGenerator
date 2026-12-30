#pragma once

#include <CodeGenerator/Core/System/SystemConstants.h>
#include <CodeGenerator/Core/System/TraceInterval.h>

namespace CodeGenerator::Core::System
{

    /** Active fault codes (J1939 DM1) of the control units in @ref SystemConstants::Dm1FaultCode. */
    class Dm1Interval : public TraceFileInterval
    {
    public:
        Dm1Interval();
    protected:
        /** Minimum if no control unit sent fault codes since the last interval, maximum if all
         *  did. The size does not depend on @p system. */
        TraceIntervalSize calculatePayloadSize(const GeneratorSystem & system) const override;
    private:
        using DataTypeSize = SystemConstants::DataTypeSize;

        /** Failure mode identifier. */
        static constexpr uint32_t FmiSize_byte = DataTypeSize::UInt8_byte;
        /** Occurrence count. */
        static constexpr uint32_t OcSize_byte = DataTypeSize::UInt8_byte;
        /** Suspect parameter number. */
        static constexpr uint32_t SpnSize_byte = DataTypeSize::UInt32_byte;
        /** Values of a fault code, only written if they are valid. */
        static constexpr uint32_t ValuesSize_byte = SpnSize_byte + FmiSize_byte + OcSize_byte;
        /** Spn, fmi and oc. */
        static constexpr uint32_t ValueCount = 3;
        /** Each value has its own information if it is valid. */
        static constexpr uint32_t ValidSize_byte = ValueCount * DataTypeSize::Bool8_byte;
    };

}
