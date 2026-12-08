#pragma once

#include <OptiScan/Core/Config/ConfigDatabaseCan.h>
#include <OptiScan/Core/Database/CanDatabase.h>
#include <OptiScan/Core/Database/LinDatabase.h>
#include <OptiScan/Core/Database/SelectedSignal.h>
#include <OptiScan/Core/Database/XcpDatabase.h>
#include <OptiScan/Parser/A2l/Mcd/McdMeasurement.h>
#include <cstdint>
#include <string>
#include <vector>

namespace OptiScan::Core::Database
{

    /** A can message of selected signals that more than one dbc of its bus contains. */
    struct DuplicateMessage
    {
        std::string _busName;
        std::string _messageName;
        /** Selected signals of this message on this bus. */
        std::vector<std::string> _signalNames;
        /** Every dbc of the bus that contains the message, in config order. */
        std::vector<std::string> _vmmNames;
    };

    struct MissingSignal
    {
        std::string _reason;
        SelectedSignal _signal;
    };

    /** Checks that every selected signal exists in the vmm it references.
     *  Names are compared case sensitive. */
    class VmmSignalCheck
    {
    public:
        std::vector<DuplicateMessage> _duplicateMessages;
        std::vector<SelectedSignal> _foundSignals;
        std::vector<MissingSignal> _missingSignals;

        VmmSignalCheck();
        /** For every message of the found can signals: collects the dbcs of the bus
         *  that contain a message with the same name. Requires @ref checkCanSignals. */
        void checkCanMessageDuplicates(const std::vector<Config::CanBusObject> & canBusses,
            const std::vector<CanDatabase> & canDatabases);
        /** Looks up message and signal in the dbc. */
        void checkCanSignals(const std::vector<SelectedSignal> & selectedSignals, const std::vector<CanDatabase> & canDatabases);
        /** Looks up frame and signal in the ldf. */
        void checkLinSignals(const std::vector<SelectedSignal> & selectedSignals, const std::vector<LinDatabase> & linDatabases);
        /** Looks up the measurement in the a2l. An array access like "name[3]" is
         *  found if measurement "name" is an array with more than 3 elements. */
        void checkXcpSignals(const std::vector<SelectedSignal> & selectedSignals, const std::vector<XcpDatabase> & xcpDatabases);
        /** */
        void clear();
        /** */
        bool hasMissingSignals() const;

    private:
        /** Adds @p signal to the found signals if @p reason is empty, otherwise to the missing ones. */
        void addResult(const SelectedSignal & signal, const std::string & reason);
        /** Number of elements of a one dimensional array measurement, 0 if it is no such array. */
        static uint32_t arraySize(const Parser::A2l::Mcd::McdMeasurement & measurement);
        /** @return the database named @p vmmName or nullptr. */
        template<typename TDatabase>
        static const TDatabase * findDatabase(const std::vector<TDatabase> & databases, const std::string & vmmName);
        /** @return the message named @p messageName or nullptr. */
        static const Parser::Dbc::DbcMessage * findMessage(const CanDatabase & canDatabase, const std::string & messageName);
        /** Splits "name[3]" into "name" and 3.
         *  @return false if @p signalName is no array access. */
        static bool toArrayAccess(const std::string & signalName, std::string & arrayName, uint32_t & index);
    };

}
#include <OptiScan/Core/Database/VmmSignalCheck.inl.h>
