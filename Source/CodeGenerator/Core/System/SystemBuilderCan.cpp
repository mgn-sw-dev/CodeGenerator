#include <CodeGenerator/Core/Database/VmmSignalCheck.h>
#include <CodeGenerator/Core/System/SystemBuilderCan.h>
#include <CodeGenerator/Core/System/SystemConstants.h>
#include <algorithm>
#include <stdexcept>
#include <tuple>

using namespace CodeGenerator::Core::Config;
using namespace CodeGenerator::Core::Database;
using namespace CodeGenerator::Core::Log;
using namespace VmmParser::Dbc;
using namespace std;

namespace CodeGenerator::Core::System
{
	SystemBuilderCan::SystemBuilderCan()
		: SystemBuilderBase()
		, _intervalSignals()
		, _messageDatabases()
		, _multiplexorNames()
	{
	}

	void SystemBuilderCan::addMultiplexors(GeneratorSystem & system)
	{
		for (size_t busIndex = 0; busIndex < system._canBusses.size(); busIndex++)
		{
			CanBus & bus = system._canBusses[busIndex];
			for (CanMessage & message : bus._messages)
			{
				const bool isMultiplexed = any_of(message._signals.cbegin(), message._signals.cend(), [](const CanSignal & signal)
				{
					return signal._multiplexorSwitchValue.has_value();
				});
				if (isMultiplexed)
				{
					const MessageKey messageKey(busIndex, message._id, message._idIsExtended);
					const CanDatabase & canDatabase = *this->_messageDatabases.at(messageKey);
					const DbcMessage & dbcMessage = *VmmSignalCheck::findMessage(canDatabase, message._name);
					const DbcSignal * multiplexor = nullptr;
					for (auto it = dbcMessage._signals.cbegin(); multiplexor == nullptr && it != dbcMessage._signals.cend(); it++)
					{
						if (it->_multiplexorIndicators.testFlag(DbcMultiplexorIndicator::Multiplexor))
						{
							multiplexor = &(*it);
						}
					}
					const string location = bus._name + ": " + message._name + " (" + canDatabase._name + ")";
					if (multiplexor == nullptr)
					{
						throw runtime_error("SystemBuilderCan::addMultiplexors: " + location
							+ " has multiplexed signals, but no multiplexor");
					}
					if (multiplexor->_multiplexorIndicators.testFlag(DbcMultiplexorIndicator::MultiplexedSignal))
					{
						throw runtime_error("SystemBuilderCan::addMultiplexors: " + location + ": multiplexor "
							+ multiplexor->_name + " is multiplexed itself (extended multiplexing is not supported)");
					}
					if (multiplexor->_isSigned)
					{
						throw runtime_error("SystemBuilderCan::addMultiplexors: " + location + ": multiplexor "
							+ multiplexor->_name + " is signed");
					}
					// A multiplexor that is not selected is added without display name, it is in no interval.
					if (SystemBuilderCan::findSignalIndex(message, multiplexor->_name) == message._signals.size())
					{
						message._signals.push_back(SystemBuilderCan::createSignal(dbcMessage, *multiplexor,
							canDatabase._dbcDatabase, string()));
					}
					this->_multiplexorNames[messageKey] = multiplexor->_name;
				}
			}
		}
	}

	void SystemBuilderCan::addSelectedSignal(const SelectedSignal & selectedSignal, const vector<CanDatabase> & canDatabases,
		GeneratorSystem & system)
	{
		const size_t busIndex = SystemBuilderCan::findBusIndex(system._canBusses, selectedSignal._busName);
		CanBus & bus = system._canBusses[busIndex];
		const string location = bus._name + ": " + selectedSignal._frameName + ": " + selectedSignal._signalName
			+ " (" + selectedSignal._vmmName + ")";
		const CanDatabase * canDatabase = VmmSignalCheck::findDatabase(canDatabases, selectedSignal._vmmName);
		const DbcMessage * dbcMessage = nullptr;
		if (canDatabase != nullptr)
		{
			dbcMessage = VmmSignalCheck::findMessage(*canDatabase, selectedSignal._frameName);
		}
		const DbcSignal * dbcSignal = nullptr;
		if (dbcMessage != nullptr)
		{
			dbcSignal = VmmSignalCheck::findSignal(*dbcMessage, selectedSignal._signalName);
		}
		if (dbcSignal == nullptr)
		{
			throw runtime_error("SystemBuilderCan::addSelectedSignal: " + location + " not found");
		}

		// Signals of the same message id from different dbcs share one message, it is taken
		// from the dbc of the first signal.
		const uint32_t messageId = dbcMessage->extendedCanId();
		const bool messageIdIsExtended = dbcMessage->isExtendedCanId();
		const size_t messageIndex = SystemBuilderCan::findMessageIndex(bus, messageId, messageIdIsExtended);
		if (messageIndex == bus._messages.size())
		{
			bus._messages.push_back(SystemBuilderCan::createMessage(*dbcMessage, canDatabase->_dbcDatabase));
			this->_messageDatabases[MessageKey(busIndex, messageId, messageIdIsExtended)] = canDatabase;
		}
		CanMessage & message = bus._messages[messageIndex];
		if (SystemBuilderCan::findSignalIndex(message, selectedSignal._signalName) != message._signals.size())
		{
			throw runtime_error("SystemBuilderCan::addSelectedSignal: " + location + " is selected more than once");
		}
		message._signals.push_back(SystemBuilderCan::createSignal(*dbcMessage, *dbcSignal, canDatabase->_dbcDatabase,
			selectedSignal._displayName));

		IntervalSignal intervalSignal;
		intervalSignal._busIndex = busIndex;
		intervalSignal._frequency_Hz = selectedSignal._sampleFrequency_Hz;
		intervalSignal._messageId = messageId;
		intervalSignal._messageIdIsExtended = messageIdIsExtended;
		intervalSignal._signalName = selectedSignal._signalName;
		this->_intervalSignals.push_back(intervalSignal);
	}

	void SystemBuilderCan::build(const ConfigDatabase & configDatabase, const vector<CanDatabase> & canDatabases,
		const vector<SelectedSignal> & selectedSignals, GeneratorSystem & system)
	{
		this->_intervalSignals.clear();
		this->_messageDatabases.clear();
		this->_multiplexorNames.clear();
		system._canBusses = SystemBuilderCan::createBusses(configDatabase);
		system._canIntervals.clear();
		for (const SelectedSignal & selectedSignal : selectedSignals)
		{
			if (selectedSignal._signalType == SelectedSignalType::Can)
			{
				this->addSelectedSignal(selectedSignal, canDatabases, system);
			}
		}
		this->addMultiplexors(system);
		this->sortMessages(system);

		optional<double> frequencyMax_Hz;
		if (configDatabase._canObject.has_value())
		{
			frequencyMax_Hz = configDatabase._canObject->_frequencyMax_Hz;
		}
		this->buildIntervals(frequencyMax_Hz, system);
	}

	void SystemBuilderCan::buildIntervals(const optional<double> & frequencyMax_Hz, GeneratorSystem & system) const
	{
		size_t limitedCount = 0;
		for (const IntervalSignal & intervalSignal : this->_intervalSignals)
		{
			const CanBus & bus = system._canBusses[intervalSignal._busIndex];
			CanSignalRef signalRef;
			signalRef._busIndex = intervalSignal._busIndex;
			signalRef._messageIndex = SystemBuilderCan::findMessageIndex(bus, intervalSignal._messageId,
				intervalSignal._messageIdIsExtended);
			signalRef._signalIndex = SystemBuilderCan::findSignalIndex(bus._messages[signalRef._messageIndex], intervalSignal._signalName);

			double frequency_Hz = intervalSignal._frequency_Hz;
			if (frequencyMax_Hz.has_value() && frequency_Hz > *frequencyMax_Hz)
			{
				frequency_Hz = *frequencyMax_Hz;
				limitedCount++;
			}
			SystemBuilderBase::addSignalToInterval(system._canIntervals, signalRef, frequency_Hz);
		}
		if (limitedCount > 0)
		{
			this->logInfo(to_string(limitedCount) + " can signal(s) sampled with the maximum frequency of "
				+ LogHandler::doubleToString(*frequencyMax_Hz) + " Hz instead of the selected one");
		}

		SystemBuilderBase::sortIntervalsByFrequency(system._canIntervals);
		SystemBuilderCan::sortIntervalSignals(system._canIntervals);
		for (CanTraceInterval & interval : system._canIntervals)
		{
			interval._includeOnlyValidData = true;
		}
		SystemBuilderBase::assignIntervalIds(system._canIntervals, SystemConstants::IntervalId::CanMin,
			SystemConstants::IntervalId::CanMax, "can");
	}

	vector<CanBus> SystemBuilderCan::createBusses(const ConfigDatabase & configDatabase)
	{
		vector<CanBus> result;
		if (configDatabase._canObject.has_value())
		{
			for (const CanBusObject & canBusObject : configDatabase._canObject->_busses)
			{
				if (canBusObject._type == CanBusType::Standard || canBusObject._type == CanBusType::Fd
					|| canBusObject._type == CanBusType::VoiceToCan)
				{
					CanBus bus;
					bus._baudRate = canBusObject._baudRate;
					if (canBusObject._type == CanBusType::Fd)
					{
						bus._dataBaudRate = canBusObject._dataBaudRate;
					}
					bus._hardwareId = canBusObject._hardwareId;
					bus._name = canBusObject._name;
					result.push_back(bus);
				}
			}
		}
		stable_sort(result.begin(), result.end(), [](const CanBus & a, const CanBus & b)
		{
			return a._hardwareId < b._hardwareId;
		});
		return result;
	}

	CanMessage SystemBuilderCan::createMessage(const DbcMessage & dbcMessage, const DbcDatabase & dbcDatabase)
	{
		CanMessage result;
		result._byteLength = dbcMessage._size_byte;
		const DbcCommentMessage * comment = nullptr;
		for (auto it = dbcDatabase._commentMessages.cbegin(); comment == nullptr && it != dbcDatabase._commentMessages.cend(); it++)
		{
			if (it->_messageId == dbcMessage._id)
			{
				comment = &(*it);
			}
		}
		if (comment != nullptr)
		{
			result._comment = comment->_text;
		}
		result._id = dbcMessage.extendedCanId();
		result._idIsExtended = dbcMessage.isExtendedCanId();
		result._name = dbcMessage._name;
		return result;
	}

	CanSignal SystemBuilderCan::createSignal(const DbcMessage & dbcMessage, const DbcSignal & dbcSignal,
		const DbcDatabase & dbcDatabase, const string & displayName)
	{
		const bool isExtended = any_of(dbcDatabase._extendedMultiplexing.cbegin(), dbcDatabase._extendedMultiplexing.cend(),
			[&dbcMessage, &dbcSignal](const DbcExtendedMultiplexing & extendedMultiplexing)
			{
				return extendedMultiplexing._messageId == dbcMessage._id && extendedMultiplexing._multiplexedSignal == dbcSignal._name;
			});
		if (isExtended)
		{
			throw runtime_error("SystemBuilderCan::createSignal: " + dbcMessage._name + ": " + dbcSignal._name
				+ " uses extended multiplexing, which is not supported");
		}

		CanSignal result;
		result._bitLength = dbcSignal._size_bit;
		const DbcCommentSignal * comment = nullptr;
		for (auto it = dbcDatabase._commentSignals.cbegin(); comment == nullptr && it != dbcDatabase._commentSignals.cend(); it++)
		{
			if (it->_messageId == dbcMessage._id && it->_signalName == dbcSignal._name)
			{
				comment = &(*it);
			}
		}
		if (comment != nullptr)
		{
			result._comment = comment->_text;
		}
		result._displayName = displayName;
		result._factor = dbcSignal._factor;
		result._isBigEndian = dbcSignal._isBigEndian;
		result._isSigned = dbcSignal._isSigned;
		result._maximum = dbcSignal._maximum;
		result._minimum = dbcSignal._minimum;
		if (dbcSignal._multiplexorIndicators.testFlag(DbcMultiplexorIndicator::MultiplexedSignal))
		{
			result._multiplexorSwitchValue = dbcSignal._multiplexorSwitchValue;
		}
		result._name = dbcSignal._name;
		result._offset = dbcSignal._offset;
		result._startBit = dbcSignal._startBit;
		result._unit = dbcSignal._unit;
		const DbcSignalValueDescriptions * valueDescriptions = nullptr;
		for (auto it = dbcDatabase._signalValueDescriptions.cbegin();
			valueDescriptions == nullptr && it != dbcDatabase._signalValueDescriptions.cend(); it++)
		{
			if (it->_messageId == dbcMessage._id && it->_signalName == dbcSignal._name)
			{
				valueDescriptions = &(*it);
			}
		}
		if (valueDescriptions != nullptr)
		{
			for (const DbcValueDescription & dbcDescription : valueDescriptions->_descriptions)
			{
				CanValueDescription description;
				description._description = dbcDescription._description;
				description._value = dbcDescription._value;
				result._valueDescriptions.push_back(description);
			}
		}
		return result;
	}

	size_t SystemBuilderCan::findBusIndex(const vector<CanBus> & busses, const string & busName)
	{
		size_t result = busses.size();
		for (size_t index = 0; result == busses.size() && index < busses.size(); index++)
		{
			if (busses[index]._name == busName)
			{
				result = index;
			}
		}
		if (result == busses.size())
		{
			throw runtime_error("SystemBuilderCan::findBusIndex: can bus " + busName + " not found");
		}
		return result;
	}

	size_t SystemBuilderCan::findMessageIndex(const CanBus & bus, uint32_t id, bool idIsExtended)
	{
		size_t result = bus._messages.size();
		for (size_t index = 0; result == bus._messages.size() && index < bus._messages.size(); index++)
		{
			if (bus._messages[index]._id == id && bus._messages[index]._idIsExtended == idIsExtended)
			{
				result = index;
			}
		}
		return result;
	}

	size_t SystemBuilderCan::findSignalIndex(const CanMessage & message, const string & signalName)
	{
		size_t result = message._signals.size();
		for (size_t index = 0; result == message._signals.size() && index < message._signals.size(); index++)
		{
			if (message._signals[index]._name == signalName)
			{
				result = index;
			}
		}
		return result;
	}

	void SystemBuilderCan::sortIntervalSignals(vector<CanTraceInterval> & intervals)
	{
		for (CanTraceInterval & interval : intervals)
		{
			stable_sort(interval._signals.begin(), interval._signals.end(), [](const CanSignalRef & a, const CanSignalRef & b)
			{
				return tie(a._busIndex, a._messageIndex, a._signalIndex) < tie(b._busIndex, b._messageIndex, b._signalIndex);
			});
		}
	}

	void SystemBuilderCan::sortMessages(GeneratorSystem & system) const
	{
		for (size_t busIndex = 0; busIndex < system._canBusses.size(); busIndex++)
		{
			CanBus & bus = system._canBusses[busIndex];
			stable_sort(bus._messages.begin(), bus._messages.end(), [](const CanMessage & a, const CanMessage & b)
			{
				return a._id < b._id;
			});
			for (CanMessage & message : bus._messages)
			{
				stable_sort(message._signals.begin(), message._signals.end(), [](const CanSignal & a, const CanSignal & b)
				{
					return a._startBit < b._startBit;
				});
				const auto multiplexorName = this->_multiplexorNames.find(MessageKey(busIndex, message._id,
					message._idIsExtended));
				if (multiplexorName != this->_multiplexorNames.end())
				{
					message._multiplexorIndex = SystemBuilderCan::findSignalIndex(message, multiplexorName->second);
				}
			}
		}
	}
}
