#pragma once

#include <filesystem>

namespace OptiScan::Core::Common
{
    class FileSystem
    {
    public:
        /** Checks that @p filePath exists with exactly this spelling. */
        static bool existsCaseSensitive(const std::filesystem::path & filePath);
        /** Checks that @p filePath exists without considering the case. */
        static bool existsNoCase(const std::filesystem::path & filePath);
    };
}
