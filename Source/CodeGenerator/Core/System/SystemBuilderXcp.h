#pragma once

#include <CodeGenerator/Core/Config/ConfigDatabase.h>
#include <CodeGenerator/Core/Database/SelectedSignal.h>
#include <CodeGenerator/Core/Database/XcpDatabase.h>
#include <CodeGenerator/Core/System/GeneratorSystem.h>
#include <CodeGenerator/Core/System/SystemBuilderBase.h>
#include <VmmParser/A2l/Mcd/McdCompuMethod.h>
#include <VmmParser/A2l/Mcd/McdMeasurement.h>
#include <VmmParser/A2l/Mcd/McdModule.h>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace CodeGenerator::Core::System
{

    /** Builds the xcp part of the @ref GeneratorSystem: xcp busses with signals, poll
     *  lists and odts, and the xcp intervals. */
    class SystemBuilderXcp : public SystemBuilderBase
    {
    public:
        SystemBuilderXcp();
        /** Creates a bus for every Xcp and XcpPlus bus in the config that has selected
         *  signals. Bus parameters and measurements are taken from the a2l of the bus.
         *  Every signal gets odts of at most @ref SystemConstants::XcpOdtSizeMax_Byte bytes
         *  in the poll list of its interval time. Frequencies are limited to the xcp
         *  maximum frequency of the config. Busses are sorted by hardware id, poll lists by
         *  interval time, signals and odts by ecu address, interval odts by bus, poll list
         *  and odt.
         *  Requires that every selected signal exists in its a2l.
         *  @throw runtime_error if a bus or signal cannot be built. */
        void build(const Config::ConfigDatabase & configDatabase, const std::vector<Database::XcpDatabase> & xcpDatabases,
            const std::vector<Database::SelectedSignal> & selectedSignals, GeneratorSystem & system);
    private:
        /** Odt that is added to its interval once the busses are sorted. */
        struct IntervalOdt
        {
            std::string _busName;
            double _frequency_Hz = 0.0;
            size_t _odtIndex = 0;
            size_t _pollListIndex = 0;
        };

        size_t _cappedSignalCount;
        std::vector<IntervalOdt> _intervalOdts;

        /** Bus with signals, poll lists and odts of @p selectedSignals.
         *  @throw runtime_error if the bus or a signal cannot be built. */
        XcpBus buildBus(const Config::CanBusObject & busObject, const Database::XcpDatabase & xcpDatabase,
            const std::vector<const Database::SelectedSignal *> & selectedSignals, const std::optional<double> & frequencyMax_Hz);
        /** Adds the odts to the intervals. */
        void buildIntervals(const std::optional<double> & frequencyMax_Hz, GeneratorSystem & system) const;
        /** Creates the poll lists of @p bus and an odt for every part of every signal.
         *  @p frequencies_Hz holds the frequency of each signal of the bus. */
        void buildPollLists(XcpBus & bus, const std::vector<double> & frequencies_Hz);
        /** @throw runtime_error if the compu method is not supported. */
        static XcpConversion createConversion(const VmmParser::A2l::Mcd::McdCompuMethod & compuMethod, const std::string & location);
        /** Signal of @p measurement, for @p arrayIndex the single element.
         *  @throw runtime_error if the measurement is not supported. */
        static XcpSignal createSignal(const VmmParser::A2l::Mcd::McdMeasurement & measurement,
            const VmmParser::A2l::Mcd::McdModule & module, const Database::SelectedSignal & selectedSignal,
            const std::optional<uint32_t> & arrayIndex, const std::string & location);
        /** @throw runtime_error if data type or bit mask are not supported. */
        static XcpDataType dataType(const VmmParser::A2l::Mcd::McdMeasurement & measurement, const std::string & location);
        /** @throw runtime_error if no bus has @p busName. */
        static size_t findBusIndex(const std::vector<XcpBus> & busses, const std::string & busName);
        /** The single IF_DATA of type @p TIfData of @p module.
         *  @throw runtime_error if there is none or more than one. */
        template<typename TIfData>
        static const TIfData & findIfData(const VmmParser::A2l::Mcd::McdModule & module, const std::string & location);
        /** Sets the can ids, timeouts and baud rate of @p bus from config and a2l.
         *  @throw runtime_error if the xcp parameters are missing or not supported. */
        static void initializeBus(XcpBus & bus, const Config::CanBusObject & busObject, const VmmParser::A2l::Mcd::McdModule & module);
        /** Sorts the odts of every xcp interval by bus, poll list and ecu address. */
        static void sortIntervalOdts(GeneratorSystem & system);
        /** Checks address, error mask, resolution and byte order.
         *  @throw runtime_error if one of them is not supported. */
        static void validateMeasurement(const VmmParser::A2l::Mcd::McdMeasurement & measurement,
            const VmmParser::A2l::Mcd::McdModule & module, const std::string & location);
    };

}

#include <CodeGenerator/Core/System/SystemBuilderXcp.inl.h>
