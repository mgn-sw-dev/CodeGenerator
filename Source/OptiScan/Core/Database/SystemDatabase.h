#pragma once

#include <OptiScan/Core/Config/SystemConfig.h>
#include <OptiScan/Core/Database/CanDatabase.h>
#include <OptiScan/Core/Database/LinDatabase.h>
#include <OptiScan/Core/Database/SelectionTable.h>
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
        VmmSignalCheck _vmmSignalCheck;
        std::vector<XcpDatabase> _xcpDatabases;
        XcpSelectionTable _xcpSelectionTable;

        SystemDatabase();
        /** Checks that every selected signal exists in its vmm. Requires
         *  @ref loadSelectionTables and @ref loadVmms.
         *  @throw runtime_error if signals are missing; they are logged per bus and vmm. */
        void checkSignalsInVmms();
        /** Resets everything that was loaded. The log handler is kept. */
        void clear();
        /** */
        void loadFromConfigFile(const std::string & configPath);
        /** */
        void loadMapping();
        /** Load Json selection tables for can, lin and xcp if
         *  signallist is set in config.
         *  Signals referencing a file that no bus in the config uses are not
         *  sampled: they are removed and logged as warning.
         *  Catch errors from SelectionTable. */
        void loadSelectionTables();
        /** Load Vmms for can, lin and xcp.
          * Supported file types: dbc, a2l, ldf. */
        void loadVmms();
        /** */
        void setLogHandler(LogHandler * logHandler);
    private:
        Config::ConfigDatabase _configDatabase;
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
        /** Logs the number of found signals per bus as info and the missing signals,
         *  grouped by bus and vmm, as error. */
        void logVmmSignalCheck() const;
        /** */
        void logWarning(const std::string & message) const;
    };

}
#include <OptiScan/Core/Database/SystemDatabase.inl.h>
