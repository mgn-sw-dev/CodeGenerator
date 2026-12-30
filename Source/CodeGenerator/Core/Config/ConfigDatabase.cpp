
#include <CodeGenerator/Core/Config/ConfigDatabase.h>

using namespace CodeGenerator::Core::Common;
using namespace std;

namespace CodeGenerator::Core::Config
{
	ConfigCanObject::ConfigCanObject()
		: _busses()
		, _canBusLoadIncluded(false)
		, _dm1Included(false)
		, _frequencyMax_Hz()
		, _selectionTable()
		, _standardTrace()
		, _xcpFrequencyMax_Hz()
		, _xcpSelectionTable()
	{
	}

	void ConfigCanObject::clear()
	{
		this->_busses.clear();
		this->_canBusLoadIncluded = false;
		this->_dm1Included = false;
		this->_frequencyMax_Hz.reset();
		this->_selectionTable.reset();
		this->_standardTrace.reset();
		this->_xcpFrequencyMax_Hz.reset();
		this->_xcpSelectionTable.reset();
	}

	ConfigDatabase::ConfigDatabase()
		: _bmiSensorFrequency_Hz()
		, _canObject()
		, _debugObject()
		, _gpsObject()
		, _linObject()
		, _pressureSensorFrequency_Hz()
		, _projectInfos()
	{
	}

	void ConfigDatabase::clear()
	{
		this->_bmiSensorFrequency_Hz.reset();
		this->_canObject.reset();
		this->_debugObject.clear();
		this->_gpsObject.clear();
		this->_linObject.reset();
		this->_pressureSensorFrequency_Hz.reset();
		this->_projectInfos.clear();

	}

	bool ConfigDatabase::hasValue() const
	{
		return this->_debugObject.hasValue() &&
			this->_gpsObject.hasValue() &&
			this->_projectInfos.hasValue();
	}

	void ConfigDebugObject::clear()
	{
		this->_frequency_Hz = 0.0;
		this->_vinIncluded = false;
	}

	bool ConfigDebugObject::hasValue() const
	{
		return this->_frequency_Hz > 0.0;
	}

	void ConfigGpsObject::clear()
	{
		this->_frequency_Hz = 0.0;
	}

	bool ConfigGpsObject::hasValue() const
	{
		return this->_frequency_Hz > 0.0;
	}

	ConfigLinObject::ConfigLinObject()
		: _busses()
		, _selectionTable()
	{
	}

	void ConfigLinObject::clear()
	{
		this->_busses.clear();
		this->_selectionTable.clear();
	}

	ConfigProjectInfos::ConfigProjectInfos()
		: _customer()
		, _firmwareVersion()
		, _fleetManagementRelease()
		, _generation(0)
		, _projectName()
		, _systemName()
		, _systemVersion()
	{
	}

	void ConfigProjectInfos::clear()
	{
		this->_customer.clear();
		this->_firmwareVersion = Version();
		this->_fleetManagementRelease.clear();
		this->_generation = 0;
		this->_projectName.clear();
		this->_systemName.clear();
		this->_systemVersion = Version();
	}

	string ConfigProjectInfos::generationToString() const
	{
		return "Gen" + to_string(this->_generation);
	}

	bool ConfigProjectInfos::hasValue() const
	{
		return this->_customer.size() > 0 &&
			this->_firmwareVersion != Version() &&
			this->_fleetManagementRelease.size() > 0 &&
			this->_generation > 0 &&
			this->_projectName.size() > 0 &&
			this->_systemName.size() > 0 &&
			this->_systemVersion != Version();
	}

	string ConfigProjectInfos::systemNameWithGeneration() const
	{
		return this->_systemName + this->generationToString();
	}

	string ConfigProjectInfos::traceFileName() const
	{
		return this->systemNameWithGeneration() + "Trace";
	}
}
