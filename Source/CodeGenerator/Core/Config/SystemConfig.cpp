
#include <CodeGenerator/Core/Config/SystemConfig.h>
#include <CodeGenerator/Core/Config/SystemConfigConstants.h>
#include <CodeGenerator/Core/Json/JsonFile.h>
#include <CodeGenerator/Core/Json/JsonSchemaValidator.h>
#include <fstream>
#include <map>
#include <memory>
#include <vector>


using namespace CodeGenerator::Core::Common;
using namespace CodeGenerator::Core::Json;
using namespace CodeGenerator::Core::Log;
using namespace nlohmann;
using namespace std;

namespace CodeGenerator::Core::Config
{
	SystemConfig::SystemConfig()
		: _jsonRootObject()
		, _logHandler(nullptr)
	{
	}

	void SystemConfig::collectMultipleVmmUsage(const string & fileType, const map<string, vector<string>> & usage,
		string & errors)
	{
		for (const auto & [vmmName, busNames] : usage)
		{
			if (busNames.size() > 1)
			{
				string busList;
				for (const string & busName : busNames)
				{
					if (!busList.empty())
					{
						busList += ", ";
					}
					busList += busName;
				}
				errors += "\n\t- " + fileType + " '" + vmmName + "' is used by busses: " + busList;
			}
		}
	}

	void SystemConfig::loadFromFile(const filesystem::path & configPath)
	{
		this->reset();
		this->logInfo("Loading configuration file: " + configPath.string());
		try
		{
			JsonFile::loadJsonFile(configPath, this->_jsonRootObject);
		}
		catch (const exception & error)
		{
			this->logError(error.what());
			throw;
		}
		this->logInfo("Validate config file against schema");
		try
		{
			this->validateAgainstSchema(configPath.parent_path());
		}
		catch (const exception & error)
		{
			this->logError("SystemConfig::loadFromFile: " + string(error.what()));
			throw runtime_error(error.what());
		}
	}

	void SystemConfig::log(const string & message) const
	{
		if (this->_logHandler)
		{
			this->_logHandler->log(message);
		}
	}

	void SystemConfig::logError(const string & message) const
	{
		if (this->_logHandler)
		{
			this->_logHandler->logError(message);
		}
	}

	void SystemConfig::logInfo(const string & message) const
	{
		if (this->_logHandler)
		{
			this->_logHandler->logInfo(message);
		}
	}

	void SystemConfig::parse(ConfigDatabase & configDatabase)
	{
		if (this->_jsonRootObject.is_null())
		{
			this->logError("SystemConfig::parse: Config file is not loaded. Call loadFromFile() first.");
			throw runtime_error("Config file is not loaded. Call loadFromFile() first.");
		}
		this->logInfo("Parse config file");

		// Through schema required parameters
		this->parseProjectInfoObject(configDatabase);
		this->logInfo("Project infos:"
			  "\n\t- ProjectName: " + configDatabase._projectInfos._projectName
			+ "\n\t- SystemName: " + configDatabase._projectInfos._systemName
			+ "\n\t- SystemVersion: " + configDatabase._projectInfos._systemVersion.toString()
			+ "\n\t- Generation: " + to_string(configDatabase._projectInfos._generation));
		this->parseDebugObject(configDatabase);
		this->logInfo("Debug object:"
			  "\n\t- Frequency: " + LogHandler::doubleToString(configDatabase._debugObject._frequency_Hz, 2) + " Hz"
			+ "\n\t- Include VIN: " + LogHandler::boolToString(configDatabase._debugObject._vinIncluded));
		this->parseGpsObject(configDatabase);
		this->logInfo("GPS object: "
			  "\n\t- Frequency: " + LogHandler::doubleToString(configDatabase._gpsObject._frequency_Hz, 2) + " Hz");

		// optional objects
		if (this->_jsonRootObject.contains(SystemConfigConstants::Can))
		{
			this->logInfo("Can object:");
			this->parseCanObject(configDatabase);
		}
		if (this->_jsonRootObject.contains(SystemConfigConstants::Lin))
		{
			this->logInfo("Lin object:");
			this->parseLinObject(configDatabase);
		}
		if (this->_jsonRootObject.contains(SystemConfigConstants::Sensors))
		{
			this->logInfo("Sensors object:");
			this->parseSensorsObject(configDatabase);
		}
		this->validateUniqueVmmNames(configDatabase);
	}

	void SystemConfig::parseCanBusHandledMessagesObject(const json & jsonObject, CanHandledMessagesObject & canHandledMessages)
	{
		if (jsonObject.contains(SystemConfigConstants::Gps))
		{
			canHandledMessages._gps.emplace();
			const json & gpsObject = jsonObject.at(SystemConfigConstants::Gps);
			if (gpsObject.contains(SystemConfigConstants::Altitude))
			{
				const json & altitudeObject = gpsObject.at(SystemConfigConstants::Altitude);
				SystemConfig::parseArrayWith(altitudeObject, canHandledMessages._gps->_altitude, &SystemConfig::parseCanMessageSignalMap);
			}
			if (gpsObject.contains(SystemConfigConstants::Latitude))
			{
				const json & latitudeObject = gpsObject.at(SystemConfigConstants::Latitude);
				SystemConfig::parseArrayWith(latitudeObject, canHandledMessages._gps->_latitude, &SystemConfig::parseCanMessageSignalMap);
			}
			if (gpsObject.contains(SystemConfigConstants::Longitude))
			{
				const json & longitudeObject = gpsObject.at(SystemConfigConstants::Longitude);
				SystemConfig::parseArrayWith(longitudeObject, canHandledMessages._gps->_longitude, &SystemConfig::parseCanMessageSignalMap);
			}
		}
		if (jsonObject.contains(SystemConfigConstants::Vin))
		{
			canHandledMessages._vin.emplace();
			const json & vinObject = jsonObject.at(SystemConfigConstants::Vin);
			canHandledMessages._vin->_messageName = vinObject.at(SystemConfigConstants::MessageName).get<string>();
			canHandledMessages._vin->_signalName = vinObject.at(SystemConfigConstants::SignalName).get<string>();
		}
	}

	void SystemConfig::parseCanBusObject(const json & busElement, CanBusObject & canBusObject)
	{
		canBusObject.clear();
		SystemConfig::parseCommonCanBusFields(busElement, canBusObject);
		canBusObject.setCanType(busElement.at(SystemConfigConstants::Type).get<string>());
		switch (canBusObject._type)
		{
		case CanBusType::Fd:
			canBusObject._dataBaudRate = busElement.at(SystemConfigConstants::DataBaudRate).get<uint32_t>();
			SystemConfig::parseStandardCanBusFields(busElement, canBusObject);
			break;
		case CanBusType::Standard:
			SystemConfig::parseStandardCanBusFields(busElement, canBusObject);
			break;
		case CanBusType::VoiceToCan:
			if (busElement.contains(SystemConfigConstants::Variant))
			{
				canBusObject._voiceToCanVariant = SystemConfig::parseVoiceToCanVariant(
					busElement.at(SystemConfigConstants::Variant).get<string>());
			}
			canBusObject._voiceToCanVersion = Version::fromString(busElement.at(SystemConfigConstants::Version).get<string>());
			break;
		case CanBusType::Xcp:
			canBusObject._a2lName = busElement.at(SystemConfigConstants::A2lName).get<string>();
			break;
		case CanBusType::XcpPlus:
			canBusObject._a2lName = busElement.at(SystemConfigConstants::A2lName).get<string>();
			canBusObject._transportLayerInstance = busElement.at(SystemConfigConstants::TransportLayerInstance).get<string>();
			break;
		case CanBusType::Unknown:
		default:
			break;
		}
		if (!canBusObject.isValid())
		{
			throw runtime_error("SystemConfig::parseCanBusObject: Invalid can bus object.");
		}
	}

	void SystemConfig::parseCanMessageSignalMap(const json & signalElement, CanMessageSignalMap & canMessageSignalMap)
	{
		canMessageSignalMap._messageName = signalElement.at(SystemConfigConstants::MessageName).get<string>();
		canMessageSignalMap._signalName = signalElement.at(SystemConfigConstants::SignalName).get<string>();
	}

	void SystemConfig::parseCanObject(ConfigDatabase & configDatabase)
	{
		const json & canObject = this->_jsonRootObject[SystemConfigConstants::Can];
		configDatabase._canObject.emplace();
		SystemConfig::parseArrayWith(canObject.at(SystemConfigConstants::Busses), configDatabase._canObject->_busses, &SystemConfig::parseCanBusObject);
		this->log("\t- Busses: " + to_string(configDatabase._canObject->_busses.size()));
		if (canObject.contains(SystemConfigConstants::StandardTrace))
		{
			configDatabase._canObject->_standardTrace.emplace();
			this->parseStandardTrace(canObject.at(SystemConfigConstants::StandardTrace), *configDatabase._canObject->_standardTrace);
		}
		configDatabase._canObject->_canBusLoadIncluded = canObject.value(SystemConfigConstants::IncludeCanBusLoad, false);
		configDatabase._canObject->_dm1Included = canObject.value(SystemConfigConstants::IncludeDm1, false);
		SystemConfig::parseOptionalValue<double>(canObject, SystemConfigConstants::FrequencyMax_Hz, configDatabase._canObject->_frequencyMax_Hz);
		SystemConfig::parseOptionalValue<string>(canObject, SystemConfigConstants::SelectionTable, configDatabase._canObject->_selectionTable);
		SystemConfig::parseOptionalValue<double>(canObject, SystemConfigConstants::XcpFrequencyMax_Hz, configDatabase._canObject->_xcpFrequencyMax_Hz);
		SystemConfig::parseOptionalValue<string>(canObject, SystemConfigConstants::XcpSelectionTable, configDatabase._canObject->_xcpSelectionTable);

		if (configDatabase._canObject->_frequencyMax_Hz.has_value())
		{
			this->log("\t- Frequency Max Hz: " + LogHandler::doubleToString(configDatabase._canObject->_frequencyMax_Hz.value()));
		}
		if (configDatabase._canObject->_selectionTable.has_value())
		{
			this->log("\t- Selection Table: " + configDatabase._canObject->_selectionTable.value());
		}
		if (configDatabase._canObject->_xcpFrequencyMax_Hz.has_value())
		{
			this->log("\t- XCP Frequency Max Hz: " + LogHandler::doubleToString(configDatabase._canObject->_xcpFrequencyMax_Hz.value()));
		}
		if (configDatabase._canObject->_xcpSelectionTable.has_value())
		{
			this->log("\t- XCP Selection Table: " + configDatabase._canObject->_xcpSelectionTable.value());
		}
	}

	void SystemConfig::parseCanSignals(const json & signalsElement, CanTriggerSignal & canTriggerSignal)
	{
		canTriggerSignal._bus = SystemConfig::toCanBusName(signalsElement.at(SystemConfigConstants::Bus).get<string>());
		canTriggerSignal._dbcName = signalsElement.at(SystemConfigConstants::DbcName).get<string>();
		if (signalsElement.contains(SystemConfigConstants::MessageId))
		{
			canTriggerSignal._messageId = SystemConfig::parseHexStringAsUInt32(
				signalsElement.at(SystemConfigConstants::MessageId).get<string>());
		}
		else
		{
			canTriggerSignal._messageName = signalsElement.at(SystemConfigConstants::MessageName).get<string>();
		}
		canTriggerSignal._signalName = signalsElement.at(SystemConfigConstants::SignalName).get<string>();
	}

	void SystemConfig::parseCommonCanBusFields(const json & busElement, CanBusObject & canBusObject)
	{
		canBusObject._baudRate = busElement.at(SystemConfigConstants::BaudRate).get<uint32_t>();
		canBusObject._hardwareId = busElement.at(SystemConfigConstants::Hardware).get<uint8_t>();
		canBusObject._name = busElement.at(SystemConfigConstants::Id).get<string>();
		canBusObject.setIdSuffix(SystemConfigConstants::Can);
		SystemConfig::parseOptionalValue<bool>(busElement, SystemConfigConstants::Termination, canBusObject._termination);
		SystemConfig::parseOptionalValue<bool>(busElement, SystemConfigConstants::Transmitting, canBusObject._transmitting);
	}

	void SystemConfig::parseDebugObject(ConfigDatabase & configDatabase)
	{
		const json & debugObject = this->_jsonRootObject[SystemConfigConstants::Debug];
		configDatabase._debugObject._frequency_Hz = debugObject.at(SystemConfigConstants::Frequency_Hz).get<double>();
		configDatabase._debugObject._vinIncluded = debugObject.at(SystemConfigConstants::IncludeVin).get<bool>();
	}

	void SystemConfig::parseGpsObject(ConfigDatabase & configDatabase)
	{
		const json & gpsObject = this->_jsonRootObject[SystemConfigConstants::Gps];
		configDatabase._gpsObject._frequency_Hz = gpsObject.at(SystemConfigConstants::Frequency_Hz).get<double>();
	}

	uint32_t SystemConfig::parseHexStringAsUInt32(const std::string & hexString)
	{
		uint32_t result = 0;
		try
		{
			size_t parsedChars = 0;
			const unsigned long value = stoul(hexString, &parsedChars, 16);
			if (parsedChars != hexString.size() || value > numeric_limits<uint32_t>::max())
			{
				throw invalid_argument("Invalid uint32 hex string: " + hexString);
			}
			result = static_cast<uint32_t>(value);
		}
		catch (const exception & e)
		{
			throw runtime_error("Failed to parse hex string: " + hexString + ". Error: " + e.what());
		}
		return result;
	}

	void SystemConfig::parseLinBusObject(const json & busElement, LinBusObject & linBusObject)
	{
		linBusObject.clear();
		linBusObject._ldfName = busElement.at(SystemConfigConstants::LdfName).get<string>();
		linBusObject._hardwareId = busElement.at(SystemConfigConstants::Hardware).get<uint8_t>();
		linBusObject._name = busElement.at(SystemConfigConstants::Id).get<string>();
		linBusObject.setIdSuffix("Lin");
	}

	void SystemConfig::parseLinObject(ConfigDatabase & configDatabase)
	{
		const json & linObject = this->_jsonRootObject[SystemConfigConstants::Lin];
		configDatabase._linObject.emplace();
		SystemConfig::parseArrayWith(linObject.at(SystemConfigConstants::Busses), configDatabase._linObject->_busses, &SystemConfig::parseLinBusObject);
		this->log("\t- Busses: " + to_string(configDatabase._linObject->_busses.size()));
		configDatabase._linObject->_selectionTable = linObject.at(SystemConfigConstants::SelectionTable).get<string>();
		this->log("\t- Selection Table: " + configDatabase._linObject->_selectionTable);
	}

	void SystemConfig::parseProjectInfoObject(ConfigDatabase & configDatabase)
	{
		const json & projectInfoObject = this->_jsonRootObject[SystemConfigConstants::ProjectInfos];
		configDatabase._projectInfos._customer = projectInfoObject.at(SystemConfigConstants::Customer).get<string>();
		configDatabase._projectInfos._firmwareVersion = Version::fromString(projectInfoObject.at(SystemConfigConstants::FirmwareVersion).get<string>());
		configDatabase._projectInfos._fleetManagementRelease = projectInfoObject.at(SystemConfigConstants::FleetManagementRelease).get<string>();
		configDatabase._projectInfos._generation = projectInfoObject.at(SystemConfigConstants::Generation).get<uint8_t>();
		configDatabase._projectInfos._projectName = projectInfoObject.at(SystemConfigConstants::ProjectName).get<string>();
		configDatabase._projectInfos._systemName = projectInfoObject.at(SystemConfigConstants::SystemName).get<string>();
		configDatabase._projectInfos._systemVersion = Version::fromString(projectInfoObject.at(SystemConfigConstants::SystemVersion).get<string>());
	}

	void SystemConfig::parseSensorsObject(ConfigDatabase & configDatabase)
	{
		const json & sensorsObject = this->_jsonRootObject.at(SystemConfigConstants::Sensors);
		if (sensorsObject.contains(SystemConfigConstants::Bmi))
		{
			configDatabase._bmiSensorFrequency_Hz = sensorsObject.at(SystemConfigConstants::Bmi)
				.at(SystemConfigConstants::SampleFrequency_Hz).get<double>();
			this->log("\t- Bmi: " + LogHandler::doubleToString(*configDatabase._bmiSensorFrequency_Hz) + " Hz");
		}
		if (sensorsObject.contains(SystemConfigConstants::PressureSensor))
		{
			configDatabase._pressureSensorFrequency_Hz = sensorsObject.at(SystemConfigConstants::PressureSensor)
				.at(SystemConfigConstants::SampleFrequency_Hz).get<double>();
			this->log("\t- Pressure sensor: " + LogHandler::doubleToString(*configDatabase._pressureSensorFrequency_Hz) + " Hz");
		}
	}

	void SystemConfig::parseStandardCanBusFields(const json & busElement, CanBusObject & canBusObject)
	{
		SystemConfig::parseArrayAs<string>(busElement.at(SystemConfigConstants::DbcNames), canBusObject._dbcNames);
		if (busElement.contains(SystemConfigConstants::HandledMessages))
		{
			canBusObject._handledMessages.emplace();
			SystemConfig::parseCanBusHandledMessagesObject(busElement.at(SystemConfigConstants::HandledMessages), *canBusObject._handledMessages);
		}
	}

	void SystemConfig::parseStandardTrace(const json & busElement, StandardTrace & standardTrace) const
	{
		SystemConfig::parseArrayAs<string>(busElement.at(SystemConfigConstants::Busses), standardTrace._busses);
		for (string & busName : standardTrace._busses)
		{
			busName = SystemConfig::toCanBusName(busName);
		}
		// Checked before the times are narrowed to uint8_t.
		uint64_t prefetchTime_s = busElement.at(SystemConfigConstants::PrefetchTime_s).get<uint64_t>();
		uint64_t recordTime_s = busElement.at(SystemConfigConstants::RecordTime_s).get<uint64_t>();
		if (prefetchTime_s > UINT8_MAX)
		{
			prefetchTime_s = UINT8_MAX;
			this->logInfo("StandardTrace: Prefetch time bigger then UInt8 max. Is cast to UInt8 max.");
		}
		if (recordTime_s > UINT8_MAX)
		{
			recordTime_s = UINT8_MAX;
			this->logInfo("StandardTrace: Record time bigger then UInt8 max. Is cast to UInt8 max.");
		}
		standardTrace._prefetchTime_s = static_cast<uint8_t>(prefetchTime_s);
		standardTrace._recordTime_s = static_cast<uint8_t>(recordTime_s);
		standardTrace._version = Version::fromString(busElement.at(SystemConfigConstants::Version).get<string>());
		SystemConfig::parseArrayWith(busElement.at(SystemConfigConstants::Trigger), standardTrace._triggers, &SystemConfig::parseTrigger);
		this->log("\t- Standard Trace:"
				"\n\t\t- Busses: " + to_string(standardTrace._busses.size())
				+"\n\t\t- PrefetchTime: " + to_string(standardTrace._prefetchTime_s)
				+"\n\t\t- RecordTime: " + to_string(standardTrace._recordTime_s)
				+"\n\t\t- Trigger: " + to_string(standardTrace._triggers.size()));
	}

	void SystemConfig::parseTrigger(const json & triggerElement, Trigger & trigger)
	{
		trigger.clear();
		trigger.setTriggerType(triggerElement.at(SystemConfigConstants::EventType).get<string>());
		if (triggerElement.contains(SystemConfigConstants::Signals))
		{
			SystemConfig::parseArrayWith(triggerElement.at(SystemConfigConstants::Signals), trigger._signals, &SystemConfig::parseCanSignals);
		}
		switch (trigger._type)
		{
		case TriggerType::MessageIdPrefixPartialMatch:
			{
				trigger._bus = SystemConfig::toCanBusName(triggerElement.at(SystemConfigConstants::Bus).get<string>());
				trigger._messageId = SystemConfig::parseHexStringAsUInt32(triggerElement.at(SystemConfigConstants::MessageIdMask).get<string>());
			}
			break;
		case TriggerType::MessagePayloadPartialMatch:
		case TriggerType::MessageDtcRotmeldungMatch:
			{
				trigger._bus = SystemConfig::toCanBusName(triggerElement.at(SystemConfigConstants::Bus).get<string>());
				trigger._messageId = SystemConfig::parseHexStringAsUInt32(triggerElement.at(SystemConfigConstants::MessageIdMask).get<string>());
				trigger._triggerValue = SystemConfig::parseHexStringAsUInt32(triggerElement.at(SystemConfigConstants::TriggerValue).get<string>());
				trigger._triggerValueOffset = triggerElement.at(SystemConfigConstants::TriggerValueOffset).get<uint32_t>();
				trigger._triggerValueSize = triggerElement.at(SystemConfigConstants::TriggerValueSize).get<uint32_t>();
			}
			break;
		case TriggerType::VoiceToCanButton:
		case TriggerType::Unknown:
		default:
			break;
		}
		if (!trigger.isValid())
		{
			throw runtime_error("SystemConfig::parseTrigger: Invalid trigger object.");
		}
	}

	VoiceToCanVariant SystemConfig::parseVoiceToCanVariant(const string & variant)
	{
		VoiceToCanVariant result = VoiceToCanVariant::V2;
		if (variant == "V1")
		{
			result = VoiceToCanVariant::V1;
		}
		else if (variant != "V2")
		{
			throw runtime_error("SystemConfig::parseVoiceToCanVariant: unknown variant " + variant + ", expected V1 or V2");
		}
		return result;
	}

	void SystemConfig::reset()
	{
		this->_jsonRootObject = json();
	}

	void SystemConfig::setLogHandler(LogHandler * logHandler)
	{
		this->_logHandler = logHandler;
	}

	string SystemConfig::toCanBusName(const string & busReference)
	{
		CanBusObject canBusObject;
		canBusObject._name = busReference;
		canBusObject.setIdSuffix(SystemConfigConstants::Can);
		return canBusObject._name;
	}

	void SystemConfig::validateAgainstSchema(const filesystem::path & configFolder) const
	{
		if (!this->_jsonRootObject.is_null())
		{
			Json::JsonSchemaValidator validator(this->_jsonRootObject);
			validator.loadSchemaFromJson(configFolder);
			validator.validate();
		}
	}

	void SystemConfig::validateUniqueVmmNames(const ConfigDatabase & configDatabase) const
	{
		// Vmm name -> names of the busses using it, one map per file type.
		map<string, vector<string>> dbcUsage;
		map<string, vector<string>> a2lUsage;
		map<string, vector<string>> ldfUsage;
		if (configDatabase._canObject.has_value())
		{
			for (const CanBusObject & bus : configDatabase._canObject->_busses)
			{
				for (const string & dbcName : bus._dbcNames)
				{
					dbcUsage[dbcName].push_back(bus._name);
				}
				if (!bus._a2lName.empty())
				{
					a2lUsage[bus._a2lName].push_back(bus._name);
				}
			}
		}
		if (configDatabase._linObject.has_value())
		{
			for (const LinBusObject & bus : configDatabase._linObject->_busses)
			{
				ldfUsage[bus._ldfName].push_back(bus._name);
			}
		}

		string errors;
		SystemConfig::collectMultipleVmmUsage("Dbc", dbcUsage, errors);
		SystemConfig::collectMultipleVmmUsage("A2l", a2lUsage, errors);
		SystemConfig::collectMultipleVmmUsage("Ldf", ldfUsage, errors);
		if (!errors.empty())
		{
			this->logError("SystemConfig::validateUniqueVmmNames: A file may only be assigned to one bus:" + errors);
			throw runtime_error("SystemConfig::validateUniqueVmmNames: A file may only be assigned to one bus:" + errors);
		}
	}
}
