
#include <OptiScan/Core/Database/SelectionTable.h>
#include <OptiScan/Core/Database/SelectionTableConstants.h>
#include <OptiScan/Core/Json/JsonFile.h>
#include <cctype>
#include <limits>

using namespace OptiScan::Core::Json;
using namespace nlohmann;
using namespace std;
using namespace std::filesystem;

namespace OptiScan::Core::Database
{
	SelectionTable::SelectionTable()
		: _selectedSignals()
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

	void SelectionTable::parseCommonFields(const json & jsonSignal, SelectedSignalType signalType, SelectedSignal & signal)
	{
		signal._signalType = signalType;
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

	CanSelectionTable::CanSelectionTable()
		: SelectionTable()
	{
	}

	void CanSelectionTable::parse()
	{
		this->clear();

		if (!this->_jsonRootObject.is_null())
		{
			if (!this->_jsonRootObject.is_array())
			{
				throw runtime_error("CanSelectionTable::parse: Selection table JSON is not an array.");
			}

			for (size_t index = 0; index < this->_jsonRootObject.size(); index++)
			{
				const json & jsonSignal = this->_jsonRootObject.at(index);
				try
				{
					SelectedSignal signal = SelectedSignal();
					SelectionTable::parseCommonFields(jsonSignal, SelectedSignalType::Can, signal);
					const json canDbcObject = jsonSignal.at(SelectionTableConstants::CanDbc);
					signal._vmmName = path(canDbcObject.at(SelectionTableConstants::FileName).get<string>()).stem().string();

					const json canMessageObject = jsonSignal.at(SelectionTableConstants::CanMessage);
					signal._frameName = canMessageObject.at(SelectionTableConstants::Name).get<string>();
					signal._frameId = CanSelectionTable::parseFrameId(canMessageObject.at(SelectionTableConstants::FrameId).get<string>());

					this->_selectedSignals.push_back(signal);
				}
				catch (const exception & error)
				{
					throw runtime_error("CanSelectionTable::parse: Signal index " + to_string(index) + ": " + error.what());
				}
			}
		}
	}

	uint32_t CanSelectionTable::parseFrameId(const string & frameIdString)
	{
		size_t parsedChars = 0;
		unsigned long long value = 0;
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

	LinSelectionTable::LinSelectionTable()
		: SelectionTable()
	{
	}

	void LinSelectionTable::parse()
	{
		this->clear();
		if (!this->_jsonRootObject.is_null())
		{
			if (!this->_jsonRootObject.is_array())
			{
				throw runtime_error("LinSelectionTable::parse: Selection table JSON is not an array.");
			}
			for (size_t index = 0; index < this->_jsonRootObject.size(); index++)
			{
				const json & jsonSignal = this->_jsonRootObject.at(index);
				try
				{
					SelectedSignal signal = SelectedSignal();
					SelectionTable::parseCommonFields(jsonSignal, SelectedSignalType::Lin, signal);

					const json linLdfObject = jsonSignal.at(SelectionTableConstants::LinLdf);
					signal._vmmName = path(linLdfObject.at(SelectionTableConstants::FileName).get<string>()).stem().string();

					const json linFrameObject = jsonSignal.at(SelectionTableConstants::LinFrame);
					signal._frameId = linFrameObject.at(SelectionTableConstants::Id).get<uint32_t>();
					signal._frameName = linFrameObject.at(SelectionTableConstants::Name).get<string>();

					this->_selectedSignals.push_back(signal);
				}
				catch (const exception & error)
				{
					throw runtime_error("LinSelectionTable::parse: Signal index " + to_string(index) + ": " + error.what());
				}
			}
		}
	}

	XcpSelectionTable::XcpSelectionTable()
		: SelectionTable()
	{
	}

	void XcpSelectionTable::parse()
	{
		this->clear();
		if (!this->_jsonRootObject.is_null())
		{
			if (!this->_jsonRootObject.is_array())
			{
				throw runtime_error("XcpSelectionTable::parse: Selection table JSON is not an array.");
			}
			for (size_t index = 0; index < this->_jsonRootObject.size(); index++)
			{
				const json & jsonSignal = this->_jsonRootObject.at(index);
				try
				{
					SelectedSignal signal = SelectedSignal();
					SelectionTable::parseCommonFields(jsonSignal, SelectedSignalType::Xcp, signal);
					const json xcpA2lObject = jsonSignal.at(SelectionTableConstants::XcpA2l);
					signal._vmmName = path(xcpA2lObject.at(SelectionTableConstants::FileName).get<string>()).stem().string();

					this->_selectedSignals.push_back(signal);
				}
				catch (const exception & error)
				{
					throw runtime_error("XcpSelectionTable::parse: Signal index " + to_string(index) + ": " + error.what());
				}
			}
		}
	}
}
