#pragma once

#include <CodeGenerator/Core/System/TraceInterval.h>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace CodeGenerator::Core::System
{

    /** Position of an odt in @ref GeneratorSystem::_xcpBusses. */
    struct XcpOdtRef
    {
        size_t _busIndex = 0;
        size_t _odtIndex = 0;
        size_t _pollListIndex = 0;

        /** */
        bool operator==(const XcpOdtRef & other) const;
    };

    /** Supported data types of an xcp measurement. */
    enum class XcpDataType : uint8_t
    {
        None,
        Float32,
        Int16,
        Int32,
        Int8,
        UInt16,
        UInt32,
        UInt8,
    };

    /** physical = a * raw + b (LINEAR in the a2l). */
    struct XcpLinearConversion
    {
        double _a = 0.0;
        double _b = 0.0;
    };

    /** raw = (a * physical^2 + b * physical + c) / (d * physical^2 + e * physical + f)
     *  (RAT_FUNC in the a2l). */
    struct XcpRationalConversion
    {
        double _a = 0.0;
        double _b = 0.0;
        double _c = 0.0;
        double _d = 0.0;
        double _e = 0.0;
        double _f = 0.0;
    };

    /** Verbal table (TAB_VERB in the a2l). The table itself is not taken over yet,
     *  like in the old generator. */
    struct XcpTableVerbConversion
    {
    };

    using XcpConversionFormula = std::variant<XcpLinearConversion, XcpRationalConversion, XcpTableVerbConversion>;

    /** Compu method of a measurement. */
    struct XcpConversion
    {
        std::string _comment;
        XcpConversionFormula _formula;
    };

    /** Selected measurement with its definition from the a2l. An array access like
     *  "name[3]" is a single element with the address of that element. */
    class XcpSignal
    {
    public:
        std::string _comment;
        /** Not set for measurements without compu method. */
        std::optional<XcpConversion> _conversion;
        XcpDataType _dataType;
        /** Name of the signal in the generated code, from the selection table. */
        std::string _displayName;
        uint32_t _ecuAddress;
        /** Number of array elements, 1 for a single value. */
        uint32_t _elementCount;
        double _lowerLimit;
        /** Name as in the selection table, e.g. "name" or "name[3]". */
        std::string _name;
        std::string _physicalUnit;
        double _upperLimit;

        XcpSignal();
        /** Size of one element in bytes, 0 for @ref XcpDataType::None. */
        uint32_t elementSize() const;
        /** Size of all elements in bytes. */
        uint32_t size() const;
    };

    /** Part of a signal that is uploaded with an odt. */
    class XcpOdtEntry
    {
    public:
        /** Index in @ref XcpBus::_signals. */
        size_t _signalIndex;
        /** Offset of the part in the signal in bytes. */
        uint32_t _signalOffset;
        /** Size of the part in bytes. */
        uint8_t _size;

        XcpOdtEntry();
    };

    /** Object descriptor table: data uploaded with one request. */
    class XcpOdt
    {
    public:
        std::vector<XcpOdtEntry> _entries;

        XcpOdt();
        /** Sum of the entry sizes in bytes. */
        uint32_t size() const;
    };

    /** Odts that are polled with the same interval time. */
    class XcpPollList
    {
    public:
        uint32_t _intervalTime_ms;
        /** Measurements by address, then the array elements in the order of the selection. */
        std::vector<XcpOdt> _odts;

        XcpPollList();
    };

    /** Xcp or XcpPlus can bus of the config with the selected measurements, polled by
     *  the edge. */
    class XcpBus
    {
    public:
        uint32_t _baudRate;
        uint8_t _hardwareId;
        uint32_t _masterCanId;
        bool _masterCanIdIsExtended;
        /** Name of the bus in the config. */
        std::string _name;
        /** Sorted by interval time, fastest first. */
        std::vector<XcpPollList> _pollLists;
        /** Measurements by ecu address, then the array elements in the order of the selection. */
        std::vector<XcpSignal> _signals;
        uint32_t _slaveCanId;
        bool _slaveCanIdIsExtended;
        uint16_t _t1_ms;
        uint16_t _t2_ms;
        uint16_t _t3_ms;
        uint16_t _t4_ms;
        uint16_t _t5_ms;
        uint16_t _t6_ms;
        uint16_t _t7_ms;
        bool _usesSeedAndKey;

        XcpBus();
        /** Name of the hardware channel, e.g. Can6. */
        std::string hardwareName() const;
        /** Ecu address of the first entry, 0 if @p odt has no entries.
         *  @throw out_of_range if the entry does not reference a signal of @ref _signals. */
        uint32_t odtAddress(const XcpOdt & odt) const;
    };

    /** Odts traced with the same frequency. */
    class XcpTraceInterval : public TraceFileInterval
    {
    public:
        /** Sorted by bus, poll list and odt. */
        std::vector<XcpOdtRef> _odts;

        XcpTraceInterval();
        /** Number of signals in the odts. A signal that is split into several odts counts once. */
        size_t signalCount(const GeneratorSystem & system) const;
    protected:
        /** Status byte and data of every odt. The firmware always writes all of them, so minimum
         *  and maximum are equal. */
        TraceIntervalSize calculatePayloadSize(const GeneratorSystem & system) const override;
        /** Number of signals and odts. */
        std::string detailStringForLog(const GeneratorSystem & system) const override;
    };

}
