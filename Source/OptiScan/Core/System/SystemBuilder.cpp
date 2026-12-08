#include <OptiScan/Core/System/SystemBuilder.h>
#include <OptiScan/Core/System/SystemConstants.h>

using namespace OptiScan::Core::Config;
using namespace OptiScan::Core::Database;
using namespace std;

namespace OptiScan::Core::System
{
	SystemBuilder::SystemBuilder()
		: _system()
		, _logHandler(nullptr)
	{
	}

	void SystemBuilder::build(const SystemDatabase & systemDatabase)
	{
		this->_system.clear();
		this->buildGeneral(systemDatabase.configDatabase());
		this->logSummary();
	}

	void SystemBuilder::buildGeneral(const ConfigDatabase & configDatabase)
	{
		this->_system._projectInfo = configDatabase._projectInfos;
		this->_system._canBusLoadInterval._frequency_Hz = SystemConstants::CanBusLoadIntervalFrequency_Hz;
		this->_system._debugInterval._frequency_Hz = configDatabase._debugObject._frequency_Hz;
		this->_system._dm1Interval._frequency_Hz = SystemConstants::Dm1IntervalFrequency_Hz;
		this->_system._gpsInterval._frequency_Hz = configDatabase._gpsObject._frequency_Hz;
		this->_system._includeVin = configDatabase._debugObject._vinIncluded;

		// The internal gps of the estino edge is always available.
		GpsSource estinoEdge;
		estinoEdge._id = SystemConstants::GpsSourceId::EstinoEdge;
		estinoEdge._name = SystemConstants::GpsSourceNameEstinoEdge;
		this->_system._gpsSources.push_back(estinoEdge);
		this->_system._hasGpsSources = false;
	}

	void SystemBuilder::logInfo(const string & message) const
	{
		if (this->_logHandler != nullptr)
		{
			this->_logHandler->logInfo(message);
		}
	}

	void SystemBuilder::logSummary() const
	{
		const GeneratorSystem & system = this->_system;
		string message = "System built: " + system._projectInfo._systemName + " " + system._projectInfo._systemVersion.toString()
			+ "\n\t- Debug interval: id " + to_string(system._debugInterval._id)
			+ ", " + LogHandler::doubleToString(system._debugInterval._frequency_Hz) + " Hz"
			+ "\n\t- Gps interval: id " + to_string(system._gpsInterval._id)
			+ ", " + LogHandler::doubleToString(system._gpsInterval._frequency_Hz) + " Hz"
			+ "\n\t- Gps sources:";
		for (const GpsSource & gpsSource : system._gpsSources)
		{
			message += " " + gpsSource._name + " (" + to_string(gpsSource._id) + ")";
		}
		message += "\n\t- Include VIN: " + LogHandler::boolToString(system._includeVin);
		this->logInfo(message);
	}

	void SystemBuilder::setLogHandler(LogHandler * logHandler)
	{
		this->_logHandler = logHandler;
	}
}
