#include <OptiScan/Core/Database/SignalMetaCheck.h>
#include <OptiScan/Core/Database/VmmSignalCheck.h>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <set>
#include <sstream>
#include <tuple>
#include <variant>

using namespace OptiScan::Parser::Dbc;
using namespace OptiScan::Parser::Ldf;
using namespace std;

namespace OptiScan::Core::Database
{
	SignalMetaCheck::SignalMetaCheck()
		: _signalIssues()
	{
	}

	void SignalMetaCheck::addIssues(const SelectedSignal & signal, const vector<string> & issues)
	{
		if (!issues.empty())
		{
			SignalMetaIssue signalIssue;
			signalIssue._busName = signal._busName;
			signalIssue._frameName = signal._frameName;
			signalIssue._issues = issues;
			signalIssue._signalName = signal._signalName;
			signalIssue._vmmName = signal._vmmName;
			this->_signalIssues.push_back(signalIssue);
		}
	}

	void SignalMetaCheck::checkCanSignals(const vector<SelectedSignal> & foundSignals, const vector<CanDatabase> & canDatabases)
	{
		// A signal selected with several frequencies is checked once.
		set<tuple<string, string, string, string>> checkedSignals;
		for (const SelectedSignal & signal : foundSignals)
		{
			const bool isNew = (signal._signalType == SelectedSignalType::Can) && checkedSignals.emplace(
				signal._busName, signal._vmmName, signal._frameName, signal._signalName).second;
			const CanDatabase * canDatabase = nullptr;
			if (isNew)
			{
				canDatabase = VmmSignalCheck::findDatabase(canDatabases, signal._vmmName);
			}
			const DbcMessage * message = nullptr;
			if (canDatabase != nullptr)
			{
				message = VmmSignalCheck::findMessage(*canDatabase, signal._frameName);
			}
			const DbcSignal * dbcSignal = nullptr;
			if (message != nullptr)
			{
				dbcSignal = VmmSignalCheck::findSignal(*message, signal._signalName);
			}
			if (dbcSignal != nullptr)
			{
				const DbcSignalValueDescriptions * valueDescriptions = SignalMetaCheck::findValueDescriptions(
					canDatabase->_dbcDatabase, message->_id, signal._signalName);
				this->addIssues(signal, SignalMetaCheck::checkDbcSignal(*dbcSignal, valueDescriptions));
			}
		}
	}

	vector<string> SignalMetaCheck::checkDbcSignal(const DbcSignal & dbcSignal, const DbcSignalValueDescriptions * valueDescriptions)
	{
		vector<string> result;
		const double minimum = dbcSignal._minimum;
		const double maximum = dbcSignal._maximum;
		if (minimum != maximum && dbcSignal._size_bit > 0)
		{
			if (minimum > maximum)
			{
				result.push_back("minimum " + SignalMetaCheck::toString(minimum) + " > maximum " + SignalMetaCheck::toString(maximum));
			}

			double rawMinimum = 0.0;
			double rawMaximum = pow(2.0, dbcSignal._size_bit) - 1.0;
			string signText = "unsigned";
			if (dbcSignal._isSigned)
			{
				rawMinimum = -pow(2.0, dbcSignal._size_bit - 1);
				rawMaximum = pow(2.0, dbcSignal._size_bit - 1) - 1.0;
				signText = "signed";
			}
			const string rawRangeText = SignalMetaCheck::rangeToString(rawMinimum, rawMaximum)
				+ " of " + to_string(dbcSignal._size_bit) + " bit " + signText;
			// A negative factor swaps the physical limits.
			const double physicalA = rawMinimum * dbcSignal._factor + dbcSignal._offset;
			const double physicalB = rawMaximum * dbcSignal._factor + dbcSignal._offset;
			const double physicalMinimum = min(physicalA, physicalB);
			const double physicalMaximum = max(physicalA, physicalB);
			// Factor and offset are decimal texts in the dbc, so the products are not exact.
			const double tolerance = fabs(dbcSignal._factor) * 1e-6;
			if (minimum < physicalMinimum - tolerance || maximum > physicalMaximum + tolerance)
			{
				result.push_back("range " + SignalMetaCheck::rangeToString(minimum, maximum)
					+ " exceeds the physical range " + SignalMetaCheck::rangeToString(physicalMinimum, physicalMaximum)
					+ " of raw range " + rawRangeText);
			}

			if (valueDescriptions != nullptr)
			{
				for (const DbcValueDescription & description : valueDescriptions->_descriptions)
				{
					if (SignalMetaCheck::isSpecialValue(description._description))
					{
						const double physical = description._value * dbcSignal._factor + dbcSignal._offset;
						if (description._value < rawMinimum || description._value > rawMaximum)
						{
							result.push_back(description._description + " raw value " + SignalMetaCheck::toString(description._value)
								+ " exceeds the raw range " + rawRangeText);
						}
						else if (physical >= minimum - tolerance && physical <= maximum + tolerance)
						{
							result.push_back(description._description + " (raw " + SignalMetaCheck::toString(description._value)
								+ " = " + SignalMetaCheck::toString(physical) + ") is inside the range "
								+ SignalMetaCheck::rangeToString(minimum, maximum));
						}
					}
				}
			}
		}
		return result;
	}

	vector<string> SignalMetaCheck::checkLdfSignal(const LinSignal & linSignal, const LinSignalEncodingType & encodingType)
	{
		vector<string> result;
		const double rawMaximum = pow(2.0, linSignal._bitSize) - 1.0;
		const string rawRangeText = SignalMetaCheck::rangeToString(0.0, rawMaximum)
			+ " of " + to_string(linSignal._bitSize) + " bit";

		// Physical values with minimum == maximum are not set and skipped.
		vector<const LinPhysicalValue *> ranges;
		for (const LinValue & value : encodingType._values)
		{
			const LinPhysicalValue * physicalValue = get_if<LinPhysicalValue>(&value);
			if (physicalValue != nullptr && physicalValue->_minValue != physicalValue->_maxValue)
			{
				ranges.push_back(physicalValue);
			}
		}
		for (const LinPhysicalValue * range : ranges)
		{
			const string rangeText = SignalMetaCheck::rangeToString(range->_minValue, range->_maxValue);
			if (range->_minValue > range->_maxValue)
			{
				result.push_back("physical value raw range " + rangeText + ": minimum > maximum");
			}
			if (range->_maxValue > rawMaximum)
			{
				result.push_back("physical value raw range " + rangeText + " exceeds the raw range " + rawRangeText);
			}
		}

		for (const LinValue & value : encodingType._values)
		{
			const LinLogicalValue * logicalValue = get_if<LinLogicalValue>(&value);
			if (logicalValue != nullptr && SignalMetaCheck::isSpecialValue(logicalValue->_textInfo))
			{
				const string valueText = to_string(logicalValue->_signalValue);
				if (logicalValue->_signalValue > rawMaximum)
				{
					result.push_back(logicalValue->_textInfo + " raw value " + valueText + " exceeds the raw range " + rawRangeText);
				}
				else
				{
					for (const LinPhysicalValue * range : ranges)
					{
						if (logicalValue->_signalValue >= range->_minValue && logicalValue->_signalValue <= range->_maxValue)
						{
							result.push_back(logicalValue->_textInfo + " (raw " + valueText + ") is inside the physical value raw range "
								+ SignalMetaCheck::rangeToString(range->_minValue, range->_maxValue));
						}
					}
				}
			}
		}
		return result;
	}

	void SignalMetaCheck::checkLinSignals(const vector<SelectedSignal> & foundSignals, const vector<LinDatabase> & linDatabases)
	{
		// A signal selected with several frequencies is checked once.
		set<tuple<string, string, string, string>> checkedSignals;
		for (const SelectedSignal & signal : foundSignals)
		{
			const bool isNew = (signal._signalType == SelectedSignalType::Lin) && checkedSignals.emplace(
				signal._busName, signal._vmmName, signal._frameName, signal._signalName).second;
			const LinDatabase * linDatabase = nullptr;
			if (isNew)
			{
				linDatabase = VmmSignalCheck::findDatabase(linDatabases, signal._vmmName);
			}
			const LinSignal * linSignal = nullptr;
			const LinSignalEncodingType * encodingType = nullptr;
			if (linDatabase != nullptr)
			{
				linSignal = SignalMetaCheck::findLinSignal(linDatabase->_ldfDatabase, signal._signalName);
				encodingType = SignalMetaCheck::findEncodingType(linDatabase->_ldfDatabase, signal._signalName);
			}
			if (linSignal != nullptr && encodingType != nullptr)
			{
				this->addIssues(signal, SignalMetaCheck::checkLdfSignal(*linSignal, *encodingType));
			}
		}
	}

	void SignalMetaCheck::clear()
	{
		this->_signalIssues.clear();
	}

	const LinSignalEncodingType * SignalMetaCheck::findEncodingType(const LdfDatabase & ldfDatabase, const string & signalName)
	{
		const LinSignalEncodingType * result = nullptr;
		const LinSignalRepresentation * representation = nullptr;
		for (auto it = ldfDatabase._signalRepresentations.cbegin(); representation == nullptr && it != ldfDatabase._signalRepresentations.cend(); it++)
		{
			if (find(it->_signals.cbegin(), it->_signals.cend(), signalName) != it->_signals.cend())
			{
				representation = &(*it);
			}
		}
		if (representation != nullptr)
		{
			for (auto it = ldfDatabase._signalEncodingTypes.cbegin(); result == nullptr && it != ldfDatabase._signalEncodingTypes.cend(); it++)
			{
				if (it->_name == representation->_encodingType)
				{
					result = &(*it);
				}
			}
		}
		return result;
	}

	const LinSignal * SignalMetaCheck::findLinSignal(const LdfDatabase & ldfDatabase, const string & signalName)
	{
		const LinSignal * result = nullptr;
		for (auto it = ldfDatabase._signals.cbegin(); result == nullptr && it != ldfDatabase._signals.cend(); it++)
		{
			if (it->_name == signalName)
			{
				result = &(*it);
			}
		}
		return result;
	}

	const DbcSignalValueDescriptions * SignalMetaCheck::findValueDescriptions(const DbcDatabase & dbcDatabase,
		uint32_t messageId, const string & signalName)
	{
		const DbcSignalValueDescriptions * result = nullptr;
		const vector<DbcSignalValueDescriptions> & valueDescriptions = dbcDatabase._signalValueDescriptions;
		for (auto it = valueDescriptions.cbegin(); result == nullptr && it != valueDescriptions.cend(); it++)
		{
			if (it->_messageId == messageId && it->_signalName == signalName)
			{
				result = &(*it);
			}
		}
		return result;
	}

	bool SignalMetaCheck::isSpecialValue(const string & description)
	{
		return description == "SNA" || description == "ERR" || description == "RES";
	}

	string SignalMetaCheck::rangeToString(double minimum, double maximum)
	{
		return "[" + SignalMetaCheck::toString(minimum) + "|" + SignalMetaCheck::toString(maximum) + "]";
	}

	string SignalMetaCheck::toString(double value)
	{
		ostringstream text;
		text << setprecision(15) << value;
		return text.str();
	}
}
