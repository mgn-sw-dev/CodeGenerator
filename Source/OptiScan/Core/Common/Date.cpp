#include <OptiScan/Core/Common/Date.h>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>

using namespace std;

namespace OptiScan::Core::Common
{
	Date::Date()
		: _day(1)
		, _month(1)
		, _year(1970)
	{
	}

	Date::Date(uint16_t year, uint8_t month, uint8_t day)
		: _day(day)
		, _month(month)
		, _year(year)
	{
	}

	Date Date::todayUtc()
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
			throw runtime_error("Date::todayUtc: system time cannot be converted");
		}
		return Date(static_cast<uint16_t>(utc.tm_year + 1900), static_cast<uint8_t>(utc.tm_mon + 1),
			static_cast<uint8_t>(utc.tm_mday));
	}

	string Date::toString() const
	{
		ostringstream result;
		result << setfill('0') << setw(4) << this->_year << "-" << setw(2) << static_cast<uint32_t>(this->_month)
			<< "-" << setw(2) << static_cast<uint32_t>(this->_day);
		return result.str();
	}
}
