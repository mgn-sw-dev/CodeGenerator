#include <CodeGenerator/Core/Common/Date.h>
#include <iomanip>
#include <sstream>

using namespace std;

namespace CodeGenerator::Core::Common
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

	string Date::toString() const
	{
		ostringstream result;
		result << setfill('0') << setw(4) << this->_year << "-" << setw(2) << static_cast<uint32_t>(this->_month)
			<< "-" << setw(2) << static_cast<uint32_t>(this->_day);
		return result.str();
	}
}
