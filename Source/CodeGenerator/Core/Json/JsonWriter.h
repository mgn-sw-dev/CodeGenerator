#pragma once

#include <Extern/Nlohmann/json.hpp>
#include <cstddef>
#include <string>

namespace CodeGenerator::Core::Json
{

    /** Writes json like the old, Qt based generator did, so the files of both can be compared
     *  as text. nlohmann::json::dump writes empty lists and some numbers differently. */
    class JsonWriter
    {
    public:
        /** Indented with 4 spaces, ends with a line break.
         *  @throw runtime_error if a text is not valid utf-8. */
        static std::string toString(const nlohmann::json & value);
    private:
        /** Appends the value to @p text. @p level is the indentation of the line it starts in. */
        static void append(const nlohmann::json & value, size_t level, std::string & text);
        /** Whole numbers without decimals, otherwise the shortest text that keeps the value. */
        static std::string numberToString(double value);
    };

}
