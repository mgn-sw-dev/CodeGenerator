#pragma once

#include <filesystem>
#include <string>

namespace CodeGenerator::Core::Common
{
    class FileSystem
    {
    public:
        /** Checks that @p filePath exists with exactly this spelling. */
        static bool existsCaseSensitive(const std::filesystem::path & filePath);
        /** Checks that @p filePath exists without considering the case. */
        static bool existsNoCase(const std::filesystem::path & filePath);
        /** Reads the file and converts it to utf-8 if needed: dbc and ldf files are usually
         *  written in latin-1, a2l files in utf-8. Everything that is not valid utf-8 is taken
         *  as latin-1.
         *  @throw runtime_error if the file cannot be read. */
        static std::string readTextAsUtf8(const std::filesystem::path & filePath);
    private:
        /** */
        static bool isUtf8(const std::string & text);
        /** */
        static std::string latin1ToUtf8(const std::string & text);
    };
}
