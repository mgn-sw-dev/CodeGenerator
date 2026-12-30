#include <CodeGenerator/Core/Database/SignalMetaCheck.h>
#include <CodeGenerator/Core/Database/VmmSignalCheck.h>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <variant>

using namespace VmmParser::Dbc;
using namespace VmmParser::Ldf;
using namespace std;

namespace CodeGenerator::Core::Database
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
		for (const SelectedSignal & signal : foundSignals)
		{
			const bool isSelected = (signal._signalType == SelectedSignalType::Can);
			const CanDatabase * canDatabase = nullptr;
			if (isSelected)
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
		if (dbcSignal._size_bit > 0)
		{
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

			// Minimum == maximum (e.g. 0 / 0) means not set.
			const double minimum = dbcSignal._minimum;
			const double maximum = dbcSignal._maximum;
			if (minimum != maximum)
			{
				if (minimum > maximum)
				{
					result.push_back("minimum " + SignalMetaCheck::toString(minimum) + " > maximum " + SignalMetaCheck::toString(maximum));
				}
				// A negative factor swaps the physical limits.
				const double physicalA = rawMinimum * dbcSignal._factor + dbcSignal._offset;
				const double physicalB = rawMaximum * dbcSignal._factor + dbcSignal._offset;
				const double physicalMinimum = min(physicalA, physicalB);
				const double physicalMaximum = max(physicalA, physicalB);
				// Factor and offset are decimal texts in the dbc, so the products are not exact.
				const double tolerance = fabs(dbcSignal._factor) * 1e-6;
				if (min(minimum, maximum) < physicalMinimum - tolerance || max(minimum, maximum) > physicalMaximum + tolerance)
				{
					string issue = "range " + SignalMetaCheck::rangeToString(minimum, maximum)
						+ " cannot be represented, physical range is " + SignalMetaCheck::rangeToString(physicalMinimum, physicalMaximum)
						+ " (raw range " + rawRangeText + ")";
					// The conversion from arxml applies factor and offset to minimum and maximum
					// a second time. Undoing it once gives the intended range if that was the case.
					if (dbcSignal._factor != 0.0)
					{
						const double onceA = (minimum - dbcSignal._offset) / dbcSignal._factor;
						const double onceB = (maximum - dbcSignal._offset) / dbcSignal._factor;
						const double onceMinimum = min(onceA, onceB);
						const double onceMaximum = max(onceA, onceB);
						// Dividing by a small factor enlarges the rounding errors, so the
						// tolerance is relative to the physical range here.
						const double onceTolerance = 1e-6 * max(1.0, max(fabs(physicalMinimum), fabs(physicalMaximum)));
						if (onceMinimum >= physicalMinimum - onceTolerance && onceMaximum <= physicalMaximum + onceTolerance)
						{
							issue += ", factor and offset seem to be applied twice, intended range "
								+ SignalMetaCheck::rangeToString(onceMinimum, onceMaximum);
						}
					}
					result.push_back(issue);
				}
			}

			if (valueDescriptions != nullptr)
			{
				for (const DbcValueDescription & description : valueDescriptions->_descriptions)
				{
					if (description._value < rawMinimum || description._value > rawMaximum)
					{
						result.push_back("value '" + description._description + "' raw " + SignalMetaCheck::toString(description._value)
							+ " cannot be represented, raw range " + rawRangeText);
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
		for (const LinValue & value : encodingType._values)
		{
			const LinPhysicalValue * physicalValue = get_if<LinPhysicalValue>(&value);
			const LinLogicalValue * logicalValue = get_if<LinLogicalValue>(&value);
			// Physical values with minimum == maximum are not set.
			if (physicalValue != nullptr && physicalValue->_minValue != physicalValue->_maxValue)
			{
				const string rangeText = SignalMetaCheck::rangeToString(physicalValue->_minValue, physicalValue->_maxValue);
				if (physicalValue->_minValue > physicalValue->_maxValue)
				{
					result.push_back("physical value raw range " + rangeText + ": minimum > maximum");
				}
				if (max(physicalValue->_minValue, physicalValue->_maxValue) > rawMaximum)
				{
					result.push_back("physical value raw range " + rangeText + " cannot be represented, raw range " + rawRangeText);
				}
			}
			else if (logicalValue != nullptr && logicalValue->_signalValue > rawMaximum)
			{
				result.push_back("logical value '" + logicalValue->_textInfo + "' raw " + to_string(logicalValue->_signalValue)
					+ " cannot be represented, raw range " + rawRangeText);
			}
		}
		return result;
	}

	void SignalMetaCheck::checkLinSignals(const vector<SelectedSignal> & foundSignals, const vector<LinDatabase> & linDatabases)
	{
		for (const SelectedSignal & signal : foundSignals)
		{
			const bool isSelected = (signal._signalType == SelectedSignalType::Lin);
			const LinDatabase * linDatabase = nullptr;
			if (isSelected)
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
