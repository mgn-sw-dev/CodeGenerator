#pragma once

#include <cstdint>
#include <string>

namespace OptiScan::Core::Common
{

    /** Calendar date. */
    class Date
    {
    public:
        uint8_t _day;
        uint8_t _month;
        uint16_t _year;

        /** 1970-01-01. */
        Date();
        /** */
        Date(uint16_t year, uint8_t month, uint8_t day);
        /** Current date in utc.
         *  @throw runtime_error if the system time cannot be converted. */
        static Date todayUtc();
        /** yyyy-MM-dd. */
        std::string toString() const;
    };

}
