#include <CodeGenerator/Core/Common/VersionInfo.h>
#include <CodeGenerator/Core/Workflow/GenerationWorkflow.h>
#include <CodeGenerator/View/Console/CommandLineParser.h>
#include <CodeGenerator/View/Console/ConsoleApplication.h>
#include <CodeGenerator/View/Console/ConsoleEncoding.h>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <VmmParser/Common/VersionInfo.h>

using namespace CodeGenerator::Core::Workflow;
using namespace std;

namespace CodeGenerator::View::Console
{
	int ConsoleApplication::generate(const GenerationSettings & settings)
	{
		int result = ConsoleApplication::ExitCodeSuccess;
		GenerationWorkflow workflow;
		workflow.setLogHandler(&this->_logHandler);
		try
		{
			workflow.run(settings);
		}
		catch (const exception & error)
		{
			this->_logHandler.logError("CodeGenerator: " + string(error.what()));
			result = ConsoleApplication::ExitCodeGenerationError;
		}
		return result;
	}

	int ConsoleApplication::run(const vector<string> & arguments)
	{
		const ConsoleEncoding consoleEncoding;
		int result = ConsoleApplication::ExitCodeSuccess;
		try
		{
			const CommandLineOptions options = CommandLineParser(arguments).parse();
			switch (options._action)
			{
			case CommandLineAction::Generate:
				result = this->generate(options._settings);
				break;
			case CommandLineAction::ShowHelp:
				cout << CommandLineParser::helpText();
				result = ConsoleApplication::ExitCodeNoGeneration;
				break;
			case CommandLineAction::ShowVersion:
				cout << "CodeGenerator " << Core::Common::VersionInfo::version() << "\n"
					<< "VmmParser " << VmmParser::Common::VersionInfo::version() << "\n";
				result = ConsoleApplication::ExitCodeNoGeneration;
				break;
			}
		}
		catch (const invalid_argument & error)
		{
			this->_logHandler.logError(string(error.what()) + "\nShow all options: CodeGenerator --help");
			result = ConsoleApplication::ExitCodeInvalidCall;
		}
		return result;
	}

}
