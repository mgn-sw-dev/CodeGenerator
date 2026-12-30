#pragma once

#include <cstdint>

namespace CodeGenerator::View::Console
{
    /** Lets the console show texts as utf-8 as long as the object exists. The console belongs to
     *  the user, so its encoding is restored afterwards. Does nothing on other systems than
     *  Windows. */
    class ConsoleEncoding
    {
    public:
        ConsoleEncoding();
        ConsoleEncoding(const ConsoleEncoding & other) = delete;
        ~ConsoleEncoding();
        /** */
        ConsoleEncoding & operator = (const ConsoleEncoding & other) = delete;
    private:
        /** Code page to restore, 0 if there is no console. */
        uint32_t _previousCodePage;
    };

}
