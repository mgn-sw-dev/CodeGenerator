#pragma once

#include <CodeGenerator/Core/System/SystemConstants.h>
#include <CodeGenerator/Core/System/TraceInterval.h>

namespace CodeGenerator::Core::System
{

    /** Bus load of all can busses in percent. The firmware only writes the interval if at least
     *  one bus load is valid. */
    class CanBusLoadInterval : public TraceFileInterval
    {
    public:
        CanBusLoadInterval();
    protected:
        /** Minimum with one and maximum with all bus loads valid. */
        TraceIntervalSize calculatePayloadSize(const GeneratorSystem & system) const override;
    private:
        using DataTypeSize = SystemConstants::DataTypeSize;

        /** Only written if it is valid. */
        static constexpr uint32_t BusLoadSize_byte = DataTypeSize::UInt8_byte;
        /** Also written for hardware ids without bus. */
        static constexpr uint32_t ValidSize_byte = DataTypeSize::Bool8_byte;
    };

}
