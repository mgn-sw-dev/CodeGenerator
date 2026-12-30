
#include <VmmParser/Common/FileException.h>
#include <VmmParser/Common/TokenReaderUtils.h>
#include <charconv>
#include <cmath>
#include <cstdlib>

using namespace std;

namespace VmmParser::Common
{

	uint32_t TokenReaderUtils::literalHexIntegerTokenTextToUInt32(const string & tokenText)
	{
		if (tokenText.size() < 2 || tokenText[0] != '0' || (tokenText[1] != 'x' && tokenText[1] != 'X'))
		{
			throw FormatException("Invalid hex uint32: missing 0x prefix");
		}
		// pointer after '0x'
		char const * const first = tokenText.data() + 2;
		char const * const last = tokenText.data() + tokenText.size();
		uint32_t result = 0;
		from_chars_result const parseResult = from_chars(first, last, result, 16);
		bool const isValid = parseResult.ec == errc() && parseResult.ptr == last;
		if (!isValid)
		{
			throw FormatException("Invalid hex uint32");
		}
		return result;
	}

	uint64_t TokenReaderUtils::literalHexIntegerTokenTextToUInt64(const string & tokenText)
	{
		if (tokenText.size() < 2 || tokenText[0] != '0' || (tokenText[1] != 'x' && tokenText[1] != 'X'))
		{
			throw FormatException("Invalid hex uint64: missing 0x prefix");
		}
		// pointer after '0x'
		char const * const first = tokenText.data() + 2;
		char const * const last = tokenText.data() + tokenText.size();
		uint64_t result = 0;
		from_chars_result const parseResult = from_chars(first, last, result, 16);
		bool const isValid = parseResult.ec == errc() && parseResult.ptr == last;
		if (!isValid)
		{
			throw FormatException("Invalid hex uint64");
		}
		return result;
	}

	int64_t TokenReaderUtils::literalIntegerTokenTextToInt64(const string & tokenText)
	{
		if (tokenText.empty())
		{
			throw FormatException("Invalid int64, empty string");
		}
		int64_t result = 0;
		char const * first = tokenText.data();
		char const * const last = tokenText.data() + tokenText.size();
		// skip '+' sign, std::from_chars did not parse it
		if (*first == '+')
		{
			first++;
		}
		from_chars_result const parseResult = from_chars(first, last, result);
		bool const isValid = parseResult.ec == errc() && parseResult.ptr == last;
		if (!isValid)
		{
			throw FormatException("Invalid int64");
		}
		return result;
	}

	uint32_t TokenReaderUtils::literalIntegerTokenTextToUInt32(const string & tokenText)
	{
		if (tokenText.empty())
		{
			throw FormatException("Invalid uint32, empty string");
		}
		uint32_t result = 0;
		char const * first = tokenText.data();
		char const * const last = tokenText.data() + tokenText.size();
		// skip '+' sign, std::from_chars did not parse it
		if (*first == '+')
		{
			first++;
		}
		from_chars_result const parseResult = from_chars(first, last, result);
		bool const isValid = parseResult.ec == errc() && parseResult.ptr == last;
		if (!isValid)
		{
			throw FormatException("Invalid uint32");
		}
		return result;
	}

	uint64_t TokenReaderUtils::literalIntegerTokenTextToUInt64(const string & tokenText)
	{
		if (tokenText.empty())
		{
			throw FormatException("Invalid uint64, empty string");
		}
		uint64_t result = 0;
		char const * first = tokenText.data();
		char const * const last = tokenText.data() + tokenText.size();
		// skip '+' sign, std::from_chars did not parse it
		if (*first == '+')
		{
			first++;
		}
		from_chars_result const parseResult = from_chars(first, last, result);
		bool const isValid = parseResult.ec == errc() && parseResult.ptr == last;
		if (!isValid)
		{
			throw FormatException("Invalid uint64");
		}
		return result;
	}

	double TokenReaderUtils::literalRealTokenTextToDouble(const string & tokenText)
	{
		if (tokenText.empty())
		{
			throw FormatException("Invalid double, empty string");
		}
		double result = 0;
		char const * first = tokenText.data();
		char const * const last = tokenText.data() + tokenText.size();
		// skip '+' sign, std::from_chars did not parse it
		if (*first == '+')
		{
			first++;
		}
		if (!TokenReaderUtils::tryParseReal(first, last, result))
		{
			throw FormatException("Invalid double");
		}
		return result;
	}

	string TokenReaderUtils::literalStringTokenTextToString(const string & tokenText)
	{
		if (tokenText.size() < 2 || tokenText.front() != '"' || tokenText.back() != '"')
		{
			throw FormatException("Invalid string");
		}
		string result = tokenText.substr(1, tokenText.size() - 2);
		// not allowed string in style: "Hello "World""
		if (result.find('"') != string::npos)
		{
			throw FormatException("Invalid string: contains double quote");
		}
		return result;
	}

	string TokenReaderUtils::literalStringTokenTextWithNestedStringToString(const string & tokenText)
	{
		if (tokenText.size() < 2 || tokenText.front() != '"' || tokenText.back() != '"')
		{
			throw FormatException("Invalid string");
		}
		string result = tokenText.substr(1, tokenText.size() - 2);
		return result;
	}

	pair<uint8_t, uint8_t> TokenReaderUtils::literalStringTokenTextToVersionPair(const string_view & tokenText)
	{
		size_t const dotPos = tokenText.find('.');
		if (dotPos == string_view::npos)
		{
			throw FormatException("Invalid version");
		}
		string_view const majorStr = tokenText.substr(0, dotPos);
		string_view const minorStr = tokenText.substr(dotPos + 1);

		uint32_t const major = TokenReaderUtils::literalIntegerTokenTextToUInt32(string(majorStr));
		uint32_t const minor = TokenReaderUtils::literalIntegerTokenTextToUInt32(string(minorStr));

		return make_pair(static_cast<uint8_t>(major), static_cast<uint8_t>(minor));
	}

	bool TokenReaderUtils::tryParseReal(const char * first, const char * last, double & value)
	{
#ifdef __cpp_lib_to_chars
		from_chars_result const parseResult = from_chars(first, last, value);
		return parseResult.ec == errc() && parseResult.ptr == last;
#else
		// strtod also accepts spaces, a second sign and hexadecimal numbers, from_chars does not.
		string const text(first, last);
		bool result = !text.empty() && text.find_first_not_of("0123456789+-.eE") == string::npos && text.front() != '+';
		if (result)
		{
			char * end = nullptr;
			value = strtod(text.c_str(), &end);
			result = isfinite(value) && end == text.c_str() + text.size();
		}
		return result;
#endif
	}

}
