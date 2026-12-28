#include <OptiScan/Core/Database/VmmSignalCheck.h>
#include <OptiScan/Core/System/SystemBuilderCan.h>
#include <OptiScan/Core/System/SystemBuilderStandardTrace.h>
#include <OptiScan/Core/System/SystemConstants.h>
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <stdexcept>
#include <variant>

using namespace OptiScan::Core::Config;
using namespace OptiScan::Core::Database;
using namespace OptiScan::Parser::Dbc;
using namespace std;

namespace OptiScan::Core::System
{
	SystemBuilderStandardTrace::SystemBuilderStandardTrace()
		: SystemBuilderBase()
	{
	}

	void SystemBuilderStandardTrace::build(const ConfigDatabase & configDatabase, const vector<CanDatabase> & canDatabases,
		GeneratorSystem & system) const
	{
		system._standardTrace.reset();
		if (configDatabase._canObject.has_value() && configDatabase._canObject->_standardTrace.has_value())
		{
			const vector<CanBusObject> & canBusses = configDatabase._canObject->_busses;
			const StandardTrace & config = *configDatabase._canObject->_standardTrace;

			StandardTraceSetup setup;
			setup._interval._frequency_Hz = SystemConstants::StandardTraceIntervalFrequency;
			setup._prefetchTime_s = config._prefetchTime_s;
			setup._recordTime_s = config._recordTime_s;
			setup._triggers = config._triggers;
			setup._version = config._version;
			set<string> busNames;
			for (const string & busName : config._busses)
			{
				const CanBusObject * canBus = SystemBuilderStandardTrace::findDbcBus(canBusses, busName);
				if (canBus == nullptr)
				{
					throw runtime_error("SystemBuilderStandardTrace::build: " + busName
						+ " is no can bus of type Standard or Fd in the config");
				}
				if (!busNames.insert(busName).second)
				{
					throw runtime_error("SystemBuilderStandardTrace::build: " + busName + " is listed more than once");
				}
				StandardTraceBus bus;
				bus._busIndex = SystemBuilderCan::findBusIndex(system._canBusses, busName);
				bus._expectedMessagesPerSecond = SystemBuilderStandardTrace::expectedMessagesPerSecond(*canBus, canDatabases);
				if (bus._expectedMessagesPerSecond == 0)
				{
					this->logWarning("Standard trace: no message of " + busName + " has a cycle time");
				}
				setup._busses.push_back(bus);
			}
			SystemBuilderStandardTrace::checkTriggers(setup._triggers, canBusses, canDatabases);
			this->checkMemory(setup);
			system._standardTrace = setup;
		}
	}

	void SystemBuilderStandardTrace::checkMemory(const StandardTraceSetup & standardTrace) const
	{
		using Memory = SystemConstants::StandardTraceMemory;
		if (standardTrace.sharedSize_byte() > Memory::SharedRamSizeMax_byte)
		{
			throw runtime_error("SystemBuilderStandardTrace::checkMemory: the standard trace needs "
				+ to_string(standardTrace.sharedSize_byte()) + " bytes of shared lmu ram, but the maximum is "
				+ to_string(Memory::SharedRamSizeMax_byte) + " bytes");
		}
		this->logInfo("SystemBuilderStandardTrace::checkMemory: StandardTrace needs "
			+ to_string(standardTrace.core0BufferSize_byte()) +  " Bytes as Core 0 Buffer Size. Please Check!");
	}

	void SystemBuilderStandardTrace::checkTriggers(const vector<Trigger> & triggers, const vector<CanBusObject> & canBusses,
		const vector<CanDatabase> & canDatabases)
	{
		string problems;
		for (size_t index = 0; index < triggers.size(); index++)
		{
			const string location = "\n\t- Trigger " + to_string(index + 1) + ": ";
			// The trigger of the VoiceToCan button has no bus.
			if (!triggers[index]._bus.empty()
				&& SystemBuilderStandardTrace::findDbcBus(canBusses, triggers[index]._bus) == nullptr)
			{
				problems += location + triggers[index]._bus + " is no can bus of type Standard or Fd in the config";
			}
			for (const CanTriggerSignal & signal : triggers[index]._signals)
			{
				const string problem = SystemBuilderStandardTrace::checkTriggerSignal(signal, canBusses, canDatabases);
				if (!problem.empty())
				{
					problems += location + "signal " + signal._signalName + ": " + problem;
				}
			}
		}
		if (!problems.empty())
		{
			throw runtime_error("SystemBuilderStandardTrace::checkTriggers: invalid triggers of the standard trace:" + problems);
		}
	}

	string SystemBuilderStandardTrace::checkTriggerSignal(const CanTriggerSignal & signal, const vector<CanBusObject> & canBusses,
		const vector<CanDatabase> & canDatabases)
	{
		string result;
		const CanBusObject * canBus = SystemBuilderStandardTrace::findDbcBus(canBusses, signal._bus);
		const CanDatabase * canDatabase = VmmSignalCheck::findDatabase(canDatabases, signal._dbcName);
		if (canBus == nullptr)
		{
			result = signal._bus + " is no can bus of type Standard or Fd in the config";
		}
		else if (canDatabase == nullptr
			|| find(canBus->_dbcNames.cbegin(), canBus->_dbcNames.cend(), signal._dbcName) == canBus->_dbcNames.cend())
		{
			result = "dbc " + signal._dbcName + " is not assigned to " + signal._bus;
		}
		else
		{
			const vector<DbcMessage> & messages = canDatabase->_dbcDatabase._messages;
			const auto message = find_if(messages.cbegin(), messages.cend(), [&signal](const DbcMessage & candidate)
			{
				return (signal._messageId.has_value() && candidate.extendedCanId() == *signal._messageId)
					|| (signal._messageName.has_value() && candidate._name == *signal._messageName);
			});
			if (message == messages.cend())
			{
				result = "message not found in " + signal._dbcName;
			}
			else if (VmmSignalCheck::findSignal(*message, signal._signalName) == nullptr)
			{
				result = "not found in message " + message->_name + " (" + signal._dbcName + ")";
			}
		}
		return result;
	}

	double SystemBuilderStandardTrace::cycleTime_ms(const DbcAttributeValue & value)
	{
		double result = 0.0;
		if (holds_alternative<uint32_t>(value))
		{
			result = get<uint32_t>(value);
		}
		else if (holds_alternative<int32_t>(value))
		{
			result = get<int32_t>(value);
		}
		else if (holds_alternative<double>(value))
		{
			result = get<double>(value);
		}
		return result;
	}

	uint32_t SystemBuilderStandardTrace::expectedMessagesPerSecond(const CanBusObject & canBus, const vector<CanDatabase> & canDatabases)
	{
		// Message id -> shortest cycle time
		map<uint32_t, double> cycleTimes_ms;
		for (const string & dbcName : canBus._dbcNames)
		{
			const CanDatabase * canDatabase = VmmSignalCheck::findDatabase(canDatabases, dbcName);
			if (canDatabase == nullptr)
			{
				throw runtime_error("SystemBuilderStandardTrace::expectedMessagesPerSecond: dbc " + dbcName + " of "
					+ canBus._name + " is not loaded");
			}
			set<uint32_t> messageIds;
			for (const DbcMessage & message : canDatabase->_dbcDatabase._messages)
			{
				messageIds.insert(message._id);
			}
			for (const DbcAttributeMessage & attribute : canDatabase->_dbcDatabase._attributeMessages)
			{
				const double messageCycleTime_ms = SystemBuilderStandardTrace::cycleTime_ms(attribute._value);
				if (attribute._name == "GenMsgCycleTime" && messageCycleTime_ms > 0.0
					&& messageIds.count(attribute._messageId) > 0)
				{
					const auto cycleTime = cycleTimes_ms.emplace(attribute._messageId, messageCycleTime_ms).first;
					cycleTime->second = min(cycleTime->second, messageCycleTime_ms);
				}
			}
		}
		double messagesPerSecond = 0.0;
		for (const auto & [messageId, messageCycleTime_ms] : cycleTimes_ms)
		{
			messagesPerSecond += 1000.0 / messageCycleTime_ms;
		}
		return static_cast<uint32_t>(ceil(messagesPerSecond));
	}

	const CanBusObject * SystemBuilderStandardTrace::findDbcBus(const vector<CanBusObject> & canBusses, const string & busName)
	{
		const CanBusObject * result = nullptr;
		const auto canBus = find_if(canBusses.cbegin(), canBusses.cend(), [&busName](const CanBusObject & candidate)
		{
			return candidate._name == busName
				&& (candidate._type == CanBusType::Standard || candidate._type == CanBusType::Fd);
		});
		if (canBus != canBusses.cend())
		{
			result = &(*canBus);
		}
		return result;
	}
}
