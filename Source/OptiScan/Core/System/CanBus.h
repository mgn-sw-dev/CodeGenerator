#pragma once

#include <OptiScan/Core/System/TraceInterval.h>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace OptiScan::Core::System
{

    /** Position of a can signal in @ref GeneratorSystem::_canBusses. */
    struct CanSignalRef
    {
        size_t _busIndex = 0;
        size_t _messageIndex = 0;
        size_t _signalIndex = 0;

        /** */
        bool operator==(const CanSignalRef & other) const;
    };

    /** Lookup value of a can signal (VAL_ in the dbc), e.g. SNA. */
    struct CanValueDescription
    {
        std::string _description;
        double _value = 0.0;
    };

    /** Selected signal with its definition from the dbc. */
    class CanSignal
    {
    public:
        uint32_t _bitLength;
        std::string _comment;
        /** Name of the signal in the generated code, from the selection table. */
        std::string _displayName;
        double _factor;
        bool _isBigEndian;
        bool _isSigned;
        double _maximum;
        double _minimum;
        /** Set if the signal is multiplexed: the value of the multiplexor that selects it. */
        std::optional<uint32_t> _multiplexorSwitchValue;
        std::string _name;
        double _offset;
        uint32_t _startBit;
        std::string _unit;
        std::vector<CanValueDescription> _valueDescriptions;

        CanSignal();
    };

    /** Can message with the selected signals and, if needed, its multiplexor. */
    class CanMessage
    {
    public:
        uint32_t _byteLength;
        std::string _comment;
        /** Without the extended flag (bit 31 in the dbc). */
        uint32_t _id;
        bool _idIsExtended;
        /** Index of the multiplexor in @ref _signals, set if a selected signal is multiplexed. */
        std::optional<size_t> _multiplexorIndex;
        std::string _name;
        std::vector<CanSignal> _signals;

        CanMessage();
    };

    /** Can bus of the config with the messages of the selected signals. */
    class CanBus
    {
    public:
        uint32_t _baudRate;
        std::string _comment;
        /** Set for can fd busses only. */
        std::optional<uint32_t> _dataBaudRate;
        uint8_t _hardwareId;
        std::vector<CanMessage> _messages;
        /** Name of the bus in the config. */
        std::string _name;

        CanBus();
        /** Name of the hardware channel, e.g. Can1. */
        std::string hardwareName() const;
    };

    /** Signals traced with the same frequency. */
    class CanTraceInterval : public TraceFileInterval
    {
    public:
        bool _includeOnlyValidData;
        std::vector<CanSignalRef> _signals;

        CanTraceInterval();
    protected:
        /** A valid bit for every signal, followed by the bits of the signal if it is valid, filled
         *  up to whole bytes. Minimum without and maximum with all signals valid. The firmware
         *  also writes the interval if no signal is valid. */
        TraceIntervalSize calculatePayloadSize(const GeneratorSystem & system) const override;
        /** Number of signals. */
        std::string detailStringForLog(const GeneratorSystem & system) const override;
    private:
        static constexpr uint32_t BitsPerByte = 8;
        static constexpr uint32_t ValidSize_bit = 1;

        /** Number of bytes needed for @p size_bit bits. */
        static uint32_t toByteSize(uint32_t size_bit);
    };

}
