#pragma once

#include <OptiScan/Core/System/GeneratorSystem.h>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace OptiScan::Core::Generator
{

    /** Can message in the raw data of an interval. A multiplexed message has an own entry
     *  for every used value of its multiplexor. */
    struct CanIntervalMessage
    {
        size_t _busIndex = 0;
        size_t _messageIndex = 0;
        /** Not set for the signals that are not multiplexed. */
        std::optional<uint32_t> _multiplexorSwitchValue;
        /** Offset in bytes. */
        uint32_t _offset = 0;
    };

    /** Raw data of a can interval: a status byte and the payload of every message that
     *  has a signal in the interval, in the order of the signals. */
    class CanIntervalLayout
    {
    public:
        uint32_t _dataSize_byte;
        std::vector<CanIntervalMessage> _messages;

        /** @throw out_of_range if a signal of @p interval does not exist in @p system. */
        CanIntervalLayout(const System::GeneratorSystem & system, const System::CanTraceInterval & interval);
        /** @return nullptr if the message has no entry for @p multiplexorSwitchValue. */
        const CanIntervalMessage * findMessage(const System::CanSignalRef & signalRef,
            const std::optional<uint32_t> & multiplexorSwitchValue) const;
    };

    /** Lin frame in the raw data of an interval. */
    struct LinIntervalFrame
    {
        size_t _busIndex = 0;
        size_t _frameIndex = 0;
        /** Offset in bytes. */
        uint32_t _offset = 0;
    };

    /** Raw data of a lin interval, same as @ref CanIntervalLayout. */
    class LinIntervalLayout
    {
    public:
        uint32_t _dataSize_byte;
        std::vector<LinIntervalFrame> _frames;

        /** @throw out_of_range if a signal of @p interval does not exist in @p system. */
        LinIntervalLayout(const System::GeneratorSystem & system, const System::LinTraceInterval & interval);
        /** @return nullptr if the frame has no entry. */
        const LinIntervalFrame * findFrame(const System::LinSignalRef & signalRef) const;
    };

    /** Raw data of an xcp interval: a status byte and the data of every odt. */
    class XcpIntervalLayout
    {
    public:
        uint32_t _dataSize_byte;
        /** Offset in bytes of every odt, in the order of @ref System::XcpTraceInterval::_odts. */
        std::vector<uint32_t> _offsets;

        /** @throw out_of_range if an odt of @p interval does not exist in @p system. */
        XcpIntervalLayout(const System::GeneratorSystem & system, const System::XcpTraceInterval & interval);
    };

}
