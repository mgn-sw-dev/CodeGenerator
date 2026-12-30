#include <CodeGenerator/Core/Common/DateTime.h>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>

using namespace std;

namespace CodeGenerator::Core::Common
{
	DateTime::DateTime()
		: _date()
		, _hour(0)
		, _minute(0)
		, _second(0)
	{
	}

	DateTime::DateTime(const Date & date, uint8_t hour, uint8_t minute, uint8_t second)
		: _date(date)
		, _hour(hour)
		, _minute(minute)
		, _second(second)
	{
	}

	DateTime DateTime::now()
	{
		const time_t now = time(nullptr);
		tm utc = {};
#ifdef _WIN32
		const bool isConverted = gmtime_s(&utc, &now) == 0;
#else
		const bool isConverted = gmtime_r(&now, &utc) != nullptr;
#endif
		if (!isConverted)
		{
			throw runtime_error("DateTime::now: system time cannot be converted");
		}
		const Date date(static_cast<uint16_t>(utc.tm_year + 1900), static_cast<uint8_t>(utc.tm_mon + 1),
			static_cast<uint8_t>(utc.tm_mday));
		return DateTime(date, static_cast<uint8_t>(utc.tm_hour), static_cast<uint8_t>(utc.tm_min),
			static_cast<uint8_t>(utc.tm_sec));
	}

	string DateTime::timeToString() const
	{
		ostringstream result;
		result << setfill('0') << setw(2) << static_cast<uint32_t>(this->_hour)
			<< ":" << setw(2) << static_cast<uint32_t>(this->_minute)
			<< ":" << setw(2) << static_cast<uint32_t>(this->_second);
		return result.str();
	}

	string DateTime::toDisplayString() const
	{
		ostringstream result;
		result << setfill('0') << setw(2) << static_cast<uint32_t>(this->_date._day)
			<< "." << setw(2) << static_cast<uint32_t>(this->_date._month)
			<< "." << setw(4) << this->_date._year
			<< "-" << this->timeToString();
		return result.str();
	}

	string DateTime::toString() const
	{
		return this->_date.toString() + "T" + this->timeToString() + "Z";
	}
}
