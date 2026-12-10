#pragma once

#include <OptiScan/Core/Config/SystemConfig.h>
#include <OptiScan/Core/Database/CanDatabase.h>
#include <OptiScan/Core/Database/LinDatabase.h>
#include <OptiScan/Core/Database/SelectionTable.h>
#include <OptiScan/Core/Database/SignalMetaCheck.h>
#include <OptiScan/Core/Database/SystemMapping.h>
#include <OptiScan/Core/Database/VmmSignalCheck.h>
#include <OptiScan/Core/Database/XcpDatabase.h>
#include <filesystem>

namespace OptiScan::Core::Database
{

    class SystemDatabase
    {
    public:
        std::vector<CanDatabase> _canDatabases;
        CanSelectionTable _canSelectionTable;
        std::vector<LinDatabase> _linDatabases;
        LinSelectionTable _linSelectionTable;
        SystemMapping _mapping;
        SignalMetaCheck _signalMetaCheck;
        VmmSignalCheck _vmmSignalCheck;
        std::vector<XcpDatabase> _xcpDatabases;
        XcpSelectionTable _xcpSelectionTable;

        SystemDatabase();
        /** Checks the meta data of the can and lin signals found in their vmm and logs
         *  ranges and lookup values (SNA, ERR, ...) that the signal cannot represent as
         *  warning. Skipped if disabled by @ref setCheckSignalMetaData.
         *  Requires @ref checkSignalsInVmms. */
        void checkSignalMetaData();
        /** Checks that every selected signal exists in its vmm and compares the can
         *  messages of the selected signals with the messages of the same id in the other
         *  dbcs of the bus. Requires @ref loadSelectionTables and @ref loadVmms.
         *  Signal errors: signals missing in their vmm, selected can signals whose bits
         *  overlap in the same message id, and selected can signals that another dbc of the
         *  bus defines differently, unless @ref setAcceptDbcDeviations is set.
         *  They are logged per bus and vmm. With @ref setIgnoreSignalErrors they are
         *  removed from the selection tables, otherwise an error is thrown.
         *  @throw runtime_error if there are signal errors and they are not ignored. */
        void checkSignalsInVmms();
        /** Resets everything that was loaded. The log handler is kept. */
        void clear();
        /** The config loaded by @ref loadFromConfigFile. */
        const Config::ConfigDatabase & configDatabase() const;
        /** */
        void loadFromConfigFile(const std::string & configPath);
        /** */
        void loadMapping();
        /** Load Json selection tables for can, lin and xcp if
         *  signallist is set in config.
         *  Signals referencing a file that no bus in the config uses are not
         *  sampled: they are removed and logged as warning.
         *  A signal may be selected only once per bus, a signal selected more often
         *  (with the same or different frequencies) is an error.
         *  Catch errors from SelectionTable. */
        void loadSelectionTables();
        /** Load Vmms for can, lin and xcp.
          * Supported file types: dbc, a2l, ldf. */
        void loadVmms();
        /** If set, selected can signals that another dbc of the bus defines differently or
         *  not at all are taken as defined in the dbc of the signal list and logged as
         *  warning. Overlapping selected signals stay errors. Kept by @ref clear.
         *  Default: false. */
        void setAcceptDbcDeviations(bool acceptDbcDeviations);
        /** If not set, @ref checkSignalMetaData is skipped. Kept by @ref clear. Default: true. */
        void setCheckSignalMetaData(bool checkSignalMetaData);
        /** If set, signals with signal errors (see @ref checkSignalsInVmms) are logged and
         *  dropped instead of stopping the generator. Kept by @ref clear. Default: false. */
        void setIgnoreSignalErrors(bool ignoreSignalErrors);
        /** */
        void setLogHandler(LogHandler * logHandler);
    private:
        bool _acceptDbcDeviations;
        bool _checkSignalMetaData;
        Config::ConfigDatabase _configDatabase;
        bool _ignoreSignalErrors;
        LogHandler * _logHandler;
        Config::SystemConfig _systemConfig;
        std::filesystem::path _systemPath;

        /** Assign each can signal to the bus whose DbcNames contain the dbc of the
         *  signal. Signals without such a bus are removed and logged as warning. */
        void assignCanSignals();
        /** Same as @ref assignCanSignals for lin signals, matched by LdfName. */
        void assignLinSignals();
        /** Removes every signal of @p selectionTable that @p assign could not assign to
         *  a bus and logs them as warning, grouped by the referenced file.
         *  @param assign returns false if no bus in the config references the vmm of the signal. */
        template<typename TAssign>
        void assignSignals(SelectionTable & selectionTable, const std::string & tableName, TAssign assign);
        /** Same as @ref assignCanSignals for xcp signals, matched by A2lName.
         *  XcpPlus is taken from the bus type, the signal list does not carry it. */
        void assignXcpSignals();
        /** @throw runtime_error listing every signal of @p selectionTable that is selected
         *  more than once on its bus, identified by bus, frame and signal name. */
        void checkDuplicateSignals(const SelectionTable & selectionTable, const std::string & tableName) const;
        /** */
        void loadA2lDatabase(const Config::CanBusObject & canBus);
        /** */
        void loadDbcDatabase(const Config::CanBusObject & canBus);
        /** */
        void loadLdfDatabase(const Config::LinBusObject & linBus, const Parser::Ldf::LdfModes & ldfModes);
        /** */
        void log(const std::string & message) const;
        /** */
        void logError(const std::string & message) const;
        /** */
        void logInfo(const std::string & message) const;
        /** Logs the signals with implausible meta data, grouped by bus and vmm, as warning. */
        void logSignalMetaCheck() const;
        /** Logs the number of found signals per bus and the vmms without selected
         *  signals as info, can messages defined
         *  differently in other dbcs of a bus as warning and the missing signals, grouped by
         *  bus and vmm, as error or, if signal errors are ignored, as warning. */
        void logVmmSignalCheck() const;
        /** */
        void logWarning(const std::string & message) const;
        /** Keeps only the signals of @p selectionTable that were found in their vmm. */
        void removeMissingSignals(SelectionTable & selectionTable, SelectedSignalType signalType);
    };

}
#include <OptiScan/Core/Database/SystemDatabase.inl.h>
