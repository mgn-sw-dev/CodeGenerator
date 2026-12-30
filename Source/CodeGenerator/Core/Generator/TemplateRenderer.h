#pragma once

#include <Extern/Nlohmann/json.hpp>
#include <string>

namespace CodeGenerator::Core::Generator
{

    /** Renders the @ref EmbeddedTemplates with inja. */
    class TemplateRenderer
    {
    public:
        /** Shortest text of @p value with at most 6 significant digits: 10, 0.5. Inja would
         *  write 10.0. */
        static std::string numberToString(double value);
        /** Fills the template @p templateName with @p data. Templates may include each other.
         *  @throw runtime_error if the template does not exist or cannot be rendered, e.g.
         *  because @p data misses a value. */
        static std::string render(const std::string & templateName, const nlohmann::json & data);
    };

}
