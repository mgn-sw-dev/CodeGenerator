
#include <CodeGenerator/Core/Database/SelectionTable.h>
#include <CodeGenerator/Core/Database/SelectionTableConstants.h>
#include <CodeGenerator/Core/Json/JsonFile.h>
#include <cctype>
#include <limits>

using namespace CodeGenerator::Core::Json;
using namespace nlohmann;
using namespace std;
using namespace std::filesystem;

namespace CodeGenerator::Core::Database
{
	SelectionTable::SelectionTable(SelectedSignalType signalType)
		: _selectedSignals()
		, _jsonRootObject()
		, _signalType(signalType)
	{
	}

	void SelectionTable::clear()
	{
		this->_selectedSignals.clear();
	}

	bool SelectionTable::hasValue() const
	{
		return !this->_selectedSignals.empty();
	}

	void SelectionTable::loadJsonFile(const filesystem::path & selectionTablePath)
	{
		this->clear();
		JsonFile::loadJsonFile(selectionTablePath, this->_jsonRootObject);
	}

	void SelectionTable::parse()
	{
		this->clear();
		const string errorPrefix = SelectionTable::signalTypeToString(this->_signalType) + "SelectionTable::parse: ";
		if (!this->_jsonRootObject.is_null())
		{
			if (!this->_jsonRootObject.is_array())
			{
				throw runtime_error(errorPrefix + "Selection table JSON is not an array.");
			}
			this->_selectedSignals.reserve(this->_jsonRootObject.size());
			for (size_t index = 0; index < this->_jsonRootObject.size(); index++)
			{
				const json & jsonSignal = this->_jsonRootObject.at(index);
				try
				{
					SelectedSignal signal = SelectedSignal();
					this->parseCommonFields(jsonSignal, signal);
					this->parseSignal(jsonSignal, signal);
					this->_selectedSignals.push_back(std::move(signal));
				}
				catch (const exception & error)
				{
					throw runtime_error(errorPrefix + "Signal index " + to_string(index) + ": " + error.what());
				}
			}
		}
	}

	void SelectionTable::parseCommonFields(const json & jsonSignal, SelectedSignal & signal) const
	{
		signal._signalType = this->_signalType;
		signal._signalName = jsonSignal.at(SelectionTableConstants::SignalName).get<string>();
		signal._sampleFrequency_Hz = jsonSignal.at(SelectionTableConstants::SampleRateInHz).get<double>();
		if (jsonSignal.contains(SelectionTableConstants::DisplayName))
		{
			signal._displayName = jsonSignal.at(SelectionTableConstants::DisplayName).get<string>();
		}
		else
		{
			signal._displayName = signal._signalName;
		}
	}

	string SelectionTable::signalTypeToString(SelectedSignalType signalType)
	{
		string result;
		switch (signalType)
		{
		case SelectedSignalType::Can:
			result = "Can";
			break;
		case SelectedSignalType::Lin:
			result = "Lin";
			break;
		case SelectedSignalType::Xcp:
			result = "Xcp";
			break;
		case SelectedSignalType::Unknown:
		default:
			result = "Unknown";
			break;
		}
		return result;
	}

	CanSelectionTable::CanSelectionTable()
		: SelectionTable(SelectedSignalType::Can)
	{
	}

	uint32_t CanSelectionTable::parseFrameId(const string & frameIdString)
	{
		size_t parsedChars = 0;
		uint64_t value = 0;
		if (!frameIdString.empty() && isxdigit(static_cast<unsigned char>(frameIdString.front())))
		{
			try
			{
				value = stoull(frameIdString, &parsedChars, 16);
			}
			catch (const exception &)
			{
				parsedChars = 0;
			}
		}
		if (parsedChars == 0 || parsedChars != frameIdString.size() || value > numeric_limits<uint32_t>::max())
		{
			throw runtime_error("Frame ID '" + frameIdString + "' is no hex value that fits in uint32.");
		}
		return static_cast<uint32_t>(value);
	}

	void CanSelectionTable::parseSignal(const json & jsonSignal, SelectedSignal & signal) const
	{
		const json & canDbcObject = jsonSignal.at(SelectionTableConstants::CanDbc);
		signal._vmmName = path(canDbcObject.at(SelectionTableConstants::FileName).get<string>()).stem().string();

		const json & canMessageObject = jsonSignal.at(SelectionTableConstants::CanMessage);
		signal._frameName = canMessageObject.at(SelectionTableConstants::Name).get<string>();
		signal._frameId = CanSelectionTable::parseFrameId(canMessageObject.at(SelectionTableConstants::FrameId).get<string>());
	}

	LinSelectionTable::LinSelectionTable()
		: SelectionTable(SelectedSignalType::Lin)
	{
	}

	void LinSelectionTable::parseSignal(const json & jsonSignal, SelectedSignal & signal) const
	{
		const json & linLdfObject = jsonSignal.at(SelectionTableConstants::LinLdf);
		signal._vmmName = path(linLdfObject.at(SelectionTableConstants::FileName).get<string>()).stem().string();

		const json & linFrameObject = jsonSignal.at(SelectionTableConstants::LinFrame);
		signal._frameId = linFrameObject.at(SelectionTableConstants::Id).get<uint32_t>();
		signal._frameName = linFrameObject.at(SelectionTableConstants::Name).get<string>();
	}

	XcpSelectionTable::XcpSelectionTable()
		: SelectionTable(SelectedSignalType::Xcp)
	{
	}

	void XcpSelectionTable::parseSignal(const json & jsonSignal, SelectedSignal & signal) const
	{
		const json & xcpA2lObject = jsonSignal.at(SelectionTableConstants::XcpA2l);
		signal._vmmName = path(xcpA2lObject.at(SelectionTableConstants::FileName).get<string>()).stem().string();
	}
}
