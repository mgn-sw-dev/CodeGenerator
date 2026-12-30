#include <CodeGenerator/Core/System/SystemBuilder.h>
#include <CodeGenerator/Core/System/SystemConstants.h>
#include <algorithm>
#include <cctype>
#include <map>
#include <set>
#include <stdexcept>

using namespace CodeGenerator::Core::Config;
using namespace CodeGenerator::Core::Database;
using namespace std;

namespace CodeGenerator::Core::System
{
	SystemBuilder::SystemBuilder()
		: SystemBuilderBase()
		, _system()
		, _canBuilder()
		, _linBuilder()
		, _sensorBuilder()
		, _standardTraceBuilder()
		, _voiceToCanBuilder()
		, _xcpBuilder()
	{
	}

	void SystemBuilder::addGpsSources(const string & busName, const vector<CanMessageSignalMap> & messageSignals,
		const string & coordinateName)
	{
		vector<GpsSource> & gpsSources = this->_system._gpsSources;
		set<string> names;
		for (const CanMessageSignalMap & messageSignal : messageSignals)
		{
			const string name = SystemBuilder::gpsSourceName(busName, messageSignal._messageName);
			if (!names.insert(name).second)
			{
				throw runtime_error("SystemBuilder::addGpsSources: " + busName + ": gps source " + name + " provides the "
					+ coordinateName + " more than once (message " + messageSignal._messageName + ", signal "
					+ messageSignal._signalName + ")");
			}
			const bool isKnown = any_of(gpsSources.cbegin(), gpsSources.cend(), [&name](const GpsSource & gpsSource)
			{
				return gpsSource._name == name;
			});
			if (!isKnown)
			{
				GpsSource gpsSource;
				gpsSource._id = static_cast<uint8_t>(SystemConstants::GpsSourceId::ExternalFirst + gpsSources.size() - 1);
				gpsSource._name = name;
				gpsSources.push_back(gpsSource);
			}
		}
	}

	void SystemBuilder::build(const SystemDatabase & systemDatabase)
	{
		this->_system.clear();
		SystemBuilder::checkHardwareIds(systemDatabase.configDatabase());
		this->buildGeneral(systemDatabase.configDatabase());
		this->_canBuilder.setLogHandler(this->_logHandler);
		this->_canBuilder.build(systemDatabase.configDatabase(), systemDatabase._canDatabases,
			systemDatabase._canSelectionTable._selectedSignals, this->_system);
		this->_linBuilder.setLogHandler(this->_logHandler);
		this->_linBuilder.build(systemDatabase.configDatabase(), systemDatabase._linDatabases,
			systemDatabase._linSelectionTable._selectedSignals, this->_system);
		this->_xcpBuilder.setLogHandler(this->_logHandler);
		this->_xcpBuilder.build(systemDatabase.configDatabase(), systemDatabase._xcpDatabases,
			systemDatabase._xcpSelectionTable._selectedSignals, this->_system);
		this->_sensorBuilder.setLogHandler(this->_logHandler);
		this->_sensorBuilder.build(systemDatabase.configDatabase(), this->_system);
		this->_standardTraceBuilder.setLogHandler(this->_logHandler);
		this->_standardTraceBuilder.build(systemDatabase.configDatabase(), systemDatabase._canDatabases, this->_system);
		this->_voiceToCanBuilder.setLogHandler(this->_logHandler);
		this->_voiceToCanBuilder.build(systemDatabase.configDatabase(), this->_system);
	}

	void SystemBuilder::buildGeneral(const ConfigDatabase & configDatabase)
	{
		this->_system._projectInfo = configDatabase._projectInfos;
		this->_system._debugInterval._frequency_Hz = configDatabase._debugObject._frequency_Hz;
		this->_system._debugInterval._vinIncluded = configDatabase._debugObject._vinIncluded;
		this->_system._gpsInterval._frequency_Hz = configDatabase._gpsObject._frequency_Hz;
		if (configDatabase._canObject.has_value())
		{
			if (configDatabase._canObject->_canBusLoadIncluded)
			{
				this->_system._canBusLoadInterval.emplace();
				this->_system._canBusLoadInterval->_frequency_Hz = SystemConstants::CanBusLoadIntervalFrequency_Hz;
			}
			if (configDatabase._canObject->_dm1Included)
			{
				this->_system._dm1Interval.emplace();
				this->_system._dm1Interval->_frequency_Hz = SystemConstants::Dm1IntervalFrequency_Hz;
			}
		}
		this->buildGpsSources(configDatabase);
	}

	void SystemBuilder::buildGpsSources(const ConfigDatabase & configDatabase)
	{
		// The internal gps of the estino edge is always available.
		GpsSource estinoEdge;
		estinoEdge._id = SystemConstants::GpsSourceId::EstinoEdge;
		estinoEdge._name = SystemConstants::GpsSourceNameEstinoEdge;
		this->_system._gpsSources.clear();
		this->_system._gpsSources.push_back(estinoEdge);
		if (configDatabase._canObject.has_value())
		{
			for (const CanBusObject & canBus : configDatabase._canObject->_busses)
			{
				if (canBus._handledMessages.has_value() && canBus._handledMessages->_gps.has_value())
				{
					const CanGpsSignalObject & gps = *canBus._handledMessages->_gps;
					this->addGpsSources(canBus._name, gps._latitude, "latitude");
					this->addGpsSources(canBus._name, gps._longitude, "longitude");
					this->addGpsSources(canBus._name, gps._altitude, "altitude");
				}
			}
		}
		this->_system._hasGpsSources = this->_system._gpsSources.size() > 1;
	}

	void SystemBuilder::checkHardwareIds(const ConfigDatabase & configDatabase)
	{
		// Hardware name -> names of the busses using it
		map<string, vector<string>> busNames;
		if (configDatabase._canObject.has_value())
		{
			for (const CanBusObject & canBus : configDatabase._canObject->_busses)
			{
				busNames["Can" + to_string(canBus._hardwareId)].push_back(canBus._name);
			}
		}
		if (configDatabase._linObject.has_value())
		{
			for (const LinBusObject & linBus : configDatabase._linObject->_busses)
			{
				busNames["Lin" + to_string(linBus._hardwareId)].push_back(linBus._name);
			}
		}
		string duplicates;
		for (const auto & [hardwareName, names] : busNames)
		{
			if (names.size() > 1)
			{
				duplicates += "\n\t- " + hardwareName + ":";
				for (const string & name : names)
				{
					duplicates += " " + name;
				}
			}
		}
		if (!duplicates.empty())
		{
			throw runtime_error("SystemBuilder::checkHardwareIds: hardware ids are used by more than one bus:" + duplicates);
		}
	}

	string SystemBuilder::gpsSourceName(const string & busName, const string & messageName)
	{
		string sender = messageName;
		const size_t separator = messageName.rfind('_');
		if (separator != string::npos)
		{
			sender = messageName.substr(separator + 1);
			for (size_t i = 1; i < sender.size(); i++)
			{
				sender[i] = static_cast<char>(tolower(static_cast<unsigned char>(sender[i])));
			}
		}
		return busName + sender;
	}
}
