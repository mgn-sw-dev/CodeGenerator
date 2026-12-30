#include <CodeGenerator/Core/System/SystemConstants.h>
#include <CodeGenerator/Core/System/SystemLogger.h>

using namespace CodeGenerator::Core::Log;
using namespace std;

namespace CodeGenerator::Core::System
{
	SystemLogger::SystemLogger()
		: _logHandler(nullptr)
	{
	}

	string SystemLogger::canToString(const GeneratorSystem & system)
	{
		string result = "\n\t- Can busses: " + to_string(system._canBusses.size());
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
			result += "\n\t\t- " + bus.hardwareName() + " " + bus._name + ": " + to_string(bus._messages.size()) + " messages ("
				+ to_string(multiplexedCount) + " multiplexed), " + to_string(signalCount) + " signals";
		}
		result += "\n\t- Can intervals: " + to_string(system._canIntervals.size());
		for (const CanTraceInterval & interval : system._canIntervals)
		{
			result += interval.intervalStringForLog(system);
		}
		return result;
	}

	string SystemLogger::dataRateToString(double min_bytePerSecond, double max_bytePerSecond)
	{
		const double max_megabitPerSecond = max_bytePerSecond * SystemConstants::BitsPerByte / SystemLogger::BitsPerMegabit;
		const double min_megabitPerSecond = min_bytePerSecond * SystemConstants::BitsPerByte / SystemLogger::BitsPerMegabit;
		return LogHandler::rangeToString(LogHandler::doubleToString(min_megabitPerSecond, SystemLogger::DataRatePrecision),
			LogHandler::doubleToString(max_megabitPerSecond, SystemLogger::DataRatePrecision)) + " MBit/s";
	}

	string SystemLogger::gpsSourcesToString(const GeneratorSystem & system)
	{
		string result = "\n\t- Gps sources:";
		for (const GpsSource & gpsSource : system._gpsSources)
		{
			result += " " + gpsSource._name + " (" + to_string(gpsSource._id) + ")";
		}
		return result;
	}

	string SystemLogger::interfacesToString(const GeneratorSystem & system)
	{
		string result;
		if (system.hasCan())
		{
			result += SystemLogger::canToString(system);
		}
		if (system.hasLin())
		{
			result += SystemLogger::linToString(system);
		}
		if (system.hasXcp())
		{
			result += SystemLogger::xcpToString(system);
		}
		return result;
	}

	string SystemLogger::linToString(const GeneratorSystem & system)
	{
		string result = "\n\t- Lin busses: " + to_string(system._linBusses.size());
		for (const LinBus & bus : system._linBusses)
		{
			size_t signalCount = 0;
			for (const LinFrame & frame : bus._frames)
			{
				signalCount += frame._signals.size();
			}
			result += "\n\t\t- " + bus.hardwareName() + " " + bus._name + ": " + to_string(bus._baudRate) + " Bd, "
				+ to_string(bus._frames.size()) + " frames, " + to_string(signalCount) + " signals";
		}
		result += "\n\t- Lin intervals: " + to_string(system._linIntervals.size());
		for (const LinTraceInterval & interval : system._linIntervals)
		{
			result += interval.intervalStringForLog(system);
		}
		return result;
	}

	void SystemLogger::logInfo(const string & message) const
	{
		if (this->_logHandler != nullptr)
		{
			this->_logHandler->logInfo(message);
		}
	}

	void SystemLogger::logStandardTraceSummary(const GeneratorSystem & system) const
	{
		if (system._standardTrace.has_value())
		{
			using TimeWindow = SystemConstants::StandardTraceTimeWindow;
			const StandardTraceSetup & standardTrace = *system._standardTrace;
			const double bytePerSecond = static_cast<double>(standardTrace.expectedFileSizePerSecond_byte());
			const uint64_t prefetchSize_byte = standardTrace.expectedPrefetchSize_byte();
			const uint64_t recordSize_byte = standardTrace.expectedRecordSize_byte();
			const uint64_t totalSize_byte = prefetchSize_byte + recordSize_byte;
			this->logInfo("Standard trace summary (expected per trigger, without compression):"
				"\n\t- Size per second: " + SystemLogger::sizePerSecondToString(bytePerSecond, bytePerSecond)
				+ "\n\t- Data rate: " + SystemLogger::dataRateToString(bytePerSecond, bytePerSecond)
				+ "\n\t- Prefetch size (" + to_string(standardTrace._prefetchTime_s) + " s): " + SystemLogger::sizeToString(prefetchSize_byte)
				+ "\n\t- Record size (" + to_string(standardTrace._recordTime_s) + " s): " + SystemLogger::sizeToString(recordSize_byte)
				+ "\n\t- Total size: " + SystemLogger::sizeToString(totalSize_byte)
				+ "\n\t- Maximum size with extensions (" + to_string(TimeWindow::ExtensionCountMax) + " x "
				+ to_string(TimeWindow::ExtensionTime_s) + " s): "
				+ SystemLogger::sizeToString(totalSize_byte + standardTrace.expectedExtensionSize_byte()));
		}
	}

	void SystemLogger::logSystem(const GeneratorSystem & system) const
	{
		string systemLog = "System built: " + system._projectInfo._systemName + " " + system._projectInfo._systemVersion.toString();
		systemLog += system._debugInterval.intervalStringForLog(system);
		systemLog += system._gpsInterval.intervalStringForLog(system);
		systemLog += SystemLogger::gpsSourcesToString(system);
		systemLog += SystemLogger::interfacesToString(system);
		systemLog += SystemLogger::optionalIntervalsToString(system);
		systemLog += SystemLogger::standardTraceToString(system);
		systemLog += SystemLogger::voiceToCanToString(system);

		this->logInfo(systemLog);
	}

	void SystemLogger::logTraceFileSummary(const GeneratorSystem & system) const
	{
		double max_bytePerSecond = 0.0;
		double min_bytePerSecond = 0.0;
		const vector<const TraceFileInterval *> intervals = system.traceFileIntervals();
		for (const TraceFileInterval * interval : intervals)
		{
			const TraceIntervalSize size = interval->calculateTraceFileSize(system);
			max_bytePerSecond += size._max_byte * interval->_frequency_Hz;
			min_bytePerSecond += size._min_byte * interval->_frequency_Hz;
		}
		this->logInfo("Trace file summary (without compression):"
			"\n\t- Intervals: " + to_string(intervals.size())
			+ "\n\t- Size per second: " + SystemLogger::sizePerSecondToString(min_bytePerSecond, max_bytePerSecond)
			+ "\n\t- Data rate: " + SystemLogger::dataRateToString(min_bytePerSecond, max_bytePerSecond));
	}

	void SystemLogger::logTriggerSummary(const GeneratorSystem & system) const
	{
		if (system._standardTrace.has_value())
		{
			const StandardTraceSetup & standardTrace = *system._standardTrace;
			string message = "Trigger summary (maximum json size per trigger, without compression):";
			for (size_t index = 0; index < standardTrace._triggers.size(); index++)
			{
				const Config::Trigger & trigger = standardTrace._triggers[index];
				message += "\n\t- Trigger " + to_string(index + 1) + " " + trigger.getTriggerTypeAsString();
				if (!trigger._bus.empty())
				{
					message += " on " + trigger._bus;
				}
				message += ": " + to_string(standardTrace.maxTriggerSize_byte(index)) + " bytes ("
					+ to_string(trigger._signals.size()) + " can signals, "
					+ to_string(SystemConstants::TriggerJson::GpsSignalCount) + " gps signals)";
			}
			this->logInfo(message);
		}
	}

	void SystemLogger::logVoiceToCanSummary(const GeneratorSystem & system) const
	{
		if (system._voiceToCan.has_value())
		{
			const VoiceToCanSetup & voiceToCan = *system._voiceToCan;
			const double bytePerSecond = static_cast<double>(voiceToCan.expectedFileSizePerSecond_byte());
			this->logInfo("VoiceToCan summary (expected per recording, without compression):"
				"\n\t- Samples: " + to_string(voiceToCan.expectedSampleCount())
				+ "\n\t- Size per second: " + SystemLogger::sizePerSecondToString(bytePerSecond, bytePerSecond)
				+ "\n\t- Data rate: " + SystemLogger::dataRateToString(bytePerSecond, bytePerSecond)
				+ "\n\t- Total size (" + to_string(SystemConstants::VoiceToCanRecording::Time_s) + " s): "
				+ SystemLogger::sizeToString(voiceToCan.expectedFileSize_byte()));
		}
	}

	string SystemLogger::optionalIntervalsToString(const GeneratorSystem & system)
	{
		string result;
		if (system.hasCanBusLoad())
		{
			result += system._canBusLoadInterval->intervalStringForLog(system);
		}
		if (system.hasDm1())
		{
			result += system._dm1Interval->intervalStringForLog(system);
		}
		if (system.hasBmiSensor())
		{
			result += system._bmiSensor->_interval.intervalStringForLog(system)
				+ system._bmiSensor->_temperatureInterval.intervalStringForLog(system);
		}
		if (system.hasPressureSensor())
		{
			result += system._pressureSensor->_interval.intervalStringForLog(system);
		}
		return result;
	}

	void SystemLogger::setLogHandler(LogHandler * logHandler)
	{
		this->_logHandler = logHandler;
	}

	string SystemLogger::sizePerSecondToString(double min_bytePerSecond, double max_bytePerSecond)
	{
		string result;
		if (min_bytePerSecond > SystemLogger::BytesPerKibibyte && max_bytePerSecond > SystemLogger::BytesPerKibibyte)
		{
			result = LogHandler::rangeToString(LogHandler::doubleToString(min_bytePerSecond / SystemLogger::BytesPerKibibyte),
				LogHandler::doubleToString(max_bytePerSecond / SystemLogger::BytesPerKibibyte)) + " KiB/s";
		}
		else
		{
			result = LogHandler::rangeToString(LogHandler::doubleToString(min_bytePerSecond),
				LogHandler::doubleToString(max_bytePerSecond)) + " bytes/s";
		}
		return result;
	}

	string SystemLogger::sizeToString(uint64_t size_byte)
	{
		string result;
		if (size_byte < SystemLogger::BytesPerMebibyte)
		{
			result = LogHandler::doubleToString(size_byte / SystemLogger::BytesPerKibibyte) + " KiB";
		}
		else
		{
			result = LogHandler::doubleToString(size_byte / SystemLogger::BytesPerMebibyte) + " MiB";
		}
		return result;
	}

	string SystemLogger::standardTraceToString(const GeneratorSystem & system)
	{
		string result;
		if (system.hasStandardTrace())
		{
			const StandardTraceSetup & standardTrace = *system._standardTrace;
			result += "\n\t- Standard trace " + standardTrace._version.toString() + ": id " + to_string(standardTrace._interval._id)
				+ ", " + LogHandler::doubleToString(standardTrace._interval._frequency_Hz) + " Hz, prefetch "
				+ to_string(standardTrace._prefetchTime_s) + " s, record " + to_string(standardTrace._recordTime_s) + " s, "
				+ to_string(standardTrace._triggers.size()) + " triggers";
			for (const StandardTraceBus & bus : standardTrace._busses)
			{
				result += "\n\t\t- " + system._canBusses.at(bus._busIndex)._name + ": "
					+ to_string(bus._expectedMessagesPerSecond) + " messages/s, "
					+ to_string(bus._expectedDataPerSecond_byte) + " bytes/s expected";
			}
			result += "\n\t\t- Shared buffer: " + to_string(standardTrace.sharedCapacity()) + " entries, "
				+ to_string(standardTrace.sharedSize_byte()) + " bytes"
				+ "\n\t\t- Core 0 buffer: " + to_string(standardTrace.core0BufferSize_byte()) + " bytes";
		}
		return result;
	}

	string SystemLogger::voiceToCanToString(const GeneratorSystem & system)
	{
		string result;
		if (system.hasVoiceToCan())
		{
			const VoiceToCanSetup & voiceToCan = *system._voiceToCan;
			result += "\n\t- VoiceToCan V" + to_string(static_cast<uint32_t>(voiceToCan._variant)) + " "
				+ voiceToCan._version.toString() + " on " + system._canBusses.at(voiceToCan._busIndex)._name
				+ ": id " + to_string(voiceToCan._interval._id) + ", "
				+ LogHandler::doubleToString(voiceToCan._interval._sampleRate_Hz) + " Hz";
		}
		return result;
	}

	string SystemLogger::xcpToString(const GeneratorSystem & system)
	{
		string result = "\n\t- Xcp busses: " + to_string(system._xcpBusses.size());
		for (const XcpBus & bus : system._xcpBusses)
		{
			size_t odtCount = 0;
			for (const XcpPollList & pollList : bus._pollLists)
			{
				odtCount += pollList._odts.size();
			}
			result += "\n\t\t- " + bus.hardwareName() + " " + bus._name + ": " + to_string(bus._baudRate) + " Bd, "
				+ to_string(bus._pollLists.size()) + " poll lists, " + to_string(bus._signals.size()) + " signals, "
				+ to_string(odtCount) + " odts";
		}
		result += "\n\t- Xcp intervals: " + to_string(system._xcpIntervals.size());
		for (const XcpTraceInterval & interval : system._xcpIntervals)
		{
			result += interval.intervalStringForLog(system);
		}
		return result;
	}
}
