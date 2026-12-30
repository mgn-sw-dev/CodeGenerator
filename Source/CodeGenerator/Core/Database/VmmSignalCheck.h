#pragma once

#include <CodeGenerator/Core/Config/ConfigDatabase.h>
#include <CodeGenerator/Core/Database/CanDatabase.h>
#include <CodeGenerator/Core/Database/LinDatabase.h>
#include <CodeGenerator/Core/Database/SelectedSignal.h>
#include <CodeGenerator/Core/Database/XcpDatabase.h>
#include <VmmParser/A2l/Mcd/McdMeasurement.h>
#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace CodeGenerator::Core::Database
{

    /** Differences of one other dbc of the bus against the used dbc. */
    struct DbcDifference
    {
        /** One entry per difference, e.g. "length [byte]: <used value> / <other value>". */
        std::vector<std::string> _differences;
        /** Name of the other dbc. */
        std::string _vmmName;
    };

    /** A message of selected can signals that another dbc of the bus defines differently
     *  without affecting the decoding of the selected signals: other name or length,
     *  other ranges, other unselected signals, or the same name with another id.
     *  Logged as warning. */
    struct MessageDeviation
    {
        std::string _busName;
        std::vector<DbcDifference> _dbcDifferences;
        std::string _messageName;
        /** Dbc the message and its signals are taken from, as given by the signal list. */
        std::string _vmmName;
    };

    struct MissingSignal
    {
        std::string _reason;
        SelectedSignal _signal;
    };

    /** A vmm of a bus in the config from which no found signal is taken. */
    struct UnusedVmm
    {
        std::string _busName;
        /** Can for a dbc, Lin for a ldf, Xcp for an a2l. */
        SelectedSignalType _signalType = SelectedSignalType::Unknown;
        std::string _vmmName;
    };

    /** Checks that every selected signal exists in the vmm it references.
     *  Names are compared case sensitive. */
    class VmmSignalCheck
    {
    public:
        std::vector<SelectedSignal> _foundSignals;
        std::vector<MessageDeviation> _messageDeviations;
        std::vector<MissingSignal> _missingSignals;
        std::vector<UnusedVmm> _unusedVmms;

        VmmSignalCheck();
        /** For every message of the found can signals: compares it with the messages of
         *  the same id in every other dbc of the bus, because on the bus only the id
         *  identifies a message.
         *  A selected signal that is missing in such a message or defined differently
         *  (position, coding, scaling, unit) is moved from @ref _foundSignals to
         *  @ref _missingSignals, with @p acceptDbcDeviations it is kept as defined in its
         *  dbc and the difference is a warning. All other differences, also a message of
         *  the same name with another id, are kept in @ref _messageDeviations.
         *  Requires @ref checkCanSignals. */
        void checkCanMessageDeviations(const std::vector<Config::CanBusObject> & canBusses,
            const std::vector<CanDatabase> & canDatabases, bool acceptDbcDeviations);
        /** Moves selected can signals of the same bus and message id whose bits overlap,
         *  as defined in their own dbc, from @ref _foundSignals to @ref _missingSignals.
         *  Multiplexed signals with different switch values may overlap.
         *  Requires @ref checkCanSignals. */
        void checkCanSignalOverlaps(const std::vector<CanDatabase> & canDatabases);
        /** Looks up message and signal in the dbc. */
        void checkCanSignals(const std::vector<SelectedSignal> & selectedSignals, const std::vector<CanDatabase> & canDatabases);
        /** Looks up frame and signal in the ldf. */
        void checkLinSignals(const std::vector<SelectedSignal> & selectedSignals, const std::vector<LinDatabase> & linDatabases);
        /** Collects every dbc, ldf and a2l of the config busses from which no found
         *  signal is taken, in config order. Requires the check of the signals. */
        void checkUnusedVmms(const Config::ConfigDatabase & configDatabase);
        /** Looks up the measurement in the a2l. An array access like "name[3]" is
         *  found if measurement "name" is an array with more than 3 elements. */
        void checkXcpSignals(const std::vector<SelectedSignal> & selectedSignals, const std::vector<XcpDatabase> & xcpDatabases);
        /** */
        void clear();
        /** Number of elements of a one dimensional array measurement, 0 if it is no such array. */
        static uint32_t arraySize(const VmmParser::A2l::Mcd::McdMeasurement & measurement);
        /** @return the database named @p vmmName or nullptr. */
        template<typename TDatabase>
        static const TDatabase * findDatabase(const std::vector<TDatabase> & databases, const std::string & vmmName);
        /** @return the message named @p messageName or nullptr. */
        static const VmmParser::Dbc::DbcMessage * findMessage(const CanDatabase & canDatabase, const std::string & messageName);
        /** @return the signal named @p signalName or nullptr. */
        static const VmmParser::Dbc::DbcSignal * findSignal(const VmmParser::Dbc::DbcMessage & message, const std::string & signalName);
        /** */
        bool hasMissingSignals() const;
        /** Splits "name[3]" into "name" and 3.
         *  @return false if @p signalName is no array access. */
        static bool toArrayAccess(const std::string & signalName, std::string & arrayName, uint32_t & index);

    private:
        /** Adds @p signal to the found signals if @p reason is empty, otherwise to the missing ones. */
        void addResult(const SelectedSignal & signal, const std::string & reason);
        /** Adds "<property>: <used value> / <other value>" to @p differences if the values differ. */
        template<typename TValue>
        static void addDifference(std::vector<std::string> & differences, const std::string & property,
            const TValue & usedValue, const TValue & otherValue);
        /** Compares name, length, the ranges of the signals in @p selectedSignalNames and
         *  all other signals completely.
         *  The ids are equal. */
        static std::vector<std::string> compareMessages(const VmmParser::Dbc::DbcMessage & usedMessage,
            const VmmParser::Dbc::DbcMessage & otherMessage, const std::set<std::string> & selectedSignalNames);
        /** Compares position and the meta data needed to decode the signal, without the range. */
        static std::vector<std::string> compareSignalCodings(const VmmParser::Dbc::DbcSignal & usedSignal,
            const VmmParser::Dbc::DbcSignal & otherSignal);
        /** Compares minimum and maximum. They do not affect the decoding, a range of [0|0]
         *  usually means that no range is given. */
        static std::vector<std::string> compareSignalRanges(const VmmParser::Dbc::DbcSignal & usedSignal,
            const VmmParser::Dbc::DbcSignal & otherSignal);
        /** Hex id, extended ids marked with "x", e.g. "0x18FEF100x". */
        static std::string idToString(const VmmParser::Dbc::DbcMessage & message);
        /** Moves the signals of @ref _foundSignals with an index in @p signalErrors to
         *  @ref _missingSignals, the reason is @p reasonPrefix and the errors. */
        void moveToMissingSignals(const std::map<size_t, std::vector<std::string>> & signalErrors,
            const std::string & reasonPrefix);
        /** Multiplexor role and switch value, e.g. "multiplexed 3". */
        static std::string multiplexingToString(const VmmParser::Dbc::DbcSignal & signal);
        /** Bit positions of @p signal in the message, in dbc numbering. */
        static std::set<uint32_t> occupiedBits(const VmmParser::Dbc::DbcSignal & signal);
    };

}
#include <CodeGenerator/Core/Database/VmmSignalCheck.inl.h>
