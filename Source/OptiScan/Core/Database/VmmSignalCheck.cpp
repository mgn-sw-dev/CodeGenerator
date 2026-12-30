#include <OptiScan/Core/Database/VmmSignalCheck.h>
#include <algorithm>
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

	void VmmSignalCheck::checkCanMessageDeviations(const vector<CanBusObject> & canBusses, const vector<CanDatabase> & canDatabases,
		bool acceptDbcDeviations)
	{
		// (bus name, used dbc, message name) -> indices of the selected signals in _foundSignals
		map<tuple<string, string, string>, vector<size_t>> signalsByMessage;
		for (size_t index = 0; index < this->_foundSignals.size(); index++)
		{
			const SelectedSignal & signal = this->_foundSignals[index];
			if (signal._signalType == SelectedSignalType::Can)
			{
				signalsByMessage[make_tuple(signal._busName, signal._vmmName, signal._frameName)].push_back(index);
			}
		}

		// index in _foundSignals -> reasons why the signal cannot be taken
		map<size_t, vector<string>> signalErrors;
		for (const auto & [messageKey, signalIndices] : signalsByMessage)
		{
			MessageDeviation deviation;
			deviation._busName = get<0>(messageKey);
			deviation._vmmName = get<1>(messageKey);
			deviation._messageName = get<2>(messageKey);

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
			set<string> selectedSignalNames;
			for (size_t signalIndex : signalIndices)
			{
				selectedSignalNames.insert(this->_foundSignals[signalIndex]._signalName);
			}

			if (canBus != nullptr && usedMessage != nullptr)
			{
				for (const string & dbcName : canBus->_dbcNames)
				{
					const CanDatabase * otherDatabase = VmmSignalCheck::findDatabase(canDatabases, dbcName);
					if (dbcName != deviation._vmmName && otherDatabase != nullptr)
					{
						DbcDifference difference;
						difference._vmmName = dbcName;
						for (const DbcMessage & otherMessage : otherDatabase->_dbcDatabase._messages)
						{
							if (otherMessage._id == usedMessage->_id)
							{
								const vector<string> messageDifferences = VmmSignalCheck::compareMessages(*usedMessage,
									otherMessage, selectedSignalNames);
								difference._differences.insert(difference._differences.end(), messageDifferences.cbegin(),
									messageDifferences.cend());
								const string otherLocation = dbcName + ", message " + otherMessage._name + " ("
									+ VmmSignalCheck::idToString(otherMessage) + ")";
								for (size_t signalIndex : signalIndices)
								{
									const string & signalName = this->_foundSignals[signalIndex]._signalName;
									const DbcSignal * usedSignal = VmmSignalCheck::findSignal(*usedMessage, signalName);
									const DbcSignal * otherSignal = VmmSignalCheck::findSignal(otherMessage, signalName);
									string problem;
									if (otherSignal == nullptr)
									{
										problem = "not in " + otherLocation;
									}
									else if (usedSignal != nullptr)
									{
										string signalDifferences;
										const vector<string> codingDifferences = VmmSignalCheck::compareSignalCodings(*usedSignal,
											*otherSignal);
										for (const string & signalDifference : codingDifferences)
										{
											if (!signalDifferences.empty())
											{
												signalDifferences += "; ";
											}
											signalDifferences += signalDifference;
										}
										if (!signalDifferences.empty())
										{
											problem = "defined differently in " + otherLocation + ": " + signalDifferences;
										}
									}
									if (!problem.empty())
									{
										if (acceptDbcDeviations)
										{
											difference._differences.push_back("selected signal " + signalName + ": " + problem
												+ ", taken as defined in the signal list");
										}
										else
										{
											signalErrors[signalIndex].push_back("signal " + problem);
										}
									}
								}
							}
							else if (otherMessage._name == usedMessage->_name)
							{
								difference._differences.push_back("message of the same name with other id "
									+ VmmSignalCheck::idToString(otherMessage) + " instead of "
									+ VmmSignalCheck::idToString(*usedMessage));
							}
						}
						if (!difference._differences.empty())
						{
							deviation._dbcDifferences.push_back(difference);
						}
					}
				}
			}
			if (!deviation._dbcDifferences.empty())
			{
				this->_messageDeviations.push_back(deviation);
			}
		}

		this->moveToMissingSignals(signalErrors, "Message with the same id in other dbc of the bus: ");
	}

	void VmmSignalCheck::checkCanSignalOverlaps(const vector<CanDatabase> & canDatabases)
	{
		// (bus name, dbc message id) -> found can signals with their dbc definition
		map<pair<string, uint32_t>, vector<pair<size_t, const DbcSignal *>>> signalsById;
		for (size_t index = 0; index < this->_foundSignals.size(); index++)
		{
			const SelectedSignal & signal = this->_foundSignals[index];
			const CanDatabase * canDatabase = nullptr;
			if (signal._signalType == SelectedSignalType::Can)
			{
				canDatabase = VmmSignalCheck::findDatabase(canDatabases, signal._vmmName);
			}
			const DbcMessage * message = nullptr;
			if (canDatabase != nullptr)
			{
				message = VmmSignalCheck::findMessage(*canDatabase, signal._frameName);
			}
			if (message != nullptr)
			{
				const DbcSignal * dbcSignal = VmmSignalCheck::findSignal(*message, signal._signalName);
				if (dbcSignal != nullptr)
				{
					signalsById[make_pair(signal._busName, message->_id)].emplace_back(index, dbcSignal);
				}
			}
		}

		map<size_t, vector<string>> signalErrors;
		for (const auto & [messageKey, signals] : signalsById)
		{
			for (size_t first = 0; first < signals.size(); first++)
			{
				const set<uint32_t> firstBits = VmmSignalCheck::occupiedBits(*signals[first].second);
				for (size_t second = first + 1; second < signals.size(); second++)
				{
					const DbcSignal & firstSignal = *signals[first].second;
					const DbcSignal & secondSignal = *signals[second].second;
					// Multiplexed signals with different switch values never occur at the same time.
					const bool areExclusive = firstSignal._multiplexorIndicators.testFlag(DbcMultiplexorIndicator::MultiplexedSignal)
						&& secondSignal._multiplexorIndicators.testFlag(DbcMultiplexorIndicator::MultiplexedSignal)
						&& firstSignal._multiplexorSwitchValue != secondSignal._multiplexorSwitchValue;
					const set<uint32_t> secondBits = VmmSignalCheck::occupiedBits(secondSignal);
					const bool overlaps = any_of(secondBits.cbegin(), secondBits.cend(), [&firstBits](uint32_t bit)
					{
						return firstBits.count(bit) > 0;
					});
					if (overlaps && !areExclusive)
					{
						const SelectedSignal & firstSelected = this->_foundSignals[signals[first].first];
						const SelectedSignal & secondSelected = this->_foundSignals[signals[second].first];
						signalErrors[signals[first].first].push_back("bits overlap with selected signal "
							+ secondSelected._signalName + " (" + secondSelected._vmmName + ", message " + secondSelected._frameName + ")");
						signalErrors[signals[second].first].push_back("bits overlap with selected signal "
							+ firstSelected._signalName + " (" + firstSelected._vmmName + ", message " + firstSelected._frameName + ")");
					}
				}
			}
		}
		this->moveToMissingSignals(signalErrors, "Selected signals in the same message id: ");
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

	vector<string> VmmSignalCheck::compareMessages(const DbcMessage & usedMessage, const DbcMessage & otherMessage,
		const set<string> & selectedSignalNames)
	{
		vector<string> result;
		VmmSignalCheck::addDifference(result, "message name", usedMessage._name, otherMessage._name);
		VmmSignalCheck::addDifference(result, "length [byte]", usedMessage._size_byte, otherMessage._size_byte);
		for (const DbcSignal & usedSignal : usedMessage._signals)
		{
			const DbcSignal * otherSignal = VmmSignalCheck::findSignal(otherMessage, usedSignal._name);
			if (selectedSignalNames.count(usedSignal._name) > 0)
			{
				// Missing selected signals and other codings are errors, checked by the caller.
				if (otherSignal != nullptr)
				{
					for (const string & difference : VmmSignalCheck::compareSignalRanges(usedSignal, *otherSignal))
					{
						result.push_back("selected signal " + usedSignal._name + ": " + difference);
					}
				}
			}
			else if (otherSignal == nullptr)
			{
				result.push_back("unselected signal " + usedSignal._name + ": not in other dbc");
			}
			else
			{
				vector<string> differences = VmmSignalCheck::compareSignalCodings(usedSignal, *otherSignal);
				const vector<string> rangeDifferences = VmmSignalCheck::compareSignalRanges(usedSignal, *otherSignal);
				differences.insert(differences.end(), rangeDifferences.cbegin(), rangeDifferences.cend());
				for (const string & difference : differences)
				{
					result.push_back("unselected signal " + usedSignal._name + ": " + difference);
				}
			}
		}
		for (const DbcSignal & otherSignal : otherMessage._signals)
		{
			if (VmmSignalCheck::findSignal(usedMessage, otherSignal._name) == nullptr)
			{
				result.push_back("signal " + otherSignal._name + ": only in other dbc");
			}
		}
		return result;
	}

	vector<string> VmmSignalCheck::compareSignalCodings(const DbcSignal & usedSignal, const DbcSignal & otherSignal)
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
		VmmSignalCheck::addDifference(result, "unit", "'" + usedSignal._unit + "'", "'" + otherSignal._unit + "'");
		return result;
	}

	vector<string> VmmSignalCheck::compareSignalRanges(const DbcSignal & usedSignal, const DbcSignal & otherSignal)
	{
		vector<string> result;
		VmmSignalCheck::addDifference(result, "minimum", usedSignal._minimum, otherSignal._minimum);
		VmmSignalCheck::addDifference(result, "maximum", usedSignal._maximum, otherSignal._maximum);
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

	void VmmSignalCheck::moveToMissingSignals(const map<size_t, vector<string>> & signalErrors, const string & reasonPrefix)
	{
		vector<SelectedSignal> foundSignals;
		for (size_t index = 0; index < this->_foundSignals.size(); index++)
		{
			const auto errors = signalErrors.find(index);
			if (errors == signalErrors.cend())
			{
				foundSignals.push_back(this->_foundSignals[index]);
			}
			else
			{
				string reason = reasonPrefix;
				for (size_t errorIndex = 0; errorIndex < errors->second.size(); errorIndex++)
				{
					if (errorIndex > 0)
					{
						reason += " | ";
					}
					reason += errors->second[errorIndex];
				}
				MissingSignal missingSignal;
				missingSignal._reason = reason;
				missingSignal._signal = this->_foundSignals[index];
				this->_missingSignals.push_back(missingSignal);
			}
		}
		this->_foundSignals = foundSignals;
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

	set<uint32_t> VmmSignalCheck::occupiedBits(const DbcSignal & signal)
	{
		set<uint32_t> result;
		uint32_t bit = signal._startBit;
		for (uint32_t count = 0; count < signal._size_bit; count++)
		{
			result.insert(bit);
			if (!signal._isBigEndian)
			{
				bit++;
			}
			else if (bit % 8 == 0)
			{
				// Motorola: the start bit is the most significant bit, continue with the
				// most significant bit of the next byte.
				bit += 15;
			}
			else
			{
				bit--;
			}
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
