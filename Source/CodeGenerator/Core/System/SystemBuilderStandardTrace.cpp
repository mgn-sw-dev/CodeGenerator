#include <CodeGenerator/Core/Database/VmmSignalCheck.h>
#include <CodeGenerator/Core/System/SystemBuilderCan.h>
#include <CodeGenerator/Core/System/SystemBuilderStandardTrace.h>
#include <CodeGenerator/Core/System/SystemConstants.h>
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <stdexcept>
#include <variant>

using namespace CodeGenerator::Core::Config;
using namespace CodeGenerator::Core::Database;
using namespace VmmParser::Dbc;
using namespace std;

namespace CodeGenerator::Core::System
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
				SystemBuilderStandardTrace::setExpectedLoad(bus, *canBus, canDatabases);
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

	void SystemBuilderStandardTrace::setExpectedLoad(StandardTraceBus & bus, const CanBusObject & canBus,
		const vector<CanDatabase> & canDatabases)
	{
		// Message id -> shortest cycle time and largest size
		map<uint32_t, CyclicMessage> cyclicMessages;
		for (const string & dbcName : canBus._dbcNames)
		{
			const CanDatabase * canDatabase = VmmSignalCheck::findDatabase(canDatabases, dbcName);
			if (canDatabase == nullptr)
			{
				throw runtime_error("SystemBuilderStandardTrace::setExpectedLoad: dbc " + dbcName + " of "
					+ canBus._name + " is not loaded");
			}
			// Message id -> size
			map<uint32_t, uint32_t> messageSizes_byte;
			for (const DbcMessage & message : canDatabase->_dbcDatabase._messages)
			{
				messageSizes_byte.emplace(message._id, message._size_byte);
			}
			for (const DbcAttributeMessage & attribute : canDatabase->_dbcDatabase._attributeMessages)
			{
				const double messageCycleTime_ms = SystemBuilderStandardTrace::cycleTime_ms(attribute._value);
				const auto messageSize = messageSizes_byte.find(attribute._messageId);
				if (attribute._name == "GenMsgCycleTime" && messageCycleTime_ms > 0.0 && messageSize != messageSizes_byte.end())
				{
					const CyclicMessage newMessage = { messageCycleTime_ms, messageSize->second };
					CyclicMessage & cyclicMessage = cyclicMessages.emplace(attribute._messageId, newMessage).first->second;
					cyclicMessage._cycleTime_ms = min(cyclicMessage._cycleTime_ms, newMessage._cycleTime_ms);
					cyclicMessage._size_byte = max(cyclicMessage._size_byte, newMessage._size_byte);
				}
			}
		}
		double dataPerSecond_byte = 0.0;
		double messagesPerSecond = 0.0;
		for (const auto & [messageId, cyclicMessage] : cyclicMessages)
		{
			const double messageFrequency_Hz = 1000.0 / cyclicMessage._cycleTime_ms;
			dataPerSecond_byte += messageFrequency_Hz * cyclicMessage._size_byte;
			messagesPerSecond += messageFrequency_Hz;
		}
		bus._expectedDataPerSecond_byte = static_cast<uint32_t>(ceil(dataPerSecond_byte));
		bus._expectedMessagesPerSecond = static_cast<uint32_t>(ceil(messagesPerSecond));
	}
}
