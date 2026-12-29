#pragma once

#include <OptiScan/Core/Common/Version.h>
#include <OptiScan/Core/Config/ConfigDatabaseCan.h>
#include <OptiScan/Core/Config/ConfigDatabaseLin.h>
#include <OptiScan/Core/Config/ConfigDatabaseStandardTrace.h>
#include <memory>
#include <string>
#include <vector>

namespace OptiScan::Core::Config
{
    class ConfigCanObject
    {
    public:
        std::vector<CanBusObject> _busses;
        /** The system has an interval with the load of every can bus. */
        bool _canBusLoadIncluded;
        /** The system has an interval with the fault codes of the dm1 messages. */
        bool _dm1Included;
        std::optional<double> _frequencyMax_Hz;
        std::optional<std::string> _selectionTable;
        std::optional<StandardTrace> _standardTrace;
        std::optional<double> _xcpFrequencyMax_Hz;
        std::optional<std::string> _xcpSelectionTable;

        ConfigCanObject();
        /** */
        void clear();
    };

    class ConfigDebugObject
    {
    public:
        double _frequency_Hz = 0.0;
        bool _vinIncluded = false;

        ConfigDebugObject() = default;
        /** */
        void clear();
        /** */
        bool hasValue() const;
    };

    class ConfigGpsObject
    {
    public:
        double _frequency_Hz = 0.0;

        ConfigGpsObject() = default;
        /** */
        void clear();
        /** */
        bool hasValue() const;
    };

    class ConfigLinObject
    {
    public:
        std::vector<LinBusObject> _busses;
        std::string _selectionTable;

        ConfigLinObject();
        /** */
        void clear();
    };

    class ConfigProjectInfos
    {
    public:
        std::string _customer;
        Common::Version _firmwareVersion;
        std::string _fleetManagementRelease;
        uint8_t _generation;
        std::string _projectName;
        std::string _systemName;
        Common::Version _systemVersion;

        ConfigProjectInfos();
        /** */
        void clear();
        /** Generation of the edge, e.g. Gen2. */
        std::string generationToString() const;
        /** */
        bool hasValue() const;
        /** System name followed by the generation of the edge, e.g. BevLongHaulGen2. */
        std::string systemNameWithGeneration() const;
        /** File name of the traces without extension, e.g. BevLongHaulGen2Trace. */
        std::string traceFileName() const;
    };

    class ConfigDatabase 
    {
    public:
        /** Sample frequency of acceleration and angular rate. The system has no bmi sensor
         *  without value. Not read from the config yet, the schema has no entry for it. */
        std::optional<double> _bmiSensorFrequency_Hz;
        std::optional<ConfigCanObject> _canObject;
        ConfigDebugObject _debugObject;
        ConfigGpsObject _gpsObject;
        std::optional<ConfigLinObject> _linObject;
        /** Write frequency of the interval. The system has no pressure sensor without value.
         *  Not read from the config yet, the schema has no entry for it. */
        std::optional<double> _pressureSensorFrequency_Hz;
        ConfigProjectInfos _projectInfos;

        ConfigDatabase();
        /** */
        void clear();
        /** */
        bool hasValue() const;
    };



}
