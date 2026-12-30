#pragma once

#include <cstdint>
#include <string>

namespace CodeGenerator::Core::Common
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
        /** yyyy-MM-dd. */
        std::string toString() const;
    };

}
