#include <OptiScan/Core/Database/VmmSignalCheck.h>
#include <cctype>
#include <map>
#include <utility>

using namespace OptiScan::Core::Config;
using namespace OptiScan::Parser::A2l::Mcd;
using namespace OptiScan::Parser::Dbc;
using namespace OptiScan::Parser::Ldf;
using namespace std;

namespace OptiScan::Core::Database
{
	VmmSignalCheck::VmmSignalCheck()
		: _duplicateMessages()
		, _foundSignals()
		, _missingSignals()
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

	void VmmSignalCheck::checkCanMessageDuplicates(const vector<CanBusObject> & canBusses, const vector<CanDatabase> & canDatabases)
	{
		// (bus name, message name) -> selected signals of that message
		map<pair<string, string>, vector<string>> signalsByMessage;
		for (const SelectedSignal & signal : this->_foundSignals)
		{
			if (signal._signalType == SelectedSignalType::Can)
			{
				signalsByMessage[make_pair(signal._busName, signal._frameName)].push_back(signal._signalName);
			}
		}

		for (const auto & [busAndMessage, signalNames] : signalsByMessage)
		{
			const CanBusObject * canBus = nullptr;
			for (auto it = canBusses.cbegin(); canBus == nullptr && it != canBusses.cend(); it++)
			{
				if (it->_name == busAndMessage.first)
				{
					canBus = &(*it);
				}
			}
			DuplicateMessage duplicate;
			duplicate._busName = busAndMessage.first;
			duplicate._messageName = busAndMessage.second;
			duplicate._signalNames = signalNames;
			if (canBus != nullptr)
			{
				for (const string & dbcName : canBus->_dbcNames)
				{
					const CanDatabase * canDatabase = VmmSignalCheck::findDatabase(canDatabases, dbcName);
					if (canDatabase != nullptr && VmmSignalCheck::findMessage(*canDatabase, duplicate._messageName) != nullptr)
					{
						duplicate._vmmNames.push_back(dbcName);
					}
				}
			}
			if (duplicate._vmmNames.size() > 1)
			{
				this->_duplicateMessages.push_back(duplicate);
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
					bool isFound = false;
					for (auto it = message->_signals.cbegin(); !isFound && it != message->_signals.cend(); it++)
					{
						isFound = (it->_name == signal._signalName);
					}
					if (!isFound)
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
		this->_duplicateMessages.clear();
		this->_foundSignals.clear();
		this->_missingSignals.clear();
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

	bool VmmSignalCheck::hasMissingSignals() const
	{
		return !this->_missingSignals.empty();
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
