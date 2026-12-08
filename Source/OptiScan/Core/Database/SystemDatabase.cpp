
#include <OptiScan/Core/Database/SystemDatabase.h>
#include <OptiScan/Core/Json/JsonFile.h>
#include <algorithm>
#include <map>
#include <sstream>
#include <tuple>

using namespace OptiScan::Core::Config;
using namespace OptiScan::Core::Json;
using namespace OptiScan::Parser::Ldf;
using namespace std;

namespace OptiScan::Core::Database
{

	SystemDatabase::SystemDatabase()
		: _canDatabases()
		, _canSelectionTable()
		, _checkSignalMetaData(true)
		, _configDatabase()
		, _ignoreSignalErrors(false)
		, _linDatabases()
		, _linSelectionTable()
		, _logHandler(nullptr)
		, _mapping()
		, _signalMetaCheck()
		, _systemConfig()
		, _systemPath()
		, _vmmSignalCheck()
		, _xcpDatabases()
		, _xcpSelectionTable()
	{
	}

	void SystemDatabase::assignCanSignals()
	{
		const vector<CanBusObject> & busses = this->_configDatabase._canObject->_busses;
		this->assignSignals(this->_canSelectionTable, "Can",
			[&busses](SelectedSignal & signal)
			{
				bool isAssigned = false;
				for (auto bus = busses.cbegin(); !isAssigned && bus != busses.cend(); bus++)
				{
					if ((bus->_type == CanBusType::Standard || bus->_type == CanBusType::Fd)
						&& find(bus->_dbcNames.cbegin(), bus->_dbcNames.cend(), signal._vmmName) != bus->_dbcNames.cend())
					{
						signal._busName = bus->_name;
						signal._hardwareId = bus->_hardwareId;
						isAssigned = true;
					}
				}
				return isAssigned;
			});
	}

	void SystemDatabase::assignLinSignals()
	{
		const vector<LinBusObject> & busses = this->_configDatabase._linObject->_busses;
		this->assignSignals(this->_linSelectionTable, "Lin",
			[&busses](SelectedSignal & signal)
			{
				bool isAssigned = false;
				for (auto bus = busses.cbegin(); !isAssigned && bus != busses.cend(); bus++)
				{
					if (bus->_ldfName == signal._vmmName)
					{
						signal._busName = bus->_name;
						signal._hardwareId = bus->_hardwareId;
						isAssigned = true;
					}
				}
				return isAssigned;
			});
	}

	void SystemDatabase::assignXcpSignals()
	{
		const vector<CanBusObject> & busses = this->_configDatabase._canObject->_busses;
		this->assignSignals(this->_xcpSelectionTable, "Xcp",
			[&busses](SelectedSignal & signal)
			{
				bool isAssigned = false;
				for (auto bus = busses.cbegin(); !isAssigned && bus != busses.cend(); bus++)
				{
					if ((bus->_type == CanBusType::Xcp || bus->_type == CanBusType::XcpPlus)
						&& bus->_a2lName == signal._vmmName)
					{
						signal._busName = bus->_name;
						signal._hardwareId = bus->_hardwareId;
						signal._xcpPlus = (bus->_type == CanBusType::XcpPlus);
						isAssigned = true;
					}
				}
				return isAssigned;
			});
	}

	void SystemDatabase::checkDuplicateSignals(const SelectionTable & selectionTable, const string & tableName) const
	{
		// (bus name, frame name, signal name) -> selected frequencies
		map<tuple<string, string, string>, vector<double>> frequencies;
		for (const SelectedSignal & signal : selectionTable._selectedSignals)
		{
			frequencies[make_tuple(signal._busName, signal._frameName, signal._signalName)].push_back(signal._sampleFrequency_Hz);
		}
		size_t duplicateCount = 0;
		string duplicates;
		for (const auto & [signalKey, signalFrequencies] : frequencies)
		{
			if (signalFrequencies.size() > 1)
			{
				duplicateCount++;
				ostringstream frequencyText;
				for (size_t index = 0; index < signalFrequencies.size(); index++)
				{
					if (index > 0)
					{
						frequencyText << ", ";
					}
					frequencyText << signalFrequencies[index] << " Hz";
				}
				string frameName = get<1>(signalKey);
				if (!frameName.empty())
				{
					frameName += ": ";
				}
				duplicates += "\n\t- " + get<0>(signalKey) + ": " + frameName + get<2>(signalKey) + " @ " + frequencyText.str();
			}
		}
		if (duplicateCount > 0)
		{
			throw runtime_error("SystemDatabase::checkDuplicateSignals: " + to_string(duplicateCount) + " " + tableName
				+ " signal(s) selected more than once:" + duplicates);
		}
	}

	void SystemDatabase::checkSignalMetaData()
	{
		this->_signalMetaCheck.clear();
		if (this->_checkSignalMetaData)
		{
			this->_signalMetaCheck.checkCanSignals(this->_vmmSignalCheck._foundSignals, this->_canDatabases);
			this->_signalMetaCheck.checkLinSignals(this->_vmmSignalCheck._foundSignals, this->_linDatabases);
			this->logSignalMetaCheck();
		}
		else
		{
			this->logInfo("Signal meta data check is disabled");
		}
	}

	void SystemDatabase::checkSignalsInVmms()
	{
		this->_vmmSignalCheck.clear();
		this->_vmmSignalCheck.checkCanSignals(this->_canSelectionTable._selectedSignals, this->_canDatabases);
		this->_vmmSignalCheck.checkLinSignals(this->_linSelectionTable._selectedSignals, this->_linDatabases);
		this->_vmmSignalCheck.checkXcpSignals(this->_xcpSelectionTable._selectedSignals, this->_xcpDatabases);
		if (this->_configDatabase._canObject.has_value())
		{
			// compare messages of selected signals with the other dbcs of their can bus
			this->_vmmSignalCheck.checkCanMessageDeviations(this->_configDatabase._canObject->_busses, this->_canDatabases);
		}
		this->_vmmSignalCheck.checkUnusedVmms(this->_configDatabase);
		this->logVmmSignalCheck();
		if (this->_vmmSignalCheck.hasMissingSignals())
		{
			if (this->_ignoreSignalErrors)
			{
				this->removeMissingSignals(this->_canSelectionTable, SelectedSignalType::Can);
				this->removeMissingSignals(this->_linSelectionTable, SelectedSignalType::Lin);
				this->removeMissingSignals(this->_xcpSelectionTable, SelectedSignalType::Xcp);
			}
			else
			{
				throw runtime_error("SystemDatabase::checkSignalsInVmms: "
					+ to_string(this->_vmmSignalCheck._missingSignals.size()) + " signal(s) not found in their vmm.");
			}
		}
	}

	void SystemDatabase::clear()
	{
		this->_canDatabases.clear();
		this->_canSelectionTable.clear();
		this->_configDatabase.clear();
		this->_linDatabases.clear();
		this->_linSelectionTable.clear();
		this->_mapping.clear();
		this->_signalMetaCheck.clear();
		this->_systemConfig = SystemConfig();
		this->_systemPath.clear();
		this->_vmmSignalCheck.clear();
		this->_xcpDatabases.clear();
		this->_xcpSelectionTable.clear();
	}

	const ConfigDatabase & SystemDatabase::configDatabase() const
	{
		return this->_configDatabase;
	}

	void SystemDatabase::loadA2lDatabase(const CanBusObject & canBus)
	{
		this->logInfo("Load XCPBus " + to_string(canBus._hardwareId));
		this->log("\t- A2l: " + canBus._a2lName);
		XcpDatabase xcpDatabase = XcpDatabase();
		xcpDatabase._name = canBus._a2lName;
		filesystem::path a2lPath = this->_systemPath / canBus._a2lName += ".a2l";
		try
		{
			xcpDatabase.loadA2lDatabase(a2lPath);
		}
		catch (const exception & error)
		{
			this->logError(string(error.what()));
			throw;
		}
		this->_xcpDatabases.push_back(std::move(xcpDatabase));
	}

	void SystemDatabase::loadDbcDatabase(const CanBusObject & canBus)
	{
		this->logInfo("Load CanBus " + to_string(canBus._hardwareId));
		for (const string & dbcName : canBus._dbcNames)
		{
			this->log("\t- DBC: " + dbcName);
			CanDatabase canDatabase = CanDatabase();
			canDatabase._name = dbcName;
			filesystem::path dbcPath = this->_systemPath / dbcName += ".dbc";
			try
			{
				canDatabase.loadDbcDatabase(dbcPath);
			}
			catch (const exception & error)
			{
				this->logError(string(error.what()));
				throw;
			}
			this->_canDatabases.push_back(canDatabase);
		}
	}

	void SystemDatabase::loadFromConfigFile(const string & filePath)
	{
		this->clear();
		filesystem::path const path(filePath);
		this->_systemPath = path.parent_path();
		if (this->_logHandler != nullptr)
		{
			this->_systemConfig.setLogHandler(this->_logHandler);
		}
		this->_systemConfig.loadFromFile(filePath);
		this->_configDatabase.clear();
		this->_systemConfig.parse(this->_configDatabase);
	}

	void SystemDatabase::loadLdfDatabase(const LinBusObject & linBus, const LdfModes & ldfModes)
	{
		this->logInfo("Load LinBus " + to_string(linBus._hardwareId));
		this->log("\t- LDF: " + linBus._ldfName);
		LinDatabase linDatabase = LinDatabase();
		linDatabase._name = linBus._ldfName;
		filesystem::path ldfPath = this->_systemPath / linBus._ldfName += ".ldf";
		try
		{
			linDatabase.loadLdfDatabase(ldfPath, ldfModes);
		}
		catch (const exception & error)
		{
			this->logError(string(error.what()));
			throw;
		}
		this->_linDatabases.push_back(linDatabase);
	}

	void SystemDatabase::loadMapping()
	{
		if (this->_configDatabase.hasValue())
		{
			this->_mapping.clear();
			if (this->_configDatabase._canObject.has_value())
			{
				for (const CanBusObject & canBus : this->_configDatabase._canObject.value()._busses)
				{
					MappingCanObject mapping;
					mapping._busName = canBus._name;
					switch (canBus._type)
					{
					case CanBusType::Standard:
					case CanBusType::Fd:
						mapping._vmmNames = canBus._dbcNames;
						break;
					case CanBusType::Xcp:
					case CanBusType::XcpPlus:
						mapping._vmmNames = { canBus._a2lName };
						break;
					case CanBusType::VoiceToCan:
					case CanBusType::Unknown:
					default:
						break;
					}
					this->_mapping.setCanMapping(canBus._hardwareId, mapping);
				}
			}
			if (this->_configDatabase._linObject.has_value())
			{
				for (const LinBusObject & linBus : this->_configDatabase._linObject.value()._busses)
				{
					MappingLinObject mapping;
					mapping._busName = linBus._name;
					mapping._ldfName = linBus._ldfName;
					this->_mapping.setLinMapping(linBus._hardwareId, mapping);
				}
			}
			this->logInfo("System mapping loaded");
		}
	}

	void SystemDatabase::loadSelectionTables()
	{
		if (this->_configDatabase.hasValue())
		{
			try
			{
				if (this->_configDatabase._canObject.has_value())
				{
					if (this->_configDatabase._canObject->_selectionTable.has_value())
					{
						filesystem::path canSelectionTablePath;
						JsonFile::buildJsonPathWithExtension(this->_systemPath, this->_configDatabase._canObject->_selectionTable.value(), canSelectionTablePath);
						this->_canSelectionTable.loadJsonFile(canSelectionTablePath);
						this->_canSelectionTable.parse();
						this->assignCanSignals();
						this->checkDuplicateSignals(this->_canSelectionTable, "Can");
						this->logInfo("Load Can selection table: " + canSelectionTablePath.string()
							+ "\n\t- SignalsCount: " + to_string(this->_canSelectionTable._selectedSignals.size()));
					}
					if (this->_configDatabase._canObject->_xcpSelectionTable.has_value())
					{
						filesystem::path xcpSelectionTablePath;
						JsonFile::buildJsonPathWithExtension(this->_systemPath, this->_configDatabase._canObject->_xcpSelectionTable.value(), xcpSelectionTablePath);
						this->_xcpSelectionTable.loadJsonFile(xcpSelectionTablePath);
						this->_xcpSelectionTable.parse();
						this->assignXcpSignals();
						this->checkDuplicateSignals(this->_xcpSelectionTable, "Xcp");
						this->logInfo("Load XCP selection table: " + xcpSelectionTablePath.string()
							+"\n\t- SignalsCount: " + to_string(this->_xcpSelectionTable._selectedSignals.size()));
					}
				}
				if (this->_configDatabase._linObject.has_value())
				{
					filesystem::path linSelectionTablePath;
					JsonFile::buildJsonPathWithExtension(this->_systemPath, this->_configDatabase._linObject->_selectionTable, linSelectionTablePath);
					this->_linSelectionTable.loadJsonFile(linSelectionTablePath);
					this->_linSelectionTable.parse();
					this->assignLinSignals();
					this->checkDuplicateSignals(this->_linSelectionTable, "Lin");
					this->logInfo("Load Lin selection table: " + linSelectionTablePath.string()
						+ "\n\t- SignalsCount: " + to_string(this->_linSelectionTable._selectedSignals.size()));
				}
			}
			catch (const exception & error)
			{
				this->logError("SystemDatabase::loadSelectionTables: " + string(error.what()));
				throw;
			}
		}
	}

	void SystemDatabase::loadVmms()
	{
		this->_canDatabases.clear();
		this->_linDatabases.clear();
		this->_xcpDatabases.clear();
		if (this->_configDatabase.hasValue())
		{
			if (this->_configDatabase._canObject.has_value())
			{
				for (const CanBusObject & canBus : this->_configDatabase._canObject.value()._busses)
				{
					switch (canBus._type)
					{
					case CanBusType::Standard:
					case CanBusType::Fd:
						this->loadDbcDatabase(canBus);
						break;
					case CanBusType::Xcp:
					case CanBusType::XcpPlus:
						this->loadA2lDatabase(canBus);
						break;
					case CanBusType::VoiceToCan:
					case CanBusType::Unknown:
						break;
					}
				}
			}
			if (this->_configDatabase._linObject.has_value())
			{
				LdfModes ldfModes;
				ldfModes._allowSignalEncodingType32 = true;
				ldfModes._allowSignalWithoutSubscriber = true;
				this->logInfo("LdfModes:");
				this->log("\t- allowSignalEncodingType32: " + LogHandler::boolToString(ldfModes._allowSignalEncodingType32));
				this->log("\t- allowSignalWithoutSubscriber: " + LogHandler::boolToString(ldfModes._allowSignalWithoutSubscriber));
				for (const LinBusObject & linBus : this->_configDatabase._linObject.value()._busses)
				{
					this->loadLdfDatabase(linBus, ldfModes);
				}
			}
		}
	}

	void SystemDatabase::log(const std::string & message) const
	{
		if (this->_logHandler)
		{
			this->_logHandler->log(message);
		}
	}

	void SystemDatabase::logError(const string & message) const
	{
		if (this->_logHandler)
		{
			this->_logHandler->logError(message);
		}
	}

	void SystemDatabase::logInfo(const std::string & message) const
	{
		if (this->_logHandler)
		{
			this->_logHandler->logInfo(message);
		}
	}

	void SystemDatabase::logSignalMetaCheck() const
	{
		if (!this->_signalMetaCheck._signalIssues.empty())
		{
			// Bus name -> vmm name -> signal issues
			map<string, map<string, vector<const SignalMetaIssue *>>> issuesByBus;
			for (const SignalMetaIssue & signalIssue : this->_signalMetaCheck._signalIssues)
			{
				issuesByBus[signalIssue._busName][signalIssue._vmmName].push_back(&signalIssue);
			}
			string issueMessage = "Signals with implausible meta data: " + to_string(this->_signalMetaCheck._signalIssues.size());
			for (const auto & [busName, issuesByVmm] : issuesByBus)
			{
				issueMessage += "\n\t" + busName;
				for (const auto & [vmmName, signalIssues] : issuesByVmm)
				{
					issueMessage += "\n\t\t" + vmmName + " (" + to_string(signalIssues.size()) + ")";
					for (const SignalMetaIssue * signalIssue : signalIssues)
					{
						issueMessage += "\n\t\t\t" + signalIssue->_signalName + " (" + signalIssue->_frameName + ")";
						for (const string & issue : signalIssue->_issues)
						{
							issueMessage += "\n\t\t\t\t- " + issue;
						}
					}
				}
			}
			this->logWarning(issueMessage);
		}
	}

	void SystemDatabase::logVmmSignalCheck() const
	{
		map<string, size_t> foundByBus;
		for (const SelectedSignal & signal : this->_vmmSignalCheck._foundSignals)
		{
			foundByBus[signal._busName]++;
		}
		string foundMessage = "Signals found in vmms: " + to_string(this->_vmmSignalCheck._foundSignals.size());
		for (const auto & [busName, count] : foundByBus)
		{
			foundMessage += "\n\t- " + busName + ": " + to_string(count);
		}
		this->logInfo(foundMessage);

		if (!this->_vmmSignalCheck._unusedVmms.empty())
		{
			string unusedMessage = "Vmms without selected signals: " + to_string(this->_vmmSignalCheck._unusedVmms.size());
			string currentBusName;
			for (const UnusedVmm & unusedVmm : this->_vmmSignalCheck._unusedVmms)
			{
				if (unusedVmm._busName != currentBusName)
				{
					currentBusName = unusedVmm._busName;
					unusedMessage += "\n\t" + currentBusName;
				}
				string fileType;
				if (unusedVmm._signalType == SelectedSignalType::Can)
				{
					fileType = "dbc";
				}
				else if (unusedVmm._signalType == SelectedSignalType::Lin)
				{
					fileType = "ldf";
				}
				else
				{
					fileType = "a2l";
				}
				unusedMessage += "\n\t\t- " + unusedVmm._vmmName + " (" + fileType + ")";
			}
			this->logInfo(unusedMessage);
		}

		if (!this->_vmmSignalCheck._messageDeviations.empty())
		{
			// One line per other dbc: "<dbc>: <property>: <used> / <other>; ..."
			auto appendDifferences = [](string & text, const vector<DbcDifference> & dbcDifferences)
			{
				for (const DbcDifference & dbcDifference : dbcDifferences)
				{
					string differences;
					for (const string & difference : dbcDifference._differences)
					{
						if (!differences.empty())
						{
							differences += "; ";
						}
						differences += difference;
					}
					text += "\n\t\t\t\t" + dbcDifference._vmmName + ": " + differences;
				}
			};

			string deviationMessage = "Messages of selected signals defined differently in other dbcs of their bus: "
				+ to_string(this->_vmmSignalCheck._messageDeviations.size())
				+ "\nValues are given as <used dbc> / <other dbc>, the used dbc is taken.";
			string currentBusName;
			for (const MessageDeviation & deviation : this->_vmmSignalCheck._messageDeviations)
			{
				if (deviation._busName != currentBusName)
				{
					currentBusName = deviation._busName;
					deviationMessage += "\n\t" + currentBusName;
				}
				deviationMessage += "\n\t\t" + deviation._messageName + " (used: " + deviation._vmmName + ")";
				if (!deviation._dbcDifferences.empty())
				{
					deviationMessage += "\n\t\t\tMessage";
					appendDifferences(deviationMessage, deviation._dbcDifferences);
				}
				for (const SignalDeviation & signalDeviation : deviation._signalDeviations)
				{
					deviationMessage += "\n\t\t\t" + signalDeviation._signalName;
					appendDifferences(deviationMessage, signalDeviation._dbcDifferences);
				}
			}
			this->logWarning(deviationMessage);
		}

		if (this->_vmmSignalCheck.hasMissingSignals())
		{
			// Bus name -> vmm name -> "signal: reason"
			map<string, map<string, vector<string>>> missingByBus;
			for (const MissingSignal & missingSignal : this->_vmmSignalCheck._missingSignals)
			{
				const SelectedSignal & signal = missingSignal._signal;
				missingByBus[signal._busName][signal._vmmName].push_back(signal._signalName + ": " + missingSignal._reason);
			}
			string missingMessage = "Signals not found in vmms: " + to_string(this->_vmmSignalCheck._missingSignals.size());
			for (const auto & [busName, missingByVmm] : missingByBus)
			{
				missingMessage += "\n\t" + busName;
				for (const auto & [vmmName, lines] : missingByVmm)
				{
					missingMessage += "\n\t\t" + vmmName + " (" + to_string(lines.size()) + ")";
					for (const string & line : lines)
					{
						missingMessage += "\n\t\t\t- " + line;
					}
				}
			}
			if (this->_ignoreSignalErrors)
			{
				this->logWarning(missingMessage + "\nSignal errors are ignored, these signals will not be sampled.");
			}
			else
			{
				this->logError(missingMessage);
			}
		}
	}

	void SystemDatabase::logWarning(const std::string & message) const
	{
		if (this->_logHandler)
		{
			this->_logHandler->logWarning(message);
		}
	}

	void SystemDatabase::removeMissingSignals(SelectionTable & selectionTable, SelectedSignalType signalType)
	{
		vector<SelectedSignal> foundSignals;
		for (const SelectedSignal & signal : this->_vmmSignalCheck._foundSignals)
		{
			if (signal._signalType == signalType)
			{
				foundSignals.push_back(signal);
			}
		}
		selectionTable._selectedSignals = foundSignals;
	}

	void SystemDatabase::setCheckSignalMetaData(bool checkSignalMetaData)
	{
		this->_checkSignalMetaData = checkSignalMetaData;
	}

	void SystemDatabase::setIgnoreSignalErrors(bool ignoreSignalErrors)
	{
		this->_ignoreSignalErrors = ignoreSignalErrors;
	}

	void SystemDatabase::setLogHandler(LogHandler * logHandler)
	{
		this->_logHandler = logHandler;
	}

}
