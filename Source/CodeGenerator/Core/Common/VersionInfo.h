#pragma once

#include <string>

namespace CodeGenerator::Core::Common
{

    /** Version of the code generator, set in the CMakeLists.txt of the project. */
    class VersionInfo
    {
    public:
        /** Major, minor and patch, e.g. 1.0.0. */
        static std::string version();
    };

}
