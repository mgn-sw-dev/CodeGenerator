#pragma once

#include <CodeGenerator/Core/Config/ConfigDatabase.h>
#include <CodeGenerator/Core/Database/CanDatabase.h>
#include <CodeGenerator/Core/Database/SelectedSignal.h>
#include <CodeGenerator/Core/System/GeneratorSystem.h>
#include <CodeGenerator/Core/System/SystemBuilderBase.h>
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace CodeGenerator::Core::System
{

    /** Builds the can part of the @ref GeneratorSystem: busses, messages, signals,
     *  multiplexors and can intervals. */
    class SystemBuilderCan : public SystemBuilderBase
    {
    public:
        SystemBuilderCan();
        /** Creates a bus for every can bus in the config, also without selected signals
         *  and adds the messages of the selected can signals.
         *  A message is taken from the dbc of its first selected signal, each signal from
         *  its own dbc. Messages with multiplexed signals get their multiplexor, also if
         *  it is not selected. Busses are sorted by hardware id, messages by id, signals
         *  by start bit, interval signals by bus, message and signal.
         *  Requires that every selected signal exists in its dbc.
         *  @throw runtime_error if a signal cannot be built. */
        void build(const Config::ConfigDatabase & configDatabase, const std::vector<Database::CanDatabase> & canDatabases,
            const std::vector<Database::SelectedSignal> & selectedSignals, GeneratorSystem & system);
        /** @throw runtime_error if no bus has @p busName. */
        static size_t findBusIndex(const std::vector<CanBus> & busses, const std::string & busName);
    private:
        /** Selected signal that is added to its interval once the busses are sorted. */
        struct IntervalSignal
        {
            size_t _busIndex = 0;
            double _frequency_Hz = 0.0;
            uint32_t _messageId = 0;
            bool _messageIdIsExtended = false;
            std::string _signalName;
        };
        /** (bus index, message id without extended flag, id is extended) */
        using MessageKey = std::tuple<size_t, uint32_t, bool>;

        std::vector<IntervalSignal> _intervalSignals;
        /** Dbc each message is taken from. */
        std::map<MessageKey, const Database::CanDatabase *> _messageDatabases;
        /** Name of the multiplexor of each message with multiplexed signals. */
        std::map<MessageKey, std::string> _multiplexorNames;

        /** Adds the multiplexor of every message with multiplexed signals.
         *  @throw runtime_error if the dbc has no or an invalid multiplexor for it. */
        void addMultiplexors(GeneratorSystem & system);
        /** Adds @p selectedSignal and, if new, its message to its bus.
         *  @throw runtime_error if bus, dbc, message or signal is not found. */
        void addSelectedSignal(const Database::SelectedSignal & selectedSignal,
            const std::vector<Database::CanDatabase> & canDatabases, GeneratorSystem & system);
        /** Adds the selected signals to the intervals, limited to @p frequencyMax_Hz. */
        void buildIntervals(const std::optional<double> & frequencyMax_Hz, GeneratorSystem & system) const;
        /** Busses of type Standard, Fd and VoiceToCan, sorted by hardware id, without messages. */
        static std::vector<CanBus> createBusses(const Config::ConfigDatabase & configDatabase);
        /** Message without signals. */
        static CanMessage createMessage(const VmmParser::Dbc::DbcMessage & dbcMessage, const VmmParser::Dbc::DbcDatabase & dbcDatabase);
        /** @throw runtime_error if the signal uses extended multiplexing. */
        static CanSignal createSignal(const VmmParser::Dbc::DbcMessage & dbcMessage, const VmmParser::Dbc::DbcSignal & dbcSignal,
            const VmmParser::Dbc::DbcDatabase & dbcDatabase, const std::string & displayName);
        /** Index of the message with @p id in @p bus, size of the messages if not found. On the
         *  bus a message is identified by its id only, the name may differ between dbcs. */
        static size_t findMessageIndex(const CanBus & bus, uint32_t id, bool idIsExtended);
        /** Index of the signal named @p signalName in @p message, size of the signals if not found. */
        static size_t findSignalIndex(const CanMessage & message, const std::string & signalName);
        /** Sorts messages by id and signals by start bit, then sets the multiplexor indexes. */
        void sortMessages(GeneratorSystem & system) const;
        /** By bus, message and signal index. */
        static void sortIntervalSignals(std::vector<CanTraceInterval> & intervals);
    };

}
