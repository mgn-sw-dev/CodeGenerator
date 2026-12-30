#include <CodeGenerator/Core/Generator/EmbeddedTemplates.h>
#include <CodeGenerator/Core/Generator/TemplateRenderer.h>
#include <Extern/Inja/inja.hpp>
#include <locale>
#include <sstream>
#include <stdexcept>

using namespace std;

namespace CodeGenerator::Core::Generator
{
	string TemplateRenderer::numberToString(double value)
	{
		ostringstream result;
		result.imbue(locale::classic());
		result << value;
		return result.str();
	}

	string TemplateRenderer::render(const string & templateName, const nlohmann::json & data)
	{
		string result;
		try
		{
			inja::Environment environment;
			// Lines that only hold a statement leave no trace in the output.
			environment.set_lstrip_blocks(true);
			environment.set_trim_blocks(true);
			environment.set_search_included_templates_in_files(false);
			environment.set_include_callback([&environment](const filesystem::path &, const string & includeName)
			{
				return environment.parse(EmbeddedTemplates::all().at(includeName));
			});
			result = environment.render(EmbeddedTemplates::all().at(templateName), data);
		}
		catch (const exception & error)
		{
			throw runtime_error("TemplateRenderer::render: " + templateName + ": " + error.what());
		}
		return result;
	}
}
