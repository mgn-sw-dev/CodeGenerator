#pragma once

#include <CodeGenerator/Core/System/TraceInterval.h>
#include <cstddef>
#include <cstdint>
#include <string>
#include <variant>
#include <vector>

namespace CodeGenerator::Core::System
{

    /** Position of a lin signal in @ref GeneratorSystem::_linBusses. */
    struct LinSignalRef
    {
        size_t _busIndex = 0;
        size_t _frameIndex = 0;
        size_t _signalIndex = 0;

        /** */
        bool operator==(const LinSignalRef & other) const;
    };

    /** Lookup value of a lin signal (logical_value in the ldf), e.g. SNA. */
    struct LinLogicalValue
    {
        std::string _text;
        uint32_t _value = 0;
    };

    /** Raw range with its conversion (physical_value in the ldf). */
    struct LinPhysicalValue
    {
        uint32_t _maximum = 0;
        uint32_t _minimum = 0;
        double _offset = 0.0;
        double _scale = 1.0;
        std::string _unit;
    };

    using LinSignalValue = std::variant<LinLogicalValue, LinPhysicalValue>;

    /** Selected signal with its definition from the ldf. */
    class LinSignal
    {
    public:
        uint32_t _bitLength;
        /** Name of the signal in the generated code, from the selection table. */
        std::string _displayName;
        std::string _name;
        uint32_t _startBit;
        /** Values of the encoding type of the signal, in ldf order. */
        std::vector<LinSignalValue> _values;

        LinSignal();
    };

    /** Lin frame with the selected signals. */
    class LinFrame
    {
    public:
        uint32_t _byteLength;
        uint8_t _id;
        std::string _name;
        std::vector<LinSignal> _signals;

        LinFrame();
    };

    /** Lin bus of the config with the frames of the selected signals. */
    class LinBus
    {
    public:
        uint32_t _baudRate;
        std::string _comment;
        std::vector<LinFrame> _frames;
        uint8_t _hardwareId;
        /** Name of the bus in the config. */
        std::string _name;

        LinBus();
        /** Name of the hardware channel, e.g. Lin1. */
        std::string hardwareName() const;
    };

    /** Signals traced with the same frequency. */
    class LinTraceInterval : public TraceFileInterval
    {
    public:
        std::vector<LinSignalRef> _signals;

        LinTraceInterval();
    protected:
        /** Status byte and data of every frame, also the unselected signals. The
         *  firmware always writes all of them, so minimum and maximum are equal. */
        TraceIntervalSize calculatePayloadSize(const GeneratorSystem & system) const override;
        /** Number of signals. */
        std::string detailStringForLog(const GeneratorSystem & system) const override;
    };

}
