#include <CodeGenerator/Core/Json/JsonWriter.h>
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <stdexcept>

using namespace nlohmann;
using namespace std;

namespace CodeGenerator::Core::Json
{
	void JsonWriter::append(const json & value, size_t level, string & text)
	{
		const string indentation(4 * level, ' ');
		const string childIndentation(4 * (level + 1), ' ');
		if (value.is_object())
		{
			text += "{\n";
			string separator;
			for (const auto & [key, child] : value.items())
			{
				text += separator + childIndentation + json(key).dump() + ": ";
				JsonWriter::append(child, level + 1, text);
				separator = ",\n";
			}
			if (!value.empty())
			{
				text += "\n";
			}
			text += indentation + "}";
		}
		else if (value.is_array())
		{
			text += "[\n";
			string separator;
			for (const json & child : value)
			{
				text += separator + childIndentation;
				JsonWriter::append(child, level + 1, text);
				separator = ",\n";
			}
			if (!value.empty())
			{
				text += "\n";
			}
			text += indentation + "]";
		}
		else if (value.is_number_float())
		{
			text += JsonWriter::numberToString(value.get<double>());
		}
		else
		{
			text += value.dump();
		}
	}

	string JsonWriter::numberToString(double value)
	{
		// All whole numbers below 2^63 fit into an int64_t.
		const double integerLimit = 9223372036854775808.0;
		string result;
		if (!isfinite(value))
		{
			result = "null";
		}
		else if (value == trunc(value) && abs(value) < integerLimit)
		{
			result = to_string(static_cast<int64_t>(value));
		}
		else
		{
			array<char, 64> buffer = {};
			const to_chars_result end = to_chars(buffer.data(), buffer.data() + buffer.size(), value);
			if (end.ec != errc())
			{
				throw runtime_error("JsonWriter::numberToString: number cannot be converted");
			}
			result = string(buffer.data(), end.ptr);
			if (integerLimit <= abs(value) && result.find('e') == string::npos)
			{
				// to_chars writes all digits of large numbers. Only the first ones are
				// needed to keep the value, the others become zero.
				const to_chars_result shortestEnd = to_chars(buffer.data(), buffer.data() + buffer.size(), value,
					chars_format::scientific);
				string digits(buffer.data(), shortestEnd.ptr);
				digits.erase(digits.find('e'));
				digits.erase(remove(digits.begin(), digits.end(), '.'), digits.end());
				digits.resize(result.size(), '0');
				result = digits;
			}
		}
		return result;
	}

	string JsonWriter::toString(const json & value)
	{
		string result;
		try
		{
			JsonWriter::append(value, 0, result);
		}
		catch (const json::exception & error)
		{
			throw runtime_error(string("JsonWriter::toString: ") + error.what());
		}
		result += "\n";
		return result;
	}
}
