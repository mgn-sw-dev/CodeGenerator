#include <OptiScan/Core/Database/VmmSignalCheck.h>
#include <cctype>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
#include <tuple>
#include <utility>

using namespace OptiScan::Core::Config;
using namespace OptiScan::Parser::A2l::Mcd;
using namespace OptiScan::Parser::Dbc;
using namespace OptiScan::Parser::Ldf;
using namespace std;

namespace OptiScan::Core::Database
{
	VmmSignalCheck::VmmSignalCheck()
		: _foundSignals()
		, _messageDeviations()
		, _missingSignals()
		, _unusedVmms()
	{
	}

	void VmmSignalCheck::addResult(const SelectedSignal & signal, const string & reason)
	{
		if (reason.empty())
		{
			this->_foundSignals.push_back(signal);
		}
		else
		{
			MissingSignal missingSignal;
			missingSignal._reason = reason;
			missingSignal._signal = signal;
			this->_missingSignals.push_back(missingSignal);
		}
	}

	uint32_t VmmSignalCheck::arraySize(const McdMeasurement & measurement)
	{
		uint32_t result = 0;
		if (measurement._arraySize.has_value())
		{
			result = measurement._arraySize.value();
		}
		else if (!measurement._matrixDim.empty())
		{
			// Only one dimensional arrays can be accessed by index, all further
			// dimensions must be 1.
			bool isOneDimensional = true;
			for (size_t dimension = 1; isOneDimensional && dimension < measurement._matrixDim.size(); dimension++)
			{
				isOneDimensional = (measurement._matrixDim[dimension] == 1);
			}
			if (isOneDimensional)
			{
				result = measurement._matrixDim[0];
			}
		}
		return result;
	}

	void VmmSignalCheck::checkCanMessageDeviations(const vector<CanBusObject> & canBusses, const vector<CanDatabase> & canDatabases)
	{
		// (bus name, message name, used dbc) -> selected signals of that message
		map<tuple<string, string, string>, set<string>> signalsByMessage;
		for (const SelectedSignal & signal : this->_foundSignals)
		{
			if (signal._signalType == SelectedSignalType::Can)
			{
				signalsByMessage[make_tuple(signal._busName, signal._frameName, signal._vmmName)].insert(signal._signalName);
			}
		}

		for (const auto & [messageKey, signalNames] : signalsByMessage)
		{
			MessageDeviation deviation;
			deviation._busName = get<0>(messageKey);
			deviation._messageName = get<1>(messageKey);
			deviation._vmmName = get<2>(messageKey);

			const CanBusObject * canBus = nullptr;
			for (auto it = canBusses.cbegin(); canBus == nullptr && it != canBusses.cend(); it++)
			{
				if (it->_name == deviation._busName)
				{
					canBus = &(*it);
				}
			}
			const DbcMessage * usedMessage = nullptr;
			const CanDatabase * usedDatabase = VmmSignalCheck::findDatabase(canDatabases, deviation._vmmName);
			if (usedDatabase != nullptr)
			{
				usedMessage = VmmSignalCheck::findMessage(*usedDatabase, deviation._messageName);
			}

			// Every other dbc of the bus that contains a message with the same name
			vector<pair<string, const DbcMessage *>> otherMessages;
			if (canBus != nullptr && usedMessage != nullptr)
			{
				for (const string & dbcName : canBus->_dbcNames)
				{
					const CanDatabase * otherDatabase = VmmSignalCheck::findDatabase(canDatabases, dbcName);
					if (dbcName != deviation._vmmName && otherDatabase != nullptr)
					{
						const DbcMessage * otherMessage = VmmSignalCheck::findMessage(*otherDatabase, deviation._messageName);
						if (otherMessage != nullptr)
						{
							otherMessages.emplace_back(dbcName, otherMessage);
						}
					}
				}
			}

			for (const auto & [otherName, otherMessage] : otherMessages)
			{
				DbcDifference difference;
				difference._vmmName = otherName;
				difference._differences = VmmSignalCheck::compareMessages(*usedMessage, *otherMessage);
				if (!difference._differences.empty())
				{
					deviation._dbcDifferences.push_back(difference);
				}
			}
			for (const string & signalName : signalNames)
			{
				SignalDeviation signalDeviation;
				signalDeviation._signalName = signalName;
				const DbcSignal * usedSignal = nullptr;
				if (usedMessage != nullptr)
				{
					usedSignal = VmmSignalCheck::findSignal(*usedMessage, signalName);
				}
				for (const auto & [otherName, otherMessage] : otherMessages)
				{
					DbcDifference difference;
					difference._vmmName = otherName;
					const DbcSignal * otherSignal = VmmSignalCheck::findSignal(*otherMessage, signalName);
					if (otherSignal == nullptr)
					{
						difference._differences.push_back("signal not in message");
					}
					else if (usedSignal != nullptr)
					{
						difference._differences = VmmSignalCheck::compareSignals(*usedSignal, *otherSignal);
					}
					if (!difference._differences.empty())
					{
						signalDeviation._dbcDifferences.push_back(difference);
					}
				}
				if (!signalDeviation._dbcDifferences.empty())
				{
					deviation._signalDeviations.push_back(signalDeviation);
				}
			}

			if (!deviation._dbcDifferences.empty() || !deviation._signalDeviations.empty())
			{
				this->_messageDeviations.push_back(deviation);
			}
		}
	}

	void VmmSignalCheck::checkCanSignals(const vector<SelectedSignal> & selectedSignals, const vector<CanDatabase> & canDatabases)
	{
		for (const SelectedSignal & signal : selectedSignals)
		{
			string reason;
			const CanDatabase * canDatabase = VmmSignalCheck::findDatabase(canDatabases, signal._vmmName);
			if (canDatabase == nullptr)
			{
				reason = "Dbc is not loaded";
			}
			else
			{
				const DbcMessage * message = VmmSignalCheck::findMessage(*canDatabase, signal._frameName);
				if (message == nullptr)
				{
					reason = "Message '" + signal._frameName + "' not found";
				}
				else
				{
					if (VmmSignalCheck::findSignal(*message, signal._signalName) == nullptr)
					{
						reason = "Signal not found in message '" + signal._frameName + "'";
					}
				}
			}
			this->addResult(signal, reason);
		}
	}

	void VmmSignalCheck::checkLinSignals(const vector<SelectedSignal> & selectedSignals, const vector<LinDatabase> & linDatabases)
	{
		for (const SelectedSignal & signal : selectedSignals)
		{
			string reason;
			const LinDatabase * linDatabase = VmmSignalCheck::findDatabase(linDatabases, signal._vmmName);
			if (linDatabase == nullptr)
			{
				reason = "Ldf is not loaded";
			}
			else
			{
				const vector<LinFrame> & frames = linDatabase->_ldfDatabase._frames;
				const LinFrame * frame = nullptr;
				for (auto it = frames.cbegin(); frame == nullptr && it != frames.cend(); it++)
				{
					if (it->_name == signal._frameName)
					{
						frame = &(*it);
					}
				}
				if (frame == nullptr)
				{
					reason = "Frame '" + signal._frameName + "' not found";
				}
				else
				{
					bool isFound = false;
					for (auto it = frame->_signals.cbegin(); !isFound && it != frame->_signals.cend(); it++)
					{
						isFound = (it->_name == signal._signalName);
					}
					if (!isFound)
					{
						reason = "Signal not found in frame '" + signal._frameName + "'";
					}
				}
			}
			this->addResult(signal, reason);
		}
	}

	void VmmSignalCheck::checkUnusedVmms(const ConfigDatabase & configDatabase)
	{
		// (bus name, vmm name) of every found signal
		set<pair<string, string>> usedVmms;
		for (const SelectedSignal & signal : this->_foundSignals)
		{
			usedVmms.emplace(signal._busName, signal._vmmName);
		}

		vector<UnusedVmm> configVmms;
		if (configDatabase._canObject.has_value())
		{
			for (const CanBusObject & canBus : configDatabase._canObject->_busses)
			{
				for (const string & dbcName : canBus._dbcNames)
				{
					configVmms.push_back({ canBus._name, SelectedSignalType::Can, dbcName });
				}
				if (!canBus._a2lName.empty())
				{
					configVmms.push_back({ canBus._name, SelectedSignalType::Xcp, canBus._a2lName });
				}
			}
		}
		if (configDatabase._linObject.has_value())
		{
			for (const LinBusObject & linBus : configDatabase._linObject->_busses)
			{
				configVmms.push_back({ linBus._name, SelectedSignalType::Lin, linBus._ldfName });
			}
		}

		for (const UnusedVmm & configVmm : configVmms)
		{
			if (usedVmms.find(make_pair(configVmm._busName, configVmm._vmmName)) == usedVmms.cend())
			{
				this->_unusedVmms.push_back(configVmm);
			}
		}
	}

	void VmmSignalCheck::checkXcpSignals(const vector<SelectedSignal> & selectedSignals, const vector<XcpDatabase> & xcpDatabases)
	{
		// An a2l holds thousands of measurements, so they are indexed by name once
		// instead of comparing every signal against every measurement.
		map<string, map<string, const McdMeasurement *>> measurementsByVmm;
		for (const XcpDatabase & xcpDatabase : xcpDatabases)
		{
			map<string, const McdMeasurement *> & measurements = measurementsByVmm[xcpDatabase._name];
			for (const McdModule & module : xcpDatabase._a2lDatabase._project._modules)
			{
				for (const McdMeasurement & measurement : module._measurements)
				{
					measurements.emplace(measurement._name.toString(), &measurement);
				}
			}
		}

		for (const SelectedSignal & signal : selectedSignals)
		{
			string reason;
			const auto vmm = measurementsByVmm.find(signal._vmmName);
			if (vmm == measurementsByVmm.cend())
			{
				reason = "A2l is not loaded";
			}
			else if (vmm->second.find(signal._signalName) == vmm->second.cend())
			{
				string arrayName;
				uint32_t arrayIndex = 0;
				if (VmmSignalCheck::toArrayAccess(signal._signalName, arrayName, arrayIndex))
				{
					const auto measurement = vmm->second.find(arrayName);
					if (measurement == vmm->second.cend())
					{
						reason = "Measurement '" + arrayName + "' not found";
					}
					else
					{
						const uint32_t size = VmmSignalCheck::arraySize(*measurement->second);
						if (size == 0)
						{
							reason = "Measurement '" + arrayName + "' is no one dimensional array";
						}
						else if (size <= arrayIndex)
						{
							reason = "Array index " + to_string(arrayIndex) + " out of range, measurement '"
								+ arrayName + "' has " + to_string(size) + " elements";
						}
					}
				}
				else
				{
					reason = "Measurement not found";
				}
			}
			this->addResult(signal, reason);
		}
	}

	void VmmSignalCheck::clear()
	{
		this->_foundSignals.clear();
		this->_messageDeviations.clear();
		this->_missingSignals.clear();
		this->_unusedVmms.clear();
	}

	vector<string> VmmSignalCheck::compareMessages(const DbcMessage & usedMessage, const DbcMessage & otherMessage)
	{
		vector<string> result;
		VmmSignalCheck::addDifference(result, "id", VmmSignalCheck::idToString(usedMessage), VmmSignalCheck::idToString(otherMessage));
		VmmSignalCheck::addDifference(result, "length [byte]", usedMessage._size_byte, otherMessage._size_byte);
		return result;
	}

	vector<string> VmmSignalCheck::compareSignals(const DbcSignal & usedSignal, const DbcSignal & otherSignal)
	{
		vector<string> result;
		VmmSignalCheck::addDifference(result, "start bit", usedSignal._startBit, otherSignal._startBit);
		VmmSignalCheck::addDifference(result, "length [bit]", usedSignal._size_bit, otherSignal._size_bit);
		VmmSignalCheck::addDifference(result, "big endian", usedSignal._isBigEndian, otherSignal._isBigEndian);
		VmmSignalCheck::addDifference(result, "signed", usedSignal._isSigned, otherSignal._isSigned);
		VmmSignalCheck::addDifference(result, "multiplexing", VmmSignalCheck::multiplexingToString(usedSignal),
			VmmSignalCheck::multiplexingToString(otherSignal));
		VmmSignalCheck::addDifference(result, "factor", usedSignal._factor, otherSignal._factor);
		VmmSignalCheck::addDifference(result, "offset", usedSignal._offset, otherSignal._offset);
		VmmSignalCheck::addDifference(result, "minimum", usedSignal._minimum, otherSignal._minimum);
		VmmSignalCheck::addDifference(result, "maximum", usedSignal._maximum, otherSignal._maximum);
		VmmSignalCheck::addDifference(result, "unit", "'" + usedSignal._unit + "'", "'" + otherSignal._unit + "'");
		return result;
	}

	const DbcMessage * VmmSignalCheck::findMessage(const CanDatabase & canDatabase, const string & messageName)
	{
		const DbcMessage * result = nullptr;
		const vector<DbcMessage> & messages = canDatabase._dbcDatabase._messages;
		for (auto it = messages.cbegin(); result == nullptr && it != messages.cend(); it++)
		{
			if (it->_name == messageName)
			{
				result = &(*it);
			}
		}
		return result;
	}

	const DbcSignal * VmmSignalCheck::findSignal(const DbcMessage & message, const string & signalName)
	{
		const DbcSignal * result = nullptr;
		for (auto it = message._signals.cbegin(); result == nullptr && it != message._signals.cend(); it++)
		{
			if (it->_name == signalName)
			{
				result = &(*it);
			}
		}
		return result;
	}

	bool VmmSignalCheck::hasMissingSignals() const
	{
		return !this->_missingSignals.empty();
	}

	string VmmSignalCheck::idToString(const DbcMessage & message)
	{
		ostringstream text;
		text << "0x" << uppercase << hex << message.extendedCanId();
		if (message.isExtendedCanId())
		{
			text << "x";
		}
		return text.str();
	}

	string VmmSignalCheck::multiplexingToString(const DbcSignal & signal)
	{
		string result;
		if (signal._multiplexorIndicators.testFlag(DbcMultiplexorIndicator::Multiplexor))
		{
			result = "multiplexor";
		}
		if (signal._multiplexorIndicators.testFlag(DbcMultiplexorIndicator::MultiplexedSignal))
		{
			if (!result.empty())
			{
				result += ", ";
			}
			result += "multiplexed " + to_string(signal._multiplexorSwitchValue);
		}
		if (result.empty())
		{
			result = "none";
		}
		return result;
	}

	bool VmmSignalCheck::toArrayAccess(const string & signalName, string & arrayName, uint32_t & index)
	{
		bool result = false;
		const size_t open = signalName.rfind('[');
		if (open != string::npos && open > 0 && signalName.size() > open + 2 && signalName.back() == ']')
		{
			const string indexText = signalName.substr(open + 1, signalName.size() - open - 2);
			bool isNumber = true;
			for (auto it = indexText.cbegin(); isNumber && it != indexText.cend(); it++)
			{
				isNumber = (isdigit(static_cast<unsigned char>(*it)) != 0);
			}
			if (isNumber && indexText.size() <= 9)
			{
				arrayName = signalName.substr(0, open);
				index = static_cast<uint32_t>(stoul(indexText));
				result = true;
			}
		}
		return result;
	}
}
