#pragma once

#include <CodeGenerator/Core/System/GeneratorSystem.h>
#include <CodeGenerator/Core/System/IntervalLayout.h>
#include <Extern/Nlohmann/json.hpp>
#include <string>
#include <vector>

namespace CodeGenerator::Core::Generator
{

    /** Collects the values for Templates/SystemDefCan.h.inja. */
    class FirmwareGeneratorCan
    {
    public:
        /** Busses with their messages and the position of the messages in the intervals.
         *  @throw runtime_error if a multiplexor is longer than
         *  @ref System::SystemConstants::CanSignalBitLengthMax. */
        static nlohmann::json createBusData(const System::GeneratorSystem & system);
        /** Intervals with their messages and signals.
         *  @throw runtime_error if a signal is longer than
         *  @ref System::SystemConstants::CanSignalBitLengthMax. */
        static nlohmann::json createIntervalData(const System::GeneratorSystem & system);
    private:
        /** Name of the byte order in the firmware. */
        static std::string byteOrder(const System::CanSignal & signal);
        /** @throw runtime_error if @p signal is longer than
         *  @ref System::SystemConstants::CanSignalBitLengthMax. */
        static void checkBitLength(const System::CanBus & bus, const System::CanMessage & message,
            const System::CanSignal & signal);
        /** Message @p messageIndex of the bus @p busIndex with its entries in @p layouts,
         *  which holds the layout of every interval. */
        static nlohmann::json createMessageData(const System::GeneratorSystem & system, size_t busIndex, size_t messageIndex,
            const std::vector<System::CanIntervalLayout> & layouts);
        /** Sets whether the entry is multiplexed and the value of the multiplexor. */
        static void setMultiplexorSwitchValue(nlohmann::json & data, const std::optional<uint32_t> & multiplexorSwitchValue);
    };

}
