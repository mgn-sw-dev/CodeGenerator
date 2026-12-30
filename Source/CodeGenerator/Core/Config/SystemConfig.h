#pragma once
#include <CodeGenerator/Core/Config/ConfigDatabase.h>
#include <CodeGenerator/Core/Log/LogHandler.h>
#include <Extern/Nlohmann/json.hpp>
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace CodeGenerator::Core::Config
{
    class SystemConfig 
    {
    public:
        SystemConfig();
        /** Load Configuration File and validate against json schema.
         *  @param configPath: Path to the configuration json file.
         *  @throw runtime_error: from @ref loadConfigFile.
         *  @throw runtime_error: if validation failed. */
        void loadFromFile(const std::filesystem::path & configPath);
        /** @throw runtime_error: If config file is not loaded.*/
        void parse(ConfigDatabase & configDatabase);
        /** */
        void setLogHandler(Log::LogHandler * logHandler);
    private:
        nlohmann::json _jsonRootObject;
        Log::LogHandler * _logHandler;

        /** Appends one line to @p errors for every vmm of @p usage that is used by more than one bus. */
        static void collectMultipleVmmUsage(const std::string & fileType,
            const std::map<std::string, std::vector<std::string>> & usage, std::string & errors);
    	/** */
    	void log(const std::string & message) const;
        /** */
        void logError(const std::string & message) const;
        /** */
        void logInfo(const std::string & message) const;
    	/** Parse Json array elementwise.*/
    	template<typename T>
    	static void parseArrayAs(const nlohmann::json & array, std::vector<T> & target);
    	/** */
    	template<typename T, typename Parser>
    	static void parseArrayWith(const nlohmann::json & array, std::vector<T> & target, Parser parser);
        /** Check and parse can handled massage object properties GPS and VIN. */
        static void parseCanBusHandledMessagesObject(const nlohmann::json & jsonObject, CanHandledMessagesObject & canHandledMessages);
    	/** Select by type of can object with properties need to parse.
    	 * @throw runtime_error if can bus object is invalid. */
        static void parseCanBusObject(const nlohmann::json & busElement, CanBusObject & canBusObject);
    	/** Properties MessageName and SignalName. */
    	static void parseCanMessageSignalMap(const nlohmann::json & signalElement, CanMessageSignalMap & canMessageSignalMap);
        /** Required properties: Busses.
         *  Optional properties: StandardTrace, FrequencyMax_Hz, IncludeCanBusLoad, IncludeDm1, SelectionTable,
         *  XcpFrequencyMax_Hz, XcpSelectionTable. */
        void parseCanObject(ConfigDatabase & configDatabase);
    	/** Required properties: Bus, DbcName, SignalName and either MessageId or MessageName. */
    	static void parseCanSignals(const nlohmann::json & signalsElement, CanTriggerSignal & canTriggerSignal);
    	/** Required properties: BudRate, HardwareId, Name
    	 *  Optional properties: Termination, Transmitting. */
    	static void parseCommonCanBusFields(const nlohmann::json & busElement, CanBusObject & canBusObject);
        /** Required properties: Frequency_Hz, IncludeVin. */
        void parseDebugObject(ConfigDatabase & configDatabase);
        /** Required properties: Frequency_Hz. */
        void parseGpsObject(ConfigDatabase & configDatabase);
    	/** Parse Hex String as UInt32 value.
    	 *  @throw runtime_error if conversion fails.
    	 *  @throw invalid_argument if hex string does not fit in uint32. */
    	static uint32_t parseHexStringAsUInt32(const std::string & hexString);
    	/** Required properties: LdfName, Hardware, Id. */
    	static void parseLinBusObject(const nlohmann::json & busElement, LinBusObject & linBusObject);
    	/** Required properties: Busses, SelectionTable*/
    	void parseLinObject(ConfigDatabase & configDatabase);
    	/** */
    	template <typename T>
    	static void parseOptionalValue(const nlohmann::json & json, const std::string & key, std::optional<T> & target);
        /** Required properties: Customer, FirmwareVersion, FleetManagementRelease, Generation, ProjectName, SystemName, SystemVersion. */
        void parseProjectInfoObject(ConfigDatabase & configDatabase);
        /** Optional properties: Bmi, PressureSensor, each with the required property SampleFrequency_Hz. */
        void parseSensorsObject(ConfigDatabase & configDatabase);
    	/** Required properties: DbcNames
    	 *  Optional properties: HandledMessages. */
    	static void parseStandardCanBusFields(const nlohmann::json & busElement, CanBusObject & canBusObject);
    	/** Required properties: Busses, Frequency_Hz, PrefetchTime_s, RecordTime_s, Version, Trigger.
    	 *  @throw runtime_error if the time window exceeds @ref StandardTrace::TimeWindowMax_s. */
    	void parseStandardTrace(const nlohmann::json & busElement, StandardTrace & standardTrace) const;
    	/** Required properties: selected by trigger type
    	 * Optional properties: Signals
    	 * @throw runtime_error if trigger is invalid. */
    	static void parseTrigger(const nlohmann::json & triggerElement, Trigger & trigger);
    	/** @throw runtime_error if @p variant is neither V1 nor V2. */
    	static VoiceToCanVariant parseVoiceToCanVariant(const std::string & variant);
        /** */
        void reset();
        /** Name of a can bus referenced in the config with the suffix of the bus names. */
        static std::string toCanBusName(const std::string & busReference);
        /** @param configFolder a relative path to the schema starts here. */
        void validateAgainstSchema(const std::filesystem::path & configFolder) const;
        /** A dbc, a2l or ldf may only be assigned to one bus, otherwise the bus of a
         *  signal from the signal list is ambiguous.
         *  @throw runtime_error listing every file used by more than one bus. */
        void validateUniqueVmmNames(const ConfigDatabase & configDatabase) const;
    };

}
#include <CodeGenerator/Core/Config/SystemConfig.inl.h>

