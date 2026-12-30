#pragma once

#include <map>
#include <string>

namespace CodeGenerator::Core::Generator
{

    /** The files of Generator/Templates, embedded by cmake/EmbedTemplates.cmake. */
    class EmbeddedTemplates
    {
    public:
        /** File name of the template -> content. */
        static const std::map<std::string, std::string> & all();
    };

}
