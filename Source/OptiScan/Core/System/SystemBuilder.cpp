#include <OptiScan/Core/System/SystemBuilder.h>
#include <OptiScan/Core/System/SystemConstants.h>
#include <algorithm>
#include <cctype>
#include <map>
#include <set>
#include <stdexcept>

using namespace OptiScan::Core::Config;
using namespace OptiScan::Core::Database;
using namespace std;

namespace OptiScan::Core::System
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
		this->logSummary();
	}

	void SystemBuilder::buildGeneral(const ConfigDatabase & configDatabase)
	{
		this->_system._projectInfo = configDatabase._projectInfos;
		this->_system._debugInterval._frequency_Hz = configDatabase._debugObject._frequency_Hz;
		this->_system._debugInterval._vinIncluded = configDatabase._debugObject._vinIncluded;
		this->_system._gpsInterval._frequency_Hz = configDatabase._gpsObject._frequency_Hz;
		if (configDatabase._canObject.has_value())
		{
			this->_system._hasCanBusLoadInterval = configDatabase._canObject->_canBusLoadIncluded;
			this->_system._canBusLoadInterval._frequency_Hz = SystemConstants::CanBusLoadIntervalFrequency_Hz;
			this->_system._hasDm1Interval = configDatabase._canObject->_dm1Included;
			this->_system._dm1Interval._frequency_Hz = SystemConstants::Dm1IntervalFrequency_Hz;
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

	string SystemBuilder::gpsSourcesToString(const vector<GpsSource> & gpsSources)
	{
		string result;
		for (const GpsSource & gpsSource : gpsSources)
		{
			result += " " + gpsSource._name + " (" + to_string(gpsSource._id) + ")";
		}
		return result;
	}

	string SystemBuilder::intervalToString(const TraceFileInterval & interval, const string & linePrefix) const
	{
		const TraceIntervalSize size = interval.calculateSize(this->_system);
		const TraceIntervalSize traceFileSize = interval.calculateTraceFileSize(this->_system);
		double const minTraceFileSize_bps = traceFileSize._min_byte * interval._frequency_Hz;
		double const maxTraceFileSize_bps = traceFileSize._max_byte * interval._frequency_Hz;

		return linePrefix + "Id: " + interval.getIdAsString()
			+ linePrefix + "Frequency: " + interval.getFrequencyAsString() + " Hz"
			+ linePrefix + "Interval size: "
			+ SystemBuilder::rangeToString(to_string(size._min_byte), to_string(size._max_byte)) + " bytes"
			+ linePrefix + "Size in trace file: "
			+ SystemBuilder::rangeToString(to_string(traceFileSize._min_byte), to_string(traceFileSize._max_byte)) + " bytes ("
			+ SystemBuilder::rangeToString(LogHandler::doubleToString(minTraceFileSize_bps),
				LogHandler::doubleToString(maxTraceFileSize_bps)) + " bytes/s)";
	}

	void SystemBuilder::logSummary() const
	{
		const GeneratorSystem & system = this->_system;
		string message = "System built: " + system._projectInfo._systemName + " " + system._projectInfo._systemVersion.toString()
			+ "\n\t- Debug interval:"
				+ "\n\t\t- Include VIN: " + LogHandler::boolToString(system._debugInterval._vinIncluded)
				+ this->intervalToString(system._debugInterval)
			+ "\n\t- Gps interval:" + this->intervalToString(system._gpsInterval)
			+ "\n\t- Gps sources:" + SystemBuilder::gpsSourcesToString(system._gpsSources)
			+ "\n\t- Can busses: " + to_string(system._canBusses.size());
		for (const CanBus & bus : system._canBusses)
		{
			size_t signalCount = 0;
			size_t multiplexedCount = 0;
			for (const CanMessage & message : bus._messages)
			{
				signalCount += message._signals.size();
				if (message._multiplexorIndex.has_value())
				{
					multiplexedCount++;
				}
			}
			message += "\n\t\t- " + bus.hardwareName() + " " + bus._name + ": " + to_string(bus._messages.size()) + " messages ("
				+ to_string(multiplexedCount) + " multiplexed), " + to_string(signalCount) + " signals";
		}
		message += "\n\t- Can intervals: " + to_string(system._canIntervals.size());
		for (const CanTraceInterval & interval : system._canIntervals)
		{
			message += "\n\t\t- id " + to_string(interval._id) + ": " + LogHandler::doubleToString(interval._frequency_Hz)
				+ " Hz, " + to_string(interval._signals.size()) + " signals";
		}
		message += "\n\t- Lin busses: " + to_string(system._linBusses.size());
		for (const LinBus & bus : system._linBusses)
		{
			size_t signalCount = 0;
			for (const LinFrame & frame : bus._frames)
			{
				signalCount += frame._signals.size();
			}
			message += "\n\t\t- " + bus.hardwareName() + " " + bus._name + ": " + to_string(bus._baudRate) + " Bd, "
				+ to_string(bus._frames.size()) + " frames, " + to_string(signalCount) + " signals";
		}
		message += "\n\t- Lin intervals: " + to_string(system._linIntervals.size());
		for (const LinTraceInterval & interval : system._linIntervals)
		{
			message += "\n\t\t- Lin interval:"
				"\n\t\t\t- Signals: " + to_string(interval._signals.size())
				+ this->intervalToString(interval, "\n\t\t\t- ");
		}
		message += "\n\t- Xcp busses: " + to_string(system._xcpBusses.size());
		for (const XcpBus & bus : system._xcpBusses)
		{
			size_t odtCount = 0;
			for (const XcpPollList & pollList : bus._pollLists)
			{
				odtCount += pollList._odts.size();
			}
			message += "\n\t\t- " + bus.hardwareName() + " " + bus._name + ": " + to_string(bus._baudRate) + " Bd, "
				+ to_string(bus._pollLists.size()) + " poll lists, " + to_string(bus._signals.size()) + " signals, "
				+ to_string(odtCount) + " odts";
		}
		message += "\n\t- Xcp intervals: " + to_string(system._xcpIntervals.size());
		for (const XcpTraceInterval & interval : system._xcpIntervals)
		{
			message += "\n\t\t- Xcp interval:"
				"\n\t\t\t- Signals: " + to_string(interval.signalCount(system))
				+ "\n\t\t\t- Odts: " + to_string(interval._odts.size())
				+ this->intervalToString(interval, "\n\t\t\t- ");
		}
		if (system._hasCanBusLoadInterval)
		{
			message += "\n\t- Can bus load interval:" + this->intervalToString(system._canBusLoadInterval);
		}
		if (system._hasDm1Interval)
		{
			message += "\n\t- Dm1 interval:" + this->intervalToString(system._dm1Interval);
		}
		if (system._bmiSensor.has_value())
		{
			message += "\n\t- Bmi interval:"
				"\n\t\t- Sample frequency: " + system._bmiSensor->_interval.getSampleFrequencyAsString() + " Hz"
				+ this->intervalToString(system._bmiSensor->_interval)
				+ "\n\t- Bmi temperature interval:" + this->intervalToString(system._bmiSensor->_temperatureInterval);
		}
		if (system._pressureSensor.has_value())
		{
			message += "\n\t- Pressure interval:" + this->intervalToString(system._pressureSensor->_interval);
		}
		if (system._standardTrace.has_value())
		{
			const StandardTraceSetup & standardTrace = *system._standardTrace;
			message += "\n\t- Standard trace " + standardTrace._version.toString() + ": id " + to_string(standardTrace._interval._id)
				+ ", " + LogHandler::doubleToString(standardTrace._interval._frequency_Hz) + " Hz, prefetch "
				+ to_string(standardTrace._prefetchTime_s) + " s, record " + to_string(standardTrace._recordTime_s) + " s, "
				+ to_string(standardTrace._triggers.size()) + " triggers";
			for (const StandardTraceBus & bus : standardTrace._busses)
			{
				message += "\n\t\t- " + system._canBusses.at(bus._busIndex)._name + ": "
					+ to_string(bus._expectedMessagesPerSecond) + " messages/s expected";
			}
			message += "\n\t\t- Shared buffer: " + to_string(standardTrace.sharedCapacity()) + " entries, "
				+ to_string(standardTrace.sharedSize_byte()) + " bytes"
				+ "\n\t\t- Core 0 buffer: " + to_string(standardTrace.core0BufferSize_byte()) + " bytes";
		}
		if (system._voiceToCan.has_value())
		{
			const VoiceToCanSetup & voiceToCan = *system._voiceToCan;
			message += "\n\t- VoiceToCan V" + to_string(static_cast<uint32_t>(voiceToCan._variant)) + " "
				+ voiceToCan._version.toString() + " on " + system._canBusses.at(voiceToCan._busIndex)._name
				+ ": id " + to_string(voiceToCan._interval._id) + ", "
				+ LogHandler::doubleToString(voiceToCan._interval._sampleRate_Hz) + " Hz";
		}
		this->logInfo(message);
	}

	void SystemBuilder::logTraceFileSummary() const
	{
		double max_bytePerSecond = 0.0;
		double min_bytePerSecond = 0.0;
		const vector<const TraceFileInterval *> intervals = this->_system.traceFileIntervals();
		for (const TraceFileInterval * interval : intervals)
		{
			const TraceIntervalSize size = interval->calculateTraceFileSize(this->_system);
			max_bytePerSecond += size._max_byte * interval->_frequency_Hz;
			min_bytePerSecond += size._min_byte * interval->_frequency_Hz;
		}
		string logString = "Trace file summary (without compression):"
								"\n\t- Intervals: " + to_string(intervals.size()) +
								"\n\t- Size per second: ";
		if (min_bytePerSecond > 1024 && max_bytePerSecond > 1024)
		{
			logString += SystemBuilder::rangeToString(LogHandler::doubleToString(min_bytePerSecond/1024.0),
				LogHandler::doubleToString(max_bytePerSecond/1024.0)) + " KiB/s";
		}
		else
		{
			logString += SystemBuilder::rangeToString(LogHandler::doubleToString(min_bytePerSecond),
				LogHandler::doubleToString(max_bytePerSecond)) + " bytes/s";
		}
		// ToDo: remove the intervals from the message as soon as their size is calculated
		logString +=  "\n\t- Not included yet: Can intervals";
		this->logInfo(logString);
	}

	string SystemBuilder::rangeToString(const string & min, const string & max)
	{
		string result = max;
		if (min != max)
		{
			result = min + " - " + max;
		}
		return result;
	}
}
