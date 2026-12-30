#pragma once

#include <string>

namespace VmmParser
{

    /** Version of the parser library, set in the CMakeLists.txt of this folder. */
    class VersionInfo
    {
    public:
        /** Major, minor and patch, e.g. 1.0.0. */
        static std::string version();
    };

}
