#include <CodeGenerator/Core/Workflow/GenerationWorkflow.h>
#include <CodeGenerator/View/Console/ConsoleLogHandler.h>
#include <exception>
#include <string>

using namespace CodeGenerator::Core::Workflow;
using namespace CodeGenerator::View::Console;

namespace
{
	// Hard coded while there is no command line yet, so the program runs straight from
	// the IDE.
	const std::string ConfigPath = "C:/CodeGenerator/Test/ElektroTrucker/ConfigElektroTrucker.json";
	// Folder for the generated files, next to the config.
	const std::string OutputFolder = "Generated";
}

int main()
{
	ConsoleLogHandler logHandler;
	GenerationSettings settings;
	settings._configPath = ConfigPath;
	settings._ignoreSignalErrors = true;
	settings._outputPath = settings._configPath.parent_path() / OutputFolder;
	GenerationWorkflow workflow;
	workflow.setLogHandler(&logHandler);
	int result = 0;
	try
	{
		workflow.run(settings);
	}
	catch (const std::exception & error)
	{
		logHandler.logError(std::string("CodeGenerator: ") + error.what());
		result = 1;
	}
	return result;
}
