#pragma once

#include <CodeGenerator/Core/Common/Date.h>
#include <cstdint>
#include <string>

namespace CodeGenerator::Core::Common
{

    /** Date and time in utc with a resolution of seconds. */
    class DateTime
    {
    public:
        Date _date;
        uint8_t _hour;
        uint8_t _minute;
        uint8_t _second;

        /** 1970-01-01T00:00:00Z. */
        DateTime();
        /** */
        DateTime(const Date & date, uint8_t hour, uint8_t minute, uint8_t second);
        /** @throw runtime_error if the system time cannot be converted. */
        static DateTime now();
        /** dd.MM.yyyy-HH:mm:ss. */
        std::string toDisplayString() const;
        /** Iso 8601: yyyy-MM-ddTHH:mm:ssZ. */
        std::string toString() const;
    private:
        /** HH:mm:ss. */
        std::string timeToString() const;
    };

}
